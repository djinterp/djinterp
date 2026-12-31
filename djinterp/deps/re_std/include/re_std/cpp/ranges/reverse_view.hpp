/*******************************************************************************
* re_std [ranges]                                               reverse_view.hpp
*
* reverse_view header:
*   Provides the C++20 reversal adaptor. reverse_view<V> presents
* the elements of an underlying bidirectional, common_range V in
* reverse order. Implemented as a thin wrapper around re_std::
* reverse_iterator (shipped <iterator> Phase 7b).
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + reverse_iterator.
*   - Requires V to be a common_range (iterator_t<V> == sentinel_t<V>).
*     The C++20 spec accepts non-common ranges by internally caching
*     ranges::next(begin(base), end(base)) to obtain an iterator at
*     the end position, then wrapping it; this path requires
*     common_iterator (deferred in <iterator> Phase 7c), so re_std's
*     reverse_view does NOT support non-common ranges. For those,
*     pipe through common_view (also deferred) once it ships, or
*     materialise to a subrange<iterator_t<V>, iterator_t<V>> with
*     a hand-advanced end iterator.
*   - Requires V to be bidirectional. Operator-- on the underlying
*     iterator is invoked during forward iteration of the reverse.
*   - enable_borrowed_range<reverse_view<V>> inherits from
*     enable_borrowed_range<V>: the reverse_iterators are valid
*     exactly as long as V's underlying iterators are valid.
*
*   COLOCATED:
*   re_std::views::reverse(r).
*
* HOW TO USE
* ----------
*   Include this header for re_std::reverse_view, re_std::views::reverse_fn and
* re_std::views::reverse, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/reverse_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REVERSE_VIEW
    ------------
2.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
3.  VIEWS::REVERSE
    --------------
*/

#ifndef RE_STD_RANGES_REVERSE_VIEW_HPP
#define RE_STD_RANGES_REVERSE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"    // conditional, integral_constant
#include "./common_range.hpp"                // common_range
#include "./sentinel_t.hpp"                  // sentinel_t
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator, operator
#include "../utility/declval.hpp"            // declval
#include "./view_interface.hpp"              // view_interface
#include "./iterator_t.hpp"                  // iterator_t
#include "./enable_borrowed_range.hpp"       // enable_borrowed_range
#include "./all.hpp"                         // all_dispatch
#include "./range_adaptor_closure.hpp"       // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  REVERSE_VIEW
//==============================================================================

// reverse_view<View>
//   class: presents View in reverse order via reverse_iterator.
// Requires View to be a bidirectional common_range.
template<typename View>
class reverse_view : public view_interface<reverse_view<View> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // iterator
    //   type: a reverse_iterator over the underlying view's iterator.
    typedef reverse_iterator<iterator_t<View> > iterator;

    // sentinel
    //   type: the iterator type again: a reversed view is a common range.
    typedef iterator sentinel;

    // is_common
    //   type: true_type where the underlying end is an iterator, so that the
    // view can be walked back from its end.
    typedef integral_constant<bool,
                              common_range<View>::value> is_common;

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    reverse_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view over _base.
     *
     * @param[in] _base  the view to walk backwards; a common_range.
     */
    RE_STD_CONSTEXPR
    reverse_view(
        View _base
    )
        : m_base(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns the underlying view.
     *
     * @return a copy of the underlying view.
     */
    RE_STD_CONSTEXPR
    View base() const
    {
        return m_base;
    }

    /**
     * @brief Returns a reverse_iterator over the underlying view's end.
     *
     * @return an iterator to the last underlying element.
     */
    iterator begin() const
    {
        return iterator(m_last(is_common()));
    }

    /**
     * @brief Returns a reverse_iterator over the underlying view's begin.
     *
     * @return the position before the first underlying element.
     */
    RE_STD_CONSTEXPR
    iterator end() const
    {
        return iterator(re_std::begin(m_range()));
    }

    /**
     * @brief Returns the underlying view's size, where it has one.
     *
     * @return re_std::size of the underlying view.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        return re_std::size(m_range());
    }

private:
    /**
     * @brief Returns the base as the range this view's iterators walk, which
     *        begin() needs on a const view as well.
     *
     * @return the base, not const.
     */
    RE_STD_CONSTEXPR
    View& m_range() const
    {
        return const_cast<View&>(m_base);
    }

    /**
     * @brief Returns the underlying end, where it is an iterator.
     *
     * @return the position past the last underlying element.
     */
    RE_STD_CONSTEXPR
    iterator_t<View> m_last(
        true_type
    ) const
    {
        return re_std::end(m_range());
    }

    /**
     * @brief Walks to the underlying end, where it is a sentinel.
     *
     * @return the position past the last underlying element.
     */
    iterator_t<View> m_last(
        false_type
    ) const
    {
        iterator_t<View> it = re_std::begin(m_range());
        sentinel_t<View> e  = re_std::end(m_range());
        // the only way to the end is through the elements
        while (it != e)
        {
            ++it;
        }

        return it;
    }

    View m_base;
};


//==============================================================================
// 2.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<reverse_view<V>>
//   trait: borrowed iff the underlying View is itself borrowed.
// The reverse_iterators wrap V's underlying iterators, so their
// validity exactly tracks V's.
template<typename View>
struct enable_borrowed_range<reverse_view<View> >
    : enable_borrowed_range<View>
{};


//==============================================================================
// 3.  VIEWS::REVERSE
//==============================================================================

namespace views
{
    // reverse_fn
    //   class: closure-fn for reverse. Pipe-able via the
    // range_adaptor_closure base.
    struct reverse_fn : range_adaptor_closure<reverse_fn>
    {
        /**
         * @brief Reverses _r, as views::reverse does.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap; a
         *                common_range.
         * @return a reverse_view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        reverse_view<typename internal::all_dispatch<R>::type> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;

            return reverse_view<view_type>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r))
            );
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR reverse_fn reverse = reverse_fn();
#else
    static RE_STD_CONSTEXPR reverse_fn reverse = reverse_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_REVERSE_VIEW_HPP
