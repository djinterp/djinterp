/*******************************************************************************
* djinterp [test]                                  test_object_tests_aliases.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_object_tests_aliases.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.23
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstdint>      // std::uint8_t
#include <string>       // unused here
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "test_object_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

using namespace ::djinterp::test;

///////////////////////////////////////////////////////////////////////////////
///   compile-time invariants - convenience aliases                          ///
///////////////////////////////////////////////////////////////////////////////

// DBasicTest is exactly DTestObject<> and every equivalent spelling of it
static_assert(std::is_same<DBasicTest, DTestObject<> >::value, "");
static_assert(std::is_same<DBasicTest, DTestObject<std::uint8_t> >::value, "");
static_assert(std::is_same<DBasicTest,
                  DTestObject<std::uint8_t, DTestMetadata> >::value, "");

// DTaggedTest is exactly the uint8 / vector<int32> instantiation
static_assert(std::is_same<DTaggedTest,
                  DTestObject<std::uint8_t,
                              std::vector<std::int32_t> > >::value,
              "");
static_assert(std::is_same<DTaggedTest::metadata_container_type,
                           std::vector<std::int32_t> >::value, "");
static_assert(std::is_same<DTaggedTest::metadata_type, std::int32_t>::value,
              "");

///////////////////////////////////////////////////////////////////////////////
///   runtime tests - convenience aliases                                    ///
///////////////////////////////////////////////////////////////////////////////

/*
tests_basic_test
  Verifies the default test-object alias.
  Tests the following:
  - it is the same type as DTestObject<> and its equivalent spellings
  - it exposes uint8 status and the DTestMetadata key/value container
  - a representative lifecycle works: build, evaluate, name, query
*/
bool tests_basic_test()
{
    bool ok = true;

    ok = D_TO_CHECK(std::is_same<DBasicTest, DTestObject<> >::value) && ok;
    ok = D_TO_CHECK(std::is_same<DBasicTest::status_type,
                                 std::uint8_t>::value) && ok;
    ok = D_TO_CHECK(std::is_same<DBasicTest::metadata_container_type,
                                 DTestMetadata>::value) && ok;

    // representative lifecycle
    DBasicTest t(42, true);
    t.metadata().set("name", "my test");
    ok = D_TO_CHECK(t.type_id() == 42)                    && ok;
    ok = D_TO_CHECK(t.passed())                           && ok;
    ok = D_TO_CHECK(t.metadata().get("name") == "my test") && ok;

    return ok;
}

/*
tests_tagged_test
  Verifies the integer-tag test-object alias.
  Tests the following:
  - it is the uint8 / vector<int32> instantiation with int32 rows
  - tags can be appended through the metadata accessor and read back
  - the verdict machinery behaves exactly as for DBasicTest
*/
bool tests_tagged_test()
{
    bool ok = true;

    ok = D_TO_CHECK(std::is_same<DTaggedTest,
                    DTestObject<std::uint8_t,
                                std::vector<std::int32_t> > >::value) && ok;
    ok = D_TO_CHECK(std::is_same<DTaggedTest::metadata_type,
                                 std::int32_t>::value) && ok;

    DTaggedTest t(3);
    ok = D_TO_CHECK(t.type_id() == 3)                         && ok;
    ok = D_TO_CHECK(t.status() == DTaggedTest::status_pending) && ok;
    ok = D_TO_CHECK(t.metadata().size() == 0u)               && ok;

    t.metadata().push_back(100);
    t.metadata().push_back(-5);
    t.evaluate(true);

    ok = D_TO_CHECK(t.metadata().size() == 2u) && ok;
    ok = D_TO_CHECK(t.metadata()[0] == 100)    && ok;
    ok = D_TO_CHECK(t.metadata()[1] == -5)     && ok;
    ok = D_TO_CHECK(t.passed())                && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
