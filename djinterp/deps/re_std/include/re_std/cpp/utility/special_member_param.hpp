/*******************************************************************************
* re_std [utility]                                      special_member_param.hpp
*
* special_member_param support header:
*   internal::copy_param and internal::move_param: the parameter of a copy or
* move member written by hand, where a class template should have that member
* for some arguments and not for others, as std's holders do. A constructor or
* an assignment that takes a class nobody can make is no copy member, so the
* one the language then declares by itself stands in its place: deleted,
* because the class has a move member, and so seen by is_copy_constructible
* and by std::vector, which then moves what it holds.
*
* HOW TO USE
* ----------
*   Include this header where a class template writes its own copy members.
* It is part of re_std's own workings, not of <utility>.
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
* path:      /include/re_std/cpp/utility/special_member_param.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_UTILITY_SPECIAL_MEMBER_PARAM_HPP
#define RE_STD_UTILITY_SPECIAL_MEMBER_PARAM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace internal
{

// no_argument
//   struct: declared and never defined, so that no call has one to give.
struct no_argument;

// copy_param
//   trait: const Class& where the class can be copied.
template<typename Class,
         bool     Allowed>
struct copy_param
{
    // type
    //   type: the copy member's parameter.
    typedef const Class& type;
};

// copy_param<Class, false>
//   struct: what makes the member no copy member.
template<typename Class>
struct copy_param<Class, false>
{
    // type
    //   type: a parameter no call can give.
    typedef const no_argument& type;
};

// move_param
//   trait: Class&& where the class can be moved.
template<typename Class,
         bool     Allowed>
struct move_param
{
    // type
    //   type: the move member's parameter.
    typedef Class&& type;
};

// move_param<Class, false>
//   struct: what makes the member no move member.
template<typename Class>
struct move_param<Class, false>
{
    // type
    //   type: a parameter no call can give.
    typedef no_argument&& type;
};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_SPECIAL_MEMBER_PARAM_HPP
