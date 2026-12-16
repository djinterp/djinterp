/*******************************************************************************
* djinterp [utility]                                                    dvalue.c
*
* The tagged value dvalue.h declares.
*   A list is an array of values. A table is an array of entries in the order
* their keys were first inserted, with a hash index over it; a deleted key
* leaves a dead entry, so no other entry moves, and dead entries are squeezed
* out only when the array must grow. Each entry carries a sequence number that
* rises with every insertion, and a walk's cursor is the number it wants next,
* so a walk survives the squeeze: a key deleted during it is skipped, and one
* inserted is reached.
*
*   Nothing here recurses on C's stack. Freeing and copying keep their stack in
* the containers themselves, through a link every container begins with, so
* freeing never needs memory and copying needs none but the copy's own.
* Comparing keeps a stack of its own, small in the frame and grown on the heap.
*
*
* path:      /src/djinterp/c/util/dvalue.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "../../../../inc/djinterp/c/util/dvalue.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // malloc, realloc, free
#include <string.h>   // memcpy, memcmp, memmove, memset
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX, uint64_t,
                                                       // UINT64_C

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  THE CONTAINERS
//==============================================================================

// a slot of a table's index that once held an entry
#define D_VALUE_INTERNAL_DEAD  SIZE_MAX

// the frames a comparison keeps in its own frame before it takes the heap's
#define D_VALUE_INTERNAL_FRAMES  32u

/*
dj_value_internal_box
  struct: what every list and table begins with: its kind, and a link that
freeing and copying use as their stack.
*/
struct dj_value_internal_box
{
    struct dj_value_internal_box* next;   // the next container waiting
    bool                          table;  // a table; else a list
};

struct dj_value_list
{
    struct dj_value_internal_box box;        // first, so a box is the list
    struct dj_value*             items;
    size_t                       count;
    size_t                       capacity;
    const struct dj_value_list*  copy_from;  // while d_value_copy fills it
};

/*
dj_value_internal_entry
  struct: one key of a table and its value. A dead entry holds neither.
*/
struct dj_value_internal_entry
{
    char*           key;     // NUL-terminated, for C's sake
    size_t          length;  // the bytes before the NUL
    size_t          hash;
    size_t          seq;     // rises with every insertion
    bool            live;
    struct dj_value value;
};

struct dj_value_table
{
    struct dj_value_internal_box    box;        // first, so a box is the table
    struct dj_value_internal_entry* entries;    // in the order first inserted
    size_t                          used;       // entries live and dead
    size_t                          live;
    size_t                          capacity;   // entries allocated
    size_t*                         slots;      // 0, dead, or entry + 1
    size_t                          slot_count; // a power of two, or 0
    size_t                          dead_slots;
    size_t                          next_seq;
    const struct dj_value_table*    copy_from;  // while d_value_copy fills it
};


//==============================================================================
// 2.  FILE-LOCAL HELPERS
//==============================================================================

/**
 * @brief Whether bytes are UTF-8 as RFC 3629 has it: no overlong form, no
 *        surrogate, nothing past U+10FFFF.
 *
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @return true when they are UTF-8, else false.
 *
 * NUL is a character like any other.
 */
static
bool
d_value_internal_utf8(
    const unsigned char* _bytes,
    size_t               _length
)
{
    size_t at = 0u;

    while (at < _length)
    {
        const unsigned char lead = _bytes[at];
        size_t              more = 0u;
        unsigned char       low  = 0x80u;
        unsigned char       high = 0xBFu;

        // one byte
        if (lead < 0x80u)
        {
            ++at;

            continue;
        }

        // the lead byte says how many follow, and bounds the first of them
        if ( (lead >= 0xC2u) &&
             (lead <= 0xDFu) )
        {
            more = 1u;
        }
        else if ( (lead >= 0xE0u) &&
                  (lead <= 0xEFu) )
        {
            more = 2u;
            low  = (lead == 0xE0u) ? 0xA0u : 0x80u;  // no overlong form
            high = (lead == 0xEDu) ? 0x9Fu : 0xBFu;  // no surrogate
        }
        else if ( (lead >= 0xF0u) &&
                  (lead <= 0xF4u) )
        {
            more = 3u;
            low  = (lead == 0xF0u) ? 0x90u : 0x80u;  // no overlong form
            high = (lead == 0xF4u) ? 0x8Fu : 0xBFu;  // nothing past U+10FFFF
        }
        else
        {
            return false;
        }

        // the text ends inside the character
        if (_length - at <= more)
        {
            return false;
        }

        // the first continuation byte, bounded; the others, any
        if ( (_bytes[at + 1u] < low) ||
             (_bytes[at + 1u] > high) )
        {
            return false;
        }

        for (size_t i = 2u; i <= more; ++i)
        {
            if ( (_bytes[at + i] < 0x80u) ||
                 (_bytes[at + i] > 0xBFu) )
            {
                return false;
            }
        }

        at += more + 1u;
    }

    return true;
}

/**
 * @brief A copy of `_length` bytes with a NUL after them; NULL if memory ran
 *        out.
 *
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @return the copy, which the caller frees; NULL if memory ran out.
 */
static
char*
d_value_internal_dup(
    const void* _bytes,
    size_t      _length
)
{
    size_t bytes = 0u;
    char*  copy  = NULL;

    if (d_ckd_add(&bytes,
                  _length,
                  (size_t)1u))
    {
        return NULL;
    }

    copy = malloc(bytes);

    if (!copy)
    {
        return NULL;
    }

    if (_length > 0u)
    {
        memcpy(copy,
               _bytes,
               _length);
    }

    copy[_length] = '\0';

    return copy;
}

/**
 * @brief FNV-1a over a key's bytes, folded to size_t.
 *
 * @param[in] _key     the key.
 * @param[in] _length  how many bytes it has.
 * @return the hash.
 */
static
size_t
d_value_internal_hash(
    const char* _key,
    size_t      _length
)
{
    uint64_t hash = UINT64_C(14695981039346656037);

    for (size_t i = 0u; i < _length; ++i)
    {
        hash ^= (uint64_t)(unsigned char)_key[i];
        hash *= UINT64_C(1099511628211);
    }

    return (size_t)(hash ^ (hash >> 32));
}

/**
 * @brief An empty list with room for `_capacity` values; NULL if memory ran
 *        out.
 *
 * @param[in] _capacity  how many values it has room for.
 * @return the list; NULL if memory ran out.
 */
