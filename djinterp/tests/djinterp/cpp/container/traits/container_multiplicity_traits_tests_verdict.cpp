/*******************************************************************************
* djinterp [container]           container_multiplicity_traits_tests_verdict.cpp
*
*   Section 2 - multiplicity_kind_of and multiplicity_bound_of, exercised across
* all five kinds and the full precedence:
*     non-countable            -> unknown
*     opt-in multiplicity      -> the declared bound's kind (authoritative)
*     interval bounds          -> unique
*     comparator-less          -> sequence
*     keyed + unique insert    -> unique
*     keyed, no unique insert  -> unbounded_multiset
*   The precedence is pinned: the opt-in wins over interval bounds
* (DOptinOverInterval is bounded_multiset, not unique), and interval bounds win
* over the keyed branches (DIntervalKeyed is unique).  Two edges only reachable
* through the opt-in are covered: bounded_multiset (1 < m < inf) and the m = 0
* case that maps back to unknown.  The numeric bound tracks the opt-in verbatim
* where present, else follows from the kind (unique -> 1, everything else ->
* inf).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_multiplicity_traits_tests_verdict.cpp
* link(s):   TBA
* author(s): unit-test suite                                 created: 2026.10.15
*                                                            revised: 2026.12.28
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

// tests_multiplicity_kind_of
//   the resolved kind across every branch and every enum value.
bool
tests_multiplicity_kind_of()
{
    bool _cmp_ok = true;

    // - sequence: countable, comparator-less -
    D_CMP_CHECK( (multiplicity_kind_of<std::vector<int>>::value ==
                  DMultiplicityKind::sequence) );
    D_CMP_CHECK( (multiplicity_kind_of<std::deque<int>>::value ==
                  DMultiplicityKind::sequence) );
    D_CMP_CHECK( (multiplicity_kind_of<std::list<int>>::value ==
                  DMultiplicityKind::sequence) );
    D_CMP_CHECK( (multiplicity_kind_of<std::array<int, 4>>::value ==
                  DMultiplicityKind::sequence) );
    D_CMP_CHECK( (multiplicity_kind_of<std::string>::value ==
                  DMultiplicityKind::sequence) );

    // - unique: keyed + unique insert, an interval, or an opt-in of 1 -
    D_CMP_CHECK( (multiplicity_kind_of<std::set<int>>::value ==
                  DMultiplicityKind::unique) );
    D_CMP_CHECK( (multiplicity_kind_of<std::unordered_set<int>>::value ==
                  DMultiplicityKind::unique) );
    D_CMP_CHECK( (multiplicity_kind_of<std::map<int, int>>::value ==
                  DMultiplicityKind::unique) );
    // interval > sequence
    D_CMP_CHECK( (multiplicity_kind_of<DIntervalSeq>::value ==
                  DMultiplicityKind::unique) );
    // interval > keyed
    D_CMP_CHECK( (multiplicity_kind_of<DIntervalKeyed>::value ==
                  DMultiplicityKind::unique) );
    // opt-in 1
    D_CMP_CHECK( (multiplicity_kind_of<DOptinUnique>::value ==
                  DMultiplicityKind::unique) );

    // - unbounded_multiset: keyed, insert returns a bare iterator, or opt-in
    //   inf -
    D_CMP_CHECK( (multiplicity_kind_of<std::multiset<int>>::value ==
                  DMultiplicityKind::unbounded_multiset) );
    D_CMP_CHECK( (multiplicity_kind_of<std::multimap<int, int>>::value ==
                  DMultiplicityKind::unbounded_multiset) );
    D_CMP_CHECK( (multiplicity_kind_of<std::unordered_multiset<int>>::value ==
                  DMultiplicityKind::unbounded_multiset) );
    D_CMP_CHECK( (multiplicity_kind_of<DOptinUnbounded>::value ==
                  DMultiplicityKind::unbounded_multiset) );

    // - bounded_multiset: reachable ONLY through the opt-in (1 < m < inf) -
    D_CMP_CHECK( (multiplicity_kind_of<DOptinBounded>::value ==
                  DMultiplicityKind::bounded_multiset) );
    // opt-in > interval
    D_CMP_CHECK( (multiplicity_kind_of<DOptinOverInterval>::value ==
                  DMultiplicityKind::bounded_multiset) );

    // - unknown: not countable, or an opt-in of 0 (below the floor) -
    // no size()
    D_CMP_CHECK( (multiplicity_kind_of<std::forward_list<int>>::value ==
                  DMultiplicityKind::unknown) );
    // guard precedes key logic
    D_CMP_CHECK( (multiplicity_kind_of<DKeyedNoSize>::value ==
                  DMultiplicityKind::unknown) );
    D_CMP_CHECK( (multiplicity_kind_of<int>::value ==
                  DMultiplicityKind::unknown) );
    // m = 0 -> unknown
    D_CMP_CHECK( (multiplicity_kind_of<DOptinZero>::value ==
                  DMultiplicityKind::unknown) );

    return _cmp_ok;
}

// tests_multiplicity_kind_companions
//   the ::type carrier and the `_v` value agree with ::value.
bool
tests_multiplicity_kind_companions()
{
    bool _cmp_ok = true;

    // ::type carrier
    D_CMP_CHECK( (multiplicity_kind_of_t<std::vector<int>>::value ==
                  DMultiplicityKind::sequence) );
    D_CMP_CHECK( (multiplicity_kind_of_t<std::set<int>>::value ==
                  DMultiplicityKind::unique) );
    D_CMP_CHECK( (multiplicity_kind_of_t<std::multiset<int>>::value ==
                  DMultiplicityKind::unbounded_multiset) );
    D_CMP_CHECK( (multiplicity_kind_of_t<int>::value ==
                  DMultiplicityKind::unknown) );

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // _v companion
    D_CMP_CHECK( (multiplicity_kind_of_v<std::vector<int>>
                     == multiplicity_kind_of<std::vector<int>>::value) );
    D_CMP_CHECK( (multiplicity_kind_of_v<std::set<int>> ==
                  DMultiplicityKind::unique) );
    D_CMP_CHECK( (multiplicity_kind_of_v<DOptinBounded> ==
                  DMultiplicityKind::bounded_multiset) );
    D_CMP_CHECK( (multiplicity_kind_of_v<DOptinUnbounded> ==
                  DMultiplicityKind::unbounded_multiset) );
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    return _cmp_ok;
}

// tests_multiplicity_bound_of
//   the numeric bound m - opt-in verbatim where present, else implied by the
// kind.
bool
tests_multiplicity_bound_of()
{
    bool _cmp_ok = true;

    // implied by kind: unique -> 1
    D_CMP_CHECK( (multiplicity_bound_of<std::set<int>>::value ==
                  unique_multiplicity) );
    D_CMP_CHECK( (multiplicity_bound_of<std::map<int, int>>::value ==
                  unique_multiplicity) );
    // unique via interval, no opt-in
    D_CMP_CHECK( (multiplicity_bound_of<DIntervalSeq>::value ==
                  unique_multiplicity) );
    D_CMP_CHECK( (multiplicity_bound_of<std::set<int>>::value == 1u) );

    // implied by kind: sequence / unbounded_multiset / unknown -> inf
    // sequence
    D_CMP_CHECK( (multiplicity_bound_of<std::vector<int>>::value ==
                  unbounded_multiplicity) );
    // unbounded_multiset
    D_CMP_CHECK( (multiplicity_bound_of<std::multiset<int>>::value ==
                  unbounded_multiplicity) );
    // unknown
    D_CMP_CHECK( (multiplicity_bound_of<std::forward_list<int>>::value ==
                  unbounded_multiplicity) );
    // unknown
    D_CMP_CHECK( (multiplicity_bound_of<int>::value ==
                  unbounded_multiplicity) );

    // opt-in verbatim: the declared value, whatever it is
    D_CMP_CHECK( (multiplicity_bound_of<DOptinUnique>::value      == 1u) );
    D_CMP_CHECK( (multiplicity_bound_of<DOptinBounded>::value     == 5u) );
    D_CMP_CHECK( (multiplicity_bound_of<DOptinOverInterval>::value == 5u) );
    D_CMP_CHECK( (multiplicity_bound_of<DOptinUnbounded>::value ==
                  unbounded_multiplicity) );
    // the opt-in is reported verbatim even when the KIND is unknown (m = 0)
    D_CMP_CHECK( (multiplicity_bound_of<DOptinZero>::value        == 0u) );

    return _cmp_ok;
}

NS_END  // testing
NS_END  // djinterp
