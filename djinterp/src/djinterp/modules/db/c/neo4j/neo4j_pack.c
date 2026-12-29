/*******************************************************************************
* djinterp [db]                                                     neo4j_pack.c
*
* Implementation of neo4j_internal.h's sections 1 and 2: arenas, and PackStream,
* the encoding Bolt's messages and Neo4j's values share.
*   Every value begins with a marker byte, which says its type and, for the
* short ones, its size or itself; longer sizes follow in one, two or four bytes,
* the high byte first. A structure is a marker that counts its fields, a tag
* that names it, and the fields. Integers are written in the fewest bytes that
* hold them, which the specification asks for and the server relies on nowhere.
*   The reader takes bytes from the network, so it believes none of them. A size
* is checked against the bytes that are left before anything is made of it:
* every item of a list takes a byte at least, so a list cannot say it is longer
* than the message it is in. Values nest by calls, and stop at
* D_CFG_NEO4J_DEPTH_MAX.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_pack.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_internal.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J*
#include "../db_internal.h"  // d_internal_db_buffer_append
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_neo4j_align
//   union: as aligned as anything the layer keeps in an arena.
union dj_internal_neo4j_align
{
    int64_t integer;
    double  real;
    void*   pointer;
};

// ARENA_BLOCK
//   constant: the bytes of an arena's first block; each after it is as large as
// what it is made for, or as the one before.
static const size_t ARENA_BLOCK = 4096u;

// MARKER_*
//   constants: PackStream's markers (the PackStream specification, "Markers").
// A TINY one holds a size of up to 15 in its low half; the _8 and _32 are
// followed by a size, or an integer, of as many bits, and the one between them
// by one of 16.
static const unsigned MARKER_TINY_STRING = 0x80u;
static const unsigned MARKER_TINY_LIST   = 0x90u;
static const unsigned MARKER_TINY_MAP    = 0xA0u;
static const unsigned MARKER_STRUCTURE   = 0xB0u;
static const unsigned MARKER_NULL        = 0xC0u;
static const unsigned MARKER_FLOAT       = 0xC1u;
static const unsigned MARKER_FALSE       = 0xC2u;
static const unsigned MARKER_TRUE        = 0xC3u;
static const unsigned MARKER_INT_8       = 0xC8u;
static const unsigned MARKER_INT_16      = 0xC9u;
static const unsigned MARKER_INT_32      = 0xCAu;
static const unsigned MARKER_INT_64      = 0xCBu;
static const unsigned MARKER_BYTES_8     = 0xCCu;
static const unsigned MARKER_BYTES_32    = 0xCEu;
static const unsigned MARKER_STRING_8    = 0xD0u;
static const unsigned MARKER_STRING_32   = 0xD2u;
static const unsigned MARKER_LIST_8      = 0xD4u;
static const unsigned MARKER_LIST_32     = 0xD6u;
static const unsigned MARKER_MAP_8       = 0xD8u;
static const unsigned MARKER_MAP_32      = 0xDAu;
static const unsigned MARKER_UUID        = 0xE0u;

// TAG_*
//   constants: the structures' tags (the Bolt specification, "Structure
// semantics"; a vector's and an unsupported type's are Bolt 6.0's).
static const unsigned TAG_NODE                 = 0x4Eu;  // 'N'
static const unsigned TAG_RELATIONSHIP         = 0x52u;  // 'R'
static const unsigned TAG_UNBOUND_RELATIONSHIP = 0x72u;  // 'r'
static const unsigned TAG_PATH                 = 0x50u;  // 'P'
static const unsigned TAG_DATE                 = 0x44u;  // 'D'
static const unsigned TAG_TIME                 = 0x54u;  // 'T'
static const unsigned TAG_LOCAL_TIME           = 0x74u;  // 't'
static const unsigned TAG_DATE_TIME            = 0x49u;  // 'I'
static const unsigned TAG_DATE_TIME_ZONE       = 0x69u;  // 'i'
static const unsigned TAG_LOCAL_DATE_TIME      = 0x64u;  // 'd'
static const unsigned TAG_DURATION             = 0x45u;  // 'E'
static const unsigned TAG_POINT_2D             = 0x58u;  // 'X'
static const unsigned TAG_POINT_3D             = 0x59u;  // 'Y'
static const unsigned TAG_VECTOR               = 0x56u;  // 'V'
static const unsigned TAG_UNSUPPORTED          = 0x3Fu;  // '?'

// SIZE_MAX_32
//   constant: the largest size PackStream's 32-bit markers may carry.
static const size_t SIZE_MAX_32 = 0x7FFFFFFFu;

// dj_internal_vector_marker
//   table: the marker that names a vector's type, by enum
// dj_neo4j_vector_type: the marker its numbers would have on their own, and one
// of its own for a 32-bit float.
static const unsigned char dj_internal_vector_marker[] =
{
    0xC8u, 0xC9u, 0xCAu, 0xCBu, 0xC6u, 0xC1u
};

// forward declarations
/**
 * @brief Reads a structure that is a value: a node, a date, a point.
 *
 * @param[in,out] _reader  the reader, at the structure's marker.
 * @param[in]     _depth   the levels already open.
 * @param[out]    _value   receives the value.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_read_structure_value(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _depth,
    struct dj_neo4j_value*           _value
);


//==============================================================================
// 1.  MEMORY
//==============================================================================

// 1.1    Arenas
//------------------------------------------------------------------------------
/**
 * @brief Finds a block of an arena with room, or makes one.
 *
 * @param[in,out] _arena  the arena.
 * @param[in]     _bytes  the room needed.
 * @return the block, now the current one; `NULL` when memory ran out.
 *
 * Blocks kept from an earlier use follow the current one, and are taken in
 * order, one too small passed over, so that a run of records of one size makes
 * no more of them than the first did.
 */
static
struct dj_internal_neo4j_block*
d_internal_arena_block(
    struct dj_internal_neo4j_arena* _arena,
    size_t                          _bytes
)
{
    struct dj_internal_neo4j_block* block = _arena->current;
    size_t                          size  = ARENA_BLOCK;

    // the current block, or one kept after it
    while (block)
    {
        if ((block->capacity - block->used) >= _bytes)
        {
            _arena->current = block;

            return block;
        }

        size = (block->capacity > size) ? block->capacity
                                        : size;

        if (!block->next)
        {
            break;
        }

        block = block->next;
    }

    size = (_bytes > size) ? _bytes
                           : size;

    struct dj_internal_neo4j_block* const made =
        (struct dj_internal_neo4j_block*)malloc(sizeof(*made) + size);

    if (!made)
    {
        return NULL;
    }

    made->next     = NULL;
    made->capacity = size;
    made->used     = 0u;

    // after the last, or as the first
    if (block)
    {
        block->next = made;
    }
    else
    {
        _arena->first = made;
    }

    _arena->current = made;

    return made;
}

/*
d_neo4j_internal_arena_take
  Every piece is rounded up to the alignment of dj_internal_neo4j_align, and a
block's bytes begin at a multiple of it, so every piece is aligned. The product
is checked by division, before it is made.
*/
void*
d_neo4j_internal_arena_take(
    struct dj_internal_neo4j_arena* _arena,
    size_t                          _count,
    size_t                          _size
)
{
    const size_t unit  = sizeof(union dj_internal_neo4j_align);
    const size_t head  = sizeof(struct dj_internal_neo4j_block);
    const size_t limit = ((size_t)-1) - (head + unit);

    // a product that does not fit, or would not once it is rounded
    if ( (_size != 0u) &&
         (_count > (limit / _size)) )
    {
        return NULL;
    }

    const size_t bytes   = _count * _size;
    const size_t rounded = ((bytes + unit) - 1u) / unit * unit;

    struct dj_internal_neo4j_block* const block =
        d_internal_arena_block(_arena,
                               (rounded == 0u) ? unit
                                               : rounded);

    if (!block)
    {
        return NULL;
    }

    unsigned char* const at = (unsigned char*)(block + 1) + block->used;

    block->used += (rounded == 0u) ? unit
                                   : rounded;
    memset(at,
           0,
           rounded);

    return at;
}

