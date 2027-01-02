/*******************************************************************************
* re_std [new]                                                   new_handler.hpp
*
* new_handler facility header:
*   The new-handler is the function called by operator new when
* allocation fails (before it throws bad_alloc). User code installs
* a handler via set_new_handler; the handler typically tries to
* free memory, retries the allocation, or terminates.
*
*   STRATEGY:
*     re_std::new_handler        - typedef for std::new_handler.
*     re_std::set_new_handler    - pass-through to std::set_new_handler;
*                                 C++98+.
*     re_std::get_new_handler    - C++11+ in std. Back-ported to C++98
*                                 via a wrapper that remembers the
*                                 last value passed to set_new_handler.
*
*   PORTABILITY NOTE FOR C++98 BACK-PORT:
*   The C++98 back-port of get_new_handler is not thread-safe — it
* uses a single global to remember the last set value. Pre-C++11 std
* itself isn't thread-aware so this matches the era's idioms; on
* C++11+ the std::get_new_handler is properly atomic and we defer
* to it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::new_handler and re_std::set_new_handler,
* part of re_std's <new>.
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
* path:      /include/re_std/cpp/new/new_handler.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NEW_HANDLER TYPEDEF
    -------------------
2.  C++98 STORAGE HELPER (back-port for get_new_handler)
    ----------------------------------------------------
3.  SET_NEW_HANDLER
    ---------------
4.  GET_NEW_HANDLER
    ---------------
*/

#ifndef RE_STD_NEW_HANDLER_HPP
#define RE_STD_NEW_HANDLER_HPP 1

// std
#include <new>  // placement new
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  NEW_HANDLER TYPEDEF
//==============================================================================

// new_handler
//   typedef: pointer to a no-argument, no-return function.
typedef std::new_handler new_handler;


//==============================================================================
// 2.  C++98 STORAGE HELPER (back-port for get_new_handler)
//==============================================================================

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

namespace internal
{

    /**
     * @brief Returns the shadow of the value last passed to
     *        re_std::set_new_handler, for get_new_handler under C++98.
     *
     * @note    A function-local static: zero-initialized at first use, so no
     *          order-of-initialization problem. Not thread-safe; C++98's
     *          library is not thread-aware either.
     *
     * @return a reference to the shadow.
     */
    inline
    new_handler&
    last_set_handler()
    {
        static new_handler h = RE_STD_NULLPTR;

        return h;
    }

}  // internal

#endif


//==============================================================================
// 3.  SET_NEW_HANDLER
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Installs _h as the new-handler; std::set_new_handler itself, which is
 *        noexcept since C++11.
 *
 * @param[in] _h  the handler to install, or null.
 * @return the handler installed before.
 */
inline
new_handler
set_new_handler(
    new_handler _h
) RE_STD_NOEXCEPT
{
    return std::set_new_handler(_h);
}

#else

/**
 * @brief Installs _h as the new-handler and records it, so that get_new_handler
 *        can return it under C++98.
 *
 * @param[in] _h  the handler to install, or null.
 * @return the handler installed before.
 */
inline
new_handler
set_new_handler(
    new_handler _h
) throw()
{
    new_handler prev = std::set_new_handler(_h);
    internal::last_set_handler() = _h;

    return prev;
}

#endif


//==============================================================================
// 4.  GET_NEW_HANDLER
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Returns the current new-handler, as std::get_new_handler gives it.
 *
 * @return the installed handler, or null.
 */
inline
new_handler
get_new_handler() RE_STD_NOEXCEPT
{
    return std::get_new_handler();
}

#else

/**
 * @brief Returns the handler last passed to re_std::set_new_handler.
 *
 * @warning A handler installed through std::set_new_handler directly is not
 *          seen.
 *
 * @return the last handler installed through re_std, or null.
 */
inline
new_handler
get_new_handler() throw()
{
    return internal::last_set_handler();
}

#endif

}  // re_std


#endif  // RE_STD_NEW_HANDLER_HPP
