/*******************************************************************************
* djinterp [functional]                            bifunctor_tests_instances.cpp
*
*   Section 3 of the bifunctor.hpp suite: the two shipped instances, std::pair
* and DKvPair, exercised specifically.  Covers each instance's bimap called
* directly on its trait (in isolation from the generic wrapper), the instance
* markers (is_specialized / first_type / second_type), the result-type
* construction (std::pair via make_pair; DKvPair rebuilt over the mapped types),
* and - for DKvPair - its two relations: mapping the value keeps key_eq and
* breaks ==, which compares key and value, while mapping the key breaks both.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/bifunctor_tests_instances.cpp
* link(s):   TBA
* author(s): djinterp DTest suite                            created: 2026.07.07
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <utility>      // std::pair, std::make_pair
// djinterp
#include "bifunctor_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace dt = ::djinterp::test;

///////////////////////////////////////////////////////////////////////////////
///                std::pair INSTANCE                                        ///
///////////////////////////////////////////////////////////////////////////////

/*
tests_pair_direct_bimap
  Tests the following:
  - the std::pair instance's bimap, called directly on the trait, maps both
    components.
*/
static
bool
tests_pair_direct_bimap()
{
    const std::pair<int, int> r =
        ::djinterp::bifunctor_traits< std::pair<int, int> >::bimap(
            std::pair<int, int>(3,
                                4),
            DDblInt(),
            DIncInt());

    return (r == std::make_pair(6,
                                5));
}

/*
tests_pair_direct_result_type
  Tests the following:
  - the std::pair instance builds a std::pair over the mapped (decayed) types.
*/
static
bool
tests_pair_direct_result_type()
{
    return std::is_same<
        decltype(::djinterp::bifunctor_traits< std::pair<int, int> >::bimap(
                     std::pair<int, int>(1,
                                         2),
                     DShowInt(),
                     DRealInt())),
        std::pair<std::string, double> >::value;
}

/*
tests_pair_markers
  Tests the following:
  - the std::pair instance publishes is_specialized == true_type and the two
    parameter types.
*/
static
bool
tests_pair_markers()
{
    const bool specialized =
        ::djinterp::bifunctor_traits< std::pair<int,
                                                char> >::is_specialized::value;

    const bool first_ok =
        std::is_same<
            ::djinterp::bifunctor_traits< std::pair<int, char> >::first_type,
            int >::value;

    const bool second_ok =
        std::is_same<
            ::djinterp::bifunctor_traits< std::pair<int, char> >::second_type,
            char >::value;

    return ( (specialized)  &&
             (first_ok)     &&
             (second_ok) );
}

///////////////////////////////////////////////////////////////////////////////
///                DKvPair INSTANCE                                          ///
///////////////////////////////////////////////////////////////////////////////

/*
tests_kv_direct_bimap
  Tests the following:
  - the DKvPair instance's bimap, called directly on the trait, maps both key
    and value (field-level check).
*/
static
bool
tests_kv_direct_bimap()
{
    const ::djinterp::DKvPair<int, int> r =
        ::djinterp::bifunctor_traits< ::djinterp::DKvPair<int, int> >::bimap(
            ::djinterp::DKvPair<int, int>(3,
                                          4),
            DDblInt(),
            DIncInt());

    return ( (r.key == 6) &&
             (r.value == 5) );
}

/*
tests_kv_direct_result_type
  Tests the following:
  - the DKvPair instance rebuilds a DKvPair over the mapped (decayed) types.
*/
static
bool
tests_kv_direct_result_type()
{
    return std::is_same<
        decltype(::djinterp::bifunctor_traits< ::djinterp::DKvPair<int, int> >::bimap(
                     ::djinterp::DKvPair<int, int>(1,
                                                   2),
                     DShowInt(),
                     DRealInt())),
        ::djinterp::DKvPair<std::string, double> >::value;
}

