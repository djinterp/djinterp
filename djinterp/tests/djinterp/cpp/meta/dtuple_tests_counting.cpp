/*******************************************************************************
* djinterp [meta]                                      dtuple_tests_counting.cpp
*
*   Unit tests for the type-counting-and-filtering section of dtuple.hpp:
*     - tuple_count_type / tuple_count_type_v
*     - DTupleCountAndRemove / tuple_count_and_remove_t /
*       tuple_count_and_remove_v
*     - tuple_consolidate_types / tuple_consolidate_types_t
*
*   The counting helpers each have multiple internal partial
* specializations that this file exercises directly:
*
*   tuple_count_type_helper:
*     - empty (base case, returns 0)
*     - single-element tuple (special-cased one-step decision)
*     - recursive head + tail
*
*   tuple_count_and_remove_helper:
*     - empty (returns count and the accumulated filtered tuple)
*     - non-empty (branches on whether head matches the target type,
*       producing two distinct recursive shapes)
*
*   tuple_consolidate_types_helper:
*     - empty (returns the accumulated result tuple)
*     - non-empty (folds equal types into a single std::array entry of
*       the right length, leaves a unique type as itself)
*
*   Order of remaining-element preservation is verified for
* DTupleCountAndRemove (the unmatched elements should appear in their
* original relative order in the resulting tuple).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/dtuple_tests_counting.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <array>        // std::array
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./dtuple_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using namespace dtuple_test_types;


//==============================================================================
// 1.  TUPLE_COUNT_TYPE  (compile-time)
//==============================================================================

// empty input - helper's base case
D_STATIC_ASSERT((tuple_count_type<int, std::tuple<>>::value == 0),
                "tuple_count_type<int, std::tuple<>>::value should be 0");

// single-element tuple where head matches
D_STATIC_ASSERT((tuple_count_type<int, std::tuple<int>>::value == 1),
                "tuple_count_type<int, std::tuple<int>>::value should be 1");

// single-element tuple where head does NOT match
D_STATIC_ASSERT((tuple_count_type<char, std::tuple<int>>::value == 0),
                "tuple_count_type<char, std::tuple<int>>::value should be 0");

// multi-element pack-shape - exercises the recursive case
D_STATIC_ASSERT((tuple_count_type<int, int, char, int>::value == 2),
                "tuple_count_type<int, int, char, int>::value should be 2");
D_STATIC_ASSERT((tuple_count_type<int, int, int, int>::value == 3),
                "tuple_count_type<int, int, int, int>::value should be 3");
D_STATIC_ASSERT((tuple_count_type<float, int, char>::value == 0),
                "tuple_count_type<float, int, char>::value should be 0");

// multi-element tuple-shape
D_STATIC_ASSERT(
    (tuple_count_type<int, std::tuple<int, char, int>>::value == 2),
    "tuple_count_type<int, std::tuple<int, char, int>>::value should be 2");
D_STATIC_ASSERT((tuple_count_type<int,
                                  std::tuple<int,
                                             int,
                                             int,
                                             int,
                                             int>>::value == 5),
                "tuple_count_type<int, std::tuple<5 ints>>::value should be 5");
D_STATIC_ASSERT((tuple_count_type<float,
                                  std::tuple<int, char, double>>::value == 0),
                "tuple_count_type<float, std::tuple<int, char, double>>::value "
                "should be 0");

// type identity is strict: cv and ref qualifiers DO change identity
D_STATIC_ASSERT((tuple_count_type<int,
                                  std::tuple<int,
                                             const int,
                                             int&>>::value == 1),
                "tuple_count_type counts only the bare int (cv/ref differ)");
D_STATIC_ASSERT((tuple_count_type<const int,
                                  std::tuple<int, const int, int>>::value == 1),
                "tuple_count_type counts only the const int");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT((tuple_count_type_v<int, std::tuple<int, char, int>> == 2),
                    "tuple_count_type_v: matches ::value");
    D_STATIC_ASSERT((tuple_count_type_v<int, std::tuple<>> == 0),
                    "tuple_count_type_v: empty -> 0");
#endif


//==============================================================================
// 2.  TUPLE_COUNT_AND_REMOVE  (compile-time)
//==============================================================================

// empty input - count 0, filtered tuple empty
D_STATIC_ASSERT((DTupleCountAndRemove<int, std::tuple<>>::value == 0),
                "tuple_count_and_remove<int, std::tuple<>>::value should be 0");
D_STATIC_ASSERT(
    (std::is_same<typename DTupleCountAndRemove<int, std::tuple<>>::type,
                  std::tuple<>>::value),
    "tuple_count_and_remove<int, std::tuple<>>::type should be std::tuple<>");

// no matches in a non-empty input
D_STATIC_ASSERT((DTupleCountAndRemove<float, int, char>::value == 0),
                "tuple_count_and_remove<float, int, char>::value should be 0");
D_STATIC_ASSERT(
    (std::is_same<typename DTupleCountAndRemove<float, int, char>::type,
                  std::tuple<int, char>>::value),
    "tuple_count_and_remove<float, int, char>::type should preserve order int, "
    "char");

// all match
D_STATIC_ASSERT((DTupleCountAndRemove<int, int, int, int>::value == 3),
                "tuple_count_and_remove<int, int, int, int>::value should be "
                "3");
D_STATIC_ASSERT(
    (std::is_same<typename DTupleCountAndRemove<int, int, int, int>::type,
                  std::tuple<>>::value),
    "tuple_count_and_remove<int, int, int, int>::type should be empty");

// mixed - counted matches, kept the rest IN ORDER
D_STATIC_ASSERT((DTupleCountAndRemove<int, int, char, int>::value == 2),
                "tuple_count_and_remove<int, int, char, int>::value should be "
                "2");
D_STATIC_ASSERT(
    (std::is_same<typename DTupleCountAndRemove<int, int, char, int>::type,
                  std::tuple<char>>::value),
    "tuple_count_and_remove<int, int, char, int>::type should be "
    "std::tuple<char>");
D_STATIC_ASSERT((DTupleCountAndRemove<int,
                                      char,
                                      int,
                                      char,
                                      int,
                                      float>::value == 2),
                "tuple_count_and_remove<int, char, int, char, int, "
                "float>::value should be 2");
D_STATIC_ASSERT(
    (std::is_same<typename DTupleCountAndRemove<int,
                                                char,
                                                int,
                                                char,
                                                int,
                                                float>::type,
                  std::tuple<char, char, float>>::value),
    "tuple_count_and_remove<int, char, int, char, int, float>::type should "
    "preserve relative order");

// tuple-shape inputs work identically
D_STATIC_ASSERT((DTupleCountAndRemove<int,
                                      std::tuple<int, char, int>>::value == 2),
                "tuple_count_and_remove tuple-shape value");
D_STATIC_ASSERT(
    (std::is_same<typename DTupleCountAndRemove<int,
                                                std::tuple<int,
                                                           char,
                                                           int>>::type,
                  std::tuple<char>>::value),
    "tuple_count_and_remove tuple-shape type");

// strict type-identity matching - cv- and ref-qualified variants are
// NOT the same as the bare type
D_STATIC_ASSERT((DTupleCountAndRemove<int, int, const int, int&>::value == 1),
                "tuple_count_and_remove<int, ...>: cv/ref variants not "
                "counted");
D_STATIC_ASSERT((std::is_same<typename DTupleCountAndRemove<int,
                                                            int,
                                                            const int,
                                                            int&>::type,
                              std::tuple<const int, int&>>::value),
                "tuple_count_and_remove<int, ...>: cv/ref variants kept in "
                "remainder");

// alias and value-helper consistency
D_STATIC_ASSERT((std::is_same<tuple_count_and_remove_t<int,
                                                       std::tuple<int,
                                                                  char,
                                                                  int>>,
                              std::tuple<char>>::value),
                "tuple_count_and_remove_t: alias");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_STATIC_ASSERT((tuple_count_and_remove_v<int,
                                              std::tuple<int, char, int>> == 2),
                    "tuple_count_and_remove_v: matches ::value");
#endif


//==============================================================================
// 3.  TUPLE_CONSOLIDATE_TYPES  (compile-time)
//==============================================================================

// empty input - helper's empty case
D_STATIC_ASSERT((std::is_same<typename tuple_consolidate_types<>::type,
                              std::tuple<>>::value),
                "tuple_consolidate_types<>::type should be std::tuple<>");
D_STATIC_ASSERT(
    (std::is_same<typename tuple_consolidate_types<std::tuple<>>::type,
                  std::tuple<>>::value),
    "tuple_consolidate_types<std::tuple<>>::type should be std::tuple<>");

// all-unique input - everything stays as its own element
D_STATIC_ASSERT(
    (std::is_same<typename tuple_consolidate_types<int, char, float>::type,
                  std::tuple<int, char, float>>::value),
    "tuple_consolidate_types<int, char, float>::type should be std::tuple<int, "
    "char, float>");
D_STATIC_ASSERT(
    (std::is_same<typename tuple_consolidate_types<std::tuple<int,
                                                              char,
                                                              float>>::type,
                  std::tuple<int, char, float>>::value),
    "tuple_consolidate_types<tuple<int, char, float>>::type should be "
    "std::tuple<int, char, float>");

// single duplicate group - becomes std::array<T, N>
D_STATIC_ASSERT((std::is_same<typename tuple_consolidate_types<int, int>::type,
                              std::tuple<std::array<int, 2>>>::value),
                "tuple_consolidate_types<int, int>::type should be "
                "std::tuple<std::array<int, 2>>");
D_STATIC_ASSERT(
    (std::is_same<typename tuple_consolidate_types<int, int, int>::type,
                  std::tuple<std::array<int, 3>>>::value),
    "tuple_consolidate_types<int, int, int>::type should be "
    "std::tuple<std::array<int, 3>>");

// multiple duplicate groups
D_STATIC_ASSERT(
    (std::is_same<typename tuple_consolidate_types<int, char, int, char>::type,
                  std::tuple<std::array<int, 2>, std::array<char, 2>>>::value),
    "tuple_consolidate_types<int, char, int, char>::type should consolidate "
    "both groups");
D_STATIC_ASSERT((std::is_same<typename tuple_consolidate_types<int,
                                                               char,
                                                               int,
                                                               char,
                                                               int>::type,
                              std::tuple<std::array<int, 3>,
                                         std::array<char, 2>>>::value),
                "tuple_consolidate_types<int, char, int, char, int>::type "
                "should yield std::array<int, 3>, std::array<char, 2>");

// mixed unique + duplicate - order based on first appearance
D_STATIC_ASSERT(
    (std::is_same<typename tuple_consolidate_types<int, char, int, float>::type,
                  std::tuple<std::array<int, 2>, char, float>>::value),
    "tuple_consolidate_types<int, char, int, float>::type should be "
    "std::tuple<std::array<int, 2>, char, float>");
D_STATIC_ASSERT((std::is_same<typename tuple_consolidate_types<float,
                                                               int,
                                                               int,
                                                               char,
                                                               int>::type,
                              std::tuple<float,
                                         std::array<int, 3>,
                                         char>>::value),
                "tuple_consolidate_types<float, int, int, char, int>::type "
                "should be std::tuple<float, std::array<int, 3>, char>");

// alias consistency
D_STATIC_ASSERT((std::is_same<tuple_consolidate_types_t<int, int, char>,
                              std::tuple<std::array<int, 2>, char>>::value),
                "tuple_consolidate_types_t: alias");


//==============================================================================
// 4.  RUNTIME DRIVER
//==============================================================================

/*
dtuple_tests_counting_all
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
dtuple_tests_counting_all()
{
    bool verdict = true;

    // ---- tuple_count_type ----
    record_assertion(verdict,
                     tuple_count_type<int, std::tuple<>>::value == 0,
                     "tuple_count_type: empty input -> 0");
    record_assertion(verdict,
                     tuple_count_type<int, std::tuple<int>>::value == 1,
                     "tuple_count_type: single matching element -> 1");
    record_assertion(verdict,
                     tuple_count_type<char, std::tuple<int>>::value == 0,
                     "tuple_count_type: single non-matching element -> 0");
    record_assertion(verdict,
                     tuple_count_type<int, int, char, int>::value == 2,
                     "tuple_count_type: pack-shape, two matches");
    record_assertion(
        verdict,
        tuple_count_type<int, std::tuple<int, char, int>>::value == 2,
        "tuple_count_type: tuple-shape, two matches");
    record_assertion(
        verdict,
        tuple_count_type<int, std::tuple<int, int, int, int, int>>::value == 5,
        "tuple_count_type: five matches");
    record_assertion(
        verdict,
        tuple_count_type<int, std::tuple<int, const int, int&>>::value == 1,
        "tuple_count_type: cv/ref variants are distinct types");

    // ---- DTupleCountAndRemove ----
    record_assertion(verdict,
                     DTupleCountAndRemove<int, std::tuple<>>::value == 0,
                     "tuple_count_and_remove: empty input count -> 0");
    record_assertion(
        verdict,
        std::is_same<typename DTupleCountAndRemove<int, std::tuple<>>::type,
                     std::tuple<>>::value,
        "tuple_count_and_remove: empty input type -> empty");
    record_assertion(verdict,
                     DTupleCountAndRemove<int, int, char, int>::value == 2,
                     "tuple_count_and_remove: count is 2");
    record_assertion(
        verdict,
        std::is_same<typename DTupleCountAndRemove<int, int, char, int>::type,
                     std::tuple<char>>::value,
        "tuple_count_and_remove: remaining element is char");
    record_assertion(
        verdict,
        std::is_same<typename DTupleCountAndRemove<int,
                                                   char,
                                                   int,
                                                   char,
                                                   int,
                                                   float>::type,
                     std::tuple<char, char, float>>::value,
        "tuple_count_and_remove: preserves relative order of remainder");
    record_assertion(
        verdict,
        DTupleCountAndRemove<int, int, const int, int&>::value == 1,
        "tuple_count_and_remove: cv/ref distinct -> count 1");
    record_assertion(
        verdict,
        std::is_same<tuple_count_and_remove_t<int, std::tuple<int, char, int>>,
                     std::tuple<char>>::value,
        "tuple_count_and_remove_t: alias");

    // ---- tuple_consolidate_types ----
    record_assertion(verdict,
                     std::is_same<typename tuple_consolidate_types<>::type,
                                  std::tuple<>>::value,
                     "tuple_consolidate_types: empty pack -> empty tuple");
    record_assertion(
        verdict,
        std::is_same<typename tuple_consolidate_types<int, char, float>::type,
                     std::tuple<int, char, float>>::value,
        "tuple_consolidate_types: all-unique stays untouched");
    record_assertion(
        verdict,
        std::is_same<typename tuple_consolidate_types<int, int>::type,
                     std::tuple<std::array<int, 2>>>::value,
        "tuple_consolidate_types: two equal types -> std::array<_, 2>");
    record_assertion(
        verdict,
        std::is_same<typename tuple_consolidate_types<int, int, int>::type,
                     std::tuple<std::array<int, 3>>>::value,
        "tuple_consolidate_types: three equal types -> std::array<_, 3>");
    record_assertion(verdict,
                     std::is_same<typename tuple_consolidate_types<int,
                                                                   char,
                                                                   int,
                                                                   char,
                                                                   int>::type,
                                  std::tuple<std::array<int, 3>,
                                             std::array<char, 2>>>::value,
                     "tuple_consolidate_types: two groups consolidated");
    record_assertion(
        verdict,
        std::is_same<typename tuple_consolidate_types<float,
                                                      int,
                                                      int,
                                                      char,
                                                      int>::type,
                     std::tuple<float, std::array<int, 3>, char>>::value,
        "tuple_consolidate_types: order is first-appearance order");
    record_assertion(verdict,
                     std::is_same<tuple_consolidate_types_t<int, int, char>,
                                  std::tuple<std::array<int, 2>, char>>::value,
                     "tuple_consolidate_types_t: alias");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
