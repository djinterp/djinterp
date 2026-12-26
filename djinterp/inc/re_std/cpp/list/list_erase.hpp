/*******************************************************************************
* djinterp [re_std]                                               list_erase.hpp
*
* erase and erase_if of a list:
*   every element that is equal to a value, or that a test is true of, goes; the
* others stay where they are.
*
*   C++20, BACK-PORTED to every level. They are what the list's own remove and
* remove_if do; erase takes a value of any type that an element compares with.
*
* HOW TO USE
* ----------
*   Include this header for erase and erase_if of re_std::list, part of re_std's
* <list>.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/list/list_erase.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_LIST_ERASE_HPP
#define RE_STD_LIST_ERASE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./list.hpp"        // list


namespace re_std
{

namespace internal
{

    // list_is_equal
    //   struct: a test: whether an element is equal to a value.
    template<typename Value>
    struct list_is_equal
    {
        /**
         * @brief Makes the test.
         *
         * @param[in] _value  the value, which has to last as long as the test.
         */
        RE_STD_CONSTEXPR explicit
        list_is_equal(
            const Value& _value
        ) RE_STD_NOEXCEPT
            : m_value(_value)
        {}

        /**
         * @brief Tests an element.
         *
         * @param[in] _element  the element.
         * @return true when it is equal.
         */
        template<typename Type>
        RE_STD_CONSTEXPR
        bool
        operator()(
            const Type& _element
        ) const
        {
            return (_element == m_value);
        }

    private:
        const Value& m_value;
    };

}  // internal

/**
 * @brief Takes every element that a test is true of out of a list.
 *
 * @param[in,out] _elements   the list.
 * @param[in]     _predicate  the test: true for an element that goes.
 * @return how many went.
 */
template<typename Type,
         typename Allocator,
         typename Predicate>
RE_STD_CONSTEXPR_CPP20
typename list<Type, Allocator>::size_type
erase_if(
    list<Type, Allocator>& _elements,
    Predicate              _predicate
)
{
    return _elements.remove_if(_predicate);
}

/**
 * @brief Takes every element equal to a value out of a list.
 *
 * @param[in,out] _elements  the list.
 * @param[in]     _value     the value; it may be one of the elements.
 * @return how many went.
 */
template<typename Type,
         typename Allocator,
         typename Value
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
                        = Type
#endif
        >
RE_STD_CONSTEXPR_CPP20
typename list<Type, Allocator>::size_type
erase(
    list<Type, Allocator>& _elements,
    const Value&           _value
)
{
    return _elements.remove_if(internal::list_is_equal<Value>(_value));
}

}  // re_std


#endif  // RE_STD_LIST_ERASE_HPP
