/*******************************************************************************
* djinterp [meta]                                  type_traits_tests_logical.cpp
*
*   Unit tests for the logical metafunctions in Section 1.1 and the
* portable logical-metafunction macros in Section 2 of type_traits.hpp:
*     - bool_constant
*     - conjunction        + conjunction_v
*     - disjunction        + disjunction_v
*     - negation           + negation_v
*     - D_CONJUNCTION      (macro)
*     - D_DISJUNCTION      (macro)
*     - D_NEGATION         (macro)
*
*   On C++17+ these are imported from std::, so the tests double as a
* smoke test of the using-declarations.  On C++11/14 they are djinterp's
* own implementations, and the tests below probe the corner cases of
* those:
*
*   - conjunction:
*       * empty pack -> std::true_type
*       * single arg -> inherits from that arg directly (i.e. the trait
*         is the truthiness of that one trait, not just bool)
*       * left-to-right scan stops at the first false; inherits from the
*         first false trait
*       * if all true, inherits from the LAST trait
*   - disjunction: symmetric (empty pack -> std::false_type)
*   - negation: flips the boolean of any unary trait
*   - D_CONJUNCTION/D_DISJUNCTION/D_NEGATION: macros must resolve to a
*     functioning logical metafunction in the active language mode -
*     we use them in the same shape as the bare names and confirm equal
*     answers.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/type_traits_tests_logical.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <type_traits>  // std::is_same, std::true_type, std::false_type
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./type_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  bool_constant  (compile-time)
//==============================================================================

D_STATIC_ASSERT((std::is_same<bool_constant<true>, std::true_type>::value),
                "bool_constant<true> == std::true_type");
D_STATIC_ASSERT((std::is_same<bool_constant<false>, std::false_type>::value),
                "bool_constant<false> == std::false_type");
D_STATIC_ASSERT(bool_constant<true>::value  == true,
                "bool_constant<true>::value == true");
D_STATIC_ASSERT(bool_constant<false>::value == false,
                "bool_constant<false>::value == false");


//==============================================================================
// 2.  conjunction  (compile-time)
//==============================================================================

// empty pack -> true
D_STATIC_ASSERT(conjunction<>::value == true,
                "conjunction<>: empty pack -> true (identity element)");

// single arg -> inherits from that trait
D_STATIC_ASSERT(conjunction<std::true_type>::value  == true,
                "conjunction<true_type> -> true");
D_STATIC_ASSERT(conjunction<std::false_type>::value == false,
                "conjunction<false_type> -> false");

// all true -> last trait wins
D_STATIC_ASSERT((conjunction<std::true_type,
                             std::true_type,
                             std::true_type>::value == true),
                "conjunction<all true> -> true");

// any false -> false; returns the FIRST false
D_STATIC_ASSERT((conjunction<std::true_type,
                             std::false_type,
                             std::true_type>::value == false),
                "conjunction<true, false, true> -> false");
D_STATIC_ASSERT((conjunction<std::false_type, std::true_type>::value == false),
                "conjunction<false, true> -> false");

// nested in another type-list - using is_integral, is_pointer
D_STATIC_ASSERT((conjunction<std::is_integral<int>,
                             std::is_integral<char>>::value == true),
                "conjunction<is_integral<int>, is_integral<char>> -> true");
D_STATIC_ASSERT((conjunction<std::is_integral<int>,
                             std::is_pointer<int>>::value == false),
                "conjunction<is_integral<int>, is_pointer<int>> -> false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT((conjunction_v<std::true_type, std::true_type>  == true),
                    "conjunction_v: all true");
    D_STATIC_ASSERT((conjunction_v<std::true_type, std::false_type> == false),
                    "conjunction_v: any false");
#endif


//==============================================================================
// 3.  disjunction  (compile-time)
//==============================================================================

// empty pack -> false (identity for OR)
D_STATIC_ASSERT(disjunction<>::value == false,
                "disjunction<>: empty pack -> false (identity element)");

// single arg -> inherits
D_STATIC_ASSERT(disjunction<std::true_type>::value  == true,
                "disjunction<true_type> -> true");
D_STATIC_ASSERT(disjunction<std::false_type>::value == false,
                "disjunction<false_type> -> false");

// all false -> last trait wins (false)
D_STATIC_ASSERT((disjunction<std::false_type,
                             std::false_type,
                             std::false_type>::value == false),
                "disjunction<all false> -> false");

// any true -> returns the FIRST true
D_STATIC_ASSERT((disjunction<std::false_type,
                             std::true_type,
                             std::false_type>::value == true),
                "disjunction<false, true, false> -> true");
D_STATIC_ASSERT((disjunction<std::true_type, std::false_type>::value == true),
                "disjunction<true, false> -> true");

// real traits
D_STATIC_ASSERT((disjunction<std::is_pointer<int>,
                             std::is_integral<int>>::value == true),
                "disjunction<is_pointer<int>, is_integral<int>> -> true");
D_STATIC_ASSERT((disjunction<std::is_pointer<int>,
                             std::is_floating_point<int>>::value == false),
                "disjunction<is_pointer<int>, is_floating_point<int>> -> "
                "false");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT((disjunction_v<std::false_type, std::true_type>  == true),
                    "disjunction_v: any true");
    D_STATIC_ASSERT((disjunction_v<std::false_type, std::false_type> == false),
                    "disjunction_v: all false");
#endif


//==============================================================================
// 4.  negation  (compile-time)
//==============================================================================

D_STATIC_ASSERT(negation<std::true_type>::value  == false,
                "negation<true_type> -> false");
D_STATIC_ASSERT(negation<std::false_type>::value == true,
                "negation<false_type> -> true");

D_STATIC_ASSERT(negation<std::is_integral<int>>::value   == false,
                "negation<is_integral<int>> -> false");
D_STATIC_ASSERT(negation<std::is_pointer<int>>::value    == true,
                "negation<is_pointer<int>> -> true");

// double negation
D_STATIC_ASSERT(negation<negation<std::true_type>>::value == true,
                "negation<negation<true_type>> -> true (double negation)");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(negation_v<std::true_type>  == false,
                    "negation_v<true_type> -> false");
    D_STATIC_ASSERT(negation_v<std::false_type> == true,
                    "negation_v<false_type> -> true");
#endif


//==============================================================================
// 5.  D_CONJUNCTION / D_DISJUNCTION / D_NEGATION  (compile-time)
//==============================================================================
//   The macros must resolve to functioning logical metafunctions and
// must agree with the bare-name versions.

D_STATIC_ASSERT((D_CONJUNCTION<std::true_type, std::true_type>::value == true),
                "D_CONJUNCTION: all true -> true");
D_STATIC_ASSERT((D_CONJUNCTION<std::true_type,
                               std::false_type>::value == false),
                "D_CONJUNCTION: any false -> false");
D_STATIC_ASSERT(D_CONJUNCTION<>::value == true,
                "D_CONJUNCTION: empty -> true");

D_STATIC_ASSERT((D_DISJUNCTION<std::false_type, std::true_type>::value == true),
                "D_DISJUNCTION: any true -> true");
D_STATIC_ASSERT((D_DISJUNCTION<std::false_type,
                               std::false_type>::value == false),
                "D_DISJUNCTION: all false -> false");
D_STATIC_ASSERT(D_DISJUNCTION<>::value == false,
                "D_DISJUNCTION: empty -> false");

D_STATIC_ASSERT(D_NEGATION<std::true_type>::value  == false,
                "D_NEGATION: true -> false");
D_STATIC_ASSERT(D_NEGATION<std::false_type>::value == true,
                "D_NEGATION: false -> true");

// macros agree with bare names
D_STATIC_ASSERT((D_CONJUNCTION<std::true_type, std::true_type>::value ==
                 conjunction<std::true_type, std::true_type>::value),
                "D_CONJUNCTION agrees with conjunction");
D_STATIC_ASSERT((D_DISJUNCTION<std::false_type, std::true_type>::value ==
                 disjunction<std::false_type, std::true_type>::value),
                "D_DISJUNCTION agrees with disjunction");
D_STATIC_ASSERT(D_NEGATION<std::true_type>::value ==
                negation<std::true_type>::value,
                "D_NEGATION agrees with negation");


//==============================================================================
// 6.  RUNTIME DRIVER
//==============================================================================

/*
type_traits_tests_logical
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
type_traits_tests_logical()
{
    bool verdict = true;

    // ---- bool_constant ----
    record_assertion(verdict,
                     std::is_same<bool_constant<true>, std::true_type>::value,
                     "bool_constant<true> == std::true_type");
    record_assertion(verdict,
                     std::is_same<bool_constant<false>, std::false_type>::value,
                     "bool_constant<false> == std::false_type");

    // ---- conjunction ----
    record_assertion(verdict,
                     conjunction<>::value == true,
                     "conjunction<> -> true (empty)");
    record_assertion(verdict,
                     conjunction<std::true_type>::value == true,
                     "conjunction<true>");
    record_assertion(verdict,
                     conjunction<std::true_type,
                                 std::true_type,
                                 std::true_type>::value == true,
                     "conjunction<all true>");
    record_assertion(verdict,
                     conjunction<std::true_type,
                                 std::false_type,
                                 std::true_type>::value == false,
                     "conjunction<any false>");
    record_assertion(verdict,
                     conjunction<std::is_integral<int>,
                                 std::is_integral<char>>::value == true,
                     "conjunction<is_integral<int>, is_integral<char>>");
    record_assertion(verdict,
                     conjunction<std::is_integral<int>,
                                 std::is_pointer<int>>::value == false,
                     "conjunction<is_integral<int>, is_pointer<int>>");

    // ---- disjunction ----
    record_assertion(verdict,
                     disjunction<>::value == false,
                     "disjunction<> -> false (empty)");
    record_assertion(verdict,
                     disjunction<std::true_type>::value == true,
                     "disjunction<true>");
    record_assertion(verdict,
                     disjunction<std::false_type,
                                 std::false_type,
                                 std::false_type>::value == false,
                     "disjunction<all false>");
    record_assertion(verdict,
                     disjunction<std::false_type,
                                 std::true_type,
                                 std::false_type>::value == true,
                     "disjunction<any true>");
    record_assertion(
        verdict,
        disjunction<std::is_pointer<int>, std::is_integral<int>>::value == true,
        "disjunction<is_pointer<int>, is_integral<int>>");

    // ---- negation ----
    record_assertion(verdict,
                     negation<std::true_type>::value  == false,
                     "negation<true>");
    record_assertion(verdict,
                     negation<std::false_type>::value == true,
                     "negation<false>");
    record_assertion(verdict,
                     negation<negation<std::true_type>>::value == true,
                     "negation<negation<true>> (double)");

    // ---- D_CONJUNCTION / D_DISJUNCTION / D_NEGATION ----
    record_assertion(
        verdict,
        D_CONJUNCTION<std::true_type, std::true_type>::value == true,
        "D_CONJUNCTION<true, true> -> true");
    record_assertion(
        verdict,
        D_CONJUNCTION<std::true_type, std::false_type>::value == false,
        "D_CONJUNCTION<true, false> -> false");
    record_assertion(
        verdict,
        D_DISJUNCTION<std::false_type, std::true_type>::value == true,
        "D_DISJUNCTION<false, true> -> true");
    record_assertion(
        verdict,
        D_DISJUNCTION<std::false_type, std::false_type>::value == false,
        "D_DISJUNCTION<false, false> -> false");
    record_assertion(verdict,
                     D_NEGATION<std::true_type>::value == false,
                     "D_NEGATION<true>");
    record_assertion(verdict,
                     D_NEGATION<std::false_type>::value == true,
                     "D_NEGATION<false>");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
