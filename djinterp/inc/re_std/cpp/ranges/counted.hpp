/*******************************************************************************
* djinterp [re_std]                                                  counted.hpp
*
* views::counted:
*   Some elements from an iterator on, as a range: a span, where they are in one
* piece.
*
* HOW TO USE
* ----------
*   Include this header for re_std::views::counted, part of re_std's <ranges>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/counted.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_COUNTED_HPP
#define RE_STD_RANGES_COUNTED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../iterator/counted_iterator.hpp"   // counted_iterator
#include "../iterator/default_sentinel.hpp"   // default_sentinel_t
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_reference_t.hpp"   // iter_reference_t
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../memory/to_address.hpp"           // to_address
#include "../span/span.hpp"                   // span
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./subrange.hpp"                     // subrange


namespace re_std
{

namespace internal
{

    // counted_way
    //   trait: how a view of an iterator and a number is made: 2 a span, for
    // the elements are in one piece, 1 a subrange of two iterators, 0 a
    // subrange of one that counts.
    template<typename Iter>
    struct counted_way
        : integral_constant<
              int,
              ( is_contiguous_iterator<Iter>::value
                ? 2
                : ( is_random_access_iterator<Iter>::value ? 1 : 0 ) )>
    {};

    // counted_view
    //   trait: the type of that view: a subrange of one that counts.
    template<typename Iter,
             int      Way = counted_way<Iter>::value>
    struct counted_view
        : type_identity<ranges::subrange<counted_iterator<Iter>,
                                         default_sentinel_t> >
    {};

    // counted_view<Iter, 1>
    //   trait: a subrange of two iterators.
    template<typename Iter>
    struct counted_view<Iter, 1>
        : type_identity<ranges::subrange<Iter> >
    {};

    // counted_view<Iter, 2>
    //   trait: a span.
    template<typename Iter>
    struct counted_view<Iter, 2>
        : type_identity<span<
              typename remove_reference<iter_reference_t<Iter> >::type> >
    {};

    // counted_fn
    //   struct: views::counted.
    struct counted_fn
    {
        /**
         * @brief Makes a view of some elements from an iterator on.
         *
         * @param[in] _first  the iterator, forwarded.
         * @param[in] _count  how many.
         * @return the view: a span, where they are in one piece.
         */
        template<typename Iter,
                 typename enable_if<
                     ( (is_any_iterator<typename decay<Iter>::type>::value) &&
                       (is_convertible<Iter,
                                       typename decay<Iter>::type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        typename counted_view<typename decay<Iter>::type>::type
        operator()(
            Iter&&                                        _first,
            iter_difference_t<typename decay<Iter>::type> _count
        ) const
        {
            return of(re_std::forward<Iter>(_first),
                      _count,
                      counted_way<typename decay<Iter>::type>());
        }

    private:
        /**
         * @brief Makes a span.
         *
         * @param[in] _first  the iterator.
         * @param[in] _count  how many.
         * @return the span.
         */
        template<typename Iter>
        static RE_STD_CONSTEXPR
        typename counted_view<Iter>::type
        of(
            Iter                    _first,
            iter_difference_t<Iter> _count,
            integral_constant<int, 2>
        )
        {
            return typename counted_view<Iter>::type(re_std::to_address(_first),
                                             static_cast<std::size_t>(_count));
        }

        /**
         * @brief Makes a subrange of two iterators.
         *
         * @param[in] _first  the iterator.
         * @param[in] _count  how many.
         * @return the subrange.
         */
        template<typename Iter>
        static RE_STD_CONSTEXPR
        typename counted_view<Iter>::type
        of(
            Iter                    _first,
            iter_difference_t<Iter> _count,
            integral_constant<int, 1>
        )
        {
            return typename counted_view<Iter>::type(_first, _first + _count);
        }

        /**
         * @brief Makes a subrange of an iterator that counts.
         *
         * @param[in] _first  the iterator.
         * @param[in] _count  how many.
         * @return the subrange.
         */
        template<typename Iter>
        static RE_STD_CONSTEXPR
        typename counted_view<Iter>::type
        of(
            Iter                    _first,
            iter_difference_t<Iter> _count,
            integral_constant<int, 0>
        )
        {
            return typename counted_view<Iter>::type(
                counted_iterator<Iter>(re_std::move(_first), _count),
                default_sentinel_t());
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // counted
    //   object: makes a view of some elements from an iterator on.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::counted_fn counted{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_COUNTED_HPP
