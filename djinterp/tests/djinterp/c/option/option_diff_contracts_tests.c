/*******************************************************************************
* djinterp [option]                                option_diff_contracts_tests.c
*
*   The difference's contracts, in DTest's C face: option_diff_common.h's
* functions, each held to its header's words. The parts, their order and
* their count; the two calls, a measure and a fill, and what a short buffer
* holds; the projection, the comparator and the exemption, each on its own
* axis; the record of verdicts, which every part is a filter of; and the
* header's laws, over random pairs of sets: the parts are disjoint and make
* the whole, no change is agreement, and no difference is equality.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_diff_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./option_diff_contracts_tests.h"  // corresponding header

// std
#include <stdlib.h>  // abs
#include <string.h>  // memcmp, memset, strcmp
// djinterp
#include "../../../../inc/djinterp/c/option/option_diff_common.h"  // the diff
#include "../../../../inc/djinterp/c/option/option_set_common.h"   // the sets
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint64_t


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_DIFF_ROOM
//   constant: a fixture's room, in cells; its values are an int32 each.
#define D_TESTS_DIFF_ROOM  12

// D_TESTS_DIFF_NO_KEY
//   constant: what a buffer is filled with before a call, so that a key past
// the ones written shows.
#define D_TESTS_DIFF_NO_KEY  ((uint64_t)999u)

// dj_tests_diff_set
//   struct: a set and its storage.
struct dj_tests_diff_set
{
    uint64_t             block[D_TESTS_DIFF_ROOM];
    struct dj_option     cells[D_TESTS_DIFF_ROOM];
    struct dj_option_set set;
};

// dj_tests_diff_seen
//   struct: what the callbacks have been given, and the key to leave out.
struct dj_tests_diff_seen
{
    uint32_t compared;   // comparisons made
    uint32_t no_base;    // exemptions asked with no base option
    uint32_t no_delta;   // exemptions asked with no delta option
    uint32_t both;       // exemptions asked with both
    uint64_t omit;       // the key to leave out
};

// fn_tests_diff_part
//   function pointer: one of the header's parts, every callback at its
// default, so that they can be tried alike.
typedef struct dj_option_result (*fn_tests_diff_part)(
    const struct dj_option_set* _base,
    const struct dj_option_set* _delta,
    uint64_t*                   _out,
    uint32_t                    _capacity);

/**
 * @brief Makes a fixture's set, empty, over its own storage.
 *
 * @param[out] _f  the fixture.
 */
static
void
d_internal_diff_init(
    struct dj_tests_diff_set* _f
)
{
    memset(_f,
           0,
           sizeof(*_f));
    _f->set = d_option_set_view(_f->cells,
                                (unsigned char*)_f->block,
                                D_TESTS_DIFF_ROOM,
                                (uint32_t)sizeof(_f->block));

    return;
}

/**
 * @brief Adds an int32 under a key.
 *
 * @param[in,out] _f      the fixture.
 * @param[in]     _key    the key.
 * @param[in]     _value  the value.
 */
static
void
d_internal_diff_put(
    struct dj_tests_diff_set* _f,
    uint64_t                  _key,
    int32_t                   _value
)
{
    (void)d_option_set_add(&_f->set,
                           _key,
                           (dj_type_info16)7,
                           (dj_type_info16)9,
                           (uint32_t)sizeof(_value),
                           (uint32_t)sizeof(_value));
    (void)d_option_set_set(&_f->set,
                           _key,
                           &_value,
                           sizeof(_value));

    return;
}

/**
 * @brief Adds a key with no value.
 *
 * @param[in,out] _f    the fixture.
 * @param[in]     _key  the key.
 */
static
void
d_internal_diff_put_unary(
    struct dj_tests_diff_set* _f,
    uint64_t                  _key
)
{
    (void)d_option_set_add_unary(&_f->set,
                                 _key,
                                 (dj_type_info16)7);

    return;
}

/**
 * @brief The pair the parts are tried on. The base holds 5: -3, 4: 40, 3: 30,
 *        2 with no value, 1: 10 and 6: 60, and the delta 8: 80, 1: 10, 5: 3,
 *        2 with no value, 7: 70 and 6 with no value. So 4 and 3 are removed,
 *        5 and 6 changed, 2 and 1 unchanged, and 8 and 7 added.
 *
 * @param[out] _base   the base.
 * @param[out] _delta  the delta.
 */