static
struct dj_value_list*
d_value_internal_list_new(
    size_t _capacity
)
{
    struct dj_value_list* list  = malloc(sizeof(*list));
    size_t                bytes = 0u;

    if (!list)
    {
        return NULL;
    }

    memset(list,
           0,
           sizeof(*list));
    list->box.table = false;

    if (_capacity > 0u)
    {
        if ( (d_ckd_mul(&bytes,
                        _capacity,
                        sizeof(struct dj_value))) ||
             ((list->items = malloc(bytes)) == NULL) )
        {
            free(list);

            return NULL;
        }

        list->capacity = _capacity;
    }

    return list;
}

/**
 * @brief An empty table with room for `_capacity` entries; NULL if memory ran
 *        out.
 *
 * @param[in] _capacity  how many entries it has room for.
 * @return the table; NULL if memory ran out.
 */
static
struct dj_value_table*
d_value_internal_table_new(
    size_t _capacity
)
{
    struct dj_value_table* table = malloc(sizeof(*table));
    size_t                 bytes = 0u;

    if (!table)
    {
        return NULL;
    }

    memset(table,
           0,
           sizeof(*table));
    table->box.table = true;

    if (_capacity > 0u)
    {
        if ( (d_ckd_mul(&bytes,
                        _capacity,
                        sizeof(struct dj_value_internal_entry))) ||
             ((table->entries = malloc(bytes)) == NULL) )
        {
            free(table);

            return NULL;
        }

        table->capacity = _capacity;
    }

    return table;
}

/**
 * @brief Frees what a scalar value holds; a container's box goes on `_pending`
 *        instead, for d_value_internal_free_tree to free.
 *
 * @param[in,out] _value    the value.
 * @param[in,out] _pending  the boxes still to free or fill; a box goes on its
 *                          front.
 *
 * The value is left as it was: its owner frees or forgets it.
 */
static
void
d_value_internal_release(
    struct dj_value*               _value,
    struct dj_value_internal_box** _pending
)
{
    struct dj_value_internal_box* box = NULL;

    switch (_value->tag)
    {
        case D_VALUE_TEXT:
            free(_value->as.text.data);
            break;

        case D_VALUE_BYTES:
            free(_value->as.bytes.data);
            break;

        case D_VALUE_LIST:
            box = &_value->as.list->box;
            break;

        case D_VALUE_TABLE:
            box = &_value->as.table->box;
            break;

        default:
            break;
    }

    if (box)
    {
        box->next = *_pending;
        *_pending = box;
    }

    return;
}

/**
 * @brief Frees a container and every container under it, a box at a time, with
 *        the boxes' own links for a stack: it needs no memory, and no depth of
 *        C's stack.
 *
 * @param[in,out] _root  the container's box.
 */
static
void
d_value_internal_free_tree(
    struct dj_value_internal_box* _root
)
{
    struct dj_value_internal_box* pending = _root;

    _root->next = NULL;

    while (pending)
    {
        struct dj_value_internal_box* box = pending;

        pending = box->next;

        // a table: its keys, its values, its arrays
        if (box->table)
        {
            struct dj_value_table* table = (struct dj_value_table*)box;

            for (size_t i = 0u; i < table->used; ++i)
            {
                if (table->entries[i].live)
                {
                    free(table->entries[i].key);
                    d_value_internal_release(&table->entries[i].value,
                                             &pending);
                }
            }

            free(table->entries);
            free(table->slots);
            free(table);
        }

        // a list: its values, its array
        else
        {
            struct dj_value_list* list = (struct dj_value_list*)box;

            for (size_t i = 0u; i < list->count; ++i)
            {
                d_value_internal_release(&list->items[i],
                                         &pending);
            }

            free(list->items);
            free(list);
        }
    }

    return;
}

/**
 * @brief Where a key's entry sits in a table's index: the slot's position, or
 *        SIZE_MAX when the key is not in the table.
 *
 * @param[in] _table   the table's store.
 * @param[in] _key     the key.
 * @param[in] _length  how many bytes it has.
 * @param[in] _hash    its hash.
 * @return the slot's position, or SIZE_MAX.
 */
static
size_t
d_value_internal_slot(
    const struct dj_value_table* _table,
    const char*                  _key,
    size_t                       _length,
    size_t                       _hash
)
{
    size_t mask = 0u;
    size_t at   = 0u;

    if (_table->slot_count == 0u)
    {
        return SIZE_MAX;
    }

    mask = _table->slot_count - 1u;
    at   = _hash & mask;

    // linear probing; the index is never full, so an empty slot ends it
    for (;;)
    {
        const size_t slot = _table->slots[at];

        if (slot == 0u)
        {
            return SIZE_MAX;
        }

        if (slot != D_VALUE_INTERNAL_DEAD)
        {
            const struct dj_value_internal_entry* entry =
                &_table->entries[slot - 1u];

            if ( (entry->hash == _hash)     &&
                 (entry->length == _length) &&
                 ( (_length == 0u) ||
                   (memcmp(entry->key,
                           _key,
                           _length) == 0) ) )
            {
                return at;
            }
        }

        at = (at + 1u) & mask;
    }
}

/**
 * @brief Builds a table's index anew over its live entries, with `_slot_count`
 *        slots, a power of two larger than them; false if memory ran out, the
 *        table then unchanged.
 *
 * @param[in,out] _table       the table's store.
 * @param[in]     _slot_count  how many slots, a power of two.
 * @return true, or false if memory ran out.
 */
static
bool
d_value_internal_index(
    struct dj_value_table* _table,
    size_t                 _slot_count
)
{
    size_t  bytes = 0u;
    size_t* slots = NULL;

    if (d_ckd_mul(&bytes,
                  _slot_count,
                  sizeof(size_t)))
    {
        return false;
    }

    slots = malloc(bytes);

    if (!slots)
    {
        return false;
    }

    memset(slots,
           0,
           bytes);

    for (size_t i = 0u; i < _table->used; ++i)
    {
        size_t at = 0u;

        if (!_table->entries[i].live)
        {
            continue;
        }

        at = _table->entries[i].hash & (_slot_count - 1u);

        while (slots[at] != 0u)
        {
            at = (at + 1u) & (_slot_count - 1u);
        }

        slots[at] = i + 1u;
    }

    free(_table->slots);
    _table->slots      = slots;
    _table->slot_count = _slot_count;
    _table->dead_slots = 0u;

    return true;
}

/**
 * @brief Moves a table's live entries down over its dead ones, keeping their
 *        order and their sequence numbers, and builds its index anew in place.
 *
 * @param[in,out] _table  the table's store.
 *
 * Needs no memory.
 */
