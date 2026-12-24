/*******************************************************************************
* djinterp [functional]                             extractor_tests_pipeline.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/extractor_tests_pipeline.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp
#include "extractor_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
test_pipeline_then_extract_adapter
  Verifies `inner | then_extract(outer)` composes via the pipeline operator.
  Tests the following:
  - get_age | then_extract(times_two) yields 2 * age
*/
bool test_pipeline_then_extract_adapter()
{
    DPerson p = { 1, 21, 10 };
    int v = ( djinterp::from_function(get_age())
              | djinterp::then_extract(times_two()) )(p);

    D_INTERNAL_EXT_CHECK(v == 42);

    return true;
}

/*
test_pipeline_mapped_adapter
  Verifies `e | mapped(fn)` post-transforms via the pipeline operator.
  Tests the following:
  - from_member(&person::age) | mapped(times_two) yields 2 * age
*/
bool test_pipeline_mapped_adapter()
{
    DPerson p = { 1, 16, 10 };
    int v = ( djinterp::from_member(&DPerson::m_age)
              | djinterp::mapped(times_two()) )(p);

    D_INTERNAL_EXT_CHECK(v == 32);

    return true;
}

/*
test_pipeline_filtered_adapter
  Verifies `e | filtered(p)` gates via the pipeline operator and yields
  maybe<T>.
  Tests the following:
  - on an adult, the piped filter yields a present maybe holding the age
  - on a minor, it yields nothing
*/
bool test_pipeline_filtered_adapter()
{
    DPerson adult = { 1, 30, 10 };
    DPerson minor = { 2, 15, 20 };

    DMaybe<int> m_ok = ( djinterp::from_member(&DPerson::m_age)
                        | djinterp::filtered(is_adult()) )(adult);
    D_INTERNAL_EXT_CHECK(m_ok.has_value());
    D_INTERNAL_EXT_CHECK(m_ok.value() == 30);

    DMaybe<int> m_no = ( djinterp::from_member(&DPerson::m_age)
                        | djinterp::filtered(is_adult()) )(minor);
    D_INTERNAL_EXT_CHECK(m_no.is_nothing());

    return true;
}

/*
test_pipeline_chained
  Verifies a multi-stage pipeline mixing mapped then filtered. Stage order
  must be respected: map the age first, then gate the mapped value.
  Tests the following:
  - age | mapped(times_two) | filtered(is_adult): a minor aged 15 maps to 30,
    which then PASSES the adult gate (30 >= 18) -> present maybe holding 30
*/
bool test_pipeline_chained()
{
    DPerson minor = { 2, 15, 20 };

    DMaybe<int> m = ( djinterp::from_member(&DPerson::m_age)
                     | djinterp::mapped(times_two())
                     | djinterp::filtered(is_adult()) )(minor);

    D_INTERNAL_EXT_CHECK(m.has_value());
    D_INTERNAL_EXT_CHECK(m.value() == 30);

    return true;
}

/*
test_pipeline_equivalence
  Confirms the pipeline forms are equivalent to the direct factory calls.
  Tests the following:
  - e | then_extract(f) equals then_extract(e, f)
  - e | mapped(f) equals mapped(e, f)
*/
bool test_pipeline_equivalence()
{
    DPerson p = { 1, 21, 10 };

    int piped_then = ( djinterp::from_function(get_age())
                       | djinterp::then_extract(times_two()) )(p);
    int direct_then =
        djinterp::then_extract(djinterp::from_function(get_age()),
                                 times_two())(p);
    D_INTERNAL_EXT_CHECK(piped_then == direct_then);

    int piped_map = ( djinterp::from_member(&DPerson::m_age)
                      | djinterp::mapped(times_two()) )(p);
    int direct_map =
        djinterp::mapped(djinterp::from_member(&DPerson::m_age),
                           times_two())(p);
    D_INTERNAL_EXT_CHECK(piped_map == direct_map);

    return true;
}

/*
run_pipeline_tests
  Aggregates every pipeline-section test.
  Tests the following:
  - all operator| (then_extract / mapped / filtered) tests pass, including a
    chained pipeline and equivalence with the direct factory forms
*/
bool run_pipeline_tests()
{
    return ( test_pipeline_then_extract_adapter()  &&
             test_pipeline_mapped_adapter()        &&
             test_pipeline_filtered_adapter()      &&
             test_pipeline_chained()               &&
             test_pipeline_equivalence() );
}

NS_END  // testing
NS_END  // djinterp