static
void
d_internal_diff_pair(
    struct dj_tests_diff_set* _base,
    struct dj_tests_diff_set* _delta
)
{
    d_internal_diff_init(_base);
    d_internal_diff_put(_base, 5u, -3);
    d_internal_diff_put(_base, 4u, 40);
    d_internal_diff_put(_base, 3u, 30);
    d_internal_diff_put_unary(_base, 2u);
    d_internal_diff_put(_base, 1u, 10);
    d_internal_diff_put(_base, 6u, 60);
    d_internal_diff_init(_delta);
    d_internal_diff_put(_delta, 8u, 80);
    d_internal_diff_put(_delta, 1u, 10);
    d_internal_diff_put(_delta, 5u, 3);
    d_internal_diff_put_unary(_delta, 2u);
    d_internal_diff_put(_delta, 7u, 70);
    d_internal_diff_put_unary(_delta, 6u);

    return;
}

/**
 * @brief A projection that reads a value without its sign.
 *
 * @param[in]     _option   the option.
 * @param[in]     _values   its block.
 * @param[in,out] _context  unused.
 * @return the value's bytes, their sign left out, from a static room each of
 *         two calls in turn has; absent for an option with no value.
 */
static
struct dj_option_carrier
d_internal_diff_unsigned(
    const struct dj_option* _option,
    const unsigned char*    _values,
    void*                   _context
)
{
    static int32_t           room[2] = { 0, 0 };
    static uint32_t          turn    = 0u;
    struct dj_option_carrier carrier = D_OPTION_CARRIER_ABSENT;
    int32_t                  value   = 0;

    (void)_context;

    // a value, or none
    if (d_option_read(_option,
                      _values,
                      &value,
                      sizeof(value)).is_ok)
    {
        turn         = 1u - turn;
        room[turn]   = abs(value);
        carrier      = d_option_project_value(_option,
                                              _values,
                                              NULL);
        carrier.data = &room[turn];
    }

    return carrier;
}

/**
 * @brief A comparator that counts, and finds any two int32s of one parity
 *        equal.
 *
 * @param[in]     _lhs      one value.
 * @param[in]     _rhs      the other.
 * @param[in,out] _context  what has been seen.
 * @return true when they are both even or both odd.
 */
static
bool
d_internal_diff_parity(
    const void* _lhs,
    const void* _rhs,
    void*       _context
)
{
    ++((struct dj_tests_diff_seen*)_context)->compared;

    return ((*(const int32_t*)_lhs - *(const int32_t*)_rhs) % 2) == 0;
}

/**
 * @brief An exemption that leaves one key out, and counts what it is given.
 *
 * @param[in]     _key           the key.
 * @param[in]     _base_option   the base's option; null for a key added.
 * @param[in]     _delta_option  the delta's; null for a key removed.
 * @param[in,out] _context       what has been seen, and the key.
 * @return true for the key to leave out.
 */
static
bool
d_internal_diff_exempt(
    uint64_t                _key,
    const struct dj_option* _base_option,
    const struct dj_option* _delta_option,
    void*                   _context
)
{
    struct dj_tests_diff_seen* const seen =
        (struct dj_tests_diff_seen*)_context;

    // which sides it has
    if (_base_option == NULL)
    {
        ++seen->no_base;
    }
    else if (_delta_option == NULL)
    {
        ++seen->no_delta;
    }
    else
    {
        ++seen->both;
    }

    return (_key == seen->omit);
}

/**
 * @brief The changed keys, by their values' bytes.
 *
 * @param[in]  _base      the base.
 * @param[in]  _delta     the delta.
 * @param[out] _out       the keys; null to measure.
 * @param[in]  _capacity  its room.
 * @return what d_option_set_changed_keys says.
 */
static
struct dj_option_result
d_internal_diff_changed(
    const struct dj_option_set* _base,
    const struct dj_option_set* _delta,
    uint64_t*                   _out,
    uint32_t                    _capacity
)
{
    return d_option_set_changed_keys(_base, _delta, _out, _capacity,
                                     NULL, NULL, NULL);
}

