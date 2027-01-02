/*******************************************************************************
* re_std [ranges]                                                owning_view.hpp
*
* owning_view header:
*   Provides the C++20 ownership-wrapping range adaptor. owning_view<R>
* holds a moved-in Range by value and forwards begin / end / size /
* empty / data to it, presenting a view over a range whose storage it
* owns. Used by views::all when the source range is a movable rvalue
* non-view.
*
*   PORTABILITY:
*   - Requires CRTP + view_interface + rvalue references + ref-
*     qualified member functions, available C++11+.
*   - Move-only by design — the copy ctor and copy assignment
*     operator are deleted. The C++20 contract makes copyability
*     conditional on whether Range is copyable; re_std takes the
*     conservative deletion to avoid surprising silent copies of
*     potentially expensive ranges.
*   - enable_borrowed_range<owning_view<R>> inherits from
*     enable_borrowed_range<R>: owning_view is borrowed only when
*     the underlying Range is itself a borrowed_range.
*
* HOW TO USE
* ----------
*   Include this header for re_std::owning_view, part of re_std's <ranges>; it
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
* path:      /include/re_std/cpp/ranges/owning_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OWNING_VIEW
    -----------
2.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
*/

#ifndef RE_STD_RANGES_OWNING_VIEW_HPP
#define RE_STD_RANGES_OWNING_VIEW_HPP 1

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
// 1.  OWNING_VIEW
//==============================================================================

// owning_view<Range>
//   class: view that owns the underlying Range by value. Moved-in
// at construction. Move-only.
template<typename Range>
class owning_view : public view_interface<owning_view<Range> >
{
public:
    /**
     * @brief Constructs the view holding a value-initialized Range, which must
     *        be default-constructible.
     */
    RE_STD_CONSTEXPR
    owning_view()
        : m_range()
    {}

    /**
     * @brief Constructs the view holding _r, moved in.
     *
     * @note There is no copying overload: an owning_view is where a range goes
     *       when its ownership moves.
     *
     * @param[in] _r  the range, moved from.
     */
    RE_STD_CONSTEXPR
    owning_view(
        Range&& _r
    )
        : m_range(static_cast<Range&&>(_r))
    {}

    // move ctor / move assign
    //   function: defaulted; transfers ownership of the held range.
    owning_view(owning_view&&) = default;

    owning_view& operator=(owning_view&&) = default;

    // copy ctor / copy assign — deleted (move-only).
    owning_view(owning_view const&) = delete;

    owning_view& operator=(owning_view const&) = delete;

    /**
     * @brief Returns the held range.
     *
     * @return a reference to the range.
     */
    RE_STD_CONSTEXPR_CPP14
    Range& base() & RE_STD_NOEXCEPT
    {
        return m_range;
    }

    /**
     * @brief Returns the held range.
     *
     * @return a const reference to the range.
     */
    RE_STD_CONSTEXPR
    Range const& base() const& RE_STD_NOEXCEPT
    {
        return m_range;
    }

    /**
     * @brief Returns the held range, to be moved out of an expiring view.
     *
     * @return an rvalue reference to the range.
     */
    RE_STD_CONSTEXPR_CPP14
    Range&& base() && RE_STD_NOEXCEPT
    {
        return static_cast<Range&&>(m_range);
    }

    /**
     * @brief Returns the held range, for completeness; rarely of use.
     *
     * @return a const rvalue reference to the range.
     */
    RE_STD_CONSTEXPR
    Range const&& base() const&& RE_STD_NOEXCEPT
    {
        return static_cast<Range const&&>(m_range);
    }

    /**
     * @brief Returns the held range's begin.
     *
     * @return re_std::begin of the range.
     */
    RE_STD_CONSTEXPR_CPP14
    auto begin() -> decltype(re_std::begin(re_std::declval<Range&>()))
    {
        return re_std::begin(m_range);
    }

    /**
     * @brief Returns the held range's begin.
     *
     * @return re_std::begin of the range.
     */
    RE_STD_CONSTEXPR
    auto begin() const
        -> decltype(re_std::begin(re_std::declval<Range const&>()))
    {
        return re_std::begin(m_range);
    }

    /**
     * @brief Returns the held range's end.
     *
     * @return re_std::end of the range.
     */
    RE_STD_CONSTEXPR_CPP14
    auto end() -> decltype(re_std::end(re_std::declval<Range&>()))
    {
        return re_std::end(m_range);
    }

    /**
     * @brief Returns the held range's end.
     *
     * @return re_std::end of the range.
     */
    RE_STD_CONSTEXPR
    auto end() const -> decltype(re_std::end(re_std::declval<Range const&>()))
    {
        return re_std::end(m_range);
    }

    /**
     * @brief Tests whether the held range is empty.
     *
     * @note Like size() and data(), it exists only where the range has the
     *       operation: its return type names it.
     *
     * @return re_std::empty of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR_CPP14
    auto empty() -> decltype(re_std::empty(re_std::declval<Base&>()))
    {
        return re_std::empty(m_range);
    }

    /**
     * @brief Tests whether the held range is empty.
     *
     * @return re_std::empty of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR
    auto empty() const
        -> decltype(re_std::empty(re_std::declval<Base const&>()))
    {
        return re_std::empty(m_range);
    }

    /**
     * @brief Returns the held range's size, where it has one.
     *
     * @return re_std::size of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR_CPP14
    auto size() -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        return re_std::size(m_range);
    }

    /**
     * @brief Returns the held range's size, where it has one.
     *
     * @return re_std::size of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR
    auto size() const -> decltype(re_std::size(re_std::declval<Base const&>()))
    {
        return re_std::size(m_range);
    }

    /**
     * @brief Returns the held range's data pointer, where it has one.
     *
     * @return re_std::data of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR_CPP14
    auto data() -> decltype(re_std::data(re_std::declval<Base&>()))
    {
        return re_std::data(m_range);
    }

    /**
     * @brief Returns the held range's data pointer, where it has one.
     *
     * @return re_std::data of the range.
     */
    template<typename Base = Range>
    RE_STD_CONSTEXPR
    auto data() const -> decltype(re_std::data(re_std::declval<Base const&>()))
    {
        return re_std::data(m_range);
    }

private:
    Range m_range;
};


//==============================================================================
// 2.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<owning_view<Range>>
//   trait: borrowed iff the underlying Range is itself borrowed.
// This is the correct conditional opt-in — most owning_view
// instances are NOT borrowed (they own their storage), but when the
// underlying Range happens to be borrowed (e.g. a subrange of
// pointers into separately-owned storage), the owning_view inherits
// that property.
template<typename Range>
struct enable_borrowed_range<owning_view<Range> >
    : enable_borrowed_range<Range>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_OWNING_VIEW_HPP
