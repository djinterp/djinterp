/*******************************************************************************
* djinterp [test]                                  test_runner_tests_helpers.cpp
*
*   Section I - the internal reporter helpers.  These are pure functions in
* djinterp::test::internal, so they are called directly: the raw-status map
* (every code plus the out-of-range default), the fixed-width status token, the
* show policy (all / failures_only / failures_and_skipped / summary_only /
* silent), the substitute-every-occurrence helper (including its empty-key guard
* and its advance-past-the-replacement behaviour), and the comma-separated tag
* splitter (trimming, dropped empties, edge cases).
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_runner_tests_helpers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "test_runner_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_helper_status_of
//   runner_status_of_helper maps each raw status code, defaulting an
// out-of-range code to pending.
bool tests_helper_status_of()
{
    bool ok = true;
    typedef dt::DBasicTest bt;

    ok = D_TR_CHECK(dt::internal::runner_status_of_helper(bt::status_passed)
                    == dt::DTestStatus::passed)  && ok;
    ok = D_TR_CHECK(dt::internal::runner_status_of_helper(bt::status_failed)
                    == dt::DTestStatus::failed)  && ok;
    ok = D_TR_CHECK(dt::internal::runner_status_of_helper(bt::status_skipped)
                    == dt::DTestStatus::skipped) && ok;
    ok = D_TR_CHECK(dt::internal::runner_status_of_helper(bt::status_pending)
                    == dt::DTestStatus::pending) && ok;
    ok = D_TR_CHECK(dt::internal::runner_status_of_helper(bt::status_error)
                    == dt::DTestStatus::error) && ok;
    ok = D_TR_CHECK(dt::internal::runner_status_of_helper(
                        static_cast<bt::status_type>(99))
                        == dt::DTestStatus::pending) && ok;

    return ok;
}

// tests_helper_status_str
//   each status has its fixed-width display token.
bool tests_helper_status_str()
{
    bool ok = true;

    ok = D_TR_CHECK(std::string(dt::internal::runner_status_str_helper(
        dt::DTestStatus::passed))  == "PASS") && ok;
    ok = D_TR_CHECK(std::string(dt::internal::runner_status_str_helper(
        dt::DTestStatus::failed))  == "FAIL") && ok;
    ok = D_TR_CHECK(std::string(dt::internal::runner_status_str_helper(
        dt::DTestStatus::skipped)) == "SKIP") && ok;
    ok = D_TR_CHECK(std::string(dt::internal::runner_status_str_helper(
        dt::DTestStatus::pending)) == "PEND") && ok;
    ok = D_TR_CHECK(std::string(dt::internal::runner_status_str_helper(
        dt::DTestStatus::error)) == "ERR ") && ok;

    return ok;
}

// tests_helper_shown_all
//   the all policy shows every status.
bool tests_helper_shown_all()
{
    bool ok = true;
    const dt::DTestShow a = dt::DTestShow::all;

    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(a, dt::DTestStatus::passed))  && ok;
    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(a, dt::DTestStatus::failed))  && ok;
    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(a, dt::DTestStatus::skipped)) && ok;
    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(a, dt::DTestStatus::pending)) && ok;
    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(a, dt::DTestStatus::error)) && ok;

    return ok;
}

// tests_helper_shown_failures_only
//   failures_only shows only failed and error.
bool tests_helper_shown_failures_only()
{
    bool ok = true;
    const dt::DTestShow f = dt::DTestShow::failures_only;

    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(f, dt::DTestStatus::failed))  && ok;
    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(f, dt::DTestStatus::error))   && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(f, dt::DTestStatus::passed))  && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(f, dt::DTestStatus::skipped)) && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(f, dt::DTestStatus::pending)) && ok;

    return ok;
}

// tests_helper_shown_failures_and_skipped
//   failures_and_skipped adds skipped to the failing set.
bool tests_helper_shown_failures_and_skipped()
{
    bool ok = true;
    const dt::DTestShow f = dt::DTestShow::failures_and_skipped;

    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(f, dt::DTestStatus::failed))  && ok;
    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(f, dt::DTestStatus::error))   && ok;
    ok = D_TR_CHECK(
        dt::internal::runner_shown_helper(f, dt::DTestStatus::skipped)) && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(f, dt::DTestStatus::passed))  && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(f, dt::DTestStatus::pending)) && ok;

    return ok;
}

// tests_helper_shown_summary_and_silent
//   summary_only and silent show nothing.
bool tests_helper_shown_summary_and_silent()
{
    bool ok = true;
    const dt::DTestShow su = dt::DTestShow::summary_only;
    const dt::DTestShow si = dt::DTestShow::silent;

    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(su, dt::DTestStatus::failed))  && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(su, dt::DTestStatus::passed))  && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(si, dt::DTestStatus::failed))  && ok;
    ok = D_TR_CHECK(
        !dt::internal::runner_shown_helper(si, dt::DTestStatus::error)) && ok;

    return ok;
}

// tests_helper_subst
//   substitution replaces every occurrence, guards an empty key, advances past
// the replacement (no infinite loop when the value contains the key), and can
// delete (empty value).
bool tests_helper_subst()
{
    bool ok = true;

    std::string t1 = "hello {x} world {x}";
    dt::internal::runner_subst_helper(t1, "{x}", "Y");
    ok = D_TR_CHECK(t1 == "hello Y world Y") && ok;   // every occurrence

    std::string t2 = "abc";
    dt::internal::runner_subst_helper(t2, "{z}", "Q");
    ok = D_TR_CHECK(t2 == "abc") && ok;               // absent key -> unchanged

    std::string t3 = "abc";
    dt::internal::runner_subst_helper(t3, "", "Q");
    ok = D_TR_CHECK(t3 == "abc") && ok;               // empty key -> no-op

    std::string t4 = "{k}";
    dt::internal::runner_subst_helper(t4, "{k}", "{k}{k}");
    ok = D_TR_CHECK(t4 == "{k}{k}") && ok;  // advances past the insertion

    std::string t5 = "a{d}b{d}c";
    dt::internal::runner_subst_helper(t5, "{d}", "");
    ok = D_TR_CHECK(t5 == "abc") && ok;              // empty value deletes

    return ok;
}

// tests_helper_split_tags
//   tag splitting trims surrounding spaces, drops empty fields, and handles the
// empty string and a trailing comma.
bool tests_helper_split_tags()
{
    bool ok = true;

    std::vector<std::string> a = dt::internal::runner_split_tags_helper(
        "x,y,z");
    ok = D_TR_CHECK(a.size() == 3 && a[0] == "x" && a[1] == "y" && a[2] == "z")
         && ok;

    std::vector<std::string> b = dt::internal::runner_split_tags_helper(
        "  a , b ,c  ");
    ok = D_TR_CHECK(b.size() == 3 && b[0] == "a" && b[1] == "b" && b[2] == "c")
         && ok;

    std::vector<std::string> c = dt::internal::runner_split_tags_helper("");
    ok = D_TR_CHECK(c.empty()) && ok;

    std::vector<std::string> d = dt::internal::runner_split_tags_helper(
        "a,,b, ,c");
    ok = D_TR_CHECK(d.size() == 3 && d[0] == "a" && d[1] == "b" && d[2] == "c")
         && ok;

    std::vector<std::string> e = dt::internal::runner_split_tags_helper(
        "solo,");
    ok = D_TR_CHECK(e.size() == 1 && e[0] == "solo") && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
