/*******************************************************************************
* djinterp [re_std]                                         coroutine_traits.hpp
*
* coroutine_traits trait header:
*   coroutine_traits<Result, Arguments...> names a coroutine's promise type:
* Result::promise_type, unless a specialization says otherwise.
*
*   THE COMPILER'S OWN, RE-EXPORTED. For every coroutine the compiler looks up
* std::coroutine_traits by that name. A template of re_std's own would never be
* asked.
*
*   SPECIALIZE IT AS std::coroutine_traits. The language allows a specialization
* only in the template's own namespace, which a using-declaration does not
* change. re_std::coroutine_traits then sees it, being the same template.
*
*   RE_STD_HAS_COROUTINE is found here, and every header of the module reads it:
* 1 when the compiler builds coroutines and the library has <coroutine>. That is
* C++20, or -fcoroutines on GCC from C++14. It is tested first, since GCC's
* <coroutine> stops the build where the compiler has none.
*
* HOW TO USE
* ----------
*   Include this header for re_std::coroutine_traits, part of re_std's
* <coroutine>. Where the compiler has no coroutines the header is empty, and
* RE_STD_HAS_COROUTINE is 0.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_COROUTINE, which this header finds and a build may define to 0
* first.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/coroutine/coroutine_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHERE COROUTINES ARE
    --------------------
2.  COROUTINE_TRAITS
    ----------------
*/

#ifndef RE_STD_COROUTINE_TRAITS_HPP
#define RE_STD_COROUTINE_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 1.  WHERE COROUTINES ARE
//==============================================================================

// RE_STD_HAS_COROUTINE
//   constant: 1 if the compiler builds coroutines and the library has their
// header.
#ifndef RE_STD_HAS_COROUTINE
    #if ( (RE_STD_LANG_IS_CPP14_OR_HIGHER)  &&                                 \
          defined(__cpp_impl_coroutine)     &&                                 \
          defined(__has_include) )
        #if __has_include(<coroutine>)
            #define RE_STD_HAS_COROUTINE 1
        #else
            #define RE_STD_HAS_COROUTINE 0
        #endif
    #else
        #define RE_STD_HAS_COROUTINE 0
    #endif
#endif  // RE_STD_HAS_COROUTINE

#if RE_STD_HAS_COROUTINE

// std
#include <coroutine>  // coroutine_traits

namespace re_std
{


//==============================================================================
// 2.  COROUTINE_TRAITS
//==============================================================================

    // coroutine_traits
    //   trait: a coroutine's promise type, from its result's and arguments'
    // types.
    using ::std::coroutine_traits;

}  // re_std

#endif  // RE_STD_HAS_COROUTINE


#endif  // RE_STD_COROUTINE_TRAITS_HPP
