/*******************************************************************************
* djinterp [test]                                  test_object_tests_factory.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_object_tests_factory.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.23
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstdint>      // INT32_MAX
#include <string>       // unused here
#include <type_traits>  // std::is_same
// djinterp
#include "test_object_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

using namespace ::djinterp::test;

///////////////////////////////////////////////////////////////////////////////
///   compile-time invariants - factory functions                           ///
///////////////////////////////////////////////////////////////////////////////

// make_test and the unnamed make_interior are noexcept; the named overload is
// not (storing a metadata entry may allocate)
static_assert(noexcept(make_test(DTestTypeId(0), true)),
              "make_test must be noexcept");
static_assert(noexcept(make_interior(DTestTypeId(0))),
              "unnamed make_interior must be noexcept");
static_assert(!noexcept(make_interior(DTestTypeId(0), "x")),
              "named make_interior must not be noexcept");

// all three yield a DBasicTest
static_assert(std::is_same<decltype(make_test(DTestTypeId(0), true)),
                           DBasicTest>::value, "");
static_assert(std::is_same<decltype(make_interior(DTestTypeId(0))),
                           DBasicTest>::value, "");
static_assert(std::is_same<
                  decltype(make_interior(DTestTypeId(0), "x")),
                  DBasicTest>::value, "");

///////////////////////////////////////////////////////////////////////////////
///   runtime tests - factory functions                                      ///
///////////////////////////////////////////////////////////////////////////////

/*
tests_make_test
  Verifies make_test().
  Tests the following:
  - the returned object carries the supplied type id and result
  - a true result is passed, a false result is failed
  - no deferred callable is attached and the metadata starts empty
  - the full signed type-id range is accepted
*/
bool tests_make_test()
{
    bool ok = true;

    DBasicTest pass = make_test(5, true);
    ok = D_TO_CHECK(pass.type_id() == 5)                && ok;
    ok = D_TO_CHECK(pass.result() == true)              && ok;
    ok = D_TO_CHECK(pass.passed())                      && ok;
    ok = D_TO_CHECK(pass.callable_id() == k_no_callable) && ok;
    ok = D_TO_CHECK(pass.metadata().size() == 0u)       && ok;

    DBasicTest fail = make_test(6, false);
    ok = D_TO_CHECK(fail.type_id() == 6) && ok;
    ok = D_TO_CHECK(fail.failed())       && ok;

    // extremes
    ok = D_TO_CHECK(make_test(INT32_MIN, true).type_id()  == INT32_MIN) && ok;
    ok = D_TO_CHECK(make_test(INT32_MAX, false).type_id() == INT32_MAX) && ok;

    return ok;
}

/*
tests_make_interior
  Verifies the unnamed make_interior().
  Tests the following:
  - the returned object is pending with the supplied type id
  - its result is false and no deferred callable is attached
  - the metadata container starts empty
*/
bool tests_make_interior()
{
    bool ok = true;

    DBasicTest t = make_interior(7);
    ok = D_TO_CHECK(t.type_id() == 7)                         && ok;
    ok = D_TO_CHECK(t.status() == DBasicTest::status_pending) && ok;
    ok = D_TO_CHECK(t.result() == false)                      && ok;
    ok = D_TO_CHECK(t.passed() == false)                      && ok;
    ok = D_TO_CHECK(t.failed() == false)                      && ok;
    ok = D_TO_CHECK(t.callable_id() == k_no_callable)         && ok;
    ok = D_TO_CHECK(t.metadata().size() == 0u)                && ok;

    return ok;
}

/*
tests_make_interior_named
  Verifies the named make_interior().
  Tests the following:
  - a non-null name is stored under the "name" metadata key (the store branch)
  - a null name leaves the metadata empty (the skip branch)
  - an empty-string name is still non-null, so it is stored (and reads back "")
  - the object is otherwise a pending interior of the supplied type
*/
bool tests_make_interior_named()
{
    bool ok = true;

    // non-null name -> stored
    {
        DBasicTest t = make_interior(8, "node");
        ok = D_TO_CHECK(t.type_id() == 8)                         && ok;
        ok = D_TO_CHECK(t.status() == DBasicTest::status_pending) && ok;
        ok = D_TO_CHECK(t.metadata().size() == 1u)               && ok;
        ok = D_TO_CHECK(t.metadata().get("name") == "node")      && ok;
    }

    // null name -> nothing stored (skip branch)
    {
        DBasicTest t = make_interior(9, nullptr);
        ok = D_TO_CHECK(t.type_id() == 9)                         && ok;
        ok = D_TO_CHECK(t.status() == DBasicTest::status_pending) && ok;
        ok = D_TO_CHECK(t.metadata().size() == 0u)               && ok;
        ok = D_TO_CHECK(t.metadata().contains("name") == false)  && ok;
    }

    // empty-string name is non-null -> stored, reads back empty
    {
        DBasicTest t = make_interior(10, "");
        ok = D_TO_CHECK(t.metadata().contains("name"))    && ok;
        ok = D_TO_CHECK(t.metadata().get("name") == "")   && ok;
    }

    return ok;
}

NS_END  // testing
NS_END  // djinterp
