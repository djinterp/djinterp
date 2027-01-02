/*******************************************************************************
* djinterp [re_std]                                               empty_view.hpp
*
* empty_view, and views::empty:
*   A view of no element.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::empty_view and re_std::views::empty,
* part of re_std's <ranges>; it needs C++11.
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
* path:      /inc/re_std/cpp/ranges/empty_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_EMPTY_VIEW_HPP
#define RE_STD_RANGES_EMPTY_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range
#include "./view_interface.hpp"            // view_interface


namespace re_std
{

namespace ranges
{

// empty_view
//   class: a view of no element of a Type.
template<typename Type>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((is_object<Type>::value))
#endif
class empty_view
    : public view_interface<empty_view<Type> >
{
    static_assert(is_object<Type>::value,
        "re_std::ranges::empty_view<Type>: Type is an object's");

public:
    /**
     * @brief Gives where nothing begins.
     *
     * @return a null pointer.
     */
    static RE_STD_CONSTEXPR
    Type*
    begin() RE_STD_NOEXCEPT
    {
        return nullptr;
    }

    /**
     * @brief Gives where it ends.
     *
     * @return a null pointer.
     */
    static RE_STD_CONSTEXPR
    Type*
    end() RE_STD_NOEXCEPT
    {
        return nullptr;
    }

    /**
     * @brief Gives a pointer to no element.
     *
     * @return a null pointer.
     */
    static RE_STD_CONSTEXPR
    Type*
    data() RE_STD_NOEXCEPT
    {
        return nullptr;
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return 0.
     */
    static RE_STD_CONSTEXPR
    std::size_t
    size() RE_STD_NOEXCEPT
    {
        return 0;
    }

    /**
     * @brief Says whether there is none.
     *
     * @return true.
     */
    static RE_STD_CONSTEXPR
    bool
    empty() RE_STD_NOEXCEPT
    {
        return true;
    }
};

}  // ranges

using ranges::empty_view;

// enable_borrowed_range<empty_view<Type> >
//   trait: true: its iterators have all that they need.
template<typename Type>
struct enable_borrowed_range<ranges::empty_view<Type> >
    : true_type
{};

namespace ranges
{

namespace views
{

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // empty
    //   object: a view of no element of a Type.
    template<typename Type>
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR empty_view<Type> empty{};

#else

    /**
     * @brief Gives a view of no element of a Type: an object from C++14 on,
     *        `empty<int>`, and a function here, `empty<int>()`.
     *
     * @return the view.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_INLINE
    empty_view<Type>
    empty() RE_STD_NOEXCEPT
    {
        return empty_view<Type>();
    }

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_EMPTY_VIEW_HPP
