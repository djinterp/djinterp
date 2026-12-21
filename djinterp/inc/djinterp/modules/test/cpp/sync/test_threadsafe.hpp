/*******************************************************************************
* djinterp [test.sync]                                       test_threadsafe.hpp
*
* DTest's suite for testing threads and threadsafe behaviour, in one include.
*   It includes each part of the multithreaded test harness:
*
*     test_thread.hpp      a thread wrapper that captures exceptions
*                          (DTestThread, DTestThreadGroup); it also carries
*                          the SFINAE traits of what is threadsafe to test,
*                          and their C++20 concepts, in djinterp::test::traits
*     test_sync.hpp        primitives that coordinate tests (DTestLatch,
*                          DTestBarrier, DTestGate, DTestRendezvous,
*                          DSimultaneousStart)
*     test_concurrent.hpp  drivers that run N ways at once
*                          (DConcurrentRunner, run_simultaneous,
*                          run_reader_writer, DPipelineRunner)
*     test_stress.hpp      drivers that repeat operations under pressure
*                          (DStressRunner, DTimedStress, DChaosRunner, and
*                          DStressOp for a weighted mix)
*     test_race.hpp        fine observation of races (DRaceProbe,
*                          DAtomicityObserver, DLinearizationLog,
*                          DConsistencyCheck)
*     test_invariant.hpp   watching invariants under concurrency
*                          (DInvariantMonitor, DMonotonicGuard,
*                          DBoundedGuard, DInvariantScope)
*     test_deadlock.hpp    finding deadlocks and timeouts
*                          (DDeadlockWatchdog, DLockOrderTracker,
*                          DScopedDeadlockWatchdog)
*
* test_thread_traits.hpp and test_thread_concepts.hpp were folded into
* test_thread.hpp in 2026.07 and are gone; include test_thread.hpp for them.
*
*   What it complements. The threadsafe foundation (cpp/sync/threadsafe.hpp)
* gives the primitives production uses (lock_policy, atomic, condvar, cow,
* hazard_pointer, rcu); this suite uses them to exercise threadsafe code
* under concurrent load it controls.
*
*   Each part needs C++11 (<thread>, <mutex>, <chrono>, <atomic>,
* <condition_variable>); below it, where it can, a part gives a fallback,
* typically a degenerate stub that runs on one thread and always succeeds.
*
* HOW TO USE
* ----------
*   Each part makes a *_report struct that to_test_object(DTestTypeId, name)
* turns into a DBasicTest, which a test case adopts into its suite's tree, so
* multithreaded assertions sit with the rest of DTest.
*
*   A caller that needs only some of it can include those parts directly;
* code that includes this header goes on working as it did.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_threadsafe.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PARTS
    ---------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_THREADSAFE_HPP
#define DJINTERP_TEST_SYNC_TEST_THREADSAFE_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the closed_interval.hpp it
// reaches needs C++17. Every level compiles first; a port down waits until
// something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 1.  THE PARTS
//==============================================================================
//   threadsafe.hpp comes in with the rest, so a caller that includes this
// header to test its threadsafe code need not include it too; each part also
// includes the sync headers it uses.

// djinterp
#include "../../../../cpp/djinterp.hpp"         // framework root
#include "../../../../cpp/sync/threadsafe.hpp"  // the sync primitives
#include "./test_thread.hpp"      // DTestThread, DTestThreadGroup
#include "./test_sync.hpp"        // DTestLatch, DTestBarrier
#include "./test_concurrent.hpp"  // DConcurrentRunner
#include "./test_stress.hpp"      // DStressRunner
#include "./test_race.hpp"        // DRaceProbe
#include "./test_invariant.hpp"   // DInvariantMonitor
#include "./test_deadlock.hpp"    // DDeadlockWatchdog

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_SYNC_TEST_THREADSAFE_HPP
