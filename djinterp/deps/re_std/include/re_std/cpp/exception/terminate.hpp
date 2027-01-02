/*******************************************************************************
* re_std [exception]                                               terminate.hpp
*
* the terminate facility:
*   terminate_handler, terminate(), set_terminate(), get_terminate().
* terminate() and the handler slot are runtime-provided, so the common
* path re-exports the std symbols. Two portability moves:
*   - get_terminate() was added to std in C++11. re_std back-ports it to
*     C++98 by shadowing the value passed through re_std::set_terminate
*     (same shadow scheme as <new>'s get_new_handler back-port). Caveat:
*     the shadow only sees handlers installed via re_std::set_terminate;
*     a direct std::set_terminate call is invisible to it.
*   - when <exception> is unavailable (freestanding) the whole facility
*     is reimplemented over a function-local-static handler slot, with
*     terminate() invoking the slot (default: abort()).
*
* HOW TO USE
* ----------
*   Include this header for re_std::terminate, re_std::terminate_handler,
* re_std::set_terminate and re_std::get_terminate, part of re_std's <exception>.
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
* path:      /include/re_std/cpp/exception/terminate.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_EXCEPTION_TERMINATE_HPP
#define RE_STD_EXCEPTION_TERMINATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_HAS_EXCEPTIONS

    // std
    #include <exception>  // terminate, terminate_handler, set_terminate


namespace re_std
{
    // terminate_handler
    //   typedef: using-declaration from std::terminate_handler,
    // void (*)().
    using std::terminate_handler;

    // terminate
    //   function: using-declaration from std::terminate. [[noreturn]].
    using std::terminate;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER

        // set_terminate
        //   function: using-declaration from std::set_terminate.
        using std::set_terminate;

        // get_terminate
        //   function: using-declaration from std::get_terminate (C++11).
        using std::get_terminate;

    #else  // C++98/03: no get_terminate in std, so a shadowed back-port

    namespace internal
    {

        /**
         * @brief Gives the slot that holds the handler last installed
         *        through re_std::set_terminate.
         *
         * @return the slot, a function-local static, empty until a handler
         *         is installed.
         */
        inline
        terminate_handler&
        terminate_shadow()
        {
            static terminate_handler s_handler = 0;

            return s_handler;
        }

    }  // internal

        /**
         * @brief Installs a terminate handler, as std::set_terminate does,
         *        and records it for re_std::get_terminate.
         *
         * @param[in] _h  the handler to install.
         * @return the handler installed before.
         */
        inline
        terminate_handler
        set_terminate(
            terminate_handler _h
        ) RE_STD_NOEXCEPT
        {
            internal::terminate_shadow() = _h;

            return std::set_terminate(_h);
        }

        /**
         * @brief Gives the terminate handler last installed through
         *        re_std::set_terminate: a back-port, as std has none
         *        before C++11.
         *
         * @note A handler installed by std::set_terminate directly is not
         *       seen.
         * @return the handler last passed to re_std::set_terminate.
         */
        inline
        terminate_handler
        get_terminate() RE_STD_NOEXCEPT
        {
            return internal::terminate_shadow();
        }

    #endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std

#else  // freestanding: the facility over a handler slot of its own

    // std
    #include <cstdlib>  // abort

namespace re_std
{
    // terminate_handler
    //   typedef: pointer to a handler that takes nothing and does not
    // return.
    typedef void (*terminate_handler)();

namespace internal
{

    /**
     * @brief The handler installed until another is: ends the process.
     */
    inline
    void
    default_terminate()
    {
        abort();

        return;
    }

    /**
     * @brief Gives the slot that holds the installed handler.
     *
     * @return the slot, a function-local static that starts at
     *         default_terminate.
     */
    inline
    terminate_handler&
    terminate_shadow()
    {
        static terminate_handler s_handler = &default_terminate;

        return s_handler;
    }

}  // internal

    /**
     * @brief Installs a terminate handler.
     *
     * @param[in] _h  the handler to install; a null one installs the
     *                default, which ends the process.
     * @return the handler installed before.
     */
    inline
    terminate_handler
    set_terminate(
        terminate_handler _h
    ) RE_STD_NOEXCEPT
    {
        const terminate_handler previous = internal::terminate_shadow();

        internal::terminate_shadow() = (_h != 0)
                                       ? _h
                                       : &internal::default_terminate;

        return previous;
    }

    /**
     * @brief Gives the installed terminate handler.
     *
     * @return the handler.
     */
    inline
    terminate_handler
    get_terminate() RE_STD_NOEXCEPT
    {
        return internal::terminate_shadow();
    }

    /**
     * @brief Calls the installed terminate handler, and ends the process if
     *        the handler returns.
     */
    inline
    void
    terminate() RE_STD_NOEXCEPT
    {
        const terminate_handler handler = internal::terminate_shadow();

        if (handler != 0)
        {
            handler();
        }

        abort();

        return;
    }

}  // re_std

#endif  // RE_STD_HAS_EXCEPTIONS


#endif  // RE_STD_EXCEPTION_TERMINATE_HPP
