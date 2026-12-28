/*******************************************************************************
* djinterp [container]             container_overlay_traits_tests_vocabulary.cpp
*
*   Section 1 - the restriction vocabulary: the scope and kind enums, their
* stable spellings, and scope_of_restriction, which records what each
* restriction inspects.  The load-bearing fact is that only `sorted` is
* sequence-level (and only `keyed` is static); every other restriction is
* bag-level - which is what makes an overlay without sigma order-blind.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_overlay_traits_tests_vocabulary.cpp
* link(s):   TBA
* author(s): unit-test suite                                 created: 2026.10.30
*                                                            revised: 2026.12.27
*******************************************************************************/

// djinterp
#include "container_overlay_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_restriction_scope_name
//   the stable spellings of DRestrictionScope.
bool tests_restriction_scope_name()
{
    bool _ovl_ok = true;

    D_OVL_CHECK( (ovl_cstr_eq(
                      restriction_scope_name(DRestrictionScope::static_scope),
                      "static")) );
    D_OVL_CHECK( (ovl_cstr_eq(
                      restriction_scope_name(DRestrictionScope::bag_level),
                      "bag_level")) );
    D_OVL_CHECK( (ovl_cstr_eq(
                      restriction_scope_name(DRestrictionScope::sequence_level),
                      "sequence_level")) );

    D_OVL_CHECK( (!ovl_cstr_eq(
                       restriction_scope_name(DRestrictionScope::bag_level),
                       "sequence_level")) );

    return _ovl_ok;
}

// tests_restriction_kind_name
//   the stable spellings of DRestrictionKind.
bool tests_restriction_kind_name()
{
    bool _ovl_ok = true;

    D_OVL_CHECK( (ovl_cstr_eq(
                      restriction_kind_name(DRestrictionKind::multiplicity),
                      "multiplicity")) );
    D_OVL_CHECK( (ovl_cstr_eq(restriction_kind_name(DRestrictionKind::capacity),
                              "capacity")) );
    D_OVL_CHECK( (ovl_cstr_eq(restriction_kind_name(DRestrictionKind::domain),
                              "domain")) );
    D_OVL_CHECK( (ovl_cstr_eq(restriction_kind_name(DRestrictionKind::sorted),
                              "sorted")) );
    D_OVL_CHECK( (ovl_cstr_eq(restriction_kind_name(DRestrictionKind::keyed),
                              "keyed")) );

    D_OVL_CHECK( (!ovl_cstr_eq(restriction_kind_name(DRestrictionKind::domain),
                               "capacity")) );

    return _ovl_ok;
}

// tests_scope_of_restriction
//   the scope each restriction kind carries - keyed is static, sorted is
//   sequence-level, and the mu / gamma / delta restrictions are all bag-level.
bool tests_scope_of_restriction()
{
    bool _ovl_ok = true;

    // static: only keyed
    D_OVL_CHECK( (scope_of_restriction(DRestrictionKind::keyed)
                     == DRestrictionScope::static_scope) );

    // sequence-level: only sorted
    D_OVL_CHECK( (scope_of_restriction(DRestrictionKind::sorted)
                     == DRestrictionScope::sequence_level) );

    // bag-level: multiplicity, capacity, domain
    D_OVL_CHECK( (scope_of_restriction(DRestrictionKind::multiplicity)
                     == DRestrictionScope::bag_level) );
    D_OVL_CHECK( (scope_of_restriction(DRestrictionKind::capacity)
                     == DRestrictionScope::bag_level) );
    D_OVL_CHECK( (scope_of_restriction(DRestrictionKind::domain)
                     == DRestrictionScope::bag_level) );

    return _ovl_ok;
}

NS_END  // testing
NS_END  // djinterp
