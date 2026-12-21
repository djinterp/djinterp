/*******************************************************************************
* djinterp [sync]                                                 threadsafe.hpp
*
* The thread-safe foundation in one header: every container-agnostic sync
* module, for a translation unit that wants them all. One that needs only a
* few may include those modules' headers instead.
*
*   lock_policy.hpp     DThreadSafetyLevel, every policy struct,
*                       DSelectLockPolicy, DDefaultLockPolicy
*   lock_guard.hpp      DScopedReadLock, DScopedWriteLock, DScopedTryLock,
*                       DScopedTimedLock, DUpgradeLock
*   lock_policy_c.hpp   the C-backed RAII guards and lock policies
*                       (DCExclusive, DCShared, DCRecursive, DCSpinlock)
*   atomic.hpp          DAtomicSize, DAtomicVersion, DAtomicFlagGuard,
*                       DAtomicStampedPtr
*   condvar.hpp         DPortableCondvar, DPortableOnce,
*                       hardware_concurrency(), d_thread_yield()
*   cow.hpp             DCowPtr, DImmutableSnapshot, DCowState (copy-on-write
*                       and snapshot primitives)
*   hazard_pointer.hpp  DHazardRecord, DHazardDomain, DScopedHazard,
*                       DTypedHazardPtr, DMultiHazardDomain, DRetiredList
*   rcu.hpp             DEpochCounter, DEpochGuard, DEpochRegistry,
*                       DDeferredReclaimer, DRcuProtected
*
*   Every type is in namespace djinterp.
*
* HOW TO USE
* ----------
*   Include it when a translation unit wants every container-agnostic sync
* module; include the modules' own headers when it needs only a few.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   cfg_rcu.h's D_CFG_RCU_FIRST_CHUNK, as rcu.hpp reads it; no other.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/sync/threadsafe.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.23
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_SYNC_THREADSAFE_HPP
#define DJINTERP_SYNC_THREADSAFE_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp: the container-agnostic sync modules
#include "./lock_policy.hpp"     // the lock policies
#include "./lock_guard.hpp"      // the scoped locks
#include "./lock_policy_c.hpp"   // the C-backed lock policies
#include "./atomic.hpp"          // DAtomicSize, DAtomicVersion and kin
#include "./condvar.hpp"         // DPortableCondvar, DPortableOnce
#include "./cow.hpp"             // DCowPtr, DImmutableSnapshot
#include "./hazard_pointer.hpp"  // DHazardDomain, DScopedHazard and kin
#include "./rcu.hpp"             // DRcuProtected, DEpochRegistry and kin

#endif  // floor, for now


#endif  // DJINTERP_SYNC_THREADSAFE_HPP
