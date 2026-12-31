/*******************************************************************************
* re_std [set]                                                       set_pmr.hpp
*
* sets that ask a memory_resource:
*   pmr::set<Key, Compare> and pmr::multiset<Key, Compare> are set and multiset
* with a polymorphic_allocator, and so of one type wherever their memory comes
* from.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::set and
* re_std::pmr::multiset, part of re_std's <set>; its
* allocator is in re_std's <memory_resource>. std has it from C++17.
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
* path:      /include/re_std/cpp/set/set_pmr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_SET_PMR_HPP
#define RE_STD_SET_PMR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../memory_resource/polymorphic_allocator_fwd.hpp"  // of a type
    #include "./set.hpp"                                         // set
    #include "./multiset.hpp"                                    // multiset


namespace re_std
{

namespace pmr
{

// set
//   type: that set.
template<typename Key,
         typename Compare = less<Key> >
using set = re_std::set<Key, Compare, polymorphic_allocator<Key> >;

// multiset
//   type: that multiset.
template<typename Key,
         typename Compare = less<Key> >
using multiset = re_std::multiset<Key, Compare, polymorphic_allocator<Key> >;

}  // namespace pmr

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SET_PMR_HPP
