/*******************************************************************************
* djinterp [c][container]                                        cfg_container.h
*
* Feature configuration for the container module.
*   Provides hierarchical enable/disable toggles for optional functionality
* (e.g. filter) across all container types. The toggle hierarchy is:
*
*   dconfig.h    D_CFG_FILTER              (global master toggle)
*       |
*       v
*   cfg_container.h
*       |-- D_CFG_CONTAINER_FILTER         (all containers)
*       |      |
*       |      |-- D_CFG_CONTAINER_ARRAY_FILTER
*       |      |      (array, vector, buffer, matrix, bit, stack)
*       |      |
*       |      |-- D_CFG_CONTAINER_FILTER_ASSOCIATIVE
*       |      |      (dictionary, hash, map, table, registry)
*       |      |
*       |      |-- D_CFG_CONTAINER_FILTER_LINKED
*       |      |      (list, graph, tree, node)
*       |      |
*       |      |-- D_CFG_CONTAINER_FILTER_SET
*       |             (set)
*       |
*       v
*   <container>.h
*       |-- D_CFG_CONTAINER_FILTER_<TYPE>  (individual container)
*
*   Each level inherits from the level above unless explicitly overridden.
* Individual container toggles (e.g. D_CFG_CONTAINER_FILTER_ARRAY) are NOT
* resolved here; they are resolved lazily in the container's own header or
* in the corresponding *_filter.h module. This keeps the per-container
* symbols out of every translation unit that includes cfg_container.h.
*
*   Zero-overhead guarantee:
*   All toggles are resolved at compile time via preprocessor conditionals.
* When a feature is disabled, no code is generated and no symbols are emitted.
*
*   USAGE:
*   To disable filter for all associative containers:
*       #define D_CFG_CONTAINER_FILTER_ASSOCIATIVE 0
*       #include "container.h"
*
*   To disable filter for a single container:
*       #define D_CFG_CONTAINER_FILTER_VECTOR 0
*       #include "container\array\vector.h"
*
*   targets:  c/container/container.h -> D_CFG_CONTAINER_FILTER,
*                                        D_CFG_CONTAINER_ARRAY_FILTER
*             the C table's and the C++ array's configs, which inherit
*                 these aggregates
*   requires: cfg_common.h (D_CFG_IS_BOOL, user overrides)
*
* HOW TO USE
* ----------
*   Included by container.h; a build sets a knob before it (on the command line,
* or in a header it includes first) to change a default.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_ALL, D_CFG_FILTER, D_CFG_CONTAINER_FILTER and the
* per-container filter toggles choose what the containers build;
* D_CFG_CONTAINER_STRICT_STATUS, D_CFG_CONTAINER_LOG and
* D_CFG_CONTAINER_BATCH_ATOMIC set the status type, logging and a batch's
* default. Each is defined here only where the build has not set it.
*
*
* path:      /inc/djinterp/config/c/container/cfg_container.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.19
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ALL-CONTAINER TOGGLE
    --------------------
    1.  D_CFG_CONTAINER_ALL
    2.  D_CFG_FILTER
    3.  D_CFG_CONTAINER_FILTER
2.  CATEGORY-LEVEL TOGGLES
    ----------------------
    1.  D_CFG_CONTAINER_ARRAY_FILTER
    2.  D_CFG_CONTAINER_FILTER_ASSOCIATIVE
    3.  D_CFG_CONTAINER_FILTER_LINKED
    4.  D_CFG_CONTAINER_FILTER_SET
3.  ADDITIONAL CATEGORY GROUPINGS
    -----------------------------
    1.  D_CFG_CONTAINER_FILTER_ORDERED
    2.  D_CFG_CONTAINER_FILTER_INDEXED
    3.  D_CFG_CONTAINER_FILTER_HIERARCHICAL
4.  INTERNAL RESOLUTION HELPERS
    ---------------------------
    1.  D_INTERNAL_CFG_CONTAINER_RESOLVE
    2.  D_CFG_CONTAINER_STRICT_STATUS
    3.  D_CFG_CONTAINER_LOG
    4.  D_CFG_CONTAINER_BATCH_ATOMIC
*/

#ifndef DJINTERP_CONFIG_C_CONTAINER_CFG_CONTAINER_H
#define DJINTERP_CONFIG_C_CONTAINER_CFG_CONTAINER_H 1

// djinterp
#include "../../cfg_common.h"  // D_CFG_* helpers, user overrides


//==============================================================================
// 1.  ALL-CONTAINER TOGGLE
//==============================================================================


