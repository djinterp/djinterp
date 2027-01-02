/*******************************************************************************
* re_std [exception]                                     uncaught_exceptions.hpp
*
* in-flight-exception queries:
*   uncaught_exception() (singular, C++98; deprecated C++17; removed
* C++20) and uncaught_exceptions() (plural, C++17). The plural form is
* the useful one — it returns the *count* of in-flight exceptions, which
* lets a destructor tell "unwinding because of MY throw" apart from
* "unwinding past me". re_std:
*   - re-exports the std symbols where std has them;
*   - back-ports uncaught_exceptions() below C++17, but only to the
*     *boolean precision* that is portably linkable everywhere:
*     (uncaught_exception() ? 1 : 0). The exact in-flight COUNT is not
*     recovered pre-C++17 because the underlying counter is exposed
*     inconsistently across runtimes (libc++abi ships the extern "C"
*     __cxa_uncaught_exceptions; libstdc++ ships only the C++-mangled
*     std::uncaught_exceptions, gated behind C++17 headers), and re_std
*     will not emit a reference that may fail to link. Correct for the
*     common "is any exception in flight?" use; lossy for nested depth.
*   - retains uncaught_exception() past its C++20 removal as a thin shim
*     over uncaught_exceptions() > 0, honouring re_std's backwards-
*     compatibility goal. At C++17 the same shim is used so that re_std
*     never routes through the deprecated std::uncaught_exception (which
*     would surface -Wdeprecated-declarations at the call site).
*
* HOW TO USE
* ----------
*   Include this header for re_std::uncaught_exceptions and
* re_std::uncaught_exception, part of re_std's <exception>.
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
* path:      /include/re_std/cpp/exception/uncaught_exceptions.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_EXCEPTION_UNCAUGHT_EXCEPTIONS_HPP
#define RE_STD_EXCEPTION_UNCAUGHT_EXCEPTIONS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_HAS_EXCEPTIONS

    // std
    #include <exception>  // uncaught_exceptions, uncaught_exception


namespace re_std
{
    // uncaught_exceptions, the plural
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER

        // uncaught_exceptions
        //   function: using-declaration from std::uncaught_exceptions.
        using std::uncaught_exceptions;

    #else  // before C++17: a back-port to a count of 0 or 1

        /**
         * @brief Counts the exceptions in flight, as std::uncaught_exceptions
         *        does from C++17, to 1 at most: a back-port that can say
         *        whether any is in flight, but not how deep the unwinding
         *        goes.
         *
         * @return 1 when an exception is in flight; 0 otherwise.
         */
        inline
        int
        uncaught_exceptions() RE_STD_NOEXCEPT
        {
            return std::uncaught_exception() ? 1 : 0;
        }

    #endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

    // uncaught_exception, the singular
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER

        /**
         * @brief Tells whether an exception is in flight, over the plural
         *        form, so that re_std never calls std::uncaught_exception,
         *        deprecated in C++17 and removed in C++20.
         *
         * @return true when an exception is in flight; false otherwise.
         */
        inline
        bool
        uncaught_exception() RE_STD_NOEXCEPT
        {
            return uncaught_exceptions() > 0;
        }

    #else  // C++98 to C++14: std::uncaught_exception, not yet deprecated

        // uncaught_exception
        //   function: using-declaration from std::uncaught_exception.
        using std::uncaught_exception;

    #endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std

#else  // freestanding: no exception machinery to ask

namespace re_std
{

    /**
     * @brief Counts the exceptions in flight: none can be, without
     *        exceptions.
     *
     * @return 0.
     */
    inline
    int
    uncaught_exceptions() RE_STD_NOEXCEPT
    {
        return 0;
    }

    /**
     * @brief Tells whether an exception is in flight: none can be, without
     *        exceptions.
     *
     * @return false.
     */
    inline
    bool
    uncaught_exception() RE_STD_NOEXCEPT
    {
        return false;
    }

}  // re_std

#endif  // RE_STD_HAS_EXCEPTIONS


#endif  // RE_STD_EXCEPTION_UNCAUGHT_EXCEPTIONS_HPP
