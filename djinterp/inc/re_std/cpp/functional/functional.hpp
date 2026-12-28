/*******************************************************************************
* djinterp [re_std]                                               functional.hpp
*
* functional support header:
* umbrella header for `re_std/cpp/functional/`.
*   Includes every granular header in the module so that user code can
* `#include "re_std/cpp/functional/functional.hpp"` and pull in the whole
* shipped surface. Granular headers exist to keep TU compile times
* tight and the dependency graph explicit; this file is for callers
* that prefer convenience.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <functional> at once: it
* includes each header of its folder, functional/, and compare_three_way, which
* is in compare/.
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
* path:      /inc/re_std/cpp/functional/functional.hpp
* link(s):   TBA
* author(s): re_std                                          created: 2026.07.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_HPP
#define RE_STD_FUNCTIONAL_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER


// re_std
// arithmetic operations -------------------------------------------------
#include "./plus.hpp"        // plus
#include "./minus.hpp"       // minus
#include "./multiplies.hpp"  // multiplies
#include "./divides.hpp"     // divides
#include "./modulus.hpp"     // modulus
#include "./negate.hpp"      // negate
// comparisons -----------------------------------------------------------
#include "./equal_to.hpp"                    // equal_to
#include "./not_equal_to.hpp"                // not_equal_to
#include "./greater.hpp"                     // greater
#include "./less.hpp"                        // less
#include "./greater_equal.hpp"               // greater_equal
#include "./less_equal.hpp"                  // less_equal
#include "../compare/compare_three_way.hpp"  // compare_three_way
#include "./ranges_comparisons.hpp"          // ranges::equal_to, less ...
// logical ---------------------------------------------------------------
#include "./logical_and.hpp"  // logical_and
#include "./logical_or.hpp"   // logical_or
#include "./logical_not.hpp"  // logical_not
// bitwise ---------------------------------------------------------------
#include "./bit_and.hpp"  // bit_and
#include "./bit_or.hpp"   // bit_or
#include "./bit_xor.hpp"  // bit_xor
#include "./bit_not.hpp"  // bit_not
// identity --------------------------------------------------------------
#include "./identity.hpp"  // identity
// reference wrappers ----------------------------------------------------
#include "./reference_wrapper.hpp"  // reference_wrapper
#include "./ref.hpp"                // ref
#include "./cref.hpp"               // cref
#include "./unwrap_reference.hpp"   // unwrap_reference
#include "./unwrap_ref_decay.hpp"   // unwrap_ref_decay
// invocation ------------------------------------------------------------
#include "./invoke.hpp"    // invoke
#include "./invoke_r.hpp"  // invoke_r
#include "./mem_fn.hpp"    // mem_fn
#include "./not_fn.hpp"    // not_fn
// bind, what it asks, and its two simpler kin --------------------------
#include "./is_bind_expression.hpp"  // is_bind_expression
#include "./is_placeholder.hpp"      // is_placeholder
#include "./placeholders.hpp"        // placeholders::_1 to _10
#include "./bind.hpp"                // bind
#include "./bind_front.hpp"          // bind_front
#include "./bind_back.hpp"           // bind_back
// exception types -------------------------------------------------------
#include "./bad_function_call.hpp"  // bad_function_call
// callable wrappers -----------------------------------------------------
// (function throws bad_function_call above; include order is otherwise
//  immaterial thanks to the include guards.)
#include "./function.hpp"            // function
#include "./move_only_function.hpp"  // move_only_function
#include "./copyable_function.hpp"   // copyable_function
#include "./function_ref.hpp"        // function_ref
// hashing ---------------------------------------------------------------
#include "./hash.hpp"  // hash
// searchers --------------------------------------------------------------
#include "./boyer_moore_horspool_searcher.hpp"  // boyer_moore_horspool_searcher
#include "./boyer_moore_searcher.hpp"           // boyer_moore_searcher
#include "./default_searcher.hpp"               // default_searcher

#endif  // floor, for now


#endif  // RE_STD_FUNCTIONAL_HPP
