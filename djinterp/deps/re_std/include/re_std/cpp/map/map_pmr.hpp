/*******************************************************************************
* re_std [map]                                                       map_pmr.hpp
*
* maps that ask a memory_resource:
*   pmr::map<Key, Mapped, Compare> and pmr::multimap<Key, Mapped, Compare> are
* map and multimap with a polymorphic_allocator, and so of one type wherever
* their memory comes from.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::map and
* re_std::pmr::multimap, part of re_std's <map>; its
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
* path:      /include/re_std/cpp/map/map_pmr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MAP_PMR_HPP
#define RE_STD_MAP_PMR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../memory_resource/polymorphic_allocator_fwd.hpp"  // of a type
    #include "./map.hpp"                                         // map
    #include "./multimap.hpp"                                    // multimap


namespace re_std
{

namespace pmr
{

// map
//   type: that map.
template<typename Key,
         typename Mapped,
         typename Compare = less<Key> >
using map = re_std::map
            <
                Key, Mapped, Compare,
                polymorphic_allocator<pair<const Key, Mapped> >
            >;

// multimap
//   type: that multimap.
template<typename Key,
         typename Mapped,
         typename Compare = less<Key> >
using multimap = re_std::multimap
                 <
                     Key, Mapped, Compare,
                     polymorphic_allocator<pair<const Key, Mapped> >
                 >;

}  // namespace pmr

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MAP_PMR_HPP
