/*******************************************************************************
* djinterp [meta]                              member_types_tests_extraction.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/member_types_tests_extraction.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.25
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <type_traits>  // std::is_same
// djinterp
#include "member_types_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_extraction_present_yields_extracted
  pick_member_type<true, Extracted, Fallback> yields Extracted.
  Tests the following:
  - with the present flag, ::type is the extracted type
  - it is not the fallback type
  - the same holds for a fundamental extracted type
  - the same holds when extracted and fallback are both class types
*/
bool
tests_extraction_present_yields_extracted()
{
    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<true,
                                               DProbeExtracted,
                                               DProbeFallback>::type,
                    DProbeExtracted>::value));

    D_MT_CHECK(!(std::is_same<
                     internal::pick_member_type<true,
                                                DProbeExtracted,
                                                DProbeFallback>::type,
                     DProbeFallback>::value));

    // fundamental extracted type
    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<true, int, char>::type,
                    int>::value));

    // both class types
    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<true, has_all, has_none>::type,
                    has_all>::value));

    return true;
}

/*
tests_extraction_absent_yields_fallback
  pick_member_type<false, Extracted, Fallback> yields Fallback.
  Tests the following:
  - with the absent flag, ::type is the fallback type
  - it is not the extracted type
  - the fallback may be void (the historical "produce void on absence" shape)
  - the fallback may be a class type
*/
bool
tests_extraction_absent_yields_fallback()
{
    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<false,
                                               DProbeExtracted,
                                               DProbeFallback>::type,
                    DProbeFallback>::value));

    D_MT_CHECK(!(std::is_same<
                     internal::pick_member_type<false,
                                                DProbeExtracted,
                                                DProbeFallback>::type,
                     DProbeExtracted>::value));

    // void fallback
    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<false, int, void>::type,
                    void>::value));

    // class fallback
    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<false, has_all, has_none>::type,
                    has_none>::value));

    return true;
}

/*
tests_extraction_fallback_ignores_extracted
  The false branch ignores the extracted type entirely.
  Tests the following:
  - the fallback is chosen regardless of what the extracted type is
  - swapping the extracted type does not change the false-branch result
  - even an extracted tag the branch never names is ignored
  - the true branch, by contrast, does depend on the extracted type
*/
bool
tests_extraction_fallback_ignores_extracted()
{
    // two different extracted types, same fallback -> same result
    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<false,
                                               DProbeExtracted,
                                               DProbeFallback>::type,
                    internal::pick_member_type<false, int, DProbeFallback>::type>::value));

    D_MT_CHECK((std::is_same<
                    internal::pick_member_type<false,
                                               has_all,
                                               DProbeFallback>::type,
                    DProbeFallback>::value));

    // contrast: the true branch DOES depend on the extracted type
    D_MT_CHECK(!(std::is_same<
                     internal::pick_member_type<true,
                                                DProbeExtracted,
                                                DProbeFallback>::type,
                     internal::pick_member_type<true, int, DProbeFallback>::type>::value));

    return true;
}

/*
tests_extraction_distinct_types_are_distinguished
  With three distinct tags the chosen branch is provable by identity.
  Tests the following:
  - present picks the extracted tag, not the fallback tag
  - absent picks the fallback tag, not the extracted tag
  - the two branch results are different types from one another
  - the present result equals the extracted tag and the absent result equals
    the fallback tag
*/
bool
tests_extraction_distinct_types_are_distinguished()
{
    using present = internal::pick_member_type<true,
                                               DProbeExtracted,
                                               DProbeFallback>::type;
    using absent  = internal::pick_member_type<false,
                                               DProbeExtracted,
                                               DProbeFallback>::type;

    D_MT_CHECK((std::is_same<present, DProbeExtracted>::value));
    D_MT_CHECK((std::is_same<absent, DProbeFallback>::value));

    // the two branches disagree
    D_MT_CHECK(!(std::is_same<present, absent>::value));

    // and neither is the unrelated third tag
    D_MT_CHECK(!(std::is_same<present, DProbePresent>::value));
    D_MT_CHECK(!(std::is_same<absent, DProbePresent>::value));

    return true;
}

NS_END  // testing
NS_END  // djinterp
