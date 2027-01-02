/*******************************************************************************
* djinterp [re_std]                                                   memory.hpp
*
* memory support header:
* umbrella header for re_std::memory. Includes every granular module in
* the memory group. Users may include this file to mirror the
* `#include <memory>` ergonomic of the standard library, or include
* the granular files directly for finer dependency control.
*
* current contents:
*   Phase 1 (foundations):
*     addressof, pointer_traits, construct_at, destroy_at, destroy,
*     default_delete, allocator_arg, uses_allocator, bad_weak_ptr.
*   Phase 2 (allocator core):
*     allocator, allocator_traits.
*   Phase 3 (unique_ptr):
*     unique_ptr, unique_ptr_swap, make_unique
*     (incl. make_unique_for_overwrite C++20+).
*   Phase 4a (shared_ptr core):
*     shared_ptr, weak_ptr, enable_shared_from_this,
*     make_shared, allocate_shared.
*   Phase 4b (shared_ptr extras):
*     static_pointer_cast, dynamic_pointer_cast, const_pointer_cast,
*     reinterpret_pointer_cast, owner_less, get_deleter,
*     shared_ptr_swap, weak_ptr_swap, plus shared_ptr(p, d, alloc).
*   Phase 5 (uninitialized memory algorithms):
*     uninitialized_copy, uninitialized_copy_n, uninitialized_fill,
*     uninitialized_fill_n, uninitialized_default_construct(_n),
*     uninitialized_value_construct(_n), uninitialized_move(_n).
*   Phase 6b (shared_ptr to arrays, and for_overwrite):
*     shared_ptr<T[]>, shared_ptr<T[N]>, and weak_ptr of both; make_shared and
*     allocate_shared of an array, with and without a value;
*     make_shared_for_overwrite and allocate_shared_for_overwrite.
*   Phase 6c (small utilities):
*     align, to_address, assume_aligned.
*   Phase 7 (with <memory_resource>):
*     uses_allocator_construction_args, make_obj_using_allocator,
*     uninitialized_construct_using_allocator. Whatever allocates by itself
*     aligns a type that asks for more than operator new gives.
*   Phase 8 (the algorithms of raw memory by ranges):
*     ranges::construct_at, destroy_at, destroy(_n), and ranges:: before each
*     of phase 5.
*   Phase 9 (the smart pointers made anew):
*     <=>, operator<<, owner_equal and owner_hash, atomic_load and its kin for
*     shared_ptr, a deleter that takes no room, allocate_at_least.
*
* not here:
*   atomic<shared_ptr<T>>, atomic<weak_ptr<T>>, and the forms of atomic_load and
*   its kin that take a memory_order: they await <atomic>.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <memory> at once: it
* includes each header of its folder, memory/.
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
* path:      /inc/re_std/cpp/memory/memory.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_HPP
#define RE_STD_MEMORY_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./addressof.hpp"                      // addressof
#include "./pointer_traits.hpp"                 // pointer_traits
#include "./construct_at.hpp"                   // construct_at
#include "./destroy_at.hpp"                     // destroy_at
#include "./destroy.hpp"                        // destroy
#include "./default_delete.hpp"                 // default_delete
#include "./allocator_arg.hpp"                  // allocator_arg
#include "./uses_allocator.hpp"                 // uses_allocator
#include "./uses_allocator_construction_args.hpp"  // the function
#include "./make_obj_using_allocator.hpp"       // make_obj_using_allocator
#include "./uninitialized_construct_using_allocator.hpp"  // the function
#include "./bad_weak_ptr.hpp"                   // bad_weak_ptr
#include "./allocator.hpp"                      // allocator
#include "./allocator_traits.hpp"               // allocator_traits
#include "./allocation_result.hpp"              // allocation_result
#include "./unique_ptr.hpp"                     // unique_ptr
#include "./unique_ptr_swap.hpp"                // unique_ptr_swap
#include "./make_unique.hpp"                    // make_unique
#include "./shared_ptr.hpp"                     // shared_ptr
#include "./weak_ptr.hpp"                       // weak_ptr
#include "./enable_shared_from_this.hpp"        // enable_shared_from_this
#include "./make_shared.hpp"                    // make_shared
#include "./allocate_shared.hpp"                // allocate_shared
#include "./static_pointer_cast.hpp"            // static_pointer_cast
#include "./dynamic_pointer_cast.hpp"           // dynamic_pointer_cast
#include "./const_pointer_cast.hpp"             // const_pointer_cast
#include "./reinterpret_pointer_cast.hpp"       // reinterpret_pointer_cast
#include "./owner_less.hpp"                     // owner_less
#include "./owner_equal.hpp"                    // owner_equal, owner_hash
#include "./get_deleter.hpp"                    // get_deleter
#include "./shared_ptr_swap.hpp"                // shared_ptr_swap
#include "./weak_ptr_swap.hpp"                  // weak_ptr_swap
#include "./shared_ptr_atomic.hpp"              // atomic_load and its kin
#include "./uninitialized_copy.hpp"             // uninitialized_copy
#include "./uninitialized_copy_n.hpp"           // uninitialized_copy_n
#include "./uninitialized_fill.hpp"             // uninitialized_fill
#include "./uninitialized_fill_n.hpp"           // uninitialized_fill_n
#include "./uninitialized_default_construct.hpp"  // the function
#include "./uninitialized_default_construct_n.hpp"  // the function
#include "./uninitialized_value_construct.hpp"  // uninitialized_value_construct
#include "./uninitialized_value_construct_n.hpp"  // the function
#include "./uninitialized_move.hpp"             // uninitialized_move
#include "./uninitialized_move_n.hpp"           // uninitialized_move_n
#include "./ranges_construct_at.hpp"            // ranges::construct_at
#include "./ranges_destroy.hpp"                 // ranges::destroy
#include "./ranges_destroy_at.hpp"              // ranges::destroy_at
#include "./ranges_destroy_n.hpp"               // ranges::destroy_n
#include "./ranges_uninitialized_copy.hpp"      // ranges::uninitialized_copy
#include "./ranges_uninitialized_copy_n.hpp"    // the object
#include "./ranges_uninitialized_default_construct.hpp"  // the object
#include "./ranges_uninitialized_default_construct_n.hpp"  // the object
#include "./ranges_uninitialized_fill.hpp"      // ranges::uninitialized_fill
#include "./ranges_uninitialized_fill_n.hpp"    // the object
#include "./ranges_uninitialized_move.hpp"      // ranges::uninitialized_move
#include "./ranges_uninitialized_move_n.hpp"    // the object
#include "./ranges_uninitialized_value_construct.hpp"  // the object
#include "./ranges_uninitialized_value_construct_n.hpp"  // the object
#include "./make_shared_for_overwrite.hpp"      // make_shared_for_overwrite
#include "./allocate_shared_for_overwrite.hpp"  // allocate_shared_for_overwrite
#include "./align.hpp"                          // align
#include "./to_address.hpp"                     // to_address
#include "./assume_aligned.hpp"                 // assume_aligned
#include "./smart_pointer_hash.hpp"             // hash of the two pointers
#include "./smart_pointer_output.hpp"           // operator<< of both

#endif  // floor, for now


#endif  // RE_STD_MEMORY_HPP
