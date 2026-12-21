/*******************************************************************************
* djinterp [re_std]                                                  utility.hpp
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
*
* not yet implemented:
*   - move_if_noexcept   - needs is_copy_constructible (not yet
*                            in re_std's type_traits foundation).
*
* design notes:
*   - integer_sequence's recursive fallback is O(N) instantiation
*     depth; the builtin path (Clang/MSVC __make_integer_seq, GCC
*     __integer_pack) is O(1) and is preferred when available.
*   - cmp_* uses std::is_signed and std::make_unsigned (justified
*     localised exception); re_std::make_unsigned not yet shipped.
*   - in_place_t / in_place themselves live in <optional> per the
*     project's earlier sequencing (optional shipped first); only
*     in_place_type / in_place_index are here.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <utility> at once: it
* includes each header of its folder, utility/.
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
* path:      /inc/re_std/cpp/utility/utility.hpp
* link(s):   TBA
* author(s): re_std team                                     created: 2026.05.09
*                                                            revised: 2026.12.21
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
#include "./exchange.hpp"          // exchange
#include "./as_const.hpp"          // as_const
#include "./to_underlying.hpp"     // to_underlying
#include "./integer_sequence.hpp"  // integer_sequence
#include "./intcmp.hpp"            // intcmp
#include "./unreachable.hpp"       // unreachable
#include "./forward_like.hpp"      // forward_like
#include "./in_place_type.hpp"     // in_place_type


#endif  // RE_STD_UTILITY_HPP
