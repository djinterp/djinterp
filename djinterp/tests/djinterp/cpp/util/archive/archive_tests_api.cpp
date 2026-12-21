/*******************************************************************************
* djinterp [utility]                                       archive_tests_api.cpp
*
*   Tests for the template API's edges: empty-list round-trips.
*
*   Part of the archive.hpp / archive.cpp unit-test suite; the declarations,
* shared helpers, and per-suite check macros live in archive_tests.hpp.
* These functions are flat in djinterp::testing and are called by the
* suite runner.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/archive/archive_tests_api.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./archive_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_try_api_empty_list
  Verifies the non-throwing template API's handling of an empty entry list,
where it must pass a null base with a zero count rather than index an empty
vector.
  Tests the following:
  - try_archive<zip> on an empty list produces a valid (empty) zip that extracts
    to no entries
  - try_archive<tar> on an empty list produces a valid (empty) tar that extracts
    to no entries

*/
bool
tests_try_api_empty_list()
{
    using namespace ::djinterp::formats;

    bool       _ok = true;
    entry_list empty;

    {
        byte_blob blob;
        D_AR_CHECK_STATUS(try_archive<zip>(empty,
                                           blob),
                          status_ok);
        D_AR_CHECK(::djinterp::test::looks_like_zip(blob));

        entry_list out;
        D_AR_CHECK_STATUS(try_extract<zip>(blob,
                                           out),
                          status_ok);
        D_AR_CHECK(out.empty());
    }
    {
        byte_blob blob;
        D_AR_CHECK_STATUS(try_archive<tar>(empty,
                                           blob),
                          status_ok);

        entry_list out;
        D_AR_CHECK_STATUS(try_extract<tar>(blob,
                                           out),
                          status_ok);
        D_AR_CHECK(out.empty());
    }

    return _ok;
}

NS_END  // testing
NS_END  // djinterp
