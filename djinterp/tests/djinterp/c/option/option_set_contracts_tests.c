/*******************************************************************************
* djinterp [option]                                 option_set_contracts_tests.c
*
*   The option set's contracts, in DTest's C face: option_set_common.h's
* functions, each held to its header's words. Construction and the
* invariants a set is checked for; adding valued, unary and lowered cells,
* each refusal with its status and a refused add leaving the set as it was;
* removal by key and by index; the lookup half and the column half; the four
* relations, each with its own quantifier; the identity-filtered
* intersection, the key intersection's two calls, and the partial union;
* traversal and the fold; canonical order; the size on disk; and compaction.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_set_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./option_set_contracts_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp, memcpy, memset
// djinterp
#include "../../../../inc/djinterp/c/option/option_set_common.h"  // the set


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// dj_tests_set_key
//   enum: the keys the fixtures use, of one key type.
enum dj_tests_set_key
{
    D_TESTS_SET_FOO = 1,
    D_TESTS_SET_BAR = 2,
    D_TESTS_SET_BAZ = 3,
    D_TESTS_SET_QUX = 4
};

// D_TESTS_SET_KEY_TYPE
//   constant: the fixtures' key type.
#define D_TESTS_SET_KEY_TYPE    ((dj_type_info16)7)

// D_TESTS_SET_OTHER_TYPE
//   constant: a second key type, which a set of the first refuses.
#define D_TESTS_SET_OTHER_TYPE  ((dj_type_info16)8)

// D_TESTS_SET_VALUE_TYPE
//   constant: the fixtures' value type, an int32.
#define D_TESTS_SET_VALUE_TYPE  ((dj_type_info16)9)

// D_TESTS_SET_CELLS
//   constant: a fixture's room, in cells.
#define D_TESTS_SET_CELLS  8

// D_TESTS_SET_BYTES
//   constant: a fixture's room, in value bytes.
#define D_TESTS_SET_BYTES  128

// dj_tests_set_fixture
//   struct: a small set and its storage.
struct dj_tests_set_fixture
{
    uint64_t             block[D_TESTS_SET_BYTES / 8];
    struct dj_option     cells[D_TESTS_SET_CELLS];
    struct dj_option_set set;
};

// dj_tests_set_tally
//   struct: what a visit or a fold has seen.
struct dj_tests_set_tally
{
    uint32_t visits;     // cells seen
    uint32_t stop_at;    // the index to stop at; past the count, never
    uint64_t key_sum;    // the keys seen, summed
    uint32_t last_index; // the last index seen
};

/**
 * @brief Makes a fixture's set, empty, over its own storage, with room for
 *        some cells and bytes; the value block is filled with 0xA5, so a
 *        slot the set zeroes shows it.
 *
 * @param[out] _f      the fixture.
 * @param[in]  _cells  its room, in cells; at most D_TESTS_SET_CELLS.
 * @param[in]  _bytes  its room, in value bytes; at most D_TESTS_SET_BYTES.
 */
static
void
d_internal_set_init_room(
    struct dj_tests_set_fixture* _f,
    uint32_t                     _cells,
    uint32_t                     _bytes
)
{
    memset(_f,
           0,
           sizeof(*_f));
    memset(_f->block,
           0xA5,
           sizeof(_f->block));
    _f->set = d_option_set_view(_f->cells,
                                (unsigned char*)_f->block,
                                _cells,
                                _bytes);

    return;
}

/**
 * @brief Makes a fixture's set, empty, with all its room.
 *
 * @param[out] _f  the fixture.
 */
static
void
d_internal_set_init(
    struct dj_tests_set_fixture* _f
)
{
    d_internal_set_init_room(_f,
                             D_TESTS_SET_CELLS,
                             D_TESTS_SET_BYTES);

    return;
}

/**
 * @brief Adds an int32 under a key, and gives it a value.
 *
 * @param[in,out] _f      the fixture.
 * @param[in]     _key    the key.
 * @param[in]     _value  the value.
 */
static
void
d_internal_set_put(
    struct dj_tests_set_fixture* _f,
    uint64_t                     _key,
    int32_t                      _value
)
{
    (void)d_option_set_add(&_f->set,
                           _key,
                           D_TESTS_SET_KEY_TYPE,
                           D_TESTS_SET_VALUE_TYPE,
                           (uint32_t)sizeof(int32_t),
                           4u);
    (void)d_option_set_set(&_f->set,
                           _key,
                           &_value,
                           sizeof(int32_t));

    return;
}

/**
 * @brief The int32 a set holds under a key.
 *
 * @param[in] _set  the set.
 * @param[in] _key  the key.
 * @return the value; INT32_MIN where the key is absent or not an int32.
 */
static
int32_t
d_internal_set_value(
    const struct dj_option_set* _set,
    uint64_t                    _key
)
{
    int32_t                 value = 0;
    struct dj_option_result read  = d_option_set_get(_set,
                                                     _key,
                                                     &value,
                                                     sizeof(value));

    return read.is_ok ? value : INT32_MIN;
}

/**
 * @brief Whether a set holds exactly the keys and int32 values given, in
 *        that order.
 *
 * @param[in] _set     the set.
 * @param[in] _keys    the keys, in order.
 * @param[in] _values  their values.
 * @param[in] _count   how many.
 * @return true when it does.
 */
