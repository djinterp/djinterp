/*******************************************************************************
* re_std [type_traits]                                           conditional.hpp
*
* conditional trait header:
*   Compile-time type selector. Yields member typedef `type` as
* `IfTrue` when `Condition` is true, otherwise `IfFalse`.
*
*   USAGE:
*     typename conditional<sizeof(int) == 4, int, long>::type four_byte;
*
* HOW TO USE
* ----------
*   Include this header for re_std::conditional and re_std::conditional_t, part
* of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/conditional.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONDITIONAL
    -----------
2.  CONDITIONAL_T (C++11+ alias)
    ----------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_CONDITIONAL_HPP
#define RE_STD_TYPE_TRAITS_CONDITIONAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  CONDITIONAL
//==============================================================================

// conditional
//   trait: yields IfTrue when Condition is true (primary template).
template<bool Condition,
         typename IfTrue,
         typename IfFalse>
struct conditional
{
    // type
    //   type: IfTrue: the condition holds.
    typedef IfTrue type;
};

// conditional<false, ...>
//   trait: specialization yielding IfFalse when Condition is false.
template<typename IfTrue,
         typename IfFalse>
struct conditional<false, IfTrue, IfFalse>
{
    // type
    //   type: IfFalse: the condition does not hold.
    typedef IfFalse type;
};


//==============================================================================
// 2.  CONDITIONAL_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // conditional_t
    //   alias: convenience alias for
    // conditional<Condition, IfTrue, IfFalse>::type.
    template<bool Condition,
             typename IfTrue,
             typename IfFalse>
    using conditional_t =
        typename conditional<Condition, IfTrue, IfFalse>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_CONDITIONAL_HPP
