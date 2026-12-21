/*******************************************************************************
* djinterp [container]                                               container.h
*
*   The root of the C container module: its configuration
* (djinterp/config/c/container/cfg_container.h), the merge-conflict flags
* its maps and registries share, and how a batch that fails partway ends.
* Each container has its own header, under array/, buffer/, map/, node/,
* registry/, stack/, table/, tree/ and vector/, and is included by name where
* it is used.
*   Thread safety: no function in the module keeps state of its own. Each
* container is its caller's to synchronise; circular_array_mtx.h is the
* circular array with a lock of its own.
*
* HOW TO USE
* ----------
*   Include container.h through any container header: it holds the containers'
* shared enums (dj_merge_conflict_flag, dj_container_batch) and their build
* configuration.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_ALL, D_CFG_CONTAINER_FILTER and the per-container toggles
* (cfg_container.h) choose what the containers build;
* D_CFG_CONTAINER_BATCH_ATOMIC sets a batch's default, which enum
* dj_container_batch overrides call by call.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/container.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.31
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONTAINER CONFIGURATION
    -----------------------
    1.  dj_merge_conflict_flag
    2.  dj_container_batch
*/

#ifndef DJINTERP_C_CONTAINER_H
#define DJINTERP_C_CONTAINER_H 1

// djinterp
#include "../djinterp.h"                             // framework root
#include "../../config/c/container/cfg_container.h"  // D_CFG_CONTAINER_*


//==============================================================================
// 1.  CONTAINER CONFIGURATION
//==============================================================================
//   the container knobs (D_CFG_CONTAINER_FILTER, D_CFG_CONTAINER_ARRAY_FILTER,
// the D_CFG_CONTAINER_ALL and D_CFG_FILTER aggregates) are resolved and
// validated in djinterp/config/c/container/cfg_container.h, included above:
// a module reads its configuration, it does not derive it (the localization
// rule of docs/djinterp/config/dconfig_readme.html).

// 1.1
// dj_merge_conflict_flag
//   enum: how a merge resolves a key that already exists in the destination
// container - leave the incumbent, replace it, or retain both entries.
enum dj_merge_conflict_flag
{
    D_MERGE_CONFLICT_FLAG_IGNORE    = 0x00,
    D_MERGE_CONFLICT_FLAG_OVERWRITE,
    D_MERGE_CONFLICT_FLAG_KEEP_BOTH
};

// 1.2
// dj_container_batch
//   enum: how a batch that fails partway ends, chosen per call. DEFAULT
// defers to the container (a registry's batch flags), then to the knob
// D_CFG_CONTAINER_BATCH_ATOMIC; ATOMIC checks the whole batch before adding
// any of it, so a failure changes nothing; PARTIAL adds one at a time and
// keeps what was added before the first failure.
enum dj_container_batch
{
    D_CONTAINER_BATCH_DEFAULT = 0,
    D_CONTAINER_BATCH_ATOMIC,
    D_CONTAINER_BATCH_PARTIAL
};


#endif  // DJINTERP_C_CONTAINER_H