/**
 * @brief The unchanged keys, by their values' bytes.
 *
 * @param[in]  _base      the base.
 * @param[in]  _delta     the delta.
 * @param[out] _out       the keys; null to measure.
 * @param[in]  _capacity  its room.
 * @return what d_option_set_unchanged_keys says.
 */
static
struct dj_option_result
d_internal_diff_unchanged(
    const struct dj_option_set* _base,
    const struct dj_option_set* _delta,
    uint64_t*                   _out,
    uint32_t                    _capacity
)
{
    return d_option_set_unchanged_keys(_base, _delta, _out, _capacity,
                                       NULL, NULL, NULL);
}

/**
 * @brief The whole difference's keys, by their values' bytes.
 *
 * @param[in]  _base      the base.
 * @param[in]  _delta     the delta.
 * @param[out] _out       the keys; null to measure.
 * @param[in]  _capacity  its room.
 * @return what d_option_set_diff_keys says.
 */
static
struct dj_option_result
d_internal_diff_whole(
    const struct dj_option_set* _base,
    const struct dj_option_set* _delta,
    uint64_t*                   _out,
    uint32_t                    _capacity
)
{
    return d_option_set_diff_keys(_base, _delta, _out, _capacity,
                                  NULL, NULL, NULL);
}

/**
 * @brief The whole difference's keys, with an exemption that leaves none out.
 *
 * @param[in]  _base      the base.
 * @param[in]  _delta     the delta.
 * @param[out] _out       the keys; null to measure.
 * @param[in]  _capacity  its room.
 * @return what d_option_set_diff_keys_exempt says.
 */
static
struct dj_option_result
d_internal_diff_whole_exempt(
    const struct dj_option_set* _base,
    const struct dj_option_set* _delta,
    uint64_t*                   _out,
    uint32_t                    _capacity
)
{
    return d_option_set_diff_keys_exempt(_base, _delta, _out, _capacity,
                                         NULL, NULL, NULL, NULL);
}

/**
 * @brief The base's keys: d_option_set_keys in the parts' form.
 *
 * @param[in]  _base      the set.
 * @param[in]  _delta     unused, but refused where it is null, as the parts
 *                        refuse it.
 * @param[out] _out       the keys; null to measure.
 * @param[in]  _capacity  its room.
 * @return what d_option_set_keys says.
 */
static
struct dj_option_result
d_internal_diff_keys(
    const struct dj_option_set* _base,
    const struct dj_option_set* _delta,
    uint64_t*                   _out,
    uint32_t                    _capacity
)
{
    return d_option_set_keys((_delta != NULL) ? _base : NULL,
                             _out,
                             _capacity);
}

/**
 * @brief Whether a part of a pair is exactly the keys given, in their order:
 *        its count with no buffer, the keys with a buffer of that size, and
 *        nothing past them.
 *
 * @param[in] _part   the part.
 * @param[in] _base   the base.
 * @param[in] _delta  the delta.
 * @param[in] _keys   the keys.
 * @param[in] _count  how many.
 * @return true when it is.
 */
static
bool
d_internal_diff_is(
    fn_tests_diff_part              _part,
    const struct dj_tests_diff_set* _base,
    const struct dj_tests_diff_set* _delta,
    const uint64_t*                 _keys,
    uint32_t                        _count
)
{
    uint64_t                out[2 * D_TESTS_DIFF_ROOM];
    struct dj_option_result measured = _part(&_base->set,
                                             &_delta->set,
                                             NULL,
                                             0u);

    // nothing written yet
    for (uint32_t i = 0u; i < (2u * D_TESTS_DIFF_ROOM); ++i)
    {
        out[i] = D_TESTS_DIFF_NO_KEY;
    }

    struct dj_option_result filled = _part(&_base->set,
                                           &_delta->set,
                                           out,
                                           _count);

    return (measured.is_ok)                          &&
           (measured.payload.value == _count)        &&
           (filled.is_ok)                            &&
           (filled.payload.value == _count)          &&
           ( (_count == 0u) ||
             (memcmp(out,
                     _keys,
                     _count * sizeof(out[0])) == 0) )  &&
           (out[_count] == D_TESTS_DIFF_NO_KEY);
}

/**
 * @brief A count, by value; UINT32_MAX for a failure.
 *
 * @param[in] _result  the result.
 * @return the count.
 */
static
uint32_t
d_internal_diff_count(
    struct dj_option_result _result
)
{
    return _result.is_ok ? _result.payload.value : UINT32_MAX;
}


