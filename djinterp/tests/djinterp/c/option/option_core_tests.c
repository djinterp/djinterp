/*******************************************************************************
* djinterp [option]                                          option_core_tests.c
*
*   The option core's contracts, in DTest's C face. option_common.h: every
* status's name and message, the two status ranges, results and their status,
* a null result among them; cells made, checked and inspected, a null cell
* among them; the key-only order; the identity projection and structural
* carrier equality; identity, under the identity projection and under one of
* a test's own; and slots, read and written, with each refusal the header
* names. option_override_common.h: a policy's validity, the five named
* policies over one pair of sets, the merge modes, the identity and
* commutation laws, the engine's refusals and capacity, the in-place merge,
* and composition as a left fold.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_core_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./option_core_tests.h"  // corresponding header

// std
#include <string.h>  // memcpy, memset, strcmp
// djinterp
#include "../../../../inc/djinterp/c/option/option_override_common.h"  // merges


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// dj_tests_core_key
//   enum: the keys the fixtures use, of one key type.
enum dj_tests_core_key
{
    D_TESTS_CORE_FOO = 1,
    D_TESTS_CORE_BAR = 2,
    D_TESTS_CORE_BAZ = 3
};

// D_TESTS_CORE_KEY_TYPE
//   constant: the fixtures' key type.
#define D_TESTS_CORE_KEY_TYPE    ((dj_type_info16)7)

// D_TESTS_CORE_VALUE_TYPE
//   constant: the fixtures' value type, an int32.
#define D_TESTS_CORE_VALUE_TYPE  ((dj_type_info16)9)

// D_TESTS_CORE_CELLS
//   constant: a fixture's room, in cells.
#define D_TESTS_CORE_CELLS  8

// D_TESTS_CORE_BYTES
//   constant: a fixture's room, in value bytes.
#define D_TESTS_CORE_BYTES  128

// dj_tests_core_fixture
//   struct: a small set of int32 values and its storage.
struct dj_tests_core_fixture
{
    uint64_t             block[D_TESTS_CORE_BYTES / 8];
    struct dj_option     cells[D_TESTS_CORE_CELLS];
    struct dj_option_set set;
};

/**
 * @brief Makes a fixture's set, empty, over its own storage, with room for
 *        some cells and bytes.
 *
 * @param[out] _f      the fixture.
 * @param[in]  _cells  its room, in cells; at most D_TESTS_CORE_CELLS.
 * @param[in]  _bytes  its room, in value bytes; at most D_TESTS_CORE_BYTES.
 */