/*
d_neo4j_internal_arena_reset
  Every block is emptied, and the first is the one taken from again.
*/
void
d_neo4j_internal_arena_reset(
    struct dj_internal_neo4j_arena* _arena
)
{
    for (struct dj_internal_neo4j_block* block = _arena->first;
         block;
         block = block->next)
    {
        block->used = 0u;
    }

    _arena->current = _arena->first;

    return;
}

/*
d_neo4j_internal_arena_release
  The blocks in order; the arena is empty after, and may be used again.
*/
void
d_neo4j_internal_arena_release(
    struct dj_internal_neo4j_arena* _arena
)
{
    struct dj_internal_neo4j_block* block = _arena->first;

    while (block)
    {
        struct dj_internal_neo4j_block* const next = block->next;

        free(block);
        block = next;
    }

    _arena->first   = NULL;
    _arena->current = NULL;

    return;
}


//==============================================================================
// 2.  PACKSTREAM
//==============================================================================

// 2.1    Writing
//------------------------------------------------------------------------------
/**
 * @brief Appends bytes to a writer's buffer, unless it has failed.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _bytes   the bytes; may be `NULL` when `_count` is 0.
 * @param[in]     _count   how many.
 */
static
void
d_internal_write_bytes(
    struct dj_internal_neo4j_writer* _writer,
    const void*                      _bytes,
    size_t                           _count
)
{
    // a message past the limit is refused before it fills the memory
    if ( (_writer->result == 0) &&
         (_count > (D_INTERNAL_NEO4J_MESSAGE_MAX - _writer->out->length)) )
    {
        _writer->result = D_NEO4J_LAYER_TOO_LARGE;
    }

    if ( (_writer->result == 0) &&
         (!d_internal_db_buffer_append(_writer->out,
                                       _bytes,
                                       _count)) )
    {
        _writer->result = D_NEO4J_LAYER_NO_MEMORY;
    }

    return;
}

/**
 * @brief Appends a marker, and a number after it, the high byte first.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _marker  the marker.
 * @param[in]     _number  the number, its low `_bytes` bytes written.
 * @param[in]     _bytes   how many, 0 to 8.
 */
static
void
d_internal_write_marker(
    struct dj_internal_neo4j_writer* _writer,
    unsigned                         _marker,
    uint64_t                         _number,
    unsigned                         _bytes
)
{
    unsigned char bytes[9];  // filled before it is read

    bytes[0] = (unsigned char)_marker;

    for (unsigned i = 0u; i < _bytes; ++i)
    {
        bytes[1u + i] = (unsigned char)(_number >> (8u * ((_bytes - 1u) - i)));
    }

    d_internal_write_bytes(_writer,
                           bytes,
                           1u + _bytes);

    return;
}

/**
 * @brief Appends the head of anything that has a size.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _tiny    the marker that holds a size of up to 15, or 0 where
 *                         the type has none.
 * @param[in]     _marker  the marker of an 8-bit size, whose next two are those
 *                         of a 16-bit and a 32-bit one.
 * @param[in]     _size    the size.
 */
static
void
d_internal_write_size(
    struct dj_internal_neo4j_writer* _writer,
    unsigned                         _tiny,
    unsigned                         _marker,
    size_t                           _size
)
{
    if ( (_tiny != 0u) &&
         (_size < 16u) )
    {
        d_internal_write_marker(_writer,
                                _tiny + (unsigned)_size,
                                0u,
                                0u);
    }
    else if (_size < 0x100u)
    {
        d_internal_write_marker(_writer,
                                _marker,
                                _size,
                                1u);
    }
    else if (_size < 0x10000u)
    {
        d_internal_write_marker(_writer,
                                _marker + 1u,
                                _size,
                                2u);
    }
    else if (_size <= SIZE_MAX_32)
    {
        d_internal_write_marker(_writer,
                                _marker + 2u,
                                _size,
                                4u);
    }
    else if (_writer->result == 0)
    {
        _writer->result = D_NEO4J_LAYER_TOO_LARGE;
    }

    return;
}

/*
d_neo4j_internal_write_integer
  From -16 to 127 the byte is the number itself; past that, the fewest bytes
that hold it. The number is written from its two's complement, which the
conversion to an unsigned type is, by definition.
*/
void
d_neo4j_internal_write_integer(
    struct dj_internal_neo4j_writer* _writer,
    int64_t                          _value
)
{
    const uint64_t bits = (uint64_t)_value;

    if ( (_value >= -16) &&
         (_value <= 127) )
    {
        d_internal_write_marker(_writer,
                                (unsigned)(bits & 0xFFu),
                                0u,
                                0u);
    }
    else if ( (_value >= -128) &&
              (_value <= 127) )
    {
        d_internal_write_marker(_writer,
                                MARKER_INT_8,
                                bits,
                                1u);
    }
    else if ( (_value >= -32768) &&
              (_value <= 32767) )
    {
        d_internal_write_marker(_writer,
                                MARKER_INT_16,
                                bits,
                                2u);
    }
    else if ( (_value >= -2147483647 - 1) &&
              (_value <= 2147483647) )
    {
        d_internal_write_marker(_writer,
                                MARKER_INT_32,
                                bits,
                                4u);
    }
    else
    {
        d_internal_write_marker(_writer,
                                MARKER_INT_64,
                                bits,
                                8u);
    }

    return;
}

/**
 * @brief Appends a double, as the eight bytes of its IEEE 754 form.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the number.
 */
static
void
d_internal_write_float(
    struct dj_internal_neo4j_writer* _writer,
    double                           _value
)
{
    uint64_t bits = 0u;

    memcpy(&bits,
           &_value,
           sizeof(bits));
    d_internal_write_marker(_writer,
                            MARKER_FLOAT,
                            bits,
                            8u);

    return;
}

/**
 * @brief Appends a text of a known length.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _text    the text.
 * @param[in]     _size    its length in bytes.
 */
static
void
d_internal_write_text_of(
    struct dj_internal_neo4j_writer* _writer,
    const char*                      _text,
    size_t                           _size
)
{
    d_internal_write_size(_writer,
                          MARKER_TINY_STRING,
                          MARKER_STRING_8,
                          _size);
    d_internal_write_bytes(_writer,
                           _text,
                           _size);

    return;
}

/*
d_neo4j_internal_write_text
  Up to the text's NUL.
*/
void
d_neo4j_internal_write_text(
    struct dj_internal_neo4j_writer* _writer,
    const char*                      _text
)
{
    d_internal_write_text_of(_writer,
                             _text,
                             strlen(_text));

    return;
}

/*
d_neo4j_internal_write_list
  The head alone.
*/
void
d_neo4j_internal_write_list(
    struct dj_internal_neo4j_writer* _writer,
    size_t                           _count
)
{
    d_internal_write_size(_writer,
                          MARKER_TINY_LIST,
                          MARKER_LIST_8,
                          _count);

    return;
}

/*
d_neo4j_internal_write_map
  The head alone.
*/
void
d_neo4j_internal_write_map(
    struct dj_internal_neo4j_writer* _writer,
    size_t                           _count
)
{
    d_internal_write_size(_writer,
                          MARKER_TINY_MAP,
                          MARKER_MAP_8,
                          _count);

    return;
}

/*
d_neo4j_internal_write_structure
  The marker, which counts the fields, and the tag. No structure has more than
fifteen.
*/
void
d_neo4j_internal_write_structure(
    struct dj_internal_neo4j_writer* _writer,
    unsigned                         _tag,
    unsigned                         _fields
)
{
    d_internal_write_marker(_writer,
                            MARKER_STRUCTURE + _fields,
                            _tag,
                            1u);

    return;
}

/**
 * @brief Appends a date and time: UTC's seconds and an offset or a zone, or,
 *        for a LOCAL_DATE_TIME, neither.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the value.
 */
