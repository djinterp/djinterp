/*******************************************************************************
* djinterp [test]                                          test_env_tests_base.c
*
* The test-framework environment headers' suite, block "base": env_test.h's
* probe, language level and version encoding.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_env_tests_base.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_env_tests.h"  // corresponding header


/*
d_tests_test_env_probe
  D_ENV_TEST_HAS_INCLUDE answers for a header the way the toolchain would.
  Tests the following:
  - the probe flag is 0 or 1
  - <stddef.h>, which every hosted and freestanding C has, is found exactly
    when the probe can run
  - a header no system has is never found
*/
bool
d_tests_test_env_probe(void)
{
    int found_stddef;
    int found_invented;

#if D_ENV_TEST_HAS_INCLUDE(<stddef.h>)
    found_stddef = 1;
#else
    found_stddef = 0;
#endif

#if D_ENV_TEST_HAS_INCLUDE(<djinterp_test_env_no_such_header_.h>)
    found_invented = 1;
#else
    found_invented = 0;
#endif

    D_TEST_REQUIRE( (D_ENV_TEST_CAN_PROBE_INCLUDE == 0) ||
                    (D_ENV_TEST_CAN_PROBE_INCLUDE == 1) );
    D_TEST_REQUIRE(found_stddef == D_ENV_TEST_CAN_PROBE_INCLUDE);
    D_TEST_REQUIRE(found_invented == 0);

    return true;
}

/*
d_tests_test_env_lang_level
  The one level the C frameworks' variadic macros need, named for both
languages.
  Tests the following:
  - in C, it is env_lang.h's C99-or-later answer
  - in C++, it is env_lang.h's C++11-or-later answer
*/
bool
d_tests_test_env_lang_level(void)
{
#if D_ENV_LANG_USING_CPP
    D_TEST_REQUIRE(D_ENV_TEST_LANG_C99_OR_CPP11 ==
                   (D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0));
#else
    D_TEST_REQUIRE(D_ENV_TEST_LANG_C99_OR_CPP11 ==
                   (D_ENV_LANG_IS_C99_OR_HIGHER ? 1 : 0));
#endif

    return true;
}

/*
d_tests_test_env_version_encoding
  Every framework's version is one number in the same encoding.
  Tests the following:
  - major.minor.patch encodes as major * 1000000 + minor * 1000 + patch
  - the encoding keeps the order of versions, across a minor's and a
    major's boundary
  - AT_LEAST holds at and above a version, and not below it
  - an unknown version, 0, is below every release
*/
bool
d_tests_test_env_version_encoding(void)
{
    D_TEST_REQUIRE(D_ENV_TEST_VERSION_ENCODE(1, 2, 3) == 1002003L);
    D_TEST_REQUIRE(D_ENV_TEST_VERSION_ENCODE(0, 15, 2) == 15002L);
    D_TEST_REQUIRE(D_ENV_TEST_VERSION_ENCODE(1, 83, 0) == 1083000L);

    D_TEST_REQUIRE(D_ENV_TEST_VERSION_ENCODE(1, 16, 999) <
                   D_ENV_TEST_VERSION_ENCODE(1, 17, 0));
    D_TEST_REQUIRE(D_ENV_TEST_VERSION_ENCODE(2, 999, 999) <
                   D_ENV_TEST_VERSION_ENCODE(3, 0, 0));

    D_TEST_REQUIRE(
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_TEST_VERSION_ENCODE(1, 17, 0),
                                    1, 17, 0));
    D_TEST_REQUIRE(
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_TEST_VERSION_ENCODE(1, 17, 0),
                                    1, 13, 0));
    D_TEST_REQUIRE(
        !D_ENV_TEST_VERSION_AT_LEAST(D_ENV_TEST_VERSION_ENCODE(1, 12, 9),
                                     1, 13, 0));

    D_TEST_REQUIRE(!D_ENV_TEST_VERSION_AT_LEAST(0, 0, 0, 1));
    D_TEST_REQUIRE(!D_ENV_TEST_VERSION_AT_LEAST(0, 1, 0, 0));

    return true;
}
