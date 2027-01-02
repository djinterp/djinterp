/*******************************************************************************
* re_std [memory]                                             default_delete.hpp
*
* the default deleter for unique_ptr:
*   default_delete<T>     -  calls `delete _p` on its argument.
*   default_delete<T[]>   -  calls `delete[] _p` on its argument,
*                             SFINAE-restricted to convertible types.
*
* both specialisations:
*   - are default-constructible and trivially copyable;
*   - require T to be a complete type at the point operator() is
*     instantiated (this is not optional - deleting an incomplete-type
*     pointer is undefined behaviour, and the static_assert here
*     catches it at compile time);
*   - have a templated converting constructor on C++11+, gated on
*     re_std::is_convertible. The array specialisation's converting
*     constructor uses the array-of-pointer-to-array form
*     (U(*)[] -> T(*)[]) per [unique.ptr.dltr.dflt1]/2.
*
* HOW TO USE
* ----------
*   Include this header for re_std::default_delete, part of re_std's <memory>;
* it needs C++11 or later.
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
*   The class itself ships, but the converting constructor is omitted
* (it requires is_convertible, which is C++11+ in re_std). This is
* sufficient for unique_ptr's basic use; covariant deleter conversions
* are a C++11+ feature.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/memory/default_delete.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_DEFAULT_DELETE_HPP
#define RE_STD_MEMORY_DEFAULT_DELETE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../type_traits/enable_if.hpp"       // enable_if
    #include "../type_traits/is_convertible.hpp"  // is_convertible
#endif


namespace re_std
{

// =============================================================================
// default_delete  -  scalar specialisation
// =============================================================================

// default_delete<T>
//   class: invokes `delete _p` on its argument.
template<typename T>
struct default_delete
{
    /**
     * @brief Makes the deleter; it has no state.
     */
    RE_STD_CONSTEXPR
    default_delete() RE_STD_NOEXCEPT
    {
    }

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Converts a default_delete<U>, where U* converts to T*:
         *        default_delete<Base> from default_delete<Derived>.
         */
        template<typename U>
        default_delete(
            const default_delete<U>&,
            typename enable_if < is_convertible<U*, T*>::value, int >::type = 0
        ) RE_STD_NOEXCEPT
        {
        }

    #endif

    /**
     * @brief Deletes _p with delete.
     *
     * @param[in] _p  the pointer; null does nothing.
     * @pre    T is complete: an incomplete T is a hard error here, not a silent
     *         leak.
     */
    void operator()(
        T* _p
    ) const
    {
        // force a hard error if T is incomplete. The sizeof check
        // is the canonical idiom: incomplete types have no size, so
        // the array-bound expression is ill-formed.
        typedef char type_must_be_complete[sizeof(T) ? 1 : -1];
        (void)sizeof(type_must_be_complete);

        delete _p;

        return;
    }
};

// =============================================================================
// default_delete<T[]>  -  array specialisation
// =============================================================================

// default_delete<T[]>
//   class: invokes `delete[] _p` on its argument. The converting
// ctor and operator() are SFINAE-restricted to types that are
// array-of-pointer-to-array convertible to T[], not merely
// convertible to T*. This is what makes the array form refuse
// covariant Derived[] -> Base[] conversion (which would be a
// violation of C-style array layout invariants).
template<typename T>
struct default_delete<T[]>
{
    /**
     * @brief Makes the array deleter; it has no state.
     */
    RE_STD_CONSTEXPR
    default_delete() RE_STD_NOEXCEPT
    {
    }

    /**
     * @brief Converts a default_delete<U[]>, where U(*)[] converts to T(*)[].
     */
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER

        template<typename U>
        default_delete(
            const default_delete<U[]>&,
            typename enable_if
            <
                is_convertible<U(*)[], T(*)[]>::value,
                int
            >::type = 0
        ) RE_STD_NOEXCEPT
        {
        }

        /**
         * @brief Deletes the array _p with delete[], for a U* that converts as
         *        an array's pointer may.
         *
         * @param[in] _p  the pointer; null does nothing.
         * @pre    The element type is complete.
         */
        template<typename U>
        typename enable_if
        <
            is_convertible<U(*)[], T(*)[]>::value,
            void
        >::type operator()(
            U* _p
        ) const
        {
            typedef char element_must_be_complete[sizeof(U) ? 1 : -1];
            (void)sizeof(element_must_be_complete);

            delete[] _p;
        }

    #else

        /**
         * @brief Deletes the array _p with delete[] (C++98/03: the same type
         *        only, no converting delete).
         *
         * @param[in] _p  the pointer; null does nothing.
         * @pre    T is complete.
         */
        void operator()(
            T* _p
        ) const
        {
            typedef char type_must_be_complete[sizeof(T) ? 1 : -1];
            (void)sizeof(type_must_be_complete);

            delete[] _p;

            return;
        }

    #endif
};

}  // re_std


#endif  // RE_STD_MEMORY_DEFAULT_DELETE_HPP