static
void
d_internal_write_date_time(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_value*     _value
)
{
    const struct dj_neo4j_date_time* const time = &_value->as.date_time;
    const bool local = (_value->type == D_NEO4J_TYPE_LOCAL_DATE_TIME);
    const unsigned tag = (local)        ? TAG_LOCAL_DATE_TIME
                         : (time->zone) ? TAG_DATE_TIME_ZONE
                                        : TAG_DATE_TIME;

    d_neo4j_internal_write_structure(_writer,
                                     tag,
                                     (local) ? 2u
                                             : 3u);
    d_neo4j_internal_write_integer(_writer,
                                   time->seconds);
    d_neo4j_internal_write_integer(_writer,
                                   time->nanoseconds);

    // what says where the clock stood
    if (time->zone)
    {
        d_neo4j_internal_write_text(_writer,
                                    time->zone);
    }
    else if (!local)
    {
        d_neo4j_internal_write_integer(_writer,
                                       time->offset);
    }

    return;
}

/**
 * @brief Appends a point.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _point   the point.
 */
static
void
d_internal_write_point(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_point*     _point
)
{
    const bool solid = (_point->dimensions == 3u);

    d_neo4j_internal_write_structure(_writer,
                                     (solid) ? TAG_POINT_3D
                                             : TAG_POINT_2D,
                                     (solid) ? 4u
                                             : 3u);
    d_neo4j_internal_write_integer(_writer,
                                   _point->srid);
    d_internal_write_float(_writer,
                           _point->x);
    d_internal_write_float(_writer,
                           _point->y);

    if (solid)
    {
        d_internal_write_float(_writer,
                               _point->z);
    }

    return;
}

/**
 * @brief Appends a vector: its type's marker, as bytes, and its numbers, the
 *        high byte of each first.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the vector.
 *
 * A number is read out of memory as an unsigned integer of its size, whatever
 * its type, and its bytes taken from the top, so the machine's own order does
 * not matter.
 */
static
void
d_internal_write_vector(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_value*     _value
)
{
    const size_t size = d_neo4j_vector_type_size(_value->as.vector.type);

    // Bolt 6.0's, of a type there is
    if ( (size == 0u) ||
         (_writer->bolt < 600u) )
    {
        _writer->result = (_writer->result != 0) ? _writer->result
                          : (size == 0u)         ? D_DB_INVALID_ARGUMENT
                                                 : D_DB_UNSUPPORTED;

        return;
    }

    const unsigned char* const from =
        (const unsigned char*)_value->as.vector.data;

    if (_value->size > (SIZE_MAX_32 / size))
    {
        _writer->result = D_NEO4J_LAYER_TOO_LARGE;

        return;
    }

    d_neo4j_internal_write_structure(_writer,
                                     TAG_VECTOR,
                                     2u);
    d_internal_write_size(_writer,
                          0u,
                          MARKER_BYTES_8,
                          1u);
    d_internal_write_bytes(_writer,
                           &dj_internal_vector_marker[_value->as.vector.type],
                           1u);
    d_internal_write_size(_writer,
                          0u,
                          MARKER_BYTES_8,
                          _value->size * size);

    for (size_t i = 0u; i < _value->size; ++i)
    {
        uint8_t  one   = 0u;
        uint16_t two   = 0u;
        uint32_t four  = 0u;
        uint64_t eight = 0u;
        unsigned char bytes[8];  // filled before it is read

        // the number, in this machine's order
        switch (size)
        {
            case 1u:
                memcpy(&one,
                       from + i,
                       1u);
                eight = one;
                break;
            case 2u:
                memcpy(&two,
                       from + (2u * i),
                       2u);
                eight = two;
                break;
            case 4u:
                memcpy(&four,
                       from + (4u * i),
                       4u);
                eight = four;
                break;
            default:
                memcpy(&eight,
                       from + (8u * i),
                       8u);
                break;
        }

        // the wire's order
        for (size_t j = 0u; j < size; ++j)
        {
            bytes[j] = (unsigned char)(eight >> (8u * ((size - 1u) - j)));
        }

        d_internal_write_bytes(_writer,
                               bytes,
                               size);
    }

    return;
}

/**
 * @brief Appends a date, a time or a duration.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   one of them.
 */
static
void
d_internal_write_time(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_value*     _value
)
{
    switch (_value->type)
    {
        case D_NEO4J_TYPE_DATE:
            d_neo4j_internal_write_structure(_writer,
                                             TAG_DATE,
                                             1u);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.days);
            break;
        case D_NEO4J_TYPE_TIME:
            d_neo4j_internal_write_structure(_writer,
                                             TAG_TIME,
                                             2u);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.time.nanoseconds);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.time.offset);
            break;
        case D_NEO4J_TYPE_LOCAL_TIME:
            d_neo4j_internal_write_structure(_writer,
                                             TAG_LOCAL_TIME,
                                             1u);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.time.nanoseconds);
            break;
        case D_NEO4J_TYPE_DURATION:
            d_neo4j_internal_write_structure(_writer,
                                             TAG_DURATION,
                                             4u);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.duration.months);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.duration.days);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.duration.seconds);
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.duration.nanoseconds);
            break;
        default:
            d_internal_write_date_time(_writer,
                                       _value);
            break;
    }

    return;
}

/**
 * @brief Appends a value that nests no other: a number, a text, a time, a
 *        place.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the value.
 */
static
void
d_internal_write_plain(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_value*     _value
)
{
    switch (_value->type)
    {
        case D_NEO4J_TYPE_NULL:
            d_internal_write_marker(_writer,
                                    MARKER_NULL,
                                    0u,
                                    0u);
            break;
        case D_NEO4J_TYPE_BOOLEAN:
            d_internal_write_marker(_writer,
                                    (_value->as.boolean) ? MARKER_TRUE
                                                         : MARKER_FALSE,
                                    0u,
                                    0u);
            break;
        case D_NEO4J_TYPE_INTEGER:
            d_neo4j_internal_write_integer(_writer,
                                           _value->as.integer);
            break;
        case D_NEO4J_TYPE_FLOAT:
            d_internal_write_float(_writer,
                                   _value->as.real);
            break;
        case D_NEO4J_TYPE_BYTES:
            d_internal_write_size(_writer,
                                  0u,
                                  MARKER_BYTES_8,
                                  _value->size);
            d_internal_write_bytes(_writer,
                                   _value->as.bytes,
                                   _value->size);
            break;
        case D_NEO4J_TYPE_STRING:
            d_internal_write_text_of(_writer,
                                     _value->as.text,
                                     _value->size);
            break;
        case D_NEO4J_TYPE_DATE:
        case D_NEO4J_TYPE_TIME:
        case D_NEO4J_TYPE_LOCAL_TIME:
        case D_NEO4J_TYPE_DATE_TIME:
        case D_NEO4J_TYPE_LOCAL_DATE_TIME:
        case D_NEO4J_TYPE_DURATION:
            d_internal_write_time(_writer,
                                  _value);
            break;
        case D_NEO4J_TYPE_POINT:
            d_internal_write_point(_writer,
                                   &_value->as.point);
            break;
        case D_NEO4J_TYPE_VECTOR:
            d_internal_write_vector(_writer,
                                    _value);
            break;
        case D_NEO4J_TYPE_UUID:
            if ( (_writer->bolt < 601u) &&
                 (_writer->result == 0) )
            {
                _writer->result = D_DB_UNSUPPORTED;
            }

            d_internal_write_marker(_writer,
                                    MARKER_UUID,
                                    0u,
                                    0u);
            d_internal_write_bytes(_writer,
                                   _value->as.uuid,
                                   sizeof(_value->as.uuid));
            break;
        default:
            // what only the server sends, and what is no type
            _writer->result = (_writer->result != 0) ? _writer->result
                                                     : D_DB_INVALID_ARGUMENT;
            break;
    }

    return;
}

