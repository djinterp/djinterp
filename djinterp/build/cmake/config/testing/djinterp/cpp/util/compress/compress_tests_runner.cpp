/*******************************************************************************
* djinterp [utility]                                   compress_tests_runner.cpp
*
*   Entry point for the compress.hpp / compress.cpp unit-test suite.  It
* includes the test header and calls every tests_* function the section
* translation units define (all flat in djinterp::testing); linking this runner
* together with those sections and the production compress.cpp yields the test
* executable.  Exits non-zero if any test fails.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/compress/compress_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.23
*******************************************************************************/

// std
#include <cstdio>  // std::printf
// djinterp
#include "compress_tests.hpp"  // the suite's tests


namespace
{
    // g_passed, g_failed
    //   variable: the tests that passed and those that failed, so far.
    int g_passed = 0;
    int g_failed = 0;

    /**
     * @brief Runs one test, says whether it passed, and counts it.
     *
     * @param[in] _name  the test's name, as said.
     * @param[in] _test  the test.
     */
    void
    run(
        const char* _name,
        bool (*_test)()
    )
    {
        const bool ok = _test();

        std::printf("  [%s] %s\n",
                    ok ? "PASS" : "FAIL",
                    _name);

        if (ok)
        {
            ++g_passed;
        }
        else
        {
            ++g_failed;
        }

        return;
    }
}

// D_CP_RUN
//   macro: runs the test _fn under its own name; the suite's own letters,
// so suites compiled together never share the macro's name.
#define D_CP_RUN(_fn)  run(#_fn, &::djinterp::testing::_fn)

/*
main
  The runner: every test of the suite in turn, then the count.
*/
int
main()
{
    std::printf("compress.hpp / compress.cpp unit tests\n");

    // - status ---------------------------------------------------------------
    D_CP_RUN(tests_compress_status_messages);
    D_CP_RUN(tests_compress_status_unknown);
    D_CP_RUN(tests_compress_status_enum_values);

    // - traits ---------------------------------------------------------------
    D_CP_RUN(tests_compress_traits_ids);
    D_CP_RUN(tests_compress_traits_names);
    D_CP_RUN(tests_compress_traits_store_always_available);
    D_CP_RUN(tests_compress_traits_runtime_matches_dispatch);
    D_CP_RUN(tests_compress_traits_out_of_range_unavailable);

    // - store ----------------------------------------------------------------
    D_CP_RUN(tests_compress_store_roundtrip);
    D_CP_RUN(tests_compress_store_verbatim);
    D_CP_RUN(tests_compress_store_empty);
    D_CP_RUN(tests_compress_store_embedded_nuls);
    D_CP_RUN(tests_compress_store_all_byte_values);
    D_CP_RUN(tests_compress_store_large);
    D_CP_RUN(tests_compress_store_invalid_argument);
    D_CP_RUN(tests_compress_store_null_zero_ok);

    // - roundtrip ------------------------------------------------------------
    D_CP_RUN(tests_compress_roundtrip_deflate);
    D_CP_RUN(tests_compress_roundtrip_zlib);
    D_CP_RUN(tests_compress_roundtrip_gzip);
    D_CP_RUN(tests_compress_roundtrip_bzip2);
    D_CP_RUN(tests_compress_roundtrip_xz);
    D_CP_RUN(tests_compress_roundtrip_zstd);
    D_CP_RUN(tests_compress_roundtrip_lz4);
    D_CP_RUN(tests_compress_roundtrip_brotli);
    D_CP_RUN(tests_compress_roundtrip_signatures);

    // - api / dispatch -------------------------------------------------------
    D_CP_RUN(tests_compress_api_template_dispatch);
    D_CP_RUN(tests_compress_api_invalid_argument_compress);
    D_CP_RUN(tests_compress_api_invalid_argument_decompress);
    D_CP_RUN(tests_compress_api_out_of_range_invalid);
    D_CP_RUN(tests_compress_api_decompress_garbage);
    D_CP_RUN(tests_compress_api_decompress_garbage_brotli);
    D_CP_RUN(tests_compress_api_bad_level_invalid);
    D_CP_RUN(tests_compress_api_zlib_truncated);

    // - options --------------------------------------------------------------
    D_CP_RUN(tests_compress_options_defaults);
    D_CP_RUN(tests_compress_options_deflate_levels);
    D_CP_RUN(tests_compress_options_bzip2_block_sizes);
    D_CP_RUN(tests_compress_options_xz_levels);
    D_CP_RUN(tests_compress_options_zstd_levels);
    D_CP_RUN(tests_compress_options_brotli_levels);
    D_CP_RUN(tests_compress_options_store_ignores_level);

    // - gzip's header --------------------------------------------------------
    D_CP_RUN(tests_compress_gzip_default_header);
    D_CP_RUN(tests_compress_gzip_header_round_trip);
    D_CP_RUN(tests_compress_gzip_names);
    D_CP_RUN(tests_compress_gzip_os_choices);
    D_CP_RUN(tests_compress_gzip_corrupt);

    // - beside filesys -------------------------------------------------------
    D_CP_RUN(tests_compress_beside_filesys);

    std::printf("passed: %d   failed: %d\n",
                g_passed,
                g_failed);

    return (g_failed == 0) ? 0 : 1;
}

#undef D_CP_RUN
