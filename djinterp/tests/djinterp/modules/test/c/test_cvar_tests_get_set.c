/*******************************************************************************
* djinterp [test]                                      test_cvar_tests_get_set.c
*
* test_cvar.h's suite, block "cvar_get_set_all": d_test_registry_get and _set:
* the default, a set read back, an unknown flag, a bool round trip.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_cvar_tests_get_set.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.30
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_cvar_tests.h"  // corresponding header


//==============================================================================
// 7.  VALUE GET/SET TESTS
//==============================================================================

/*
d_tests_cvar_get_default_value
  Tests that registry values have expected defaults after reset_all.
  NOTE: The flag-based API (d_test_registry_get) is ambiguous for flags that
  collide between dj_test_config_key and dj_test_metadata_flag (both enums start
  at 0). Use key-based macros for unambiguous access; flag-based access is
  tested only for flags whose numeric values are unique in the row array.
  Tests the following:
  - config-enabled default is true (bool)
  - skip default is false (bool)
  - timeout default is D_TEST_DEFAULT_TIMEOUT (size_t, via key)
*/
bool
d_tests_cvar_get_default_value(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_get_default_value");

    bool result = true;

    d_test_registry_init();
    d_test_registry_reset_all();

    // test 1: config-enabled default is true (key-based)
    result = D_TEST_CHECK_MSG(_suite,
                              "get_default_enabled_true",
                              D_TEST_REGISTRY_VALUE_BOOL("config-enabled")
                                  == true,
                              "'config-enabled' default should be true")
             && result;

    // test 2: skip default is false (key-based)
    result = D_TEST_CHECK_MSG(_suite,
                              "get_default_skip_false",
                              D_TEST_REGISTRY_VALUE_BOOL("skip") == false,
                              "'skip' default should be false") && result;

    // test 3: timeout default is D_TEST_DEFAULT_TIMEOUT (key-based)
    result = D_TEST_CHECK_MSG(_suite,
                              "get_default_timeout",
                              D_TEST_REGISTRY_VALUE_SIZE_T("timeout")
                                  == D_TEST_DEFAULT_TIMEOUT,
                              "'timeout' default should be "
                              "D_TEST_DEFAULT_TIMEOUT") && result;

    return result;
}

/*
d_tests_cvar_set_then_get
  Tests that d_test_registry_set changes the value and get reads it back.
  Tests the following:
  - Set a size_t value and get it back
  - Set a uint32_t value and get it back
*/
bool
d_tests_cvar_set_then_get(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_set_then_get");

    bool result = true;

    d_test_registry_init();
    d_test_registry_reset_all();

    union dj_test_value val = {0};

    // test 1: set max-failures to 42 and read back
    val.z  = 42;

    bool set_ok = d_test_registry_set(D_TEST_OPTIONS_MAX_FAILURES,
                                      val);

    result = D_TEST_CHECK_MSG(_suite,
                              "set_max_failures_ok",
                              set_ok == true,
                              "set(D_TEST_OPTIONS_MAX_FAILURES, 42) "
                              "should return true") && result;

    val = d_test_registry_get(D_TEST_OPTIONS_MAX_FAILURES);

    result = D_TEST_CHECK_MSG(_suite,
                              "get_max_failures_42",
                              val.z == 42,
                              "get(D_TEST_OPTIONS_MAX_FAILURES) should return "
                              "42 after set") && result;

    // test 2: set message-flags and read back
    val.u32 = 0xABCD1234;
    set_ok  = d_test_registry_set(D_TEST_OPTIONS_MESSAGE_FLAGS,
                                  val);

    result = D_TEST_CHECK_MSG(_suite,
                              "set_message_flags_ok",
                              set_ok == true,
                              "set(D_TEST_OPTIONS_MESSAGE_FLAGS) "
                              "should return true") && result;

    val = d_test_registry_get(D_TEST_OPTIONS_MESSAGE_FLAGS);

    result = D_TEST_CHECK_MSG(_suite,
                              "get_message_flags_readback",
                              val.u32 == 0xABCD1234,
                              "get(D_TEST_OPTIONS_MESSAGE_FLAGS) should "
                              "return 0xABCD1234") && result;

    // cleanup
    d_test_registry_reset_all();

    return result;
}

