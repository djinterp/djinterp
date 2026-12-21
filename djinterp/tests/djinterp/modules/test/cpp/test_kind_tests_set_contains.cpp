/*******************************************************************************
* djinterp [test]                               test_kind_tests_set_contains.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_kind_tests_set_contains.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.23
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstdint>      // unused here
#include <type_traits>  // unused here
// djinterp
#include "test_kind_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

using namespace ::djinterp::test;

///////////////////////////////////////////////////////////////////////////////
///   compile-time invariants - III. contains dispatch selector              ///
///////////////////////////////////////////////////////////////////////////////

// the trait that selects the dispatch: DIdSet exposes contains(), DIdSetNc
// does not - so both private m_contains overloads are reachable
static_assert(::djinterp::test::internal::has_set_contains<DIdSet>::value,
              "id_set must expose a native contains()");
static_assert(!::djinterp::test::internal::has_set_contains<DIdSetNc>::value,
              "id_set_nc must NOT expose contains()");

///////////////////////////////////////////////////////////////////////////////
///   runtime tests - III. contains + dispatch                               ///
///////////////////////////////////////////////////////////////////////////////

/*
tests_set_contains_native
  Verifies contains() over a container that has a native contains().
  Tests the following:
  - this routes through the native-contains dispatch branch
  - a present key returns true, an absent key returns false
*/
bool tests_set_contains_native()
{
    bool ok = true;

    DTestKindSet<DIdSet> ks;       // DIdSet HAS contains() -> true_type branch
    ks.insert(1);
    ks.insert(2);

    ok = D_TK_CHECK(ks.contains(1))      && ok;
    ok = D_TK_CHECK(ks.contains(2))      && ok;
    ok = D_TK_CHECK(!ks.contains(3))     && ok;
    ok = D_TK_CHECK(!ks.contains(-1))    && ok;

    // tracks erasure
    ks.erase(1);
    ok = D_TK_CHECK(!ks.contains(1))     && ok;

    return ok;
}

/*
tests_set_contains_fallback
  Verifies contains() over a container that lacks a native contains().
  Tests the following:
  - this routes through the find()-based fallback dispatch branch
  - a present key returns true, an absent key returns false
  - the result matches find() != end() on the same wrapper
*/
bool tests_set_contains_fallback()
{
    bool ok = true;

    DTestKindSet<DIdSetNc> ks;    // no contains() -> false_type branch
    ks.insert(10);
    ks.insert(20);

    ok = D_TK_CHECK(ks.contains(10))   && ok;
    ok = D_TK_CHECK(ks.contains(20))   && ok;
    ok = D_TK_CHECK(!ks.contains(30))  && ok;

    // agrees with the find()-based definition it falls back to
    ok = D_TK_CHECK(ks.contains(10) == (ks.find(10) != ks.end())) && ok;
    ok = D_TK_CHECK(ks.contains(30) == (ks.find(30) != ks.end())) && ok;

    ks.erase(10);
    ok = D_TK_CHECK(!ks.contains(10))  && ok;

    return ok;
}

/*
tests_set_contains_detection
  Verifies the has_set_contains trait that selects the dispatch.
  Tests the following:
  - it is true for the contains-bearing container and false for the other
*/
bool tests_set_contains_detection()
{
    bool ok = true;

    ok = D_TK_CHECK(::djinterp::test::internal::has_set_contains<DIdSet>::value)
         && ok;
    ok = D_TK_CHECK(
        !::djinterp::test::internal::has_set_contains<DIdSetNc>::value)
         && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
