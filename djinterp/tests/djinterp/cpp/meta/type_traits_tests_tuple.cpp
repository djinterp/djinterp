/*******************************************************************************
* djinterp [meta]                                    type_traits_tests_tuple.cpp
*
*   Unit tests for the tuple-meta traits in Section 3 of type_traits.hpp.
* These four traits were moved out of dtuple.hpp because type_traits.hpp's
* `evaluate_types_for_trait` (and its dependents) consume them, and the
* original layering put consumers below their producer.  Tests live here,
* with the rest of the type_traits suite, for the same reason.
*
*     - first_arg,            first_arg_t
*     - is_tuple
*     - is_single_tuple_arg,  is_single_tuple_arg_v
*     - to_tuple,             to_tuple_t
*
*   Semantics:
*
*   first_arg<_Type, _Types...>
*     ::type names the first element of the pack.  Defined only for
*     non-empty packs; `first_arg<>` is intentionally undefined (the
*     empty-pack case is an ill-formed reference, not a SFINAE false).
*
*   is_tuple<_Type>
*     true_type iff _Type is a specialization of std::tuple, regardless
*     of element count.  Implemented via D_TRAIT_IS_SPECIALIZATION_OF,
*     so std::tuple<> matches as well as std::tuple<int, char, ...>.
*
*   is_single_tuple_arg<_Types...>
*     true_type iff the pack has exactly one element AND that element
*     is itself a std::tuple.  Empty pack -> false; non-tuple single
*     arg -> false; a tuple plus other args -> false.
*
*   to_tuple<_Types...>
*     The normalizer: produces a std::tuple from the pack.
*     - to_tuple<>             -> std::tuple<>          (explicit specialization)
*     - to_tuple<std::tuple<...>> -> std::tuple<...>    (pass-through)
*     - to_tuple<_T>           -> std::tuple<_T>        (wrap-once)
*     - to_tuple<_T1, _T2, ...> -> std::tuple<_T1, _T2, ...>
*     The empty-pack explicit specialization exists specifically to
*     avoid the ill-formed `first_arg<>::type` reference that the
*     primary template's std::conditional would otherwise evaluate.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/type_traits_tests_tuple.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same
#include <utility>      // std::pair
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./type_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  first_arg  (compile-time)
//==============================================================================

// single arg - ::type names the single type
D_STATIC_ASSERT((std::is_same<typename first_arg<int>::type, int>::value),
                "first_arg<int>::type == int");
D_STATIC_ASSERT((std::is_same<typename first_arg<double>::type, double>::value),
                "first_arg<double>::type == double");
D_STATIC_ASSERT((std::is_same<typename first_arg<std::tuple<int>>::type,
                              std::tuple<int>>::value),
                "first_arg<tuple<int>>::type == tuple<int>");

// multi arg - ::type names the head
D_STATIC_ASSERT((std::is_same<typename first_arg<int, char>::type, int>::value),
                "first_arg<int, char>::type == int");
D_STATIC_ASSERT((std::is_same<typename first_arg<int, char, float>::type,
                              int>::value),
                "first_arg<int, char, float>::type == int");
D_STATIC_ASSERT((std::is_same<typename first_arg<std::tuple<>, int>::type,
                              std::tuple<>>::value),
                "first_arg<tuple<>, int>::type == tuple<>");

// first_arg_t alias agrees with the struct form
D_STATIC_ASSERT((std::is_same<first_arg_t<int>, int>::value),
                "first_arg_t<int> == int");
D_STATIC_ASSERT((std::is_same<first_arg_t<int, char, float>, int>::value),
                "first_arg_t<int, char, float> == int");

// NOTE: first_arg<> (empty pack) is intentionally undefined.  Naming it
// in a static_assert context would be ill-formed, so the empty-pack
// case is NOT exercised here.  It is exercised indirectly via the
// to_tuple<> specialization (Section 4), which exists precisely to
// avoid the empty-pack first_arg path.


//==============================================================================
// 2.  is_tuple  (compile-time)
//==============================================================================

// positive cases - specializations of std::tuple of various arities
D_STATIC_ASSERT(is_tuple<std::tuple<>>::value == true,
                "is_tuple<std::tuple<>> -> true (empty tuple)");
D_STATIC_ASSERT(is_tuple<std::tuple<int>>::value == true,
                "is_tuple<std::tuple<int>> -> true");
D_STATIC_ASSERT((is_tuple<std::tuple<int, char>>::value == true),
                "is_tuple<std::tuple<int, char>> -> true");
D_STATIC_ASSERT((is_tuple<std::tuple<int, char, float, double>>::value == true),
                "is_tuple<std::tuple<4-element>> -> true");

// nested tuple is still a tuple
D_STATIC_ASSERT(is_tuple<std::tuple<std::tuple<int>>>::value == true,
                "is_tuple<tuple<tuple<int>>> -> true");

// negative cases - non-tuple class templates
D_STATIC_ASSERT(is_tuple<std::vector<int>>::value == false,
                "is_tuple<std::vector<int>> -> false");
D_STATIC_ASSERT((is_tuple<std::pair<int, char>>::value == false),
                "is_tuple<std::pair<int, char>> -> false");

// pair-of-tuples is itself a pair, not a tuple
D_STATIC_ASSERT((is_tuple<std::pair<std::tuple<int>,
                                    std::tuple<char>>>::value == false),
                "is_tuple<pair<tuple, tuple>> -> false (the outer type is "
                "pair)");

// negative cases - non-class types
D_STATIC_ASSERT(is_tuple<int>::value == false,
                "is_tuple<int> -> false");
D_STATIC_ASSERT(is_tuple<void>::value == false,
                "is_tuple<void> -> false");
D_STATIC_ASSERT(is_tuple<int*>::value == false,
                "is_tuple<int*> -> false");
D_STATIC_ASSERT(is_tuple<int[5]>::value == false,
                "is_tuple<int[5]> -> false");


//==============================================================================
// 3.  is_single_tuple_arg  (compile-time)
//==============================================================================

// positive cases - exactly one std::tuple in the pack
D_STATIC_ASSERT(is_single_tuple_arg<std::tuple<int>>::value == true,
                "is_single_tuple_arg<tuple<int>> -> true");
D_STATIC_ASSERT((is_single_tuple_arg<std::tuple<int, char>>::value == true),
                "is_single_tuple_arg<tuple<int, char>> -> true");
D_STATIC_ASSERT(
    is_single_tuple_arg<std::tuple<>>::value == true,
    "is_single_tuple_arg<tuple<>> -> true (empty tuple is still a tuple)");

// negative case - empty pack
D_STATIC_ASSERT(is_single_tuple_arg<>::value == false,
                "is_single_tuple_arg<> -> false (empty pack)");

// negative case - single non-tuple
D_STATIC_ASSERT(is_single_tuple_arg<int>::value == false,
                "is_single_tuple_arg<int> -> false (not a tuple)");
D_STATIC_ASSERT(is_single_tuple_arg<std::vector<int>>::value == false,
                "is_single_tuple_arg<vector<int>> -> false");
D_STATIC_ASSERT((is_single_tuple_arg<std::pair<int, char>>::value == false),
                "is_single_tuple_arg<pair<int, char>> -> false");

// negative case - multi-arg, even if the head is a tuple
D_STATIC_ASSERT((is_single_tuple_arg<std::tuple<int>, char>::value == false),
                "is_single_tuple_arg<tuple<int>, char> -> false (arity > 1)");
D_STATIC_ASSERT((is_single_tuple_arg<int, char>::value == false),
                "is_single_tuple_arg<int, char> -> false (arity > 1)");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT(is_single_tuple_arg_v<std::tuple<int>> == true,
                    "is_single_tuple_arg_v: true case");
    D_STATIC_ASSERT(is_single_tuple_arg_v<int> == false,
                    "is_single_tuple_arg_v: false case (non-tuple)");
    D_STATIC_ASSERT(is_single_tuple_arg_v<> == false,
                    "is_single_tuple_arg_v: false case (empty pack)");
#endif


//==============================================================================
// 4.  to_tuple  (compile-time)
//==============================================================================

// empty pack - explicit specialization avoids the ill-formed
// first_arg<> path that the primary template would otherwise hit.
D_STATIC_ASSERT((std::is_same<typename to_tuple<>::type, std::tuple<>>::value),
                "to_tuple<>::type == std::tuple<>");
D_STATIC_ASSERT((std::is_same<to_tuple_t<>, std::tuple<>>::value),
                "to_tuple_t<> alias agrees");

// single non-tuple arg - wrapped exactly once
D_STATIC_ASSERT((std::is_same<to_tuple_t<int>, std::tuple<int>>::value),
                "to_tuple_t<int> == std::tuple<int>");
D_STATIC_ASSERT((std::is_same<to_tuple_t<char>, std::tuple<char>>::value),
                "to_tuple_t<char> == std::tuple<char>");
D_STATIC_ASSERT(
    (std::is_same<to_tuple_t<std::vector<int>>,
                  std::tuple<std::vector<int>>>::value),
    "to_tuple_t<vector<int>> == tuple<vector<int>> (vector is not a tuple)");

// single tuple arg - pass-through (the whole point of the trait)
D_STATIC_ASSERT(
    (std::is_same<to_tuple_t<std::tuple<int>>, std::tuple<int>>::value),
    "to_tuple_t<tuple<int>> == tuple<int> (pass-through, not double-wrapped)");
D_STATIC_ASSERT((std::is_same<to_tuple_t<std::tuple<int, char>>,
                              std::tuple<int, char>>::value),
                "to_tuple_t<tuple<int, char>> == tuple<int, char>");
D_STATIC_ASSERT((std::is_same<to_tuple_t<std::tuple<>>,
                              std::tuple<>>::value),
                "to_tuple_t<tuple<>> == tuple<> (empty tuple passes through)");

// multi-arg pack - always wrapped, even when the head is a tuple
D_STATIC_ASSERT((std::is_same<to_tuple_t<int, char>,
                              std::tuple<int, char>>::value),
                "to_tuple_t<int, char> == tuple<int, char>");
D_STATIC_ASSERT((std::is_same<to_tuple_t<int, char, float>,
                              std::tuple<int, char, float>>::value),
                "to_tuple_t<int, char, float> == tuple<int, char, float>");
D_STATIC_ASSERT(
    (std::is_same<to_tuple_t<std::tuple<int>, char>,
                  std::tuple<std::tuple<int>, char>>::value),
    "to_tuple_t<tuple<int>, char> == tuple<tuple<int>, char> (NOT unwrapped)");

// idempotence - applying to_tuple twice is the same as once
D_STATIC_ASSERT((std::is_same<to_tuple_t<to_tuple_t<int>>,
                              to_tuple_t<int>>::value),
                "to_tuple is idempotent on a wrapped scalar");
D_STATIC_ASSERT((std::is_same<to_tuple_t<to_tuple_t<int, char>>,
                              to_tuple_t<int, char>>::value),
                "to_tuple is idempotent on a wrapped pack");


//==============================================================================
// 5.  Cross-trait coherence  (compile-time)
//==============================================================================
//   The four traits are interlocked: when is_single_tuple_arg fires,
// to_tuple takes the pass-through branch; otherwise it wraps.  And the
// result of to_tuple is always a std::tuple specialization (i.e.,
// is_tuple fires on it).

// to_tuple's output always satisfies is_tuple
D_STATIC_ASSERT(is_tuple<to_tuple_t<int>>::value == true,
                "is_tuple<to_tuple_t<int>> -> true (output is always a tuple)");
D_STATIC_ASSERT((is_tuple<to_tuple_t<int, char>>::value == true),
                "is_tuple<to_tuple_t<int, char>> -> true");
D_STATIC_ASSERT(is_tuple<to_tuple_t<std::tuple<int>>>::value == true,
                "is_tuple<to_tuple_t<tuple<int>>> -> true");
D_STATIC_ASSERT(is_tuple<to_tuple_t<>>::value == true,
                "is_tuple<to_tuple_t<>> -> true (empty tuple)");

// is_single_tuple_arg true -> to_tuple is the identity on the tuple
D_STATIC_ASSERT(( (is_single_tuple_arg<std::tuple<int, char>>::value == true) &&
                  std::is_same<to_tuple_t<std::tuple<int, char>>,
                               std::tuple<int, char>>::value ),
                "single_tuple_arg true => to_tuple is pass-through");

// is_single_tuple_arg false (non-tuple single arg) -> to_tuple wraps
D_STATIC_ASSERT(( (is_single_tuple_arg<int>::value == false) &&
                  std::is_same<to_tuple_t<int>, std::tuple<int>>::value ),
                "single_tuple_arg false (non-tuple) => to_tuple wraps");


//==============================================================================
// 6.  RUNTIME DRIVER
//==============================================================================

/*
type_traits_tests_tuple
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
type_traits_tests_tuple()
{
    bool verdict = true;

    // ---- first_arg ----
    record_assertion(verdict,
                     std::is_same<typename first_arg<int>::type, int>::value,
                     "first_arg<int>::type == int");
    record_assertion(
        verdict,
        std::is_same<typename first_arg<int, char>::type, int>::value,
        "first_arg<int, char>::type == int (head)");
    record_assertion(
        verdict,
        std::is_same<typename first_arg<int, char, float>::type, int>::value,
        "first_arg<int, char, float>::type == int (head)");
    record_assertion(verdict,
                     std::is_same<typename first_arg<std::tuple<>, int>::type,
                                  std::tuple<>>::value,
                     "first_arg<tuple<>, int>::type == tuple<>");
    record_assertion(verdict,
                     std::is_same<first_arg_t<int, char>, int>::value,
                     "first_arg_t<int, char> == int (alias)");

    // ---- is_tuple ----
    record_assertion(verdict,
                     is_tuple<std::tuple<>>::value == true,
                     "is_tuple<std::tuple<>>");
    record_assertion(verdict,
                     is_tuple<std::tuple<int>>::value == true,
                     "is_tuple<std::tuple<int>>");
    record_assertion(verdict,
                     is_tuple<std::tuple<int, char, float>>::value == true,
                     "is_tuple<std::tuple<int, char, float>>");
    record_assertion(verdict,
                     is_tuple<std::tuple<std::tuple<int>>>::value == true,
                     "is_tuple<nested tuple>");
    record_assertion(verdict,
                     is_tuple<int>::value == false,
                     "is_tuple<int> -> false");
    record_assertion(verdict,
                     is_tuple<std::vector<int>>::value == false,
                     "is_tuple<vector<int>> -> false");
    record_assertion(verdict,
                     is_tuple<std::pair<int, char>>::value == false,
                     "is_tuple<pair<int, char>> -> false");
    record_assertion(verdict,
                     ( (is_tuple<void>::value  == false)  &&
                       (is_tuple<int*>::value  == false)  &&
                       (is_tuple<int[5]>::value == false) ),
                     "is_tuple: non-class types -> false");

    // ---- is_single_tuple_arg ----
    record_assertion(verdict,
                     is_single_tuple_arg<std::tuple<int>>::value == true,
                     "is_single_tuple_arg<tuple<int>>");
    record_assertion(verdict,
                     is_single_tuple_arg<std::tuple<>>::value == true,
                     "is_single_tuple_arg<tuple<>> (empty tuple)");
    record_assertion(verdict,
                     is_single_tuple_arg<std::tuple<int, char>>::value == true,
                     "is_single_tuple_arg<tuple<int, char>>");
    record_assertion(verdict,
                     is_single_tuple_arg<>::value == false,
                     "is_single_tuple_arg<> -> false (empty pack)");
    record_assertion(verdict,
                     is_single_tuple_arg<int>::value == false,
                     "is_single_tuple_arg<int> -> false (not a tuple)");
    record_assertion(
        verdict,
        is_single_tuple_arg<std::tuple<int>, char>::value == false,
        "is_single_tuple_arg<tuple<int>, char> -> false (arity > 1)");
    record_assertion(verdict,
                     is_single_tuple_arg<int, char>::value == false,
                     "is_single_tuple_arg<int, char> -> false");

    // ---- to_tuple ----
    record_assertion(
        verdict,
        std::is_same<to_tuple_t<>, std::tuple<>>::value,
        "to_tuple_t<> == std::tuple<> (empty-pack specialization)");
    record_assertion(verdict,
                     std::is_same<to_tuple_t<int>, std::tuple<int>>::value,
                     "to_tuple_t<int> == tuple<int> (wrap)");
    record_assertion(
        verdict,
        std::is_same<to_tuple_t<std::tuple<int>>, std::tuple<int>>::value,
        "to_tuple_t<tuple<int>> == tuple<int> (pass-through)");
    record_assertion(
        verdict,
        std::is_same<to_tuple_t<std::tuple<>>, std::tuple<>>::value,
        "to_tuple_t<tuple<>> == tuple<> (empty pass-through)");
    record_assertion(verdict,
                     std::is_same<to_tuple_t<std::tuple<int, char>>,
                                  std::tuple<int, char>>::value,
                     "to_tuple_t<tuple<int, char>> == tuple<int, char>");
    record_assertion(
        verdict,
        std::is_same<to_tuple_t<int, char>, std::tuple<int, char>>::value,
        "to_tuple_t<int, char> == tuple<int, char> (multi-arg wrap)");
    record_assertion(
        verdict,
        std::is_same<to_tuple_t<std::tuple<int>, char>,
                     std::tuple<std::tuple<int>, char>>::value,
        "to_tuple_t<tuple<int>, char> - tuple+other wraps (NOT unwrapped)");
    record_assertion(
        verdict,
        std::is_same<to_tuple_t<to_tuple_t<int>>, to_tuple_t<int>>::value,
        "to_tuple is idempotent (scalar)");
    record_assertion(verdict,
                     std::is_same<to_tuple_t<to_tuple_t<int, char>>,
                                  to_tuple_t<int, char>>::value,
                     "to_tuple is idempotent (pack)");

    // ---- cross-trait coherence ----
    record_assertion(verdict,
                     is_tuple<to_tuple_t<int>>::value == true,
                     "to_tuple's output is always a std::tuple (scalar input)");
    record_assertion(verdict,
                     is_tuple<to_tuple_t<int, char, float>>::value == true,
                     "to_tuple's output is always a std::tuple (pack input)");
    record_assertion(verdict,
                     is_tuple<to_tuple_t<>>::value == true,
                     "to_tuple's output is always a std::tuple (empty input)");
    record_assertion(
        verdict,
        ( (is_single_tuple_arg<std::tuple<int, char>>::value == true) &&
          (std::is_same<to_tuple_t<std::tuple<int, char>>,
                       std::tuple<int, char>>::value) ),
        "single_tuple_arg true => to_tuple is pass-through");
    record_assertion(
        verdict,
        ( (is_single_tuple_arg<int>::value == false) &&
          (std::is_same<to_tuple_t<int>, std::tuple<int>>::value) ),
        "single_tuple_arg false (non-tuple) => to_tuple wraps");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
