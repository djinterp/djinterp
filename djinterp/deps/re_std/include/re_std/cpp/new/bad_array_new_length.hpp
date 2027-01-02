/*******************************************************************************
* re_std [new]                                          bad_array_new_length.hpp
*
* bad_array_new_length header:
*   Exception thrown by array form of operator new when the total
* size requested would exceed implementation limits or when an
* explicit size is negative. Standardised in C++11.
*
*   STRATEGY:
*   C++11+: using-declaration from std::bad_array_new_length.
*   C++98:  back-port — class deriving from re_std::bad_alloc
*           (which is just std::bad_alloc) with what() override.
*
*   NOTE:
*   The C++98 back-port cannot be thrown automatically by the
* compiler's array-new path (that's runtime-provided), but user
* code that explicitly throws bad_array_new_length will work on
* C++98 the same way it does on C++11+. re_std modules that want
* to surface this error condition just throw the back-port.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bad_array_new_length, part of re_std's
* <new>.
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
* path:      /include/re_std/cpp/new/bad_array_new_length.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BAD_ARRAY_NEW_LENGTH
    --------------------
*/

#ifndef RE_STD_NEW_BAD_ARRAY_NEW_LENGTH_HPP
#define RE_STD_NEW_BAD_ARRAY_NEW_LENGTH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./bad_alloc.hpp"   // bad_alloc


namespace re_std
{


//==============================================================================
// 1.  BAD_ARRAY_NEW_LENGTH
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// C++11+ std::bad_array_new_length is available. Pass-through.
using std::bad_array_new_length;

#else

// bad_array_new_length
//   class: C++98 back-port, thrown for an array new whose length is invalid.
// Derives from std::bad_alloc.
class bad_array_new_length : public bad_alloc
{
public:
    /**
     * @brief Constructs the exception.
     */
    bad_array_new_length() throw()
    {}

    /**
     * @brief Destroys the exception.
     */
    virtual
    ~bad_array_new_length() throw()
    {}

    /**
     * @brief Describes the error.
     *
     * @note    Names the class, so a catch site can tell it from a plain
     *          bad_alloc.
     *
     * @return the null-terminated string "bad_array_new_length".
     */
    virtual
    const char* what() const throw()
    {
        return "bad_array_new_length";
    }
};

#endif

}  // re_std


#endif  // RE_STD_NEW_BAD_ARRAY_NEW_LENGTH_HPP
