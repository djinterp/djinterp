/*******************************************************************************
* djinterp [test]                                   test_common_tests_status.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_common_tests_status.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.22
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_enum
// djinterp
#include "test_common_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

using namespace ::djinterp::test;

///////////////////////////////////////////////////////////////////////////////
///   compile-time invariants - II. STATUS CLASSIFICATION                    ///
///////////////////////////////////////////////////////////////////////////////

static_assert(std::is_enum<DTestStatus>::value,
              "DTestStatus must be an enumeration");
static_assert(!std::is_convertible<DTestStatus, int>::value,
              "DTestStatus must be scoped (no implicit conversion to int)");
static_assert(std::is_same<std::underlying_type<DTestStatus>::type, int>::value,
              "DTestStatus underlying type must default to int");
static_assert(sizeof(DTestStatus) == sizeof(int),
              "DTestStatus must be the size of its int underlying type");

// enumerator values are fixed by the public contract
static_assert(static_cast<int>(DTestStatus::passed)  == 0, "passed  == 0");
static_assert(static_cast<int>(DTestStatus::failed)  == 1, "failed  == 1");
static_assert(static_cast<int>(DTestStatus::skipped) == 2, "skipped == 2");
static_assert(static_cast<int>(DTestStatus::pending) == 3, "pending == 3");
static_assert(static_cast<int>(DTestStatus::error)   == 4, "error   == 4");

// value-initialization yields the zero enumerator (passed)
static_assert(static_cast<int>(DTestStatus{}) == 0,
              "value-initialized DTestStatus must be passed (0)");

// declaration order is a strict ascending ranking
static_assert(DTestStatus::passed  < DTestStatus::failed,  "");
static_assert(DTestStatus::failed  < DTestStatus::skipped, "");
static_assert(DTestStatus::skipped < DTestStatus::pending, "");
static_assert(DTestStatus::pending < DTestStatus::error,   "");

///////////////////////////////////////////////////////////////////////////////
///   runtime tests - II. STATUS CLASSIFICATION                              ///
///////////////////////////////////////////////////////////////////////////////

namespace
{
    // classify
    //   helper: maps every named status through a switch so the enumerators
    // are exercised as case labels; returns -1 for any unnamed value.
    int classify(
        DTestStatus _status
    )
    {
        switch (_status)
        {
            case DTestStatus::passed:  return 100;
            case DTestStatus::failed:  return 101;
            case DTestStatus::skipped: return 102;
            case DTestStatus::pending: return 103;
            case DTestStatus::error:   return 104;
        }

        return -1;
    }
}  // namespace

/*
tests_test_status
  Verifies the scoped status enumeration.
  Tests the following:
  - enum / scoped classification, int underlying type, and size
  - each named enumerator carries its contracted integer value
  - all five enumerators are mutually distinct
  - declaration order forms a strict ascending ranking
  - bidirectional round-trip between status and its underlying integer
  - value-initialization produces passed
  - an unnamed in-range value equals none of the named enumerators
  - copy and assignment preserve and isolate values
  - enumerators are usable as switch case labels
*/
bool tests_test_status()
{
    bool ok = true;

    const DTestStatus all[] = {
        DTestStatus::passed,
        DTestStatus::failed,
        DTestStatus::skipped,
        DTestStatus::pending,
        DTestStatus::error
    };
    const std::size_t count = sizeof(all) / sizeof(all[0]);

    // classification
    ok = D_TC_CHECK(std::is_enum<DTestStatus>::value)              && ok;
    ok = D_TC_CHECK(!std::is_convertible<DTestStatus, int>::value) && ok;
    ok = D_TC_CHECK(std::is_same<std::underlying_type<DTestStatus>::type,
                                 int>::value)                      && ok;
    ok = D_TC_CHECK(sizeof(DTestStatus) == sizeof(int))           && ok;

    // contracted enumerator values
    ok = D_TC_CHECK(static_cast<int>(DTestStatus::passed)  == 0) && ok;
    ok = D_TC_CHECK(static_cast<int>(DTestStatus::failed)  == 1) && ok;
    ok = D_TC_CHECK(static_cast<int>(DTestStatus::skipped) == 2) && ok;
    ok = D_TC_CHECK(static_cast<int>(DTestStatus::pending) == 3) && ok;
    ok = D_TC_CHECK(static_cast<int>(DTestStatus::error)   == 4) && ok;

    // mutual distinctness (all C(5,2) pairs)
    for (std::size_t i = 0; i < count; ++i)
    {
        for (std::size_t j = i + 1; j < count; ++j)
        {
            ok = D_TC_CHECK(all[i] != all[j]) && ok;
        }
    }

    // strict ascending ranking, by both the operator and the underlying value
    for (std::size_t i = 0; i + 1 < count; ++i)
    {
        ok = D_TC_CHECK(all[i] < all[i + 1]) && ok;
        ok = D_TC_CHECK(static_cast<int>(all[i])
                            < static_cast<int>(all[i + 1])) && ok;
    }

    // bidirectional round-trip: status -> int -> status, for every value
    for (std::size_t i = 0; i < count; ++i)
    {
        int as_int = static_cast<int>(all[i]);
        ok = D_TC_CHECK(static_cast<DTestStatus>(as_int) == all[i]) && ok;
    }
    for (int v = 0; v <= 4; ++v)
    {
        ok = D_TC_CHECK(static_cast<int>(static_cast<DTestStatus>(v)) == v)
             && ok;
    }

    // named round-trip from the integer side
    ok = D_TC_CHECK(static_cast<DTestStatus>(0) == DTestStatus::passed)  && ok;
    ok = D_TC_CHECK(static_cast<DTestStatus>(1) == DTestStatus::failed)  && ok;
    ok = D_TC_CHECK(static_cast<DTestStatus>(2) == DTestStatus::skipped) && ok;
    ok = D_TC_CHECK(static_cast<DTestStatus>(3) == DTestStatus::pending) && ok;
    ok = D_TC_CHECK(static_cast<DTestStatus>(4) == DTestStatus::error)   && ok;

    // value-initialization -> passed
    {
        DTestStatus def{};
        ok = D_TC_CHECK(def == DTestStatus::passed)    && ok;
        ok = D_TC_CHECK(static_cast<int>(def) == 0)    && ok;
    }

    // an unnamed but in-range value matches none of the named enumerators
    {
        DTestStatus unnamed = static_cast<DTestStatus>(99);
        for (std::size_t i = 0; i < count; ++i)
        {
            ok = D_TC_CHECK(unnamed != all[i]) && ok;
        }
    }

    // copy & assignment preserve the source and isolate the destination
    {
        DTestStatus source = DTestStatus::skipped;
        DTestStatus copy   = source;
        ok = D_TC_CHECK(copy == DTestStatus::skipped) && ok;

        copy = DTestStatus::error;
        ok = D_TC_CHECK(copy   == DTestStatus::error)   && ok;
        ok = D_TC_CHECK(source == DTestStatus::skipped) && ok;
    }

    // enumerators function as switch case labels
    ok = D_TC_CHECK(classify(DTestStatus::passed)  == 100) && ok;
    ok = D_TC_CHECK(classify(DTestStatus::failed)  == 101) && ok;
    ok = D_TC_CHECK(classify(DTestStatus::skipped) == 102) && ok;
    ok = D_TC_CHECK(classify(DTestStatus::pending) == 103) && ok;
    ok = D_TC_CHECK(classify(DTestStatus::error)   == 104) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
