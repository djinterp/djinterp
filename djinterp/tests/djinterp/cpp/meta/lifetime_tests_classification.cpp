/*******************************************************************************
* djinterp [meta]                              lifetime_tests_classification.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/lifetime_tests_classification.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "lifetime_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_classification_opt_in_takes_priority
  lifetime_of returns the opt-in value for opt-in types.
  Tests the following:
  - opt_ct classifies as compile_time
  - opt_rt classifies as runtime
  - opt_both classifies as both
  - opt_none classifies as none
*/
bool
tests_classification_opt_in_takes_priority()
{
    D_LT_CHECK(lifetime_of<opt_ct>::value == DLifetime::compile_time);
    D_LT_CHECK(lifetime_of<opt_rt>::value == DLifetime::runtime);
    D_LT_CHECK(lifetime_of<opt_both>::value == DLifetime::both);
    D_LT_CHECK(lifetime_of<opt_none>::value == DLifetime::none);

    return true;
}

/*
tests_classification_opt_in_overrides_literal
  The decisive priority case: opt-in beats the literal-type default.
  Tests the following:
  - opt_rt IS structurally a literal type (confirmed via is_literal_type)
  - yet lifetime_of<opt_rt> is runtime, NOT both - the opt-in overrides
  - opt_none is likewise structurally literal but classifies as none
  - a literal type WITHOUT opt-in, by contrast, does classify as both
*/
bool
tests_classification_opt_in_overrides_literal()
{
    // opt_rt is structurally literal ...
    D_LT_CHECK(is_literal_type<opt_rt>::value);
    // ... but the opt-in wins: runtime, not both
    D_LT_CHECK(lifetime_of<opt_rt>::value == DLifetime::runtime);
    D_LT_CHECK(lifetime_of<opt_rt>::value != DLifetime::both);

    // opt_none is structurally literal but classifies as none
    D_LT_CHECK(is_literal_type<opt_none>::value);
    D_LT_CHECK(lifetime_of<opt_none>::value == DLifetime::none);

    // contrast: a literal type with no opt-in is both
    D_LT_CHECK(lifetime_of<DLiteralNoopt>::value == DLifetime::both);

    D_STATIC_ASSERT(lifetime_of<opt_rt>::value == DLifetime::runtime,
                    "opt-in overrides literal at compile time");

    return true;
}

/*
tests_classification_literal_without_opt_in_is_both
  A literal type with no opt-in classifies as both.
  Tests the following:
  - the DLiteralNoopt fixture is both
  - a scalar (int) is both
  - a trivial local struct is both
  - std::array-like triviality classifies as both (a plain aggregate here)
*/
bool
tests_classification_literal_without_opt_in_is_both()
{
    D_LT_CHECK(lifetime_of<DLiteralNoopt>::value == DLifetime::both);
    D_LT_CHECK(lifetime_of<int>::value == DLifetime::both);
    D_LT_CHECK(lifetime_of<double>::value == DLifetime::both);

    struct trivial_local
    {
        int m_a;
        char m_b;
    };

    D_LT_CHECK(lifetime_of<trivial_local>::value == DLifetime::both);

    return true;
}

/*
tests_classification_nonliteral_falls_back_to_runtime
  A non-literal type with no opt-in classifies as runtime.
  Tests the following:
  - the nonliteral fixture is runtime
  - std::string is runtime
  - a class holding a std::string is runtime
  - void (not a literal, no opt-in) is runtime
*/
bool
tests_classification_nonliteral_falls_back_to_runtime()
{
    D_LT_CHECK(lifetime_of<nonliteral>::value == DLifetime::runtime);
    D_LT_CHECK(lifetime_of<std::string>::value == DLifetime::runtime);

    struct holds_string
    {
        std::string m_s;
    };

    D_LT_CHECK(lifetime_of<holds_string>::value == DLifetime::runtime);

    D_LT_CHECK(lifetime_of<void>::value == DLifetime::runtime);

    return true;
}

/*
tests_classification_carrier_type
  lifetime_of<T>::type and lifetime_of_t<T> are the carrier for the value.
  Tests the following:
  - lifetime_of<int>::type is DBothLifetime
  - lifetime_of<opt_rt>::type is DRuntimeLifetime
  - lifetime_of_t agrees with ::type
  - the carrier's ::value equals the classified lifetime
*/
bool
tests_classification_carrier_type()
{
    D_LT_CHECK((std::is_same<lifetime_of<int>::type, DBothLifetime>::value));
    D_LT_CHECK((std::is_same<lifetime_of<opt_rt>::type,
                             DRuntimeLifetime>::value));
    D_LT_CHECK((std::is_same<lifetime_of<opt_ct>::type,
                             DCompileTimeLifetime>::value));
    D_LT_CHECK((std::is_same<lifetime_of<opt_none>::type,
                             DNoneLifetime>::value));

    // lifetime_of_t agrees with ::type
    D_LT_CHECK((std::is_same<lifetime_of_t<int>,
                             lifetime_of<int>::type>::value));

    // the carrier's value equals the classified lifetime
    D_LT_CHECK(lifetime_of<int>::type::value == lifetime_of<int>::value);
    D_LT_CHECK(lifetime_of<opt_rt>::type::value == DLifetime::runtime);

    return true;
}

/*
tests_classification_strips_cv_ref
  lifetime_of strips cv-ref.
  Tests the following:
  - lifetime_of<const opt_ct&> agrees with lifetime_of<opt_ct>
  - lifetime_of<const int&> is both
  - lifetime_of<const std::string&> is runtime
  - rvalue-reference and volatile spellings agree with the unqualified form
*/
bool
tests_classification_strips_cv_ref()
{
    D_LT_CHECK(lifetime_of<const opt_ct&>::value == lifetime_of<opt_ct>::value);
    D_LT_CHECK(lifetime_of<const opt_ct&>::value == DLifetime::compile_time);

    D_LT_CHECK(lifetime_of<const int&>::value == DLifetime::both);
    D_LT_CHECK(lifetime_of<const std::string&>::value == DLifetime::runtime);

    D_LT_CHECK(lifetime_of<opt_rt&&>::value == DLifetime::runtime);
    D_LT_CHECK(lifetime_of<volatile int>::value == DLifetime::both);

    return true;
}

/*
tests_classification_value_companion
  lifetime_of_v tracks the classifier (C++14+).
  Tests the following:
  - the companion equals ::value for an opt-in type
  - and for a literal type
  - and for a non-literal type
  - it is usable in a constant expression
*/
bool
tests_classification_value_companion()
{
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_LT_CHECK(lifetime_of_v<opt_rt> == lifetime_of<opt_rt>::value);
    D_LT_CHECK(lifetime_of_v<int> == lifetime_of<int>::value);
    D_LT_CHECK(lifetime_of_v<std::string> == lifetime_of<std::string>::value);

    D_STATIC_ASSERT(lifetime_of_v<int> == DLifetime::both,
                    "companion is constexpr");
    D_STATIC_ASSERT(lifetime_of_v<opt_rt> == DLifetime::runtime,
                    "override is constexpr");
#else
    D_LT_CHECK(lifetime_of<int>::value == DLifetime::both);
#endif

    return true;
}

NS_END  // testing
NS_END  // djinterp
