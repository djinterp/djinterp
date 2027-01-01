/*******************************************************************************
* djinterp [container]                  iterable_container_traits_tests_mode.cpp
*
*   Section 3, type level - the mode a container's traversal actually grants.
* provides_const_iteration asks whether begin() AND end() are callable on a
* CONST lvalue; provides_mutable_iteration asks whether a value_type may be
* written through *begin(); iteration_mode_of resolves the two into none /
* const_only / non_const, gating on iterability first; and
* is_const_iterable_container / is_mutable_iterable_container project that mode
* back to bools.
*
*   Four edges are pinned here.  (1) is_const_iterable_container is
* mode_grants_observation - "may be observed", NOT "const-only" - so it is TRUE
* for std::vector<int>; DMutableOnlyIter separates it from
* provides_const_iteration, which is FALSE there.  (2) The const_only verdict on
* std::set and std::map arises for different reasons - a const element versus a
* pair with a const key - but the whole-element-shaped probe reports both alike,
* exactly as the file header notes.
* (3) provides_mutable_iteration names value_type, so DNoValueTypeIter reads
* const_only despite a genuinely settable traversal.  (4) The mode gates on
* iterability first: DBeginOnly has provides_mutable_iteration TRUE (that probe
* never touches end()) yet its mode is none.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/iterable_container_traits_tests_mode.cpp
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
#include <unordered_set>  // std::unordered_set
#include <vector>         // std::vector
// djinterp
#include "iterable_container_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_provides_const_iteration
//   begin() AND end() callable on a const lvalue.
bool
tests_provides_const_iteration()
{
    bool _ic_ok = true;

    // every standard container offers const overloads
    D_IC_CHECK( (provides_const_iteration<std::vector<int>>::value) );
    D_IC_CHECK( (provides_const_iteration<std::set<int>>::value) );
    D_IC_CHECK( (provides_const_iteration<std::map<int, int>>::value) );
    D_IC_CHECK( (provides_const_iteration<std::forward_list<int>>::value) );
    D_IC_CHECK( (provides_const_iteration<std::array<int, 4>>::value) );
    D_IC_CHECK( (provides_const_iteration<std::string>::value) );
    D_IC_CHECK( (provides_const_iteration<DConstOnlyIter>::value) );

    // a traversal with NO const overload - the trait that separates "callable
    // on a const lvalue" from the observation-shaped
    // is_const_iterable_container
    D_IC_CHECK( (!provides_const_iteration<DMutableOnlyIter>::value) );
    D_IC_CHECK( (!provides_const_iteration<DNoValueTypeIter>::value) );

    // both halves are required, and a non-traversable type has neither
    D_IC_CHECK( (!provides_const_iteration<DBeginOnly>::value) );
    D_IC_CHECK( (!provides_const_iteration<positional_only>::value) );
    D_IC_CHECK( (!provides_const_iteration<int>::value) );

    // cv-ref is stripped before the probe
    D_IC_CHECK( (provides_const_iteration<const std::vector<int>&>::value) );

    return _ic_ok;
}

// tests_provides_mutable_iteration
//   a value_type may be written through *begin().
bool
tests_provides_mutable_iteration()
{
    bool _ic_ok = true;

    // settable sequences
    D_IC_CHECK( (provides_mutable_iteration<std::vector<int>>::value) );
    D_IC_CHECK( (provides_mutable_iteration<std::deque<int>>::value) );
    D_IC_CHECK( (provides_mutable_iteration<std::list<int>>::value) );
    D_IC_CHECK( (provides_mutable_iteration<std::forward_list<int>>::value) );
    D_IC_CHECK( (provides_mutable_iteration<std::string>::value) );
    D_IC_CHECK( (provides_mutable_iteration<std::array<int, 4>>::value) );
    D_IC_CHECK( (provides_mutable_iteration<DMutableOnlyIter>::value) );
    // a PROXY reference satisfies the whole-element probe too
    D_IC_CHECK( (provides_mutable_iteration<std::vector<bool>>::value) );

    // associative overlays read as NOT settable, for two different reasons that
    // the whole-element-shaped probe reports alike:
    // const element
    D_IC_CHECK( (!provides_mutable_iteration<std::set<int>>::value) );
    D_IC_CHECK( (!provides_mutable_iteration<std::multiset<int>>::value) );
    D_IC_CHECK( (!provides_mutable_iteration<std::unordered_set<int>>::value) );
    // pair with a const key
    D_IC_CHECK( (!provides_mutable_iteration<std::map<int, int>>::value) );
    // a const-only traversal
    D_IC_CHECK( (!provides_mutable_iteration<DConstOnlyIter>::value) );

    // the probe NAMES value_type: a settable traversal without one fails SFINAE
    D_IC_CHECK( (!provides_mutable_iteration<DNoValueTypeIter>::value) );

    // the probe touches begin() only - so half a traversal can still satisfy it
    D_IC_CHECK( (provides_mutable_iteration<DBeginOnly>::value) );
    // no begin()
    D_IC_CHECK( (!provides_mutable_iteration<DEndOnly>::value) );

    // no traversal at all
    D_IC_CHECK( (!provides_mutable_iteration<positional_only>::value) );
    D_IC_CHECK( (!provides_mutable_iteration<int>::value) );

    // cv-ref is stripped, so a const view still reads as settable
    D_IC_CHECK( (provides_mutable_iteration<const std::vector<int>&>::value) );

    return _ic_ok;
}

// tests_iteration_mode_of
//   the resolved mode - none unless iterable, then non_const if settable, else
//   const_only - plus the ::type carrier.
bool
tests_iteration_mode_of()
{
    bool _ic_ok = true;

    // non_const: settable traversals
    D_IC_CHECK( (iteration_mode_of<std::vector<int>>::value ==
                 DIterationMode::non_const) );
    D_IC_CHECK( (iteration_mode_of<std::deque<int>>::value ==
                 DIterationMode::non_const) );
    D_IC_CHECK( (iteration_mode_of<std::list<int>>::value ==
                 DIterationMode::non_const) );
    D_IC_CHECK( (iteration_mode_of<std::string>::value ==
                 DIterationMode::non_const) );
    D_IC_CHECK( (iteration_mode_of<std::array<int, 4>>::value ==
                 DIterationMode::non_const) );
    // via the proxy
    D_IC_CHECK( (iteration_mode_of<std::vector<bool>>::value ==
                 DIterationMode::non_const) );
    D_IC_CHECK( (iteration_mode_of<DMutableOnlyIter>::value ==
                 DIterationMode::non_const) );

    // const_only: iterable, but not settable through the element
    D_IC_CHECK( (iteration_mode_of<std::set<int>>::value ==
                 DIterationMode::const_only) );
    D_IC_CHECK( (iteration_mode_of<std::map<int, int>>::value ==
                 DIterationMode::const_only) );
    D_IC_CHECK( (iteration_mode_of<std::unordered_set<int>>::value ==
                 DIterationMode::const_only) );
    D_IC_CHECK( (iteration_mode_of<DConstOnlyIter>::value ==
                 DIterationMode::const_only) );
    // ... including the value_type-less traversal, whose settability cannot be
    // probed
    D_IC_CHECK( (iteration_mode_of<DNoValueTypeIter>::value ==
                 DIterationMode::const_only) );

    // none: iterability is checked FIRST, so a settable half-traversal still
    // reads none
    D_IC_CHECK( (iteration_mode_of<DBeginOnly>::value ==
                 DIterationMode::none) );
    // ... despite this being true
    D_IC_CHECK( (provides_mutable_iteration<DBeginOnly>::value) );
    D_IC_CHECK( (iteration_mode_of<DEndOnly>::value  == DIterationMode::none) );
    D_IC_CHECK( (iteration_mode_of<positional_only>::value ==
                 DIterationMode::none) );
    D_IC_CHECK( (iteration_mode_of<DAliasOnly>::value ==
                 DIterationMode::none) );
    D_IC_CHECK( (iteration_mode_of<int>::value ==
                 DIterationMode::none) );
    D_IC_CHECK( (iteration_mode_of<int[4]>::value ==
                 DIterationMode::none) );

    // cv-ref is stripped: a const view of a vector reads non_const, NOT
    // const_only - the trait classifies the underlying type, not the qualified
    // view
    D_IC_CHECK( (iteration_mode_of<const std::vector<int>&>::value ==
                 DIterationMode::non_const) );

    // ::type carrier
    D_IC_CHECK( (iteration_mode_of_t<std::vector<int>>::value ==
                 DIterationMode::non_const) );
    D_IC_CHECK( (iteration_mode_of_t<std::set<int>>::value ==
                 DIterationMode::const_only) );
    D_IC_CHECK( (iteration_mode_of_t<int>::value ==
                 DIterationMode::none) );

    return _ic_ok;
}

// tests_derived_mode_predicates
//   is_const_iterable_container (observation - NOT "const-only") and
//   is_mutable_iterable_container (mutation).
bool
tests_derived_mode_predicates()
{
    bool _ic_ok = true;

    // THE naming trap: is_const_iterable_container is mode_grants_observation,
    // so it holds for a MUTABLY iterable container too
    D_IC_CHECK( (is_const_iterable_container<std::vector<int>>::value) );
    // both true at once
    D_IC_CHECK( (is_mutable_iterable_container<std::vector<int>>::value) );
    D_IC_CHECK( (is_const_iterable_container<std::string>::value) );
    D_IC_CHECK( (is_const_iterable_container<std::array<int, 4>>::value) );

    // ... and it is distinct from provides_const_iteration, which is FALSE here
    D_IC_CHECK( (is_const_iterable_container<DMutableOnlyIter>::value) );
    D_IC_CHECK( (!provides_const_iteration<DMutableOnlyIter>::value) );

    // const-only containers observe but do not mutate
    D_IC_CHECK( (is_const_iterable_container<std::set<int>>::value) );
    D_IC_CHECK( (!is_mutable_iterable_container<std::set<int>>::value) );
    D_IC_CHECK( (is_const_iterable_container<std::map<int, int>>::value) );
    D_IC_CHECK( (!is_mutable_iterable_container<std::map<int, int>>::value) );
    D_IC_CHECK( (is_const_iterable_container<DConstOnlyIter>::value) );
    D_IC_CHECK( (!is_mutable_iterable_container<DConstOnlyIter>::value) );
    D_IC_CHECK( (is_const_iterable_container<DNoValueTypeIter>::value) );
    D_IC_CHECK( (!is_mutable_iterable_container<DNoValueTypeIter>::value) );

    // non-iterable types grant neither
    D_IC_CHECK( (!is_const_iterable_container<positional_only>::value) );
    D_IC_CHECK( (!is_mutable_iterable_container<positional_only>::value) );
    // mode is none
    D_IC_CHECK( (!is_const_iterable_container<DBeginOnly>::value) );
    D_IC_CHECK( (!is_mutable_iterable_container<DBeginOnly>::value) );
    D_IC_CHECK( (!is_const_iterable_container<int>::value) );
    D_IC_CHECK( (!is_mutable_iterable_container<int>::value) );

    // mutation implies observation over every type tested (the capability
    // order)
    D_IC_CHECK(( (!is_mutable_iterable_container<std::vector<int>>::value) ||
                 (is_const_iterable_container<std::vector<int>>::value) ));
    D_IC_CHECK(( (!is_mutable_iterable_container<int>::value) ||
                 (is_const_iterable_container<int>::value) ));

    // is_const_iterable_container agrees with iterability exactly (both are
    // mode != none)
    D_IC_CHECK( (is_const_iterable_container<std::set<int>>::value
                     == is_iterable_container<std::set<int>>::value) );
    D_IC_CHECK( (is_const_iterable_container<DBeginOnly>::value
                     == is_iterable_container<DBeginOnly>::value) );

    return _ic_ok;
}

NS_END  // testing
NS_END  // djinterp
