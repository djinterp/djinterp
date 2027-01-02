/*******************************************************************************
* re_std [memory_resource]                         polymorphic_allocator_fwd.hpp
*
* polymorphic_allocator, declared:
*   What the names pmr::vector<T>, pmr::string and so on need of it, so that a
* container's header can have them and not bring all of <memory_resource>.
*
* HOW TO USE
* ----------
*   Internal: the headers of those names include it. A program that uses one
* includes re_std's <memory_resource> too.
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
* path:      /include/re_std/cpp/memory_resource/polymorphic_allocator_fwd.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_POLYMORPHIC_ALLOCATOR_FWD_HPP
#define RE_STD_MEMORY_RESOURCE_POLYMORPHIC_ALLOCATOR_FWD_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../cstddef/byte.hpp"  // byte
#endif


namespace re_std
{

namespace pmr
{

// polymorphic_allocator
//   class: an allocator that asks a memory_resource. Without a type it is one
// of bytes, which is of use for allocate_bytes, new_object and the like.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename Type = byte>
    class polymorphic_allocator;
#else
    template<typename Type = unsigned char>
    class polymorphic_allocator;
#endif

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_POLYMORPHIC_ALLOCATOR_FWD_HPP
