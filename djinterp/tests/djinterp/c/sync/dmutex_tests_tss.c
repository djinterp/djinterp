/*******************************************************************************
* djinterp [sync]                                             dmutex_tests_tss.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/dmutex_tests_tss.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "dmutex_tests.h"


///////////////////////////////////////////////////////////////////////////////
// file-scope helper structs and worker functions
///////////////////////////////////////////////////////////////////////////////

// helper struct for per-thread TSS isolation test
struct dj_test_tss_thread_data
{
    dj_tss_t key;
    int     child_value;
    void*   child_got;
};

// helper: child thread that reads then writes its own TSS value
static
dj_thread_result_t d_internal_tests_tss_child_worker(
    void* _arg
)
{
    struct dj_test_tss_thread_data* data;

    data = (struct dj_test_tss_thread_data*)_arg;

    // child sees its own TSS (initially NULL)
    data->child_got = d_tss_get(data->key);

    // child sets its own TSS
    d_tss_set(data->key, &data->child_value);

    return D_THREAD_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////
// test functions
///////////////////////////////////////////////////////////////////////////////

/*
d_tests_tss_create_delete
  Tests the d_tss_create and d_tss_delete functions.
  Tests the following:
  - successful creation returns D_MUTEX_SUCCESS
  - successful deletion returns D_MUTEX_SUCCESS
  - creation with NULL destructor succeeds
  - multiple keys can be created
*/
bool d_tests_tss_create_delete(
    struct dj_test_suite* _suite
)
{
    bool    result;
    dj_tss_t key;
    int     rc;

    d_test_suite_test(_suite, "tss_create_delete");

    result = true;

    // test 1: create with NULL destructor
    rc     = d_tss_create(&key, NULL);
    result = D_TEST_CHECK_MSG(_suite,
                              "tss_create_null_dtor",
                              rc == D_MUTEX_SUCCESS,
                              "d_tss_create with NULL destructor should succeed") && result;

    if (rc == D_MUTEX_SUCCESS)
    {
        // test 2: delete succeeds
        rc     = d_tss_delete(key);
        result = D_TEST_CHECK_MSG(_suite,
                                  "tss_delete_success",
                                  rc == D_MUTEX_SUCCESS,
                                  "d_tss_delete should return D_MUTEX_SUCCESS") && result;
    }

    // test 3: multiple keys
    {
        dj_tss_t key_a;
        dj_tss_t key_b;
        int     rc_a;
        int     rc_b;

        rc_a = d_tss_create(&key_a, NULL);
        rc_b = d_tss_create(&key_b, NULL);

        result = D_TEST_CHECK_MSG(_suite,
                                  "tss_create_multiple",
                                  rc_a == D_MUTEX_SUCCESS && rc_b == D_MUTEX_SUCCESS,
                                  "Multiple TSS keys should be creatable") && result;

        if (rc_a == D_MUTEX_SUCCESS)
        {
            d_tss_delete(key_a);
        }

        if (rc_b == D_MUTEX_SUCCESS)
        {
            d_tss_delete(key_b);
        }
    }

    return result;
}

/*
d_tests_tss_get_set
  Tests the d_tss_get and d_tss_set functions.
  Tests the following:
  - get on unset key returns NULL
  - set then get returns the set value
  - overwriting a value works correctly
  - setting NULL clears the value
*/
bool d_tests_tss_get_set(
    struct dj_test_suite* _suite
)
{
    bool    result;
    dj_tss_t key;
    int     rc;
    void*   val;

    d_test_suite_test(_suite, "tss_get_set");

    result = true;

    rc = d_tss_create(&key, NULL);

    if (rc == D_MUTEX_SUCCESS)
    {
        // test 1: get on freshly created key returns NULL
        val    = d_tss_get(key);
        result = D_TEST_CHECK_MSG(_suite,
                                  "tss_get_initial_null",
                                  val == NULL,
                                  "Get on unset key should return NULL") && result;

        // test 2: set then get
        {
            int  data;
            int* retrieved;

            data = 12345;
            rc   = d_tss_set(key, &data);

            result = D_TEST_CHECK_MSG(_suite,
                                      "tss_set_success",
                                      rc == D_MUTEX_SUCCESS,
                                      "d_tss_set should return D_MUTEX_SUCCESS") && result;

            retrieved = (int*)d_tss_get(key);

            result = D_TEST_CHECK_MSG(_suite,
                                      "tss_get_after_set",
                                      retrieved == &data && *retrieved == 12345,
                                      "Get should return the pointer set previously") && result;
        }

        // test 3: overwrite value
        {
            int  new_data;
            int* retrieved;

            new_data  = 99999;
            d_tss_set(key, &new_data);
            retrieved = (int*)d_tss_get(key);

            result = D_TEST_CHECK_MSG(_suite,
                                      "tss_overwrite",
                                      retrieved == &new_data && *retrieved == 99999,
                                      "Overwritten TSS value should be retrievable") && result;
        }

        // test 4: set NULL to clear
        d_tss_set(key, NULL);
        val = d_tss_get(key);

        result = D_TEST_CHECK_MSG(_suite,
                                  "tss_set_null_clear",
                                  val == NULL,
                                  "Setting NULL should clear the TSS value") && result;

        d_tss_delete(key);
    }

    return result;
}

/*
d_tests_tss_per_thread
  Tests that TSS values are per-thread.
  Tests the following:
  - main thread and child thread have independent TSS values
  - setting TSS in child does not affect main thread's TSS value
*/
bool d_tests_tss_per_thread(
    struct dj_test_suite* _suite
)
{
    bool    result;
    dj_tss_t key;
    int     rc;

    d_test_suite_test(_suite, "tss_per_thread");

    result = true;

    rc = d_tss_create(&key, NULL);

    if (rc == D_MUTEX_SUCCESS)
    {
        struct dj_test_tss_thread_data shared;
        dj_thread_t                    thd;
        int                           main_value;

        main_value = 111;

        // set main thread's TSS
        d_tss_set(key, &main_value);

        shared.key         = key;
        shared.child_value = 222;
        shared.child_got   = NULL;

        rc = d_thread_create(&thd,
                                 d_internal_tests_tss_child_worker,
                             &shared);

        if (rc == D_MUTEX_SUCCESS)
        {
            d_thread_join(thd, NULL);

            // test 1: child thread started with NULL TSS
            result = D_TEST_CHECK_MSG(_suite,
                                      "tss_per_thread_child_null",
                                      shared.child_got == NULL,
                                      "Child thread should see NULL for unset TSS") && result;

            // test 2: main thread's TSS is unaffected
            {
                int* main_got;

                main_got = (int*)d_tss_get(key);

                result = D_TEST_CHECK_MSG(_suite,
                                          "tss_per_thread_main_intact",
                                          main_got == &main_value && *main_got == 111,
                                          "Main thread TSS should be unaffected by " "child") && result;
            }
        }

        d_tss_delete(key);
    }

    return result;
}

/*
d_tests_tss_all
  Aggregation function that runs all TSS tests.
*/
bool d_tests_tss_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "tss_all");

    result = true;

    result = d_tests_tss_create_delete(_suite) && result;
    result = d_tests_tss_get_set(_suite) && result;
    result = d_tests_tss_per_thread(_suite) && result;

    return result;
}
