/*******************************************************************************
* djinterp [cpp][test]                                       test_threadsafe.hpp
*
* Umbrella header for the DTest multithreading and threadsafe-behavior
* testing suite.  Includes every submodule of the multithreaded test
* harness in a single import:
*
*   test_thread.hpp           - exception-capturing thread wrapper
*                               (test_thread, DTestThreadGroup);
*                               also carries the threadsafe-testable
*                               SFINAE traits and C++20 concepts
*                               (formerly test_thread_traits.hpp /
*                                test_thread_concepts.hpp, folded in
*                                2026.07) in namespace
*                                djinterp::test::traits
*
*   test_sync.hpp             - coordination primitives for tests
*                               (test_latch, test_barrier, test_gate,
*                                DTestRendezvous, DSimultaneousStart)
*
*   test_concurrent.hpp       - N-way concurrent execution drivers
*                               (DConcurrentRunner, run_simultaneous,
*                                run_reader_writer, DPipelineRunner)
*
*   test_stress.hpp           - high-pressure repeated-operation drivers
*                               (DStressRunner, DTimedStress, DChaosRunner,
*                                DStressOp for weighted op-mix)
*
*   test_race.hpp             - fine-grained race observation
*                               (DRaceProbe, DAtomicityObserver,
*                                DLinearizationLog, DConsistencyCheck)
*
*   test_invariant.hpp        - concurrent invariant monitoring
*                               (DInvariantMonitor, DMonotonicGuard,
*                                DBoundedGuard, DInvariantScope)
*
*   test_deadlock.hpp         - deadlock & timeout detection
*                               (deadlock_watchdog, lock_order_tracker,
*                                DScopedDeadlockWatchdog)
*
*   test_thread_traits.hpp    - retired: folded into test_thread.hpp.
*   test_thread_concepts.hpp    Both are gone as standalone headers;
*                               their contents (the SFINAE trait
*                               surface and the C++20 concept layer)
*                               now live in test_thread.hpp above.
*                               Include test_thread.hpp for them.
*
* COMPLEMENTS
* -----------
*   This suite complements the threadsafe foundation module
* (../../core/sync/threadsafe.hpp) which provides the production-side
* primitives (lock_policy, atomic, condvar, cow, hazard_pointer, rcu).
* The test suite consumes those primitives to exercise threadsafe
* code under controlled concurrent load.
*
* PORTABILITY
* -----------
*   All submodules require C++11 minimum (uses <thread>, <mutex>,
* <chrono>, <atomic>, <condition_variable>).  C++98 fallbacks are
* provided where feasible - typically as single-threaded degenerate
* stubs that always succeed.
*
* HOW TO USE
* ----------
*   Each module produces a *_report struct convertible to a basic_test
* via to_test_object(DTestTypeId, name).  Test cases adopt the
* resulting basic_test into their suite tree, integrating multithreaded
* assertions seamlessly with the rest of DTest.
*
*   Users who need only a subset can include the individual submodule
* headers directly.  Existing code that includes this umbrella header
* continues to work unchanged.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_threadsafe.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.10.01
*******************************************************************************/

#ifndef DJINTERP_TEST_SYNC_TEST_THREADSAFE_HPP
#define DJINTERP_TEST_SYNC_TEST_THREADSAFE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/interval/closed_interval.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
// --- threadsafe foundation (production-side primitives) ---
//
//   Pulled in transitively so that callers who include this
// umbrella to test their threadsafe code do not also need to
// include <djinterp/cpp/sync/threadsafe.hpp> separately.  The
// individual test submodules also include the specific sync
// headers they consume.
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../cpp/sync/threadsafe.hpp" // djinterp's sync primitives,
                                         // re-exported
// foundational thread wrapper and group
#include "./test_thread.hpp"  // test_thread, DTestThreadGroup (re-exported)
// synchronization primitives
#include "./test_sync.hpp"  // test_latch, test_barrier (re-exported)
// concurrent execution drivers
#include "./test_concurrent.hpp"  // DConcurrentRunner (re-exported)
// stress and chaos drivers
#include "./test_stress.hpp"  // DStressRunner (re-exported)
// race observation and linearization
#include "./test_race.hpp"  // DRaceProbe (re-exported)
// invariant monitoring
#include "./test_invariant.hpp"  // DInvariantMonitor (re-exported)
// deadlock and timeout detection
#include "./test_deadlock.hpp"  // deadlock_watchdog (re-exported)

// NOTE: the SFINAE traits (formerly ./test_thread_traits.hpp) and the
// C++20 concepts (formerly ./test_thread_concepts.hpp) are now folded
// into ./test_thread.hpp (included above), so there is nothing to
// include here.  The standalone headers have been removed.

#endif  // floor, for now


#endif  // DJINTERP_TEST_SYNC_TEST_THREADSAFE_HPP