static
void
d_value_internal_squeeze(
    struct dj_value_table* _table
)
{
    size_t to = 0u;

    for (size_t from = 0u; from < _table->used; ++from)
    {
        if (_table->entries[from].live)
        {
            if (to != from)
            {
                _table->entries[to] = _table->entries[from];
            }

            ++to;
        }
    }

    _table->used = to;

    // the index, rebuilt in the slots it has
    if (_table->slot_count > 0u)
    {
        memset(_table->slots,
               0,
               _table->slot_count * sizeof(size_t));

        for (size_t i = 0u; i < _table->used; ++i)
        {
            size_t at = _table->entries[i].hash & (_table->slot_count - 1u);

            while (_table->slots[at] != 0u)
            {
                at = (at + 1u) & (_table->slot_count - 1u);
            }

            _table->slots[at] = i + 1u;
        }

        _table->dead_slots = 0u;
    }

    return;
}

/**
 * @brief The first live entry whose sequence number is at least `_seq`, by its
 *        position; `_table->used` when there is none.
 *
 * @param[in] _table  the table's store.
 * @param[in] _seq    the sequence number.
 * @return the entry's position, or _table->used.
 *
 * Sequence numbers rise along the array, so a binary search finds where to
 * start.
 */
static
size_t
d_value_internal_after(
    const struct dj_value_table* _table,
    size_t                       _seq
)
{
    size_t low  = 0u;
    size_t high = _table->used;

    while (low < high)
    {
        const size_t mid = low + ((high - low) / 2u);

        if (_table->entries[mid].seq < _seq)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    while ( (low < _table->used) &&
            (!_table->entries[low].live) )
    {
        ++low;
    }

    return low;
}

/**
 * @brief d_value_table_next and d_value_table_walk: the next live entry from
 *        the cursor, whose key and value it gives, moving the cursor past it.
 *
 * @param[in]     _table       a table value.
 * @param[in,out] _cursor      0 to start; moved past the entry given.
 * @param[out]    _out_key     receives the key.
 * @param[out]    _out_length  receives how many bytes it has.
 * @return the value, or NULL past the last entry.
 */
static
struct dj_value*
d_value_internal_walk(
    const struct dj_value* _table,
    size_t*                _cursor,
    const char**           _out_key,
    size_t*                _out_length
)
{
    struct dj_value_table* table = NULL;
    size_t                 at    = 0u;

    if ( (!_table)                      ||
         (_table->tag != D_VALUE_TABLE) ||
         (!_cursor) )
    {
        return NULL;
    }

    table = _table->as.table;
    at    = d_value_internal_after(table,
                                   *_cursor);

    if (at >= table->used)
    {
        *_cursor = table->next_seq;

        return NULL;
    }

    *_cursor = table->entries[at].seq + 1u;

    if (_out_key)
    {
        *_out_key = table->entries[at].key;
    }

    if (_out_length)
    {
        *_out_length = table->entries[at].length;
    }

    return &table->entries[at].value;
}


//==============================================================================
// 3.  LIFECYCLE
//==============================================================================

/*
d_value_init
  Nothing, and every member zero.
*/
void
d_value_init(
    struct dj_value* _value
)
{
    if (_value)
    {
        memset(_value,
               0,
               sizeof(*_value));
        _value->tag = D_VALUE_NONE;
    }

    return;
}

/*
d_value_clear
  A scalar's storage freed here; a container's tree freed box by box.
*/
void
d_value_clear(
    struct dj_value* _value
)
{
    struct dj_value_internal_box* pending = NULL;

    if (!_value)
    {
        return;
    }

    d_value_internal_release(_value,
                             &pending);

    if (pending)
    {
        d_value_internal_free_tree(pending);
    }

    d_value_init(_value);

    return;
}

/**
 * @brief Copies one value into `_out`, which is nothing: a scalar whole, a
 *        host's object shared, and a container as an empty shell sized for its
 *        source, put on `_pending` with its source beside it to be filled.
 *
 * @param[out]    _out      the copy, nothing on entry.
 * @param[in]     _value    the source.
 * @param[in,out] _pending  the boxes still to free or fill; a box goes on its
 *                          front.
 * @return true, or false if memory ran out.
 *
 * False if memory ran out, `_out` then nothing.
 */
static
bool
d_value_internal_copy_one(
    struct dj_value*               _out,
    const struct dj_value*         _value,
    struct dj_value_internal_box** _pending
)
{
    switch (_value->tag)
    {
        case D_VALUE_TEXT:
            _out->as.text.data = d_value_internal_dup(_value->as.text.data,
                                                      _value->as.text.length);

            if (!_out->as.text.data)
            {
                return false;
            }

            _out->as.text.length = _value->as.text.length;
            break;

        case D_VALUE_BYTES:
            _out->as.bytes.data = (uint8_t*)d_value_internal_dup(
                                                _value->as.bytes.data,
                                                _value->as.bytes.length);

            if (!_out->as.bytes.data)
            {
                return false;
            }

            _out->as.bytes.length = _value->as.bytes.length;
            break;

        case D_VALUE_LIST:
        {
            struct dj_value_list* list =
                d_value_internal_list_new(_value->as.list->count);

            if (!list)
            {
                return false;
            }

            list->copy_from = _value->as.list;
            list->box.next  = *_pending;
            *_pending       = &list->box;
            _out->as.list   = list;
            break;
        }

        case D_VALUE_TABLE:
        {
            struct dj_value_table* table =
                d_value_internal_table_new(_value->as.table->live);

            if (!table)
            {
                return false;
            }

            table->copy_from = _value->as.table;
            table->box.next  = *_pending;
            *_pending        = &table->box;
            _out->as.table   = table;
            break;
        }

        default:
            _out->as = _value->as;
            break;
    }

    _out->tag = _value->tag;

    return true;
}

/**
 * @brief Fills one shell from its source: each value copied, each container
 *        under it made a shell and put on `_pending`.
 *
 * @param[in,out] _box      the shell, with its source.
 * @param[in,out] _pending  the boxes still to free or fill; a box goes on its
 *                          front.
 * @return true, or false if memory ran out.
 *
 * A table's keys keep their order, and get sequence numbers from 0, and its
 * index is built last. False if memory ran out; what was filled stays counted,
 * so clearing the copy frees it.
 */
static
bool
d_value_internal_fill(
    struct dj_value_internal_box*  _box,
    struct dj_value_internal_box** _pending
)
{
    if (!_box->table)
    {
        struct dj_value_list*       list   = (struct dj_value_list*)_box;
        const struct dj_value_list* source = list->copy_from;

        list->copy_from = NULL;

        for (size_t i = 0u; i < source->count; ++i)
        {
            d_value_init(&list->items[list->count]);

            if (!d_value_internal_copy_one(&list->items[list->count],
                                           &source->items[i],
                                           _pending))
            {
                return false;
            }

            ++list->count;
        }

        return true;
    }

    {
        struct dj_value_table*       table  = (struct dj_value_table*)_box;
        const struct dj_value_table* source = table->copy_from;
        size_t                       slots  = 8u;

        table->copy_from = NULL;

        for (size_t i = 0u; i < source->used; ++i)
        {
            const struct dj_value_internal_entry* from = &source->entries[i];
            struct dj_value_internal_entry*       to   = NULL;

            if (!from->live)
            {
                continue;
            }

            to         = &table->entries[table->used];
            to->key    = d_value_internal_dup(from->key,
                                              from->length);
            to->length = from->length;
            to->hash   = from->hash;
            to->seq    = table->next_seq;
            to->live   = (to->key != NULL);
            d_value_init(&to->value);

            if (!to->key)
            {
                return false;
            }

            ++table->used;
            ++table->live;
            ++table->next_seq;

            if (!d_value_internal_copy_one(&to->value,
                                           &from->value,
                                           _pending))
            {
                return false;
            }
        }

        // the index: twice the keys, at least 8, a power of two
        while ( (slots / 2u) < table->live )
        {
            if (slots > (SIZE_MAX / 2u))
            {
                return false;
            }

            slots *= 2u;
        }

        return d_value_internal_index(table,
                                      slots);
    }
}

/*
d_value_copy
  The copy is built apart, shell by shell, with the shells' links for a stack,
then moved into `_out`, so `_out` may be `_value` itself.
*/
bool
d_value_copy(
    struct dj_value*       _out,
    const struct dj_value* _value
)
{
    struct dj_value_internal_box* pending = NULL;
    bool                          made    = true;

    if ( (!_out) ||
         (!_value) )
    {
        return false;
    }

    struct dj_value copy;  // filled before it is read
    d_value_init(&copy);
    made = d_value_internal_copy_one(&copy,
                                     _value,
                                     &pending);

    // each shell, filled; its own shells join the stack
    while ( (made) &&
            (pending) )
    {
        struct dj_value_internal_box* box = pending;

        pending = box->next;
        made    = d_value_internal_fill(box,
                                        &pending);
    }

    if (!made)
    {
        d_value_clear(&copy);
        d_value_clear(_out);

        return false;
    }

    d_value_clear(_out);
    *_out = copy;

    return true;
}

/*
d_value_move
  The source is detached first, so a destination that held it is safe to
clear.
*/
void
d_value_move(
    struct dj_value* _out,
    struct dj_value* _value
)
{
    if ( (!_out)   ||
         (!_value) ||
         (_out == _value) )
    {
        return;
    }

    struct dj_value moved = *_value;
    d_value_init(_value);
    d_value_clear(_out);
    *_out = moved;

    return;
}


//==============================================================================
// 4.  SETTING
//==============================================================================

/*
d_value_set_boolean
  Cleared, then a truth value.
*/
void
d_value_set_boolean(
    struct dj_value* _value,
    bool             _boolean
)
{
    if (_value)
    {
        d_value_clear(_value);
        _value->tag        = D_VALUE_BOOLEAN;
        _value->as.boolean = _boolean;
    }

    return;
}

/*
d_value_set_integer
  Cleared, then an integer.
*/
void
d_value_set_integer(
    struct dj_value* _value,
    int64_t          _integer
)
{
    if (_value)
    {
        d_value_clear(_value);
        _value->tag        = D_VALUE_INTEGER;
        _value->as.integer = _integer;
    }

    return;
}

/*
d_value_set_real
  Cleared, then a real.
*/
void
d_value_set_real(
    struct dj_value* _value,
    double           _real
)
{
    if (_value)
    {
        d_value_clear(_value);
        _value->tag     = D_VALUE_REAL;
        _value->as.real = _real;
    }

    return;
}

/*
d_value_set_text
  Checked and copied before the value is cleared, so text taken from the
value itself may be set into it.
*/
bool
d_value_set_text(
    struct dj_value* _value,
    const char*      _text,
    size_t           _length
)
{
    char* copy = NULL;

    if ( (!_value) ||
         ( (!_text) &&
           (_length > 0u) ) )
    {
        return false;
    }

    if ( (_length > 0u) &&
         (!d_value_internal_utf8((const unsigned char*)_text,
                                 _length)) )
    {
        return false;
    }

    copy = d_value_internal_dup(_text,
                                _length);

    if (!copy)
    {
        return false;
    }

    d_value_clear(_value);
    _value->tag            = D_VALUE_TEXT;
    _value->as.text.data   = copy;
    _value->as.text.length = _length;

    return true;
}

/*
d_value_set_bytes
  As d_value_set_text, with no check; an empty value still has a buffer, so
d_value_bytes never gives NULL for one.
*/
bool
d_value_set_bytes(
    struct dj_value* _value,
    const uint8_t*   _bytes,
    size_t           _length
)
{
    uint8_t* copy = NULL;

    if ( (!_value) ||
         ( (!_bytes) &&
           (_length > 0u) ) )
    {
        return false;
    }

    copy = (uint8_t*)d_value_internal_dup(_bytes,
                                          _length);

    if (!copy)
    {
        return false;
    }

    d_value_clear(_value);
    _value->tag             = D_VALUE_BYTES;
    _value->as.bytes.data   = copy;
    _value->as.bytes.length = _length;

    return true;
}

/*
d_value_set_list
  An empty list, made before the value is cleared.
*/
bool
d_value_set_list(
    struct dj_value* _value
)
{
    struct dj_value_list* list = NULL;

    if (!_value)
    {
        return false;
    }

    list = d_value_internal_list_new(0u);

    if (!list)
    {
        return false;
    }

    d_value_clear(_value);
    _value->tag     = D_VALUE_LIST;
    _value->as.list = list;

    return true;
}

/*
d_value_set_table
  An empty table, made before the value is cleared.
*/
bool
d_value_set_table(
    struct dj_value* _value
)
{
    struct dj_value_table* table = NULL;

    if (!_value)
    {
        return false;
    }

    table = d_value_internal_table_new(0u);

    if (!table)
    {
        return false;
    }

    d_value_clear(_value);
    _value->tag      = D_VALUE_TABLE;
    _value->as.table = table;

    return true;
}

/*
d_value_set_extern
  Cleared, then the host's object, held and not owned; with no host given,
nothing.
*/
void
d_value_set_extern(
    struct dj_value*              _value,
    const struct dj_value_extern* _host
)
{
    if (!_value)
    {
        return;
    }

    d_value_clear(_value);

    if (_host)
    {
        _value->tag     = D_VALUE_EXTERN;
        _value->as.host = *_host;
    }

    return;
}


//==============================================================================
// 5.  READING
//==============================================================================

/*
d_value_tag
  What the value is; no value is nothing.
*/
enum dj_value_tag
d_value_tag(
    const struct dj_value* _value
)
{
    return (_value) ? _value->tag : D_VALUE_NONE;
}

/*
d_value_get_boolean
  The truth value, when the value is one.
*/
bool
d_value_get_boolean(
    const struct dj_value* _value,
    bool*                  _out
)
{
    if ( (!_value) ||
         (_value->tag != D_VALUE_BOOLEAN) )
    {
        return false;
    }

    if (_out)
    {
        *_out = _value->as.boolean;
    }

    return true;
}

/*
d_value_get_integer
  The integer, when the value is one; a real is not read as one.
*/
bool
d_value_get_integer(
    const struct dj_value* _value,
    int64_t*               _out
)
{
    if ( (!_value) ||
         (_value->tag != D_VALUE_INTEGER) )
    {
        return false;
    }

    if (_out)
    {
        *_out = _value->as.integer;
    }

    return true;
}

/*
d_value_get_real
  The real, when the value is one; an integer is not read as one.
*/
bool
d_value_get_real(
    const struct dj_value* _value,
    double*                _out
)
{
    if ( (!_value) ||
         (_value->tag != D_VALUE_REAL) )
    {
        return false;
    }

    if (_out)
    {
        *_out = _value->as.real;
    }

    return true;
}

/*
d_value_text
  A text value's text; a host's object's, through its hook; else NULL, with
a length of 0.
*/
const char*
d_value_text(
    const struct dj_value* _value,
    size_t*                _out_length
)
{
    const char* text   = NULL;
    size_t      length = 0u;

    if (_value)
    {
        if (_value->tag == D_VALUE_TEXT)
        {
            text   = _value->as.text.data;
            length = _value->as.text.length;
        }
        else if ( (_value->tag == D_VALUE_EXTERN) &&
                  (_value->as.host.text) )
        {
            text = _value->as.host.text(_value->as.host.object,
                                        _value->as.host.user,
                                        &length);

            if (!text)
            {
                length = 0u;
            }
        }
    }

    if (_out_length)
    {
        *_out_length = length;
    }

    return text;
}

/*
d_value_bytes
  A bytes value's bytes; else NULL, with a length of 0.
*/
const uint8_t*
d_value_bytes(
    const struct dj_value* _value,
    size_t*                _out_length
)
{
    const bool bytes = ( (_value) &&
                         (_value->tag == D_VALUE_BYTES) );

    if (_out_length)
    {
        *_out_length = (bytes) ? _value->as.bytes.length : 0u;
    }

    return (bytes) ? _value->as.bytes.data : NULL;
}


//==============================================================================
// 6.  LISTS
//==============================================================================

/*
d_value_list_count
  How many values a list holds; 0 for anything else.
*/
size_t
d_value_list_count(
    const struct dj_value* _list
)
{
    return ( (_list) &&
             (_list->tag == D_VALUE_LIST) ) ? _list->as.list->count : 0u;
}

/*
d_value_list_at
  A list's value at an index; NULL past its end, or for anything else.
*/
struct dj_value*
d_value_list_at(
    struct dj_value* _list,
    size_t           _index
)
{
    if ( (!_list)                     ||
         (_list->tag != D_VALUE_LIST) ||
         (_index >= _list->as.list->count) )
    {
        return NULL;
    }

    return &_list->as.list->items[_index];
}

/*
d_value_list_get
  d_value_list_at, const.
*/
const struct dj_value*
d_value_list_get(
    const struct dj_value* _list,
    size_t                 _index
)
{
    if ( (!_list)                     ||
         (_list->tag != D_VALUE_LIST) ||
         (_index >= _list->as.list->count) )
    {
        return NULL;
    }

    return &_list->as.list->items[_index];
}

/*
d_value_list_push
  The array doubles when full, from 4; the new value is nothing.
*/
struct dj_value*
d_value_list_push(
    struct dj_value* _list
)
{
    struct dj_value_list* list = NULL;

    if ( (!_list) ||
         (_list->tag != D_VALUE_LIST) )
    {
        return NULL;
    }

    list = _list->as.list;

    if (list->count == list->capacity)
    {
        size_t           capacity = (list->capacity > 0u) ? list->capacity : 2u;
        size_t           bytes    = 0u;
        struct dj_value* grown    = NULL;

        if ( (d_ckd_mul(&capacity,
                        capacity,
                        (size_t)2u)) ||
             (d_ckd_mul(&bytes,
                        capacity,
                        sizeof(struct dj_value))) )
        {
            return NULL;
        }

        grown = realloc(list->items,
                        bytes);

        if (!grown)
        {
            return NULL;
        }

        list->items    = grown;
        list->capacity = capacity;
    }

    d_value_init(&list->items[list->count]);

    return &list->items[list->count++];
}

/*
d_value_list_remove
  The value at an index cleared, and the ones after it moved down.
*/
bool
d_value_list_remove(
    struct dj_value* _list,
    size_t           _index
)
{
    struct dj_value_list* list = NULL;

    if ( (!_list)                     ||
         (_list->tag != D_VALUE_LIST) ||
         (_index >= _list->as.list->count) )
    {
        return false;
    }

    list = _list->as.list;
    d_value_clear(&list->items[_index]);

    if (_index + 1u < list->count)
    {
        memmove(&list->items[_index],
                &list->items[_index + 1u],
                (list->count - _index - 1u) * sizeof(struct dj_value));
    }

    --list->count;

    return true;
}


//==============================================================================
// 7.  TABLES
//==============================================================================

/*
d_value_table_count
  How many keys a table holds; 0 for anything else.
*/
size_t
d_value_table_count(
    const struct dj_value* _table
)
{
    return ( (_table) &&
             (_table->tag == D_VALUE_TABLE) ) ? _table->as.table->live : 0u;
}

/*
d_value_table_find
  A key's value, through the index; NULL when the key is absent, or for
anything but a table.
*/
struct dj_value*
d_value_table_find(
    struct dj_value* _table,
    const char*      _key,
    size_t           _length
)
{
    struct dj_value_table* table = NULL;
    size_t                 at    = 0u;

    if ( (!_table)                      ||
         (_table->tag != D_VALUE_TABLE) ||
         ( (!_key) &&
           (_length > 0u) ) )
    {
        return NULL;
    }

    table = _table->as.table;
    at    = d_value_internal_slot(table,
                                  _key,
                                  _length,
                                  d_value_internal_hash(_key,
                                                        _length));

    return (at == SIZE_MAX) ? NULL
                            : &table->entries[table->slots[at] - 1u].value;
}

/*
d_value_table_get
  d_value_table_find, const.
*/
const struct dj_value*
d_value_table_get(
    const struct dj_value* _table,
    const char*            _key,
    size_t                 _length
)
{
    const struct dj_value_table* table = NULL;
    size_t                       at    = 0u;

    if ( (!_table)                      ||
         (_table->tag != D_VALUE_TABLE) ||
         ( (!_key) &&
           (_length > 0u) ) )
    {
        return NULL;
    }

    table = _table->as.table;
    at    = d_value_internal_slot(table,
                                  _key,
                                  _length,
                                  d_value_internal_hash(_key,
                                                        _length));

    return (at == SIZE_MAX) ? NULL
                            : &table->entries[table->slots[at] - 1u].value;
}

/**
 * @brief Room for one more entry: the dead squeezed out when they are half the
 *        entries, or the array doubled, from 4.
 *
 * @param[in,out] _table  the table's store.
 * @return true, or false if memory ran out.
 *
 * False if memory ran out, the table then unchanged.
 */
static
bool
d_value_internal_entry_room(
    struct dj_value_table* _table
)
{
    size_t                          capacity = 0u;
    size_t                          bytes    = 0u;
    struct dj_value_internal_entry* grown    = NULL;

    if (_table->used < _table->capacity)
    {
        return true;
    }

    if ( (_table->used > 0u) &&
         ((_table->used - _table->live) * 2u >= _table->used) )
    {
        d_value_internal_squeeze(_table);

        return true;
    }

    capacity = (_table->capacity > 0u) ? _table->capacity : 4u;

    if ( ( (_table->capacity > 0u) &&
           (d_ckd_mul(&capacity,
                      capacity,
                      (size_t)2u)) ) ||
         (d_ckd_mul(&bytes,
                    capacity,
                    sizeof(struct dj_value_internal_entry))) )
    {
        return false;
    }

    grown = realloc(_table->entries,
                    bytes);

    if (!grown)
    {
        return false;
    }

    _table->entries  = grown;
    _table->capacity = capacity;

    return true;
}

/**
 * @brief Room in the index for one more key: kept under three quarters full,
 *        dead slots counted, by building it anew with twice the live keys'
 *        slots, at least 8.
 *
 * @param[in,out] _table  the table's store.
 * @return true, or false if memory ran out.
 *
 * False if memory ran out, the table then unchanged.
 */
static
bool
d_value_internal_slot_room(
    struct dj_value_table* _table
)
{
    size_t need  = 0u;
    size_t slots = 8u;

    if (d_ckd_add(&need,
                  _table->live + _table->dead_slots,
                  (size_t)1u))
    {
        return false;
    }

    if ( (_table->slot_count > 0u) &&
         (need <= (_table->slot_count / 4u) * 3u) )
    {
        return true;
    }

    while ( (slots / 2u) < _table->live + 1u )
    {
        if (slots > (SIZE_MAX / 2u))
        {
            return false;
        }

        slots *= 2u;
    }

    return d_value_internal_index(_table,
                                  slots);
}

/*
d_value_table_insert
  A key already there gives its value. A new one takes every allocation it
needs before the table changes: its key's copy, room in the entries, and room
in the index.
*/
struct dj_value*
d_value_table_insert(
    struct dj_value* _table,
    const char*      _key,
    size_t           _length
)
{
    struct dj_value_table*          table = NULL;
    struct dj_value_internal_entry* entry = NULL;
    size_t                          hash  = 0u;
    size_t                          at    = 0u;
    char*                           key   = NULL;

    if ( (!_table)                      ||
         (_table->tag != D_VALUE_TABLE) ||
         ( (!_key) &&
           (_length > 0u) ) )
    {
        return NULL;
    }

    table = _table->as.table;
    hash  = d_value_internal_hash(_key,
                                  _length);
    at    = d_value_internal_slot(table,
                                  _key,
                                  _length,
                                  hash);

    // a key already there
    if (at != SIZE_MAX)
    {
        return &table->entries[table->slots[at] - 1u].value;
    }

    // its copy
    key = d_value_internal_dup(_key,
                               _length);

    if (!key)
    {
        return NULL;
    }

    // sequence numbers run out only after SIZE_MAX insertions: then they are
    // dealt again from 0, and a walk under way loses its place
    if (table->next_seq == SIZE_MAX)
    {
        d_value_internal_squeeze(table);

        for (size_t i = 0u; i < table->used; ++i)
        {
            table->entries[i].seq = i;
        }

        table->next_seq = table->used;
    }

    // room for the entry, and in the index
    if ( (!d_value_internal_entry_room(table)) ||
         (!d_value_internal_slot_room(table)) )
    {
        free(key);

        return NULL;
    }

    // the entry, at the end of the order
    entry         = &table->entries[table->used];
    entry->key    = key;
    entry->length = _length;
    entry->hash   = hash;
    entry->seq    = table->next_seq++;
    entry->live   = true;
    d_value_init(&entry->value);

    at = hash & (table->slot_count - 1u);

    while ( (table->slots[at] != 0u) &&
            (table->slots[at] != D_VALUE_INTERNAL_DEAD) )
    {
        at = (at + 1u) & (table->slot_count - 1u);
    }

    if (table->slots[at] == D_VALUE_INTERNAL_DEAD)
    {
        --table->dead_slots;
    }

    table->slots[at] = table->used + 1u;
    ++table->used;
    ++table->live;

    return &entry->value;
}

/*
d_value_table_delete
  The key's entry made dead in place, its key and value freed; no other entry
moves. A table left empty starts its array afresh.
*/
bool
d_value_table_delete(
    struct dj_value* _table,
    const char*      _key,
    size_t           _length
)
{
    struct dj_value_table*          table = NULL;
    struct dj_value_internal_entry* entry = NULL;
    size_t                          at    = 0u;

    if ( (!_table)                      ||
         (_table->tag != D_VALUE_TABLE) ||
         ( (!_key) &&
           (_length > 0u) ) )
    {
        return false;
    }

    table = _table->as.table;
    at    = d_value_internal_slot(table,
                                  _key,
                                  _length,
                                  d_value_internal_hash(_key,
                                                        _length));

    if (at == SIZE_MAX)
    {
        return false;
    }

    entry = &table->entries[table->slots[at] - 1u];
    free(entry->key);
    entry->key  = NULL;
    entry->live = false;
    d_value_clear(&entry->value);

    table->slots[at] = D_VALUE_INTERNAL_DEAD;
    ++table->dead_slots;
    --table->live;

    // nothing left: no dead entry need be kept for a walk's sake
    if (table->live == 0u)
    {
        table->used = 0u;

        if (table->slot_count > 0u)
        {
            memset(table->slots,
                   0,
                   table->slot_count * sizeof(size_t));
        }

        table->dead_slots = 0u;
    }

    return true;
}

/*
d_value_table_next
  The next live key from the cursor.
*/
struct dj_value*
d_value_table_next(
    struct dj_value* _table,
    size_t*          _cursor,
    const char**     _out_key,
    size_t*          _out_length
)
{
    return d_value_internal_walk(_table,
                                 _cursor,
                                 _out_key,
                                 _out_length);
}

/*
d_value_table_walk
  d_value_table_next, const.
*/
const struct dj_value*
d_value_table_walk(
    const struct dj_value* _table,
    size_t*                _cursor,
    const char**           _out_key,
    size_t*                _out_length
)
{
    return d_value_internal_walk(_table,
                                 _cursor,
                                 _out_key,
                                 _out_length);
}


//==============================================================================
// 8.  COMPARISON
//==============================================================================

/*
dj_value_internal_frame
  struct: one pair of containers a comparison is inside, and where it is in
each: an index into a list, or into a table's entries.
*/
struct dj_value_internal_frame
{
    const struct dj_value* a;
    const struct dj_value* b;
    size_t                 at_a;
    size_t                 at_b;
};

/*
dj_value_internal_stack
  struct: a comparison's frames: its own, then the heap's.
*/
struct dj_value_internal_stack
{
    struct dj_value_internal_frame  inline_frames[D_VALUE_INTERNAL_FRAMES];
    struct dj_value_internal_frame* frames;
    size_t                          count;
    size_t                          capacity;
};

/**
 * @brief d_value_equal's rule for one pair it does not walk: the tags match,
 *        and so do the contents.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return 1 when the pair is the same, else 0.
 *
 * A real is compared by C's ==, so a NaN equals nothing, itself included; a
 * host's object, by identity.
 */
static
int
d_value_internal_same(
    const struct dj_value* _a,
    const struct dj_value* _b
)
{
    if (_a->tag != _b->tag)
    {
        return 0;
    }

    switch (_a->tag)
    {
        case D_VALUE_NONE:
            return 1;

        case D_VALUE_BOOLEAN:
            return (_a->as.boolean == _b->as.boolean) ? 1 : 0;

        case D_VALUE_INTEGER:
            return (_a->as.integer == _b->as.integer) ? 1 : 0;

        case D_VALUE_REAL:
            return (_a->as.real == _b->as.real) ? 1 : 0;

        case D_VALUE_TEXT:
            return ( (_a->as.text.length == _b->as.text.length) &&
                     (memcmp(_a->as.text.data,
                             _b->as.text.data,
                             _a->as.text.length) == 0) ) ? 1 : 0;

        case D_VALUE_BYTES:
            return ( (_a->as.bytes.length == _b->as.bytes.length) &&
                     ( (_a->as.bytes.length == 0u) ||
                       (memcmp(_a->as.bytes.data,
                               _b->as.bytes.data,
                               _a->as.bytes.length) == 0) ) ) ? 1 : 0;

        case D_VALUE_EXTERN:
            return (_a->as.host.object == _b->as.host.object) ? 1 : 0;

        default:
            return 0;
    }
}

/**
 * @brief A frame for two lists or two tables, when their counts agree; 0 when
 *        they don't, -1 when memory ran out, 1 when pushed.
 *
 * @param[in,out] _stack  the walk's frames.
 * @param[in]     _a      one value.
 * @param[in]     _b      the other.
 * @return 1 when pushed, 0 when the counts differ, -1 if memory ran out.
 */
static
int
d_value_internal_push(
    struct dj_value_internal_stack* _stack,
    const struct dj_value*          _a,
    const struct dj_value*          _b
)
{
    const bool lists = (_a->tag == D_VALUE_LIST);

    // as many values, or as many keys
    if ( ( (lists) &&
           (_a->as.list->count != _b->as.list->count) ) ||
         ( (!lists) &&
           (_a->as.table->live != _b->as.table->live) ) )
    {
        return 0;
    }

    // a frame more, from the heap past the inline ones
    if (_stack->count == _stack->capacity)
    {
        size_t                          capacity = 0u;
        size_t                          bytes    = 0u;
        struct dj_value_internal_frame* grown    = NULL;

        if ( (d_ckd_mul(&capacity,
                        _stack->capacity,
                        (size_t)2u)) ||
             (d_ckd_mul(&bytes,
                        capacity,
                        sizeof(struct dj_value_internal_frame))) )
        {
            return -1;
        }

        if (_stack->frames == _stack->inline_frames)
        {
            grown = malloc(bytes);

            if (grown)
            {
                memcpy(grown,
                       _stack->inline_frames,
                       _stack->count * sizeof(struct dj_value_internal_frame));
            }
        }
        else
        {
            grown = realloc(_stack->frames,
                            bytes);
        }

        if (!grown)
        {
            return -1;
        }

        _stack->frames   = grown;
        _stack->capacity = capacity;
    }

    _stack->frames[_stack->count].a    = _a;
    _stack->frames[_stack->count].b    = _b;
    _stack->frames[_stack->count].at_a = 0u;
    _stack->frames[_stack->count].at_b = 0u;
    ++_stack->count;

    return 1;
}

/**
 * @brief One pair: walked when both are lists or both tables, else given to the
 *        rule, whose answer other than 1 or 0 is taken as -1.
 *
 * @param[in,out] _stack    the walk's frames.
 * @param[in]     _a        one value.
 * @param[in]     _b        the other.
 * @param[in]     _scalar   the rule for a pair that is not walked.
 * @param[in]     _context  handed to _scalar.
 * @return 1 to go on, 0 when the pair differs, -1 if memory ran out or the rule
 *         gave another answer.
 *
 * 1 to go on.
 */
static
int
d_value_internal_pair(
    struct dj_value_internal_stack* _stack,
    const struct dj_value*          _a,
    const struct dj_value*          _b,
    dj_value_fn_equal               _scalar,
    void*                           _context
)
{
    int result = 0;

    if ( ( (_a->tag == D_VALUE_LIST) &&
           (_b->tag == D_VALUE_LIST) ) ||
         ( (_a->tag == D_VALUE_TABLE) &&
           (_b->tag == D_VALUE_TABLE) ) )
    {
        return d_value_internal_push(_stack,
                                     _a,
                                     _b);
    }

    result = (_scalar) ? _scalar(_a,
                                 _b,
                                 _context)
                       : d_value_internal_same(_a,
                                               _b);

    return ( (result == 0) ||
             (result == 1) ) ? result : -1;
}

/**
 * @brief The top frame's next pair, into `_a` and `_b`: 1 with a pair; 2 when
 *        the frame is done; 0 when its tables differ by a key.
 *
 * @param[in,out] _top      the top frame.
 * @param[in]     _ordered  true to walk the second table beside the first, key
 *                          against key; false to look each key up in it.
 * @param[out]    _a        receives the pair's first value.
 * @param[out]    _b        receives its second.
 * @return 1 with a pair, 2 when the frame is done, 0 when its tables differ by
 *         a key.
 *
 * A list gives its pairs by index. A table is walked in a's order: unordered,
 * each key is looked up in b; ordered, b is walked beside it, key against key.
 */
static
int
d_value_internal_step(
    struct dj_value_internal_frame* _top,
    bool                            _ordered,
    const struct dj_value**         _a,
    const struct dj_value**         _b
)
{
    const struct dj_value_table*          ta = NULL;
    const struct dj_value_table*          tb = NULL;
    const struct dj_value_internal_entry* ea = NULL;
    const struct dj_value_internal_entry* eb = NULL;
    size_t                                at = 0u;

    // a list: the next pair by index
    if (_top->a->tag == D_VALUE_LIST)
    {
        if (_top->at_a == _top->a->as.list->count)
        {
            return 2;
        }

        *_a = &_top->a->as.list->items[_top->at_a];
        *_b = &_top->b->as.list->items[_top->at_a];
        ++_top->at_a;

        return 1;
    }

    // a table: a's next live key
    ta = _top->a->as.table;
    tb = _top->b->as.table;

    while ( (_top->at_a < ta->used) &&
            (!ta->entries[_top->at_a].live) )
    {
        ++_top->at_a;
    }

    if (_top->at_a == ta->used)
    {
        return 2;
    }

    ea  = &ta->entries[_top->at_a];
    *_a = &ea->value;
    ++_top->at_a;

    // unordered: its partner by name
    if (!_ordered)
    {
        at = d_value_internal_slot(tb,
                                   ea->key,
                                   ea->length,
                                   ea->hash);

        if (at == SIZE_MAX)
        {
            return 0;
        }

        *_b = &tb->entries[tb->slots[at] - 1u].value;

        return 1;
    }

    // ordered: b's next live key, which the agreeing counts say is there
    while (!tb->entries[_top->at_b].live)
    {
        ++_top->at_b;
    }

    eb = &tb->entries[_top->at_b];
    ++_top->at_b;

    if ( (ea->length != eb->length) ||
         ( (ea->length > 0u) &&
           (memcmp(ea->key,
                   eb->key,
                   ea->length) != 0) ) )
    {
        return 0;
    }

    *_b = &eb->value;

    return 1;
}

/*
d_value_equal_with
  Pairs are taken from the top frame until it is done, and a pair of
containers pushes a frame of its own.
*/
int
d_value_equal_with(
    const struct dj_value* _a,
    const struct dj_value* _b,
    dj_value_fn_equal      _scalar,
    void*                  _context,
    unsigned int           _flags
)
{
    const bool ordered =
        ((_flags & D_VALUE_EQUAL_RECORD_ORDERED) != 0u);
    int        result  = 1;

    if ( (!_a) ||
         (!_b) )
    {
        return -1;
    }

    struct dj_value_internal_stack stack = { 0 };
    stack.frames                         = stack.inline_frames;
    stack.count                          = 0u;
    stack.capacity                       = D_VALUE_INTERNAL_FRAMES;

    result = d_value_internal_pair(&stack,
                                   _a,
                                   _b,
                                   _scalar,
                                   _context);

    while ( (result == 1) &&
            (stack.count > 0u) )
    {
        const struct dj_value* a    = NULL;
        const struct dj_value* b    = NULL;
        const int              step =
            d_value_internal_step(&stack.frames[stack.count - 1u],
                                  ordered,
                                  &a,
                                  &b);

        if (step == 2)
        {
            --stack.count;

            continue;
        }

        result = (step == 1)
                     ? d_value_internal_pair(&stack,
                                             a,
                                             b,
                                             _scalar,
                                             _context)
                     : 0;
    }

    if (stack.frames != stack.inline_frames)
    {
        free(stack.frames);
    }

    return result;
}

/**
 * @brief d_value_equal's answer by C's own recursion: taken only when the walk
 *        of d_value_equal_with ran out of memory, deeper than its inline
 *        frames.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return true when the values are the same, else false.
 */
static
bool
d_value_internal_equal_deep(
    const struct dj_value* _a,
    const struct dj_value* _b
)
{
    if ( (_a->tag != _b->tag) ||
         ( (_a->tag != D_VALUE_LIST) &&
           (_a->tag != D_VALUE_TABLE) ) )
    {
        return (d_value_internal_same(_a,
                                      _b) == 1);
    }

    if (_a->tag == D_VALUE_LIST)
    {
        if (_a->as.list->count != _b->as.list->count)
        {
            return false;
        }

        for (size_t i = 0u; i < _a->as.list->count; ++i)
        {
            if (!d_value_internal_equal_deep(&_a->as.list->items[i],
                                             &_b->as.list->items[i]))
            {
                return false;
            }
        }

        return true;
    }

    {
        const struct dj_value_table* ta = _a->as.table;
        const struct dj_value_table* tb = _b->as.table;
        size_t                       ib = 0u;

        if (ta->live != tb->live)
        {
            return false;
        }

        for (size_t ia = 0u; ia < ta->used; ++ia)
        {
            if (!ta->entries[ia].live)
            {
                continue;
            }

            while (!tb->entries[ib].live)
            {
                ++ib;
            }

            if ( (ta->entries[ia].length != tb->entries[ib].length) ||
                 ( (ta->entries[ia].length > 0u) &&
                   (memcmp(ta->entries[ia].key,
                           tb->entries[ib].key,
                           ta->entries[ia].length) != 0) )          ||
                 (!d_value_internal_equal_deep(&ta->entries[ia].value,
                                               &tb->entries[ib].value)) )
            {
                return false;
            }

            ++ib;
        }

        return true;
    }
}

/*
d_value_equal
  d_value_equal_with by d_value_equal's own rule, ordered; if its walk ran out
of memory, the same answer by recursion.
*/
bool
d_value_equal(
    const struct dj_value* _a,
    const struct dj_value* _b
)
{
    int result = 0;

    if ( (!_a) ||
         (!_b) )
    {
        return false;
    }

    result = d_value_equal_with(_a,
                                _b,
                                NULL,
                                NULL,
                                D_VALUE_EQUAL_RECORD_ORDERED);

    return (result >= 0) ? (result == 1)
                         : d_value_internal_equal_deep(_a,
                                                       _b);
}

#endif  // RE_STD_HAS_INT64
