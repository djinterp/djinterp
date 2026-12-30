/*******************************************************************************
* djinterp [container]                         buffer_tests_policy_selection.cpp
*
*   Unit tests for the compile-time policy-selection traits:
*     - select_growth_policy<_Strategy>::type / select_growth_policy_t
*       maps each DBufferGrowthStrategy enumerator to the
*       corresponding growth policy type.
*     - select_cursor_policy<_Model>::type / select_cursor_policy_t
*       maps each DBufferCursorModel enumerator to the
*       corresponding cursor policy type.
*
*   Because every mapping is decided at compile time, each case is
* expressed twice: once as a static_assert (the real contract) and
* once as a runtime record_assertion call so the suite still emits
* a labeled, observable result for the report.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/buffer/buffer_tests_policy_selection.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "buffer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_select_growth_policy
  Covers select_growth_policy and its alias select_growth_policy_t.
  Tests the following:
  - DBufferGrowthStrategy::none         -> DFixedGrowthPolicy
  - DBufferGrowthStrategy::linear       -> DLinearGrowthPolicy<>
  - DBufferGrowthStrategy::exponential  -> DExponentialGrowthPolicy
  - DBufferGrowthStrategy::page_aligned -> DPageGrowthPolicy<>
  - select_growth_policy_t<S> is identical to
    typename select_growth_policy<S>::type for every strategy
  - the selected policy carries the matching ::strategy constant
*/
bool
tests_select_growth_policy()
{
    bool ok = true;

    // --- none -> DFixedGrowthPolicy ---
    {
        using selected =
            typename select_growth_policy<
                DBufferGrowthStrategy::none>::type;

        D_STATIC_ASSERT(
            (std::is_same<selected, DFixedGrowthPolicy>::value),
            "select_growth_policy<none>::type must be fixed_growth_policy");

        record_assertion(
            ok,
            (std::is_same<selected, DFixedGrowthPolicy>::value),
            "select_growth_policy<none>::type == fixed_growth_policy");

        record_assertion(ok,
                         selected::strategy == DBufferGrowthStrategy::none,
                         "select_growth_policy<none>::type::strategy == none");

        record_assertion(ok,
                         selected::can_grow == false,
                         "select_growth_policy<none>::type::can_grow == false");
    }

    // --- linear -> DLinearGrowthPolicy<> ---
    {
        using selected =
            typename select_growth_policy<
                DBufferGrowthStrategy::linear>::type;

        D_STATIC_ASSERT((std::is_same<selected, DLinearGrowthPolicy<>>::value),
                        "select_growth_policy<linear>::type must be "
                        "linear_growth_policy<>");

        record_assertion(
            ok,
            (std::is_same<selected, DLinearGrowthPolicy<>>::value),
            "select_growth_policy<linear>::type == linear_growth_policy<>");

        record_assertion(
            ok,
            selected::strategy == DBufferGrowthStrategy::linear,
            "select_growth_policy<linear>::type::strategy == linear");

        record_assertion(
            ok,
            selected::can_grow == true,
            "select_growth_policy<linear>::type::can_grow == true");

        // default increment of DLinearGrowthPolicy<> is 4096
        record_assertion(
            ok,
            selected::increment == 4096,
            "select_growth_policy<linear>::type::increment == 4096");
    }

    // --- exponential -> DExponentialGrowthPolicy ---
    {
        using selected =
            typename select_growth_policy<
                DBufferGrowthStrategy::exponential>::type;

        D_STATIC_ASSERT((std::is_same<selected,
                                      DExponentialGrowthPolicy>::value),
                        "select_growth_policy<exponential>::type must be "
                        "exponential_growth_policy");

        record_assertion(
            ok,
            (std::is_same<selected, DExponentialGrowthPolicy>::value),
            "select_growth_policy<exponential>::type == exponential_growth_policy");

        record_assertion(
            ok,
            selected::strategy == DBufferGrowthStrategy::exponential,
            "select_growth_policy<exponential>::type::strategy == exponential");

        record_assertion(
            ok,
            selected::can_grow == true,
            "select_growth_policy<exponential>::type::can_grow == true");

        record_assertion(
            ok,
            selected::min_capacity == 64,
            "select_growth_policy<exponential>::type::min_capacity == 64");
    }

    // --- page_aligned -> DPageGrowthPolicy<> ---
    {
        using selected =
            typename select_growth_policy<
                DBufferGrowthStrategy::page_aligned>::type;

        D_STATIC_ASSERT((std::is_same<selected, DPageGrowthPolicy<>>::value),
                        "select_growth_policy<page_aligned>::type must be "
                        "page_growth_policy<>");

        record_assertion(
            ok,
            (std::is_same<selected, DPageGrowthPolicy<>>::value),
            "select_growth_policy<page_aligned>::type == page_growth_policy<>");

        record_assertion(
            ok,
            selected::strategy == DBufferGrowthStrategy::page_aligned,
            "select_growth_policy<page_aligned>::type::strategy == page_aligned");

        record_assertion(
            ok,
            selected::can_grow == true,
            "select_growth_policy<page_aligned>::type::can_grow == true");

        // default page size is 4096
        record_assertion(
            ok,
            selected::page_size == 4096,
            "select_growth_policy<page_aligned>::type::page_size == 4096");
    }

    // --- alias parity: select_growth_policy_t<S> == typename ::type ---
    {
        // none
        D_STATIC_ASSERT(
            (std::is_same<select_growth_policy_t<DBufferGrowthStrategy::none>,
                          typename select_growth_policy<
                              DBufferGrowthStrategy::none>::type>::value),
            "select_growth_policy_t<none> must alias ::type");

        record_assertion(ok,
                         (std::is_same<
                select_growth_policy_t<DBufferGrowthStrategy::none>,
                typename select_growth_policy<
                    DBufferGrowthStrategy::none>::type>::value),
                         "select_growth_policy_t<none> aliases ::type");

        // linear
        D_STATIC_ASSERT(
            (std::is_same<select_growth_policy_t<DBufferGrowthStrategy::linear>,
                          typename select_growth_policy<
                              DBufferGrowthStrategy::linear>::type>::value),
            "select_growth_policy_t<linear> must alias ::type");

        record_assertion(ok,
                         (std::is_same<
                select_growth_policy_t<DBufferGrowthStrategy::linear>,
                typename select_growth_policy<
                    DBufferGrowthStrategy::linear>::type>::value),
                         "select_growth_policy_t<linear> aliases ::type");

        // exponential
        D_STATIC_ASSERT(
            (std::is_same<
                 select_growth_policy_t<DBufferGrowthStrategy::exponential>,
                 typename select_growth_policy<
                     DBufferGrowthStrategy::exponential>::type>::value),
            "select_growth_policy_t<exponential> must alias ::type");

        record_assertion(ok,
                         (std::is_same<
                select_growth_policy_t<DBufferGrowthStrategy::exponential>,
                typename select_growth_policy<
                    DBufferGrowthStrategy::exponential>::type>::value),
                         "select_growth_policy_t<exponential> aliases ::type");

        // page_aligned
        D_STATIC_ASSERT(
            (std::is_same<
                 select_growth_policy_t<DBufferGrowthStrategy::page_aligned>,
                 typename select_growth_policy<
                     DBufferGrowthStrategy::page_aligned>::type>::value),
            "select_growth_policy_t<page_aligned> must alias ::type");

        record_assertion(ok,
                         (std::is_same<
                select_growth_policy_t<DBufferGrowthStrategy::page_aligned>,
                typename select_growth_policy<
                    DBufferGrowthStrategy::page_aligned>::type>::value),
                         "select_growth_policy_t<page_aligned> aliases ::type");
    }

    // --- distinctness: no two enumerators map to the same policy ---
    {
        D_STATIC_ASSERT(
            (!std::is_same<select_growth_policy_t<DBufferGrowthStrategy::none>,
                           select_growth_policy_t<
                               DBufferGrowthStrategy::linear>>::value),
            "none and linear must map to distinct policies");

        D_STATIC_ASSERT(
            (!std::is_same<select_growth_policy_t<
                               DBufferGrowthStrategy::linear>,
                           select_growth_policy_t<
                               DBufferGrowthStrategy::exponential>>::value),
            "linear and exponential must map to distinct policies");

        D_STATIC_ASSERT(
            (!std::is_same<select_growth_policy_t<
                               DBufferGrowthStrategy::exponential>,
                           select_growth_policy_t<
                               DBufferGrowthStrategy::page_aligned>>::value),
            "exponential and page_aligned must map to distinct policies");

        D_STATIC_ASSERT(
            (!std::is_same<select_growth_policy_t<DBufferGrowthStrategy::none>,
                           select_growth_policy_t<
                               DBufferGrowthStrategy::page_aligned>>::value),
            "none and page_aligned must map to distinct policies");

        record_assertion(ok,
                         (!std::is_same<
                select_growth_policy_t<DBufferGrowthStrategy::none>,
                select_growth_policy_t<DBufferGrowthStrategy::linear>>::value),
                         "select_growth_policy: none vs linear are distinct");

        record_assertion(
            ok,
            (!std::is_same<select_growth_policy_t<
                               DBufferGrowthStrategy::linear>,
                           select_growth_policy_t<
                               DBufferGrowthStrategy::exponential>>::value),
            "select_growth_policy: linear vs exponential are distinct");

        record_assertion(
            ok,
            (!std::is_same<select_growth_policy_t<
                               DBufferGrowthStrategy::exponential>,
                           select_growth_policy_t<
                               DBufferGrowthStrategy::page_aligned>>::value),
            "select_growth_policy: exponential vs page_aligned are distinct");

        record_assertion(
            ok,
            (!std::is_same<select_growth_policy_t<DBufferGrowthStrategy::none>,
                           select_growth_policy_t<
                               DBufferGrowthStrategy::page_aligned>>::value),
            "select_growth_policy: none vs page_aligned are distinct");
    }

    return ok;

    return ok;
}

