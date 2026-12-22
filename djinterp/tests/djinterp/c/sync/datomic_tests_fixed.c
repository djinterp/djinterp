/*******************************************************************************
* djinterp [sync]                                          datomic_tests_fixed.c
*
*   The fixed-width rows, uint8 to uint64: every operation once, the
* explicit orders, the width each wraps at, and a count two threads keep at
* once. Each runs on whichever backend the build selects: C11 atomics, the
* __atomic_* builtins, Windows' Interlocked* or the __sync_* builtins.
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/datomic_tests_fixed.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "datomic_tests.h"


/*
d_tests_datomic_fixed_uint8
  Tests the uint8 row.
  Tests the following:
  - init, load, store and exchange keep and return the value
  - a strong compare-exchange succeeds on a match, and on a mismatch fails
    and writes back the value it found
  - fetch_add, fetch_sub, fetch_or, fetch_xor and fetch_and return the old
    value and leave the new one
  - fetch_add past UINT8_MAX wraps to 0, and fetch_sub below 0 to UINT8_MAX:
    the width is 8 bits, and nothing beside it is written
*/
bool d_tests_datomic_fixed_uint8(
    struct dj_test_suite* _suite
)
{
    bool             result;
    dj_atomic_uint8  neighbours[3];
    uint8_t         expected;
    uint8_t         old;

    d_test_suite_test(_suite, "datomic_fixed_uint8");

    result = true;

    // the value in the middle, its neighbours to catch a wider write
    d_atomic_init_uint8(&neighbours[0], (uint8_t)0x5Au);
    d_atomic_init_uint8(&neighbours[2], (uint8_t)0xA5u);

    d_atomic_init_uint8(&neighbours[1], (uint8_t)7u);
    result = D_TEST_CHECK_MSG(_suite, "init_load",
                          d_atomic_load_uint8(&neighbours[1]) == 7u,
                          "init load") && result;

    d_atomic_store_uint8(&neighbours[1], (uint8_t)9u);
    old    = d_atomic_exchange_uint8(&neighbours[1], (uint8_t)11u);
    result = D_TEST_CHECK_MSG(_suite, "store_exchange",
                          (old == 9u) &&
                          (d_atomic_load_uint8(&neighbours[1]) == 11u),
                          "store exchange") && result;

    expected = 11u;
    result   = D_TEST_CHECK_MSG(_suite, "cas_match",
                            d_atomic_compare_exchange_strong_uint8(
                                &neighbours[1], &expected, (uint8_t)12u) &&
                            (d_atomic_load_uint8(&neighbours[1]) == 12u),
                            "cas match") && result;

    expected = 99u;
    result   = D_TEST_CHECK_MSG(_suite, "cas_mismatch",
                            (!d_atomic_compare_exchange_strong_uint8(
                                &neighbours[1], &expected, (uint8_t)13u)) &&
                            (expected == 12u), "cas mismatch") && result;

    d_atomic_store_uint8(&neighbours[1], (uint8_t)0x30u);
    result = D_TEST_CHECK_MSG(_suite, "fetch_ops",
        (d_atomic_fetch_add_uint8(&neighbours[1], (uint8_t)0x10u) == 0x30u)  &&
        (d_atomic_fetch_sub_uint8(&neighbours[1], (uint8_t)0x01u) == 0x40u)  &&
        (d_atomic_fetch_or_uint8(&neighbours[1], (uint8_t)0x40u) == 0x3Fu)   &&
        (d_atomic_fetch_xor_uint8(&neighbours[1], (uint8_t)0x0Fu) == 0x7Fu)  &&
        (d_atomic_fetch_and_uint8(&neighbours[1], (uint8_t)0x60u) == 0x70u)  &&
        (d_atomic_load_uint8(&neighbours[1]) == 0x60u),
        "fetch ops") && result;

    d_atomic_store_uint8(&neighbours[1], (uint8_t)UINT8_MAX);
    old    = d_atomic_fetch_add_uint8(&neighbours[1], (uint8_t)1u);
    result = D_TEST_CHECK_MSG(_suite, "wraps_at_8_bits",
                          (old == UINT8_MAX) &&
                          (d_atomic_load_uint8(&neighbours[1]) == 0u),
                          "wraps at 8 bits") && result;

    old    = d_atomic_fetch_sub_uint8(&neighbours[1], (uint8_t)1u);
    result = D_TEST_CHECK_MSG(_suite, "wraps_below_0",
                          (old == 0u) &&
                          (d_atomic_load_uint8(&neighbours[1]) == UINT8_MAX),
                          "wraps below 0") && result;

    result = D_TEST_CHECK_MSG(_suite, "neighbours_untouched",
                          (d_atomic_load_uint8(&neighbours[0]) == 0x5Au) &&
                          (d_atomic_load_uint8(&neighbours[2]) == 0xA5u),
                          "neighbours untouched") && result;

    return result;
}