// 1.1
// D_CFG_CONTAINER_ALL
//   configuration: optional aggregate for the container subframework's
// boolean gates. NOT defaulted - its absence is meaningful. Define it to 0 or
// 1 and every gate with no explicit value of its own falls back to it;
// individual knobs still win. Mirrors D_CFG_FILE_ALL.

// 1.2
// D_CFG_FILTER
//   configuration: optional aggregate one level higher again - filter support
// across every subframework that has it. Also not defaulted.

// 1.3
// D_CFG_CONTAINER_FILTER
//   configuration: enable filter functionality for all container types.
// Inherits D_CFG_FILTER, then D_CFG_CONTAINER_ALL, then off. Override to 0 to
// disable filter across the entire container module without affecting
// non-container filter usage. This is its one definition: c/container/
// container.h reads it from here.
#ifndef D_CFG_CONTAINER_FILTER
    #if defined(D_CFG_FILTER)
        #define D_CFG_CONTAINER_FILTER D_CFG_FILTER
    #elif defined(D_CFG_CONTAINER_ALL)
        #define D_CFG_CONTAINER_FILTER D_CFG_CONTAINER_ALL
    #else
        #define D_CFG_CONTAINER_FILTER 0
    #endif
#endif  // D_CFG_CONTAINER_FILTER


//==============================================================================
// 2.  CATEGORY-LEVEL TOGGLES
//==============================================================================


// 2.1
// D_CFG_CONTAINER_ARRAY_FILTER
//   configuration: enable filter for contiguous (array-like) containers.
// Applies to: array, vector, buffer, matrix, bit, stack.
// Inherits from D_CFG_CONTAINER_FILTER.
#ifndef D_CFG_CONTAINER_ARRAY_FILTER
    #define D_CFG_CONTAINER_ARRAY_FILTER D_CFG_CONTAINER_FILTER
#endif  // D_CFG_CONTAINER_ARRAY_FILTER

// validation: both gates the C container headers read are booleans
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_FILTER)
    #error "D_CFG_CONTAINER_FILTER must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_ARRAY_FILTER)
    #error "D_CFG_CONTAINER_ARRAY_FILTER must be 0 or 1"
#endif

// 2.2
// D_CFG_CONTAINER_FILTER_ASSOCIATIVE
//   configuration: enable filter for associative (key-value) containers.
// Applies to: dictionary, hash, map, table, registry.
// Inherits from D_CFG_CONTAINER_FILTER. Nothing reads it yet: no filter
// exists for these containers.
#ifndef D_CFG_CONTAINER_FILTER_ASSOCIATIVE
    #define D_CFG_CONTAINER_FILTER_ASSOCIATIVE D_CFG_CONTAINER_FILTER
#endif  // D_CFG_CONTAINER_FILTER_ASSOCIATIVE

// 2.3
// D_CFG_CONTAINER_FILTER_LINKED
//   configuration: enable filter for linked (pointer-based) containers.
// Applies to: list, graph, tree, node.
// Inherits from D_CFG_CONTAINER_FILTER. Nothing reads it yet: no filter
// exists for these containers.
#ifndef D_CFG_CONTAINER_FILTER_LINKED
    #define D_CFG_CONTAINER_FILTER_LINKED D_CFG_CONTAINER_FILTER
#endif  // D_CFG_CONTAINER_FILTER_LINKED

// 2.4
// D_CFG_CONTAINER_FILTER_SET
//   configuration: enable filter for set-like containers.
// Applies to: set.
// Inherits from D_CFG_CONTAINER_FILTER. Nothing reads it yet: no filter
// exists for these containers.
#ifndef D_CFG_CONTAINER_FILTER_SET
    #define D_CFG_CONTAINER_FILTER_SET D_CFG_CONTAINER_FILTER
#endif  // D_CFG_CONTAINER_FILTER_SET


//==============================================================================
// 3.  ADDITIONAL CATEGORY GROUPINGS
//==============================================================================
// these are convenience aliases that group categories differently. Each
// inherits from D_CFG_CONTAINER_FILTER unless overridden.


// 3.1
// D_CFG_CONTAINER_FILTER_ORDERED
//   configuration: enable filter for ordered containers (those that maintain
// insertion or sorted order).
// Applies to: array, vector, list, stack.
// Inherits from D_CFG_CONTAINER_FILTER. Nothing reads it yet: no filter
// exists for these containers.
#ifndef D_CFG_CONTAINER_FILTER_ORDERED
    #define D_CFG_CONTAINER_FILTER_ORDERED D_CFG_CONTAINER_FILTER
#endif  // D_CFG_CONTAINER_FILTER_ORDERED

