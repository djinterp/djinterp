/*******************************************************************************
* djinterp [re_std]                                         coroutine_handle.hpp
*
* coroutine_handle class header:
*   coroutine_handle<Promise> refers to a suspended coroutine, to resume it,
* destroy it or reach its promise; coroutine_handle<> refers to one whose
* promise is not known.
*
*   THE COMPILER'S OWN, RE-EXPORTED: it passes std::coroutine_handle to every
* await_suspend and looks that name up, so no other class can take its place.
*
*   THE HANDLE OWNS NOTHING. Copying it copies a pointer. The coroutine lives
* until it runs off its end past a final suspend that does not suspend, or until
* destroy() is called, once.
*
*   == AND <=> come with the class and are found by its arguments, as all of its
* functions are.
*
* HOW TO USE
* ----------
*   Include this header for re_std::coroutine_handle, part of re_std's
* <coroutine>. Where the compiler has no coroutines the header is empty, and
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
* path:      /inc/re_std/cpp/coroutine/coroutine_handle.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COROUTINE_HANDLE_HPP
#define RE_STD_COROUTINE_HANDLE_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./coroutine_traits.hpp"  // RE_STD_HAS_COROUTINE

#if RE_STD_HAS_COROUTINE

// std
#include <coroutine>  // coroutine_handle


namespace re_std
{

    // coroutine_handle
    //   class: a reference to a suspended coroutine.
    using ::std::coroutine_handle;

}  // re_std

#endif  // RE_STD_HAS_COROUTINE


#endif  // RE_STD_COROUTINE_HANDLE_HPP
