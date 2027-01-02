/*******************************************************************************
* djinterp [re_std]                                              single_view.hpp
*
* single_view, and views::single:
*   A view of one element, which is in the view.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::single_view and
* re_std::views::single, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/single_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_SINGLE_VIEW_HPP
#define RE_STD_RANGES_SINGLE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../memory/addressof.hpp"         // addressof
#include "../optional/in_place.hpp"        // in_place, in_place_t
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/move.hpp"             // move
#include "./movable_box.hpp"               // movable_box
#include "./view_interface.hpp"            // view_interface


namespace re_std
{

namespace ranges
{

// single_view
//   class: a view of the one element that is in it.
template<typename Type>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((is_object<Type>::value) &&
              (is_move_constructible<Type>::value))
#endif
class single_view
    : public view_interface<single_view<Type> >
{
    static_assert( ( (is_object<Type>::value) &&
                     (is_move_constructible<Type>::value) ),
        "re_std::ranges::single_view<Type>: Type is an object's that can be "
        "moved");

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = Type,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    single_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_value()
    {}

    /**
     * @brief Makes one of a copy of a value.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR explicit
    single_view(
        const Type& _value
    ) noexcept(is_nothrow_copy_constructible<Type>::value)
        : m_value(_value)
    {}

    /**
     * @brief Makes one of a value, by moving it.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR explicit
    single_view(
        Type&& _value
    ) noexcept(is_nothrow_move_constructible<Type>::value)
        : m_value(re_std::move(_value))
    {}

    /**
     * @brief Makes one of what its value is made of.
     *
     * @param[in] _args  that, forwarded.
     */
    template<typename... Args,
             typename enable_if<is_constructible<Type, Args...>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR explicit
    single_view(
        in_place_t,
        Args&&... _args
    ) noexcept(is_nothrow_constructible<Type, Args...>::value)
        : m_value(in_place, re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Gives where the element is.
     *
     * @return a pointer to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type*
    begin() RE_STD_NOEXCEPT
    {
        return data();
    }

    /**
     * @brief Gives where the element is, of a const one.
     *
     * @return a pointer to it.
     */
    RE_STD_CONSTEXPR
    const Type*
    begin() const RE_STD_NOEXCEPT
    {
        return data();
    }

    /**
     * @brief Gives where the view ends.
     *
     * @return a pointer past the element.
     */
    RE_STD_CONSTEXPR_CPP14
    Type*
    end() RE_STD_NOEXCEPT
    {
        return data() + 1;
    }

    /**
     * @brief Gives where the view ends, of a const one.
     *
     * @return a pointer past the element.
     */
    RE_STD_CONSTEXPR
    const Type*
    end() const RE_STD_NOEXCEPT
    {
        return data() + 1;
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return 1.
     */
    static RE_STD_CONSTEXPR
    std::size_t
    size() RE_STD_NOEXCEPT
    {
        return 1;
    }

    /**
     * @brief Says whether there is none.
     *
     * @return false.
     */
    static RE_STD_CONSTEXPR
    bool
    empty() RE_STD_NOEXCEPT
    {
        return false;
    }

    /**
     * @brief Gives where the element is.
     *
     * @return a pointer to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type*
    data() RE_STD_NOEXCEPT
    {
        return re_std::addressof(*m_value);
    }

    /**
     * @brief Gives where the element is, of a const one.
     *
     * @return a pointer to it.
     */
    RE_STD_CONSTEXPR
    const Type*
    data() const RE_STD_NOEXCEPT
    {
        return re_std::addressof(*m_value);
    }

private:
    RE_STD_NO_UNIQUE_ADDRESS re_std::internal::movable_box<Type> m_value;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Type>
single_view(
    Type
) -> single_view<Type>;

#endif

}  // ranges

using ranges::single_view;

namespace internal
{

    // single_fn
    //   struct: views::single.
    struct single_fn
    {
        /**
         * @brief Makes a view of one element.
         *
         * @param[in] _value  the element, forwarded.
         * @return the view.
         */
        template<typename Type,
                 typename enable_if<
                     ( (is_object<typename decay<Type>::type>::value)  &&
                       (is_move_constructible<
                            typename decay<Type>::type>::value)        &&
                       (is_constructible<typename decay<Type>::type,
                                         Type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::single_view<typename decay<Type>::type>
        operator()(
            Type&& _value
        ) const
        {
            return ranges::single_view<typename decay<Type>::type>(
                re_std::forward<Type>(_value));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // single
    //   object: makes a view of one element.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::single_fn single{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SINGLE_VIEW_HPP
