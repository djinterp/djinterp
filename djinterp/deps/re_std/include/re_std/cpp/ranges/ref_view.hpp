/*******************************************************************************
* re_std [ranges]                                                   ref_view.hpp
*
* ref_view header:
*   Provides the C++20 reference-wrapping range adaptor. ref_view<R>
* holds a pointer to an external Range and forwards begin / end /
* size / empty / data to it, presenting a view over an unowned range.
* Used by views::all when the source range is an lvalue non-view.
*
*   PORTABILITY:
*   - Requires CRTP + view_interface + trailing return types,
*     available C++11+.
*   - Explicitly deletes the rvalue-Range constructor (a ref_view
*     bound to a temporary would dangle as soon as the constructor
*     returned). Matches the C++20 contract.
*   - Specialises enable_borrowed_range<ref_view<R>> to true. The
*     ref_view's iterators are the underlying range's iterators —
*     they remain valid regardless of the ref_view's lifetime
*     (the underlying range outlives the ref_view by construction).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ref_view, part of re_std's <ranges>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/ref_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REF_VIEW
    --------
2.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
*/

#ifndef RE_STD_RANGES_REF_VIEW_HPP
#define RE_STD_RANGES_REF_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../iterator/begin.hpp"        // begin
#include "../iterator/end.hpp"          // end
#include "../iterator/size.hpp"         // size
#include "../iterator/empty.hpp"        // empty
#include "../iterator/data.hpp"         // data
#include "../utility/declval.hpp"       // declval
#include "./view_interface.hpp"         // view_interface
#include "./enable_borrowed_range.hpp"  // enable_borrowed_range


namespace re_std
{


//==============================================================================
// 1.  REF_VIEW
//==============================================================================

// ref_view<Range>
//   class: view that holds a pointer to an external Range. begin /
// end / size / etc. forward to the underlying range. Construction
// from an rvalue Range is deleted.
template<typename Range>
class ref_view : public view_interface<ref_view<Range> >
{
public:
    /**
     * @brief Constructs a view of _r, holding its address.
     *
     * @param[in] _r  the range; it must outlive the ref_view.
     */
    RE_STD_CONSTEXPR
    ref_view(
        Range& _r
    ) RE_STD_NOEXCEPT
        : m_range(&_r)
    {}

    // value ctor (rvalue ref)
    //   function: explicitly deleted. Prevents binding a ref_view
    // to a temporary.
    ref_view(Range&&
         ) = delete;

    /**
     * @brief Returns the range the view refers to.
     *
     * @return a reference to the range.
     */
    RE_STD_CONSTEXPR
    Range& base() const RE_STD_NOEXCEPT
    {
        return *m_range;
    }

    /**
     * @brief Returns the range's begin.
     *
     * @return re_std::begin of the range.
     */
    RE_STD_CONSTEXPR
    auto begin() const -> decltype(re_std::begin(re_std::declval<Range&>()))
    {
        return re_std::begin(*m_range);
    }

    /**
     * @brief Returns the range's end.
     *
     * @return re_std::end of the range.
     */
    RE_STD_CONSTEXPR
    auto end() const -> decltype(re_std::end(re_std::declval<Range&>()))
    {
        return re_std::end(*m_range);
    }

    /**
     * @brief Tests whether the range is empty.
     *
     * @note Like size() and data(), it exists only where the range has the
     *       operation: its return type names it.
     *
     * @return re_std::empty of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR
    auto empty() const -> decltype(re_std::empty(re_std::declval<Base&>()))
    {
        return re_std::empty(*m_range);
    }

    /**
     * @brief Returns the range's size, where it has one.
     *
     * @return re_std::size of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        return re_std::size(*m_range);
    }

    /**
     * @brief Returns the range's data pointer, where it has one.
     *
     * @return re_std::data of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR
    auto data() const -> decltype(re_std::data(re_std::declval<Base&>()))
    {
        return re_std::data(*m_range);
    }

private:
    Range* m_range;
};


//==============================================================================
// 2.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<ref_view<Range>>
//   trait: ref_view is a borrowed_range. Its iterators are the
// underlying range's iterators, which by construction live in
// storage that outlives the ref_view.
template<typename Range>
struct enable_borrowed_range<ref_view<Range> >
    : true_type
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_REF_VIEW_HPP