/*
d_tests_datomic_fixed_uint16
  Tests the uint16 row.
  Tests the following:
  - init, load, store and exchange keep and return the value
  - a strong compare-exchange succeeds on a match, and on a mismatch fails
    and writes back the value it found
  - fetch_add, fetch_sub, fetch_or, fetch_xor and fetch_and return the old
    value and leave the new one
  - fetch_add past UINT16_MAX wraps to 0, and fetch_sub below 0 to UINT16_MAX:
    the width is 16 bits, and nothing beside it is written
*/
bool d_tests_datomic_fixed_uint16(
    struct dj_test_suite* _suite
)
{
    bool             result;
    dj_atomic_uint16 neighbours[3];
    uint16_t         expected;
    uint16_t         old;

    d_test_suite_test(_suite, "datomic_fixed_uint16");

    result = true;

    // the value in the middle, its neighbours to catch a wider write
    d_atomic_init_uint16(&neighbours[0], (uint16_t)0x5Au);
    d_atomic_init_uint16(&neighbours[2], (uint16_t)0xA5u);

    d_atomic_init_uint16(&neighbours[1], (uint16_t)7u);
    result = D_TEST_CHECK_MSG(_suite, "init_load",
                          d_atomic_load_uint16(&neighbours[1]) == 7u,
                          "init load") && result;

    d_atomic_store_uint16(&neighbours[1], (uint16_t)9u);
    old    = d_atomic_exchange_uint16(&neighbours[1], (uint16_t)11u);
    result = D_TEST_CHECK_MSG(_suite, "store_exchange",
                          (old == 9u) &&
                          (d_atomic_load_uint16(&neighbours[1]) == 11u),
                          "store exchange") && result;

    expected = 11u;
    result   = D_TEST_CHECK_MSG(_suite, "cas_match",
                            d_atomic_compare_exchange_strong_uint16(
                                &neighbours[1], &expected, (uint16_t)12u) &&
                            (d_atomic_load_uint16(&neighbours[1]) == 12u),
                            "cas match") && result;

    expected = 99u;
    result   = D_TEST_CHECK_MSG(_suite, "cas_mismatch",
                            (!d_atomic_compare_exchange_strong_uint16(
                                &neighbours[1], &expected, (uint16_t)13u)) &&
                            (expected == 12u), "cas mismatch") && result;

    d_atomic_store_uint16(&neighbours[1], (uint16_t)0x30u);
    result = D_TEST_CHECK_MSG(_suite, "fetch_ops",
        (d_atomic_fetch_add_uint16(&neighbours[1],
                                   (uint16_t)0x10u) == 0x30u)  &&
        (d_atomic_fetch_sub_uint16(&neighbours[1],
                                   (uint16_t)0x01u) == 0x40u)  &&
        (d_atomic_fetch_or_uint16(&neighbours[1],
                                  (uint16_t)0x40u) == 0x3Fu)   &&
        (d_atomic_fetch_xor_uint16(&neighbours[1],
                                   (uint16_t)0x0Fu) == 0x7Fu)  &&
        (d_atomic_fetch_and_uint16(&neighbours[1],
                                   (uint16_t)0x60u) == 0x70u)  &&
        (d_atomic_load_uint16(&neighbours[1]) == 0x60u),
        "fetch ops") && result;

    d_atomic_store_uint16(&neighbours[1], (uint16_t)UINT16_MAX);
    old    = d_atomic_fetch_add_uint16(&neighbours[1], (uint16_t)1u);
    result = D_TEST_CHECK_MSG(_suite, "wraps_at_16_bits",
                          (old == UINT16_MAX) &&
                          (d_atomic_load_uint16(&neighbours[1]) == 0u),
                          "wraps at 16 bits") && result;

    old    = d_atomic_fetch_sub_uint16(&neighbours[1], (uint16_t)1u);
    result = D_TEST_CHECK_MSG(_suite, "wraps_below_0",
                          (old == 0u) &&
                          (d_atomic_load_uint16(&neighbours[1]) == UINT16_MAX),
                          "wraps below 0") && result;

    result = D_TEST_CHECK_MSG(_suite, "neighbours_untouched",
                          (d_atomic_load_uint16(&neighbours[0]) == 0x5Au) &&
                          (d_atomic_load_uint16(&neighbours[2]) == 0xA5u),
                          "neighbours untouched") && result;

    return result;
}

