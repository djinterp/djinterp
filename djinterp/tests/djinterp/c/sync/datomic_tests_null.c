/*******************************************************************************
* djinterp [sync]                                           datomic_tests_null.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/datomic_tests_null.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "datomic_tests.h"


/*
d_tests_datomic_null_load
  Tests null-safety of atomic load operations.
  Tests the following:
  - d_atomic_load_int(NULL) returns zero
  - d_atomic_load_uint(NULL) returns zero
  - d_atomic_load_llong(NULL) returns zero
  - d_atomic_load_size(NULL) returns zero
  - d_atomic_load_int_explicit(NULL, ...) returns zero
*/
bool d_tests_datomic_null_load(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_test(_suite, "datomic_null_load");

    result = true;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_load_int",
                              d_atomic_load_int(NULL) == 0,
                              "Load int from NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_load_uint",
                              d_atomic_load_uint(NULL) == 0U,
                              "Load uint from NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_load_llong",
                              d_atomic_load_llong(NULL) == 0LL,
                              "Load llong from NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_load_size",
                              d_atomic_load_size(NULL) == (size_t)0,
                              "Load size from NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_load_explicit",
                              d_atomic_load_int_explicit(NULL, D_MEMORY_ORDER_SEQ_CST) == 0,
                              "Load explicit from NULL should return 0") && result;

    return result;
}

/*
d_tests_datomic_null_store
  Tests null-safety of atomic store operations.
  Tests the following:
  - d_atomic_store_int(NULL, ...) does not crash
  - d_atomic_store_llong(NULL, ...) does not crash
  - d_atomic_store_int_explicit(NULL, ...) does not crash
*/
bool d_tests_datomic_null_store(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_test(_suite, "datomic_null_store");

    result = true;

    // these should silently return without crashing
    d_atomic_store_int(NULL, 42);
    d_atomic_store_llong(NULL, 42LL);
    d_atomic_store_int_explicit(NULL, 42,
                                 D_MEMORY_ORDER_SEQ_CST);

    result = D_TEST_CHECK_MSG(_suite,
                              "null_store_no_crash",
                              true,
                              "Store to NULL should not crash") && result;

    return result;
}

/*
d_tests_datomic_null_exchange
  Tests null-safety of atomic exchange operations.
  Tests the following:
  - d_atomic_exchange_int(NULL, ...) returns zero
  - d_atomic_exchange_llong(NULL, ...) returns zero
  - d_atomic_exchange_int_explicit(NULL, ...) returns zero
*/
bool d_tests_datomic_null_exchange(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_test(_suite, "datomic_null_exchange");

    result = true;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_exchange_int",
                              d_atomic_exchange_int(NULL, 42) == 0,
                              "Exchange int on NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_exchange_llong",
                              d_atomic_exchange_llong(NULL, 42LL) == 0LL,
                              "Exchange llong on NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_exchange_explicit",
                              d_atomic_exchange_int_explicit(NULL, 42, D_MEMORY_ORDER_SEQ_CST) == 0,
                              "Exchange explicit on NULL should return 0") && result;

    return result;
}

/*
d_tests_datomic_null_cas
  Tests null-safety of atomic compare-and-exchange operations.
  Tests the following:
  - d_atomic_compare_exchange_strong_int(NULL, ...) returns false
  - CAS with NULL expected pointer returns false
  - CAS with both NULL obj and expected returns false
  - d_atomic_compare_exchange_strong_int_explicit(NULL, ...) false
*/
bool d_tests_datomic_null_cas(
    struct dj_test_suite* _suite
)
{
    bool         result;
    dj_atomic_int val;
    int          expected;

    d_test_suite_test(_suite, "datomic_null_cas");

    result = true;

    d_atomic_init_int(&val, 100);
    expected = 100;

    // null object
    result = D_TEST_CHECK_MSG(_suite,
                              "null_cas_obj",
                              !d_atomic_compare_exchange_strong_int(NULL, &expected, 200),
                              "CAS with NULL obj should return false") && result;

    // null expected pointer
    result = D_TEST_CHECK_MSG(_suite,
                              "null_cas_expected",
                              !d_atomic_compare_exchange_strong_int(&val, NULL, 200),
                              "CAS with NULL expected should return false") && result;

    // both null
    result = D_TEST_CHECK_MSG(_suite,
                              "null_cas_both",
                              !d_atomic_compare_exchange_strong_int(NULL, NULL, 200),
                              "CAS with both NULL should return false") && result;

    // explicit variant
    result = D_TEST_CHECK_MSG(_suite,
                              "null_cas_explicit",
                              !d_atomic_compare_exchange_strong_int_explicit( NULL, &expected, 200, D_MEMORY_ORDER_SEQ_CST, D_MEMORY_ORDER_SEQ_CST),
                              "CAS explicit with NULL obj should return false") && result;

    // verify val was not modified by any null-guarded CAS
    result = D_TEST_CHECK_MSG(_suite,
                              "null_cas_no_side_effect",
                              d_atomic_load_int(&val) == 100,
                              "CAS with NULL expected should not modify value") && result;

    return result;
}

