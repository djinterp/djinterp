/*******************************************************************************
* djinterp [re_std]                                        allocation_result.hpp
*
* allocation_result:
*   What an allocator gives that is asked for memory for some elements at
* least, and has more. std has it from C++23.
*
* HOW TO USE
* ----------
*   allocation_result<int*> r = allocator_traits<A>::allocate_at_least(a, 10);
* r.count is 10 or more.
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
* path:      /inc/re_std/cpp/memory/allocation_result.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_ALLOCATION_RESULT_HPP
#define RE_STD_MEMORY_ALLOCATION_RESULT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cstddef>  // size_t


namespace re_std
{

// allocation_result
//   struct: what allocate_at_least gives: the memory, and for how many elements
// it is.
template<typename Pointer,
         typename Size = std::size_t>
struct allocation_result
{
    Pointer ptr;
    Size    count;
};

}  // re_std


#endif  // RE_STD_MEMORY_ALLOCATION_RESULT_HPP