/*
d_neo4j_internal_write_value
  A pointer that is NULL beside a size says the caller made a mistake, which is
refused rather than followed.
*/
void
d_neo4j_internal_write_value(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_value*     _value,
    unsigned                         _depth
)
{
    // the first failure stays
    if (_writer->result != 0)
    {
        return;
    }

    const bool sized = ( (_value->type == D_NEO4J_TYPE_BYTES)   ||
                         (_value->type == D_NEO4J_TYPE_STRING)  ||
                         (_value->type == D_NEO4J_TYPE_LIST)    ||
                         (_value->type == D_NEO4J_TYPE_MAP) );
    const void* const data = (_value->type == D_NEO4J_TYPE_VECTOR)
                                 ? _value->as.vector.data
                                 : _value->as.bytes;

    if ( (_value->size != 0u)  &&
         (!data)               &&
         ( (sized) ||
           (_value->type == D_NEO4J_TYPE_VECTOR) ) )
    {
        _writer->result = D_DB_INVALID_ARGUMENT;

        return;
    }

    // what nests, no deeper than the layer goes
    if ( (_value->type != D_NEO4J_TYPE_LIST) &&
         (_value->type != D_NEO4J_TYPE_MAP) )
    {
        d_internal_write_plain(_writer,
                               _value);

        return;
    }

    if (_depth >= D_INTERNAL_NEO4J_DEPTH_MAX)
    {
        _writer->result = D_NEO4J_LAYER_TOO_DEEP;

        return;
    }

    if (_value->type == D_NEO4J_TYPE_MAP)
    {
        d_neo4j_internal_write_entries(_writer,
                                       _value->as.entries,
                                       _value->size,
                                       _depth + 1u);

        return;
    }

    d_neo4j_internal_write_list(_writer,
                                _value->size);

    for (size_t i = 0u; i < _value->size; ++i)
    {
        d_neo4j_internal_write_value(_writer,
                                     &_value->as.items[i],
                                     _depth + 1u);
    }

    return;
}

/*
d_neo4j_internal_write_entries
  A map, from its entries: a statement's parameters are one.
*/
void
d_neo4j_internal_write_entries(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_entry*     _entries,
    size_t                           _count,
    unsigned                         _depth
)
{
    d_neo4j_internal_write_map(_writer,
                               _count);

    for (size_t i = 0u; i < _count; ++i)
    {
        // a map's key is a text, never null
        if ( (!_entries[i].key) &&
             (_writer->result == 0) )
        {
            _writer->result = D_DB_INVALID_ARGUMENT;
        }

        if (_writer->result != 0)
        {
            return;
        }

        d_neo4j_internal_write_text(_writer,
                                    _entries[i].key);
        d_neo4j_internal_write_value(_writer,
                                     &_entries[i].value,
                                     _depth);
    }

    return;
}

// 2.2    Reading
//------------------------------------------------------------------------------
/**
 * @brief Takes bytes from a reader.
 *
 * @param[in,out] _reader  the reader, moved past them.
 * @param[in]     _count   how many.
 * @return where they begin; `NULL` where fewer are left.
 */
static
const unsigned char*
d_internal_read_bytes(
    struct dj_internal_neo4j_reader* _reader,
    size_t                           _count
)
{
    const unsigned char* const at = _reader->at;

    if ((size_t)(_reader->end - at) < _count)
    {
        return NULL;
    }

    _reader->at = at + _count;

    return at;
}

/**
 * @brief Reads a number of one to eight bytes, the high byte first.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _bytes   how many bytes.
 * @param[out]    _number  receives the number.
 * @return `true`, or `false` where fewer bytes are left.
 */
static
bool
d_internal_read_number(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _bytes,
    uint64_t*                        _number
)
{
    const unsigned char* const at = d_internal_read_bytes(_reader,
                                                          _bytes);

    if (!at)
    {
        return false;
    }

    uint64_t number = 0u;

    for (unsigned i = 0u; i < _bytes; ++i)
    {
        number = (number << 8) | at[i];
    }

    *_number = number;

    return true;
}

/**
 * @brief Reads the size of anything that has one, after its marker.
 *
 * @param[in,out] _reader  the reader, past the marker.
 * @param[in]     _marker  the marker.
 * @param[in]     _tiny    the marker that holds a size of up to 15; 0 for none.
 * @param[in]     _first   the marker of an 8-bit size.
 * @param[out]    _size    receives the size.
 * @return `true`; `false` for a marker that is not the type's, or a size there
 *         are not the bytes for: an item takes one at least.
 */
static
bool
d_internal_read_size(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _marker,
    unsigned                         _tiny,
    unsigned                         _first,
    size_t*                          _size
)
{
    uint64_t size = _marker & 0x0Fu;

    if ( (_tiny == 0u) ||
         ((_marker & 0xF0u) != _tiny) )
    {
        // one, two or four bytes of size
        if ( (_marker < _first)         ||
             (_marker > (_first + 2u))  ||
             (!d_internal_read_number(_reader,
                                      1u << (_marker - _first),
                                      &size)) )
        {
            return false;
        }
    }

    if (size > (uint64_t)(_reader->end - _reader->at))
    {
        return false;
    }

    *_size = (size_t)size;

    return true;
}

/**
 * @brief Reads a text into the arena, a NUL after it.
 *
 * @param[in,out] _reader  the reader, past the marker.
 * @param[in]     _marker  the marker.
 * @param[out]    _text    receives the text.
 * @param[out]    _size    receives its length.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_read_text(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _marker,
    const char**                     _text,
    size_t*                          _size
)
{
    size_t size = 0u;

    if (!d_internal_read_size(_reader,
                              _marker,
                              MARKER_TINY_STRING,
                              MARKER_STRING_8,
                              &size))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const unsigned char* const from = d_internal_read_bytes(_reader,
                                                            size);
    char* const text = (char*)d_neo4j_internal_arena_take(_reader->arena,
                                                          size + 1u,
                                                          1u);

    if (!text)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    memcpy(text,
           from,
           size);
    *_text = text;
    *_size = size;

    return 0;
}

/**
 * @brief Reads bytes into the arena, a NUL after them.
 *
 * @param[in,out] _reader  the reader, past the marker.
 * @param[in]     _marker  the marker.
 * @param[out]    _value   receives a BYTES.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_read_blob(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _marker,
    struct dj_neo4j_value*           _value
)
{
    size_t size = 0u;

    if (!d_internal_read_size(_reader,
                              _marker,
                              0u,
                              MARKER_BYTES_8,
                              &size))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const unsigned char* const from = d_internal_read_bytes(_reader,
                                                            size);
    void* const bytes = d_neo4j_internal_arena_take(_reader->arena,
                                                    size + 1u,
                                                    1u);

    if (!bytes)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    memcpy(bytes,
           from,
           size);
    *_value = d_neo4j_value_bytes(bytes,
                                  size);

    return 0;
}

/**
 * @brief Reads a list's items, or a map's entries.
 *
 * @param[in,out] _reader  the reader, past the marker.
 * @param[in]     _marker  the marker.
 * @param[in]     _depth   the levels already open.
 * @param[out]    _value   receives a LIST or a MAP.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_read_list(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _marker,
    unsigned                         _depth,
    struct dj_neo4j_value*           _value
)
{
    size_t count  = 0u;
    int    result = 0;

    if (!d_internal_read_size(_reader,
                              _marker,
                              MARKER_TINY_LIST,
                              MARKER_LIST_8,
                              &count))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    if (_depth > D_INTERNAL_NEO4J_DEPTH_MAX)
    {
        return D_NEO4J_LAYER_TOO_DEEP;
    }

    struct dj_neo4j_value* const items =
        (struct dj_neo4j_value*)d_neo4j_internal_arena_take(_reader->arena,
                                                            count,
                                                            sizeof(*items));

    if (!items)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    for (size_t i = 0u;
         ( (i < count) &&
           (result == 0) );
         ++i)
    {
        result = d_neo4j_internal_read_value(_reader,
                                             _depth + 1u,
                                             &items[i]);
    }

    *_value = d_neo4j_value_list(items,
                                 count);

    return result;
}

/**
 * @brief Reads a map's entries, each a text and a value.
 *
 * @param[in,out] _reader  the reader, past the marker.
 * @param[in]     _marker  the marker.
 * @param[in]     _depth   the levels already open.
 * @param[out]    _value   receives a MAP.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_read_map(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _marker,
    unsigned                         _depth,
    struct dj_neo4j_value*           _value
)
{
    size_t count  = 0u;
    size_t size   = 0u;
    int    result = 0;

    if (!d_internal_read_size(_reader,
                              _marker,
                              MARKER_TINY_MAP,
                              MARKER_MAP_8,
                              &count))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    if (_depth > D_INTERNAL_NEO4J_DEPTH_MAX)
    {
        return D_NEO4J_LAYER_TOO_DEEP;
    }

    struct dj_neo4j_entry* const entries =
        (struct dj_neo4j_entry*)d_neo4j_internal_arena_take(_reader->arena,
                                                            count,
                                                            sizeof(*entries));

    if (!entries)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    for (size_t i = 0u;
         ( (i < count) &&
           (result == 0) );
         ++i)
    {
        const unsigned char* const marker = d_internal_read_bytes(_reader,
                                                                  1u);

        result = (marker) ? d_internal_read_text(_reader,
                                                 *marker,
                                                 &entries[i].key,
                                                 &size)
                          : D_NEO4J_LAYER_PROTOCOL;

        if (result == 0)
        {
            result = d_neo4j_internal_read_value(_reader,
                                                 _depth + 1u,
                                                 &entries[i].value);
        }
    }

    *_value = d_neo4j_value_map(entries,
                                count);

    return result;
}

/**
 * @brief Gives the value of an integer read as unsigned bytes.
 *
 * @param[in] _bits   the bytes, read as a number.
 * @param[in] _bytes  how many there were: 1, 2, 4 or 8.
 * @return the number they are in two's complement.
 *
 * The sign bit is taken off and its weight subtracted, which stays inside
 * int64_t throughout, where converting a large unsigned value would be the
 * compiler's own affair.
 */
