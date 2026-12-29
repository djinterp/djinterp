/*******************************************************************************
* djinterp [functional]                          extractor_tests_combinators.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/extractor_tests_combinators.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <tuple>  // std::tuple, std::get
// djinterp
#include "extractor_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
test_combinators_then_extract
  Verifies then_extract composes two extractors: outer applied to inner's
  result.
  Tests the following:
  - then_extract(get_age, times_two) yields 2 * age
*/
bool
test_combinators_then_extract()
{
    DPerson p = { 1, 21, 10 };
    D_INTERNAL_EXT_CHECK(djinterp::then_extract(get_age(),
                                                times_two())(p) == 42);

    return true;
}

/*
test_combinators_fanout2
  Verifies binary fanout applies two extractors to one source and tuples the
  results.
  Tests the following:
  - fanout(get_age, get_dept) yields (age, dept) in order
*/
bool
test_combinators_fanout2()
{
    DPerson p = { 1, 30, 10 };
    std::tuple<int, int> t = djinterp::fanout(get_age(),
                                              get_dept())(p);

    D_INTERNAL_EXT_CHECK(std::get<0>(t) == 30);
    D_INTERNAL_EXT_CHECK(std::get<1>(t) == 10);

    return true;
}

/*
test_combinators_fanout3
  Verifies ternary fanout tuples three extracted features.
  Tests the following:
  - fanout(get_id, get_age, get_dept) yields (id, age, dept) in order
*/
bool
test_combinators_fanout3()
{
    DPerson p = { 7, 30, 10 };
    std::tuple<int, int, int> t =
        djinterp::fanout(get_id(),
                         get_age(),
                         get_dept())(p);

    D_INTERNAL_EXT_CHECK(std::get<0>(t) == 7);
    D_INTERNAL_EXT_CHECK(std::get<1>(t) == 30);
    D_INTERNAL_EXT_CHECK(std::get<2>(t) == 10);

    return true;
}

/*
test_combinators_mapped
  Verifies mapped post-transforms an extractor's output. Operationally the
  same as then_extract; the test confirms the mapped factory wiring.
  Tests the following:
  - mapped(get_age, times_two) yields 2 * age
*/
bool
test_combinators_mapped()
{
    DPerson p = { 1, 16, 10 };
    D_INTERNAL_EXT_CHECK(djinterp::mapped(get_age(),
                                          times_two())(p) == 32);

    return true;
}

/*
test_combinators_filtered_pass
  Verifies filtered gates on the EXTRACTED value and yields just(value) when
  the predicate passes.
  Tests the following:
  - filtered(get_age, is_adult) on an adult yields a present maybe holding
    the age
*/
bool
test_combinators_filtered_pass()
{
    DPerson adult = { 1, 30, 10 };
    DMaybe<int> m = djinterp::filtered(get_age(),
                                       is_adult())(adult);

    D_INTERNAL_EXT_CHECK(m.has_value());
    D_INTERNAL_EXT_CHECK(m.value() == 30);

    return true;
}

/*
test_combinators_filtered_fail
  Verifies filtered yields nothing when the value-side predicate fails.
  Tests the following:
  - filtered(get_age, is_adult) on a minor yields an empty maybe
*/
bool
test_combinators_filtered_fail()
{
    DPerson minor = { 2, 15, 20 };
    DMaybe<int> m = djinterp::filtered(get_age(),
                                       is_adult())(minor);

    D_INTERNAL_EXT_CHECK(m.is_nothing());
    D_INTERNAL_EXT_CHECK(m.value_or(-1) == -1);

    return true;
}

/*
test_combinators_guarded
  Verifies guarded gates on the SOURCE before extraction: just(extract) when
  the guard passes, nothing otherwise.
  Tests the following:
  - guarded(get_age, dept_nonzero) yields the age when dept != 0
  - it yields nothing when dept == 0 (guard fails on the source)
*/
bool
test_combinators_guarded()
{
    DPerson ok  = { 1, 30, 10 };   // dept != 0 -> guard passes
    DPerson bad = { 2, 40,  0 };   // dept == 0 -> guard fails

    DMaybe<int> m_ok = djinterp::guarded(get_age(),
                                         dept_nonzero())(ok);
    D_INTERNAL_EXT_CHECK(m_ok.has_value());
    D_INTERNAL_EXT_CHECK(m_ok.value() == 30);

    DMaybe<int> m_bad = djinterp::guarded(get_age(),
                                          dept_nonzero())(bad);
    D_INTERNAL_EXT_CHECK(m_bad.is_nothing());

    return true;
}

/*
test_combinators_defaulted_present
  Verifies defaulted passes the inner maybe's value through when present.
  Tests the following:
  - defaulted(filtered(get_age, is_adult), -1) on an adult yields the age
*/
bool
test_combinators_defaulted_present()
{
    DPerson adult = { 1, 30, 10 };
    int v = djinterp::defaulted(djinterp::filtered(get_age(),
                                                   is_adult()),
                                -1)(adult);

    D_INTERNAL_EXT_CHECK(v == 30);

    return true;
}

/*
test_combinators_defaulted_absent
  Verifies defaulted substitutes the stored default when the inner maybe is
  nothing, lifting a partial extractor back to a total one.
  Tests the following:
  - defaulted(filtered(get_age, is_adult), -1) on a minor yields -1
*/
bool
test_combinators_defaulted_absent()
{
    DPerson minor = { 2, 15, 20 };
    int v = djinterp::defaulted(djinterp::filtered(get_age(),
                                                   is_adult()),
                                -1)(minor);

    D_INTERNAL_EXT_CHECK(v == -1);

    return true;
}

/*
test_combinators_try_extract_success
  Verifies try_extract wraps a non-throwing extraction as just(value).
  Tests the following:
  - try_extract(checked_age) on a valid person yields the age
*/
bool
test_combinators_try_extract_success()
{
    DPerson p = { 1, 30, 10 };
    DMaybe<int> m = djinterp::try_extract(checked_age())(p);

    D_INTERNAL_EXT_CHECK(m.has_value());
    D_INTERNAL_EXT_CHECK(m.value() == 30);

    return true;
}

/*
test_combinators_try_extract_throws
  Verifies try_extract captures an exception as nothing.
  Tests the following:
  - try_extract(checked_age) on a person that triggers a throw yields an
    empty maybe rather than propagating the exception
*/
bool
test_combinators_try_extract_throws()
{
    DPerson bad = { 1, -5, 10 };   // negative age -> checked_age throws
    DMaybe<int> m = djinterp::try_extract(checked_age())(bad);

    D_INTERNAL_EXT_CHECK(m.is_nothing());

    return true;
}

/*
run_combinators_tests
  Aggregates every combinator-section test.
  Tests the following:
  - all then_extract / fanout / mapped / filtered / guarded / defaulted /
    try_extract tests pass
*/
bool
run_combinators_tests()
{
    return ( (test_combinators_then_extract())         &&
             (test_combinators_fanout2())              &&
             (test_combinators_fanout3())              &&
             (test_combinators_mapped())               &&
             (test_combinators_filtered_pass())        &&
             (test_combinators_filtered_fail())        &&
             (test_combinators_guarded())              &&
             (test_combinators_defaulted_present())    &&
             (test_combinators_defaulted_absent())     &&
             (test_combinators_try_extract_success())  &&
             (test_combinators_try_extract_throws()) );
}

NS_END  // testing
NS_END  // djinterp
