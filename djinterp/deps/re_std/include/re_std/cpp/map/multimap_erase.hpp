/*******************************************************************************
* re_std [map]                                                multimap_erase.hpp
*
* Taking elements out of a multimap by a test:
*   erase_if, which gives how many went. std has it from C++20.
*
* HOW TO USE
* ----------
*   Include this header for the erase_if of re_std::multimap, part of re_std's
* <map>.
* For elements with one key there is the member erase.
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
* path:      /include/re_std/cpp/map/multimap_erase.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_MAP_MULTIMAP_ERASE_HPP
#define RE_STD_MAP_MULTIMAP_ERASE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./multimap.hpp"    // multimap


namespace re_std
{

/**
 * @brief Takes every element that a test is true of out of a multiset.
 *
 * @param[in,out] _elements   the multiset.
 * @param[in]     _predicate  the test: true for an element that goes.
 * @return how many went.
 */
template<typename Key,
         typename Mapped,
         typename Compare,
         typename Allocator,
         typename Predicate>
RE_STD_CONSTEXPR_CPP20
typename multimap<Key, Mapped, Compare, Allocator>::size_type
erase_if(
    multimap<Key, Mapped, Compare, Allocator>& _elements,
    Predicate                          _predicate
)
{
    typedef multimap<Key, Mapped, Compare, Allocator> elements;

    const typename elements::size_type before = _elements.size();
    typename elements::const_iterator  at     = _elements.begin();

    while (at != _elements.end())
    {
        if (_predicate(*at))
        {
            at = _elements.erase(at);
        }
        else
        {
            ++at;
        }
    }

    return static_cast<typename elements::size_type>(before -
                                                     _elements.size());
}

}  // re_std


#endif  // RE_STD_MAP_MULTIMAP_ERASE_HPP