//==============================================================================
// 2.  THE PARTS
//==============================================================================

/*
d_tests_diff_parts
  Each part of one pair.
  Tests the following:
  - the added keys in the delta's order; the removed, changed and unchanged in
    the base's; a set's own keys in its order
  - a value that differs is a change, and so is a value where the other has
    none
  - the whole: the removed and the changed in the base's order, then the
    added, and its count
  - a set against itself, and two empty sets, differ in nothing
*/
static
void
d_tests_diff_parts(
    struct dj_test_suite* _suite
)
{
    static const uint64_t added[2]     = { 8u, 7u };
    static const uint64_t removed[2]   = { 4u, 3u };
    static const uint64_t changed[2]   = { 5u, 6u };
    static const uint64_t unchanged[2] = { 2u, 1u };
    static const uint64_t whole[6]     = { 5u, 4u, 3u, 6u, 8u, 7u };
    static const uint64_t keys[6]      = { 5u, 4u, 3u, 2u, 1u, 6u };
    struct dj_tests_diff_set base      = { 0 };
    struct dj_tests_diff_set delta     = { 0 };
    struct dj_tests_diff_set empty     = { 0 };

    (void)d_test_suite_test(_suite,
                            "the parts of a difference");
    d_internal_diff_pair(&base,
                         &delta);
    d_internal_diff_init(&empty);
    D_TEST_CHECK_MSG(_suite,
                     "added",
                     d_internal_diff_is(d_option_set_added_keys,
                                        &base, &delta, added, 2u),
                     "the delta's keys that the base lacks, in the delta's "
                     "order");
    D_TEST_CHECK_MSG(_suite,
                     "removed",
                     d_internal_diff_is(d_option_set_removed_keys,
                                        &base, &delta, removed, 2u),
                     "the base's keys that the delta lacks, in the base's "
                     "order");
    D_TEST_CHECK_MSG(_suite,
                     "changed",
                     d_internal_diff_is(d_internal_diff_changed,
                                        &base, &delta, changed, 2u),
                     "5, whose value differs, and 6, whose value is gone");
    D_TEST_CHECK_MSG(_suite,
                     "unchanged",
                     d_internal_diff_is(d_internal_diff_unchanged,
                                        &base, &delta, unchanged, 2u),
                     "1, and 2, which has no value in either");
    D_TEST_CHECK_MSG(_suite,
                     "the whole",
                     ( (d_internal_diff_is(d_internal_diff_whole,
                                           &base, &delta, whole, 6u)) &&
                       (d_internal_diff_count(
                            d_option_set_diff_count(&base.set, &delta.set,
                                                    NULL, NULL,
                                                    NULL)) == 6u) ),
                     "removed and changed as the base has them, then added");
    D_TEST_CHECK_MSG(_suite,
                     "a set's keys",
                     d_internal_diff_is(d_internal_diff_keys,
                                        &base, &delta, keys, 6u),
                     "every key, in the set's order");
    D_TEST_CHECK_MSG(_suite,
                     "no difference",
                     ( (d_internal_diff_is(d_internal_diff_whole,
                                           &base, &base, NULL, 0u))    &&
                       (d_internal_diff_is(d_internal_diff_whole,
                                           &empty, &empty, NULL, 0u))  &&
                       (d_internal_diff_is(d_internal_diff_unchanged,
                                           &base, &base, keys, 6u)) ),
                     "a set against itself, and two empty ones");

    return;
}

