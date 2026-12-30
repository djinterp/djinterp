/*******************************************************************************
* djinterp [meta]                                              member_traits.hpp
*
* Deprecated: the old home of the member-typedef detectors.
*   Deprecated - transitional shim. The contents of this header moved:
*     - the nested-typedef detection macro and the extract-or-fallback macro
*       are now the canonical D_TYPE_TRAIT_HAS_TYPE /
*         D_TYPE_TRAIT_MEMBER_TYPE_OR
*       in trait_detect.hpp;
*     - the concrete shared detectors (has_input_type, has_result_type,
*       has_item_type, has_value_type, has_kind_type, ...) and the
*       pick_member_type helper are now in member_types.hpp.
*   This file remains only so that existing includers (parser_traits.hpp,
* scanner_traits.hpp, token_traits.hpp, ...) keep compiling while they are
* repointed. It pulls in the new headers and restores the two old macro
* spellings as one-line forwards to their canonical replacements. These forwards
* are deliberately confined to this deprecated file - the canonical headers
* carry no aliases.
*   Migration (then delete this file):
*     #include ".../member_traits.hpp"
*         -> #include ".../member_types.hpp"
*     D_DEFINE_HAS_MEMBER_TYPE(name)
*         -> D_TYPE_TRAIT_HAS_TYPE(has_name, name)
*     D_DEFINE_MEMBER_TYPE_OR(t, m, f)
*         -> D_TYPE_TRAIT_MEMBER_TYPE_OR(t, m, f)
*
* HOW TO USE
* ----------
*   Include member_types.hpp instead, as the description's migration table
* shows; this header forwards to it and to trait_detect.hpp until it goes.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/meta/member_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.29
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_META_MEMBER_TRAITS_HPP
#define DJINTERP_META_MEMBER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../djinterp.hpp"     // framework root
#include "./trait_detect.hpp"  // canonical macro homes
#include "./member_types.hpp"  // concrete detectors + pick_member_type


// D_DEFINE_HAS_MEMBER_TYPE
//   macro (deprecated): forwards to the canonical D_TYPE_TRAIT_HAS_TYPE,
// auto-deriving the trait name `has_<NAME>` as the old macro did.
#define D_DEFINE_HAS_MEMBER_TYPE(NAME)                                        \
    D_TYPE_TRAIT_HAS_TYPE(has_##NAME, NAME)

// D_DEFINE_MEMBER_TYPE_OR
//   macro (deprecated): forwards verbatim to the canonical
// D_TYPE_TRAIT_MEMBER_TYPE_OR.
#define D_DEFINE_MEMBER_TYPE_OR(TRAIT, MEMBER, FALLBACK)                      \
    D_TYPE_TRAIT_MEMBER_TYPE_OR(TRAIT, MEMBER, FALLBACK)

#endif  // floor, for now


#endif  // DJINTERP_META_MEMBER_TRAITS_HPP
