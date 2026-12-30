/*******************************************************************************
* djinterp [functional]                                    view_tests_traits.cpp
*
* SFINAE trait & concept tests for view.hpp (sections 1 and 8):
*   is_view, has_begin_end, is_pipeable_to_view, view_value_type, is_adapter,
*   is_terminal, the variable-template shorthands, and the C++20 concept
*   parallels (view_type / view_adapter / view_terminal / pipeable_to_view).
*
*   Compile-time guarantees are asserted at file scope via static_assert; the
* runtime sections mirror them so the counts roll into the report and the
* gated variable-template / concept paths are exercised when available.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/view_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./view_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// adapter / terminal instance types obtained from their factory functions
// (unevaluated - decltype only).
using transform_adapter_t = decltype(djinterp::transform(DFnDouble{}));
using take_adapter_t       = decltype(djinterp::take(std::size_t(3)));
using to_vector_terminal_t = decltype(to_vector());
using count_terminal_t     = decltype(count());

// ---- is_view ----
D_STATIC_ASSERT(is_view<DSingleView<int>>::value,
                "is_view: single_view is a view");
D_STATIC_ASSERT(is_view<DIotaView<int>>::value,
                "is_view: iota_view is a view");
D_STATIC_ASSERT(is_view<DRefView<std::vector<int>>>::value,
                "is_view: ref_view is a view");
D_STATIC_ASSERT(!is_view<int>::value,
                "is_view: int is not a view");
D_STATIC_ASSERT(!is_view<std::vector<int>>::value,
                "is_view: vector is not a view");

// ---- has_begin_end ----
D_STATIC_ASSERT(has_begin_end<std::vector<int>>::value,
                "has_begin_end: vector is container-like");
D_STATIC_ASSERT(!has_begin_end<int>::value,
                "has_begin_end: int is not container-like");

// ---- is_pipeable_to_view (view OR container) ----
D_STATIC_ASSERT(is_pipeable_to_view<std::vector<int>>::value,
                "is_pipeable_to_view: a container is a pipeline source");
D_STATIC_ASSERT(is_pipeable_to_view<DSingleView<int>>::value,
                "is_pipeable_to_view: a view is a pipeline source");
D_STATIC_ASSERT(!is_pipeable_to_view<int>::value,
                "is_pipeable_to_view: a scalar is not a pipeline source");

// ---- view_value_type ----
D_STATIC_ASSERT((std::is_same<view_value_type_t<DSingleView<int>>, int>::value),
                "view_value_type_t: single_view<int> yields int");
D_STATIC_ASSERT((std::is_same<view_value_type_t<DIotaView<long>>, long>::value),
                "view_value_type_t: iota_view<long> yields long");
D_STATIC_ASSERT(
    (std::is_same<view_value_type_t<DRefView<std::vector<int>>>, int>::value),
    "view_value_type_t: ref_view over vector<int> yields int");

// ---- is_adapter / is_terminal (mutually exclusive) ----
D_STATIC_ASSERT(is_adapter<transform_adapter_t>::value,
                "is_adapter: transform adapter is an adapter");
D_STATIC_ASSERT(is_adapter<take_adapter_t>::value,
                "is_adapter: take adapter is an adapter");
D_STATIC_ASSERT(!is_terminal<transform_adapter_t>::value,
                "is_terminal: an adapter is not a terminal");

D_STATIC_ASSERT(is_terminal<to_vector_terminal_t>::value,
                "is_terminal: to_vector is a terminal");
D_STATIC_ASSERT(is_terminal<count_terminal_t>::value,
                "is_terminal: count is a terminal");
D_STATIC_ASSERT(!is_adapter<to_vector_terminal_t>::value,
                "is_adapter: a terminal is not an adapter");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
D_STATIC_ASSERT(( is_view_v<DSingleView<int>> &&
                  !is_view_v<int> ),
                "is_view_v: matches the struct form");
D_STATIC_ASSERT(( has_begin_end_v<std::vector<int>> &&
                  !has_begin_end_v<int> ),
                "has_begin_end_v: matches the struct form");
D_STATIC_ASSERT(( is_adapter_v<transform_adapter_t> &&
                  !is_adapter_v<to_vector_terminal_t> ),
                "is_adapter_v: matches the struct form");
D_STATIC_ASSERT(( is_terminal_v<to_vector_terminal_t> &&
                  !is_terminal_v<transform_adapter_t> ),
                "is_terminal_v: matches the struct form");
D_STATIC_ASSERT(( is_pipeable_to_view_v<std::vector<int>> &&
                  !is_pipeable_to_view_v<int> ),
                "is_pipeable_to_view_v: matches the struct form");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
D_STATIC_ASSERT(( view_type<DSingleView<int>> &&
                  !view_type<int> ),
                "view_type: concept matches is_view");
D_STATIC_ASSERT(( view_adapter<transform_adapter_t> &&
                  !view_adapter<to_vector_terminal_t> ),
                "view_adapter: concept matches is_adapter");
D_STATIC_ASSERT(( view_terminal<to_vector_terminal_t> &&
                  !view_terminal<transform_adapter_t> ),
                "view_terminal: concept matches is_terminal");
D_STATIC_ASSERT(( pipeable_to_view<std::vector<int>> &&
                  !pipeable_to_view<int> ),
                "pipeable_to_view: concept matches is_pipeable_to_view");
#endif

/*
test_core_traits
  The traits that tell a view, a container and what can be piped to a view.
*/
bool
test_core_traits()
{
    bool verdict = true;

    // is_view
    record_assertion(verdict,
                     ( (is_view<DSingleView<int>>::value) &&
                       (!is_view<int>::value) ),
                     "trait: is_view distinguishes views from scalars");
    record_assertion(verdict,
                     !is_view<std::vector<int>>::value,
                     "trait: is_view is false for a bare container");

    // has_begin_end
    record_assertion(verdict,
                     ( (has_begin_end<std::vector<int>>::value) &&
                       (!has_begin_end<int>::value) ),
                     "trait: has_begin_end detects container-like types");

    // is_pipeable_to_view
    record_assertion(
        verdict,
        ( (is_pipeable_to_view<std::vector<int>>::value)  &&
          (is_pipeable_to_view<DSingleView<int>>::value)  &&
          (!is_pipeable_to_view<int>::value) ),
        "trait: is_pipeable_to_view accepts views and containers only");

    // view_value_type
    record_assertion(
        verdict,
        std::is_same<view_value_type_t<DSingleView<int>>, int>::value,
        "trait: view_value_type_t extracts the element type");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    record_assertion(verdict,
                     ( (is_view_v<DIotaView<int>>) &&
                       (!is_view_v<double>) ),
                     "trait: is_view_v matches the struct form");
    record_assertion(verdict,
                     ( (is_pipeable_to_view_v<DSingleView<int>>) &&
                       (!is_pipeable_to_view_v<int>) ),
                     "trait: is_pipeable_to_view_v matches the struct form");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    record_assertion(verdict,
                     ( (view_type<DSingleView<int>>) &&
                       (!view_type<int>) ),
                     "trait: view_type concept matches is_view");
    record_assertion(
        verdict,
        ( (pipeable_to_view<std::vector<int>>) &&
          (!pipeable_to_view<int>) ),
        "trait: pipeable_to_view concept matches is_pipeable_to_view");
#endif

    return verdict;
}