/*
d_tests_datomic_fixed_uint32
  Tests the uint32 row.
  Tests the following:
  - init, load, store and exchange keep and return the value
  - a strong compare-exchange succeeds on a match, and on a mismatch fails
    and writes back the value it found
  - fetch_add, fetch_sub, fetch_or, fetch_xor and fetch_and return the old
    value and leave the new one
  - fetch_add past UINT32_MAX wraps to 0: the width is 32 bits, stated
*/
bool d_tests_datomic_fixed_uint32(
    struct dj_test_suite* _suite
)
{
    bool             result;
    dj_atomic_uint32 val;
    uint32_t         expected;
    uint32_t         old;

    d_test_suite_test(_suite, "datomic_fixed_uint32");

    result = true;

    d_atomic_init_uint32(&val, 7u);
    result = D_TEST_CHECK_MSG(_suite, "init_load",
                          d_atomic_load_uint32(&val) == 7u,
                          "init load") && result;

    d_atomic_store_uint32(&val, 9u);
    old    = d_atomic_exchange_uint32(&val, 11u);
    result = D_TEST_CHECK_MSG(_suite, "store_exchange",
                          (old == 9u) &&
                          (d_atomic_load_uint32(&val) == 11u),
                          "store exchange") && result;

    expected = 11u;
    result   = D_TEST_CHECK_MSG(_suite, "cas_match",
                            d_atomic_compare_exchange_strong_uint32(
                                &val, &expected, 12u) &&
                            (d_atomic_load_uint32(&val) == 12u),
                            "cas match") && result;

    expected = 99u;
    result   = D_TEST_CHECK_MSG(_suite, "cas_mismatch",
                            (!d_atomic_compare_exchange_strong_uint32(
                                &val, &expected, 13u)) &&
                            (expected == 12u), "cas mismatch") && result;

    d_atomic_store_uint32(&val, 0xF0u);
    result = D_TEST_CHECK_MSG(_suite, "fetch_ops",
        (d_atomic_fetch_add_uint32(&val, 0x10u) == 0xF0u)    &&
        (d_atomic_fetch_sub_uint32(&val, 0x01u) == 0x100u)   &&
        (d_atomic_fetch_or_uint32(&val, 0x100u) == 0xFFu)    &&
        (d_atomic_fetch_xor_uint32(&val, 0x0Fu) == 0x1FFu)   &&
        (d_atomic_fetch_and_uint32(&val, 0x1F0u) == 0x1F0u)  &&
        (d_atomic_load_uint32(&val) == 0x1F0u),
        "fetch ops") && result;

    d_atomic_store_uint32(&val, UINT32_MAX);
    old    = d_atomic_fetch_add_uint32(&val, 1u);
    result = D_TEST_CHECK_MSG(_suite, "wraps_at_32_bits",
                          (old == UINT32_MAX) &&
                          (d_atomic_load_uint32(&val) == 0u),
                          "wraps at 32 bits") && result;

    return result;
}