// 3.2
// D_CFG_CONTAINER_FILTER_INDEXED
//   configuration: enable filter for containers supporting O(1) indexed
// access.
// Applies to: array, vector, buffer, matrix, bit.
// Inherits from D_CFG_CONTAINER_FILTER. Nothing reads it yet: no filter
// exists for these containers.
#ifndef D_CFG_CONTAINER_FILTER_INDEXED
    #define D_CFG_CONTAINER_FILTER_INDEXED D_CFG_CONTAINER_FILTER
#endif  // D_CFG_CONTAINER_FILTER_INDEXED

// 3.3
// D_CFG_CONTAINER_FILTER_HIERARCHICAL
//   configuration: enable filter for hierarchical (tree-based) containers.
// Applies to: tree, graph.
// Inherits from D_CFG_CONTAINER_FILTER. Nothing reads it yet: no filter
// exists for these containers.
#ifndef D_CFG_CONTAINER_FILTER_HIERARCHICAL
    #define D_CFG_CONTAINER_FILTER_HIERARCHICAL D_CFG_CONTAINER_FILTER
#endif  // D_CFG_CONTAINER_FILTER_HIERARCHICAL

// validation: the category gates are booleans too
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_FILTER_ASSOCIATIVE)
    #error "D_CFG_CONTAINER_FILTER_ASSOCIATIVE must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_FILTER_LINKED)
    #error "D_CFG_CONTAINER_FILTER_LINKED must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_FILTER_SET)
    #error "D_CFG_CONTAINER_FILTER_SET must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_FILTER_ORDERED)
    #error "D_CFG_CONTAINER_FILTER_ORDERED must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_FILTER_INDEXED)
    #error "D_CFG_CONTAINER_FILTER_INDEXED must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_FILTER_HIERARCHICAL)
    #error "D_CFG_CONTAINER_FILTER_HIERARCHICAL must be 0 or 1"
#endif


//==============================================================================
// 4.  INTERNAL RESOLUTION HELPERS
//==============================================================================
// these macros are used by individual container headers to resolve their
// own toggle from the category they belong to.  They are NOT intended for
// direct use by consumers.


// 4.1
// D_INTERNAL_CFG_CONTAINER_RESOLVE
//   macro: resolves a per-container toggle from its category default.
// If D_CFG_CONTAINER_FILTER_<TYPE> is already defined, it is kept.
// Otherwise it inherits from _category_default.
// This macro is expanded in the container's own header, not here.
#define D_INTERNAL_CFG_CONTAINER_RESOLVE(type_upper, category_default)         \
    D_CFG_CONTAINER_FILTER_##type_upper

// 4.2
// D_CFG_CONTAINER_STRICT_STATUS
//   knob: when 1, dj_container_status_t (container_codes.h) is a one-member
// struct, so a status read without d_container_failed, d_container_ok or
// d_container_yes does not compile. For a CI build that guards every caller;
// default 0, the enum.
#ifndef D_CFG_CONTAINER_STRICT_STATUS
    #define D_CFG_CONTAINER_STRICT_STATUS 0
#endif  // D_CFG_CONTAINER_STRICT_STATUS

// 4.3
// D_CFG_CONTAINER_LOG
//   knob: when 1, a container logs, through log.h, the conditions a caller
// cannot see in its code, a broken invariant above all, at the point where
// they happen. Default 0: the containers return their codes, and their
// callers log them.
#ifndef D_CFG_CONTAINER_LOG
    #define D_CFG_CONTAINER_LOG 0
#endif  // D_CFG_CONTAINER_LOG

// 4.4
// D_CFG_CONTAINER_BATCH_ATOMIC
//   knob: how a batch (a registry's add_rows or add_aliases) that fails
// partway ends, when neither the call (D_CONTAINER_BATCH_ATOMIC or
// D_CONTAINER_BATCH_PARTIAL, container.h) nor the registry (its flags
// D_REGISTRY_FLAG_BATCH_ATOMIC or D_REGISTRY_FLAG_BATCH_PARTIAL) chooses.
// Default 1, all or nothing: the batch is checked whole before any of it is
// added, and a failure changes nothing. 0 keeps what was added before the
// failure.
#ifndef D_CFG_CONTAINER_BATCH_ATOMIC
    #define D_CFG_CONTAINER_BATCH_ATOMIC 1
#endif  // D_CFG_CONTAINER_BATCH_ATOMIC

// validation: the three knobs are booleans
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_STRICT_STATUS)
    #error "D_CFG_CONTAINER_STRICT_STATUS must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_LOG)
    #error "D_CFG_CONTAINER_LOG must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CONTAINER_BATCH_ATOMIC)
    #error "D_CFG_CONTAINER_BATCH_ATOMIC must be 0 or 1"
#endif

#endif  // DJINTERP_CONFIG_C_CONTAINER_CFG_CONTAINER_H