static
int64_t
d_internal_signed(
    uint64_t _bits,
    unsigned _bytes
)
{
    const uint64_t sign  = (uint64_t)1u << ((8u * _bytes) - 1u);
    const int64_t  below = (int64_t)(_bits & (sign - 1u));

    return ((_bits & sign) == 0u) ? below
                                  : (below - (int64_t)(sign - 1u)) - 1;
}

/**
 * @brief Reads a value whose marker alone says what it is: null, a boolean, a
 *        number, a UUID.
 *
 * @param[in,out] _reader  the reader, past the marker.
 * @param[in]     _marker  the marker.
 * @param[out]    _value   receives the value.
 * @return 0, or D_NEO4J_LAYER_PROTOCOL for a marker of anything else.
 */
static
int
d_internal_read_scalar(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _marker,
    struct dj_neo4j_value*           _value
)
{
    uint64_t bits = 0u;

    // an integer in the marker itself: 0 to 127, and -16 to -1
    if ( (_marker < 0x80u) ||
         (_marker >= 0xF0u) )
    {
        *_value = d_neo4j_value_integer((_marker < 0x80u)
                                            ? (int64_t)_marker
                                            : ((int64_t)_marker - 256));

        return 0;
    }

    if (_marker == MARKER_NULL)
    {
        *_value = d_neo4j_value_null();

        return 0;
    }

    if ( (_marker == MARKER_FALSE) ||
         (_marker == MARKER_TRUE) )
    {
        *_value = d_neo4j_value_boolean(_marker == MARKER_TRUE);

        return 0;
    }

    // an integer of one, two, four or eight bytes
    if ( (_marker >= MARKER_INT_8) &&
         (_marker <= MARKER_INT_64) )
    {
        const unsigned bytes = 1u << (_marker - MARKER_INT_8);

        if (!d_internal_read_number(_reader,
                                    bytes,
                                    &bits))
        {
            return D_NEO4J_LAYER_PROTOCOL;
        }

        *_value = d_neo4j_value_integer(d_internal_signed(bits,
                                                          bytes));

        return 0;
    }

    if ( (_marker == MARKER_FLOAT) &&
         (d_internal_read_number(_reader,
                                 8u,
                                 &bits)) )
    {
        double real = 0.0;

        memcpy(&real,
               &bits,
               sizeof(real));
        *_value = d_neo4j_value_float(real);

        return 0;
    }

    if (_marker == MARKER_UUID)
    {
        const unsigned char* const uuid = d_internal_read_bytes(_reader,
                                                                16u);

        if (uuid)
        {
            *_value = d_neo4j_value_uuid(uuid);

            return 0;
        }
    }

    return D_NEO4J_LAYER_PROTOCOL;
}

/**
 * @brief Moves a reader past a value without making it, however deep it nests.
 *
 * @param[in,out] _reader  the reader, at the value's marker.
 * @return `true`, or `false` for bytes that are no value.
 *
 * What is left to pass over is counted, not called for: a list adds its items,
 * a map two for each entry, a structure its fields. Each takes a byte at least,
 * so a count past the bytes that are left is refused, which also keeps the sum
 * from ever overflowing.
 */
