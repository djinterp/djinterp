/*******************************************************************************
* djinterp [container]             iterable_container_traits_tests_detection.cpp
*
*   Section 1 - the raw SFINAE probes.  has_begin_method / has_end_method are
* taken on a NON-CONST lvalue, so they detect a traversal whatever its
* qualification: a const-only begin() still fires (a const member is callable on
* a non-const lvalue), which is what keeps the presence question separate from
* the const/non-const MODE of section 3.  has_iterator_alias /
* has_const_iterator_alias / has_value_type_alias detect nested type aliases,
* independently of any traversal.
*
*   The edges: the two method probes are INDEPENDENT (DBeginOnly and DEndOnly
* fire on one each), a built-in array has no MEMBER begin() at all (the free
* std::begin is not what is probed), and DAliasOnly carries iterator aliases
* while being neither iterable nor container-shaped - so alias presence implies
* nothing about traversal, and vice versa (DMutableOnlyIter traverses with no
* aliases at all).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/iterable_container_traits_tests_detection.cpp
* link(s):   TBA
* author(s): unit-test suite                                 created: 2026.10.15
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <array>         // std::array
#include <forward_list>  // std::forward_list
#include <map>           // std::map
#include <set>           // std::set
#include <string>        // std::string
#include <vector>        // std::vector
// djinterp
#include "iterable_container_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_has_begin_end_methods
//   the begin()/end() member probes, taken on a non-const lvalue.
bool tests_has_begin_end_methods()
{
    bool _ic_ok = true;

    // standard containers expose both
    D_IC_CHECK( (has_begin_method<std::vector<int>>::value) );
    D_IC_CHECK( (has_end_method<std::vector<int>>::value) );
    D_IC_CHECK( (has_begin_method<std::forward_list<int>>::value) );
    D_IC_CHECK( (has_end_method<std::forward_list<int>>::value) );
    D_IC_CHECK( (has_begin_method<std::set<int>>::value) );
    D_IC_CHECK( (has_end_method<std::map<int, int>>::value) );
    D_IC_CHECK( (has_begin_method<std::array<int, 4>>::value) );
    D_IC_CHECK( (has_begin_method<std::string>::value) );

    // a CONST-only begin()/end() still fires - the probe uses a non-const
    // lvalue, on which const members remain callable
    D_IC_CHECK( (has_begin_method<DConstOnlyIter>::value) );
    D_IC_CHECK( (has_end_method<DConstOnlyIter>::value) );
    // ... as does a non-const-only one
    D_IC_CHECK( (has_begin_method<DMutableOnlyIter>::value) );
    D_IC_CHECK( (has_end_method<DMutableOnlyIter>::value) );

    // the two probes are independent
    D_IC_CHECK( (has_begin_method<DBeginOnly>::value) );
    D_IC_CHECK( (!has_end_method<DBeginOnly>::value) );
    D_IC_CHECK( (!has_begin_method<DEndOnly>::value) );
    D_IC_CHECK( (has_end_method<DEndOnly>::value) );

    // no traversal at all
    D_IC_CHECK( (!has_begin_method<positional_only>::value) );
    D_IC_CHECK( (!has_end_method<positional_only>::value) );
    // aliases are not a traversal
    D_IC_CHECK( (!has_begin_method<DAliasOnly>::value) );
    D_IC_CHECK( (!has_begin_method<int>::value) );
    // a built-in array has no MEMBER begin() (the free std::begin is not
    // probed)
    D_IC_CHECK( (!has_begin_method<int[4]>::value) );
    D_IC_CHECK( (!has_end_method<int[4]>::value) );

    // cv-ref is stripped before the probe
    D_IC_CHECK( (has_begin_method<const std::vector<int>&>::value) );
    D_IC_CHECK( (has_end_method<std::vector<int>&&>::value) );

    return _ic_ok;
}

// tests_alias_detection
//   the nested iterator / const_iterator / value_type alias probes.
bool tests_alias_detection()
{
    bool _ic_ok = true;

    // standard containers carry all three
    D_IC_CHECK( (has_iterator_alias<std::vector<int>>::value) );
    D_IC_CHECK( (has_const_iterator_alias<std::vector<int>>::value) );
    D_IC_CHECK( (has_value_type_alias<std::vector<int>>::value) );
    D_IC_CHECK( (has_iterator_alias<std::set<int>>::value) );
    D_IC_CHECK( (has_const_iterator_alias<std::map<int, int>>::value) );
    D_IC_CHECK( (has_value_type_alias<std::array<int, 4>>::value) );
    D_IC_CHECK( (has_value_type_alias<std::string>::value) );

    // aliases without any traversal
    D_IC_CHECK( (has_iterator_alias<DAliasOnly>::value) );
    D_IC_CHECK( (has_const_iterator_alias<DAliasOnly>::value) );
    // not container-shaped
    D_IC_CHECK( (!has_value_type_alias<DAliasOnly>::value) );

    // traversal without any aliases - the converse independence
    D_IC_CHECK( (!has_iterator_alias<DMutableOnlyIter>::value) );
    D_IC_CHECK( (!has_const_iterator_alias<DMutableOnlyIter>::value) );
    D_IC_CHECK( (has_value_type_alias<DMutableOnlyIter>::value) );

    // value_type is the container-hood marker: present on the positional-only
    // type, absent from the traversal-only one
    D_IC_CHECK( (has_value_type_alias<positional_only>::value) );
    D_IC_CHECK( (!has_value_type_alias<DNoValueTypeIter>::value) );

    // non-containers carry none of the three
    D_IC_CHECK( (!has_iterator_alias<int>::value) );
    D_IC_CHECK( (!has_const_iterator_alias<int>::value) );
    D_IC_CHECK( (!has_value_type_alias<int>::value) );
    D_IC_CHECK( (!has_value_type_alias<int[4]>::value) );

    // cv-ref is stripped before the lookup
    D_IC_CHECK( (has_value_type_alias<const std::vector<int>&>::value) );

    return _ic_ok;
}

NS_END  // testing
NS_END  // djinterp
