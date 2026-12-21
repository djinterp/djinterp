/*******************************************************************************
* djinterp [re_std]                                                 unexpect.hpp
*
* unexpect tag header:
*   Provides unexpect_t and the unexpect constant — the tag-dispatch
* hook for expected<T, E>'s in-place error constructor:
*
*     expected<int, error_code> e(unexpect, error_code{EINVAL});
*
*   Distinct from in_place_t (which constructs the value), distinct
* from unexpected<E> (which is a typed wrapper). The trio
*   { in_place_t, unexpect_t, unexpected<E> }
* lets a user disambiguate every ctor of expected from every other
* without overload-set guesswork.
*
*   PORTABILITY:
*   Tag type is trivial — empty struct with an explicit default
* ctor and a single named instance. Works on every tier.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unexpect and re_std::unexpect_t, part of
* re_std's <expected>.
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
* path:      /inc/re_std/cpp/expected/unexpect.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNEXPECT_T
    ----------
2.  UNEXPECT CONSTANT
    -----------------
*/

#ifndef RE_STD_EXPECTED_UNEXPECT_HPP
#define RE_STD_EXPECTED_UNEXPECT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// levels: C++98 and up, as expected is. Below C++11 the tag is the same
// type, and unexpect the same object, through the holder below.


namespace re_std
{
//==============================================================================
// 1.  UNEXPECT_T
//==============================================================================

// unexpect_t
//   type: passed to expected's in-place error constructor to select
// the unexpected-construction overload.
struct unexpect_t
{
    // explicit default ctor — prevents accidental implicit construction
    // from {} in contexts where a default-constructible parameter is
    // also valid (matches std::in_place_t's defensive design). constexpr
    // so the type is a literal, eligible for inline constexpr instance.
    RE_STD_CONSTEXPR explicit
    unexpect_t()
    {}
};


//==============================================================================
// 2.  UNEXPECT CONSTANT
//==============================================================================

// unexpect
//   constant: the singleton instance of unexpect_t. Usage:
//     expected<int, std::error_code> e(re_std::unexpect, ec);
//
// note: defined inline-static when C++17 inline-variables are available;
// otherwise a plain extern declaration paired with the definition the
// project's linkage convention emits (typically one TU defines it).
// For now: extern declaration only, definition expected in a paired
// .cpp file or via the inline-variable path below.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
inline RE_STD_CONSTEXPR unexpect_t unexpect{};
#else
// Pre-C++17: provide as a static-const-instance shim. Header-only;
// safe under ODR because unexpect_t is empty and the address-of is
// rarely taken.
namespace internal
{

    // unexpect_holder
    //   struct: holds the unexpect constant before C++17, a template so that
    // its static member may be defined in the header without breaking the
    // one-definition rule.
    template<typename Dummy>
    struct unexpect_holder
    {
        static const unexpect_t value;
    };
    template<typename Dummy>
    const unexpect_t unexpect_holder<Dummy>::value = unexpect_t();
}
static const unexpect_t& unexpect = internal::unexpect_holder<void>::value;
#endif


}  // re_std


#endif  // RE_STD_EXPECTED_UNEXPECT_HPP
