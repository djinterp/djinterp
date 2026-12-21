/*******************************************************************************
* djinterp [test.sync]                                         test_threadsafe.h
*
* DTest's C helpers for testing threads and threadsafe behaviour, in one
* include.
*   The C face of test_threadsafe.hpp. It includes each part:
*
*     c/sync/dcoord.h    the meeting points that coordinate tests (latch,
*                        barrier, gate, rendezvous, start line): the general
*                        C of what test_sync.hpp gives C++
*     test_thread.h      a thread that records its own life, and a group
*     test_concurrent.h  runs of N ways at once (the run, the simultaneous
*                        and reader-writer patterns, the pipeline)
*     test_stress.h      operations repeated under pressure (fixed, timed,
*                        a weighted mix)
*     test_race.h        fine observation of races (the probe, the
*                        atomicity observer, the linearization log, the
*                        consistency check)
*     test_invariant.h   invariants held under concurrency (the monitor, its
*                        scope, the monotonic and bounded guards)
*     test_deadlock.h    deadlocks and timeouts (the watchdog, its scope,
*                        the lock-order tracker)
*
*   What it complements. c/sync's foundation (dmutex.h, datomic.h,
* threadsafe_common.h) gives the primitives production uses; these parts use
* them to exercise threadsafe code under load the test controls. Each part
* is C99 through C23, and compiles as C++ too; the parts' sources are
* djinterp_c_test_sync, which brings c/sync with it.
*
* HOW TO USE
* ----------
*   Each part fills plain reports of bools and counts, which a suite hands
* to its own checks. A caller that needs only some parts can include those
* directly.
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/sync/test_threadsafe.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PARTS
    ---------
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_THREADSAFE_H
#define DJINTERP_C_TEST_SYNC_TEST_THREADSAFE_H 1


//==============================================================================
// 1.  THE PARTS
//==============================================================================
//   the foundation comes in with the rest, so a caller that includes this
// header to test its threadsafe code need not include it too.

// djinterp
#include "../../../../c/djinterp.h"                // framework root
#include "../../../../c/sync/datomic.h"            // the atomics
#include "../../../../c/sync/dcoord.h"             // the meeting points
#include "../../../../c/sync/dmutex.h"             // mutexes, threads
#include "../../../../c/sync/threadsafe_common.h"  // the spinlock, levels
#include "./test_concurrent.h"                     // the runs
#include "./test_deadlock.h"                       // the watchdog, tracker
#include "./test_invariant.h"                      // the monitor, guards
#include "./test_race.h"                           // probes, observers
#include "./test_stress.h"                         // stress
#include "./test_thread.h"                         // the thread, the group


#endif  // DJINTERP_C_TEST_SYNC_TEST_THREADSAFE_H
