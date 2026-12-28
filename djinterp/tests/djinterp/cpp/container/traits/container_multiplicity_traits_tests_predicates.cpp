/*******************************************************************************
* djinterp [container]        container_multiplicity_traits_tests_predicates.cpp
*
*   Section 3 - the boolean projections of the kind: is_sequence_container
* (the comparator-less m = inf kind), is_unique_container (m = 1 set semantics),
* and is_multiset_container (either genuine-equivalence multiset, bounded OR
* unbounded).  Each is exercised on a representative of every kind so it is seen
* both true and false, and the unknown kind (forward_list, int) reads false on
* all three.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_multiplicity_traits_tests_predicates.cpp
* link(s):   TBA
* author(s): unit-test suite                                 created: 2026.10.15
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <array>          // std::array
#include <deque>          // std::deque
#include <forward_list>   // std::forward_list
#include <list>           // std::list
#include <map>            // std::map, std::multimap
#include <set>            // std::set, std::multiset
#include <string>         // std::string
#include <unordered_set>  // std::unordered_set, std::unordered_multiset
#include <vector>         // std::vector
// djinterp
#include "container_multiplicity_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_is_sequence_container
//   true only for the comparator-less (sequence) kind.
bool tests_is_sequence_container()
{
    bool _cmp_ok = true;

    // sequences
    D_CMP_CHECK( (is_sequence_container<std::vector<int>>::value) );
    D_CMP_CHECK( (is_sequence_container<std::deque<int>>::value) );
    D_CMP_CHECK( (is_sequence_container<std::list<int>>::value) );
    D_CMP_CHECK( (is_sequence_container<std::array<int, 4>>::value) );
    D_CMP_CHECK( (is_sequence_container<std::string>::value) );

    // not sequences
    // unique
    D_CMP_CHECK( (!is_sequence_container<std::set<int>>::value) );
    // unbounded_multiset
    D_CMP_CHECK( (!is_sequence_container<std::multiset<int>>::value) );
    // unique (interval)
    D_CMP_CHECK( (!is_sequence_container<DIntervalSeq>::value) );
    // bounded_multiset
    D_CMP_CHECK( (!is_sequence_container<DOptinBounded>::value) );
    // unknown
    D_CMP_CHECK( (!is_sequence_container<std::forward_list<int>>::value) );
    // unknown
    D_CMP_CHECK( (!is_sequence_container<int>::value) );

    return _cmp_ok;
}

// tests_is_unique_container
//   true only for the set-semantics (unique, m = 1) kind.
bool tests_is_unique_container()
{
    bool _cmp_ok = true;

    // unique, reached by the keyed, interval, and opt-in routes
    D_CMP_CHECK( (is_unique_container<std::set<int>>::value) );
    D_CMP_CHECK( (is_unique_container<std::unordered_set<int>>::value) );
    D_CMP_CHECK( (is_unique_container<std::map<int, int>>::value) );
    D_CMP_CHECK( (is_unique_container<DIntervalSeq>::value) );
    D_CMP_CHECK( (is_unique_container<DIntervalKeyed>::value) );
    D_CMP_CHECK( (is_unique_container<DOptinUnique>::value) );

    // not unique
    // sequence
    D_CMP_CHECK( (!is_unique_container<std::vector<int>>::value) );
    // unbounded_multiset
    D_CMP_CHECK( (!is_unique_container<std::multiset<int>>::value) );
    // bounded_multiset
    D_CMP_CHECK( (!is_unique_container<DOptinBounded>::value) );
    // unbounded_multiset
    D_CMP_CHECK( (!is_unique_container<DOptinUnbounded>::value) );
    // unknown
    D_CMP_CHECK( (!is_unique_container<std::forward_list<int>>::value) );
    // unknown
    D_CMP_CHECK( (!is_unique_container<int>::value) );

    return _cmp_ok;
}

// tests_is_multiset_container
//   true for EITHER multiset kind (bounded or unbounded).
bool tests_is_multiset_container()
{
    bool _cmp_ok = true;

    // unbounded and bounded multisets
    D_CMP_CHECK( (is_multiset_container<std::multiset<int>>::value) );
    D_CMP_CHECK( (is_multiset_container<std::multimap<int, int>>::value) );
    D_CMP_CHECK( (is_multiset_container<std::unordered_multiset<int>>::value) );
    // bounded_multiset
    D_CMP_CHECK( (is_multiset_container<DOptinBounded>::value) );
    // unbounded_multiset
    D_CMP_CHECK( (is_multiset_container<DOptinUnbounded>::value) );

    // not multisets
    // sequence
    D_CMP_CHECK( (!is_multiset_container<std::vector<int>>::value) );
    // unique
    D_CMP_CHECK( (!is_multiset_container<std::set<int>>::value) );
    // unique
    D_CMP_CHECK( (!is_multiset_container<DIntervalSeq>::value) );
    // unique
    D_CMP_CHECK( (!is_multiset_container<DOptinUnique>::value) );
    // unknown
    D_CMP_CHECK( (!is_multiset_container<std::forward_list<int>>::value) );
    // unknown
    D_CMP_CHECK( (!is_multiset_container<int>::value) );

    return _cmp_ok;
}

NS_END  // testing
NS_END  // djinterp
