/*******************************************************************************
* djinterp [meta]                                     dtuple_tests_modifiers.cpp
*
*   Unit tests for the type-modifier section of dtuple.hpp:
*     - DWrapAll (and the empty / general / explicit-empty
*       specializations) plus wrap_all_t
*     - DToLvalueReference
*     - DToRvalueReference
*     - DToPointer
*     - to_type / to_type_t
*     - tuple_join (and its three-way join_helper specializations:
*       empty tail, tuple head, single-type head)
*
*   Notable edge cases:
*     - DWrapAll<> with the empty pack must yield identity (matches the
*       explicit empty specialization, NOT a re-instantiation hazard).
*     - DToLvalueReference / DToRvalueReference both strip ANY existing
*       reference before re-adding their own.  An incoming rvalue should
*       end up as the new flavor, not stuck at the original.
*     - DToPointer normalizes to EXACTLY one pointer level (strip then
*       re-add).  Calling it on a double-pointer should leave a double-
*       pointer alone, NOT a triple.  Verified below.
*     - tuple_join treats a `std::tuple<>` element by flattening it to
*       no contribution (empty inside the merged pack), and treats a
*       non-tuple element by contributing exactly one type.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/dtuple_tests_modifiers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same, std::add_const, std::add_pointer
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./dtuple_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using namespace dtuple_test_types;


//==============================================================================
// 1.  WRAP_ALL  (compile-time)
//==============================================================================

// empty modifier pack - both the general empty-pack instantiation and
// the explicit `<>` specialization should resolve to identity.
D_STATIC_ASSERT((std::is_same<typename DWrapAll<>::template type<int>,
                              int>::value),
                "wrap_all<>::type<int> should be int (identity)");
D_STATIC_ASSERT((std::is_same<typename DWrapAll<>::template type<alpha>,
                              alpha>::value),
                "wrap_all<>::type<alpha> should be alpha");
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<>::template type<std::tuple<int>>,
                  std::tuple<int>>::value),
    "wrap_all<>::type<std::tuple<int>> should be std::tuple<int>");

// single modifier - one application
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_const>::template type<int>,
                  const int>::value),
    "wrap_all<std::add_const>::type<int> should be const int");
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_pointer>::template type<int>,
                  int*>::value),
    "wrap_all<std::add_pointer>::type<int> should be int*");
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_volatile>::template type<int>,
                  volatile int>::value),
    "wrap_all<std::add_volatile>::type<int> should be volatile int");

// two modifiers - composition is RIGHT-to-LEFT (rightmost is innermost)
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_pointer,
                                    std::add_const>::template type<int>,
                  const int*>::value),
    "wrap_all<add_pointer, add_const>::type<int> should be const int* (const "
    "applied first, then pointer)");
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_const,
                                    std::add_pointer>::template type<int>,
                  int* const>::value),
    "wrap_all<add_const, add_pointer>::type<int> should be int* const (pointer "
    "first, then const)");
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_pointer,
                                    std::add_pointer>::template type<int>,
                  int**>::value),
    "wrap_all<add_pointer, add_pointer>::type<int> should be int** (pointer "
    "twice)");
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_lvalue_reference,
                                    std::add_const>::template type<int>,
                  const int&>::value),
    "wrap_all<add_lvalue_reference, add_const>::type<int> should be const "
    "int&");

// three modifiers - composition continues right-to-left
D_STATIC_ASSERT(
    (std::is_same<typename DWrapAll<std::add_lvalue_reference,
                                    std::add_pointer,
                                    std::add_const>::template type<int>,
                  const int*&>::value),
    "wrap_all<add_lvalue_reference, add_pointer, add_const>::type<int> should "
    "be const int*&");

// wrap_all_t alias
D_STATIC_ASSERT((std::is_same<wrap_all_t<int>, int>::value),
                "wrap_all_t<int> (no modifiers) should be int");
D_STATIC_ASSERT((std::is_same<wrap_all_t<int, std::add_const>,
                              const int>::value),
                "wrap_all_t<int, std::add_const> should be const int");
D_STATIC_ASSERT((std::is_same<wrap_all_t<int, std::add_pointer, std::add_const>,
                              const int*>::value),
                "wrap_all_t<int, add_pointer, add_const> should be const int*");


//==============================================================================
// 2.  TO_LVALUE_REFERENCE  (compile-time)
//==============================================================================

// plain type - becomes an lvalue ref
D_STATIC_ASSERT((std::is_same<typename DToLvalueReference::template type<int>,
                              int&>::value),
                "to_lvalue_reference::type<int> should be int&");
D_STATIC_ASSERT((std::is_same<typename DToLvalueReference::template type<alpha>,
                              alpha&>::value),
                "to_lvalue_reference::type<alpha> should be alpha&");

// already an lvalue ref - stays an lvalue ref
D_STATIC_ASSERT((std::is_same<typename DToLvalueReference::template type<int&>,
                              int&>::value),
                "to_lvalue_reference::type<int&> should be int&");

// rvalue ref - stripped and re-added as lvalue
D_STATIC_ASSERT((std::is_same<typename DToLvalueReference::template type<int&&>,
                              int&>::value),
                "to_lvalue_reference::type<int&&> should be int& (strip "
                "rvalue, add lvalue)");

// cv qualifiers preserved
D_STATIC_ASSERT(
    (std::is_same<typename DToLvalueReference::template type<const int>,
                  const int&>::value),
    "to_lvalue_reference::type<const int> should be const int&");
D_STATIC_ASSERT(
    (std::is_same<typename DToLvalueReference::template type<volatile int>,
                  volatile int&>::value),
    "to_lvalue_reference::type<volatile int> should be volatile int&");

// pointer types - the pointer survives, an ref is added
D_STATIC_ASSERT((std::is_same<typename DToLvalueReference::template type<int*>,
                              int*&>::value),
                "to_lvalue_reference::type<int*> should be int*&");


//==============================================================================
// 3.  TO_RVALUE_REFERENCE  (compile-time)
//==============================================================================

// plain type - becomes an rvalue ref
D_STATIC_ASSERT((std::is_same<typename DToRvalueReference::template type<int>,
                              int&&>::value),
                "to_rvalue_reference::type<int> should be int&&");

// lvalue ref - stripped and re-added as rvalue
D_STATIC_ASSERT((std::is_same<typename DToRvalueReference::template type<int&>,
                              int&&>::value),
                "to_rvalue_reference::type<int&> should be int&& (strip "
                "lvalue, add rvalue)");

// already an rvalue ref - stays
D_STATIC_ASSERT((std::is_same<typename DToRvalueReference::template type<int&&>,
                              int&&>::value),
                "to_rvalue_reference::type<int&&> should be int&&");

// cv preserved
D_STATIC_ASSERT(
    (std::is_same<typename DToRvalueReference::template type<const int>,
                  const int&&>::value),
    "to_rvalue_reference::type<const int> should be const int&&");


//==============================================================================
// 4.  TO_POINTER  (compile-time)
//==============================================================================

// plain type - gets one pointer level
D_STATIC_ASSERT((std::is_same<typename DToPointer::template type<int>,
                              int*>::value),
                "to_pointer::type<int> should be int*");
D_STATIC_ASSERT((std::is_same<typename DToPointer::template type<alpha>,
                              alpha*>::value),
                "to_pointer::type<alpha> should be alpha*");

// already a pointer - strip then re-add -> same single-pointer
D_STATIC_ASSERT((std::is_same<typename DToPointer::template type<int*>,
                              int*>::value),
                "to_pointer::type<int*> should be int* (normalize, not stack)");

// double pointer - strip one level then re-add -> double pointer
D_STATIC_ASSERT((std::is_same<typename DToPointer::template type<int**>,
                              int**>::value),
                "to_pointer::type<int**> should be int** (one strip, one add)");

// cv-qualified type - the cv survives (remove_pointer is a no-op,
// then add_pointer wraps)
D_STATIC_ASSERT((std::is_same<typename DToPointer::template type<const int>,
                              const int*>::value),
                "to_pointer::type<const int> should be const int*");

// pointer-to-cv - strip strips the cv pointer, add re-adds without cv
// (the cv was on the POINTER, not the pointee, so remove_pointer drops
// the pointer entirely; add_pointer makes a fresh non-cv pointer to int)
D_STATIC_ASSERT((std::is_same<typename DToPointer::template type<int* const>,
                              int*>::value),
                "to_pointer::type<int* const> should be int* (cv was on "
                "pointer, dropped by remove)");


//==============================================================================
// 5.  TO_TYPE  (compile-time)
//==============================================================================

// identity wrapper - the type is exposed verbatim
D_STATIC_ASSERT((std::is_same<typename to_type<int>::type, int>::value),
                "to_type<int>::type should be int");
D_STATIC_ASSERT((std::is_same<typename to_type<const int&>::type,
                              const int&>::value),
                "to_type<const int&>::type should preserve cv and ref");
D_STATIC_ASSERT(
    (std::is_same<typename to_type<std::tuple<int, char>>::type,
                  std::tuple<int, char>>::value),
    "to_type<std::tuple<int, char>>::type should be std::tuple<int, char>");
D_STATIC_ASSERT((std::is_same<typename to_type<void>::type, void>::value),
                "to_type<void>::type should be void");

// alias consistency
D_STATIC_ASSERT((std::is_same<to_type_t<int>, int>::value),
                "to_type_t<int> should be int");
D_STATIC_ASSERT((std::is_same<to_type_t<volatile int*>, volatile int*>::value),
                "to_type_t<volatile int*> should be volatile int*");


//==============================================================================
// 6.  TUPLE_JOIN  (compile-time)
//==============================================================================

// empty pack of tuples - the helper's empty-tail base case
D_STATIC_ASSERT((std::is_same<typename tuple_join<>::type,
                              std::tuple<>>::value),
                "tuple_join<>::type should be std::tuple<>");

// single non-tuple arg - the helper's single-type-head specialization
D_STATIC_ASSERT((std::is_same<typename tuple_join<int>::type,
                              std::tuple<int>>::value),
                "tuple_join<int>::type should be std::tuple<int>");
D_STATIC_ASSERT((std::is_same<typename tuple_join<alpha>::type,
                              std::tuple<alpha>>::value),
                "tuple_join<alpha>::type should be std::tuple<alpha>");

// single tuple arg - the helper's tuple-head specialization
D_STATIC_ASSERT((std::is_same<typename tuple_join<std::tuple<>>::type,
                              std::tuple<>>::value),
                "tuple_join<std::tuple<>>::type should be std::tuple<>");
D_STATIC_ASSERT((std::is_same<typename tuple_join<std::tuple<int>>::type,
                              std::tuple<int>>::value),
                "tuple_join<std::tuple<int>>::type should be std::tuple<int>");
D_STATIC_ASSERT(
    (std::is_same<typename tuple_join<std::tuple<int, char>>::type,
                  std::tuple<int, char>>::value),
    "tuple_join<std::tuple<int, char>>::type should be std::tuple<int, char>");

// multiple non-tuple args
D_STATIC_ASSERT((std::is_same<typename tuple_join<int, char>::type,
                              std::tuple<int, char>>::value),
                "tuple_join<int, char>::type should be std::tuple<int, char>");
D_STATIC_ASSERT((std::is_same<typename tuple_join<int, char, float>::type,
                              std::tuple<int, char, float>>::value),
                "tuple_join<int, char, float>::type should be std::tuple<int, "
                "char, float>");

// two tuples - concatenated
D_STATIC_ASSERT((std::is_same<typename tuple_join<std::tuple<int>,
                                                  std::tuple<char>>::type,
                              std::tuple<int, char>>::value),
                "tuple_join<std::tuple<int>, std::tuple<char>>::type should be "
                "std::tuple<int, char>");
D_STATIC_ASSERT((std::is_same<typename tuple_join<std::tuple<int, char>,
                                                   std::tuple<float,
                                                              double>>::type,
                              std::tuple<int, char, float, double>>::value),
                "tuple_join<std::tuple<int, char>, std::tuple<float, "
                "double>>::type should concat");

// three tuples
D_STATIC_ASSERT((std::is_same<typename tuple_join<std::tuple<int>,
                                                   std::tuple<char>,
                                                   std::tuple<float>>::type,
                              std::tuple<int, char, float>>::value),
                "tuple_join<std::tuple<int>, std::tuple<char>, "
                "std::tuple<float>>::type should concat all three");

// mixed tuple / non-tuple args - non-tuples contribute one element
D_STATIC_ASSERT(
    (std::is_same<typename tuple_join<std::tuple<int>, char>::type,
                  std::tuple<int, char>>::value),
    "tuple_join<std::tuple<int>, char>::type should append the non-tuple");
D_STATIC_ASSERT(
    (std::is_same<typename tuple_join<int, std::tuple<char>>::type,
                  std::tuple<int, char>>::value),
    "tuple_join<int, std::tuple<char>>::type should prepend the non-tuple");
D_STATIC_ASSERT(
    (std::is_same<typename tuple_join<int, std::tuple<char>, float>::type,
                  std::tuple<int, char, float>>::value),
    "tuple_join<int, std::tuple<char>, float>::type should preserve "
    "interleaving");

// empty tuples in the mix contribute nothing
D_STATIC_ASSERT((std::is_same<typename tuple_join<std::tuple<>,
                                                  std::tuple<int>>::type,
                              std::tuple<int>>::value),
                "tuple_join<std::tuple<>, std::tuple<int>>::type should drop "
                "the empty tuple");
D_STATIC_ASSERT((std::is_same<typename tuple_join<std::tuple<int>,
                                                  std::tuple<>>::type,
                              std::tuple<int>>::value),
                "tuple_join<std::tuple<int>, std::tuple<>>::type should drop "
                "the empty tuple");
D_STATIC_ASSERT(
    (std::is_same<typename tuple_join<std::tuple<>, std::tuple<>>::type,
                  std::tuple<>>::value),
    "tuple_join<std::tuple<>, std::tuple<>>::type should be empty");

// deeply-nested tuples are NOT flattened recursively - join goes one
// level deep only
D_STATIC_ASSERT(
    (std::is_same<typename tuple_join<std::tuple<std::tuple<int>>>::type,
                  std::tuple<std::tuple<int>>>::value),
    "tuple_join<std::tuple<std::tuple<int>>>::type should keep inner nesting");


//==============================================================================
// 7.  RUNTIME DRIVER
//==============================================================================

/*
dtuple_tests_modifiers_all
  What the static assertions above say, again at run time, each under a label
of its own.
*/
bool
dtuple_tests_modifiers_all()
{
    bool verdict = true;

    // ---- DWrapAll ----
    record_assertion(
        verdict,
        std::is_same<typename DWrapAll<>::template type<int>, int>::value,
        "wrap_all: empty pack -> identity");
    record_assertion(
        verdict,
        std::is_same<typename DWrapAll<std::add_const>::template type<int>,
                     const int>::value,
        "wrap_all: single add_const");
    record_assertion(
        verdict,
        std::is_same<typename DWrapAll<std::add_pointer,
                                       std::add_const>::template type<int>,
                     const int*>::value,
        "wrap_all: add_pointer/add_const composes right-to-left");
    record_assertion(
        verdict,
        std::is_same<typename DWrapAll<std::add_pointer,
                                       std::add_pointer>::template type<int>,
                     int**>::value,
        "wrap_all: add_pointer twice -> int**");
    record_assertion(
        verdict,
        std::is_same<wrap_all_t<int, std::add_const>, const int>::value,
        "wrap_all_t: alias consistent");

    // ---- DToLvalueReference ----
    record_assertion(
        verdict,
        std::is_same<typename DToLvalueReference::template type<int>,
                     int&>::value,
        "to_lvalue_reference: int -> int&");
    record_assertion(
        verdict,
        std::is_same<typename DToLvalueReference::template type<int&&>,
                     int&>::value,
        "to_lvalue_reference: rvalue -> lvalue");
    record_assertion(
        verdict,
        std::is_same<typename DToLvalueReference::template type<const int>,
                     const int&>::value,
        "to_lvalue_reference: preserves const");

    // ---- DToRvalueReference ----
    record_assertion(
        verdict,
        std::is_same<typename DToRvalueReference::template type<int>,
                     int&&>::value,
        "to_rvalue_reference: int -> int&&");
    record_assertion(
        verdict,
        std::is_same<typename DToRvalueReference::template type<int&>,
                     int&&>::value,
        "to_rvalue_reference: lvalue -> rvalue");
    record_assertion(
        verdict,
        std::is_same<typename DToRvalueReference::template type<int&&>,
                     int&&>::value,
        "to_rvalue_reference: rvalue stays rvalue");

    // ---- DToPointer ----
    record_assertion(
        verdict,
        std::is_same<typename DToPointer::template type<int>, int*>::value,
        "to_pointer: int -> int*");
    record_assertion(
        verdict,
        std::is_same<typename DToPointer::template type<int*>, int*>::value,
        "to_pointer: int* normalized");
    record_assertion(
        verdict,
        std::is_same<typename DToPointer::template type<int**>, int**>::value,
        "to_pointer: int** normalized to int**");

    // ---- to_type ----
    record_assertion(verdict,
                     std::is_same<typename to_type<int>::type, int>::value,
                     "to_type: int -> int");
    record_assertion(
        verdict,
        std::is_same<typename to_type<const int&>::type, const int&>::value,
        "to_type: preserves cv + ref");
    record_assertion(
        verdict,
        std::is_same<to_type_t<volatile int*>, volatile int*>::value,
        "to_type_t: alias preserves cv + pointer");

    // ---- tuple_join ----
    record_assertion(
        verdict,
        std::is_same<typename tuple_join<>::type, std::tuple<>>::value,
        "tuple_join: empty pack -> std::tuple<>");
    record_assertion(
        verdict,
        std::is_same<typename tuple_join<int>::type, std::tuple<int>>::value,
        "tuple_join: single non-tuple wraps");
    record_assertion(verdict,
                     std::is_same<typename tuple_join<std::tuple<int>>::type,
                                  std::tuple<int>>::value,
                     "tuple_join: single tuple unwrapped to itself");
    record_assertion(verdict,
                     std::is_same<typename tuple_join<std::tuple<int>,
                                                      std::tuple<char>>::type,
                                  std::tuple<int, char>>::value,
                     "tuple_join: two tuples concat");
    record_assertion(
        verdict,
        std::is_same<typename tuple_join<std::tuple<int>, char>::type,
                     std::tuple<int, char>>::value,
        "tuple_join: tuple + non-tuple appends");
    record_assertion(
        verdict,
        std::is_same<typename tuple_join<int, std::tuple<char>>::type,
                     std::tuple<int, char>>::value,
        "tuple_join: non-tuple + tuple prepends");
    record_assertion(
        verdict,
        std::is_same<typename tuple_join<std::tuple<>, std::tuple<int>>::type,
                     std::tuple<int>>::value,
        "tuple_join: empty tuple contributes nothing");
    record_assertion(
        verdict,
        std::is_same<typename tuple_join<std::tuple<int>, std::tuple<char>,
                                          std::tuple<float>>::type,
                     std::tuple<int, char, float>>::value,
        "tuple_join: three tuples concat");
    record_assertion(
        verdict,
        std::is_same<typename tuple_join<std::tuple<std::tuple<int>>>::type,
                     std::tuple<std::tuple<int>>>::value,
        "tuple_join: nested tuple is NOT flattened recursively");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
