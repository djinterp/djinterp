/*******************************************************************************
* re_std [new]                                                   align_val_t.hpp
*
* align_val_t header:
*   Strong typedef for an alignment value. Used by C++17's over-
* aligned new/delete operators to disambiguate "size to allocate"
* from "alignment required":
*
*     void* p = ::operator new(64, std::align_val_t{32});
*
*   STRATEGY:
*     C++17+: using-declaration from std::align_val_t.
*     C++11 - C++14: back-port as `enum class align_val_t : size_t {}`.
*                    Strong-typed; can't be implicitly converted from
*                    a bare size_t.
*     C++98 - C++03: back-port as a struct wrapper around size_t with
*                    explicit construction. No `enum class`; less safe
*                    against accidental implicit conversion but
*                    syntactically equivalent at the use site.
*
*   The operator new overloads taking align_val_t are NOT shipped —
* they're runtime-provided when std supports them (C++17+) and
* nonexistent earlier. re_std surfaces the TYPE for clarity in
* user-facing APIs that need to express alignment as a strong
* parameter.
*
* HOW TO USE
* ----------
*   Include this header for re_std::align_val_t, part of re_std's <new>; it
* needs C++17 or later.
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
* path:      /include/re_std/cpp/new/align_val_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ALIGN_VAL_T
    -----------
*/

#ifndef RE_STD_NEW_ALIGN_VAL_T_HPP
#define RE_STD_NEW_ALIGN_VAL_T_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
// std
#include <new>  // placement new
#endif


namespace re_std
{


//==============================================================================
// 1.  ALIGN_VAL_T
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// C++17+: std::align_val_t is available. Pass-through.
using std::align_val_t;

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

// align_val_t
//   enum: C++11 to C++14 back-port: a strongly typed alignment, with
// std::align_val_t's source-level meaning; only the operator new bindings
// differ.
enum class align_val_t : std::size_t {};

#else

// align_val_t
//   struct: C++98 back-port: no enum class, so a wrapper with explicit
// construction. Less safe against implicit conversions, but spelled the same at
// the use site: align_val_t(32).
struct align_val_t
{
    /**
     * @brief Constructs an alignment from its value.
     *
     * @param[in] _v  the alignment, in bytes.
     */
    explicit
    align_val_t(
        std::size_t _v
    )
        : value(_v)
    {}

    std::size_t value;

    /**
     * @brief Converts the alignment back to its value.
     *
     * @return the alignment, in bytes.
     */
    operator std::size_t() const
    {
        return value;
    }
};

#endif

}  // re_std


#endif  // RE_STD_NEW_ALIGN_VAL_T_HPP
