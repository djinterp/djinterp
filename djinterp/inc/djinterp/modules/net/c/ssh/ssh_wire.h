/*******************************************************************************
* djinterp [net]                                                      ssh_wire.h
*
* SSH wire encoding (RFC 4251 section 5): readers and writers for the
* byte, boolean, uint32, uint64, string, mpint, and name-list types that
* SFTP, the agent protocol, and key blobs are written in.
*   Readers are bounds-checked and writers grow as needed. Both fail
* stickily, so a whole packet can be parsed or built and checked once.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ssh/ssh_wire.h"
*     struct dj_ssh_reader r;
*     d_ssh_reader_init(&r, data, size);
*     ok = d_ssh_read_string(&r, &name, &length) &&
*          d_ssh_read_uint32(&r, &value) && d_ssh_reader_done(&r);
*   A failure sticks, so a whole packet is checked once; writers grow as needed
* and are freed with d_ssh_writer_free.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Where D_INTERNAL_NET_HAS_INT64 is 0,
* with no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ssh/ssh_wire.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Cursors
         1.  dj_ssh_reader
         2.  dj_ssh_writer
2.  ENCODING
    --------
    1.  Reading
    2.  Writing
    3.  Name-lists
*/

#ifndef DJINTERP_C_NET_SSH_WIRE_H
#define DJINTERP_C_NET_SSH_WIRE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../net_common.h"           // D_INTERNAL_NET_HAS_INT64
#include "../../config/c/cfg_net.h"  // D_INTERNAL_NET_REQUIRE_BACKENDS
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t,
                                                      // uint64_t


// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Cursors
//------------------------------------------------------------------------------
// 1.1.1
// dj_ssh_reader
//   struct: a bounds-checked cursor over a received buffer. Failure is
// sticky: once a read fails, every later read fails too and stores zero, so a
// parser can read a whole packet and test d_ssh_reader_done once. The buffer
// is borrowed and must outlive the reader and every view read from it.
struct dj_ssh_reader
{
    const unsigned char* data;      // the buffer; borrowed
    size_t               size;      // its length in bytes
    size_t               position;  // bytes consumed
    bool                 failed;    // a read failed; sticky
};

// 1.1.2
// dj_ssh_writer
//   struct: a growable buffer that encoded values are appended to. Failure
// is sticky in the same way: after an allocation or validation failure every
// later write fails, so a builder can test the last result, or `failed`, once.
struct dj_ssh_writer
{
    unsigned char* data;      // the encoded bytes; owned
    size_t         size;      // bytes written
    size_t         capacity;  // bytes allocated
    bool           failed;    // a write failed; sticky
};


//==============================================================================
// 2.  ENCODING
//==============================================================================
// RFC 4251 section 5: integers are big-endian; a string is a uint32 length and
// that many bytes; an mpint is a string holding a minimal two's-complement
// integer; a name-list is a string of comma-separated, non-empty,
// printable-ASCII names.

// 2.1    Reading
//------------------------------------------------------------------------------
/**
 * @brief Starts a reader over a received buffer.
 *
 * @param[out] _reader  the reader to initialize.
 * @param[in]  _data    the buffer, borrowed; may be `NULL` when `_size` is 0.
 * @param[in]  _size    its length in bytes.
 */
void
d_ssh_reader_init(
    struct dj_ssh_reader* _reader,
    const void*           _data,
    size_t                _size
);

// d_ssh_read_*
//   Each reads one value at the cursor and returns true; or returns false,
// stores zero (or an empty view), and marks the reader failed when the reader
// had already failed, an argument is NULL, the buffer ends first, or the value
// is malformed. A boolean is any nonzero byte. A string is a view into the
// buffer, not a copy. An mpint is its two's-complement bytes as sent, with
// `_negative` set from the top bit; one with a superfluous leading 0x00 or
// 0xFF byte is malformed, and zero is the empty view. A name-list is refused
// if it holds an empty name or a byte outside printable US-ASCII.
/**
 * @brief Reads a byte at the cursor.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _value   the byte.
 * @return true if read; false, the value zeroed and the reader marked failed,
 *         when the reader had already failed, an argument is NULL, or the
 *         buffer ends first.
 */
