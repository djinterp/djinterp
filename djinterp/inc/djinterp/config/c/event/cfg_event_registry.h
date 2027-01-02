/*******************************************************************************
* djinterp [event]                                          cfg_event_registry.h
*
*   Configuration for the registry and its folds: which of the two outer folds
* compile, and whether the staging path is available.
*
*   Dispatch itself has no knob. It is the inner fold of seq over the masked
* word and it is the event system; a build without it is not a smaller event
* subframework, it is not one.
*
*   targets:  c/event/event_registry_common.h, cpp/event/event_registry.hpp
*             ->  D_INTERNAL_EVENT_REGISTRY_RUN, _STAGING, _STAGING_ALLOC,
*                 _MERGE
*   requires: cfg_common.h; cfg_event_common.h; cfg_event_table.h
*
* HOW TO USE
* ----------
*   event.h includes it, through the module's headers. A build sets a knob by
* defining it before the first include, or on the command line; each knob left
* undefined takes the default shown here.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Every knob the targets list, each described where it is defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/event/cfg_event_registry.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.31
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
2.  VALIDATION
    ----------
3.  DERIVED VALUES
    --------------
*/

#ifndef DJINTERP_CONFIG_C_EVENT_CFG_EVENT_REGISTRY_H
#define DJINTERP_CONFIG_C_EVENT_CFG_EVENT_REGISTRY_H 1

// djinterp
#include "../../cfg_common.h"  // D_CFG_IS_ON, D_CFG_IS_OFF, D_CFG_NORM
#include "cfg_event_common.h"  // the knobs, resolved
// the registry's storage is the table, so its config is a dependency.
#include "cfg_event_table.h"  // the table's knobs


//==============================================================================
// 1.  KNOBS
//==============================================================================

// D_CFG_EVENT_REGISTRY_RUN
//   brief: 1 compiles run - the outer fold of dispatch over a homogeneous
// trace. A caller can always write the loop itself; what run adds is one
// definition of it, shared by both languages.
#ifndef D_CFG_EVENT_REGISTRY_RUN
#   ifdef D_CFG_EVENT_ALL
#       define D_CFG_EVENT_REGISTRY_RUN D_CFG_EVENT_ALL
#   else
#       define D_CFG_EVENT_REGISTRY_RUN 1
#   endif  // D_CFG_EVENT_ALL
#endif  // D_CFG_EVENT_REGISTRY_RUN

// D_CFG_EVENT_REGISTRY_STAGING
//   brief: 1 compiles the staging path - compile() into a fused word, and
// drive() over it. This is the freedom to choose when to evaluate: the same
// dispatch with its binding moved earlier. Switching it off costs the fused
// path and nothing else, because the fused and erased paths share one fold.
#ifndef D_CFG_EVENT_REGISTRY_STAGING
#   ifdef D_CFG_EVENT_ALL
#       define D_CFG_EVENT_REGISTRY_STAGING D_CFG_EVENT_ALL
#   else
#       define D_CFG_EVENT_REGISTRY_STAGING 1
#   endif  // D_CFG_EVENT_ALL
#endif  // D_CFG_EVENT_REGISTRY_STAGING


//==============================================================================
// 2.  VALIDATION
//==============================================================================

#if !D_CFG_IS_ON(D_CFG_EVENT_REGISTRY_RUN) &&                                 \
    !D_CFG_IS_OFF(D_CFG_EVENT_REGISTRY_RUN)
#   error "D_CFG_EVENT_REGISTRY_RUN must be 0 or 1"
#endif
#if !D_CFG_IS_ON(D_CFG_EVENT_REGISTRY_STAGING) &&                             \
    !D_CFG_IS_OFF(D_CFG_EVENT_REGISTRY_STAGING)
#   error "D_CFG_EVENT_REGISTRY_STAGING must be 0 or 1"
#endif


//==============================================================================
// 3.  DERIVED VALUES
//==============================================================================

// D_INTERNAL_EVENT_REGISTRY_RUN
//   brief: 1 when the outer fold, run, should be declared.
#define D_INTERNAL_EVENT_REGISTRY_RUN                                         \
    D_CFG_NORM(D_CFG_EVENT_REGISTRY_RUN)

// D_INTERNAL_EVENT_REGISTRY_STAGING
//   brief: 1 when the fused word's staging should be declared.
#define D_INTERNAL_EVENT_REGISTRY_STAGING                                     \
    D_CFG_NORM(D_CFG_EVENT_REGISTRY_STAGING)

// D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC
//   brief: 1 when the allocating compile() should be declared - staging on,
// and allocation available. The compile-into-caller-storage form is declared
// whenever staging is on, so the fused path survives a no-allocator build.
#if D_CFG_IS_ON(D_CFG_EVENT_REGISTRY_STAGING) &&                              \
    D_CFG_IS_ON(D_CFG_EVENT_TABLE_ALLOC)
#   define D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC 1
#else
#   define D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC 0
#endif

// D_INTERNAL_EVENT_REGISTRY_MERGE
//   brief: 1 when registry merge should be declared. Propagated from the
// table rather than given its own knob: the registry's merge IS the table's
// merge, and a second switch over one operation is a second place to be
// wrong.
#define D_INTERNAL_EVENT_REGISTRY_MERGE                                       \
    D_INTERNAL_EVENT_TABLE_MERGE


#endif  // DJINTERP_CONFIG_C_EVENT_CFG_EVENT_REGISTRY_H
