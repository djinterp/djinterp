/*******************************************************************************
* djinterp [meta]                                     lifetime_tests_derived.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/lifetime_tests_derived.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <string>       // std::string
#include <type_traits>  // std::is_base_of, std::true_type, std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "lifetime_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_derived_is_constexpr_lifetime
  is_constexpr_lifetime is true for constexpr-capable types.
  Tests the following:
  - a literal type (both) is constexpr-capable
  - an opt-in compile_time type is
  - an opt-in both type is
  - a runtime-only type and an opt-in none type are NOT
*/
bool
tests_derived_is_constexpr_lifetime()
{
    D_LT_CHECK(is_constexpr_lifetime<int>::value);            // both -> yes
    D_LT_CHECK(is_constexpr_lifetime<DLiteralNoopt>::value);  // both -> yes
    // compile_time -> yes
    D_LT_CHECK(is_constexpr_lifetime<opt_ct>::value);
    D_LT_CHECK(is_constexpr_lifetime<opt_both>::value);       // both -> yes

    D_LT_CHECK(!is_constexpr_lifetime<nonliteral>::value);    // runtime -> no
    D_LT_CHECK(!is_constexpr_lifetime<opt_rt>::value);        // runtime -> no
    D_LT_CHECK(!is_constexpr_lifetime<opt_none>::value);      // none -> no

    return true;
}

/*
tests_derived_is_runtime_only_lifetime
  is_runtime_only_lifetime is true exactly for runtime-only types.
  Tests the following:
  - a non-literal type is runtime-only
  - an opt-in runtime type is runtime-only
  - a literal type (both) is NOT runtime-only
  - an opt-in compile_time and an opt-in none type are NOT runtime-only
*/
bool
tests_derived_is_runtime_only_lifetime()
{
    D_LT_CHECK(is_runtime_only_lifetime<nonliteral>::value);
    D_LT_CHECK(is_runtime_only_lifetime<std::string>::value);
    D_LT_CHECK(is_runtime_only_lifetime<opt_rt>::value);

    D_LT_CHECK(!is_runtime_only_lifetime<int>::value);        // both
    D_LT_CHECK(!is_runtime_only_lifetime<opt_ct>::value);     // compile_time
    D_LT_CHECK(!is_runtime_only_lifetime<opt_both>::value);   // both
    D_LT_CHECK(!is_runtime_only_lifetime<opt_none>::value);   // none

    return true;
}

/*
tests_derived_is_dual_lifetime
  is_dual_lifetime is true exactly for both-stage types.
  Tests the following:
  - a literal type is dual
  - an opt-in both type is dual
  - a compile-time-only and a runtime-only type are NOT dual
  - an opt-in none type is NOT dual
*/
bool
tests_derived_is_dual_lifetime()
{
    D_LT_CHECK(is_dual_lifetime<int>::value);
    D_LT_CHECK(is_dual_lifetime<DLiteralNoopt>::value);
    D_LT_CHECK(is_dual_lifetime<opt_both>::value);

    D_LT_CHECK(!is_dual_lifetime<opt_ct>::value);     // compile_time only
    D_LT_CHECK(!is_dual_lifetime<opt_rt>::value);     // runtime only
    D_LT_CHECK(!is_dual_lifetime<nonliteral>::value); // runtime only
    D_LT_CHECK(!is_dual_lifetime<opt_none>::value);   // none

    return true;
}

/*
tests_derived_predicates_agree_with_classifier
  Each derived predicate equals the matching projection of lifetime_of.
  Tests the following:
  - is_constexpr_lifetime equals is_compile_time(lifetime_of::value)
  - is_runtime_only_lifetime equals is_runtime_only(lifetime_of::value)
  - is_dual_lifetime equals is_both(lifetime_of::value)
  - the agreements hold across the whole fixture battery
*/
bool
tests_derived_predicates_agree_with_classifier()
{
    // D_LT_AGREE
    //   macro: the three derived predicates agree with the classifier on T.
    #define D_LT_AGREE(T)                                                      \
        D_LT_CHECK(is_constexpr_lifetime<T>::value ==                          \
                   is_compile_time(lifetime_of<T>::value));                    \
        D_LT_CHECK(is_runtime_only_lifetime<T>::value ==                       \
                   is_runtime_only(lifetime_of<T>::value));                    \
        D_LT_CHECK(is_dual_lifetime<T>::value ==                               \
                   is_both(lifetime_of<T>::value))

    D_LT_AGREE(int);
    D_LT_AGREE(DLiteralNoopt);
    D_LT_AGREE(nonliteral);
    D_LT_AGREE(std::string);
    D_LT_AGREE(opt_ct);
    D_LT_AGREE(opt_rt);
    D_LT_AGREE(opt_both);
    D_LT_AGREE(opt_none);

    #undef D_LT_AGREE

    return true;
}

/*
tests_derived_trait_shape_and_companions
  The derived traits are proper boolean traits with _v companions.
  Tests the following:
  - each derives from std::integral_constant<bool, ...>
  - value_type is bool
  - the _v companions equal ::value (C++14+)
  - the companions are constant expressions (C++14+)
*/
bool
tests_derived_trait_shape_and_companions()
{
    // integral_constant lineage / value_type
    D_LT_CHECK(std::is_base_of<std::true_type,
                               is_constexpr_lifetime<int> >::value);
    D_LT_CHECK(std::is_base_of<std::true_type, is_dual_lifetime<int> >::value);
    D_LT_CHECK(std::is_base_of<std::true_type,
                               is_runtime_only_lifetime<nonliteral> >::value);
    D_LT_CHECK((std::is_same<is_constexpr_lifetime<int>::value_type,
                             bool>::value));

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_LT_CHECK(is_constexpr_lifetime_v<int> ==
               is_constexpr_lifetime<int>::value);
    D_LT_CHECK(is_runtime_only_lifetime_v<nonliteral> ==
               is_runtime_only_lifetime<nonliteral>::value);
    D_LT_CHECK(is_dual_lifetime_v<int> == is_dual_lifetime<int>::value);

    D_STATIC_ASSERT(is_constexpr_lifetime_v<int>,
                    "companion constexpr");
    D_STATIC_ASSERT(is_dual_lifetime_v<int>,
                    "companion constexpr");
    D_STATIC_ASSERT(is_runtime_only_lifetime_v<nonliteral>,
                    "companion constexpr");
#endif

    return true;
}

NS_END  // testing
NS_END  // djinterp