D_NODISCARD
bool
d_ssh_read_byte(
    struct dj_ssh_reader* _reader,
    uint8_t*              _value
);

/**
 * @brief Reads a boolean at the cursor: any nonzero byte is true.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _value   the boolean.
 * @return true if read; false, the value zeroed and the reader marked failed,
 *         when the reader had already failed, an argument is NULL, or the
 *         buffer ends first.
 */
D_NODISCARD
bool
d_ssh_read_boolean(
    struct dj_ssh_reader* _reader,
    bool*                 _value
);

/**
 * @brief Reads a big-endian uint32 at the cursor.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _value   the value.
 * @return true if read; false, the value zeroed and the reader marked failed,
 *         when the reader had already failed, an argument is NULL, or the
 *         buffer ends first.
 */
D_NODISCARD
bool
d_ssh_read_uint32(
    struct dj_ssh_reader* _reader,
    uint32_t*             _value
);

/**
 * @brief Reads a big-endian uint64 at the cursor.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _value   the value.
 * @return true if read; false, the value zeroed and the reader marked failed,
 *         when the reader had already failed, an argument is NULL, or the
 *         buffer ends first.
 */
D_NODISCARD
bool
d_ssh_read_uint64(
    struct dj_ssh_reader* _reader,
    uint64_t*             _value
);

/**
 * @brief Reads a string at the cursor, as a view into the buffer.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _data    the string's bytes, not a copy; NULL-free views stay
 *                         valid while the buffer does.
 * @param[out]    _size    how many.
 * @return true if read; false, the value zeroed and the reader marked failed,
 *         when the reader had already failed, an argument is NULL, or the
 *         buffer ends first, its length past what remains included.
 */
D_NODISCARD
bool
d_ssh_read_string(
    struct dj_ssh_reader* _reader,
    const unsigned char** _data,
    size_t*               _size
);

/**
 * @brief Reads an mpint at the cursor: its two's-complement bytes as sent.
 *
 * @param[in,out] _reader    the reader.
 * @param[out]    _bytes     the bytes, a view into the buffer; empty for zero.
 * @param[out]    _size      how many.
 * @param[out]    _negative  whether the top bit was set.
 * @return true if read; false, the value zeroed and the reader marked failed,
 *         when the reader had already failed, an argument is NULL, or the
 *         buffer ends first, or the value has a superfluous leading 0x00 or
 *         0xFF byte.
 */
D_NODISCARD
bool
d_ssh_read_mpint(
    struct dj_ssh_reader* _reader,
    const unsigned char** _bytes,
    size_t*               _size,
    bool*                 _negative
);

/**
 * @brief Reads a name-list at the cursor, as a view into the buffer.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _list    the list, not NUL-terminated.
 * @param[out]    _length  its length.
 * @return true if read; false, the value zeroed and the reader marked failed,
 *         when the reader had already failed, an argument is NULL, or the
 *         buffer ends first, or the list holds an empty name or a byte outside
 *         printable US-ASCII.
 */
D_NODISCARD
bool
d_ssh_read_name_list(
    struct dj_ssh_reader* _reader,
    const char**          _list,
    size_t*               _length
);

// reader queries
//   d_ssh_reader_remaining is the number of unread bytes (0 once failed);
// d_ssh_reader_done is true when nothing failed and every byte was read.
/**
 * @brief Counts a reader's unread bytes.
 *
 * @param[in] _reader  the reader.
 * @return the count; 0 once it has failed, and for NULL.
 */
D_NODISCARD
size_t
d_ssh_reader_remaining(
    const struct dj_ssh_reader* _reader
);

/**
 * @brief Whether a reader read every byte and nothing failed.
 *
 * @param[in] _reader  the reader.
 * @return true if so; false otherwise, trailing bytes included, and for NULL.
 */
D_NODISCARD
bool
d_ssh_reader_done(
    const struct dj_ssh_reader* _reader
);

// 2.2    Writing
//------------------------------------------------------------------------------
/**
 * @brief Starts an empty writer; allocates nothing until the first write.
 *
 * @param[out] _writer  the writer to initialize.
 */
