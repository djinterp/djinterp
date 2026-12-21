/*******************************************************************************
* djinterp [container]                                     container_failure.hpp
*
* What a container does with a broken precondition, with or without exceptions.
*   A container reports a failure its caller can act on as a value: its
* mutators return re_std::expected. What is left is a precondition broken
* where no value can be handed back - at() with an index outside the
* container, a constructor given a shape it cannot hold, an allocation the
* system refused - and there a container does what the standard containers
* do: it throws the standard exception where exceptions are on, and ends the
* program where they are off (-fno-exceptions and its kin), since nothing
* can be thrown and the call cannot return.
*   This header is the one place a container throws, so that every other
* container header builds without exceptions: a throw written into a template
* is rejected by Clang without exceptions even where nothing instantiates it.
*
* HOW TO USE
* ----------
*   Call internal::container_fail<std::out_of_range>("what") where a
* precondition is broken, or internal::container_fail_alloc() where an
* allocation was refused. Neither returns.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_ENV_CPP98_HAS_EXCEPTION, which env sets from the compiler, chooses
* between throwing and ending the program.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/container_failure.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FAILURE
    -------
    1.  A broken precondition
         1.  container_fail
    2.  A refused allocation
         1.  container_fail_alloc
*/

#ifndef DJINTERP_CONTAINER_FAILURE_HPP
#define DJINTERP_CONTAINER_FAILURE_HPP 1

// std
#include <cstdlib>    // std::abort
#include <new>        // std::bad_alloc
#include <stdexcept>  // std::out_of_range, std::length_error
// djinterp
#include "../djinterp.hpp"            // framework root
#include "../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION


NS_DJINTERP


//==============================================================================
// 1.  FAILURE
//==============================================================================
// Each function is defined twice, once for each setting of
// D_ENV_CPP98_HAS_EXCEPTION, so that no body holds a conditional.

NS_INTERNAL

    // 1.1    A broken precondition
    //--------------------------------------------------------------------------
    // 1.1.1
    // container_fail
    //   function: throws an Exception made from _what where exceptions are on;
    // ends the program where they are off.
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    template<typename Exception>
    D_NORETURN
    inline void
    container_fail(
        const char* _what
    )
    {
        throw Exception(_what);
    }
#else
    template<typename Exception>
    D_NORETURN
    inline void
    container_fail(
        const char* /*_what*/
    )
    {
        std::abort();
    }
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    // 1.2    A refused allocation
    //--------------------------------------------------------------------------
    // 1.2.1
    // container_fail_alloc
    //   function: throws std::bad_alloc where exceptions are on; ends the
    // program where they are off.
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    D_NORETURN
    inline void
    container_fail_alloc()
    {
        throw std::bad_alloc();
    }
#else
    D_NORETURN
    inline void
    container_fail_alloc()
    {
        std::abort();
    }
#endif  // D_ENV_CPP98_HAS_EXCEPTION

NS_END  // internal

NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_FAILURE_HPP
