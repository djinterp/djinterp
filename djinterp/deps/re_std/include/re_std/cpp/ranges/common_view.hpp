/*******************************************************************************
* re_std [ranges]                                                common_view.hpp
*
* common_view view header:
*   common_view - presents a range whose sentinel type differs from its
* iterator type as one where they match.
*
*   WHY IT IS NEEDED.  Every pre-C++20 algorithm takes two iterators of the
* SAME type.  A C++20 range may end at a sentinel of a different type - which
* is more efficient, since the sentinel can be an empty object testing a null
* terminator - and is therefore unusable with any of them.  common_view wraps
* both ends in common_iterator so the pair matches again.
*
*   IT IS NOT FREE, and that is why it is opt-in rather than automatic.  Every
* dereference and increment goes through common_iterator's tagged union, so
* the iterator is larger and each operation carries a branch.  Applying it to
* a range that is ALREADY common would pay that cost for nothing, which is why
* std requires the input not to be a common_range and why callers should reach
* for it only at the boundary with legacy code.
*
*   STD IS C++20; re_std IS C++11 - it needs only common_iterator, which
* re_std shipped at C++11 on 2026-08-13.
*
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::common_view, part of re_std's
* <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/common_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_RANGES_COMMON_VIEW_HPP
#define RE_STD_RANGES_COMMON_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure
#include "./common_range.hpp"               // common_range
#include "../type_traits/type_traits.hpp"   // type_traits
#include "../iterator/common_iterator.hpp"  // common_iterator
#include "./view_interface.hpp"             // view_interface
#include "./ranges_access.hpp"              // begin, end
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t


namespace re_std
{
namespace ranges
{

// common_view
//   class: a view whose begin() and end() have the same type.
template<typename View>
class common_view : public view_interface<common_view<View> >
{
public:
    // iterator
    //   type: a common_iterator, of one type for the view's begin and end.
    typedef common_iterator<iterator_t<View>, sentinel_t<View> > iterator;

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    common_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view over _base.
     *
     * @param[in] _base  the view whose ends to make one type.
     */
    explicit
    common_view(
        View _base
    )
        : m_base(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns a common_iterator at the underlying view's first element.
     *
     * @return an iterator of the type end() returns.
     */
    iterator begin() const
    {
        return iterator(ranges::begin(m_range()));
    }

    /**
     * @brief Returns a common_iterator holding the underlying view's sentinel.
     *
     * @return the end, of the same type as begin().
     */
    iterator end() const
    {
        return iterator(ranges::end(m_range()));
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

    View m_base;
};

}  // ranges


//==============================================================================
// 2.  VIEWS::COMMON
//==============================================================================

namespace views
{
    // common_fn
    //   class: closure-fn for common.
    struct common_fn : range_adaptor_closure<common_fn>
    {
        /**
         * @brief Gives _r an end that is an iterator, as views::common does: a
         *        range that has one already is only wrapped by views::all.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap.
         * @return the view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        typename conditional<
            common_range<typename internal::all_dispatch<R>::type>::value,
            typename internal::all_dispatch<R>::type,
            ranges::common_view<
                typename internal::all_dispatch<R>::type> >::type operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;
            typedef typename conditional<
                common_range<view_type>::value,
                view_type,
                ranges::common_view<view_type> >::type result_type;

            return result_type(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r)));
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR common_fn common = common_fn();
#else
    static RE_STD_CONSTEXPR common_fn common = common_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_COMMON_VIEW_HPP
