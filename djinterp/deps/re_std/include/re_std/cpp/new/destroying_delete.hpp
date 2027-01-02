/*******************************************************************************
* re_std [new]                                             destroying_delete.hpp
*
* destroying_delete_t tag header:
*   C++20 destroying_delete_t is a tag type used to mark class-scope
* operator delete overloads as destroying-delete:
*
*     struct widget {
*       void operator delete(widget* p, std::destroying_delete_t);
*     };
*
*   When this overload is present, the compiler invokes it INSTEAD
* of the destructor — the operator is responsible for running the
* destructor itself. This enables advanced patterns like reverse-
* destruction in custom allocators.
*
*   STRATEGY:
*     C++20+: using-declaration from std::destroying_delete_t.
*     C++11 - C++17: back-port as struct + named instance. The
*                    operator-delete dispatch is COMPILER-DRIVEN,
*                    so the back-port type cannot trigger the
*                    actual destroying-delete behavior — but it
*                    lets user code write the signature so it
*                    compiles cleanly on older tiers.
*     C++98: not provided. struct definition needs constexpr default
*            ctor for the named instance pattern; constexpr is C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::destroying_delete and
* re_std::destroying_delete_t, part of re_std's <new>; it needs C++20 or later.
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
* path:      /include/re_std/cpp/new/destroying_delete.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESTROYING_DELETE_T
    -------------------
*/

#ifndef RE_STD_NEW_DESTROYING_DELETE_HPP
#define RE_STD_NEW_DESTROYING_DELETE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include <new>  // std::destroying_delete_t, std::destroying_delete
#endif

// gate: requires C++11 minimum for the constexpr-instance pattern.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{
//==============================================================================
// 1.  DESTROYING_DELETE_T
//==============================================================================

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

using std::destroying_delete_t;
using std::destroying_delete;

#else

// destroying_delete_t
//   struct: back-port of the tag that selects a destroying operator delete.
struct destroying_delete_t
{
    /**
     * @brief Constructs the tag. Explicit, as std's is, so that the tag is
     *        never built from {} where another type was meant.
     */
    explicit constexpr
    destroying_delete_t()
    {}
};

#if RE_STD_LANG_HAS_INLINE_VARIABLES
inline constexpr destroying_delete_t destroying_delete{};
#else
// Pre-C++17: holder-template pattern. Same trick used for
// re_std::unexpect and re_std::in_place.
namespace internal
{

    // destroying_delete_holder
    //   struct: holds the pre-C++17 destroying_delete object in a template, so
    // that every translation unit shares one definition; the trick
    // re_std::unexpect and re_std::in_place use too.
    template<typename Dummy>
    struct destroying_delete_holder
    {
        static const destroying_delete_t value;
    };
    template<typename Dummy>
    const destroying_delete_t destroying_delete_holder<Dummy>::value
        = destroying_delete_t();
}
static const destroying_delete_t& destroying_delete
    = internal::destroying_delete_holder<void>::value;
#endif

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NEW_DESTROYING_DELETE_HPP
