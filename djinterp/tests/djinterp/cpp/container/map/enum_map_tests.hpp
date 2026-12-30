/*******************************************************************************
* djinterp [container]                                        enum_map_tests.hpp
*
* Shared header for the enum_map suite: the D_EM_CHECK macro and its routing
* function, the fixture enumeration, the declarations of every section's
* tests, and enum_map_spec(). Each section includes enum_map.hpp itself.
*
*   The section .cpp files that DEFINE these predicates:
*     enum_map_tests_access.cpp - construction, insert, operator[], lookup
*     enum_map_tests_erase.cpp  - the stored type, erase by key and by
*                                 position, erase among other operations
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/map/enum_map_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_CONTAINER_ENUM_MAP_TESTS_
#define DJINTERP_CONTAINER_ENUM_MAP_TESTS_ 1

// std
#include <cstdio>  // std::printf
// djinterp
#include <djinterp/cpp/djinterp.hpp>  // framework root
#ifdef DTEST_SPEC_MODE
#include <djinterp/modules/test/cpp/test_defaults.hpp>  // DModuleSpec (spec)
#endif  // DTEST_SPEC_MODE


// the name ::djinterp::test exists in both faces for the dt alias below
NS_DJINTERP
NS_TEST

NS_END  // test
NS_END  // djinterp

NS_DJINTERP
NS_TESTING

// dt names DTest's entities (djinterp::test).
namespace dt = ::djinterp::test;

// enum_map_check
//   function: routes one D_EM_CHECK evaluation.  Prints the failing
// expression and its location and hands the condition back.
inline
bool
enum_map_check(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d: %s\n",
                    _file,
                    _line,
                    _expression);
    }

    return _condition;
}

// D_EM_CHECK
//   macro: fail the current test - return false from the enclosing predicate -
// unless the condition holds, printing the expression that failed.  Variadic
// so a condition may contain top-level commas.  Unique letters (EM) so
// co-compiled suites never collide on the macro name.
#define D_EM_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!::djinterp::testing::enum_map_check(                             \
                 (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__))            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (0)

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only

// em_colour
//   enum: the fixture key, a scoped enumeration of five values.
enum class em_colour
{
    red,
    green,
    blue,
    cyan,
    black
};

#endif  // !DTEST_SPEC_MODE

// ===========================================================================
// Declarations  (grouped by section file)
// ===========================================================================

// access: enum_map_tests_access.cpp
bool
tests_enum_map_construction();

bool
tests_enum_map_insert();

bool
tests_enum_map_index_operator();

bool
tests_enum_map_lookup();

// erase: enum_map_tests_erase.cpp
bool
tests_enum_map_stored_type();

bool
tests_enum_map_erase_by_key();

bool
tests_enum_map_erase_by_position();

bool
tests_enum_map_erase_then_reuse();

// ===========================================================================
// The spec  (spec mode only)
// ===========================================================================
#ifdef DTEST_SPEC_MODE

// enum_map_spec
//   function: the authoritative description of this suite, one block per
// section file.
inline
dt::DModuleSpec
enum_map_spec()
{
    return dt::DModuleSpec{
        "enum_map",
        "container/map/enum_map.hpp: the map keyed by an enumeration over a "
        "backing, here its default, a vector of DEnumStored pairs.",
        {
            dt::DBlockSpec{
                "access",
                "Building a map and reading it: the constructors, insert in "
                "both forms, operator[] and the lookups.",
                {
                    { "tests_enum_map_construction",
                      "The default, list, range and copy constructors and "
                      "make_enum_map build the entries given, once each.",
                      &tests_enum_map_construction },
                    { "tests_enum_map_insert",
                      "insert(entry) and insert(key, value) add a new key and "
                      "refuse a present one, keeping its value.",
                      &tests_enum_map_insert },
                    { "tests_enum_map_index_operator",
                      "operator[] returns a present key's value and inserts a "
                      "default value for an absent one.",
                      &tests_enum_map_index_operator },
                    { "tests_enum_map_lookup",
                      "find, contains, count and at read the entries by key.",
                      &tests_enum_map_lookup },
                }
            },
            dt::DBlockSpec{
                "erase",
                "The stored type and erasure: the default backing stores an "
                "assignable pair, so erase compiles and closes the gap.",
                {
                    { "tests_enum_map_stored_type",
                      "The default backing stores DEnumStored, std::pair<E, V> "
                      "with a key that is not const, which can be assigned.",
                      &tests_enum_map_stored_type },
                    { "tests_enum_map_erase_by_key",
                      "erase(key) removes a present key and returns 1, returns "
                      "0 for an absent one, and keeps the other entries.",
                      &tests_enum_map_erase_by_key },
                    { "tests_enum_map_erase_by_position",
                      "erase(position) removes the entry there and returns "
                      "the position of the entry after it.",
                      &tests_enum_map_erase_by_position },
                    { "tests_enum_map_erase_then_reuse",
                      "A map erased down to nothing, or cleared, takes the "
                      "same keys again with new values.",
                      &tests_enum_map_erase_then_reuse },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_ENUM_MAP_TESTS_
