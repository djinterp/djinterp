/*******************************************************************************
* djinterp [text]                                                  text_intern.c
*
* Text interning: blocks of names, each name terminated, with its address,
* length and hash, and an open-addressed bucket array mapping a hash to a
* symbol.
*   A block is never moved or freed while the table lives, so a name's address
* is good for as long. The buckets double before they pass two thirds full,
* where linear probing starts to cluster, and a rehash reads no text: every
* symbol lands where its stored hash says.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/text_intern.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_intern.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, calloc, realloc, free
#include <string.h>  // memcpy, memcmp
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"     // d_ckd_add, d_ckd_mul
#include "../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a32_bytes
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, UINT32_MAX


// BLOCK_BYTES
//   constant: a block of names' usual size, its head included; a name too long
// for one takes a block of its own.
static const size_t BLOCK_BYTES = 4096u;

// dj_internal_text_block
//   struct: the head of a block of names, which follow it, each with its
// terminator.
struct dj_internal_text_block
{
    struct dj_internal_text_block* next;      // the block made before it
    size_t                         used;      // bytes of names in it
    size_t                         capacity;  // and room for them
};

// dj_text_intern
//   struct: the blocks of names, the one being filled first; per symbol its
// name's address, length and hash; and the bucket array mapping a hash to a
// symbol.
struct dj_text_intern
{
    struct dj_internal_text_block* blocks;
    const char**                   names;    // each terminated, in a block
    uint32_t*                      lengths;
    uint32_t*                      hashes;
    size_t                         count;
    size_t                         capacity;  // of names, lengths and hashes
    uint32_t*                      buckets;   // a symbol, or
                                              // D_TEXT_INTERN_NONE
    size_t                         bucket_mask;  // the bucket count less one;
                                                 // 0 before any
};

/**
 * @brief Doubles the bucket array (64 to start) and reinserts every symbol by
 *        its stored hash.
 *
 * @param[in,out] _table  the table.
 * @return true, or false when the array cannot grow.
 *
 * False, with the table as it was, when the array cannot grow.
 */
static
bool
d_internal_text_intern_rehash(
    struct dj_text_intern* _table
)
{
    size_t buckets = 64u;

    if ( (_table->bucket_mask != 0u) &&
         (d_ckd_mul(&buckets,
                    _table->bucket_mask + 1u,
                    2u)) )
    {
        return false;
    }

    size_t bytes;  // filled before it is read
    if (d_ckd_mul(&bytes,
                  buckets,
                  sizeof(uint32_t)))
    {
        return false;
    }

    uint32_t* grown = (uint32_t*)malloc(bytes);

    if (!grown)
    {
        return false;
    }

    for (size_t at = 0u; at < buckets; ++at)
    {
        grown[at] = D_TEXT_INTERN_NONE;
    }

    // every symbol lands where its stored hash says; no text is read
    for (size_t at = 0u; at < _table->count; ++at)
    {
        size_t slot = _table->hashes[at] & (buckets - 1u);

        while (grown[slot] != D_TEXT_INTERN_NONE)
        {
            slot = (slot + 1u) & (buckets - 1u);
        }

        grown[slot] = (uint32_t)at;
    }

    free(_table->buckets);
    _table->buckets     = grown;
    _table->bucket_mask = buckets - 1u;

    return true;
}

/**
 * @brief A name's bucket slot: its symbol's, or the empty one it would take.
 *
 * @param[in] _table   the table.
 * @param[in] _text    the name.
 * @param[in] _length  its length in bytes.
 * @param[in] _hash    its hash.
 * @return the slot's index.
 *
 * The table must have buckets.
 */
static
size_t
d_internal_text_intern_slot(
    const struct dj_text_intern* _table,
    const char*                  _text,
    size_t                       _length,
    uint32_t                     _hash
)
{
    size_t slot = _hash & _table->bucket_mask;

    while (_table->buckets[slot] != D_TEXT_INTERN_NONE)
    {
        const uint32_t symbol = _table->buckets[slot];

        // hash and length first: text is compared only on a likely match
        if ( (_table->hashes[symbol] == _hash)     &&
             (_table->lengths[symbol] == _length)  &&
             ( (_length == 0u) ||
               (memcmp(_table->names[symbol],
                       _text,
                       _length) == 0) ) )
        {
            return slot;
        }

        slot = (slot + 1u) & _table->bucket_mask;
    }

    return slot;
}

