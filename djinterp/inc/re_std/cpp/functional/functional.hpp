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
*   Symbols deferred to later milestones (`move_only_function`,
* `copyable_function`, `function_ref`, `bind`, `bind_front`,
* `bind_back`, the `placeholders::_N`, the searchers) are not part of
* this umbrella because their granular headers do not yet exist.
*
*
* path:      /inc/re_std/cpp/functional/functional.hpp
* link(s):   TBA
* author(s): re_std                                          created: 2026.07.25
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_HPP
#define RE_STD_FUNCTIONAL_HPP 1

// FLOOR, FOR NOW: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER


// re_std
// arithmetic operations -------------------------------------------------
#include "./plus.hpp"
#include "./minus.hpp"
#include "./multiplies.hpp"
#include "./divides.hpp"
#include "./modulus.hpp"
#include "./negate.hpp"
// comparisons -----------------------------------------------------------
#include "./equal_to.hpp"
#include "./not_equal_to.hpp"
#include "./greater.hpp"
#include "./less.hpp"
#include "./greater_equal.hpp"
#include "./less_equal.hpp"
// logical ---------------------------------------------------------------
#include "./logical_and.hpp"
#include "./logical_or.hpp"
#include "./logical_not.hpp"
// bitwise ---------------------------------------------------------------
#include "./bit_and.hpp"
#include "./bit_or.hpp"
#include "./bit_xor.hpp"
#include "./bit_not.hpp"
// identity --------------------------------------------------------------
#include "./identity.hpp"
// reference wrappers ----------------------------------------------------
#include "./reference_wrapper.hpp"
#include "./ref.hpp"
#include "./cref.hpp"
#include "./unwrap_reference.hpp"
#include "./unwrap_ref_decay.hpp"
// invocation ------------------------------------------------------------
#include "./invoke.hpp"
#include "./invoke_r.hpp"
#include "./mem_fn.hpp"
#include "./not_fn.hpp"
// bind support traits (primary templates only - bind itself deferred) -
#include "./is_bind_expression.hpp"
#include "./is_placeholder.hpp"
// exception types -------------------------------------------------------
#include "./bad_function_call.hpp"
// callable wrappers -----------------------------------------------------
// (function throws bad_function_call above; include order is otherwise
//  immaterial thanks to the include guards.)
#include "./function.hpp"
// hashing ---------------------------------------------------------------
#include "./hash.hpp"

#endif  // floor, for now

#endif  // RE_STD_FUNCTIONAL_HPP