void
d_ssh_writer_init(
    struct dj_ssh_writer* _writer
);

/**
 * @brief Frees a writer's buffer and leaves it empty and usable again.
 *
 * @param[in,out] _writer  the writer, or `NULL`.
 */
void
d_ssh_writer_free(
    struct dj_ssh_writer* _writer
);

// d_ssh_write_*
//   Each appends one value and returns true; or returns false, appending
// nothing, and marks the writer failed when the writer had already failed,
// an argument is invalid, or memory runs out. d_ssh_write_mpint takes a
// non-negative big-endian magnitude, strips its leading zeros, and prepends a
// 0x00 byte when the top bit is set. d_ssh_write_name_list takes a
// NUL-terminated list and refuses what d_ssh_read_name_list refuses.
// d_ssh_write_raw appends bytes with no length prefix.
/**
 * @brief Appends a byte.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the byte.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_byte(
    struct dj_ssh_writer* _writer,
    uint8_t               _value
);

/**
 * @brief Appends a boolean, 1 for true.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the boolean.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_boolean(
    struct dj_ssh_writer* _writer,
    bool                  _value
);

/**
 * @brief Appends a big-endian uint32.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the value.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_uint32(
    struct dj_ssh_writer* _writer,
    uint32_t              _value
);

/**
 * @brief Appends a big-endian uint64.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _value   the value.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_uint64(
    struct dj_ssh_writer* _writer,
    uint64_t              _value
);

/**
 * @brief Appends a string: its length, then its bytes.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _data    the bytes.
 * @param[in]     _size    how many.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_string(
    struct dj_ssh_writer* _writer,
    const void*           _data,
    size_t                _size
);

/**
 * @brief Appends a NUL-terminated text as a string.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _text    the text.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_cstring(
    struct dj_ssh_writer* _writer,
    const char*           _text
);

/**
 * @brief Appends a non-negative magnitude as an mpint.
 *
 * @param[in,out] _writer     the writer.
 * @param[in]     _magnitude  the magnitude, big-endian; its leading zeros are
 *                            stripped, and a 0x00 byte prepended when the top
 *                            bit is set.
 * @param[in]     _size       its size.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_mpint(
    struct dj_ssh_writer* _writer,
    const unsigned char*  _magnitude,
    size_t                _size
);

/**
 * @brief Appends a NUL-terminated name-list.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _list    the list.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out, or the list holds what d_ssh_read_name_list()
 *         refuses.
 */
D_NODISCARD
bool
d_ssh_write_name_list(
    struct dj_ssh_writer* _writer,
    const char*           _list
);

/**
 * @brief Appends bytes with no length prefix.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _data    the bytes, already encoded.
 * @param[in]     _size    how many.
 * @return true if appended; false, nothing appended and the writer marked
 *         failed, when the writer had already failed, an argument is invalid,
 *         or memory runs out.
 */
D_NODISCARD
bool
d_ssh_write_raw(
    struct dj_ssh_writer* _writer,
    const void*           _data,
    size_t                _size
);

/**
 * @brief Overwrites four already-written bytes with a uint32, such as a
 *        packet length reserved before its body was known.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _offset  where the four bytes start.
 * @param[in]     _value   the value to store.
 * @return `true`; or `false` if the writer has failed or the four bytes were
 *         never written. A failed patch does not mark the writer failed.
 */
D_NODISCARD
bool
d_ssh_writer_patch_uint32(
    struct dj_ssh_writer* _writer,
    size_t                _offset,
    uint32_t              _value
);

// 2.3    Name-lists
//------------------------------------------------------------------------------
/**
 * @brief Reports whether a name-list contains a name, compared exactly.
 *
 * @param[in] _list    the list; need not be NUL-terminated.
 * @param[in] _length  its length in bytes.
 * @param[in] _name    the NUL-terminated name to look for.
 * @return `true` if one of the comma-separated names equals `_name`;
 *         `false` otherwise or if an argument is `NULL`.
 */
D_NODISCARD
bool
d_ssh_name_list_contains(
    const char* _list,
    size_t      _length,
    const char* _name
);

D_EXTERN_C_END

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "ssh_wire.h: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_SSH_WIRE_H
