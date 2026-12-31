/*******************************************************************************
* re_std [variant]                                        bad_variant_access.hpp
*
* bad_variant_access exception header:
*   Thrown by get<I>/get<T> when the requested alternative is not
* the active one, and by visit when called on a valueless variant.
*
*   INHERITANCE FALLBACKS:
*     exceptions on  -> inherits std::exception, as [variant.bad.access]
*                       specifies (not std::bad_cast: a catch of bad_cast
*                       must not catch it)
*     neither               -> standalone class (no base, non-virtual what())
*
* HOW TO USE
* ----------
*   Include this header for re_std::bad_variant_access, part of re_std's
* <variant>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/variant/bad_variant_access.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  CONDITIONAL INCLUDES
    --------------------
1.  BAD_VARIANT_ACCESS
    ------------------
*/

#ifndef RE_STD_VARIANT_BAD_VARIANT_ACCESS_HPP
#define RE_STD_VARIANT_BAD_VARIANT_ACCESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 0.  CONDITIONAL INCLUDES
//==============================================================================

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <exception>  // exception
#endif

#if !RE_STD_HAS_EXCEPTIONS
    // std
    #include <cstdlib>  // std::abort, a failed access's only outcome
#endif

namespace re_std
{


//==============================================================================
// 1.  BAD_VARIANT_ACCESS
//==============================================================================

#if RE_STD_HAS_EXCEPTIONS

// bad_variant_access
//   class: thrown when a variant is read as an alternative it does not hold.
class bad_variant_access : public std::exception
{
public:
    /**
     * @brief Describes the error.
     *
     * @return a static string: "bad variant access".
     */
    const char* what() const RE_STD_NOEXCEPT override
    {
        return "bad variant access";
    }
};

#else

// bad_variant_access
//   class: the same, where exceptions are off: not derived from std::exception.
class bad_variant_access
{
public:
    /**
     * @brief Describes the error, where exceptions are off and there is no
     *        base.
     *
     * @return a static string: "bad variant access".
     */
    const char* what() const RE_STD_NOEXCEPT
    {
        return "bad variant access";
    }
};

#endif  // RE_STD_HAS_EXCEPTIONS

namespace internal
{

    /**
     * @brief Reports a visit that reached a valueless variant: throws
     *        bad_variant_access, or aborts with exceptions off, as std's
     *        variant does.
     *
     * @note    [[noreturn]], so a caller's unreachable tail needs no dummy
     *          return.
     */
    [[noreturn]] RE_STD_INLINE
    void
    throw_bad_variant_access()
    {
    #if RE_STD_HAS_EXCEPTIONS
        throw bad_variant_access();
    #else
        ::std::abort();
    #endif
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_BAD_VARIANT_ACCESS_HPP
