/*******************************************************************************
* djinterp [re_std]                                            suspend_never.hpp
*
* suspend_never class header:
*   co_await suspend_never() goes straight on. As a promise's initial_suspend it
* starts the coroutine at once. As its final_suspend it lets the frame be
* destroyed as soon as the body ends, after which every handle to it is dead.
*
*   re_std's OWN CLASS, like its optional: the compiler asks an awaitable for
* its three functions and never for its name, so nothing ties this one to std's.
* The two are different types, and either serves a promise.
*
* HOW TO USE
* ----------
*   Include this header for re_std::suspend_never, part of re_std's <coroutine>.
* Where the compiler has no coroutines the header is empty, and
* RE_STD_HAS_COROUTINE is 0.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_COROUTINE, which coroutine_traits.hpp finds and a build may
* define to 0 first.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/coroutine/suspend_never.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COROUTINE_SUSPEND_NEVER_HPP
#define RE_STD_COROUTINE_SUSPEND_NEVER_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./coroutine_traits.hpp"  // RE_STD_HAS_COROUTINE
#include "./coroutine_handle.hpp"  // coroutine_handle

#if RE_STD_HAS_COROUTINE


namespace re_std
{

// suspend_never
//   struct: an awaitable that never suspends.
struct suspend_never
{
    /**
     * @brief Tells the compiler whether to go on without suspending.
     *
     * @return true.
     */
    RE_STD_CONSTEXPR
    bool await_ready() const RE_STD_NOEXCEPT
    {
        return true;
    }

    /**
     * @brief Never called, since await_ready says there is no need.
     */
    RE_STD_CONSTEXPR_CPP14
    void await_suspend(
        coroutine_handle<>
    ) const RE_STD_NOEXCEPT
    {
        return;
    }

    /**
     * @brief Gives co_await its value: none.
     */
    RE_STD_CONSTEXPR_CPP14
    void await_resume() const RE_STD_NOEXCEPT
    {
        return;
    }
};

}  // re_std

#endif  // RE_STD_HAS_COROUTINE


#endif  // RE_STD_COROUTINE_SUSPEND_NEVER_HPP