/*
test_adapter_terminal_traits
  The traits that tell an adapter from a terminal, and either from anything
else.
*/
bool
test_adapter_terminal_traits()
{
    bool verdict = true;

    // adapter is an adapter, not a terminal
    record_assertion(verdict,
                     ( (is_adapter<transform_adapter_t>::value) &&
                       (!is_terminal<transform_adapter_t>::value) ),
                     "trait: an adapter is is_adapter and not is_terminal");

    // terminal is a terminal, not an adapter
    record_assertion(verdict,
                     ( (is_terminal<to_vector_terminal_t>::value) &&
                       (!is_adapter<to_vector_terminal_t>::value) ),
                     "trait: a terminal is is_terminal and not is_adapter");

    // a plain type is neither
    record_assertion(verdict,
                     ( (!is_adapter<int>::value) &&
                       (!is_terminal<int>::value) ),
                     "trait: a scalar is neither adapter nor terminal");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    record_assertion(
        verdict,
        ( is_adapter_v<take_adapter_t> &&
          is_terminal_v<count_terminal_t> ),
        "trait: is_adapter_v / is_terminal_v match the struct forms");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    record_assertion(
        verdict,
        ( view_adapter<transform_adapter_t> &&
          view_terminal<to_vector_terminal_t> ),
        "trait: view_adapter / view_terminal concepts match the traits");
#endif

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