/*
d_tests_datomic_null_fetch
  Tests null-safety of atomic fetch-and-modify operations.
  Tests the following:
  - d_atomic_fetch_add_int(NULL, ...) returns zero
  - d_atomic_fetch_sub_int(NULL, ...) returns zero
  - d_atomic_fetch_or_int(NULL, ...) returns zero
  - d_atomic_fetch_xor_int(NULL, ...) returns zero
  - d_atomic_fetch_and_int(NULL, ...) returns zero
  - d_atomic_fetch_add_int_explicit(NULL, ...) returns zero
*/
bool d_tests_datomic_null_fetch(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_test(_suite, "datomic_null_fetch");

    result = true;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_fetch_add",
                              d_atomic_fetch_add_int(NULL, 1) == 0,
                              "Fetch-add on NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_fetch_sub",
                              d_atomic_fetch_sub_int(NULL, 1) == 0,
                              "Fetch-sub on NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_fetch_or",
                              d_atomic_fetch_or_int(NULL, 0xFF) == 0,
                              "Fetch-or on NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_fetch_xor",
                              d_atomic_fetch_xor_int(NULL, 0xFF) == 0,
                              "Fetch-xor on NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_fetch_and",
                              d_atomic_fetch_and_int(NULL, 0xFF) == 0,
                              "Fetch-and on NULL should return 0") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_fetch_add_explicit",
                              d_atomic_fetch_add_int_explicit(NULL, 1, D_MEMORY_ORDER_SEQ_CST) == 0,
                              "Fetch-add explicit on NULL should return 0") && result;

    return result;
}

/*
d_tests_datomic_null_flag
  Tests null-safety of atomic flag operations.
  Tests the following:
  - d_atomic_flag_test_and_set(NULL) returns false
  - d_atomic_flag_clear(NULL) does not crash
  - d_atomic_flag_test_and_set_explicit(NULL, ...) returns false
  - d_atomic_flag_clear_explicit(NULL, ...) does not crash
*/
bool d_tests_datomic_null_flag(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_test(_suite, "datomic_null_flag");

    result = true;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_flag_test_and_set",
                              !d_atomic_flag_test_and_set(NULL),
                              "Flag test_and_set on NULL should return false") && result;

    // should not crash
    d_atomic_flag_clear(NULL);

    result = D_TEST_CHECK_MSG(_suite,
                              "null_flag_clear",
                              true,
                              "Flag clear on NULL should not crash") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_flag_test_and_set_explicit",
                              !d_atomic_flag_test_and_set_explicit( NULL, D_MEMORY_ORDER_SEQ_CST),
                              "Flag test_and_set explicit on NULL should return false") && result;

    // should not crash
    d_atomic_flag_clear_explicit(NULL, D_MEMORY_ORDER_SEQ_CST);

    result = D_TEST_CHECK_MSG(_suite,
                              "null_flag_clear_explicit",
                              true,
                              "Flag clear explicit on NULL should not crash") && result;

    return result;
}

/*
d_tests_datomic_null_ptr
  Tests null-safety of atomic pointer operations.
  Tests the following:
  - d_atomic_load_ptr(NULL) returns NULL
  - d_atomic_store_ptr(NULL, ...) does not crash
  - d_atomic_exchange_ptr(NULL, ...) returns NULL
  - d_atomic_compare_exchange_strong_ptr(NULL, ...) returns false
  - d_atomic_load_ptr_explicit(NULL, ...) returns NULL
  - d_atomic_exchange_ptr_explicit(NULL, ...) returns NULL
*/
bool d_tests_datomic_null_ptr(
    struct dj_test_suite* _suite
)
{
    bool  result;
    int   dummy;
    void* expected;

    d_test_suite_test(_suite, "datomic_null_ptr");

    result   = true;
    dummy    = 42;
    expected = &dummy;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_ptr_load",
                              d_atomic_load_ptr(NULL) == NULL,
                              "Load ptr from NULL should return NULL") && result;

    // should not crash
    d_atomic_store_ptr(NULL, &dummy);

    result = D_TEST_CHECK_MSG(_suite,
                              "null_ptr_store",
                              true,
                              "Store ptr to NULL should not crash") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_ptr_exchange",
                              d_atomic_exchange_ptr(NULL, &dummy) == NULL,
                              "Exchange ptr on NULL should return NULL") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_ptr_cas",
                              !d_atomic_compare_exchange_strong_ptr(NULL, &expected, &dummy),
                              "CAS ptr on NULL should return false") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_ptr_load_explicit",
                              d_atomic_load_ptr_explicit( NULL, D_MEMORY_ORDER_SEQ_CST) == NULL,
                              "Load ptr explicit from NULL should return NULL") && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "null_ptr_exchange_explicit",
                              d_atomic_exchange_ptr_explicit( NULL, &dummy, D_MEMORY_ORDER_SEQ_CST) == NULL,
                              "Exchange ptr explicit on NULL should return NULL") && result;

    return result;
}

/*
d_tests_datomic_null_all
  Runs all null-safety tests.
  Tests the following:
  - null load, store, exchange, CAS, fetch, flag, and pointer ops
*/
bool d_tests_datomic_null_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "datomic_null_all");

    result = true;

    result = d_tests_datomic_null_load(_suite) && result;
    result = d_tests_datomic_null_store(_suite) && result;
    result = d_tests_datomic_null_exchange(_suite) && result;
    result = d_tests_datomic_null_cas(_suite) && result;
    result = d_tests_datomic_null_fetch(_suite) && result;
    result = d_tests_datomic_null_flag(_suite) && result;
    result = d_tests_datomic_null_ptr(_suite) && result;

    return result;
}
