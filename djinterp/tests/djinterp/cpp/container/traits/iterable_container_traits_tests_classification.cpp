/*******************************************************************************
* djinterp [container]        iterable_container_traits_tests_classification.cpp
*
*   Section 2 - the base split.  is_iterable_container requires BOTH halves of a
* traversal (begin AND end); is_non_iterable_container is the positional-access
* case - a value_type (the container-hood marker) with no traversal.
*
*   The two are NOT complements: they are both FALSE for a type that is neither
* container-shaped nor traversable (int, a built-in array, the alias-only
* fixture), which is exactly what the value_type guard buys.  The half-traversal
* fixtures are the sharp edge: DBeginOnly and DEndOnly each fail
* is_iterable_container (a traversal needs both ends) and, carrying a
* value_type, therefore classify as NON-iterable containers.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/iterable_container_traits_tests_classification.cpp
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
#include <set>            // std::set
#include <string>         // std::string
#include <unordered_set>  // std::unordered_set
#include <vector>         // std::vector
// djinterp
#include "iterable_container_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_is_iterable_container
//   both begin() and end() are required.
bool
tests_is_iterable_container()
{
    bool _ic_ok = true;

    // every standard container traverses
    D_IC_CHECK( (is_iterable_container<std::vector<int>>::value) );
    D_IC_CHECK( (is_iterable_container<std::deque<int>>::value) );
    D_IC_CHECK( (is_iterable_container<std::list<int>>::value) );
    D_IC_CHECK( (is_iterable_container<std::forward_list<int>>::value) );
    D_IC_CHECK( (is_iterable_container<std::set<int>>::value) );
    D_IC_CHECK( (is_iterable_container<std::unordered_set<int>>::value) );
    D_IC_CHECK( (is_iterable_container<std::map<int, int>>::value) );
    D_IC_CHECK( (is_iterable_container<std::string>::value) );
    D_IC_CHECK( (is_iterable_container<std::array<int, 4>>::value) );

    // fixtures: both qualifications count, and a value_type is NOT required
    D_IC_CHECK( (is_iterable_container<DConstOnlyIter>::value) );
    D_IC_CHECK( (is_iterable_container<DMutableOnlyIter>::value) );
    // no value_type, still iterable
    D_IC_CHECK( (is_iterable_container<DNoValueTypeIter>::value) );

    // half a traversal is not a traversal
    D_IC_CHECK( (!is_iterable_container<DBeginOnly>::value) );
    D_IC_CHECK( (!is_iterable_container<DEndOnly>::value) );
    // no traversal at all
    D_IC_CHECK( (!is_iterable_container<positional_only>::value) );
    D_IC_CHECK( (!is_iterable_container<DAliasOnly>::value) );
    D_IC_CHECK( (!is_iterable_container<int>::value) );
    // no member begin/end
    D_IC_CHECK( (!is_iterable_container<int[4]>::value) );

    // cv-ref is stripped
    D_IC_CHECK( (is_iterable_container<const std::vector<int>&>::value) );

    return _ic_ok;
}

// tests_is_non_iterable_container
//   container-shaped (a value_type) but with no traversal.
bool
tests_is_non_iterable_container()
{
    bool _ic_ok = true;

    // the canonical case: positional access only
    D_IC_CHECK( (is_non_iterable_container<positional_only>::value) );
    // half-traversals carry a value_type and do not traverse -> non-iterable
    D_IC_CHECK( (is_non_iterable_container<DBeginOnly>::value) );
    D_IC_CHECK( (is_non_iterable_container<DEndOnly>::value) );

    // iterable containers are not non-iterable
    D_IC_CHECK( (!is_non_iterable_container<std::vector<int>>::value) );
    D_IC_CHECK( (!is_non_iterable_container<std::set<int>>::value) );
    D_IC_CHECK( (!is_non_iterable_container<std::array<int, 4>>::value) );
    D_IC_CHECK( (!is_non_iterable_container<DConstOnlyIter>::value) );

    // the value_type guard: neither iterable NOR non-iterable
    D_IC_CHECK( (!is_non_iterable_container<int>::value) );
    D_IC_CHECK( (!is_non_iterable_container<int[4]>::value) );
    // aliases, but no value_type
    D_IC_CHECK( (!is_non_iterable_container<DAliasOnly>::value) );
    // iterable AND lacking a value_type -> excluded by both clauses
    D_IC_CHECK( (!is_non_iterable_container<DNoValueTypeIter>::value) );

    // the two classifications are disjoint, but do NOT partition all types
    D_IC_CHECK((!( is_iterable_container<positional_only>::value &&
                   is_non_iterable_container<positional_only>::value )));
    // an int is in neither
    D_IC_CHECK( (!is_iterable_container<int>::value) &&
                (!is_non_iterable_container<int>::value) );

    return _ic_ok;
}

NS_END  // testing
NS_END  // djinterp