static
bool
d_internal_skip_value(
    struct dj_internal_neo4j_reader* _reader
)
{
    struct dj_neo4j_value aside;  // filled before it is read
    uint64_t              left = 1u;

    while (left > 0u)
    {
        const unsigned char* const at   = d_internal_read_bytes(_reader,
                                                                1u);
        const unsigned             mark = (at) ? *at
                                               : 0u;
        const unsigned             high = mark & 0xF0u;
        size_t                     size = 0u;
        bool                       ok   = (at != NULL);

        --left;

        if ( (high == MARKER_TINY_STRING) ||
             ( (mark >= MARKER_STRING_8) &&
               (mark <= MARKER_STRING_32) ) )
        {
            ok = d_internal_read_size(_reader,
                                      mark,
                                      MARKER_TINY_STRING,
                                      MARKER_STRING_8,
                                      &size);
            (void)d_internal_read_bytes(_reader,
                                        size);
        }
        else if ( (high == MARKER_TINY_LIST) ||
                  ( (mark >= MARKER_LIST_8) &&
                    (mark <= MARKER_LIST_32) ) )
        {
            ok    = d_internal_read_size(_reader,
                                         mark,
                                         MARKER_TINY_LIST,
                                         MARKER_LIST_8,
                                         &size);
            left += size;
        }
        else if ( (high == MARKER_TINY_MAP) ||
                  ( (mark >= MARKER_MAP_8) &&
                    (mark <= MARKER_MAP_32) ) )
        {
            ok    = d_internal_read_size(_reader,
                                         mark,
                                         MARKER_TINY_MAP,
                                         MARKER_MAP_8,
                                         &size);
            left += (uint64_t)size * 2u;
        }
        else if ( (mark >= MARKER_BYTES_8) &&
                  (mark <= MARKER_BYTES_32) )
        {
            ok = d_internal_read_size(_reader,
                                      mark,
                                      0u,
                                      MARKER_BYTES_8,
                                      &size);
            (void)d_internal_read_bytes(_reader,
                                        size);
        }
        else if (high == MARKER_STRUCTURE)
        {
            ok    = (d_internal_read_bytes(_reader,
                                           1u) != NULL);
            left += mark & 0x0Fu;
        }
        else if (ok)
        {
            ok = (d_internal_read_scalar(_reader,
                                         mark,
                                         &aside) == 0);
        }

        if ( (!ok) ||
             (left > (uint64_t)(_reader->end - _reader->at)) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Reads a value by its marker.
 *
 * @param[in,out] _reader  the reader, at the marker.
 * @param[in]     _depth   the levels already open.
 * @param[out]    _value   receives the value.
 * @return as d_neo4j_internal_read_value, D_NEO4J_LAYER_TOO_DEEP whether the
 *         reader cuts or not.
 *
 * The marker's high half tells most types apart; what it does not is told by
 * the ranges of the sized ones.
 */
static
int
d_internal_read_marked(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _depth,
    struct dj_neo4j_value*           _value
)
{
    const unsigned char* const at = d_internal_read_bytes(_reader,
                                                          1u);

    if (!at)
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const unsigned marker = *at;
    const unsigned high   = marker & 0xF0u;

    if ( (high == MARKER_TINY_STRING) ||
         ( (marker >= MARKER_STRING_8) &&
           (marker <= MARKER_STRING_32) ) )
    {
        const char* text   = NULL;
        size_t      size   = 0u;
        const int   result = d_internal_read_text(_reader,
                                                  marker,
                                                  &text,
                                                  &size);

        *_value = d_neo4j_value_string_of(text,
                                          size);

        return result;
    }

    if ( (high == MARKER_TINY_LIST) ||
         ( (marker >= MARKER_LIST_8) &&
           (marker <= MARKER_LIST_32) ) )
    {
        return d_internal_read_list(_reader,
                                    marker,
                                    _depth,
                                    _value);
    }

    if ( (high == MARKER_TINY_MAP) ||
         ( (marker >= MARKER_MAP_8) &&
           (marker <= MARKER_MAP_32) ) )
    {
        return d_internal_read_map(_reader,
                                   marker,
                                   _depth,
                                   _value);
    }

    if ( (marker >= MARKER_BYTES_8) &&
         (marker <= MARKER_BYTES_32) )
    {
        return d_internal_read_blob(_reader,
                                    marker,
                                    _value);
    }

    if (high == MARKER_STRUCTURE)
    {
        _reader->at = at;

        return d_internal_read_structure_value(_reader,
                                               _depth,
                                               _value);
    }

    return d_internal_read_scalar(_reader,
                                  marker,
                                  _value);
}

/*
d_neo4j_internal_read_value
  A value's levels are counted from what is in the record, or in the answer's
map, which are at depth 0 themselves. A reader that cuts goes back to the start
of what is too deep, and passes over it.
*/
int
d_neo4j_internal_read_value(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _depth,
    struct dj_neo4j_value*           _value
)
{
    const unsigned char* const at     = _reader->at;
    const int                  result = d_internal_read_marked(_reader,
                                                               _depth,
                                                               _value);

    if ( (result != D_NEO4J_LAYER_TOO_DEEP) ||
         (!_reader->cuts) )
    {
        return result;
    }

    _reader->at = at;
    *_value     = d_neo4j_value_null();

    return (d_internal_skip_value(_reader)) ? 0
                                            : D_NEO4J_LAYER_PROTOCOL;
}

/*
d_neo4j_internal_read_structure
  A marker that counts the fields, and a tag.
*/
int
d_neo4j_internal_read_structure(
    struct dj_internal_neo4j_reader* _reader,
    unsigned*                        _tag,
    unsigned*                        _fields
)
{
    const unsigned char* const at = d_internal_read_bytes(_reader,
                                                          2u);

    if ( (!at) ||
         ((at[0] & 0xF0u) != MARKER_STRUCTURE) )
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    *_tag    = at[1];
    *_fields = at[0] & 0x0Fu;

    return 0;
}

// 2.3    Structures
//------------------------------------------------------------------------------
// D_INTERNAL_NEO4J_FIELDS_MAX
//   constant: the most fields a structure the layer reads has: a
// relationship's eight.
#define D_INTERNAL_NEO4J_FIELDS_MAX 8u

/**
 * @brief Whether a run of fields has the types it should.
 *
 * @param[in] _fields  the fields.
 * @param[in] _count   how many there are.
 * @param[in] _types   a letter for each there should be: i an integer, f a
 *                     float, s a text, l a list, m a map, b bytes.
 * @return `true` where they are as many, and each of its type.
 */
static
bool
d_internal_fields_are(
    const struct dj_neo4j_value* _fields,
    unsigned                     _count,
    const char*                  _types
)
{
    if (strlen(_types) != _count)
    {
        return false;
    }

    for (unsigned i = 0u; i < _count; ++i)
    {
        const enum dj_neo4j_type wanted =
            (_types[i] == 'i')   ? D_NEO4J_TYPE_INTEGER
            : (_types[i] == 'f') ? D_NEO4J_TYPE_FLOAT
            : (_types[i] == 's') ? D_NEO4J_TYPE_STRING
            : (_types[i] == 'l') ? D_NEO4J_TYPE_LIST
            : (_types[i] == 'm') ? D_NEO4J_TYPE_MAP
                                 : D_NEO4J_TYPE_BYTES;

        if (_fields[i].type != wanted)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Whether an integer fits the 32 bits a field of the layer's has.
 *
 * @param[in] _value  the integer.
 * @return `true` where it does.
 */
static
bool
d_internal_is_int32(
    const struct dj_neo4j_value* _value
)
{
    return ( (_value->as.integer >= -2147483647 - 1) &&
             (_value->as.integer <= 2147483647) );
}

/**
 * @brief Makes a node of its fields: id, labels, properties, element id.
 *
 * @param[in,out] _arena   the arena.
 * @param[in]     _fields  the fields.
 * @param[in]     _count   how many.
 * @param[out]    _value   receives a NODE.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_make_node(
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value*    _fields,
    unsigned                        _count,
    struct dj_neo4j_value*          _value
)
{
    if (!d_internal_fields_are(_fields,
                               _count,
                               "ilms"))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const size_t count = _fields[1].size;
    struct dj_neo4j_node* const node =
        (struct dj_neo4j_node*)d_neo4j_internal_arena_take(_arena,
                                                           1u,
                                                           sizeof(*node));
    const char** const labels =
        (const char**)d_neo4j_internal_arena_take(_arena,
                                                  count,
                                                  sizeof(*labels));

    if ( (!node) ||
         (!labels) )
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    for (size_t i = 0u; i < count; ++i)
    {
        if (_fields[1].as.items[i].type != D_NEO4J_TYPE_STRING)
        {
            return D_NEO4J_LAYER_PROTOCOL;
        }

        labels[i] = _fields[1].as.items[i].as.text;
    }

    node->id          = _fields[0].as.integer;
    node->element_id  = _fields[3].as.text;
    node->label_count = count;
    node->labels      = (count == 0u) ? NULL
                                      : labels;
    node->properties  = _fields[2];

    _value->type    = D_NEO4J_TYPE_NODE;
    _value->as.node = node;

    return 0;
}

/**
 * @brief Makes a relationship of its fields: its id and its nodes', its type,
 *        its properties, its element id and its nodes'.
 *
 * @param[in,out] _arena   the arena.
 * @param[in]     _fields  the fields.
 * @param[in]     _count   how many.
 * @param[out]    _value   receives a RELATIONSHIP.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_make_relationship(
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value*    _fields,
    unsigned                        _count,
    struct dj_neo4j_value*          _value
)
{
    if (!d_internal_fields_are(_fields,
                               _count,
                               "iiismsss"))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    struct dj_neo4j_relationship* const made =
        (struct dj_neo4j_relationship*)d_neo4j_internal_arena_take(
                                           _arena,
                                           1u,
                                           sizeof(*made));

    if (!made)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    made->id               = _fields[0].as.integer;
    made->start_id         = _fields[1].as.integer;
    made->end_id           = _fields[2].as.integer;
    made->type             = _fields[3].as.text;
    made->properties       = _fields[4];
    made->element_id       = _fields[5].as.text;
    made->start_element_id = _fields[6].as.text;
    made->end_element_id   = _fields[7].as.text;

    _value->type            = D_NEO4J_TYPE_RELATIONSHIP;
    _value->as.relationship = made;

    return 0;
}

/**
 * @brief Makes a relationship that does not yet know its nodes, as a path
 *        holds them: its id, its type, its properties, its element id.
 *
 * @param[in,out] _arena   the arena.
 * @param[in]     _fields  the fields.
 * @param[in]     _count   how many.
 * @param[out]    _value   receives a RELATIONSHIP, its nodes' ids NULL.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_make_unbound(
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value*    _fields,
    unsigned                        _count,
    struct dj_neo4j_value*          _value
)
{
    struct dj_neo4j_value whole[8];  // filled before it is read

    if (!d_internal_fields_are(_fields,
                               _count,
                               "isms"))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    // as one whose nodes are named nowhere
    whole[0] = _fields[0];
    whole[1] = d_neo4j_value_integer(-1);
    whole[2] = whole[1];
    whole[3] = _fields[1];
    whole[4] = _fields[2];
    whole[5] = _fields[3];
    whole[6] = d_neo4j_value_string_of(NULL,
                                       0u);
    whole[7] = whole[6];

    return d_internal_make_relationship(_arena,
                                        whole,
                                        8u,
                                        _value);
}

/**
 * @brief Walks a path's indices, putting each relationship between its nodes.
 *
 * @param[in]     _fields  the path's nodes, its relationships and its indices.
 * @param[out]    _nodes   receives the nodes, in the order walked.
 * @param[out]    _links   receives the relationships.
 * @param[in]     _length  how many relationships are walked.
 * @return `true`, or `false` for an index that is none.
 *
 * The indices come in pairs, a relationship's and a node's. A relationship's
 * counts from 1, and is negative where it is walked against its direction; a
 * node's counts from 0. The relationships are the arena's, made a moment ago,
 * so they may be written to: each is told its nodes the first time, and again,
 * the same, each time it is walked.
 */
static
bool
d_internal_walk(
    const struct dj_neo4j_value*         _fields,
    const struct dj_neo4j_node**         _nodes,
    const struct dj_neo4j_relationship** _links,
    size_t                               _length
)
{
    const struct dj_neo4j_value* const indices = _fields[2].as.items;

    for (size_t i = 0u; i < _length; ++i)
    {
        const int64_t link = indices[2u * i].as.integer;
        const int64_t node = indices[(2u * i) + 1u].as.integer;
        const int64_t at   = (link < 0) ? -(link + 1)
                                        : (link - 1);

        if ( (link == 0)                        ||
             ((uint64_t)at >= _fields[1].size)  ||
             (node < 0)                         ||
             ((uint64_t)node >= _fields[0].size) )
        {
            return false;
        }

        struct dj_neo4j_relationship* const walked =
            (struct dj_neo4j_relationship*)_fields[1].as.items[at]
                .as.relationship;
        const struct dj_neo4j_node* const next =
            _fields[0].as.items[node].as.node;
        const struct dj_neo4j_node* const start = (link < 0) ? next
                                                             : _nodes[i];
        const struct dj_neo4j_node* const end   = (link < 0) ? _nodes[i]
                                                             : next;

        walked->start_id         = start->id;
        walked->start_element_id = start->element_id;
        walked->end_id           = end->id;
        walked->end_element_id   = end->element_id;

        _links[i]     = walked;
        _nodes[i + 1] = next;
    }

    return true;
}

/**
 * @brief Makes a path of its fields: the nodes in it, the relationships, and
 *        the order they are walked in.
 *
 * @param[in,out] _arena   the arena.
 * @param[in]     _fields  the fields.
 * @param[in]     _count   how many.
 * @param[out]    _value   receives a PATH.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_make_path(
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value*    _fields,
    unsigned                        _count,
    struct dj_neo4j_value*          _value
)
{
    // each list holds one type, and the walk begins at the first node
    bool right = ( (d_internal_fields_are(_fields,
                                          _count,
                                          "lll"))  &&
                   (_fields[0].size != 0u)         &&
                   ((_fields[2].size % 2u) == 0u) );

    for (size_t i = 0u;
         ( (right) &&
           (i < _fields[0].size) );
         ++i)
    {
        right = (_fields[0].as.items[i].type == D_NEO4J_TYPE_NODE);
    }

    for (size_t i = 0u;
         ( (right) &&
           (i < _fields[1].size) );
         ++i)
    {
        right = (_fields[1].as.items[i].type == D_NEO4J_TYPE_RELATIONSHIP);
    }

    for (size_t i = 0u;
         ( (right) &&
           (i < _fields[2].size) );
         ++i)
    {
        right = (_fields[2].as.items[i].type == D_NEO4J_TYPE_INTEGER);
    }

    if (!right)
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const size_t length = _fields[2].size / 2u;
    struct dj_neo4j_path* const path =
        (struct dj_neo4j_path*)d_neo4j_internal_arena_take(_arena,
                                                           1u,
                                                           sizeof(*path));
    const struct dj_neo4j_node** const nodes =
        (const struct dj_neo4j_node**)d_neo4j_internal_arena_take(
                                          _arena,
                                          length + 1u,
                                          sizeof(*nodes));
    const struct dj_neo4j_relationship** const links =
        (const struct dj_neo4j_relationship**)d_neo4j_internal_arena_take(
                                                  _arena,
                                                  length,
                                                  sizeof(*links));

    if ( (!path)   ||
         (!nodes)  ||
         (!links) )
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    nodes[0] = _fields[0].as.items[0].as.node;

    if (!d_internal_walk(_fields,
                         nodes,
                         links,
                         length))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    path->length        = length;
    path->nodes         = nodes;
    path->relationships = (length == 0u) ? NULL
                                         : links;

    _value->type    = D_NEO4J_TYPE_PATH;
    _value->as.path = path;

    return 0;
}

/**
 * @brief Makes a vector of its fields: its type's marker, and its numbers.
 *
 * @param[in,out] _arena   the arena.
 * @param[in]     _fields  the fields.
 * @param[in]     _count   how many.
 * @param[out]    _value   receives a VECTOR.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_make_vector(
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value*    _fields,
    unsigned                        _count,
    struct dj_neo4j_value*          _value
)
{
    size_t type = 0u;

    if ( (!d_internal_fields_are(_fields,
                                 _count,
                                 "bb")) ||
         (_fields[0].size != 1u) )
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const unsigned char marker = *(const unsigned char*)_fields[0].as.bytes;

    while ( (type < sizeof(dj_internal_vector_marker)) &&
            (dj_internal_vector_marker[type] != marker) )
    {
        ++type;
    }

    const size_t size =
        d_neo4j_vector_type_size((enum dj_neo4j_vector_type)type);

    if ( (size == 0u) ||
         ((_fields[1].size % size) != 0u) )
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const size_t               count = _fields[1].size / size;
    const unsigned char* const from  =
        (const unsigned char*)_fields[1].as.bytes;
    unsigned char* const       to    =
        (unsigned char*)d_neo4j_internal_arena_take(_arena,
                                                    count,
                                                    size);

    if (!to)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    // each number out of the wire's order and into this machine's
    for (size_t i = 0u; i < count; ++i)
    {
        uint64_t number = 0u;

        for (size_t j = 0u; j < size; ++j)
        {
            number = (number << 8) | from[(i * size) + j];
        }

        const uint8_t  one  = (uint8_t)number;
        const uint16_t two  = (uint16_t)number;
        const uint32_t four = (uint32_t)number;

        memcpy(to + (i * size),
               (size == 1u)   ? (const void*)&one
               : (size == 2u) ? (const void*)&two
               : (size == 4u) ? (const void*)&four
                              : (const void*)&number,
               size);
    }

    *_value = d_neo4j_value_vector((enum dj_neo4j_vector_type)type,
                                   to,
                                   count);

    return 0;
}

/**
 * @brief Makes what stands for a value the server could not send: its type's
 *        name, the version that has it, and a map that may say more.
 *
 * @param[in,out] _arena   the arena.
 * @param[in]     _fields  the fields.
 * @param[in]     _count   how many.
 * @param[out]    _value   receives an UNSUPPORTED.
 * @return as d_neo4j_internal_read_value.
 */
static
int
d_internal_make_unsupported(
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value*    _fields,
    unsigned                        _count,
    struct dj_neo4j_value*          _value
)
{
    if (!d_internal_fields_are(_fields,
                               _count,
                               "siim"))
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const struct dj_neo4j_value* const message = d_neo4j_value_find(&_fields[3],
                                                                    "message");
    struct dj_neo4j_unsupported* const made =
        (struct dj_neo4j_unsupported*)d_neo4j_internal_arena_take(
                                          _arena,
                                          1u,
                                          sizeof(*made));

    if (!made)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    made->name    = _fields[0].as.text;
    made->major   = _fields[1].as.integer;
    made->minor   = _fields[2].as.integer;
    made->message = ( (message) &&
                      (message->type == D_NEO4J_TYPE_STRING) )
                        ? message->as.text
                        : "";

    _value->type           = D_NEO4J_TYPE_UNSUPPORTED;
    _value->as.unsupported = made;

    return 0;
}

/**
 * @brief Makes a date, a time or a duration of its fields.
 *
 * @param[in]  _tag     the structure's tag.
 * @param[in]  _fields  the fields.
 * @param[in]  _count   how many.
 * @param[out] _value   receives the value.
 * @return 0, or D_NEO4J_LAYER_PROTOCOL for fields that are not the tag's, or a
 *         tag that is none of these.
 */
static
int
d_internal_make_time(
    unsigned                     _tag,
    const struct dj_neo4j_value* _fields,
    unsigned                     _count,
    struct dj_neo4j_value*       _value
)
{
    if ( (_tag == TAG_DATE) &&
         (d_internal_fields_are(_fields,
                                _count,
                                "i")) )
    {
        *_value = d_neo4j_value_date(_fields[0].as.integer);
    }
    else if ( (_tag == TAG_LOCAL_TIME) &&
              (d_internal_fields_are(_fields,
                                     _count,
                                     "i")) )
    {
        *_value = d_neo4j_value_local_time(_fields[0].as.integer);
    }
    else if ( (_tag == TAG_TIME)             &&
              (d_internal_fields_are(_fields,
                                     _count,
                                     "ii"))  &&
              (d_internal_is_int32(&_fields[1])) )
    {
        *_value = d_neo4j_value_time(_fields[0].as.integer,
                                     (int32_t)_fields[1].as.integer);
    }
    else if ( (_tag == TAG_LOCAL_DATE_TIME)  &&
              (d_internal_fields_are(_fields,
                                     _count,
                                     "ii"))  &&
              (d_internal_is_int32(&_fields[1])) )
    {
        *_value = d_neo4j_value_local_date_time(_fields[0].as.integer,
                                                (int32_t)_fields[1].as.integer);
    }
    else if ( (_tag == TAG_DATE_TIME)             &&
              (d_internal_fields_are(_fields,
                                     _count,
                                     "iii"))      &&
              (d_internal_is_int32(&_fields[1]))  &&
              (d_internal_is_int32(&_fields[2])) )
    {
        *_value = d_neo4j_value_date_time(_fields[0].as.integer,
                                          (int32_t)_fields[1].as.integer,
                                          (int32_t)_fields[2].as.integer,
                                          NULL);
    }
    else if ( (_tag == TAG_DATE_TIME_ZONE)    &&
              (d_internal_fields_are(_fields,
                                     _count,
                                     "iis"))  &&
              (d_internal_is_int32(&_fields[1])) )
    {
        *_value = d_neo4j_value_date_time(_fields[0].as.integer,
                                          (int32_t)_fields[1].as.integer,
                                          0,
                                          _fields[2].as.text);
    }
    else if ( (_tag == TAG_DURATION)           &&
              (d_internal_fields_are(_fields,
                                     _count,
                                     "iiii"))  &&
              (d_internal_is_int32(&_fields[3])) )
    {
        *_value = d_neo4j_value_duration(_fields[0].as.integer,
                                         _fields[1].as.integer,
                                         _fields[2].as.integer,
                                         (int32_t)_fields[3].as.integer);
    }
    else
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    return 0;
}

/**
 * @brief Makes a point of its fields: its SRID and its coordinates.
 *
 * @param[in]  _tag     the structure's tag.
 * @param[in]  _fields  the fields.
 * @param[in]  _count   how many.
 * @param[out] _value   receives a POINT.
 * @return 0, or D_NEO4J_LAYER_PROTOCOL.
 */
static
int
d_internal_make_point(
    unsigned                     _tag,
    const struct dj_neo4j_value* _fields,
    unsigned                     _count,
    struct dj_neo4j_value*       _value
)
{
    const bool solid = (_tag == TAG_POINT_3D);

    if ( (!d_internal_fields_are(_fields,
                                 _count,
                                 (solid) ? "ifff"
                                         : "iff")) ||
         (!d_internal_is_int32(&_fields[0])) )
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    *_value = (solid) ? d_neo4j_value_point_3d((int32_t)_fields[0].as.integer,
                                               _fields[1].as.real,
                                               _fields[2].as.real,
                                               _fields[3].as.real)
                      : d_neo4j_value_point((int32_t)_fields[0].as.integer,
                                            _fields[1].as.real,
                                            _fields[2].as.real);

    return 0;
}

/**
 * @brief Makes the value a structure's tag and fields say.
 *
 * @param[in,out] _arena   where what the value points at goes.
 * @param[in]     _tag     the structure's tag.
 * @param[in]     _fields  its fields.
 * @param[in]     _count   how many.
 * @param[out]    _value   receives the value.
 * @return 0; D_NEO4J_LAYER_PROTOCOL for a tag that is no value's, or fields
 *         that are not its; or D_NEO4J_LAYER_NO_MEMORY.
 */
static
int
d_internal_make_structure(
    struct dj_internal_neo4j_arena* _arena,
    unsigned                        _tag,
    const struct dj_neo4j_value*    _fields,
    unsigned                        _count,
    struct dj_neo4j_value*          _value
)
{
    // the graph's
    if (_tag == TAG_NODE)
    {
        return d_internal_make_node(_arena,
                                    _fields,
                                    _count,
                                    _value);
    }

    if (_tag == TAG_RELATIONSHIP)
    {
        return d_internal_make_relationship(_arena,
                                            _fields,
                                            _count,
                                            _value);
    }

    if (_tag == TAG_UNBOUND_RELATIONSHIP)
    {
        return d_internal_make_unbound(_arena,
                                       _fields,
                                       _count,
                                       _value);
    }

    if (_tag == TAG_PATH)
    {
        return d_internal_make_path(_arena,
                                    _fields,
                                    _count,
                                    _value);
    }

    // Bolt 6's
    if (_tag == TAG_VECTOR)
    {
        return d_internal_make_vector(_arena,
                                      _fields,
                                      _count,
                                      _value);
    }

    if (_tag == TAG_UNSUPPORTED)
    {
        return d_internal_make_unsupported(_arena,
                                           _fields,
                                           _count,
                                           _value);
    }

    // a place, or a time
    return ( (_tag == TAG_POINT_2D) ||
             (_tag == TAG_POINT_3D) )
               ? d_internal_make_point(_tag,
                                       _fields,
                                       _count,
                                       _value)
               : d_internal_make_time(_tag,
                                      _fields,
                                      _count,
                                      _value);
}

/*
d_internal_read_structure_value
  The fields first, whatever they are, and then the value they make: a structure
of fields that are not its tag's is refused there. One that is no level itself,
a date or a point, may stand on the last; its fields are counted all the same,
so that structures in structures have an end. A reader that cuts does not within
a structure, which without a part would be none: it cuts the whole.
*/
static
int
d_internal_read_structure_value(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _depth,
    struct dj_neo4j_value*           _value
)
{
    // filled before it is read
    struct dj_neo4j_value fields[D_INTERNAL_NEO4J_FIELDS_MAX];
    unsigned              tag    = 0u;
    unsigned              count  = 0u;
    int                   result = d_neo4j_internal_read_structure(_reader,
                                                                   &tag,
                                                                   &count);

    // no structure, or none that is a value
    if ( (result != 0) ||
         (count > D_INTERNAL_NEO4J_FIELDS_MAX) )
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    const bool nests = ( (tag == TAG_NODE)                  ||
                         (tag == TAG_RELATIONSHIP)          ||
                         (tag == TAG_UNBOUND_RELATIONSHIP)  ||
                         (tag == TAG_PATH) );
    const bool cuts  = _reader->cuts;

    if (_depth > (D_INTERNAL_NEO4J_DEPTH_MAX + ((nests) ? 0u : 1u)))
    {
        return D_NEO4J_LAYER_TOO_DEEP;
    }

    _reader->cuts = false;

    // its fields
    for (unsigned i = 0u;
         ( (i < count) &&
           (result == 0) );
         ++i)
    {
        result = d_neo4j_internal_read_value(_reader,
                                             _depth + 1u,
                                             &fields[i]);
    }

    _reader->cuts = cuts;
    *_value       = d_neo4j_value_null();

    return (result != 0) ? result
                         : d_internal_make_structure(_reader->arena,
                                                     tag,
                                                     fields,
                                                     count,
                                                     _value);
}


#endif  // D_INTERNAL_NEO4J == 1
