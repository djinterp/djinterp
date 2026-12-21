/*******************************************************************************
* djinterp [sync]                                                      cfg_rcu.h
*
* Build-time configuration for cpp/sync/rcu.hpp: how many reader slots a
* registry starts with.
*   Each thread that reads an RCU-protected object holds one slot in that
* object's registry, from its first read until it exits. When every slot is
* taken the registry links in another chunk, twice the size of the last, so
* the first chunk's size sets only where growth begins, never a limit.
*
*   targets:  cpp/sync/rcu.hpp -> DEpochRegistry, DDeferredReclaimer and
*             DRcuProtected, whose constructors take the size as their
*             default
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   Set D_CFG_RCU_FIRST_CHUNK with -D, or in cfg_custom.h, before any djinterp
* header; rcu.hpp includes this one. A constructor's argument overrides it for
* one object.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_RCU_FIRST_CHUNK, below: the slots in a registry's first chunk.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/cpp/sync/cfg_rcu.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_CONFIG_CPP_SYNC_CFG_RCU_H
#define DJINTERP_CONFIG_CPP_SYNC_CFG_RCU_H 1

#include "../../cfg_common.h"  // D_CFG_* helpers, user overrides


// D_CFG_RCU_FIRST_CHUNK
//   knob: the number of reader slots in a registry's first chunk; a
// constructor argument overrides it per object.
//   An integer from 1; the default, 64, is enough for most programs' reading
// threads to share one chunk, so a scan reads one contiguous array.
#ifndef D_CFG_RCU_FIRST_CHUNK
    #define D_CFG_RCU_FIRST_CHUNK 64
#endif  // D_CFG_RCU_FIRST_CHUNK

#if (D_CFG_RCU_FIRST_CHUNK) < 1
    #error "D_CFG_RCU_FIRST_CHUNK must be 1 or more"
#endif


#endif  // DJINTERP_CONFIG_CPP_SYNC_CFG_RCU_H
