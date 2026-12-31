/*******************************************************************************
* re_std [ranges]                                                   dangling.hpp
*
* dangling tag header:
*   Provides the placeholder type returned in lieu of an iterator or
* subrange when a range-based algorithm is called on an rvalue range
* that is not a borrowed_range. Holding the result of such a call gives
* a dangling object instead of an iterator into a destroyed range.
*
*   PORTABILITY:
*   Standalone empty class. Available unconditionally on C++98+.
*   The C++20 standard adds constexpr default constructors; since
* dangling is an aggregate with no members both default and copy
* construction are implicitly constexpr on C++11+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::dangling, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/dangling.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DANGLING
    --------
*/

#ifndef RE_STD_RANGES_DANGLING_HPP
#define RE_STD_RANGES_DANGLING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  DANGLING
//==============================================================================

// dangling
//   class: placeholder returned by range algorithms in lieu of an
// iterator (or subrange) when the source range is an rvalue and is
// not a borrowed_range. Carries no state; its sole purpose is to
// prevent users from inadvertently holding an iterator into a range
// that has already been destroyed.
// note: declared in the top-level re_std namespace (matching std::ranges::
// dangling). The C++20 surface for using-decls in re_std::ranges:: is
// re-exported by the umbrella header.
class dangling
{
public:
    /**
     * @brief Constructs a dangling; trivially, and constexpr from C++11.
     */
    dangling() RE_STD_NOEXCEPT
    {}

    /**
     * @brief Constructs a dangling from one argument, which it discards.
     *
     * @note C++20 has dangling constructible from any arguments, so that an
     *       algorithm can build its result type from its own argument pack
     *       whatever that pack holds.
     */
    template<typename Type>
    dangling(
        Type const&
    ) RE_STD_NOEXCEPT
    {}

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES
    /**
     * @brief Constructs a dangling from two or more arguments, which it
     *        discards. C++11 and later.
     */
    template<typename T1,
             typename T2,
             typename... Rest>
    dangling(
        T1 const&,
        T2 const&,
        Rest const&...
    ) RE_STD_NOEXCEPT
    {}
#endif
};

}  // re_std


#endif  // RE_STD_RANGES_DANGLING_HPP