static
bool
d_internal_set_holds(
    const struct dj_option_set* _set,
    const uint64_t*             _keys,
    const int32_t*              _values,
    uint32_t                    _count
)
{
    // the count first: a set with more or fewer keys is not this one
    if (d_option_set_size(_set) != _count)
    {
        return false;
    }

    for (uint32_t i = 0u; i < _count; ++i)
    {
        uint64_t key = 0u;

        // each position's key, then its value
        if ( (!d_option_set_key_at(_set,
                                   i,
                                   &key))  ||
             (key != _keys[i])             ||
             (d_internal_set_value(_set,
                                   key) != _values[i]) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief The status of a result, by value, so a call can be checked where it
 *        is made.
 *
 * @param[in] _result  the result.
 * @return its status.
 */
static
int32_t
d_internal_set_status(
    struct dj_option_result _result
)
{
    return d_option_result_status(&_result);
}

/**
 * @brief A visit that tallies each cell and stops at a chosen index.
 *
 * @param[in] _option   the cell.
 * @param[in] _values   its block; unused.
 * @param[in] _index    its index.
 * @param[in] _context  the tally.
 * @return false at the tally's stop index, true before it.
 */
static
bool
d_internal_set_visit(
    const struct dj_option* _option,
    const unsigned char*    _values,
    uint32_t                _index,
    void*                   _context
)
{
    struct dj_tests_set_tally* tally = (struct dj_tests_set_tally*)_context;

    (void)_values;

    ++tally->visits;
    tally->key_sum    += _option->key;
    tally->last_index  = _index;

    return (_index != tally->stop_at);
}

/**
 * @brief A fold step that sums the keys into the accumulator, and refuses
 *        the key its context names.
 *
 * @param[in,out] _accumulated  the sum, a uint64_t.
 * @param[in]     _element      the cell.
 * @param[in]     _context      the key to refuse, a uint64_t; or NULL.
 * @return false at the refused key, true otherwise.
 */
static
bool
d_internal_set_sum_keys(
    void*       _accumulated,
    const void* _element,
    void*       _context
)
{
    const struct dj_option* option = (const struct dj_option*)_element;

    // the refused key stops the fold before it is counted
    if ( (_context != NULL) &&
         (option->key == *(const uint64_t*)_context) )
    {
        return false;
    }

    *(uint64_t*)_accumulated += option->key;

    return true;
}

/**
 * @brief The base pair the relations are tried on: lhs { FOO: 1, BAR: 2 },
 *        rhs { BAR: 2, BAZ: 3 } - they agree, sharing BAR.
 *
 * @param[out] _lhs  one set.
 * @param[out] _rhs  the other.
 */
static
void
d_internal_set_agreeing(
    struct dj_tests_set_fixture* _lhs,
    struct dj_tests_set_fixture* _rhs
)
{
    d_internal_set_init(_lhs);
    d_internal_set_put(_lhs,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_put(_lhs,
                       D_TESTS_SET_BAR,
                       2);
    d_internal_set_init(_rhs);
    d_internal_set_put(_rhs,
                       D_TESTS_SET_BAR,
                       2);
    d_internal_set_put(_rhs,
                       D_TESTS_SET_BAZ,
                       3);

    return;
}


//==============================================================================
// 2.  CONSTRUCTION AND INVARIANTS
//==============================================================================

/*
d_tests_set_construction
  The view, clearing, and the storage macros.
  Tests the following:
  - d_option_set_view is empty over the blocks and room it is given
  - D_OPTION_SET_VIEW reads its widths from the storage it views
  - d_option_set_clear empties the counts and keeps the room and the bytes;
    a null set is ignored
*/
static
void
d_tests_set_construction(
    struct dj_test_suite* _suite
)
{
    D_OPTION_SET_DECLARE(dj_tests_set_storage, 3, 20);

    struct dj_tests_set_storage storage = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set        viewed  = D_OPTION_SET_VIEW(storage);
    struct dj_tests_set_fixture f       = { 0 };
    unsigned char               first   = 0;

    (void)d_test_suite_test(_suite,
                            "construction");
    (void)d_test_suite_describe(
        _suite,
        "a view over the caller's blocks; clearing keeps them");

    d_internal_set_init_room(&f,
                             5u,
                             40u);
    D_TEST_CHECK_MSG(_suite,
                     "view",
                     ( (f.set.options == f.cells)                 &&
                       (f.set.values == (unsigned char*)f.block)  &&
                       (f.set.count == 0u)                        &&
                       (f.set.capacity == 5u)                     &&
                       (f.set.value_used == 0u)                   &&
                       (f.set.value_capacity == 40u)              &&
                       (d_option_set_is_valid(&f.set)) ),
                     "a view is empty, over the blocks and room given");
    D_TEST_CHECK_MSG(_suite,
                     "storage macros",
                     ( (viewed.options == storage.option_block)  &&
                       (viewed.capacity == 3u)                   &&
                       (viewed.value_capacity == 24u)            &&
                       (viewed.count == 0u) ),
                     "D_OPTION_SET_VIEW reads the widths from the storage, "
                     "the block rounded up to whole uint64_ts");

    d_internal_set_put(&f,
                       D_TESTS_SET_FOO,
                       77);
    memcpy(&first,
           f.set.values,
           1u);
    d_option_set_clear(&f.set);
    d_option_set_clear(NULL);
    D_TEST_CHECK_MSG(_suite,
                     "clear",
                     ( (f.set.count == 0u)            &&
                       (f.set.value_used == 0u)       &&
                       (f.set.capacity == 5u)         &&
                       (f.set.value_capacity == 40u)  &&
                       (f.set.values[0] == first)     &&
                       (!d_option_set_contains(&f.set,
                                               D_TESTS_SET_FOO)) ),
                     "clearing empties the counts and keeps the room and "
                     "the bytes; a null set is ignored");

    return;
}

/*
d_tests_set_validity
  The invariants, checked rather than trusted.
  Tests the following:
  - a set built through the header is valid; a null set is not
  - counts past their room, cells counted but missing, a malformed cell, a
    slot past the bytes in use, a repeated key and two key types are each
    not valid
*/
static
void
d_tests_set_validity(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f      = { 0 };
    struct dj_option_set        broken = { 0 };

    (void)d_test_suite_test(_suite,
                            "validity");
    (void)d_test_suite_describe(
        _suite,
        "each invariant, broken by hand, makes a set not valid");

    d_internal_set_init(&f);
    d_internal_set_put(&f,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAR,
                       2);
    (void)d_option_set_add_unary(&f.set,
                                 D_TESTS_SET_BAZ,
                                 D_TESTS_SET_KEY_TYPE);
    D_TEST_CHECK_MSG(_suite,
                     "built",
                     ( (d_option_set_is_valid(&f.set))  &&
                       (!d_option_set_is_valid(NULL)) ),
                     "a set built through the header is valid; a null set "
                     "is not");

    broken       = f.set;
    broken.count = broken.capacity + 1u;
    D_TEST_CHECK_MSG(_suite,
                     "cells past their room",
                     !d_option_set_is_valid(&broken),
                     "a count past the capacity is not valid");

    broken            = f.set;
    broken.value_used = broken.value_capacity + 1u;
    D_TEST_CHECK_MSG(_suite,
                     "bytes past their room",
                     !d_option_set_is_valid(&broken),
                     "bytes in use past the value capacity are not valid");

    broken         = f.set;
    broken.options = NULL;
    D_TEST_CHECK_MSG(_suite,
                     "cells missing",
                     !d_option_set_is_valid(&broken),
                     "cells counted but not there are not valid");

    broken = f.set;
    f.cells[1].flags |= 0x00000100u;
    D_TEST_CHECK_MSG(_suite,
                     "malformed cell",
                     !d_option_set_is_valid(&broken),
                     "a cell with a reserved flag bit is not valid");
    f.cells[1].flags &= ~0x00000100u;

    broken            = f.set;
    broken.value_used = 4u;
    D_TEST_CHECK_MSG(_suite,
                     "slot past the bytes in use",
                     !d_option_set_is_valid(&broken),
                     "a slot reaching past the bytes in use is not valid");

    f.cells[2].key = D_TESTS_SET_FOO;
    D_TEST_CHECK_MSG(_suite,
                     "repeated key",
                     !d_option_set_is_valid(&f.set),
                     "a key held twice is not valid: multiplicity 1");
    f.cells[2].key = D_TESTS_SET_BAZ;

    f.cells[2].key_type = D_TESTS_SET_OTHER_TYPE;
    D_TEST_CHECK_MSG(_suite,
                     "two key types",
                     !d_option_set_is_valid(&f.set),
                     "a set of two key types is not valid");
    f.cells[2].key_type = D_TESTS_SET_KEY_TYPE;

    D_TEST_CHECK_MSG(_suite,
                     "restored",
                     d_option_set_is_valid(&f.set),
                     "undoing each break makes the set valid again");

    return;
}


//==============================================================================
// 3.  POPULATION
//==============================================================================

/*
d_tests_set_add
  Adding a valued cell.
  Tests the following:
  - each add gives the next index, packs the slot under its alignment from
    the high-water mark, zeroes it, and moves the mark to its end
  - an alignment of 0 is taken as 1
  - a duplicate key, another key type, no room for a cell and no room for
    the bytes are refused, each with its status, and leave the set as it was
  - a null set is INVALID_ARGUMENT
*/
static
void
d_tests_set_add(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f      = { 0 };
    struct dj_option_result     r      = { 0 };
    const struct dj_option*     cell   = NULL;
    uint32_t                    count  = 0u;
    uint32_t                    used   = 0u;
    int32_t                     zero   = 1;

    (void)d_test_suite_test(_suite,
                            "add");
    (void)d_test_suite_describe(
        _suite,
        "indices, packing under alignment, zeroing, and each refusal");

    d_internal_set_init_room(&f,
                             4u,
                             24u);

    r = d_option_set_add(&f.set, D_TESTS_SET_FOO, D_TESTS_SET_KEY_TYPE,
                         D_TESTS_SET_VALUE_TYPE, 1u, 1u);
    D_TEST_CHECK_MSG(_suite,
                     "first",
                     ( (r.is_ok)                        &&
                       (r.payload.value == 0u)          &&
                       (f.cells[0].value_offset == 0u)  &&
                       (f.set.value_used == 1u)         &&
                       (f.set.values[0] == 0u) ),
                     "the first add is index 0, at offset 0, zeroed");

    r    = d_option_set_add(&f.set, D_TESTS_SET_BAR, D_TESTS_SET_KEY_TYPE,
                            D_TESTS_SET_VALUE_TYPE, 4u, 4u);
    cell = d_option_set_at_const(&f.set,
                                 1u);
    (void)d_option_set_get(&f.set, D_TESTS_SET_BAR, &zero, sizeof(zero));
    D_TEST_CHECK_MSG(_suite,
                     "aligned",
                     ( (r.is_ok)                   &&
                       (r.payload.value == 1u)     &&
                       (cell != NULL)              &&
                       (cell->value_offset == 4u)  &&
                       (cell->value_size == 4u)    &&
                       (f.set.value_used == 8u)    &&
                       (zero == 0)                 &&
                       (!d_option_is_assigned(cell)) ),
                     "an int32 after a byte packs at 4, zeroed, unassigned");

    r    = d_option_set_add(&f.set, D_TESTS_SET_BAZ, D_TESTS_SET_KEY_TYPE,
                            D_TESTS_SET_VALUE_TYPE, 3u, 0u);
    cell = d_option_set_at_const(&f.set,
                                 2u);
    D_TEST_CHECK_MSG(_suite,
                     "alignment 0",
                     ( (r.is_ok)                   &&
                       (cell != NULL)              &&
                       (cell->value_offset == 8u)  &&
                       (f.set.value_used == 11u) ),
                     "an alignment of 0 is taken as 1");

    count = f.set.count;
    used  = f.set.value_used;

    D_TEST_CHECK_MSG(_suite,
                     "duplicate",
                     d_internal_set_status(
                         d_option_set_add(&f.set, D_TESTS_SET_FOO,
                                          D_TESTS_SET_KEY_TYPE,
                                          D_TESTS_SET_VALUE_TYPE, 4u, 4u)) ==
                         (int32_t)D_OPTION_STATUS_KEY_DUPLICATE,
                     "a key already held is KEY_DUPLICATE");
    D_TEST_CHECK_MSG(_suite,
                     "key type",
                     d_internal_set_status(
                         d_option_set_add(&f.set, D_TESTS_SET_QUX,
                                          D_TESTS_SET_OTHER_TYPE,
                                          D_TESTS_SET_VALUE_TYPE, 4u, 4u)) ==
                         (int32_t)D_OPTION_STATUS_KEY_TYPE_MISMATCH,
                     "a key of another type is KEY_TYPE_MISMATCH");
    D_TEST_CHECK_MSG(_suite,
                     "bytes run short",
                     d_internal_set_status(
                         d_option_set_add(&f.set, D_TESTS_SET_QUX,
                                          D_TESTS_SET_KEY_TYPE,
                                          D_TESTS_SET_VALUE_TYPE, 16u, 8u)) ==
                         (int32_t)D_OPTION_STATUS_VALUE_CAPACITY,
                     "a slot past the value block is VALUE_CAPACITY");
    D_TEST_CHECK_MSG(_suite,
                     "refusals change nothing",
                     ( (f.set.count == count)      &&
                       (f.set.value_used == used)  &&
                       (d_option_set_is_valid(&f.set)) ),
                     "a refused add leaves the set as it was");

    r = d_option_set_add(&f.set, D_TESTS_SET_QUX, D_TESTS_SET_KEY_TYPE,
                         D_TESTS_SET_VALUE_TYPE, 4u, 4u);
    D_TEST_CHECK_MSG(_suite,
                     "cells run short",
                     ( (r.is_ok)  &&
                       (d_internal_set_status(
                            d_option_set_add(&f.set, 5u,
                                             D_TESTS_SET_KEY_TYPE,
                                             D_TESTS_SET_VALUE_TYPE,
                                             1u, 1u)) ==
                        (int32_t)D_OPTION_STATUS_CAPACITY) ),
                     "a set with no room for a cell is CAPACITY");
    D_TEST_CHECK_MSG(_suite,
                     "null set",
                     d_internal_set_status(
                         d_option_set_add(NULL, D_TESTS_SET_FOO,
                                          D_TESTS_SET_KEY_TYPE,
                                          D_TESTS_SET_VALUE_TYPE, 4u, 4u)) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null set is INVALID_ARGUMENT");

    return;
}

/*
d_tests_set_add_unary
  Adding a presence-only cell.
  Tests the following:
  - a unary add gives the next index and takes no value bytes
  - a duplicate key, another key type and no room are refused, each with its
    status; a null set is INVALID_ARGUMENT
*/
static
void
d_tests_set_add_unary(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f     = { 0 };
    struct dj_option_result     r     = { 0 };
    int32_t                     value = 0;

    (void)d_test_suite_test(_suite,
                            "add unary");
    (void)d_test_suite_describe(
        _suite,
        "presence-only cells take no bytes");

    d_internal_set_init_room(&f,
                             2u,
                             16u);
    d_internal_set_put(&f,
                       D_TESTS_SET_FOO,
                       1);

    r = d_option_set_add_unary(&f.set,
                               D_TESTS_SET_BAR,
                               D_TESTS_SET_KEY_TYPE);
    D_TEST_CHECK_MSG(_suite,
                     "added",
                     ( (r.is_ok)                         &&
                       (r.payload.value == 1u)           &&
                       (f.set.value_used == 4u)          &&
                       (d_option_is_unary(&f.cells[1]))  &&
                       (d_internal_set_status(
                            d_option_set_get(&f.set, D_TESTS_SET_BAR,
                                             &value, sizeof(value))) ==
                        (int32_t)D_OPTION_STATUS_NO_VALUE) ),
                     "a unary cell takes the next index and no bytes");
    D_TEST_CHECK_MSG(_suite,
                     "duplicate",
                     d_internal_set_status(
                         d_option_set_add_unary(&f.set, D_TESTS_SET_FOO,
                                                D_TESTS_SET_KEY_TYPE)) ==
                         (int32_t)D_OPTION_STATUS_KEY_DUPLICATE,
                     "a key already held is KEY_DUPLICATE");
    D_TEST_CHECK_MSG(_suite,
                     "key type",
                     d_internal_set_status(
                         d_option_set_add_unary(&f.set, D_TESTS_SET_BAZ,
                                                D_TESTS_SET_OTHER_TYPE)) ==
                         (int32_t)D_OPTION_STATUS_KEY_TYPE_MISMATCH,
                     "a key of another type is KEY_TYPE_MISMATCH");
    D_TEST_CHECK_MSG(_suite,
                     "no room",
                     d_internal_set_status(
                         d_option_set_add_unary(&f.set, D_TESTS_SET_BAZ,
                                                D_TESTS_SET_KEY_TYPE)) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "a set with no room for a cell is CAPACITY");
    D_TEST_CHECK_MSG(_suite,
                     "null set",
                     d_internal_set_status(
                         d_option_set_add_unary(NULL, D_TESTS_SET_BAZ,
                                                D_TESTS_SET_KEY_TYPE)) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null set is INVALID_ARGUMENT");

    return;
}

/*
d_tests_set_add_cell
  Adding a cell formed elsewhere, as the C++ face's lower() does.
  Tests the following:
  - a valued cell with its bytes gives the new cell's index, as with no
    bytes, and holds the value, assigned
  - a valued cell without bytes gives its index, zeroed and unassigned
  - a unary cell goes the unary way
  - the slot is aligned to its own width, capped at eight
  - add's refusals come through; a null set or cell is INVALID_ARGUMENT
*/
static
void
d_tests_set_add_cell(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f       = { 0 };
    struct dj_option_result     r       = { 0 };
    int32_t                     seven   = 7;
    unsigned char               wide[16];
    struct dj_option            valued  = d_option_make(D_TESTS_SET_FOO,
                                                        D_TESTS_SET_KEY_TYPE,
                                                        D_TESTS_SET_VALUE_TYPE,
                                                        40u,
                                                        4u,
                                                        0u);
    struct dj_option            bare    = d_option_make(D_TESTS_SET_BAR,
                                                        D_TESTS_SET_KEY_TYPE,
                                                        D_TESTS_SET_VALUE_TYPE,
                                                        0u,
                                                        4u,
                                                        0u);
    struct dj_option            unary   =
        d_option_make_unary(D_TESTS_SET_BAZ,
                            D_TESTS_SET_KEY_TYPE);
    struct dj_option            big     = d_option_make(D_TESTS_SET_QUX,
                                                        D_TESTS_SET_KEY_TYPE,
                                                        D_TESTS_SET_VALUE_TYPE,
                                                        0u,
                                                        16u,
                                                        0u);

    (void)d_test_suite_test(_suite,
                            "add cell");
    (void)d_test_suite_describe(
        _suite,
        "a lowered cell re-packed, its index returned either way");

    memset(wide,
           0x3C,
           sizeof(wide));
    d_internal_set_init(&f);

    r = d_option_set_add_cell(&f.set, &valued, &seven);
    D_TEST_CHECK_MSG(_suite,
                     "with its bytes",
                     ( (r.is_ok)                                     &&
                       (r.payload.value == 0u)                       &&
                       (d_internal_set_value(&f.set,
                                             D_TESTS_SET_FOO) == 7)  &&
                       (f.cells[0].value_offset == 0u)               &&
                       (d_option_set_is_assigned(&f.set,
                                                 D_TESTS_SET_FOO)) ),
                     "a cell given its bytes is the new cell's index, its "
                     "offset the set's own, its value held and assigned");

    r = d_option_set_add_cell(&f.set, &bare, NULL);
    D_TEST_CHECK_MSG(_suite,
                     "without bytes",
                     ( (r.is_ok)                                     &&
                       (r.payload.value == 1u)                       &&
                       (d_internal_set_value(&f.set,
                                             D_TESTS_SET_BAR) == 0)  &&
                       (!d_option_set_is_assigned(&f.set,
                                                  D_TESTS_SET_BAR)) ),
                     "a cell without bytes is its index, zeroed, unassigned");

    r = d_option_set_add_cell(&f.set, &unary, NULL);
    D_TEST_CHECK_MSG(_suite,
                     "unary",
                     ( (r.is_ok)                         &&
                       (r.payload.value == 2u)           &&
                       (d_option_is_unary(&f.cells[2]))  &&
                       (f.set.value_used == 8u) ),
                     "a unary cell takes the unary way, and no bytes");

    (void)d_option_set_add(&f.set, 5u, D_TESTS_SET_KEY_TYPE,
                           D_TESTS_SET_VALUE_TYPE, 1u, 1u);
    r = d_option_set_add_cell(&f.set, &big, wide);
    D_TEST_CHECK_MSG(_suite,
                     "wide",
                     ( (r.is_ok)                         &&
                       (r.payload.value == 4u)           &&
                       (f.cells[4].value_offset == 16u)  &&
                       (memcmp(f.set.values + 16u,
                               wide,
                               sizeof(wide)) == 0) ),
                     "a slot wider than eight is aligned to eight");

    D_TEST_CHECK_MSG(_suite,
                     "refusal",
                     d_internal_set_status(
                         d_option_set_add_cell(&f.set, &valued, &seven)) ==
                         (int32_t)D_OPTION_STATUS_KEY_DUPLICATE,
                     "add's refusal comes through");
    D_TEST_CHECK_MSG(_suite,
                     "null",
                     ( (d_internal_set_status(
                            d_option_set_add_cell(NULL, &valued, &seven)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_add_cell(&f.set, NULL, &seven)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT) ),
                     "a null set or cell is INVALID_ARGUMENT");

    return;
}

/*
d_tests_set_remove
  Removal by key and by index.
  Tests the following:
  - removing a key gives the index it had, keeps the others' order, and
    moves no value: the bytes in use stay counted
  - removing the last cell moves nothing else
  - an absent key and an index past the last are KEY_ABSENT; a null set is
    INVALID_ARGUMENT
*/
static
void
d_tests_set_remove(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f        = { 0 };
    struct dj_option_result     r        = { 0 };
    const uint64_t              keys[]   = { D_TESTS_SET_FOO,
                                             D_TESTS_SET_BAZ };
    const int32_t               values[] = { 1, 3 };
    uint32_t                    offset   = 0u;

    (void)d_test_suite_test(_suite,
                            "remove");
    (void)d_test_suite_describe(
        _suite,
        "by key or index, order kept, no value moved");

    d_internal_set_init(&f);
    d_internal_set_put(&f,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAR,
                       2);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAZ,
                       3);
    offset = f.cells[2].value_offset;

    r = d_option_set_remove(&f.set,
                            D_TESTS_SET_BAR);
    D_TEST_CHECK_MSG(_suite,
                     "by key",
                     ( (r.is_ok)                            &&
                       (r.payload.value == 1u)              &&
                       (d_internal_set_holds(&f.set, keys, values,
                                             2u))           &&
                       (f.cells[1].value_offset == offset)  &&
                       (f.set.value_used == 12u) ),
                     "removal gives the index it had, keeps the order, and "
                     "moves no value");

    r = d_option_set_remove_at(&f.set,
                               1u);
    D_TEST_CHECK_MSG(_suite,
                     "the last",
                     ( (r.is_ok)                &&
                       (r.payload.value == 1u)  &&
                       (d_internal_set_holds(&f.set, keys, values,
                                             1u)) ),
                     "removing the last cell leaves the rest as they were");

    D_TEST_CHECK_MSG(_suite,
                     "absent",
                     ( (d_internal_set_status(
                            d_option_set_remove(&f.set,
                                                D_TESTS_SET_BAR)) ==
                        (int32_t)D_OPTION_STATUS_KEY_ABSENT)            &&
                       (d_internal_set_status(
                            d_option_set_remove_at(&f.set, 1u)) ==
                        (int32_t)D_OPTION_STATUS_KEY_ABSENT) ),
                     "an absent key, or an index past the last, is "
                     "KEY_ABSENT");
    D_TEST_CHECK_MSG(_suite,
                     "null set",
                     ( (d_internal_set_status(
                            d_option_set_remove(NULL,
                                                D_TESTS_SET_FOO)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)      &&
                       (d_internal_set_status(
                            d_option_set_remove_at(NULL, 0u)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT) ),
                     "a null set is INVALID_ARGUMENT");

    return;
}


//==============================================================================
// 4.  THE LOOKUP HALF AND THE COLUMN HALF
//==============================================================================

/*
d_tests_set_queries
  The lookup half.
  Tests the following:
  - size and emptiness, a null set empty
  - find writes the index of a key held, leaves it untouched on a miss, and
    takes a null index; a set without cells holds nothing
  - at and at_const are bounds-checked; key_at needs a cell and a place
  - the key type is the cells', 0 for an empty or null set
*/
static
void
d_tests_set_queries(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f     = { 0 };
    struct dj_option_set        none  = { 0 };
    uint32_t                    index = 99u;
    uint64_t                    key   = 99u;

    (void)d_test_suite_test(_suite,
                            "queries");
    (void)d_test_suite_describe(
        _suite,
        "the lookup half, bounds and misses included");

    d_internal_set_init(&f);
    D_TEST_CHECK_MSG(_suite,
                     "empty",
                     ( (d_option_set_size(&f.set) == 0u)  &&
                       (d_option_set_empty(&f.set))       &&
                       (d_option_set_size(NULL) == 0u)    &&
                       (d_option_set_empty(NULL))         &&
                       (d_option_set_key_type(&f.set) ==
                        (dj_type_info16)0)                &&
                       (d_option_set_key_type(NULL) ==
                        (dj_type_info16)0) ),
                     "an empty or null set has no cells and no key type");

    d_internal_set_put(&f,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAR,
                       2);
    D_TEST_CHECK_MSG(_suite,
                     "size",
                     ( (d_option_set_size(&f.set) == 2u)  &&
                       (!d_option_set_empty(&f.set))      &&
                       (d_option_set_key_type(&f.set) ==
                        D_TESTS_SET_KEY_TYPE) ),
                     "two cells, of the fixtures' key type");
    D_TEST_CHECK_MSG(_suite,
                     "find",
                     ( (d_option_set_find(&f.set, D_TESTS_SET_BAR, &index))  &&
                       (index == 1u)                                         &&
                       (d_option_set_find(&f.set, D_TESTS_SET_FOO, NULL))    &&
                       (d_option_set_contains(&f.set, D_TESTS_SET_FOO)) ),
                     "find writes the index; a null index asks presence");

    index = 99u;
    D_TEST_CHECK_MSG(_suite,
                     "miss",
                     ( (!d_option_set_find(&f.set, D_TESTS_SET_BAZ,
                                           &index))               &&
                       (index == 99u)                             &&
                       (!d_option_set_contains(&f.set,
                                               D_TESTS_SET_BAZ))  &&
                       (!d_option_set_find(NULL, D_TESTS_SET_FOO,
                                           &index))               &&
                       (!d_option_set_find(&none, D_TESTS_SET_FOO,
                                           &index))               &&
                       (index == 99u) ),
                     "a miss leaves the index untouched, so it cannot read "
                     "as index 0");
    D_TEST_CHECK_MSG(_suite,
                     "at",
                     ( (d_option_set_at(&f.set, 1u) == &f.cells[1])        &&
                       (d_option_set_at(&f.set, 2u) == NULL)               &&
                       (d_option_set_at(NULL, 0u) == NULL)                 &&
                       (d_option_set_at_const(&f.set, 0u) == &f.cells[0])  &&
                       (d_option_set_at_const(&f.set, 2u) == NULL)         &&
                       (d_option_set_at_const(NULL, 0u) == NULL) ),
                     "the cell at an index, or null past the end");
    D_TEST_CHECK_MSG(_suite,
                     "key at",
                     ( (d_option_set_key_at(&f.set, 1u, &key))   &&
                       (key == D_TESTS_SET_BAR)                  &&
                       (!d_option_set_key_at(&f.set, 2u, &key))  &&
                       (!d_option_set_key_at(&f.set, 0u, NULL))  &&
                       (key == D_TESTS_SET_BAR) ),
                     "the key at an index; false past the end or with "
                     "nowhere to put it");

    return;
}

/*
d_tests_set_access
  The column half.
  Tests the following:
  - get copies a value out; set copies one in and marks it assigned
  - an absent key is KEY_ABSENT, a unary key NO_VALUE, a width that differs
    VALUE_TYPE_MISMATCH: three statuses, never one; a null set is
    INVALID_ARGUMENT
  - is_assigned is false for an absent key or a null set
*/
static
void
d_tests_set_access(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f     = { 0 };
    struct dj_option_result     r     = { 0 };
    int32_t                     value = 0;
    int64_t                     wide  = 0;
    int32_t                     nine  = 9;

    (void)d_test_suite_test(_suite,
                            "access");
    (void)d_test_suite_describe(
        _suite,
        "the column half: three distinct refusals");

    d_internal_set_init(&f);
    (void)d_option_set_add(&f.set, D_TESTS_SET_FOO, D_TESTS_SET_KEY_TYPE,
                           D_TESTS_SET_VALUE_TYPE, 4u, 4u);
    (void)d_option_set_add_unary(&f.set,
                                 D_TESTS_SET_BAR,
                                 D_TESTS_SET_KEY_TYPE);

    D_TEST_CHECK_MSG(_suite,
                     "unassigned",
                     !d_option_set_is_assigned(&f.set,
                                               D_TESTS_SET_FOO),
                     "a cell not yet written is not assigned");

    r = d_option_set_set(&f.set, D_TESTS_SET_FOO, &nine, sizeof(nine));
    D_TEST_CHECK_MSG(_suite,
                     "set",
                     ( (r.is_ok)                &&
                       (r.payload.value == 4u)  &&
                       (d_option_set_is_assigned(&f.set,
                                                 D_TESTS_SET_FOO)) ),
                     "set writes the width and marks the cell assigned");

    r = d_option_set_get(&f.set, D_TESTS_SET_FOO, &value, sizeof(value));
    D_TEST_CHECK_MSG(_suite,
                     "get",
                     ( (r.is_ok)                &&
                       (r.payload.value == 4u)  &&
                       (value == 9) ),
                     "get copies the value out");

    D_TEST_CHECK_MSG(_suite,
                     "absent",
                     ( (d_internal_set_status(
                            d_option_set_get(&f.set, D_TESTS_SET_BAZ, &value,
                                             sizeof(value))) ==
                        (int32_t)D_OPTION_STATUS_KEY_ABSENT)          &&
                       (d_internal_set_status(
                            d_option_set_set(&f.set, D_TESTS_SET_BAZ, &nine,
                                             sizeof(nine))) ==
                        (int32_t)D_OPTION_STATUS_KEY_ABSENT) ),
                     "an absent key is KEY_ABSENT");
    D_TEST_CHECK_MSG(_suite,
                     "unary",
                     ( (d_internal_set_status(
                            d_option_set_get(&f.set, D_TESTS_SET_BAR, &value,
                                             sizeof(value))) ==
                        (int32_t)D_OPTION_STATUS_NO_VALUE)            &&
                       (d_internal_set_status(
                            d_option_set_set(&f.set, D_TESTS_SET_BAR, &nine,
                                             sizeof(nine))) ==
                        (int32_t)D_OPTION_STATUS_NO_VALUE) ),
                     "a unary key is NO_VALUE");
    D_TEST_CHECK_MSG(_suite,
                     "width",
                     ( (d_internal_set_status(
                            d_option_set_get(&f.set, D_TESTS_SET_FOO, &wide,
                                             sizeof(wide))) ==
                        (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH)  &&
                       (d_internal_set_status(
                            d_option_set_set(&f.set, D_TESTS_SET_FOO, &wide,
                                             sizeof(wide))) ==
                        (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH)  &&
                       (d_internal_set_value(&f.set,
                                             D_TESTS_SET_FOO) == 9) ),
                     "a width that differs is VALUE_TYPE_MISMATCH, and "
                     "writes nothing");
    D_TEST_CHECK_MSG(_suite,
                     "null set",
                     ( (d_internal_set_status(
                            d_option_set_get(NULL, D_TESTS_SET_FOO, &value,
                                             sizeof(value))) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)   &&
                       (d_internal_set_status(
                            d_option_set_set(NULL, D_TESTS_SET_FOO, &nine,
                                             sizeof(nine))) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)   &&
                       (!d_option_set_is_assigned(NULL,
                                                  D_TESTS_SET_FOO))  &&
                       (!d_option_set_is_assigned(&f.set,
                                                  D_TESTS_SET_BAZ)) ),
                     "a null set is INVALID_ARGUMENT, and nothing in it is "
                     "assigned");

    return;
}


//==============================================================================
// 5.  THE RELATION ALGEBRA
//==============================================================================

/*
d_tests_set_relations
  Equality, key equality, agreement and conflict.
  Tests the following:
  - key equality ignores order and values, needs equal counts and every key
  - agreement looks at the overlap only: disjoint sets agree vacuously, a
    shared key with two values does not
  - conflict is agreement's negation, and writes the first conflicting key
    in the left set's order, leaving it untouched when the sets agree
  - equality is equal keys and agreement, order aside
  - each is false for a null set
*/
static
void
d_tests_set_relations(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture lhs      = { 0 };
    struct dj_tests_set_fixture rhs      = { 0 };
    struct dj_tests_set_fixture other    = { 0 };
    struct dj_tests_set_fixture reversed = { 0 };
    uint64_t                    witness  = 0u;

    (void)d_test_suite_test(_suite,
                            "relations");
    (void)d_test_suite_describe(
        _suite,
        "four relations, each with its own quantifier");

    d_internal_set_agreeing(&lhs,
                            &rhs);
    d_internal_set_init(&reversed);
    d_internal_set_put(&reversed,
                       D_TESTS_SET_BAR,
                       2);
    d_internal_set_put(&reversed,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_init(&other);
    d_internal_set_put(&other,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_put(&other,
                       D_TESTS_SET_BAR,
                       20);

    D_TEST_CHECK_MSG(_suite,
                     "key equality",
                     ( (d_option_set_key_equal(&lhs.set, &reversed.set))  &&
                       (d_option_set_key_equal(&lhs.set, &other.set))     &&
                       (!d_option_set_key_equal(&lhs.set, &rhs.set))      &&
                       (!d_option_set_key_equal(&lhs.set, NULL))          &&
                       (!d_option_set_key_equal(NULL, &lhs.set)) ),
                     "the same keys in any order, whatever the values");

    (void)d_option_set_remove(&other.set,
                              D_TESTS_SET_BAR);
    D_TEST_CHECK_MSG(_suite,
                     "key counts",
                     !d_option_set_key_equal(&lhs.set, &other.set),
                     "a key fewer is not the same keys");
    d_internal_set_put(&other,
                       D_TESTS_SET_BAR,
                       20);

    D_TEST_CHECK_MSG(_suite,
                     "agreement",
                     ( (d_option_set_agrees(&lhs.set, &rhs.set,
                                            NULL, NULL, NULL))   &&
                       (!d_option_set_agrees(&lhs.set, &other.set,
                                             NULL, NULL, NULL))  &&
                       (!d_option_set_agrees(&lhs.set, NULL,
                                             NULL, NULL, NULL))  &&
                       (!d_option_set_agrees(NULL, &lhs.set,
                                             NULL, NULL, NULL)) ),
                     "agreement on the overlap; a null set agrees with "
                     "nothing");

    witness = 0u;
    D_TEST_CHECK_MSG(_suite,
                     "conflict",
                     ( (d_option_set_conflicts(&lhs.set, &other.set,
                                               NULL, NULL, NULL,
                                               &witness))  &&
                       (witness == D_TESTS_SET_BAR)        &&
                       (d_option_set_conflicts(&lhs.set, &other.set,
                                               NULL, NULL, NULL,
                                               NULL)) ),
                     "a conflict writes its witness, the shared key with "
                     "two values; a null place is allowed");

    witness = 99u;
    D_TEST_CHECK_MSG(_suite,
                     "no conflict",
                     ( (!d_option_set_conflicts(&lhs.set, &rhs.set,
                                                NULL, NULL, NULL,
                                                &witness))  &&
                       (witness == 99u)                     &&
                       (!d_option_set_conflicts(NULL, &rhs.set,
                                                NULL, NULL, NULL,
                                                &witness))  &&
                       (!d_option_set_conflicts(&lhs.set, NULL,
                                                NULL, NULL, NULL,
                                                &witness)) ),
                     "agreeing sets do not conflict, and leave the witness "
                     "untouched; nor does a null set");

    d_internal_set_init(&other);
    d_internal_set_put(&other,
                       D_TESTS_SET_QUX,
                       4);
    D_TEST_CHECK_MSG(_suite,
                     "vacuous",
                     ( (d_option_set_agrees(&lhs.set, &other.set,
                                            NULL, NULL, NULL))          &&
                       (!d_option_set_equal(&lhs.set, &other.set,
                                            NULL, NULL, NULL)) ),
                     "disjoint sets agree vacuously, and are not equal");
    D_TEST_CHECK_MSG(_suite,
                     "equality",
                     ( (d_option_set_equal(&lhs.set, &reversed.set,
                                           NULL, NULL, NULL))   &&
                       (!d_option_set_equal(&lhs.set, &rhs.set,
                                            NULL, NULL, NULL))  &&
                       (!d_option_set_equal(&lhs.set, NULL,
                                            NULL, NULL, NULL)) ),
                     "equal keys, agreeing everywhere, in any order");

    return;
}


//==============================================================================
// 6.  UNION AND INTERSECTION
//==============================================================================

/*
d_tests_set_intersections
  The identity-filtered intersection and the key intersection.
  Tests the following:
  - the intersection keeps a shared key only where both sets hold the same
    option, with the left's value and order, and clears its output first
  - the key intersection measures with a null buffer, fills one, and is
    BUFFER_TOO_SMALL for a short one, which holds the first keys
  - a null set, or an output that is an input, is INVALID_ARGUMENT; an
    output with no room is CAPACITY
*/
static
void
d_tests_set_intersections(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture lhs     = { 0 };
    struct dj_tests_set_fixture rhs     = { 0 };
    struct dj_tests_set_fixture out     = { 0 };
    struct dj_tests_set_fixture small   = { 0 };
    struct dj_option_result     r       = { 0 };
    uint64_t                    keys[2] = { 0u, 0u };
    const uint64_t              k_bar[] = { D_TESTS_SET_BAR };
    const int32_t               v_bar[] = { 2 };

    (void)d_test_suite_test(_suite,
                            "intersections");
    (void)d_test_suite_describe(
        _suite,
        "by identity, and by key in two calls");

    // lhs { FOO: 1, BAR: 2, BAZ: 30 }, rhs { BAR: 2, BAZ: 3 }
    d_internal_set_agreeing(&lhs,
                            &rhs);
    d_internal_set_put(&lhs,
                       D_TESTS_SET_BAZ,
                       30);
    d_internal_set_init(&out);
    d_internal_set_put(&out,
                       D_TESTS_SET_QUX,
                       4);

    r = d_option_set_intersection(&out.set, &lhs.set, &rhs.set,
                                  NULL, NULL, NULL);
    D_TEST_CHECK_MSG(_suite,
                     "by identity",
                     ( (r.is_ok)                &&
                       (r.payload.value == 1u)  &&
                       (d_internal_set_holds(&out.set, k_bar, v_bar,
                                             1u)) ),
                     "only BAR, where both hold the same option; BAZ's two "
                     "values keep it out, and the output was cleared");

    r = d_option_set_key_intersection(&lhs.set, &rhs.set, NULL, 0u);
    D_TEST_CHECK_MSG(_suite,
                     "measure",
                     ( (r.is_ok)  &&
                       (r.payload.value == 2u) ),
                     "a null buffer measures: two shared keys");

    r = d_option_set_key_intersection(&lhs.set, &rhs.set, keys, 2u);
    D_TEST_CHECK_MSG(_suite,
                     "by key",
                     ( (r.is_ok)                     &&
                       (r.payload.value == 2u)       &&
                       (keys[0] == D_TESTS_SET_BAR)  &&
                       (keys[1] == D_TESTS_SET_BAZ) ),
                     "the shared keys, values not consulted, in the left's "
                     "order");

    keys[0] = 0u;
    keys[1] = 0u;
    r       = d_option_set_key_intersection(&lhs.set, &rhs.set, keys, 1u);
    D_TEST_CHECK_MSG(_suite,
                     "short buffer",
                     ( (d_option_result_status(&r) ==
                        (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL)  &&
                       (keys[0] == D_TESTS_SET_BAR)                 &&
                       (keys[1] == 0u) ),
                     "a buffer too short is BUFFER_TOO_SMALL, and holds the "
                     "first keys it has room for");

    D_TEST_CHECK_MSG(_suite,
                     "refusals",
                     ( (d_internal_set_status(
                            d_option_set_key_intersection(NULL, &rhs.set,
                                                          keys, 2u)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_key_intersection(&lhs.set, NULL,
                                                          keys, 2u)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_intersection(NULL, &lhs.set,
                                                      &rhs.set, NULL,
                                                      NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_intersection(&out.set, NULL,
                                                      &rhs.set, NULL,
                                                      NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_intersection(&out.set, &lhs.set,
                                                      NULL, NULL,
                                                      NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_intersection(&lhs.set, &lhs.set,
                                                      &rhs.set, NULL,
                                                      NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_intersection(&rhs.set, &lhs.set,
                                                      &rhs.set, NULL,
                                                      NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT) ),
                     "a null set, or an output that is an input, is "
                     "INVALID_ARGUMENT");

    d_internal_set_init_room(&small,
                             0u,
                             D_TESTS_SET_BYTES);
    D_TEST_CHECK_MSG(_suite,
                     "no room",
                     d_internal_set_status(
                         d_option_set_intersection(&small.set, &lhs.set,
                                                   &rhs.set, NULL, NULL,
                                                   NULL)) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "an output with no room is CAPACITY");

    return;
}

/*
d_tests_set_union
  The partial union.
  Tests the following:
  - agreeing sets unite: the left's cells, then the right's the left lacks
  - conflicting sets have no union: CONFLICT, formal, the output untouched
  - sets of two key types meet KEY_TYPE_MISMATCH
  - a null set, or an output that is an input, is INVALID_ARGUMENT; an
    output too small is CAPACITY
*/
static
void
d_tests_set_union(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture lhs      = { 0 };
    struct dj_tests_set_fixture rhs      = { 0 };
    struct dj_tests_set_fixture out      = { 0 };
    struct dj_tests_set_fixture typed    = { 0 };
    struct dj_option_result     r        = { 0 };
    const uint64_t              keys[]   = { D_TESTS_SET_FOO,
                                             D_TESTS_SET_BAR,
                                             D_TESTS_SET_BAZ };
    const int32_t               values[] = { 1, 2, 3 };

    (void)d_test_suite_test(_suite,
                            "union");
    (void)d_test_suite_describe(
        _suite,
        "defined only on agreeing sets");

    d_internal_set_agreeing(&lhs,
                            &rhs);
    d_internal_set_init(&out);

    r = d_option_set_union(&out.set, &lhs.set, &rhs.set, NULL, NULL, NULL);
    D_TEST_CHECK_MSG(_suite,
                     "agreeing",
                     ( (r.is_ok)                &&
                       (r.payload.value == 3u)  &&
                       (d_internal_set_holds(&out.set, keys, values,
                                             3u)) ),
                     "the left's cells, then the right's the left lacks");

    (void)d_option_set_set(&rhs.set, D_TESTS_SET_BAR, &values[2],
                           sizeof(int32_t));
    r = d_option_set_union(&out.set, &lhs.set, &rhs.set, NULL, NULL, NULL);
    D_TEST_CHECK_MSG(_suite,
                     "conflicting",
                     ( (d_option_result_status(&r) ==
                        (int32_t)D_OPTION_STATUS_CONFLICT)       &&
                       (d_internal_set_holds(&out.set, keys, values,
                                             3u)) ),
                     "conflicting sets have no union: CONFLICT, and the "
                     "output is untouched");

    d_internal_set_init(&typed);
    (void)d_option_set_add_unary(&typed.set,
                                 D_TESTS_SET_QUX,
                                 D_TESTS_SET_OTHER_TYPE);
    r = d_option_set_union(&out.set, &lhs.set, &typed.set, NULL, NULL, NULL);
    D_TEST_CHECK_MSG(_suite,
                     "two key types",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_KEY_TYPE_MISMATCH,
                     "sets of two key types meet KEY_TYPE_MISMATCH");

    D_TEST_CHECK_MSG(_suite,
                     "refusals",
                     ( (d_internal_set_status(
                            d_option_set_union(NULL, &lhs.set, &rhs.set,
                                               NULL, NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_union(&out.set, NULL, &rhs.set,
                                               NULL, NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_union(&out.set, &lhs.set, NULL,
                                               NULL, NULL, NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_union(&lhs.set, &lhs.set,
                                               &rhs.set, NULL, NULL,
                                               NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
                       (d_internal_set_status(
                            d_option_set_union(&rhs.set, &lhs.set,
                                               &rhs.set, NULL, NULL,
                                               NULL)) ==
                        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT) ),
                     "a null set, or an output that is an input, is "
                     "INVALID_ARGUMENT");

    (void)d_option_set_set(&rhs.set, D_TESTS_SET_BAR, &values[1],
                           sizeof(int32_t));
    d_internal_set_init_room(&out,
                             1u,
                             D_TESTS_SET_BYTES);
    D_TEST_CHECK_MSG(_suite,
                     "left too big",
                     d_internal_set_status(
                         d_option_set_union(&out.set, &lhs.set, &rhs.set,
                                            NULL, NULL, NULL)) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "an output too small for the left is CAPACITY");

    d_internal_set_init_room(&out,
                             2u,
                             D_TESTS_SET_BYTES);
    D_TEST_CHECK_MSG(_suite,
                     "right too big",
                     d_internal_set_status(
                         d_option_set_union(&out.set, &lhs.set, &rhs.set,
                                            NULL, NULL, NULL)) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "an output with room for the left alone is CAPACITY");

    return;
}


//==============================================================================
// 7.  TRAVERSAL, ORDER AND SIZE
//==============================================================================

/*
d_tests_set_traversal
  The walk and the fold.
  Tests the following:
  - a walk visits every cell in order and reports the count; a step that
    stops it reports how far it got; a null set or step visits nothing
  - a fold sums every cell and is true; a step that refuses stops it, false;
    a null set or step is false
*/
static
void
d_tests_set_traversal(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f       = { 0 };
    struct dj_tests_set_tally   tally   = { 0 };
    uint64_t                    sum     = 0u;
    uint64_t                    refused = D_TESTS_SET_BAR;

    (void)d_test_suite_test(_suite,
                            "traversal");
    (void)d_test_suite_describe(
        _suite,
        "the walk in declaration order, and the fold");

    d_internal_set_init(&f);
    d_internal_set_put(&f,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAR,
                       2);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAZ,
                       3);

    tally.stop_at = 99u;
    D_TEST_CHECK_MSG(_suite,
                     "walk",
                     ( (d_option_set_for_each(&f.set,
                                              &d_internal_set_visit,
                                              &tally) == 3u)  &&
                       (tally.visits == 3u)                   &&
                       (tally.key_sum == 6u)                  &&
                       (tally.last_index == 2u) ),
                     "every cell, in order, the count reported");

    memset(&tally,
           0,
           sizeof(tally));
    tally.stop_at = 1u;
    D_TEST_CHECK_MSG(_suite,
                     "stopped",
                     ( (d_option_set_for_each(&f.set,
                                              &d_internal_set_visit,
                                              &tally) == 2u)  &&
                       (tally.visits == 2u) ),
                     "a step that stops the walk at index 1 reports 2");
    D_TEST_CHECK_MSG(_suite,
                     "walk nothing",
                     ( (d_option_set_for_each(NULL,
                                              &d_internal_set_visit,
                                              &tally) == 0u)  &&
                       (d_option_set_for_each(&f.set,
                                              NULL,
                                              &tally) == 0u) ),
                     "a null set or step visits nothing");

    D_TEST_CHECK_MSG(_suite,
                     "fold",
                     ( (d_option_set_fold(&f.set, &sum,
                                          &d_internal_set_sum_keys,
                                          NULL))  &&
                       (sum == 6u) ),
                     "a fold over every cell is true");

    sum = 0u;
    D_TEST_CHECK_MSG(_suite,
                     "refused",
                     ( (!d_option_set_fold(&f.set, &sum,
                                           &d_internal_set_sum_keys,
                                           &refused))  &&
                       (sum == 1u) ),
                     "a step that refuses stops the fold, false");
    D_TEST_CHECK_MSG(_suite,
                     "fold nothing",
                     ( (!d_option_set_fold(NULL, &sum,
                                           &d_internal_set_sum_keys,
                                           NULL))  &&
                       (!d_option_set_fold(&f.set, &sum, NULL, NULL)) ),
                     "a null set or step is false");

    return;
}

/*
d_tests_set_canon_and_size
  Canonical order and the size on disk.
  Tests the following:
  - an empty set is canonical; a null one is not
  - canon sorts the cells by key, moves no value byte, and is idempotent
  - the size is the cells' plus the bytes in use; 0 for a null set
*/
static
void
d_tests_set_canon_and_size(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f        = { 0 };
    struct dj_option_result     r        = { 0 };
    const uint64_t              keys[]   = { D_TESTS_SET_FOO,
                                             D_TESTS_SET_BAR,
                                             D_TESTS_SET_BAZ };
    const int32_t               values[] = { 1, 2, 3 };
    uint32_t                    offset   = 0u;
    uint64_t                    block[D_TESTS_SET_BYTES / 8];

    (void)d_test_suite_test(_suite,
                            "canon and size");
    (void)d_test_suite_describe(
        _suite,
        "ascending by key, no value moved; the size by arithmetic");

    d_internal_set_init(&f);
    D_TEST_CHECK_MSG(_suite,
                     "empty",
                     ( (d_option_set_is_canon(&f.set))         &&
                       (!d_option_set_is_canon(NULL))          &&
                       (d_option_set_byte_size(&f.set) == 0u)  &&
                       (d_option_set_byte_size(NULL) == 0u) ),
                     "an empty set is canonical and takes nothing; a null "
                     "set is not canonical");

    d_internal_set_put(&f,
                       D_TESTS_SET_BAZ,
                       3);
    d_internal_set_put(&f,
                       D_TESTS_SET_FOO,
                       1);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAR,
                       2);
    offset = f.cells[0].value_offset;
    memcpy(block,
           f.block,
           sizeof(block));

    D_TEST_CHECK_MSG(_suite,
                     "not canonical",
                     !d_option_set_is_canon(&f.set),
                     "keys out of order are not canonical");
    D_TEST_CHECK_MSG(_suite,
                     "size",
                     d_option_set_byte_size(&f.set) ==
                         ((3u * sizeof(struct dj_option)) + 12u),
                     "three cells and twelve bytes in use");

    r = d_option_set_canon(&f.set);
    D_TEST_CHECK_MSG(_suite,
                     "canon",
                     ( (d_option_set_is_canon(&f.set))                   &&
                       (r.is_ok)                                         &&
                       (r.payload.value == 3u)                           &&
                       (d_internal_set_holds(&f.set, keys, values, 3u))  &&
                       (f.cells[2].value_offset == offset)               &&
                       (memcmp(block, f.block, sizeof(block)) == 0) ),
                     "the cells sorted by key, every value where it was");

    r = d_option_set_canon(&f.set);
    D_TEST_CHECK_MSG(_suite,
                     "idempotent",
                     ( (r.is_ok)  &&
                       (d_internal_set_holds(&f.set, keys, values, 3u)) ),
                     "canon of a canonical set changes nothing");
    D_TEST_CHECK_MSG(_suite,
                     "null",
                     d_internal_set_status(d_option_set_canon(NULL)) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null set is INVALID_ARGUMENT");

    return;
}

/*
d_tests_set_compact
  Compaction.
  Tests the following:
  - after a removal, compaction gives back the hole, slides every slot down
    under the alignment it had, and every value reads as it did
  - a set with no hole gives back nothing; a null set is INVALID_ARGUMENT
*/
static
void
d_tests_set_compact(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_set_fixture f     = { 0 };
    struct dj_option_result     r     = { 0 };
    uint64_t                    big   = 0x0102030405060708u;
    uint64_t                    read  = 0u;
    unsigned char               small = 0x5Au;
    unsigned char               byte  = 0u;

    (void)d_test_suite_test(_suite,
                            "compact");
    (void)d_test_suite_describe(
        _suite,
        "the hole given back, alignment kept, values unchanged");

    // FOO: a byte at 0; BAR: an int32 at 4; BAZ: a uint64 at 8; QUX: a byte
    // at 16
    d_internal_set_init(&f);
    (void)d_option_set_add(&f.set, D_TESTS_SET_FOO, D_TESTS_SET_KEY_TYPE,
                           D_TESTS_SET_VALUE_TYPE, 1u, 1u);
    d_internal_set_put(&f,
                       D_TESTS_SET_BAR,
                       2);
    (void)d_option_set_add(&f.set, D_TESTS_SET_BAZ, D_TESTS_SET_KEY_TYPE,
                           D_TESTS_SET_VALUE_TYPE, 8u, 8u);
    (void)d_option_set_set(&f.set, D_TESTS_SET_BAZ, &big, sizeof(big));
    (void)d_option_set_add(&f.set, D_TESTS_SET_QUX, D_TESTS_SET_KEY_TYPE,
                           D_TESTS_SET_VALUE_TYPE, 1u, 1u);
    (void)d_option_set_set(&f.set, D_TESTS_SET_QUX, &small, 1u);

    r = d_option_set_compact(&f.set);
    D_TEST_CHECK_MSG(_suite,
                     "no hole",
                     ( (r.is_ok)                &&
                       (r.payload.value == 0u)  &&
                       (f.set.value_used == 17u) ),
                     "a set with no hole gives back nothing");

    (void)d_option_set_remove(&f.set,
                              D_TESTS_SET_BAR);
    r = d_option_set_compact(&f.set);
    (void)d_option_set_get(&f.set, D_TESTS_SET_BAZ, &read, sizeof(read));
    (void)d_option_set_get(&f.set, D_TESTS_SET_QUX, &byte, 1u);
    D_TEST_CHECK_MSG(_suite,
                     "hole",
                     ( (r.is_ok)                         &&
                       (f.cells[1].value_offset == 8u)   &&
                       (f.cells[2].value_offset == 16u)  &&
                       (r.payload.value == 0u)           &&
                       (read == big)                     &&
                       (byte == small)                   &&
                       (d_option_set_is_valid(&f.set)) ),
                     "BAR's four bytes cannot be given back: BAZ keeps its "
                     "eight-byte alignment, so it stays at 8, and QUX "
                     "after it");

    (void)d_option_set_remove(&f.set,
                              D_TESTS_SET_BAZ);
    r = d_option_set_compact(&f.set);
    (void)d_option_set_get(&f.set, D_TESTS_SET_QUX, &byte, 1u);
    D_TEST_CHECK_MSG(_suite,
                     "given back",
                     ( (r.is_ok)                        &&
                       (r.payload.value == 15u)         &&
                       (f.set.value_used == 2u)         &&
                       (f.cells[1].value_offset == 1u)  &&
                       (byte == small) ),
                     "with BAZ gone, QUX slides to 1 and fifteen bytes come "
                     "back");
    D_TEST_CHECK_MSG(_suite,
                     "null",
                     d_internal_set_status(d_option_set_compact(NULL)) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null set is INVALID_ARGUMENT");

    return;
}


//==============================================================================
// 8.  THE SECTION
//==============================================================================

/*
d_tests_option_set_contracts
  The section: option's module, the set's block, each part of the header a
  test.
*/
void
d_tests_option_set_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "option");
    (void)d_test_suite_block(_suite,
                             "the set's contracts");

    d_tests_set_construction(_suite);
    d_tests_set_validity(_suite);
    d_tests_set_add(_suite);
    d_tests_set_add_unary(_suite);
    d_tests_set_add_cell(_suite);
    d_tests_set_remove(_suite);
    d_tests_set_queries(_suite);
    d_tests_set_access(_suite);
    d_tests_set_relations(_suite);
    d_tests_set_intersections(_suite);
    d_tests_set_union(_suite);
    d_tests_set_traversal(_suite);
    d_tests_set_canon_and_size(_suite);
    d_tests_set_compact(_suite);

    return;
}