/*
d_tests_diff_calls
  The two calls, for each function that writes keys.
  Tests the following:
  - with no buffer it measures, whatever the room it is told of
  - a buffer one key short is BUFFER_TOO_SMALL and holds the first keys that
    fit and no more; so is a buffer with no room at all
  - a null base or delta is INVALID_ARGUMENT, and nothing is written
*/
static
void
d_tests_diff_calls(
    struct dj_test_suite* _suite
)
{
    static const fn_tests_diff_part parts[7] =
    {
        d_option_set_added_keys, d_option_set_removed_keys,
        d_internal_diff_changed, d_internal_diff_unchanged,
        d_internal_diff_whole,   d_internal_diff_whole_exempt,
        d_internal_diff_keys
    };
    struct dj_tests_diff_set base  = { 0 };
    struct dj_tests_diff_set delta = { 0 };
    uint32_t                 right[3] = { 0u, 0u, 0u };

    (void)d_test_suite_test(_suite,
                            "a measure and a fill");
    d_internal_diff_pair(&base,
                         &delta);

    // each function that writes keys
    for (size_t i = 0u; i < (sizeof(parts) / sizeof(parts[0])); ++i)
    {
        uint64_t                full[8]  = { 0u };
        uint64_t                part[8]  = { 0u };
        struct dj_option_result measured = parts[i](&base.set, &delta.set,
                                                    NULL, 5u);
        const uint32_t          count    = d_internal_diff_count(measured);

        // more keys than any part of the pair has
        if ( (count == 0u) ||
             (count > 6u) )
        {
            continue;
        }

        ++right[0];
        (void)parts[i](&base.set, &delta.set, full, count);

        // one short, over a filled buffer, then no room at all
        for (size_t k = 0u; k < 8u; ++k)
        {
            part[k] = D_TESTS_DIFF_NO_KEY;
        }

        struct dj_option_result one_short = parts[i](&base.set, &delta.set,
                                                     part, count - 1u);
        struct dj_option_result no_room   = parts[i](&base.set, &delta.set,
                                                     part + 7, 0u);

        right[1] +=
            ( (d_option_result_status(&one_short) ==
               (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL)    &&
              (memcmp(part,
                      full,
                      (count - 1u) * sizeof(part[0])) == 0)  &&
              (part[count - 1u] == D_TESTS_DIFF_NO_KEY)      &&
              (d_option_result_status(&no_room) ==
               (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL)    &&
              (part[7] == D_TESTS_DIFF_NO_KEY) ) ? 1u : 0u;

        // no set
        struct dj_option_result no_base  = parts[i](NULL, &delta.set,
                                                    part + 7, 1u);
        struct dj_option_result no_delta = parts[i](&base.set, NULL,
                                                    part + 7, 1u);

        right[2] +=
            ( (d_option_result_status(&no_base) ==
               (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
              (d_option_result_status(&no_delta) ==
               (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)  &&
              (part[7] == D_TESTS_DIFF_NO_KEY) ) ? 1u : 0u;
    }

    D_TEST_CHECK_MSG(_suite,
                     "measure",
                     right[0] == 7u,
                     "a null buffer gives the count, whatever its room");
    D_TEST_CHECK_MSG(_suite,
                     "short buffer",
                     right[1] == 7u,
                     "BUFFER_TOO_SMALL, and the first keys it has room for");
    D_TEST_CHECK_MSG(_suite,
                     "refusals",
                     ( (right[2] == 7u) &&
                       (d_internal_diff_count(
                            d_option_set_diff_count(NULL, &delta.set,
                                                    NULL, NULL,
                                                    NULL)) == UINT32_MAX) ),
                     "a null set is INVALID_ARGUMENT, and nothing is "
                     "written");

    return;
}


//==============================================================================
// 3.  PROJECTION, COMPARISON AND EXEMPTION
//==============================================================================

/*
d_tests_diff_axes
  What is compared, how, and what is reported.
  Tests the following:
  - a projection decides what is compared: without their sign -3 and 3 are the
    same, so 5 is unchanged; a value and none still differ
  - a comparator decides when two values are the same, is asked of shared keys
    that both have a value, and has the context
  - an exemption leaves a key out of what is reported, changes no other, and
    is asked with no base option for a key added and no delta option for one
    removed; it is not asked of an unchanged key
  - no exemption is the plain difference
*/
static
void
d_tests_diff_axes(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_diff_set  base    = { 0 };
    struct dj_tests_diff_set  delta   = { 0 };
    struct dj_tests_diff_seen seen    = { 0 };
    uint64_t                  keys[6] = { 0u };

    (void)d_test_suite_test(_suite,
                            "what is compared, and what is reported");
    d_internal_diff_pair(&base,
                         &delta);
    D_TEST_CHECK_MSG(_suite,
                     "a projection",
                     ( (d_internal_diff_count(
                            d_option_set_changed_keys(
                                &base.set, &delta.set, keys, 6u,
                                d_internal_diff_unsigned, NULL,
                                NULL)) == 1u)  &&
                       (keys[0] == 6u)         &&
                       (d_internal_diff_count(
                            d_option_set_unchanged_keys(
                                &base.set, &delta.set, keys, 6u,
                                d_internal_diff_unsigned, NULL,
                                NULL)) == 3u)  &&
                       (keys[0] == 5u)         &&
                       (d_internal_diff_count(
                            d_option_set_diff_count(
                                &base.set, &delta.set,
                                d_internal_diff_unsigned, NULL,
                                NULL)) == 5u) ),
                     "-3 and 3 are the same without their sign");
    D_TEST_CHECK_MSG(_suite,
                     "a comparator",
                     ( (d_internal_diff_count(
                            d_option_set_changed_keys(
                                &base.set, &delta.set, keys, 6u, NULL,
                                d_internal_diff_parity, &seen)) == 1u)  &&
                       (keys[0] == 6u)                                  &&
                       (seen.compared == 2u) ),
                     "asked of 5 and 1 alone, which both have a value in "
                     "each");

    seen.omit = 7u;
    D_TEST_CHECK_MSG(_suite,
                     "an exemption",
                     ( (d_internal_diff_count(
                            d_option_set_diff_keys_exempt(
                                &base.set, &delta.set, keys, 6u, NULL, NULL,
                                d_internal_diff_exempt,
                                &seen)) == 5u)  &&
                       (keys[0] == 5u)          &&
                       (keys[1] == 4u)          &&
                       (keys[2] == 3u)          &&
                       (keys[3] == 6u)          &&
                       (keys[4] == 8u)          &&
                       (seen.no_base == 2u)     &&
                       (seen.no_delta == 2u)    &&
                       (seen.both == 2u) ),
                     "7 left out, and nothing else moved");
    seen.omit = 4u;
    D_TEST_CHECK_MSG(_suite,
                     "exempt, measured",
                     ( (d_internal_diff_count(
                            d_option_set_diff_keys_exempt(
                                &base.set, &delta.set, NULL, 0u, NULL, NULL,
                                d_internal_diff_exempt,
                                &seen)) == 5u) &&
                       (d_internal_diff_count(
                            d_option_set_diff_keys_exempt(
                                &base.set, &delta.set, NULL, 0u, NULL, NULL,
                                NULL, NULL)) == 6u) ),
                     "the count leaves it out too, and no exemption none");

    return;
}


//==============================================================================
// 4.  THE RECORD
//==============================================================================

/*
d_tests_diff_record
  The difference as entries, and a verdict's name.
  Tests the following:
  - an entry for every key of either set: the base's in its order, then the
    added in the delta's, each with its verdict, and its last word zero
  - the two calls, as for keys
  - each verdict's name, and "unknown" for any other number
*/
static
void
d_tests_diff_record(
    struct dj_test_suite* _suite
)
{
    static const struct dj_option_diff_entry entries[8] =
    {
        { 5u, D_OPTION_DIFF_CHANGED,   0u },
        { 4u, D_OPTION_DIFF_REMOVED,   0u },
        { 3u, D_OPTION_DIFF_REMOVED,   0u },
        { 2u, D_OPTION_DIFF_UNCHANGED, 0u },
        { 1u, D_OPTION_DIFF_UNCHANGED, 0u },
        { 6u, D_OPTION_DIFF_CHANGED,   0u },
        { 8u, D_OPTION_DIFF_ADDED,     0u },
        { 7u, D_OPTION_DIFF_ADDED,     0u }
    };
    struct dj_tests_diff_set    base   = { 0 };
    struct dj_tests_diff_set    delta  = { 0 };
    struct dj_option_diff_entry out[8];

    (void)d_test_suite_test(_suite,
                            "the difference as a record");
    d_internal_diff_pair(&base,
                         &delta);
    memset(out,
           0xA5,
           sizeof(out));

    struct dj_option_result short_one = d_option_set_diff(&base.set,
                                                          &delta.set,
                                                          out, 7u, NULL,
                                                          NULL, NULL);

    D_TEST_CHECK_MSG(_suite,
                     "a short buffer",
                     ( (d_option_result_status(&short_one) ==
                        (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL)  &&
                       (memcmp(out,
                               entries,
                               7u * sizeof(out[0])) == 0)           &&
                       (out[7].key != 7u) ),
                     "BUFFER_TOO_SMALL, and the first seven entries");
    D_TEST_CHECK_MSG(_suite,
                     "the entries",
                     ( (d_internal_diff_count(
                            d_option_set_diff(&base.set, &delta.set, NULL,
                                              0u, NULL, NULL,
                                              NULL)) == 8u)  &&
                       (d_internal_diff_count(
                            d_option_set_diff(&base.set, &delta.set, out,
                                              8u, NULL, NULL,
                                              NULL)) == 8u)  &&
                       (memcmp(out,
                               entries,
                               sizeof(entries)) == 0) ),
                     "every key of either set, with its verdict, in the "
                     "stated order");
    D_TEST_CHECK_MSG(_suite,
                     "refusals",
                     ( (d_internal_diff_count(
                            d_option_set_diff(NULL, &delta.set, out, 8u,
                                              NULL, NULL,
                                              NULL)) == UINT32_MAX) &&
                       (d_internal_diff_count(
                            d_option_set_diff(&base.set, NULL, out, 8u,
                                              NULL, NULL,
                                              NULL)) == UINT32_MAX) ),
                     "a null set is refused");
    D_TEST_CHECK_MSG(_suite,
                     "a verdict's name",
                     ( (strcmp(d_option_diff_verdict_name(
                                   D_OPTION_DIFF_UNCHANGED),
                               "unchanged") == 0)  &&
                       (strcmp(d_option_diff_verdict_name(
                                   D_OPTION_DIFF_CHANGED),
                               "changed") == 0)    &&
                       (strcmp(d_option_diff_verdict_name(
                                   D_OPTION_DIFF_ADDED),
                               "added") == 0)      &&
                       (strcmp(d_option_diff_verdict_name(
                                   D_OPTION_DIFF_REMOVED),
                               "removed") == 0)    &&
                       (strcmp(d_option_diff_verdict_name(4),
                               "unknown") == 0)    &&
                       (strcmp(d_option_diff_verdict_name(-1),
                               "unknown") == 0) ),
                     "each verdict's, and unknown for any other number");

    return;
}


//==============================================================================
// 5.  THE LAWS
//==============================================================================

/**
 * @brief The next of a sequence of numbers that looks random and is the same
 *        each run.
 *
 * @param[in,out] _state  the sequence's state, never 0.
 * @param[in]     _below  the bound.
 * @return a number below the bound.
 */
static
uint32_t
d_internal_diff_next(
    uint32_t* _state,
    uint32_t  _below
)
{
    *_state ^= *_state << 13;
    *_state ^= *_state >> 17;
    *_state ^= *_state << 5;

    return *_state % _below;
}

/**
 * @brief Makes a small random set: up to eight of ten keys, in any order,
 *        each with one of three values, or none.
 *
 * @param[out]    _f      the fixture.
 * @param[in,out] _state  the sequence's state.
 */
static
void
d_internal_diff_random(
    struct dj_tests_diff_set* _f,
    uint32_t*                 _state
)
{
    const uint32_t count = d_internal_diff_next(_state,
                                                9u);

    d_internal_diff_init(_f);

    // a key drawn twice is refused the second time
    for (uint32_t i = 0u; i < count; ++i)
    {
        const uint64_t key   = d_internal_diff_next(_state,
                                                    10u);
        const uint32_t value = d_internal_diff_next(_state,
                                                    4u);

        if (d_option_set_contains(&_f->set,
                                  key))
        {
            continue;
        }

        // the fourth value is none
        if (value == 3u)
        {
            d_internal_diff_put_unary(_f,
                                      key);
        }
        else
        {
            d_internal_diff_put(_f,
                                key,
                                (int32_t)value);
        }
    }

    return;
}

/*
d_tests_diff_laws
  The header's laws, over 2,000 pairs.
  Tests the following:
  - the whole is as many keys as its three parts, and the changed and the
    unchanged are the shared keys, so no key is in two parts
  - nothing changed is agreement, as d_option_set_agrees has it, and nothing
    different is equality, as d_option_set_equal has it
  - each part is the record filtered by its verdict, in the record's order
  - the other way round, the added are the removed and the changed the same
    in number
*/
static
void
d_tests_diff_laws(
    struct dj_test_suite* _suite
)
{
    static const fn_tests_diff_part parts[4] =
    {
        d_internal_diff_unchanged, d_internal_diff_changed,
        d_option_set_added_keys,   d_option_set_removed_keys
    };
    struct dj_tests_diff_set    lhs     = { 0 };
    struct dj_tests_diff_set    rhs     = { 0 };
    struct dj_option_diff_entry record[2 * D_TESTS_DIFF_ROOM];
    uint32_t                    state   = 20261228u;
    uint32_t                    wrong[4] = { 0u, 0u, 0u, 0u };
    uint32_t                    alike   = 0u;

    (void)d_test_suite_test(_suite,
                            "the header's laws");

    // each pair
    for (uint32_t pair = 0u; pair < 2000u; ++pair)
    {
        uint32_t counts[4] = { 0u, 0u, 0u, 0u };

        d_internal_diff_random(&lhs,
                               &state);
        d_internal_diff_random(&rhs,
                               &state);

        const uint32_t entries = d_internal_diff_count(
            d_option_set_diff(&lhs.set, &rhs.set, record,
                              2u * D_TESTS_DIFF_ROOM, NULL, NULL, NULL));

        // each part, against the record's entries of its verdict
        for (int32_t verdict = 0; verdict < 4; ++verdict)
        {
            uint64_t keys[2 * D_TESTS_DIFF_ROOM] = { 0u };
            uint32_t at                          = 0u;

            counts[verdict] = d_internal_diff_count(
                parts[verdict](&lhs.set, &rhs.set, keys,
                               2u * D_TESTS_DIFF_ROOM));

            for (uint32_t i = 0u; i < entries; ++i)
            {
                if (record[i].verdict == verdict)
                {
                    wrong[2] += (keys[at] != record[i].key) ? 1u : 0u;
                    ++at;
                }
            }

            wrong[2] += (at != counts[verdict]) ? 1u : 0u;
        }

        const uint32_t whole = d_internal_diff_count(
            d_option_set_diff_count(&lhs.set, &rhs.set, NULL, NULL, NULL));

        wrong[0] +=
            ( (whole != (counts[1] + counts[2] + counts[3])) ||
              ((counts[0] + counts[1]) !=
               d_internal_diff_count(
                   d_option_set_key_intersection(&lhs.set, &rhs.set, NULL,
                                                 0u))) ) ? 1u : 0u;
        wrong[1] +=
            ( ((counts[1] == 0u) != d_option_set_agrees(&lhs.set, &rhs.set,
                                                        NULL, NULL,
                                                        NULL)) ||
              ((whole == 0u) != d_option_set_equal(&lhs.set, &rhs.set,
                                                   NULL, NULL,
                                                   NULL)) ) ? 1u : 0u;
        wrong[3] +=
            ( (counts[2] !=
               d_internal_diff_count(
                   d_option_set_removed_keys(&rhs.set, &lhs.set, NULL,
                                             0u))) ||
              (counts[1] !=
               d_internal_diff_count(
                   d_internal_diff_changed(&rhs.set, &lhs.set, NULL,
                                           0u))) ) ? 1u : 0u;
        alike += (counts[1] == 0u) ? 1u : 0u;
    }

    D_TEST_CHECK_MSG(_suite,
                     "disjoint parts",
                     wrong[0] == 0u,
                     "the parts add up to the whole, and to the shared keys");
    D_TEST_CHECK_MSG(_suite,
                     "agreement and equality",
                     ( (wrong[1] == 0u)  &&
                       (alike > 50u)     &&
                       (alike < 1950u) ),
                     "no change is agreement, no difference equality");
    D_TEST_CHECK_MSG(_suite,
                     "the record's filters",
                     wrong[2] == 0u,
                     "each part is the record's entries of its verdict");
    D_TEST_CHECK_MSG(_suite,
                     "the other way round",
                     wrong[3] == 0u,
                     "added is removed, and changed as many");

    return;
}


//==============================================================================
// 6.  THE SECTION
//==============================================================================

/*
d_tests_option_diff_contracts
  The section: option's module, the difference's block, each part of the
  header a test.
*/
void
d_tests_option_diff_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "option");
    (void)d_test_suite_block(_suite,
                             "the difference's contracts");

    d_tests_diff_parts(_suite);
    d_tests_diff_calls(_suite);
    d_tests_diff_axes(_suite);
    d_tests_diff_record(_suite);
    d_tests_diff_laws(_suite);

    return;
}