/**
 * @brief Room for one more symbol in the per-symbol arrays.
 *
 * @param[in,out] _table  the table.
 * @return true, or false without memory.
 *
 * Each array is kept as soon as it has grown, so a failure part way leaves the
 * table whole.
 */
static
bool
d_internal_text_intern_reserve(
    struct dj_text_intern* _table
)
{
    size_t grown = 64u;

    if (_table->count < _table->capacity)
    {
        return true;
    }

    size_t bytes;       // filled before it is read
    size_t name_bytes;  // filled before it is read
    if ( ( (_table->capacity != 0u) &&
           (d_ckd_mul(&grown,
                      _table->capacity,
                      2u)) )            ||
         (d_ckd_mul(&bytes,
                    grown,
                    sizeof(uint32_t)))  ||
         (d_ckd_mul(&name_bytes,
                    grown,
                    sizeof(const char*))) )
    {
        return false;
    }

    const char** names = (const char**)realloc((void*)_table->names,
                                               name_bytes);

    if (!names)
    {
        return false;
    }

    _table->names = names;

    uint32_t* array = (uint32_t*)realloc(_table->lengths,
                                         bytes);

    if (!array)
    {
        return false;
    }

    _table->lengths = array;
    array           = (uint32_t*)realloc(_table->hashes,
                                         bytes);

    if (!array)
    {
        return false;
    }

    _table->hashes   = array;
    _table->capacity = grown;

    return true;
}

/**
 * @brief A block with room for a name and its terminator: the one being
 *        filled, or a new one.
 *
 * @param[in,out] _table   the table.
 * @param[in]     _needed  how many bytes, at least 1.
 * @return the block, the name's bytes not yet counted as used; NULL without
 *         memory.
 *
 * A name longer than a block's usual room takes a block of its own, put behind
 * the one being filled, whose room is not lost to it.
 */
static
struct dj_internal_text_block*
d_internal_text_intern_room(
    struct dj_text_intern* _table,
    size_t                 _needed
)
{
    struct dj_internal_text_block* first = _table->blocks;
    const size_t                   head  = sizeof(*first);
    const size_t                   usual = BLOCK_BYTES - head;

    // it fits the block being filled
    if ( (first) &&
         ((first->capacity - first->used) >= _needed) )
    {
        return first;
    }

    const size_t capacity = (_needed > usual) ? _needed : usual;
    size_t       bytes;  // filled before it is read

    if (d_ckd_add(&bytes,
                  head,
                  capacity))
    {
        return NULL;
    }

    struct dj_internal_text_block* made =
        (struct dj_internal_text_block*)malloc(bytes);

    if (!made)
    {
        return NULL;
    }

    made->used     = 0u;
    made->capacity = capacity;

    // a block of one long name goes behind the one with room left
    if ( (first) &&
         (_needed > usual) )
    {
        made->next  = first->next;
        first->next = made;
    }
    else
    {
        made->next     = first;
        _table->blocks = made;
    }

    return made;
}

/*
d_text_intern_new
  An empty table, allocated zeroed.
*/
struct dj_text_intern*
d_text_intern_new(void)
{
    return (struct dj_text_intern*)calloc(1u,
                                          sizeof(struct dj_text_intern));
}

/*
d_text_intern_free
  Accepts NULL, as free does.
*/
void
d_text_intern_free(
    struct dj_text_intern* _table
)
{
    if (!_table)
    {
        return;
    }

    // each block, and its names with it
    while (_table->blocks)
    {
        struct dj_internal_text_block* next = _table->blocks->next;

        free(_table->blocks);
        _table->blocks = next;
    }

    free((void*)_table->names);
    free(_table->lengths);
    free(_table->hashes);
    free(_table->buckets);
    free(_table);

    return;
}

