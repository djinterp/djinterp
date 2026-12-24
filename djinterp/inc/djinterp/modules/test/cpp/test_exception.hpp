/*******************************************************************************
* djinterp [test]                                             test_exception.hpp
*
* What DTest does with exceptions, in one place: throws the ones its constructors
* and starts report a refused resource by, and gives the text of one it caught.
*   DTest also compiles where exceptions are off (-fno-exceptions), and a suite
* runs there: nothing it calls throws, so what it would have thrown ends the
* program, and there is never one caught. D_TRY and D_CATCH_ALL
* (c/djinterp_cpp.h 2.5) guard what it calls.
*
* HOW TO USE
* ----------
*   For DTest's own headers. Call fail_resource or fail_alloc where a thing cannot
* be made, and caught_what inside a D_CATCH_ALL handler.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Whether exceptions are on is the
* compiler's setting, which D_ENV_CPP98_HAS_EXCEPTION reads.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_exception.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IT THROWS
    --------------
    1.  A refused resource
         1.  fail_resource
         2.  fail_alloc
2.  WHAT IT CAUGHT
    --------------
    1.  The text
         1.  caught_what
         2.  captured_what
*/

#ifndef DJINTERP_TEST_EXCEPTION_HPP
#define DJINTERP_TEST_EXCEPTION_HPP 1

// djinterp - the level, before anything is gated on it
#include "../../../env/env.h"  // D_ENV_LANG_*

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstdlib>       // std::abort
#include <exception>     // std::exception, std::exception_ptr
#include <new>           // std::bad_alloc
#include <string>        // std::string
#include <system_error>  // std::system_error, std::errc
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
NS_TEST

NS_INTERNAL


//==============================================================================
// 1.  WHAT IT THROWS
//==============================================================================
// Each function is defined twice, for exceptions on and off, so that no body
// holds a conditional.

// 1.1    A refused resource
//------------------------------------------------------------------------------
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)

    // 1.1.1
    /**
     * @brief Throws what std::mutex and std::thread throw when the system
     *        cannot give one; ends the program where exceptions are off.
     *
     * @param[in] _what  what could not be made.
     */
    D_NORETURN
    inline
    void
    fail_resource(
        const char* _what
    )
    {
        throw std::system_error(
            std::make_error_code(std::errc::resource_unavailable_try_again),
            _what);
    }

    // 1.1.2
    /**
     * @brief Throws std::bad_alloc; ends the program where exceptions are off.
     */
    D_NORETURN
    inline
    void
    fail_alloc()
    {
        throw std::bad_alloc();
    }

#else

    D_NORETURN
    inline
    void
    fail_resource(
        const char*
    )
    {
        std::abort();
    }

    D_NORETURN
    inline
    void
    fail_alloc()
    {
        std::abort();
    }

#endif  // D_ENV_CPP98_HAS_EXCEPTION


//==============================================================================
// 2.  WHAT IT CAUGHT
//==============================================================================

// 2.1    The text
//------------------------------------------------------------------------------
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)

    // 2.1.1
    /**
     * @brief Gives the message of the exception being handled.
     *
     * @warning Allocates. Called outside a handler, it ends the program.
     *
     * @return its what(), and "unknown exception" for one that is not a
     *         std::exception; empty where exceptions are off.
     */
    inline
    std::string
    caught_what()
    {
        try
        {
            throw;
        }
        catch (const std::exception& e)
        {
            return std::string(e.what());
        }
        catch (...)
        {
            return std::string("unknown exception");
        }
    }

    // 2.1.2
    /**
     * @brief Gives the message of a captured exception, for reports.
     *
     * @warning Allocates.
     *
     * @param[in] _captured  the exception.
     * @return the message; empty for none, and "unknown exception" for one
     *         that is not a std::exception.
     */
    inline
    std::string
    captured_what(
        const std::exception_ptr& _captured
    )
    {
        // nothing was captured
        if (!_captured)
        {
            return std::string();
        }

        try
        {
            std::rethrow_exception(_captured);
        }
        catch (...)
        {
            return caught_what();
        }
    }

#else

    inline
    std::string
    caught_what()
    {
        return std::string();
    }

    inline
    std::string
    captured_what(
        const std::exception_ptr&
    )
    {
        return std::string();
    }

#endif  // D_ENV_CPP98_HAS_EXCEPTION

NS_END  // internal

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_EXCEPTION_HPP