static
void
d_internal_core_init_room(
    struct dj_tests_core_fixture* _f,
    uint32_t                      _cells,
    uint32_t                      _bytes
)
{
    memset(_f,
           0,
           sizeof(*_f));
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
d_internal_core_init(
    struct dj_tests_core_fixture* _f
)
{
    d_internal_core_init_room(_f,
                              D_TESTS_CORE_CELLS,
                              D_TESTS_CORE_BYTES);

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
d_internal_core_put(
    struct dj_tests_core_fixture* _f,
    uint64_t                      _key,
    int32_t                       _value
)
{
    (void)d_option_set_add(&_f->set,
                           _key,
                           D_TESTS_CORE_KEY_TYPE,
                           D_TESTS_CORE_VALUE_TYPE,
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
d_internal_core_value(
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
 * @brief A key's value read as eight bytes, which a slot of another width
 *        refuses.
 *
 * @param[in] _set  the set.
 * @param[in] _key  the key.
 * @return its value, or INT64_MIN where the key is absent or its slot is
 *         not eight bytes wide.
 */
static
int64_t
d_internal_core_wide(
    const struct dj_option_set* _set,
    uint64_t                    _key
)
{
    int64_t                 value = 0;
    struct dj_option_result read  = d_option_set_get(_set,
                                                     _key,
                                                     &value,
                                                     sizeof(value));

    return read.is_ok ? value : INT64_MIN;
}

/**
 * @brief The base and delta the policies are tried on: base { FOO: 1,
 *        BAR: 2 }, delta { BAR: 20, BAZ: 30 } - one key each alone, one
 *        shared.
 *
 * @param[out] _base   the base.
 * @param[out] _delta  the delta.
 */
static
void
d_internal_core_pair(
    struct dj_tests_core_fixture* _base,
    struct dj_tests_core_fixture* _delta
)
{
    d_internal_core_init(_base);
    d_internal_core_put(_base,
                        D_TESTS_CORE_FOO,
                        1);
    d_internal_core_put(_base,
                        D_TESTS_CORE_BAR,
                        2);
    d_internal_core_init(_delta);
    d_internal_core_put(_delta,
                        D_TESTS_CORE_BAR,
                        20);
    d_internal_core_put(_delta,
                        D_TESTS_CORE_BAZ,
                        30);

    return;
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
d_internal_core_holds(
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
             (d_internal_core_value(_set,
                                    key) != _values[i]) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief A value comparator that calls every pair of int32s equal when they
 *        agree in parity, to show a comparator decides in place of the bytes.
 *
 * @param[in] _lhs      one int32.
 * @param[in] _rhs      the other.
 * @param[in] _context  a counter of the calls, or NULL.
 * @return whether they share their parity.
 */
static
bool
d_internal_core_same_parity(
    const void* _lhs,
    const void* _rhs,
    void*       _context
)
{
    int32_t lhs = 0;
    int32_t rhs = 0;

    memcpy(&lhs,
           _lhs,
           sizeof(lhs));
    memcpy(&rhs,
           _rhs,
           sizeof(rhs));

    // count the call, where there is a counter
    if (_context != NULL)
    {
        ++*(int*)_context;
    }

    return ( (lhs % 2) == (rhs % 2) );
}

/**
 * @brief A projection that reads every cell as one fixed int32 from its
 *        context, so any two valued cells project alike.
 *
 * @param[in] _option   the cell.
 * @param[in] _values   its block; unused.
 * @param[in] _context  the int32.
 * @return the carrier over the context's int32; absent for a unary cell.
 */
static
struct dj_option_carrier
d_internal_core_project_fixed(
    const struct dj_option* _option,
    const unsigned char*    _values,
    void*                   _context
)
{
    struct dj_option_carrier carrier = D_OPTION_CARRIER_ABSENT;

    (void)_values;

    // a unary cell has no value to stand for
    if (d_option_is_unary(_option))
    {
        return carrier;
    }

    carrier.data      = _context;
    carrier.size      = (uint32_t)sizeof(int32_t);
    carrier.has_value = 1u;

    return carrier;
}

/**
 * @brief An on_both hook that fails with a status of its own.
 *
 * @param[in]  _base          the base's cell; unused.
 * @param[in]  _base_values   its block; unused.
 * @param[in]  _delta         the delta's cell; unused.
 * @param[in]  _delta_values  its block; unused.
 * @param[out] _out           unused.
 * @param[out] _out_bytes     unused.
 * @param[in]  _context       unused.
 * @return -D_OPTION_STATUS_CONFLICT.
 */
static
int32_t
d_internal_core_refuse_both(
    const struct dj_option* _base,
    const unsigned char*    _base_values,
    const struct dj_option* _delta,
    const unsigned char*    _delta_values,
    struct dj_option*       _out,
    const void**            _out_bytes,
    void*                   _context
)
{
    (void)_base; (void)_base_values; (void)_delta; (void)_delta_values;
    (void)_out; (void)_out_bytes; (void)_context;

    return -((int32_t)D_OPTION_STATUS_CONFLICT);
}


//==============================================================================
// 2.  OPTION_COMMON.H
//==============================================================================

/*
d_tests_core_statuses
  Statuses and results.
  Tests the following:
  - every status has a name and a message of its own; a value outside the
    enum reads as UNKNOWN and as an unknown status
  - the formal and mechanical ranges split at the floor, OK in neither
  - d_option_ok and d_option_fail carry what they are given, and a result's
    status is OK, its error, or INVALID_ARGUMENT for a null result
*/
static
void
d_tests_core_statuses(
    struct dj_test_suite* _suite
)
{
    static const enum dj_option_status statuses[] =
    {
        D_OPTION_STATUS_OK,
        D_OPTION_STATUS_KEY_ABSENT,
        D_OPTION_STATUS_KEY_DUPLICATE,
        D_OPTION_STATUS_VALUE_TYPE_MISMATCH,
        D_OPTION_STATUS_KEY_TYPE_MISMATCH,
        D_OPTION_STATUS_NO_VALUE,
        D_OPTION_STATUS_POLICY_REJECTED,
        D_OPTION_STATUS_CONFLICT,
        D_OPTION_STATUS_INVALID_ARGUMENT,
        D_OPTION_STATUS_BUFFER_TOO_SMALL,
        D_OPTION_STATUS_CAPACITY,
        D_OPTION_STATUS_VALUE_CAPACITY,
        D_OPTION_STATUS_NO_MEMORY
    };
    const size_t            count    = sizeof(statuses) / sizeof(statuses[0]);
    bool                    named    = true;
    bool                    distinct = true;
    struct dj_option_result ok       = d_option_ok(5u);
    struct dj_option_result fail     =
        d_option_fail((int32_t)D_OPTION_STATUS_CAPACITY);

    (void)d_test_suite_test(_suite,
                            "statuses and results");
    (void)d_test_suite_describe(
        _suite,
        "each status named and explained; results carry what they are given");

    for (size_t i = 0u; i < count; ++i)
    {
        const char* name    = d_option_status_name(statuses[i]);
        const char* message = d_option_status_message(statuses[i]);

        // a name and a message, neither the fallback
        if ( (name == NULL)                  ||
             (message == NULL)               ||
             (strcmp(name, "UNKNOWN") == 0)  ||
             (strcmp(message, "unknown status") == 0) )
        {
            named = false;
        }

        // no two statuses share a name or a message
        for (size_t j = 0u; j < i; ++j)
        {
            if ( (strcmp(name,
                         d_option_status_name(statuses[j])) == 0)  ||
                 (strcmp(message,
                         d_option_status_message(statuses[j])) == 0) )
            {
                distinct = false;
            }
        }
    }

    D_TEST_CHECK_MSG(_suite,
                     "names",
                     named,
                     "every status has a name and a message");
    D_TEST_CHECK_MSG(_suite,
                     "distinct",
                     distinct,
                     "no two statuses share a name or a message");
    D_TEST_CHECK_MSG(_suite,
                     "name of KEY_ABSENT",
                     strcmp(d_option_status_name(D_OPTION_STATUS_KEY_ABSENT),
                            "KEY_ABSENT") == 0,
                     "a status's name is its enumerator's");
    D_TEST_CHECK_MSG(_suite,
                     "outside the enum",
                     ( (strcmp(d_option_status_name(
                                   (enum dj_option_status)0x7777),
                               "UNKNOWN") == 0)  &&
                       (strcmp(d_option_status_message(
                                   (enum dj_option_status)0x7777),
                               "unknown status") == 0) ),
                     "a value outside the enum reads as UNKNOWN");
    D_TEST_CHECK_MSG(_suite,
                     "ranges",
                     ( (!D_OPTION_STATUS_IS_FORMAL(D_OPTION_STATUS_OK))      &&
                       (!D_OPTION_STATUS_IS_MECHANICAL(D_OPTION_STATUS_OK))  &&
                       (D_OPTION_STATUS_IS_FORMAL(
                            D_OPTION_STATUS_CONFLICT))                       &&
                       (!D_OPTION_STATUS_IS_MECHANICAL(
                             D_OPTION_STATUS_CONFLICT))                      &&
                       (D_OPTION_STATUS_IS_MECHANICAL(
                            D_OPTION_STATUS_BUFFER_TOO_SMALL))               &&
                       (!D_OPTION_STATUS_IS_FORMAL(
                             D_OPTION_STATUS_NO_MEMORY)) ),
                     "formal below the floor, mechanical at and above it, "
                     "OK in neither");
    D_TEST_CHECK_MSG(_suite,
                     "ok",
                     ( (ok.is_ok)                &&
                       (ok.payload.value == 5u)  &&
                       (d_option_result_status(&ok) ==
                        (int32_t)D_OPTION_STATUS_OK) ),
                     "a success carries its value, and its status is OK");
    D_TEST_CHECK_MSG(_suite,
                     "fail",
                     ( (!fail.is_ok)                        &&
                       (fail.payload.error ==
                        (int32_t)D_OPTION_STATUS_CAPACITY)  &&
                       (d_option_result_status(&fail) ==
                        (int32_t)D_OPTION_STATUS_CAPACITY) ),
                     "a failure carries its status");
    D_TEST_CHECK_MSG(_suite,
                     "null result",
                     d_option_result_status(NULL) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null result's status is INVALID_ARGUMENT");

    return;
}

/*
d_tests_core_cells
  Cells: made, checked and inspected.
  Tests the following:
  - d_option_make keeps its fields and drops flags outside the mask
  - d_option_make_unary is flagged UNARY with no width
  - d_option_is_valid: a reserved bit, a unary cell with a width and a valued
    one without are not well formed; a null cell is not valid
  - each inspection reads its flag, and says false or 0 for a null cell
*/
static
void
d_tests_core_cells(
    struct dj_test_suite* _suite
)
{
    struct dj_option valued = d_option_make(42u,
                                            D_TESTS_CORE_KEY_TYPE,
                                            D_TESTS_CORE_VALUE_TYPE,
                                            8u,
                                            4u,
                                            (D_OPTION_FLAG_INTERNED_KEY |
                                             0x80000000u));
    struct dj_option unary  = d_option_make_unary(43u,
                                                  D_TESTS_CORE_KEY_TYPE);
    struct dj_option broken = valued;

    (void)d_test_suite_test(_suite,
                            "cells");
    (void)d_test_suite_describe(
        _suite,
        "made, checked and inspected, a null cell among them");

    D_TEST_CHECK_MSG(_suite,
                     "make",
                     ( (valued.key == 42u)                             &&
                       (valued.key_type == D_TESTS_CORE_KEY_TYPE)      &&
                       (valued.value_type == D_TESTS_CORE_VALUE_TYPE)  &&
                       (valued.value_offset == 8u)                     &&
                       (valued.value_size == 4u)                       &&
                       (valued.flags == D_OPTION_FLAG_INTERNED_KEY) ),
                     "a cell keeps its fields, and loses the reserved bit");
    D_TEST_CHECK_MSG(_suite,
                     "make unary",
                     ( (unary.key == 43u)                    &&
                       (unary.flags == D_OPTION_FLAG_UNARY)  &&
                       (unary.value_size == 0u)              &&
                       (unary.value_offset == 0u)            &&
                       (unary.value_type == (dj_type_info16)0) ),
                     "a unary cell is flagged UNARY, with no value at all");
    D_TEST_CHECK_MSG(_suite,
                     "valid",
                     ( (d_option_is_valid(&valued))  &&
                       (d_option_is_valid(&unary))   &&
                       (!d_option_is_valid(NULL)) ),
                     "made cells are well formed; a null one is not valid");

    broken.flags |= 0x00000100u;
    D_TEST_CHECK_MSG(_suite,
                     "reserved bit",
                     !d_option_is_valid(&broken),
                     "a reserved flag bit makes a cell not well formed");

    broken            = unary;
    broken.value_size = 4u;
    D_TEST_CHECK_MSG(_suite,
                     "unary with a width",
                     !d_option_is_valid(&broken),
                     "a unary cell with a width is not well formed");

    broken            = valued;
    broken.value_size = 0u;
    D_TEST_CHECK_MSG(_suite,
                     "valued without a width",
                     !d_option_is_valid(&broken),
                     "a valued cell without a width is not well formed");

    broken        = valued;
    broken.flags |= D_OPTION_FLAG_ASSIGNED;
    D_TEST_CHECK_MSG(_suite,
                     "inspection",
                     ( (!d_option_is_unary(&valued))         &&
                       (d_option_is_unary(&unary))           &&
                       (!d_option_is_assigned(&valued))      &&
                       (d_option_is_assigned(&broken))       &&
                       (d_option_has_interned_key(&valued))  &&
                       (!d_option_has_interned_key(&unary))  &&
                       (d_option_value_size(&valued) == 4u)  &&
                       (d_option_value_size(&unary) == 0u) ),
                     "each inspection reads its flag or the width");
    D_TEST_CHECK_MSG(_suite,
                     "inspecting null",
                     ( (!d_option_is_unary(NULL))          &&
                       (!d_option_is_assigned(NULL))       &&
                       (!d_option_has_interned_key(NULL))  &&
                       (d_option_value_size(NULL) == 0u) ),
                     "a null cell is no kind, unassigned, and zero wide");

    return;
}

/*
d_tests_core_order
  The key-only order.
  Tests the following:
  - d_option_key_less is three-way, compares rather than subtracts (keys an
    int cannot hold the difference of), and calls a null side equal
  - d_option_key_eq is key alone, and false for a null side
*/
static
void
d_tests_core_order(
    struct dj_test_suite* _suite
)
{
    struct dj_option low   = d_option_make_unary(1u,
                                                 D_TESTS_CORE_KEY_TYPE);
    struct dj_option high  = d_option_make_unary(UINT64_MAX,
                                                 D_TESTS_CORE_KEY_TYPE);
    struct dj_option other = d_option_make(1u,
                                           D_TESTS_CORE_KEY_TYPE,
                                           D_TESTS_CORE_VALUE_TYPE,
                                           0u,
                                           4u,
                                           0u);

    (void)d_test_suite_test(_suite,
                            "key order");
    (void)d_test_suite_describe(
        _suite,
        "three-way by key alone, a null side equal");

    D_TEST_CHECK_MSG(_suite,
                     "three-way",
                     ( (d_option_key_less(&low, &high, NULL) < 0)  &&
                       (d_option_key_less(&high, &low, NULL) > 0)  &&
                       (d_option_key_less(&low, &other, NULL) == 0) ),
                     "less, greater and equal, across the whole key range");
    D_TEST_CHECK_MSG(_suite,
                     "null side",
                     ( (d_option_key_less(NULL, &low, NULL) == 0)  &&
                       (d_option_key_less(&low, NULL, NULL) == 0) ),
                     "a null side compares equal, so a sort never faults");
    D_TEST_CHECK_MSG(_suite,
                     "key equality",
                     ( (d_option_key_eq(&low, &other))  &&
                       (!d_option_key_eq(&low, &high))  &&
                       (!d_option_key_eq(NULL, &low))   &&
                       (!d_option_key_eq(&low, NULL)) ),
                     "one key is equality whatever the values; a null side "
                     "is never equal");

    return;
}

/*
d_tests_core_carriers
  The identity projection and carrier equality.
  Tests the following:
  - pi = id borrows a valued cell's bytes, and is absent for a unary cell, a
    null cell or a null block
  - absent equals absent and differs from every value; widths must agree;
    the comparator decides in place of the bytes; a null side is unequal
*/
static
void
d_tests_core_carriers(
    struct dj_test_suite* _suite
)
{
    int32_t                  block[2] = { 7, 9 };
    struct dj_option         cell     = d_option_make(1u,
                                                      D_TESTS_CORE_KEY_TYPE,
                                                      D_TESTS_CORE_VALUE_TYPE,
                                                      4u,
                                                      4u,
                                                      0u);
    struct dj_option         unary    =
        d_option_make_unary(2u,
                            D_TESTS_CORE_KEY_TYPE);
    struct dj_option_carrier seven    = { 0 };
    struct dj_option_carrier nine     = { 0 };
    struct dj_option_carrier wide     = { 0 };
    struct dj_option_carrier absent   = D_OPTION_CARRIER_ABSENT;
    int                      calls    = 0;

    (void)d_test_suite_test(_suite,
                            "carriers");
    (void)d_test_suite_describe(
        _suite,
        "pi = id, and structural equality with absence");

    nine = d_option_project_value(&cell,
                                  (const unsigned char*)block,
                                  NULL);
    D_TEST_CHECK_MSG(_suite,
                     "identity projection",
                     ( (nine.has_value == 1u)  &&
                       (nine.size == 4u)       &&
                       (nine.data == (const void*)&block[1]) ),
                     "pi = id borrows the slot at the cell's offset");
    D_TEST_CHECK_MSG(_suite,
                     "absent projections",
                     ( (d_option_project_value(&unary,
                                               (const unsigned char*)block,
                                               NULL).has_value == 0u)  &&
                       (d_option_project_value(NULL,
                                               (const unsigned char*)block,
                                               NULL).has_value == 0u)  &&
                       (d_option_project_value(&cell,
                                               NULL,
                                               NULL).has_value == 0u) ),
                     "a unary cell, a null cell or a null block is absent");

    seven.data      = &block[0];
    seven.size      = 4u;
    seven.has_value = 1u;
    wide            = seven;
    wide.size       = 8u;

    D_TEST_CHECK_MSG(_suite,
                     "absence",
                     ( (d_option_carrier_eq(&absent, &absent, NULL, NULL))  &&
                       (!d_option_carrier_eq(&absent, &seven, NULL, NULL))  &&
                       (!d_option_carrier_eq(&seven, &absent, NULL, NULL)) ),
                     "absent equals absent, and differs from every value");
    D_TEST_CHECK_MSG(_suite,
                     "bytes",
                     ( (d_option_carrier_eq(&seven, &seven, NULL, NULL))  &&
                       (!d_option_carrier_eq(&seven, &nine, NULL, NULL))  &&
                       (!d_option_carrier_eq(&seven, &wide, NULL, NULL)) ),
                     "values compare by their bytes, once their widths agree");
    D_TEST_CHECK_MSG(_suite,
                     "comparator",
                     ( (d_option_carrier_eq(&seven,
                                            &nine,
                                            &d_internal_core_same_parity,
                                            &calls))  &&
                       (calls == 1) ),
                     "a comparator decides in place of the bytes, with its "
                     "context");
    D_TEST_CHECK_MSG(_suite,
                     "null carrier",
                     ( (!d_option_carrier_eq(NULL, &seven, NULL, NULL))  &&
                       (!d_option_carrier_eq(&seven, NULL, NULL, NULL)) ),
                     "a null side is never equal");

    return;
}

/*
d_tests_core_identity
  Identity: key and value.
  Tests the following:
  - different keys are not identical, whatever the values
  - one key with different values is not identical; with one value it is
  - two unary cells with one key are identical; a unary and a valued are not
  - a projection of the caller's decides what is compared, and
    d_option_value_eq is the value half alone
*/
static
void
d_tests_core_identity(
    struct dj_test_suite* _suite
)
{
    int32_t          a_block[1] = { 5 };
    int32_t          b_block[1] = { 6 };
    int32_t          c_block[1] = { 5 };
    int32_t          fixed      = 11;
    struct dj_option a          = d_option_make(1u,
                                                D_TESTS_CORE_KEY_TYPE,
                                                D_TESTS_CORE_VALUE_TYPE,
                                                0u,
                                                4u,
                                                0u);
    struct dj_option other_key  = d_option_make(2u,
                                                D_TESTS_CORE_KEY_TYPE,
                                                D_TESTS_CORE_VALUE_TYPE,
                                                0u,
                                                4u,
                                                0u);
    struct dj_option u1         = d_option_make_unary(1u,
                                                      D_TESTS_CORE_KEY_TYPE);
    struct dj_option u2         = d_option_make_unary(1u,
                                                      D_TESTS_CORE_KEY_TYPE);
    const unsigned char* a_bytes = (const unsigned char*)a_block;
    const unsigned char* b_bytes = (const unsigned char*)b_block;
    const unsigned char* c_bytes = (const unsigned char*)c_block;

    (void)d_test_suite_test(_suite,
                            "identity");
    (void)d_test_suite_describe(
        _suite,
        "equal keys and equal carriers under a projection");

    D_TEST_CHECK_MSG(_suite,
                     "keys differ",
                     !d_option_eq(&a, a_bytes, &other_key, c_bytes,
                                  NULL, NULL, NULL),
                     "different keys are never identical");
    D_TEST_CHECK_MSG(_suite,
                     "values",
                     ( (!d_option_eq(&a, a_bytes, &a, b_bytes,
                                     NULL, NULL, NULL))  &&
                       (d_option_eq(&a, a_bytes, &a, c_bytes,
                                    NULL, NULL, NULL)) ),
                     "one key: identical exactly when the values are");
    D_TEST_CHECK_MSG(_suite,
                     "unary",
                     ( (d_option_eq(&u1, NULL, &u2, NULL, NULL, NULL, NULL))  &&
                       (!d_option_eq(&u1, NULL, &a, a_bytes,
                                     NULL, NULL, NULL)) ),
                     "two unary cells with one key are identical; a unary "
                     "and a valued are not");
    D_TEST_CHECK_MSG(_suite,
                     "projection",
                     ( (d_option_eq(&a, a_bytes, &a, b_bytes,
                                    &d_internal_core_project_fixed,
                                    NULL,
                                    &fixed))  &&
                       (!d_option_eq(&a, a_bytes, &u1, NULL,
                                     &d_internal_core_project_fixed,
                                     NULL,
                                     &fixed)) ),
                     "the caller's projection decides what is compared");
    D_TEST_CHECK_MSG(_suite,
                     "value half",
                     ( (d_option_value_eq(&a, a_bytes, &other_key, c_bytes,
                                          NULL, NULL, NULL))  &&
                       (!d_option_value_eq(&a, a_bytes, &a, b_bytes,
                                           NULL, NULL, NULL)) ),
                     "the value half alone ignores the keys");

    return;
}

/*
d_tests_core_slots
  Slots, read and written.
  Tests the following:
  - a slot is the block at the cell's offset; null for a unary cell, a null
    cell or a null block, in both forms
  - d_option_read copies a value out, and refuses a null cell or out, a
    unary cell, a null block and a width that differs, each with its status
  - d_option_write copies a value in and marks the cell assigned, with the
    same refusals
*/
static
void
d_tests_core_slots(
    struct dj_test_suite* _suite
)
{
    int32_t                 block[2] = { 3, 4 };
    unsigned char*          bytes    = (unsigned char*)block;
    struct dj_option        cell     = d_option_make(1u,
                                                     D_TESTS_CORE_KEY_TYPE,
                                                     D_TESTS_CORE_VALUE_TYPE,
                                                     4u,
                                                     4u,
                                                     0u);
    struct dj_option        unary    =
        d_option_make_unary(2u,
                            D_TESTS_CORE_KEY_TYPE);
    int32_t                 out      = 0;
    int64_t                 wide     = 0;
    int32_t                 in       = 40;
    struct dj_option_result r        = { 0 };

    (void)d_test_suite_test(_suite,
                            "slots");
    (void)d_test_suite_describe(
        _suite,
        "addressed, read and written, each refusal with its status");

    D_TEST_CHECK_MSG(_suite,
                     "slot",
                     ( (d_option_slot(&cell, bytes) == (void*)&block[1])  &&
                       (d_option_slot_const(&cell, bytes) ==
                        (const void*)&block[1]) ),
                     "the slot is the block at the cell's offset");
    D_TEST_CHECK_MSG(_suite,
                     "no slot",
                     ( (d_option_slot(&unary, bytes) == NULL)        &&
                       (d_option_slot(NULL, bytes) == NULL)          &&
                       (d_option_slot(&cell, NULL) == NULL)          &&
                       (d_option_slot_const(&unary, bytes) == NULL)  &&
                       (d_option_slot_const(NULL, bytes) == NULL)    &&
                       (d_option_slot_const(&cell, NULL) == NULL) ),
                     "no slot for a unary cell, a null cell or a null block");

    r = d_option_read(&cell, bytes, &out, sizeof(out));
    D_TEST_CHECK_MSG(_suite,
                     "read",
                     ( (r.is_ok)                &&
                       (r.payload.value == 4u)  &&
                       (out == 4) ),
                     "a read copies the value out and reports its width");
    r = d_option_read(NULL, bytes, &out, sizeof(out));
    D_TEST_CHECK_MSG(_suite,
                     "read: null cell",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null cell is INVALID_ARGUMENT");
    r = d_option_read(&cell, bytes, NULL, sizeof(out));
    D_TEST_CHECK_MSG(_suite,
                     "read: null out",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null destination is INVALID_ARGUMENT");
    r = d_option_read(&unary, bytes, &out, sizeof(out));
    D_TEST_CHECK_MSG(_suite,
                     "read: unary",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_NO_VALUE,
                     "a unary cell is NO_VALUE");
    r = d_option_read(&cell, NULL, &out, sizeof(out));
    D_TEST_CHECK_MSG(_suite,
                     "read: null block",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_NO_VALUE,
                     "a null block is NO_VALUE");
    r = d_option_read(&cell, bytes, &wide, sizeof(wide));
    D_TEST_CHECK_MSG(_suite,
                     "read: width",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH,
                     "a width that differs is VALUE_TYPE_MISMATCH");

    r = d_option_write(&cell, bytes, &in, sizeof(in));
    D_TEST_CHECK_MSG(_suite,
                     "write",
                     ( (r.is_ok)                &&
                       (r.payload.value == 4u)  &&
                       (block[1] == 40)         &&
                       (block[0] == 3)          &&
                       (d_option_is_assigned(&cell)) ),
                     "a write copies the value in, touches nothing else, "
                     "and marks the cell assigned");

    r = d_option_write(NULL, bytes, &in, sizeof(in));
    D_TEST_CHECK_MSG(_suite,
                     "write: null cell",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null cell is INVALID_ARGUMENT");
    r = d_option_write(&cell, bytes, NULL, sizeof(in));
    D_TEST_CHECK_MSG(_suite,
                     "write: null value",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null value is INVALID_ARGUMENT");
    r = d_option_write(&unary, bytes, &in, sizeof(in));
    D_TEST_CHECK_MSG(_suite,
                     "write: unary",
                     ( (d_option_result_status(&r) ==
                        (int32_t)D_OPTION_STATUS_NO_VALUE)  &&
                       (!d_option_is_assigned(&unary)) ),
                     "a unary cell is NO_VALUE, and stays unassigned");
    r = d_option_write(&cell, NULL, &in, sizeof(in));
    D_TEST_CHECK_MSG(_suite,
                     "write: null block",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_NO_VALUE,
                     "a null block is NO_VALUE");
    r = d_option_write(&cell, bytes, &wide, sizeof(wide));
    D_TEST_CHECK_MSG(_suite,
                     "write: width",
                     ( (d_option_result_status(&r) ==
                        (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH)  &&
                       (block[1] == 40) ),
                     "a width that differs is VALUE_TYPE_MISMATCH, and "
                     "writes nothing");

    return;
}


//==============================================================================
// 3.  OPTION_OVERRIDE_COMMON.H
//==============================================================================

/*
d_tests_core_policies
  The policy dictionary and the five named policies.
  Tests the following:
  - a policy is valid with any hook; not with none, nor null
  - a policy without a hook for delta-only keys drops them
  - over base { FOO: 1, BAR: 2 } and delta { BAR: 20, BAZ: 30 }: replace
    gives { FOO: 1, BAR: 20, BAZ: 30 }, keep { FOO: 1, BAR: 2, BAZ: 30 },
    subset { FOO: 1, BAR: 20 }, filter { BAR: 20, BAZ: 30 }, and strict
    refuses the extension with POLICY_REJECTED
  - a hook's own error stops the engine with its status
*/
static
void
d_tests_core_policies(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_core_fixture base     = { 0 };
    struct dj_tests_core_fixture delta    = { 0 };
    struct dj_tests_core_fixture out      = { 0 };
    struct dj_option_policy      none     = { 0 };
    struct dj_option_policy      one      = { 0 };
    struct dj_option_policy      policy   = { 0 };
    struct dj_option_result      r        = { 0 };
    const uint64_t               k_rep[]  = { D_TESTS_CORE_FOO,
                                              D_TESTS_CORE_BAR,
                                              D_TESTS_CORE_BAZ };
    const int32_t                v_rep[]  = { 1, 20, 30 };
    const int32_t                v_keep[] = { 1, 2, 30 };
    const uint64_t               k_fil[]  = { D_TESTS_CORE_BAR,
                                              D_TESTS_CORE_BAZ };
    const int32_t                v_fil[]  = { 20, 30 };

    (void)d_test_suite_test(_suite,
                            "policies");
    (void)d_test_suite_describe(
        _suite,
        "the dictionary, and the five named policies over one pair");

    one.on_base_only = d_option_policy_keep().on_base_only;
    D_TEST_CHECK_MSG(_suite,
                     "validity",
                     ( (!d_option_policy_is_valid(NULL))   &&
                       (!d_option_policy_is_valid(&none))  &&
                       (d_option_policy_is_valid(&one)) ),
                     "a policy needs one hook; a null one is not valid");

    d_internal_core_pair(&base,
                         &delta);
    d_internal_core_init(&out);

    policy = d_option_policy_replace();
    r      = d_option_set_override(&out.set, &base.set, &delta.set, &policy);
    D_TEST_CHECK_MSG(_suite,
                     "replace",
                     ( (r.is_ok)                &&
                       (r.payload.value == 3u)  &&
                       (d_internal_core_holds(&out.set, k_rep, v_rep, 3u)) ),
                     "the delta wins a shared key; both sides' own keys stay");

    policy = d_option_policy_keep();
    r      = d_option_set_override(&out.set, &base.set, &delta.set, &policy);
    D_TEST_CHECK_MSG(_suite,
                     "keep",
                     ( (r.is_ok)  &&
                       (d_internal_core_holds(&out.set, k_rep, v_keep, 3u)) ),
                     "the base wins a shared key; extensions are added");

    policy = d_option_policy_subset();
    r      = d_option_set_override(&out.set, &base.set, &delta.set, &policy);
    D_TEST_CHECK_MSG(_suite,
                     "subset",
                     ( (r.is_ok)  &&
                       (d_internal_core_holds(&out.set, k_rep, v_rep, 2u)) ),
                     "the delta wins a shared key; extensions are dropped");

    policy               = d_option_policy_replace();
    policy.on_delta_only = NULL;
    r                    = d_option_set_override(&out.set,
                                                 &base.set,
                                                 &delta.set,
                                                 &policy);
    D_TEST_CHECK_MSG(_suite,
                     "no delta-only hook",
                     ( (r.is_ok)  &&
                       (d_internal_core_holds(&out.set, k_rep, v_rep, 2u)) ),
                     "a policy with no rule for delta-only keys drops them");

    policy = d_option_policy_filter();
    r      = d_option_set_override(&out.set, &base.set, &delta.set, &policy);
    D_TEST_CHECK_MSG(_suite,
                     "filter",
                     ( (r.is_ok)  &&
                       (d_internal_core_holds(&out.set, k_fil, v_fil, 2u)) ),
                     "only the delta's keys stay, the delta winning");

    policy = d_option_policy_strict();
    r      = d_option_set_override(&out.set, &base.set, &delta.set, &policy);
    D_TEST_CHECK_MSG(_suite,
                     "strict",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_POLICY_REJECTED,
                     "an extension under strict is POLICY_REJECTED, formal");

    d_internal_core_init(&delta);
    d_internal_core_put(&delta,
                        D_TESTS_CORE_BAR,
                        20);
    r = d_option_set_override(&out.set, &base.set, &delta.set, &policy);
    D_TEST_CHECK_MSG(_suite,
                     "strict without extensions",
                     ( (r.is_ok)  &&
                       (d_internal_core_holds(&out.set, k_rep, v_rep, 2u)) ),
                     "strict with no extension is subset");

    policy         = d_option_policy_replace();
    policy.on_both = &d_internal_core_refuse_both;
    r              = d_option_set_override(&out.set,
                                           &base.set,
                                           &delta.set,
                                           &policy);
    D_TEST_CHECK_MSG(_suite,
                     "hook error",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_CONFLICT,
                     "a hook's own error stops the engine with its status");

    return;
}

/*
d_tests_core_modes_and_laws
  Merge modes, and the identity and commutation laws.
  Tests the following:
  - OVERWRITE selects replace; ADD_NEW_ONLY and KEEP_EXISTING are one mode,
    keep, and so is any other value
  - the identity is the empty set, and a set with a key is not it
  - (+) commutes on a pair exactly when they agree
*/
static
void
d_tests_core_modes_and_laws(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_core_fixture base      = { 0 };
    struct dj_tests_core_fixture delta     = { 0 };
    struct dj_tests_core_fixture empty     = { 0 };
    struct dj_tests_core_fixture agreeing  = { 0 };
    struct dj_option_policy      overwrite = d_option_merge_mode_policy(
                                                 D_OPTION_MERGE_OVERWRITE);
    struct dj_option_policy      add_new   = d_option_merge_mode_policy(
                                                 D_OPTION_MERGE_ADD_NEW_ONLY);
    struct dj_option_policy      keeping   = d_option_merge_mode_policy(
                                                 D_OPTION_MERGE_KEEP_EXISTING);
    struct dj_option_policy      stray     = d_option_merge_mode_policy(42);
    struct dj_option_policy      replace   = d_option_policy_replace();
    struct dj_option_policy      keep      = d_option_policy_keep();

    (void)d_test_suite_test(_suite,
                            "merge modes and laws");
    (void)d_test_suite_describe(
        _suite,
        "modes name policies; the identity; commutation is agreement");

    D_TEST_CHECK_MSG(_suite,
                     "overwrite",
                     ( (overwrite.on_both == replace.on_both)            &&
                       (overwrite.on_base_only == replace.on_base_only)  &&
                       (overwrite.on_delta_only == replace.on_delta_only) ),
                     "OVERWRITE selects replace");
    D_TEST_CHECK_MSG(_suite,
                     "add new only",
                     ( (D_OPTION_MERGE_ADD_NEW_ONLY ==
                        D_OPTION_MERGE_KEEP_EXISTING)     &&
                       (add_new.on_both == keep.on_both)  &&
                       (keeping.on_both == keep.on_both)  &&
                       (stray.on_both == keep.on_both) ),
                     "ADD_NEW_ONLY and KEEP_EXISTING are one mode, keep, as "
                     "is any other value");

    d_internal_core_pair(&base,
                         &delta);
    d_internal_core_init(&empty);
    D_TEST_CHECK_MSG(_suite,
                     "identity",
                     ( (d_option_set_is_identity(&empty.set))  &&
                       (!d_option_set_is_identity(&base.set)) ),
                     "the monoid identity is the empty set");

    d_internal_core_init(&agreeing);
    d_internal_core_put(&agreeing,
                        D_TESTS_CORE_BAR,
                        2);
    d_internal_core_put(&agreeing,
                        D_TESTS_CORE_BAZ,
                        30);
    D_TEST_CHECK_MSG(_suite,
                     "commutes",
                     ( (!d_option_set_commutes(&base.set, &delta.set,
                                               NULL, NULL, NULL))  &&
                       (d_option_set_commutes(&base.set, &agreeing.set,
                                              NULL, NULL, NULL))   &&
                       (d_option_set_commutes(&base.set, &empty.set,
                                              NULL, NULL, NULL)) ),
                     "(+) commutes exactly on pairs that agree");

    return;
}

/*
d_tests_core_engine
  The engine's refusals and its capacity.
  Tests the following:
  - a null set, an output that is an input, or a policy with no hook is
    INVALID_ARGUMENT
  - an output with too few cells is CAPACITY, too few bytes VALUE_CAPACITY
  - the base's order is kept, extensions appended in the delta's order
*/
static
void
d_tests_core_engine(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_core_fixture base    = { 0 };
    struct dj_tests_core_fixture delta   = { 0 };
    struct dj_tests_core_fixture out     = { 0 };
    struct dj_tests_core_fixture small   = { 0 };
    struct dj_option_policy      replace = d_option_policy_replace();
    struct dj_option_policy      none    = { 0 };
    struct dj_option_result      r       = { 0 };

    (void)d_test_suite_test(_suite,
                            "the engine");
    (void)d_test_suite_describe(
        _suite,
        "refusals, capacity, and a reproducible order");

    d_internal_core_pair(&base,
                         &delta);
    d_internal_core_init(&out);

    r = d_option_set_override(NULL, &base.set, &delta.set, &replace);
    D_TEST_CHECK_MSG(_suite,
                     "null output",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null output is INVALID_ARGUMENT");
    r = d_option_set_override(&out.set, NULL, &delta.set, &replace);
    D_TEST_CHECK_MSG(_suite,
                     "null base",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null base is INVALID_ARGUMENT");
    r = d_option_set_override(&out.set, &base.set, NULL, &replace);
    D_TEST_CHECK_MSG(_suite,
                     "null delta",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null delta is INVALID_ARGUMENT");
    r = d_option_set_override(&base.set, &base.set, &delta.set, &replace);
    D_TEST_CHECK_MSG(_suite,
                     "aliased base",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "an output that is the base is INVALID_ARGUMENT");
    r = d_option_set_override(&delta.set, &base.set, &delta.set, &replace);
    D_TEST_CHECK_MSG(_suite,
                     "aliased delta",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "an output that is the delta is INVALID_ARGUMENT");
    r = d_option_set_override(&out.set, &base.set, &delta.set, &none);
    D_TEST_CHECK_MSG(_suite,
                     "no hook",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a policy with no hook is INVALID_ARGUMENT");
    r = d_option_set_override(&out.set, &base.set, &delta.set, NULL);
    D_TEST_CHECK_MSG(_suite,
                     "null policy",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null policy is INVALID_ARGUMENT");

    d_internal_core_init_room(&small,
                              2u,
                              D_TESTS_CORE_BYTES);
    r = d_option_set_override(&small.set, &base.set, &delta.set, &replace);
    D_TEST_CHECK_MSG(_suite,
                     "cells run short",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "an output with too few cells is CAPACITY, mechanical");

    d_internal_core_init_room(&small,
                              D_TESTS_CORE_CELLS,
                              8u);
    r = d_option_set_override(&small.set, &base.set, &delta.set, &replace);
    D_TEST_CHECK_MSG(_suite,
                     "bytes run short",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_VALUE_CAPACITY,
                     "an output with too few bytes is VALUE_CAPACITY");

    r = d_option_set_override(&out.set, &delta.set, &base.set, &replace);
    {
        const uint64_t keys[]   = { D_TESTS_CORE_BAR,
                                    D_TESTS_CORE_BAZ,
                                    D_TESTS_CORE_FOO };
        const int32_t  values[] = { 2, 30, 1 };

        D_TEST_CHECK_MSG(_suite,
                         "order",
                         ( (r.is_ok)  &&
                           (d_internal_core_holds(&out.set, keys, values,
                                                  3u)) ),
                         "the base's order, then extensions in the delta's");
    }

    return;
}

/*
d_tests_core_merge
  The in-place merge.
  Tests the following:
  - a null set, or a target that is the delta, is INVALID_ARGUMENT
  - OVERWRITE assigns a shared key and inserts a new one, counting both
  - KEEP_EXISTING leaves a shared key alone, inserts a new one, and counts
    only the insertion
  - a shared key of another width takes the delta's option, its width
    and its value
  - a target without room for a new key is CAPACITY
*/
static
void
d_tests_core_merge(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_core_fixture target = { 0 };
    struct dj_tests_core_fixture delta  = { 0 };
    struct dj_tests_core_fixture odd    = { 0 };
    struct dj_option_result      r      = { 0 };
    const uint64_t               keys[] = { D_TESTS_CORE_FOO,
                                            D_TESTS_CORE_BAR,
                                            D_TESTS_CORE_BAZ };
    const int32_t                over[] = { 1, 20, 30 };
    const int32_t                kept[] = { 1, 2, 30 };
    const int64_t                wide   = 64;

    (void)d_test_suite_test(_suite,
                            "the in-place merge");
    (void)d_test_suite_describe(
        _suite,
        "a delta folded into a set under a mode, with what it touched");

    d_internal_core_pair(&target,
                         &delta);

    r = d_option_set_merge(NULL, &delta.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "null target",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null target is INVALID_ARGUMENT");
    r = d_option_set_merge(&target.set, NULL, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "null delta",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null delta is INVALID_ARGUMENT");
    r = d_option_set_merge(&target.set, &target.set,
                           D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "aliased",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a target that is the delta is INVALID_ARGUMENT");

    r = d_option_set_merge(&target.set, &delta.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "overwrite",
                     ( (r.is_ok)                &&
                       (r.payload.value == 2u)  &&
                       (d_internal_core_holds(&target.set, keys, over, 3u)) ),
                     "OVERWRITE assigns BAR, inserts BAZ, and counts two");

    d_internal_core_pair(&target,
                         &delta);
    r = d_option_set_merge(&target.set, &delta.set,
                           D_OPTION_MERGE_KEEP_EXISTING);
    D_TEST_CHECK_MSG(_suite,
                     "keep existing",
                     ( (r.is_ok)                &&
                       (r.payload.value == 1u)  &&
                       (d_internal_core_holds(&target.set, keys, kept, 3u)) ),
                     "KEEP_EXISTING leaves BAR, inserts BAZ, and counts one");

    d_internal_core_pair(&target,
                         &delta);
    d_internal_core_init(&odd);
    (void)d_option_set_add(&odd.set,
                           D_TESTS_CORE_BAR,
                           D_TESTS_CORE_KEY_TYPE,
                           D_TESTS_CORE_VALUE_TYPE,
                           (uint32_t)sizeof(int64_t),
                           8u);
    (void)d_option_set_set(&odd.set,
                           D_TESTS_CORE_BAR,
                           &wide,
                           sizeof(wide));
    r = d_option_set_merge(&target.set, &odd.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "width",
                     ( (r.is_ok)                &&
                       (r.payload.value == 1u)  &&
                       (d_internal_core_wide(&target.set,
                                             D_TESTS_CORE_BAR) == wide) ),
                     "a shared key of another width takes the delta's "
                     "option, its width and its value, and counts one");

    d_internal_core_init_room(&target,
                              1u,
                              D_TESTS_CORE_BYTES);
    d_internal_core_put(&target,
                        D_TESTS_CORE_FOO,
                        1);
    r = d_option_set_merge(&target.set, &delta.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "room",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "a target without room for a new key is CAPACITY");

    return;
}

/*
d_tests_core_merge_shapes
  The in-place merge where the two options of a key differ in shape.
  Tests the following:
  - a key alone in the delta takes the place of a valued cell: the key
    stays, with no value, and counts one
  - a value for a key that had none takes its place, and counts one
  - a value of the same width and another type takes its type
  - a narrower value goes in the old slot: the block uses no more
  - a wider value the block has no room for is VALUE_CAPACITY, and the
    cell keeps its value and its width; what the merge did before it stays
*/
static
void
d_tests_core_merge_shapes(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_core_fixture target = { 0 };
    struct dj_tests_core_fixture delta  = { 0 };
    struct dj_option_result      r      = { 0 };
    struct dj_option_result      got    = { 0 };
    uint32_t                     j      = 0u;
    uint32_t                     used   = 0u;
    int32_t                      value  = 0;
    const int64_t                wide   = 64;
    const int32_t                narrow = 7;

    (void)d_test_suite_test(_suite,
                            "the in-place merge, of shapes that differ");
    (void)d_test_suite_describe(
        _suite,
        "a key alone, a key with no value, another type, another width");

    // a key alone in the delta
    d_internal_core_init(&target);
    d_internal_core_put(&target,
                        D_TESTS_CORE_BAR,
                        2);
    d_internal_core_init(&delta);
    (void)d_option_set_add_unary(&delta.set,
                                 D_TESTS_CORE_BAR,
                                 D_TESTS_CORE_KEY_TYPE);
    r   = d_option_set_merge(&target.set, &delta.set,
                             D_OPTION_MERGE_OVERWRITE);
    got = d_option_set_get(&target.set,
                           D_TESTS_CORE_BAR,
                           &value,
                           sizeof(value));
    D_TEST_CHECK_MSG(_suite,
                     "key alone",
                     ( (r.is_ok)                                  &&
                       (r.payload.value == 1u)                    &&
                       (d_option_set_contains(&target.set,
                                              D_TESTS_CORE_BAR))  &&
                       (d_option_result_status(&got) ==
                        (int32_t)D_OPTION_STATUS_NO_VALUE) ),
                     "a key alone takes a valued cell's place, with no value");

    // a value for a key that had none
    d_internal_core_init(&target);
    (void)d_option_set_add_unary(&target.set,
                                 D_TESTS_CORE_BAR,
                                 D_TESTS_CORE_KEY_TYPE);
    d_internal_core_init(&delta);
    d_internal_core_put(&delta,
                        D_TESTS_CORE_BAR,
                        20);
    r = d_option_set_merge(&target.set, &delta.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "key with none",
                     ( (r.is_ok)                &&
                       (r.payload.value == 1u)  &&
                       (d_internal_core_value(&target.set,
                                              D_TESTS_CORE_BAR) == 20) ),
                     "a value for a key that had none takes its place");

    // the same width, another type
    d_internal_core_init(&target);
    d_internal_core_put(&target,
                        D_TESTS_CORE_BAR,
                        2);
    d_internal_core_init(&delta);
    (void)d_option_set_add(&delta.set,
                           D_TESTS_CORE_BAR,
                           D_TESTS_CORE_KEY_TYPE,
                           (dj_type_info16)(D_TESTS_CORE_VALUE_TYPE + 1),
                           (uint32_t)sizeof(int32_t),
                           4u);
    (void)d_option_set_set(&delta.set,
                           D_TESTS_CORE_BAR,
                           &narrow,
                           sizeof(narrow));
    r = d_option_set_merge(&target.set, &delta.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "another type",
                     ( (r.is_ok)                                        &&
                       (d_option_set_find(&target.set,
                                          D_TESTS_CORE_BAR,
                                          &j))                          &&
                       (target.set.options[j].value_type ==
                        (dj_type_info16)(D_TESTS_CORE_VALUE_TYPE + 1))  &&
                       (d_internal_core_value(&target.set,
                                              D_TESTS_CORE_BAR) == 7) ),
                     "a value of the same width and another type takes it");

    // a narrower value: the old slot
    d_internal_core_init(&target);
    (void)d_option_set_add(&target.set,
                           D_TESTS_CORE_BAR,
                           D_TESTS_CORE_KEY_TYPE,
                           D_TESTS_CORE_VALUE_TYPE,
                           (uint32_t)sizeof(int64_t),
                           8u);
    (void)d_option_set_set(&target.set,
                           D_TESTS_CORE_BAR,
                           &wide,
                           sizeof(wide));
    used = target.set.value_used;
    d_internal_core_init(&delta);
    d_internal_core_put(&delta,
                        D_TESTS_CORE_BAR,
                        narrow);
    r = d_option_set_merge(&target.set, &delta.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "narrower",
                     ( (r.is_ok)                        &&
                       (target.set.value_used == used)  &&
                       (d_internal_core_value(&target.set,
                                              D_TESTS_CORE_BAR) == 7) ),
                     "a narrower value goes in the old slot");

    // a wider value with no room: refused, the cell as it was, and what came
    // before it merged
    d_internal_core_init_room(&target,
                              D_TESTS_CORE_CELLS,
                              8u);
    d_internal_core_put(&target,
                        D_TESTS_CORE_BAR,
                        2);
    d_internal_core_init(&delta);
    (void)d_option_set_add_unary(&delta.set,
                                 D_TESTS_CORE_FOO,
                                 D_TESTS_CORE_KEY_TYPE);
    (void)d_option_set_add(&delta.set,
                           D_TESTS_CORE_BAR,
                           D_TESTS_CORE_KEY_TYPE,
                           D_TESTS_CORE_VALUE_TYPE,
                           (uint32_t)sizeof(int64_t),
                           8u);
    (void)d_option_set_set(&delta.set,
                           D_TESTS_CORE_BAR,
                           &wide,
                           sizeof(wide));
    r = d_option_set_merge(&target.set, &delta.set, D_OPTION_MERGE_OVERWRITE);
    D_TEST_CHECK_MSG(_suite,
                     "no room",
                     ( (d_option_result_status(&r) ==
                        (int32_t)D_OPTION_STATUS_VALUE_CAPACITY)       &&
                       (d_option_set_find(&target.set,
                                          D_TESTS_CORE_BAR,
                                          &j))                         &&
                       (target.set.options[j].value_size ==
                        (uint32_t)sizeof(int32_t))                     &&
                       (d_internal_core_value(&target.set,
                                              D_TESTS_CORE_BAR) == 2)  &&
                       (d_option_set_contains(&target.set,
                                              D_TESTS_CORE_FOO)) ),
                     "a wider value with no room is VALUE_CAPACITY, the "
                     "cell as it was and FOO, before it, merged");

    return;
}

/*
d_tests_core_compose
  Composition, a left fold of overrides.
  Tests the following:
  - a null output, scratch or base, or deltas null with a count, is
    INVALID_ARGUMENT
  - no deltas give the base itself
  - deltas fold left to right, a null one skipped: under replace the last
    word on a key is the latest delta's
  - a fold that ends in the scratch set is copied back to the output
  - the seed's, a step's and the copy's failures are the fold's
*/
static
void
d_tests_core_compose(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_core_fixture base    = { 0 };
    struct dj_tests_core_fixture d1      = { 0 };
    struct dj_tests_core_fixture d2      = { 0 };
    struct dj_tests_core_fixture out     = { 0 };
    struct dj_tests_core_fixture scratch = { 0 };
    struct dj_option_policy      replace = d_option_policy_replace();
    struct dj_option_policy      strict  = d_option_policy_strict();
    struct dj_option_result      r       = { 0 };
    const struct dj_option_set*  deltas[3];
    const uint64_t               k0[]    = { D_TESTS_CORE_FOO,
                                             D_TESTS_CORE_BAR };
    const int32_t                v0[]    = { 1, 2 };
    const uint64_t               k2[]    = { D_TESTS_CORE_FOO,
                                             D_TESTS_CORE_BAR,
                                             D_TESTS_CORE_BAZ };
    const int32_t                v2[]    = { 1, 200, 30 };

    (void)d_test_suite_test(_suite,
                            "composition");
    (void)d_test_suite_describe(
        _suite,
        "repeated override, left to right, a null delta skipped");

    d_internal_core_pair(&base,
                         &d1);
    d_internal_core_init(&d2);
    d_internal_core_put(&d2,
                        D_TESTS_CORE_BAR,
                        200);
    d_internal_core_init(&out);
    d_internal_core_init(&scratch);
    deltas[0] = &d1.set;
    deltas[1] = NULL;
    deltas[2] = &d2.set;

    r = d_option_set_compose(NULL, &scratch.set, &base.set, deltas, 3u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "null output",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null output is INVALID_ARGUMENT");
    r = d_option_set_compose(&out.set, NULL, &base.set, deltas, 3u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "null scratch",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null scratch is INVALID_ARGUMENT");
    r = d_option_set_compose(&out.set, &scratch.set, NULL, deltas, 3u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "null base",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "a null base is INVALID_ARGUMENT");
    r = d_option_set_compose(&out.set, &scratch.set, &base.set, NULL, 3u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "null deltas",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT,
                     "deltas null with a count is INVALID_ARGUMENT");

    r = d_option_set_compose(&out.set, &scratch.set, &base.set, NULL, 0u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "no deltas",
                     ( (r.is_ok)  &&
                       (d_internal_core_holds(&out.set, k0, v0, 2u)) ),
                     "no deltas give the base itself");

    r = d_option_set_compose(&out.set, &scratch.set, &base.set, deltas, 3u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "fold",
                     ( (r.is_ok)                &&
                       (r.payload.value == 3u)  &&
                       (d_internal_core_holds(&out.set, k2, v2, 3u)) ),
                     "left to right, the null delta skipped: BAR is the "
                     "latest delta's");

    {
        const int32_t v1[] = { 1, 20, 30 };

        r = d_option_set_compose(&out.set, &scratch.set, &base.set, deltas,
                                 1u, &replace);
        D_TEST_CHECK_MSG(_suite,
                         "one delta",
                         ( (r.is_ok)                &&
                           (r.payload.value == 3u)  &&
                           (d_internal_core_holds(&out.set, k2, v1, 3u)) ),
                         "a fold that ends in the scratch set is copied back "
                         "to the output");
    }

    d_internal_core_init_room(&out,
                              2u,
                              D_TESTS_CORE_BYTES);
    r = d_option_set_compose(&out.set, &scratch.set, &base.set, deltas, 1u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "no room to copy back",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "an output with room for the base but not the answer "
                     "is CAPACITY");

    d_internal_core_init_room(&out,
                              1u,
                              D_TESTS_CORE_BYTES);
    r = d_option_set_compose(&out.set, &scratch.set, &base.set, deltas, 3u,
                             &replace);
    D_TEST_CHECK_MSG(_suite,
                     "no room for the base",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_CAPACITY,
                     "an output without room for the base fails at the "
                     "seed");

    d_internal_core_init(&out);
    r = d_option_set_compose(&out.set, &scratch.set, &base.set, deltas, 3u,
                             &strict);
    D_TEST_CHECK_MSG(_suite,
                     "a step fails",
                     d_option_result_status(&r) ==
                         (int32_t)D_OPTION_STATUS_POLICY_REJECTED,
                     "a step's failure, strict meeting BAZ, is the fold's");

    return;
}


//==============================================================================
// 4.  THE SECTION
//==============================================================================

/*
d_tests_option_core
  The section: option's module, the core's block, each part of the two
  headers a test.
*/
void
d_tests_option_core(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "option");
    (void)d_test_suite_block(_suite,
                             "the core's contracts");

    d_tests_core_statuses(_suite);
    d_tests_core_cells(_suite);
    d_tests_core_order(_suite);
    d_tests_core_carriers(_suite);
    d_tests_core_identity(_suite);
    d_tests_core_slots(_suite);
    d_tests_core_policies(_suite);
    d_tests_core_modes_and_laws(_suite);
    d_tests_core_engine(_suite);
    d_tests_core_merge(_suite);
    d_tests_core_merge_shapes(_suite);
    d_tests_core_compose(_suite);

    return;
}
