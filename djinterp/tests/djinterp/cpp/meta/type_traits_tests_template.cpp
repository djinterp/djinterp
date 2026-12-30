/*******************************************************************************
* djinterp [meta]                                 type_traits_tests_template.cpp
*
*   Unit tests for the template-detection traits in Section 3 of
* type_traits.hpp:
*     - is_template,                  _v
*     - is_template_with_args,        _v
*     - is_template_parameter_base_of, _v
*
*   Semantics:
*
*   is_template<T>
*     True iff T is a specialization of some template-of-typenames with
*     ZERO arguments (i.e., T == X<>).  The partial specialization that
*     fires is `is_template<_Type<>>`, so only the empty form matches.
*     Note: `is_template<std::tuple<int>>::value` is FALSE - the partial
*     spec doesn't fire because the template-instantiation has args.
*
*   is_template_with_args<T>
*     True iff T is a specialization of some template-of-typenames with
*     one or more arguments, as the header documents. So
*     `std::tuple<int, char>` matches and `std::tuple<>` does not: the two
*     traits partition the specializations. (The trait used to accept the
*     empty form as well, and this suite pinned that.)
*
*   is_template_parameter_base_of<T>
*     True iff T has a nested `value_type` AND is_base_of<value_type, T>.
*     The probe is `typename _Type::value_type, enable_if<is_base_of<vt, T>>`.
*     A class deriving from itself via its own value_type (CRTP-style)
*     fires the trait.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/type_traits_tests_template.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <tuple>    // std::tuple
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./type_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{

// base_class_t / derived_with_base_value_type
//   Subjects for is_template_parameter_base_of: derived_with_base_value_type
// has a `value_type = base_class_t` typedef and derives from
// base_class_t.  The base IS a base of the derived, and the derived's
// value_type IS the base.
struct base_class_t
{
    int m_b;
};

struct derived_with_base_value_type : base_class_t
{
    using value_type = base_class_t;
};

// class_with_unrelated_value_type
//   Has a `value_type` typedef but the type is NOT a base of the class.
// Negative case: probe expression is well-formed (value_type exists)
// but enable_if<is_base_of<...>> fails.
struct class_with_unrelated_value_type
{
    using value_type = int;  // int is not a base of any class type
};

}  // namespace


//==============================================================================
// 1.  is_template  (compile-time)
//==============================================================================
//   Only the EMPTY template instantiation matches.

// positive case: empty tuple
D_STATIC_ASSERT(
    is_template<std::tuple<>>::value == true,
    "is_template<std::tuple<>> -> true (empty template instantiation)");

// negative case: non-empty tuple
D_STATIC_ASSERT(is_template<std::tuple<int>>::value == false,
                "is_template<std::tuple<int>> -> false (has args)");
D_STATIC_ASSERT((is_template<std::tuple<int, char>>::value == false),
                "is_template<std::tuple<int, char>> -> false (has args)");

// negative case: non-template type
D_STATIC_ASSERT(is_template<int>::value == false,
                "is_template<int> -> false (not a template)");
D_STATIC_ASSERT(is_template<void>::value == false,
                "is_template<void> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(is_template_v<std::tuple<>>   == true,
                    "is_template_v: empty tuple -> true");
    D_STATIC_ASSERT(is_template_v<std::tuple<int>> == false,
                    "is_template_v: non-empty tuple -> false");
    D_STATIC_ASSERT(is_template_v<int>             == false,
                    "is_template_v: int -> false");
#endif


//==============================================================================
// 2.  is_template_with_args  (compile-time)
//==============================================================================
//   Matches a specialization of a template-of-typenames with one or more
// arguments; the empty form is is_template's.

// positive cases
D_STATIC_ASSERT(is_template_with_args<std::tuple<int>>::value == true,
                "is_template_with_args<std::tuple<int>> -> true");
D_STATIC_ASSERT(
    (is_template_with_args<std::tuple<int, char, float>>::value == true),
    "is_template_with_args<std::tuple<3 args>> -> true");
D_STATIC_ASSERT(is_template_with_args<std::tuple<>>::value == false,
                "is_template_with_args<std::tuple<>> -> false (no arguments)");
D_STATIC_ASSERT(is_template_with_args<std::vector<int>>::value == true,
                "is_template_with_args<std::vector<int>> -> true");
D_STATIC_ASSERT((is_template_with_args<std::pair<int, double>>::value == true),
                "is_template_with_args<std::pair<int, double>> -> true");

// negative cases - not class templates of typenames
D_STATIC_ASSERT(is_template_with_args<int>::value == false,
                "is_template_with_args<int> -> false");
D_STATIC_ASSERT(is_template_with_args<void>::value == false,
                "is_template_with_args<void> -> false");
D_STATIC_ASSERT(is_template_with_args<int*>::value == false,
                "is_template_with_args<int*> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(is_template_with_args_v<std::tuple<int>> == true,
                    "is_template_with_args_v (true)");
    D_STATIC_ASSERT(is_template_with_args_v<int>             == false,
                    "is_template_with_args_v (false)");
#endif


//==============================================================================
// 3.  is_template / is_template_with_args  cross-check
//==============================================================================
//   is_template (no arguments) and is_template_with_args (one or more)
// partition the specializations: for any T at most one fires.

// std::tuple<>: only is_template
D_STATIC_ASSERT(( (is_template<std::tuple<>>::value == true) &&
                  (is_template_with_args<std::tuple<>>::value == false) ),
                "Only is_template fires on std::tuple<>");

// std::tuple<int>: only is_template_with_args
D_STATIC_ASSERT(( (is_template<std::tuple<int>>::value == false) &&
                  (is_template_with_args<std::tuple<int>>::value == true) ),
                "Only is_template_with_args fires on std::tuple<int>");

// int: neither fires
D_STATIC_ASSERT(( (is_template<int>::value == false) &&
                  (is_template_with_args<int>::value == false) ),
                "Neither fires on int");


//==============================================================================
// 4.  is_template_parameter_base_of  (compile-time)
//==============================================================================
//   The trait fires iff `_Type::value_type` exists AND is_base_of<vt, _Type>.

// positive case: derived has value_type = base, and is derived from base
D_STATIC_ASSERT(
    is_template_parameter_base_of<derived_with_base_value_type>::value == true,
    "is_template_parameter_base_of<derived_with_base_value_type> -> true");

// negative case: value_type exists but is NOT a base
D_STATIC_ASSERT(
    is_template_parameter_base_of<class_with_unrelated_value_type>::value ==
    false,
    "is_template_parameter_base_of<vt unrelated> -> false");

// negative case: no value_type at all
D_STATIC_ASSERT(
    is_template_parameter_base_of<base_class_t>::value == false,
    "is_template_parameter_base_of<base_class_t> -> false (no value_type)");

// negative case: builtin
D_STATIC_ASSERT(is_template_parameter_base_of<int>::value == false,
                "is_template_parameter_base_of<int> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(
        is_template_parameter_base_of_v<derived_with_base_value_type> == true,
        "is_template_parameter_base_of_v (true)");
    D_STATIC_ASSERT(is_template_parameter_base_of_v<int> == false,
                    "is_template_parameter_base_of_v (false)");
#endif


//==============================================================================
// 5.  RUNTIME DRIVER
//==============================================================================

/*
type_traits_tests_template
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
type_traits_tests_template()
{
    bool verdict = true;

    // ---- is_template ----
    record_assertion(verdict,
                     is_template<std::tuple<>>::value == true,
                     "is_template<std::tuple<>> -> true");
    record_assertion(verdict,
                     is_template<std::tuple<int>>::value == false,
                     "is_template<std::tuple<int>> -> false (has args)");
    record_assertion(verdict,
                     is_template<std::tuple<int, char>>::value == false,
                     "is_template<std::tuple<int, char>> -> false");
    record_assertion(verdict,
                     is_template<int>::value == false,
                     "is_template<int>");
    record_assertion(verdict,
                     is_template<void>::value == false,
                     "is_template<void>");

    // ---- is_template_with_args ----
    record_assertion(verdict,
                     is_template_with_args<std::tuple<int>>::value == true,
                     "is_template_with_args<std::tuple<int>>");
    record_assertion(
        verdict,
        is_template_with_args<std::tuple<int, char, float>>::value == true,
        "is_template_with_args<std::tuple<3 args>>");
    record_assertion(verdict,
                     is_template_with_args<std::tuple<>>::value == false,
                     "is_template_with_args<std::tuple<>> (no arguments)");
    record_assertion(verdict,
                     is_template_with_args<std::vector<int>>::value == true,
                     "is_template_with_args<std::vector<int>>");
    record_assertion(verdict,
                     is_template_with_args<int>::value == false,
                     "is_template_with_args<int>");
    record_assertion(verdict,
                     is_template_with_args<void>::value == false,
                     "is_template_with_args<void>");
    record_assertion(verdict,
                     is_template_with_args<int*>::value == false,
                     "is_template_with_args<int*>");

    // ---- cross-check ----
    record_assertion(verdict,
                     ( (is_template<std::tuple<>>::value == true) &&
                       (is_template_with_args<std::tuple<>>::value == false) ),
                     "Only is_template fires on std::tuple<>");
    record_assertion(
        verdict,
        ( (is_template<std::tuple<int>>::value == false) &&
          (is_template_with_args<std::tuple<int>>::value == true) ),
        "Only with_args fires on std::tuple<int>");
    record_assertion(verdict,
                     ( (is_template<int>::value == false) &&
                       (is_template_with_args<int>::value == false) ),
                     "Neither fires on int");

    // ---- is_template_parameter_base_of ----
    record_assertion(verdict,
                     is_template_parameter_base_of<
            derived_with_base_value_type>::value == true,
                     "is_template_parameter_base_of: CRTP-style positive case");
    record_assertion(verdict,
                     is_template_parameter_base_of<
            class_with_unrelated_value_type>::value == false,
                     "is_template_parameter_base_of: vt unrelated -> false");
    record_assertion(
        verdict,
        is_template_parameter_base_of<base_class_t>::value == false,
        "is_template_parameter_base_of: no value_type -> false");
    record_assertion(verdict,
                     is_template_parameter_base_of<int>::value == false,
                     "is_template_parameter_base_of<int>");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