/*
d_tests_cvar_set_invalid_flag
  Tests that d_test_registry_set with an invalid flag returns false.
  Tests the following:
  - Invalid flag (9999) returns false
  - Invalid flag (0xFFFFFFFF) returns false
*/
bool
d_tests_cvar_set_invalid_flag(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_set_invalid_flag");

    bool result = true;

    d_test_registry_init();

    union dj_test_value val = {0};

    // test 1: invalid flag 9999
    val.u32 = 1;

    bool set_ok = d_test_registry_set(9999,
                                      val);

    result = D_TEST_CHECK_MSG(_suite,
                              "set_invalid_flag_9999",
                              set_ok == false,
                              "set(9999, ...) should return false") && result;

    // test 2: invalid flag 0xFFFFFFFF
    set_ok = d_test_registry_set(0xFFFFFFFF,
                                 val);

    result = D_TEST_CHECK_MSG(_suite,
                              "set_invalid_flag_max",
                              set_ok == false,
                              "set(0xFFFFFFFF, ...) should return false")
             && result;

    return result;
}

/*
d_tests_cvar_get_invalid_flag
  Tests that d_test_registry_get with an invalid flag returns a zeroed value.
  Tests the following:
  - Invalid flag returns value with ptr == NULL
*/
bool
d_tests_cvar_get_invalid_flag(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_get_invalid_flag");

    bool result = true;

    d_test_registry_init();

    // test 1: invalid flag returns zeroed union (ptr == NULL)
    union dj_test_value val = d_test_registry_get(9999);

    result = D_TEST_CHECK_MSG(_suite,
                              "get_invalid_flag_null",
                              val.ptr == NULL,
                              "get(9999) should return value with ptr == NULL")
             && result;

    return result;
}

/*
d_tests_cvar_set_get_bool
  Tests roundtrip set/get of a boolean value.
  Tests the following:
  - Set config-enabled to false, get returns false
  - Set config-enabled back to true, get returns true
*/
bool
d_tests_cvar_set_get_bool(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_set_get_bool");

    bool result = true;

    d_test_registry_init();
    d_test_registry_reset_all();

    union dj_test_value val = {0};

    // test 1: set enabled to false
    val.b = false;
    d_test_registry_set(D_TEST_OPTIONS_ENABLED,
                        val);

    val = d_test_registry_get(D_TEST_OPTIONS_ENABLED);

    result = D_TEST_CHECK_MSG(_suite,
                              "set_get_bool_false",
                              val.b == false,
                              "After set(ENABLED, false), get should "
                              "return false") && result;

    // test 2: set enabled back to true
    val.b = true;
    d_test_registry_set(D_TEST_OPTIONS_ENABLED,
                        val);

    val = d_test_registry_get(D_TEST_OPTIONS_ENABLED);

    result = D_TEST_CHECK_MSG(_suite,
                              "set_get_bool_true",
                              val.b == true,
                              "After set(ENABLED, true), get "
                              "should return true") && result;

    // cleanup
    d_test_registry_reset_all();

    return result;
}

/*
d_tests_cvar_get_set_all
  Aggregation function that runs all value get/set tests.
*/
bool
d_tests_cvar_get_set_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "cvar_get_set_all");

    bool result = true;

    result = d_tests_cvar_get_default_value(_suite)  && result;
    result = d_tests_cvar_set_then_get(_suite)       && result;
    result = d_tests_cvar_set_invalid_flag(_suite)   && result;
    result = d_tests_cvar_get_invalid_flag(_suite)   && result;
    result = d_tests_cvar_set_get_bool(_suite)       && result;

    return result;
}
