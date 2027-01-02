/*******************************************************************************
* djinterp [re_std]                                                      all.hpp
*
* views::all, and all_t, the type of what it gives:
*   A view of a range: the range itself where it is a view, a ref_view where it
* is an lvalue, and an owning_view where it is an rvalue. Every adaptor makes
* one of what it is given.
*
* HOW TO USE
* ----------
*   Include this header for re_std::views::all and re_std::views::all_t, part of
* re_std's <ranges>; it needs C++11 or later. re_std::views is
* re_std::ranges::views.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/ranges/all.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.12
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ALL_HPP
#define RE_STD_RANGES_ALL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_...
#include "../utility/forward.hpp"          // forward
#include "./owning_view.hpp"               // owning_view
#include "./range_adaptor_closure.hpp"     // range_adaptor_closure
#include "./range_checks.hpp"              // is_range and its kin
#include "./ref_view.hpp"                  // ref_view


namespace re_std
{

namespace internal
{

    // all_way
    //   trait: how views::all makes a view of a Range: 1 as the view that it
    // is, 2 as one that refers to it, 3 as one that has it; 0 not at all.
    template<typename Range,
             bool     IsRange = is_range<Range>::value>
    struct all_way
        : integral_constant<int, 0>
    {};

    // all_way<Range, true>
    //   trait: asks.
    template<typename Range>
    struct all_way<Range, true>
        : integral_constant<int,
              ( is_view<typename decay<Range>::type>::value
                ? (is_constructible<typename decay<Range>::type,
                                    Range>::value ? 1 : 0)
                : ( is_lvalue_reference<Range>::value
                    ? 2
                    : ( is_viewable_range<Range>::value ? 3 : 0 ) ) )>
    {};

    // all_made
    //   trait: the type of the view.
    template<typename Range,
             int      Way = all_way<Range>::value>
    struct all_made
    {};

    template<typename Range>
    struct all_made<Range, 1>
    {
        // type
        //   type: the view's.
        typedef typename decay<Range>::type type;
    };

    template<typename Range>
    struct all_made<Range, 2>
    {
        // type
        //   type: the view's.
        typedef ranges::ref_view<typename remove_reference<Range>::type> type;
    };

    template<typename Range>
    struct all_made<Range, 3>
    {
        // type
        //   type: the view's.
        typedef ranges::owning_view<
            typename remove_reference<Range>::type> type;
    };

    // all_fn
    //   struct: views::all.
    struct all_fn
        : ranges::range_adaptor_closure<all_fn>
    {
        /**
         * @brief Makes a view of a range.
         *
         * @param[in] _range  the range, forwarded.
         * @return the range itself, where it is a view; one that refers to it,
         *         where it stays where it is; one that has it, where it is an
         *         rvalue.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        typename all_made<Range>::type
        operator()(
            Range&& _range
        ) const noexcept(
            is_nothrow_constructible<typename all_made<Range>::type,
                                     Range>::value)
        {
            return typename all_made<Range>::type(
                re_std::forward<Range>(_range));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // all
    //   object: makes a view of a range.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::all_fn all{};

    // all_t
    //   type: that of the view.
    template<typename Range>
    using all_t = typename re_std::internal::all_made<Range>::type;

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ALL_HPP