/*
tests_select_cursor_policy
  Covers select_cursor_policy and its alias select_cursor_policy_t.
  Tests the following:
  - DBufferCursorModel::write_only -> DWriteOnlyCursorPolicy
  - DBufferCursorModel::dual       -> DDualCursorPolicy
  - select_cursor_policy_t<M> is identical to
    typename select_cursor_policy<M>::type for both models
  - the selected policy carries the matching ::model constant
  - the two cursor models map to distinct, non-equivalent policy
    types
*/
bool
tests_select_cursor_policy()
{
    bool ok = true;

    // --- write_only -> DWriteOnlyCursorPolicy ---
    {
        using selected =
            typename select_cursor_policy<
                DBufferCursorModel::write_only>::type;

        D_STATIC_ASSERT((std::is_same<selected, DWriteOnlyCursorPolicy>::value),
                        "select_cursor_policy<write_only>::type must be "
                        "write_only_cursor_policy");

        record_assertion(
            ok,
            (std::is_same<selected, DWriteOnlyCursorPolicy>::value),
            "select_cursor_policy<write_only>::type == write_only_cursor_policy");

        record_assertion(
            ok,
            selected::model == DBufferCursorModel::write_only,
            "select_cursor_policy<write_only>::type::model == write_only");

        record_assertion(
            ok,
            selected::has_read_cursor == false,
            "select_cursor_policy<write_only>::type::has_read_cursor == false");
    }

    // --- dual -> DDualCursorPolicy ---
    {
        using selected =
            typename select_cursor_policy<
                DBufferCursorModel::dual>::type;

        D_STATIC_ASSERT(
            (std::is_same<selected, DDualCursorPolicy>::value),
            "select_cursor_policy<dual>::type must be dual_cursor_policy");

        record_assertion(
            ok,
            (std::is_same<selected, DDualCursorPolicy>::value),
            "select_cursor_policy<dual>::type == dual_cursor_policy");

        record_assertion(ok,
                         selected::model == DBufferCursorModel::dual,
                         "select_cursor_policy<dual>::type::model == dual");

        record_assertion(
            ok,
            selected::has_read_cursor == true,
            "select_cursor_policy<dual>::type::has_read_cursor == true");
    }

    // --- alias parity: select_cursor_policy_t<M> == typename ::type ---
    {
        // write_only
        D_STATIC_ASSERT(
            (std::is_same<select_cursor_policy_t<
                              DBufferCursorModel::write_only>,
                          typename select_cursor_policy<
                              DBufferCursorModel::write_only>::type>::value),
            "select_cursor_policy_t<write_only> must alias ::type");

        record_assertion(ok,
                         (std::is_same<
                select_cursor_policy_t<DBufferCursorModel::write_only>,
                typename select_cursor_policy<
                    DBufferCursorModel::write_only>::type>::value),
                         "select_cursor_policy_t<write_only> aliases ::type");

        // dual
        D_STATIC_ASSERT(
            (std::is_same<select_cursor_policy_t<DBufferCursorModel::dual>,
                          typename select_cursor_policy<
                              DBufferCursorModel::dual>::type>::value),
            "select_cursor_policy_t<dual> must alias ::type");

        record_assertion(ok,
                         (std::is_same<
                select_cursor_policy_t<DBufferCursorModel::dual>,
                typename select_cursor_policy<
                    DBufferCursorModel::dual>::type>::value),
                         "select_cursor_policy_t<dual> aliases ::type");
    }

    // --- distinctness: the two models map to different policies ---
    {
        D_STATIC_ASSERT((!std::is_same<select_cursor_policy_t<
                                           DBufferCursorModel::write_only>,
                                       select_cursor_policy_t<
                                           DBufferCursorModel::dual>>::value),
                        "write_only and dual must map to distinct policies");

        record_assertion(
            ok,
            (!std::is_same<
                select_cursor_policy_t<DBufferCursorModel::write_only>,
                select_cursor_policy_t<DBufferCursorModel::dual>>::value),
            "select_cursor_policy: write_only vs dual are distinct");
    }

    return ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