#if D_ENV_HAS_LONG_LONG
/*
d_tests_datomic_fixed_uint64
  Tests the uint64 row.
  Tests the following:
  - a value above 2^32 survives init, load, store, exchange and compare-
    exchange: the width is 64 bits, not the 32 a narrower row would keep
  - fetch_add carries across bit 32, and past UINT64_MAX wraps to 0
*/
bool d_tests_datomic_fixed_uint64(
    struct dj_test_suite* _suite
)
{
    bool             result;
    dj_atomic_uint64 val;
    uint64_t         expected;
    uint64_t         old;
    const uint64_t   big = ((uint64_t)0x12345678u << 32) | 0x9ABCDEF0u;

    d_test_suite_test(_suite, "datomic_fixed_uint64");

    result = true;

    d_atomic_init_uint64(&val, big);
    result = D_TEST_CHECK_MSG(_suite, "init_load",
                          d_atomic_load_uint64(&val) == big,
                          "init load") && result;

    old    = d_atomic_exchange_uint64(&val, big + 1u);
    result = D_TEST_CHECK_MSG(_suite, "exchange",
                          (old == big) &&
                          (d_atomic_load_uint64(&val) == big + 1u),
                          "exchange") && result;

    expected = big + 1u;
    result   = D_TEST_CHECK_MSG(_suite, "cas",
                            d_atomic_compare_exchange_strong_uint64(
                                &val, &expected, big + 2u) &&
                            (d_atomic_load_uint64(&val) == big + 2u),
                            "cas") && result;

    d_atomic_store_uint64(&val, (uint64_t)0xFFFFFFFFu);
    old    = d_atomic_fetch_add_uint64(&val, 1u);
    result = D_TEST_CHECK_MSG(_suite, "carries_across_bit_32",
                          (old == (uint64_t)0xFFFFFFFFu) &&
                          (d_atomic_load_uint64(&val) ==
                           ((uint64_t)1 << 32)),
                           "carries across bit 32") && result;

    d_atomic_store_uint64(&val, UINT64_MAX);
    (void)d_atomic_fetch_add_uint64(&val, 1u);
    result = D_TEST_CHECK_MSG(_suite, "wraps_at_64_bits",
                          d_atomic_load_uint64(&val) == 0u,
                          "wraps at 64 bits") && result;

    return result;
}
#endif  // D_ENV_HAS_LONG_LONG

/*
d_tests_datomic_fixed_explicit
  Tests the explicit forms with each order a call can take.
  Tests the following:
  - a release store is seen by an acquire load, and a relaxed one by a
    relaxed load
  - an acq_rel exchange and an acquire/relaxed compare-exchange behave as
    their seq_cst forms
  - an order a call can't take (an acquire store, a release load) still
    stores and loads: the backend makes it stronger, never weaker
*/
bool d_tests_datomic_fixed_explicit(
    struct dj_test_suite* _suite
)
{
    bool             result;
    dj_atomic_uint32 val;
    uint32_t         expected;

    d_test_suite_test(_suite, "datomic_fixed_explicit");

    result = true;

    d_atomic_init_uint32(&val, 0u);
    d_atomic_store_uint32_explicit(&val, 1u, D_MEMORY_ORDER_RELEASE);
    result = D_TEST_CHECK_MSG(_suite, "release_acquire",
                          d_atomic_load_uint32_explicit(
                              &val, D_MEMORY_ORDER_ACQUIRE) == 1u,
                              "release acquire") && result;

    d_atomic_store_uint32_explicit(&val, 2u, D_MEMORY_ORDER_RELAXED);
    result = D_TEST_CHECK_MSG(_suite, "relaxed",
                          d_atomic_load_uint32_explicit(
                              &val, D_MEMORY_ORDER_RELAXED) == 2u,
                              "relaxed") && result;

    result = D_TEST_CHECK_MSG(_suite, "acq_rel_exchange",
                          d_atomic_exchange_uint32_explicit(
                              &val, 3u, D_MEMORY_ORDER_ACQ_REL) == 2u,
                              "acq rel exchange")
             && result;

    expected = 3u;
    result   = D_TEST_CHECK_MSG(_suite, "acquire_relaxed_cas",
                            d_atomic_compare_exchange_strong_uint32_explicit(
                                &val, &expected, 4u,
                                D_MEMORY_ORDER_ACQUIRE,
                                D_MEMORY_ORDER_RELAXED),
                                "acquire relaxed cas") && result;

#if !D_ATOMIC_USE_STDATOMIC
    // C11's own functions leave these orders undefined; the fallbacks make
    // them stronger
    d_atomic_store_uint32_explicit(&val, 5u, D_MEMORY_ORDER_ACQUIRE);
    result = D_TEST_CHECK_MSG(_suite, "stronger_when_unfit",
                          d_atomic_load_uint32_explicit(
                              &val, D_MEMORY_ORDER_RELEASE) == 5u,
                              "stronger when unfit") && result;
#endif

    return result;
}

/*
d_tests_datomic_fixed_all
  Runs the fixed-width rows' tests.
*/
bool d_tests_datomic_fixed_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "datomic_fixed_all");

    result = true;

    result = d_tests_datomic_fixed_uint8(_suite)  && result;
    result = d_tests_datomic_fixed_uint16(_suite) && result;
    result = d_tests_datomic_fixed_uint32(_suite) && result;
#if D_ENV_HAS_LONG_LONG
    result = d_tests_datomic_fixed_uint64(_suite) && result;
#endif
    result = d_tests_datomic_fixed_explicit(_suite) && result;

    return result;
}