/*
d_text_intern_add
  Finds the name, or adds it: the buckets first, so that the slot found is
the one the name takes; then room for one more symbol and its text. A block
keeps a terminator after each name, so d_text_intern_text can give a C string.
A name whose length or number would not fit in 32 bits is refused:
D_TEXT_INTERN_NONE is the one number no name may have.
*/
uint32_t
d_text_intern_add(
    struct dj_text_intern* _table,
    const char*            _text,
    size_t                 _length
)
{
    // parameter validation first
    if ( (!_table) ||
         (!_text) )
    {
        return D_TEXT_INTERN_NONE;
    }

    if ( (_table->bucket_mask == 0u) &&
         (!d_internal_text_intern_rehash(_table)) )
    {
        return D_TEXT_INTERN_NONE;
    }

    uint32_t hash = d_hash_fnv1a32_bytes(D_HASH_FNV1A32_BASIS,
                                         _text,
                                         _length);
    size_t   slot = d_internal_text_intern_slot(_table,
                                                _text,
                                                _length,
                                                hash);

    if (_table->buckets[slot] != D_TEXT_INTERN_NONE)
    {
        return _table->buckets[slot];
    }

    size_t needed;  // filled before it is read
    // a new name: its number and its length must fit 32 bits
    if ( (_table->count >= (size_t)(D_TEXT_INTERN_NONE - 1u))  ||
         (_length >= (size_t)UINT32_MAX)                       ||
         (d_ckd_add(&needed,
                    _length,
                    1u)) )
    {
        return D_TEXT_INTERN_NONE;
    }

    // two thirds full is where linear probing starts to cluster
    if ( ((_table->count + 1u) * 3u) > ((_table->bucket_mask + 1u) * 2u) )
    {
        if (!d_internal_text_intern_rehash(_table))
        {
            return D_TEXT_INTERN_NONE;
        }

        slot = d_internal_text_intern_slot(_table,
                                           _text,
                                           _length,
                                           hash);
    }

    struct dj_internal_text_block* block =
        (d_internal_text_intern_reserve(_table))
            ? d_internal_text_intern_room(_table,
                                          needed)
            : NULL;

    if (!block)
    {
        return D_TEXT_INTERN_NONE;
    }

    uint32_t symbol = (uint32_t)_table->count;
    char*    name   = (char*)(block + 1) + block->used;

    if (_length > 0u)
    {
        memcpy(name,
               _text,
               _length);
    }

    name[_length]           = '\0';
    _table->names[symbol]   = name;
    _table->lengths[symbol] = (uint32_t)_length;
    _table->hashes[symbol]  = hash;
    _table->buckets[slot]   = symbol;
    block->used            += needed;
    ++_table->count;

    return symbol;
}

/*
d_text_intern_find
  The same probe as an add, with nothing added on a miss.
*/
uint32_t
d_text_intern_find(
    const struct dj_text_intern* _table,
    const char*                  _text,
    size_t                       _length
)
{
    if ( (!_table)  ||
         (!_text)   ||
         (_table->bucket_mask == 0u) )
    {
        return D_TEXT_INTERN_NONE;
    }

    return _table->buckets[d_internal_text_intern_slot(
                               _table,
                               _text,
                               _length,
                               d_hash_fnv1a32_bytes(D_HASH_FNV1A32_BASIS,
                                                    _text,
                                                    _length))];
}

/*
d_text_intern_text
  "" rather than NULL for an unknown symbol, so that a caller printing a name
never has to guard.
*/
const char*
d_text_intern_text(
    const struct dj_text_intern* _table,
    uint32_t                     _symbol
)
{
    if ( (!_table) ||
         ((size_t)_symbol >= _table->count) )
    {
        return "";
    }

    return _table->names[_symbol];
}

/*
d_text_intern_length
  0 for an unknown symbol, as its text is "".
*/
size_t
d_text_intern_length(
    const struct dj_text_intern* _table,
    uint32_t                     _symbol
)
{
    if ( (!_table) ||
         ((size_t)_symbol >= _table->count) )
    {
        return 0u;
    }

    return (size_t)_table->lengths[_symbol];
}

/*
d_text_intern_count
  Symbols are dense, so this is also one past the largest.
*/
size_t
d_text_intern_count(
    const struct dj_text_intern* _table
)
{
    return (_table) ? _table->count : 0u;
}
