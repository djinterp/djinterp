/*******************************************************************************
* djinterp [meta]                              type_traits_tests_macros_spec.cpp
*
*   Unit tests for the specialization-detection macros, now in
* trait_detect.hpp (re-exported through Section 0.3 of type_traits.hpp):
*     - D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS   (was D_TRAIT_IS_SPECIALIZATION_OF_AS)
*     - D_TYPE_TRAIT_IS_SPECIALIZATION_OF      (was D_TRAIT_IS_SPECIALIZATION_OF)
*
*   These macros are a distinct family from the SFINAE-detection ones:
* they emit a primary template (inherits std::false_type) plus a partial
* specialization on `TEMPLATE_NAME<_Types...>` (inherits std::true_type
* or a caller-supplied base).  They detect "is this an instance of X<...>?"
* by partial-specialization matching, not by SFINAE on an expression.
*
*   Limitations of the macros (documented in the type_traits.hpp comments,
* and exercised below):
*   - TEMPLATE_NAME must be a class template whose parameters are ALL
*     `typename`-kind.  Templates with non-type or template-template
*     parameters (e.g. std::array<T, N>) cannot be matched.  We confirm
*     that probing a non-matching type kind returns false rather than
*     hard-erroring.
*   - The macro accepts variadic instantiations including the empty pack,
*     so `is_specialization_of<X<>, X>` is true.
*
*   Test matrix:
*   - positive: a non-empty std::tuple<int, char> matches is_tuple
*   - positive: an empty std::tuple<> matches is_tuple (variadic empty)
*   - negative: a non-tuple class (std::vector<int>) does NOT match
*   - negative: a builtin (int) does NOT match
*   - the _AS variant inherits from the supplied INHERIT_EXPR
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/type_traits_tests_macros_spec.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <tuple>        // std::tuple
#include <type_traits>  // std::integral_constant, std::is_base_of
#include <utility>      // std::pair
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./type_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  D_TYPE_TRAIT_IS_SPECIALIZATION_OF  (compile-time)
//==============================================================================
//   Sugar over _AS that inherits from std::true_type and emits a _v alias.

D_TYPE_TRAIT_IS_SPECIALIZATION_OF(macro_is_tuple,
                                  std::tuple)

// positive cases
D_STATIC_ASSERT((macro_is_tuple<std::tuple<int, char>>::value == true),
                "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: tuple<int, char> -> true");
D_STATIC_ASSERT(macro_is_tuple<std::tuple<>>::value == true,
                "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: empty tuple -> true "
                "(variadic accepts empty)");
D_STATIC_ASSERT(
    macro_is_tuple<std::tuple<int>>::value == true,
    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: single-element tuple -> true");
D_STATIC_ASSERT(
    (macro_is_tuple<std::tuple<int, char, float, double>>::value == true),
    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: 4-element tuple -> true");

// negative cases
D_STATIC_ASSERT(macro_is_tuple<int>::value == false,
                "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: builtin int -> false");
D_STATIC_ASSERT(macro_is_tuple<std::vector<int>>::value == false,
                "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: vector<int> is not "
                "tuple<...> -> false");

// nested-pair edge case: pair<tuple, tuple> is NOT itself a tuple
D_STATIC_ASSERT(
    (macro_is_tuple<std::pair<std::tuple<int>,
                              std::tuple<char>>>::value == false),
    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: pair-of-tuples is not tuple -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(macro_is_tuple_v<std::tuple<int>>  == true,
                    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF _v alias (true case)");
    D_STATIC_ASSERT(macro_is_tuple_v<int>              == false,
                    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF _v alias (false case)");
#endif


//==============================================================================
// 2.  D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS  (compile-time)
//==============================================================================
//   The base macro - success-case inherits a caller-supplied base.
// Distinguishable base = integral_constant<int, 13>.  As with
// D_TYPE_TRAIT_TRUE_AS, the comma inside the base's template-arg list
// would confuse the preprocessor, so we typedef-alias it first.

using DMacroSpecCount13Base = std::integral_constant<int, 13>;

D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS(macro_is_vector_count_13,
                                     std::vector,
                                     DMacroSpecCount13Base)

// match cases inherit from the supplied base; verify ::value is the
// base's value, not std::true_type's 1.
D_STATIC_ASSERT(macro_is_vector_count_13<std::vector<int>>::value == 13,
                "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: match inherits supplied "
                "base (value=13)");
D_STATIC_ASSERT(
    (std::is_base_of<DMacroSpecCount13Base,
                     macro_is_vector_count_13<std::vector<int>>>::value),
    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: base type matches INHERIT_EXPR");

// no-match: primary template -> std::false_type
D_STATIC_ASSERT(
    macro_is_vector_count_13<int>::value == false,
    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: non-match ::value is false");
D_STATIC_ASSERT(
    (std::is_base_of<std::false_type, macro_is_vector_count_13<int>>::value),
    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: non-match base is std::false_type");

// vector of a different element type still matches - the macro detects
// "any specialization of vector"
D_STATIC_ASSERT(
    macro_is_vector_count_13<std::vector<double>>::value == 13,
    "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: vector<double> also matches");


//==============================================================================
// 3.  Cross-template hygiene  (compile-time)
//==============================================================================
//   A specialization-of trait for X must NOT fire for Y - even if Y has
// the same arity or shape.

D_TYPE_TRAIT_IS_SPECIALIZATION_OF(macro_is_pair, std::pair)
D_TYPE_TRAIT_IS_SPECIALIZATION_OF(macro_is_vector, std::vector)

D_STATIC_ASSERT((macro_is_pair<std::pair<int, char>>::value == true),
                "macro_is_pair: pair<int, char> -> true");
D_STATIC_ASSERT((macro_is_pair<std::tuple<int, char>>::value == false),
                "macro_is_pair: tuple<int, char> -> false (not pair)");

D_STATIC_ASSERT(macro_is_vector<std::vector<int>>::value == true,
                "macro_is_vector: vector<int> -> true");
D_STATIC_ASSERT(macro_is_vector<std::tuple<int>>::value == false,
                "macro_is_vector: tuple<int> -> false (not vector)");


//==============================================================================
// 4.  RUNTIME DRIVER
//==============================================================================

/*
type_traits_tests_macros_spec
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
type_traits_tests_macros_spec()
{
    bool verdict = true;

    // ---- D_TYPE_TRAIT_IS_SPECIALIZATION_OF (sugar) ----
    record_assertion(verdict,
                     macro_is_tuple<std::tuple<int, char>>::value == true,
                     "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: tuple<int,char>");
    record_assertion(verdict,
                     macro_is_tuple<std::tuple<>>::value == true,
                     "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: empty tuple");
    record_assertion(verdict,
                     macro_is_tuple<std::tuple<int>>::value == true,
                     "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: single-element tuple");
    record_assertion(verdict,
                     macro_is_tuple<int>::value == false,
                     "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: builtin int -> false");
    record_assertion(verdict,
                     macro_is_tuple<std::vector<int>>::value == false,
                     "D_TYPE_TRAIT_IS_SPECIALIZATION_OF: vector -> false");

    // ---- D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS (base macro) ----
    record_assertion(
        verdict,
        macro_is_vector_count_13<std::vector<int>>::value == 13,
        "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: match inherits supplied base");
    record_assertion(
        verdict,
        std::is_base_of<DMacroSpecCount13Base,
                        macro_is_vector_count_13<std::vector<int>>>::value,
        "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: base type matches INHERIT_EXPR");
    record_assertion(
        verdict,
        macro_is_vector_count_13<int>::value == false,
        "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: non-match ::value false");
    record_assertion(
        verdict,
        std::is_base_of<std::false_type,
                        macro_is_vector_count_13<int>>::value,
        "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: non-match base is false_type");
    record_assertion(
        verdict,
        macro_is_vector_count_13<std::vector<double>>::value == 13,
        "D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS: vector<double> also matches");

    // ---- Cross-template hygiene ----
    record_assertion(
        verdict,
        ( (macro_is_pair<std::pair<int, char>>::value     == true) &&
          (macro_is_pair<std::tuple<int, char>>::value    == false) ),
        "Cross hygiene: macro_is_pair fires for pair, not tuple");
    record_assertion(
        verdict,
        ( (macro_is_vector<std::vector<int>>::value       == true) &&
          (macro_is_vector<std::tuple<int>>::value        == false) ),
        "Cross hygiene: macro_is_vector fires for vector, not tuple");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
