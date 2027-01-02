/*******************************************************************************
* djinterp [container]             container_filter_traits_tests_result_type.cpp
*
*   Section 5 - filter_result_type_t, the container a selection builds.  A
* filterable type selects into its OWN type (selection is closed on it); a
* source that cannot build selects into a std::vector of its value_type (the
* survivors need an external home); and anything that is not even a source has
* no result type at all (void).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_filter_traits_tests_result_type.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <array>          // std::array
#include <deque>          // std::deque
#include <forward_list>   // std::forward_list
#include <list>           // std::list
#include <map>            // std::map
#include <set>            // std::set, std::multiset
#include <string>         // std::string
#include <type_traits>    // std::is_same
#include <unordered_set>  // std::unordered_set
#include <vector>         // std::vector
// djinterp
#include "container_filter_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_filter_result_type
//   the output container type across the three cases.
bool
tests_filter_result_type()
{
    bool _cf_ok = true;

    // filterable -> its own type
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::vector<int>>,
                              std::vector<int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::deque<int>>,
                              std::deque<int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::list<int>>,
                              std::list<int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::set<int>>,
                              std::set<int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::multiset<int>>,
                              std::multiset<int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::unordered_set<int>>,
                              std::unordered_set<int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::map<int, int>>,
                              std::map<int, int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::string>,
                              std::string>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<DNativeFilterable>,
                              DNativeFilterable>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<DSortedSeq>,
                              DSortedSeq>::value) );

    // input-only source -> std::vector<value_type>
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::array<int, 4>>,
                              std::vector<int>>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<std::forward_list<int>>,
                              std::vector<int>>::value) );

    // not a source -> void
    D_CF_CHECK( (std::is_same<filter_result_type_t<int>, void>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<value_only>, void>::value) );
    D_CF_CHECK( (std::is_same<filter_result_type_t<DIterableNoValue>,
                              void>::value) );

    // cv/ref qualification is stripped: a qualified source resolves as its
    // clean type (filterable -> itself), not to void
    D_CF_CHECK( (std::is_same<filter_result_type_t<const std::vector<int>&>,
                              std::vector<int>>::value) );

    return _cf_ok;
}

NS_END  // testing
NS_END  // djinterp
