/*******************************************************************************
* djinterp [re_std]                                              common_view.hpp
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
* path:      /inc/re_std/cpp/ranges/common_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_RANGES_COMMON_VIEW_HPP
#define RE_STD_RANGES_COMMON_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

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
    iterator begin()
    {
        return iterator(ranges::begin(m_base));
    }

    /**
     * @brief Returns a common_iterator holding the underlying view's sentinel.
     *
     * @return the end, of the same type as begin().
     */
    iterator end()
    {
        return iterator(ranges::end(m_base));
    }

private:
    View m_base;
};

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_COMMON_VIEW_HPP
