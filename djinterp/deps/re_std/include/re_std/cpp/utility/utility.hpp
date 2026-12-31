/*******************************************************************************
* re_std [utility]                                                   utility.hpp
*
* umbrella header for re_std's <utility> implementation.
*
* current contents:
*   foundational (shipped earlier):
*     swap, move, forward, declval, pair, make_pair.
*   tail (shipped 2026-05-09):
*     exchange, as_const, to_underlying, integer_sequence /
*     index_sequence / make_integer_sequence / make_index_sequence /
*     index_sequence_for, cmp_equal / cmp_not_equal / cmp_less /
*     cmp_greater / cmp_less_equal / cmp_greater_equal / in_range,
*     unreachable, forward_like, in_place_type / in_place_index.
*   what other modules shipped first (named here from 2026-12-25):
*     move_if_noexcept, piecewise_construct, the <=> of a pair, its get,
*     tuple_size and tuple_element, in_place, and monostate and ignore,
*     which C++26 has here too.
*
* design notes:
*   - integer_sequence's recursive fallback is O(N) instantiation
*     depth; the builtin path (Clang/MSVC __make_integer_seq, GCC
*     __integer_pack) is O(1) and is preferred when available.
*   - cmp_* uses std::is_signed and std::make_unsigned (justified
*     localised exception); re_std::make_unsigned not yet shipped.
*   - in_place_t / in_place themselves live in optional/, monostate in
*     variant/, and ignore and what makes a tuple of a pair in tuple/, per
*     the project's earlier sequencing.
*   - the <=> of a pair asks <concepts>, so that no concept may include
*     this header: each includes what it uses of <utility>.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <utility> at once: it
* includes each header of its folder, utility/, and those parts of <utility>
* that are in optional/, tuple/ and variant/.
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
* path:      /include/re_std/cpp/utility/utility.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_UTILITY_HPP
#define RE_STD_UTILITY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// ---- foundational ----
#include "./swap.hpp"       // swap
#include "./move.hpp"       // move
#include "./forward.hpp"    // forward
#include "./declval.hpp"    // declval
#include "./pair.hpp"       // pair
#include "./make_pair.hpp"  // make_pair
// ---- tail (Phase 9, 2026-05-09) ----
#include "./exchange.hpp"               // exchange
#include "./as_const.hpp"               // as_const
#include "./to_underlying.hpp"          // to_underlying
#include "./integer_sequence.hpp"       // integer_sequence
#include "./make_integer_sequence.hpp"  // make_index_sequence
#include "./intcmp.hpp"                 // cmp_equal ... in_range
#include "./unreachable.hpp"            // unreachable
#include "./forward_like.hpp"           // forward_like
#include "./in_place_type.hpp"          // in_place_type
#include "./in_place_index.hpp"         // in_place_index
// ---- what other modules shipped first ----
#include "./move_if_noexcept.hpp"           // move_if_noexcept
#include "./piecewise_construct.hpp"        // piecewise_construct
#include "./pair_common_reference.hpp"      // common_type of two pairs
#include "./pair_compare_three_way.hpp"     // operator<=> of a pair
#include "../optional/in_place.hpp"         // in_place
#include "../tuple/ignore.hpp"              // ignore
#include "../tuple/pair_get.hpp"            // get of a pair
#include "../tuple/pair_tuple_element.hpp"  // tuple_element of a pair
#include "../tuple/pair_tuple_size.hpp"     // tuple_size of a pair
#include "../variant/monostate.hpp"         // monostate


#endif  // RE_STD_UTILITY_HPP
