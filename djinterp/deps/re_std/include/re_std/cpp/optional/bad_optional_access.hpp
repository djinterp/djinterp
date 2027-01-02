/*******************************************************************************
* re_std [optional]                                      bad_optional_access.hpp
*
* bad_optional_access exception class:
*   Thrown by optional<T>::value() when called on a disengaged optional.
* When exceptions are unavailable in the build environment (i.e. neither
* <typeinfo> nor <exception> is present per the env detection macros),
* the trait is still provided as a standalone class - but optional's
* value() will not throw on disengaged access (behavior becomes UB,
* matching the policy used by any_cast).
*
*   STANDARD STATUS:
*   Introduced in C++17 alongside std::optional. re_std provides it on
* C++11+, since the rest of the optional module targets that floor.
*
*   TIERED IMPLEMENTATION:
*   Mirrors bad_any_cast's tier strategy:
*     - Tier 1: <exception> available - inherits std::exception, what()
*       is virtual override noexcept.
*     - Tier 2: neither <typeinfo> nor <exception> available - standalone
*       class with no base, non-virtual what(). Cannot be caught by
*       catch(std::exception&).
*   There is no <typeinfo>-only tier (unlike bad_any_cast's std::bad_cast
*   case): bad_optional_access has no logical typeinfo parent.
*
*   PORTABILITY:
*   Available on C++11 and later.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bad_optional_access, part of re_std's
* <optional>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/optional/bad_optional_access.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_BAD_OPTIONAL_ACCESS_HPP
#define RE_STD_OPTIONAL_BAD_OPTIONAL_ACCESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <exception>  // exception
#else
    // std (std::abort - the only honest action with exceptions off)
    // std
    #include <cstdlib>  // abort
#endif

namespace re_std
{

    // bad_optional_access
    //   class: exception type thrown by optional<T>::value() when the
    //          optional is disengaged. Inherits std::exception when
    //          available, otherwise is standalone.
    class bad_optional_access
    #if RE_STD_HAS_EXCEPTIONS
        : public std::exception
    #endif
    {
    public:

        /**
         * @brief Makes the exception.
         *
         * @note    Not constexpr, as std's is not: on Tier 1 the base's
         *          constructor is not constexpr before C++26, and a constexpr
         *          constructor that can never give a constant expression is
         *          ill-formed.
         */
        bad_optional_access() RE_STD_NOEXCEPT
        {}

        /**
         * @brief Describes the error.
         *
         * @note    override and noexcept on Tier 1, as std::exception's virtual
         *          requires; on Tier 2, with no base, a plain member.
         *
         * @return a static string: "bad optional access".
         */
        const char* what() const RE_STD_NOEXCEPT
        #if RE_STD_HAS_EXCEPTIONS
            override
        #endif
        {
            return "bad optional access";
        }

    };  // class bad_optional_access

namespace internal
{

    /**
     * @brief Reports access to a disengaged optional: throws
     *        bad_optional_access, or aborts with exceptions off.
     *
     * @note    A function, not a throw at each call: value() is constexpr, and
     *          its conditional expression could not take a throw-expression
     *          before C++14; the call keeps it valid at every tier, with the
     *          exceptions-off handling in one place.
     * @note    Not constexpr: it never succeeds, so it is never part of a
     *          constant evaluation, and value() stays constexpr on the paths
     *          that do not reach it.
     * @note    With exceptions off there is nothing to report the error with
     *          and no value to return; aborting beats handing back a reference
     *          to uninitialized storage.
     */
    RE_STD_INLINE
    void
    throw_bad_optional_access()
    {
    #if RE_STD_HAS_EXCEPTIONS
        throw bad_optional_access();
    #else
        ::std::abort();
    #endif

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_BAD_OPTIONAL_ACCESS_HPP
