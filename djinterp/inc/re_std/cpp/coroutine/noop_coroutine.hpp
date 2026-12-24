/*******************************************************************************
* djinterp [re_std]                                           noop_coroutine.hpp
*
* noop_coroutine function header:
*   noop_coroutine() returns a handle to a coroutine that does nothing when
* resumed, for an await_suspend that has to return a handle and has nothing to
* run next.
*
*   THE LIBRARY'S OWN, RE-EXPORTED. Its frame is one the compiler lays out, and
* its handle, coroutine_handle<noop_coroutine_promise>, a specialization of the
* compiler's template.
*
* HOW TO USE
* ----------
*   Include this header for re_std::noop_coroutine, noop_coroutine_handle and
* noop_coroutine_promise, part of re_std's <coroutine>. Where the compiler has
* no coroutines the header is empty, and RE_STD_HAS_COROUTINE is 0.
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
* path:      /inc/re_std/cpp/coroutine/noop_coroutine.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COROUTINE_NOOP_COROUTINE_HPP
#define RE_STD_COROUTINE_NOOP_COROUTINE_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./coroutine_traits.hpp"  // RE_STD_HAS_COROUTINE

#if RE_STD_HAS_COROUTINE

// std
#include <coroutine>  // noop_coroutine


namespace re_std
{

    // noop_coroutine_promise
    //   type: the promise of a coroutine that does nothing.
    using ::std::noop_coroutine_promise;

    // noop_coroutine_handle
    //   type: a handle to one.
    using ::std::noop_coroutine_handle;

    // noop_coroutine
    //   function: returns a handle to one.
    using ::std::noop_coroutine;

}  // re_std

#endif  // RE_STD_HAS_COROUTINE


#endif  // RE_STD_COROUTINE_NOOP_COROUTINE_HPP
