/*******************************************************************************
* re_std [ranges]                                                 empty_view.hpp
*
* empty_view header:
*   Provides the C++20 zero-element view. empty_view<T> models a
* range of zero T values — useful as a neutral element in range
* algorithms, as a placeholder for conditional branches that
* return a view of T, and in template metaprogramming on view types.
*
*   PORTABILITY:
*   - Requires CRTP + view_interface, available C++11+.
*   - Begin/end/data are static constexpr member functions, matching
*     the C++20 contract (callable without an instance).
*   - Specialises enable_borrowed_range<empty_view<T>> to true:
*     there is no underlying storage to invalidate, so the
*     null pointers it yields are trivially borrowed.
*
*   COLOCATED:
*   re_std::views::empty<T>() — function template that returns an
* empty_view<T>{}. The C++20 spelling is the variable template
* views::empty<T> (no parens); the function form is portable across
* C++11–17 and equally cheap (returns an empty class by value).
*
* HOW TO USE
* ----------
*   Include this header for re_std::empty_view and re_std::views::empty, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/empty_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EMPTY_VIEW
    ----------
2.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
3.  VIEWS::EMPTY (COLOCATED CPO-LIKE HELPER)
    ----------------------------------------
*/

#ifndef RE_STD_RANGES_EMPTY_VIEW_HPP
#define RE_STD_RANGES_EMPTY_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t

#include "./view_interface.hpp"         // view_interface
#include "./enable_borrowed_range.hpp"  // enable_borrowed_range


namespace re_std
{


//==============================================================================
// 1.  EMPTY_VIEW
//==============================================================================

// empty_view<Type>
//   class: zero-element view of Type. All accessors are static
// constexpr — no state is held.
template<typename Type>
class empty_view : public view_interface<empty_view<Type> >
{
public:
    /**
     * @brief Returns a null pointer, the view having no elements. Static: no
     *        instance is needed.
     *
     * @return a null Type*.
     */
    static RE_STD_CONSTEXPR
    Type* begin() RE_STD_NOEXCEPT
    {
        return RE_STD_NULLPTR;
    }

    /**
     * @brief Returns a null pointer, equal to begin(): the view is empty.
     *
     * @return a null Type*.
     */
    static RE_STD_CONSTEXPR
    Type* end() RE_STD_NOEXCEPT
    {
        return RE_STD_NULLPTR;
    }

    /**
     * @brief Returns a null pointer, so that code over contiguous ranges gets a
     *        valid, if degenerate, pointer.
     *
     * @return a null Type*.
     */
    static RE_STD_CONSTEXPR
    Type* data() RE_STD_NOEXCEPT
    {
        return RE_STD_NULLPTR;
    }

    /**
     * @brief Returns 0, as a std::size_t, as the C++20 empty_view does.
     *
     * @return 0.
     */
    static RE_STD_CONSTEXPR
    std::size_t size() RE_STD_NOEXCEPT
    {
        return 0;
    }

    /**
     * @brief Returns true. Hides view_interface's empty() with the constant
     *        answer.
     *
     * @return true.
     */
    static RE_STD_CONSTEXPR
    bool empty() RE_STD_NOEXCEPT
    {
        return true;
    }
};


//==============================================================================
// 2.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<empty_view<Type>>
//   trait: empty_view is a borrowed_range. The (null) iterators
// remain valid past the empty_view's lifetime trivially.
template<typename Type>
struct enable_borrowed_range<empty_view<Type> >
    : true_type
{};


//==============================================================================
// 3.  VIEWS::EMPTY (COLOCATED CPO-LIKE HELPER)
//==============================================================================

namespace views
{
    /**
     * @brief Returns an empty_view of Type.
     *
     * @note A function template, portable to C++11; C++20 spells it as the
     *       variable template views::empty<Type>, without the parentheses,
     *       which needs C++14, and returns the same empty object at the same
     *       cost.
     *
     * @return an empty_view<Type>.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_INLINE
    empty_view<Type>
    empty() RE_STD_NOEXCEPT
    {
        return empty_view<Type>();
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_EMPTY_VIEW_HPP
