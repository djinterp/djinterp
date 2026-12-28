/*******************************************************************************
* djinterp [re_std]                                                 raw_make.hpp
*
* raw_make:
*   Makes an object at a place, of what a function gives. Where that is an
* object of the same type it is made there at once, from C++17 on, and not
* moved there from another place (LWG 3918).
*
*   raw_copied and raw_moved are the functions: they give what an iterator
* points at, the second to be moved from, unless it is not there but made each
* time.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <memory> instead.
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
* path:      /inc/re_std/cpp/memory/raw_make.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RAW_MAKE_HPP
#define RE_STD_MEMORY_RAW_MAKE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <new>  // placement new
// re_std
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "../utility/declval.hpp"          // declval
#include "./construct_at.hpp"              // construct_at


namespace re_std
{

namespace internal
{

    // raw_copied
    //   struct: gives what an iterator points at.
    template<typename Iter>
    struct raw_copied
    {
        Iter& from;

        /**
         * @brief Gives it.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        decltype(*re_std::declval<Iter&>())
        operator()() const
        {
            return *from;
        }
    };

    // raw_moved
    //   struct: gives what an iterator points at, to be moved from where that
    // is a place.
    template<typename Iter>
    struct raw_moved
    {
        // reference
        //   type: what *from is.
        typedef decltype(*re_std::declval<Iter&>()) reference;
        // type
        //   type: what is given.
        typedef typename conditional<
            is_lvalue_reference<reference>::value,
            typename remove_reference<reference>::type&&,
            reference>::type type;

        Iter& from;

        /**
         * @brief Gives it.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        type
        operator()() const
        {
            return static_cast<type>(*from);
        }
    };

    /**
     * @brief Makes an object.
     *
     * @param[in] _place  where.
     * @param[in] _giver  what gives what it is made of.
     */
    template<typename Type,
             typename Giver>
    RE_STD_CONSTEXPR_CPP20
    void
    raw_make(
        Type*        _place,
        const Giver& _giver
    )
    {
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // what cannot be moved has to wait for C++26 there
        if constexpr (is_constructible<Type, decltype(_giver())>::value)
        {
            if (re_std::is_constant_evaluated())
            {
                re_std::construct_at(
                    const_cast<typename remove_cv<Type>::type*>(_place),
                    _giver());

                return;
            }
        }
#endif
        ::new (const_cast<void*>(static_cast<const volatile void*>(_place)))
            Type(_giver());

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RAW_MAKE_HPP