/*
tests_kv_markers
  Tests the following:
  - the DKvPair instance publishes is_specialized == true_type and the two
    parameter types.
*/
static
bool
tests_kv_markers()
{
    const bool specialized =
        ::djinterp::bifunctor_traits<
            ::djinterp::DKvPair<int, double> >::is_specialized::value;

    const bool first_ok =
        std::is_same<
            ::djinterp::bifunctor_traits<
                ::djinterp::DKvPair<int, double> >::first_type,
            int >::value;

    const bool second_ok =
        std::is_same<
            ::djinterp::bifunctor_traits<
                ::djinterp::DKvPair<int, double> >::second_type,
            double >::value;

    return ( (specialized)  &&
             (first_ok)     &&
             (second_ok) );
}

/*
tests_kv_value_map_keeps_key
  Tests the following:
  - mapping the VALUE (map_second) leaves the key unchanged, so the result is
    key_eq to the original and, its value differing, not ==, which compares
    key and value (verified at the field level).
*/
static
bool
tests_kv_value_map_keeps_key()
{
    const ::djinterp::DKvPair<int, int> base(5,
                                             1);

    const ::djinterp::DKvPair<int, int> mapped =
        ::djinterp::map_second(base,
                               [](int _v) -> int
                               {
                                   return _v + 999;
                               });

    return ( (mapped.key_eq(base))   &&   // key unchanged
             (mapped != base)        &&   // value changed: not equal
             (base.value == 1)       &&
             (mapped.value == 1000)  &&
             (mapped.key == 5) );
}

/*
tests_kv_key_map_changes_key
  Tests the following:
  - conversely, mapping the KEY (map_first) changes the key, so the result is
    neither key_eq nor == to the original.
*/
static
bool
tests_kv_key_map_changes_key()
{
    const ::djinterp::DKvPair<int, int> base(5,
                                             1);

    const ::djinterp::DKvPair<int, int> mapped =
        ::djinterp::map_first(base,
                              DIncInt());

    return ( (!mapped.key_eq(base))  &&  // key changed
             (mapped != base)        &&
             (mapped.key == 6)       &&
             (mapped.value == 1) );      // value untouched
}

///////////////////////////////////////////////////////////////////////////////
///                BLOCK PROVIDER                                            ///
///////////////////////////////////////////////////////////////////////////////

dt::DBlockSpec
bifunctor_instances_block()
{
    dt::DBlockSpec block;

    block.name       = "3. instances (std::pair, kv_pair)";
    block.descriptor =
        "direct trait bimap, markers, result types, kv's two relations";

    block.tests.push_back(dt::DTestSpec{
        "pair: direct bimap",
        "instance bimap maps both components",
        &tests_pair_direct_bimap });

    block.tests.push_back(dt::DTestSpec{
        "pair: result via make_pair",
        "std::pair over mapped decayed types",
        &tests_pair_direct_result_type });

    block.tests.push_back(dt::DTestSpec{
        "pair: markers",
        "is_specialized / first_type / second_type",
        &tests_pair_markers });

    block.tests.push_back(dt::DTestSpec{
        "kv_pair: direct bimap",
        "instance bimap maps key and value (field-level)",
        &tests_kv_direct_bimap });

    block.tests.push_back(dt::DTestSpec{
        "kv_pair: result rebuilt",
        "kv_pair over mapped decayed types",
        &tests_kv_direct_result_type });

    block.tests.push_back(dt::DTestSpec{
        "kv_pair: markers",
        "is_specialized / first_type / second_type",
        &tests_kv_markers });

    block.tests.push_back(dt::DTestSpec{
        "kv_pair: value-map keeps the key",
        "mapped value: key_eq holds, == does not",
        &tests_kv_value_map_keeps_key });

    block.tests.push_back(dt::DTestSpec{
        "kv_pair: key-map changes the key",
        "mapped key: neither key_eq nor ==",
        &tests_kv_key_map_changes_key });

    return block;
}

NS_END  // testing
NS_END  // djinterp
