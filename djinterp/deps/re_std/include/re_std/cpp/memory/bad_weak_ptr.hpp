/*******************************************************************************
* re_std [memory]                                               bad_weak_ptr.hpp
*
* exception type thrown by the shared_ptr(weak_ptr) constructor when
* the weak_ptr has already expired:
*   re_std::shared_ptr<T> p(my_weak_ptr);  // throws bad_weak_ptr
*                                          // if my_weak_ptr is expired
*
* tiered implementation, mirroring re_std::bad_any_cast and
* re_std::bad_optional_access:
*
*   RE_STD_HAS_EXCEPTIONS = 1   inherits std::exception, what()
*                                   is virtual + override + noexcept.
*   neither header available         standalone class with non-virtual
*                                   what(). Throwable and catchable by
*                                   type, but not via
*                                   `catch (std::exception&)`.
*
* what() returns "bad_weak_ptr" on every tier.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bad_weak_ptr, part of re_std's <memory>; it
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
* path:      /include/re_std/cpp/memory/bad_weak_ptr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_BAD_WEAK_PTR_HPP
#define RE_STD_MEMORY_BAD_WEAK_PTR_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <exception>  // exception
#endif


namespace re_std
{

// =============================================================================
// bad_weak_ptr
// =============================================================================

#if RE_STD_HAS_EXCEPTIONS

    // bad_weak_ptr
    //   class: thrown by shared_ptr(weak_ptr) when the weak_ptr is
    //          expired. Inherits std::exception.
    class bad_weak_ptr : public std::exception
    {
    public:
        /**
         * @brief Makes the exception a shared_ptr made from an expired weak_ptr
         *        throws.
         */
        bad_weak_ptr() RE_STD_NOEXCEPT
        {
        }

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            /**
             * @brief Describes the error (C++11 and later, overriding
             *        std::exception's).
             *
             * @return a static string: "bad_weak_ptr".
             */
            const char* what() const RE_STD_NOEXCEPT RE_STD_OVERRIDE
            {
                return "bad_weak_ptr";
            }
        #else
            /**
             * @brief Describes the error (C++98/03).
             *
             * @return a static string: "bad_weak_ptr".
             */
            const char* what() const RE_STD_NOEXCEPT
            {
                return "bad_weak_ptr";
            }
        #endif
    };

#else  // !RE_STD_HAS_EXCEPTIONS

    // bad_weak_ptr
    //   class: standalone fallback. Catchable by type only.
    class bad_weak_ptr
    {
    public:
        /**
         * @brief Makes the exception, where exceptions are off and it has no
         *        std::exception base.
         */
        bad_weak_ptr() RE_STD_NOEXCEPT
        {
        }

        /**
         * @brief Describes the error, where exceptions are off.
         *
         * @return a static string: "bad_weak_ptr".
         */
        const char* what() const RE_STD_NOEXCEPT
        {
            return "bad_weak_ptr";
        }
    };

#endif  // RE_STD_HAS_EXCEPTIONS

}  // re_std

#endif  // floor, for now


#endif  // RE_STD_MEMORY_BAD_WEAK_PTR_HPP
