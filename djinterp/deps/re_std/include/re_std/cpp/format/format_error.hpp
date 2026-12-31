/*******************************************************************************
* re_std [format]                                               format_error.hpp
*
* What <format> throws:
*   format_error says that a format string, or a width or precision given as an
* argument, is not one that <format> takes: a brace without its other, an option
* its type has not, an argument that is not there.
*
*   FROM C++20 A FORMAT STRING IS CHECKED AS THE PROGRAM COMPILES, and then the
* same words stand in the compiler's message instead.
*
* HOW TO USE
* ----------
*   Include this header for re_std::format_error, part of re_std's <format>.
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
* path:      /include/re_std/cpp/format/format_error.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORMAT_ERROR
    ------------
2.  INTERNAL: THROWING IT
    ---------------------
*/

#ifndef RE_STD_FORMAT_ERROR_HPP
#define RE_STD_FORMAT_ERROR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../stdexception/runtime_error.hpp"         // runtime_error
#include "../string/string_typedefs.hpp"             // string
#include "../string_view/string_view_typedefs.hpp"  // string_view

#if !RE_STD_HAS_EXCEPTIONS
    // std
    #include <cstdlib>  // abort
#endif


namespace re_std
{


//==============================================================================
// 1.  FORMAT_ERROR
//==============================================================================

// format_error
//   class: the exception.
class format_error
    : public runtime_error
{
public:
    /**
     * @brief Makes one with a message.
     *
     * @param[in] _what  the message, null-terminated.
     */
    explicit
    format_error(
        const char* _what
    )
        : runtime_error(_what)
    {}

    /**
     * @brief Makes one with a message.
     *
     * @param[in] _what  the message.
     */
    explicit
    format_error(
        string_view _what
    )
        : runtime_error(string(_what).c_str())
    {}
};


//==============================================================================
// 2.  INTERNAL: THROWING IT
//==============================================================================

namespace internal
{

    /**
     * @brief Throws a format_error.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @note    No constant expression may call it, which is how a format string
     *          that is wrong stops the compiler.
     *
     * @param[in] _what  the message.
     */
    [[noreturn]] inline
    void
    format_throw(
        const char* _what
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw format_error(_what);
        #else
            static_cast<void>(_what);
            std::abort();
        #endif
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_ERROR_HPP
