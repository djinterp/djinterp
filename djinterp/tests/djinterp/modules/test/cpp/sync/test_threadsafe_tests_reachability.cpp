/*******************************************************************************
* djinterp [test.sync]                    test_threadsafe_tests_reachability.cpp
*
*   Section TU: every submodule's public entities resolve and construct after
* a single include of the umbrella.
*
*   Nothing here includes a submodule header directly - that is the whole
* point.  If an include is dropped from test_threadsafe.hpp, this TU stops
* compiling, which is exactly the regression signal wanted.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_threadsafe_tests_reachability.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <atomic>  // std::atomic, std::memory_order_acq_rel
#include <chrono>  // unused here
#include <string>  // std::string
// djinterp
#include "test_threadsafe_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

bool tests_ureach_thread_module()
{
    dt::DTestThread       t;
    dt::DTestThreadGroup g;

    D_HU_CHECK(t.is_idle());
    D_HU_CHECK(t.id() == 0u);
    D_HU_CHECK(g.empty());

    // the nested type aliases came along too
    D_HU_CHECK(t.elapsed() == dt::DTestThread::duration_type::zero());

    return true;
}

bool tests_ureach_sync_module()
{
    dt::DTestLatch          latch(1);
    dt::DTestBarrier        barrier(1);
    dt::DTestGate           gate;
    dt::DTestRendezvous<int> rv;
    dt::DSimultaneousStart  start(1);

    D_HU_CHECK(latch.remaining() == 1u);
    D_HU_CHECK(barrier.expected() == 1u);
    D_HU_CHECK(!gate.is_open());
    D_HU_CHECK(start.expected() == 1u);

    int out = 0;
    D_HU_CHECK(!rv.try_receive(&out));

    return true;
}

bool tests_ureach_concurrent_module()
{
    dt::DConcurrentRunner     runner;
    dt::DPipelineRunner       pipe(1);
    dt::DConcurrentRunReport report;
    dt::DThreadReport         tr;

    D_HU_CHECK(runner.thread_count() == 0u);
    D_HU_CHECK(pipe.phase_count() == 0u);
    D_HU_CHECK(!report.success());
    D_HU_CHECK(tr.id == 0u);

    return true;
}

bool tests_ureach_stress_module()
{
    dt::DStressRunner runner;
    dt::DTimedStress  timed;
    dt::DChaosRunner  chaos;
    dt::DStressOp     op;
    dt::DStressReport report;

    D_HU_CHECK(runner.thread_count() == 1u);
    D_HU_CHECK(chaos.op_count() == 0u);
    D_HU_CHECK(op.weight == 1u);
    D_HU_CHECK(report.total_ops == 0u);

    // DTimedStress exposes no getters; reaching a setter proves the type
    timed.set_thread_count(1);

    return true;
}

bool tests_ureach_race_module()
{
    dt::DRaceProbe                probe;
    dt::DAtomicityObserver<int>   observer;
    dt::DLinearizationLog         log;
    dt::DConsistencyCheck         checker;
    dt::DRaceProbeReport         probe_report;
    dt::DAtomicityObserverReport obs_report;
    dt::DLinearizationEvent       event;

    D_HU_CHECK(log.size() == 0u);
    D_HU_CHECK(probe_report.success());
    D_HU_CHECK(obs_report.success());
    D_HU_CHECK(event.thread_id == 0u);
    D_HU_CHECK(checker.check(log).consistent);

    // reaching a setter on each configurable type proves it resolved
    probe.set_runs(1);
    observer.set_observer_count(1);

    return true;
}

bool tests_ureach_invariant_module()
{
    dt::DInvariantMonitor      monitor;
    dt::DMonotonicGuard<int>   mono;
    dt::DBoundedGuard<int>     bounded(0, 0, 10);
    dt::DInvariantReport       report;
    dt::DInvariantViolation    violation;

    D_HU_CHECK(!monitor.running());
    D_HU_CHECK(mono.observations() == 0u);
    D_HU_CHECK(bounded.low() == 0);
    D_HU_CHECK(report.success());
    D_HU_CHECK(violation.detail.empty());

    return true;
}

bool tests_ureach_deadlock_module()
{
    dt::DDeadlockWatchdog     wd;
    dt::DLockOrderTracker     tracker;
    dt::DDeadlockReport       report;
    dt::DDeadlockEvent        event;

    D_HU_CHECK(!wd.armed());
    D_HU_CHECK(tracker.edge_count() == 0u);
    D_HU_CHECK(report.ok());
    D_HU_CHECK(event.thread_id == 0u);

    return true;
}

bool tests_ureach_enums()
{
    // every public enumeration across the subframework resolves
    D_HU_CHECK(dt::DTestThreadState::idle !=
               dt::DTestThreadState::running);

    D_HU_CHECK(dt::DConcurrentRunOutcome::success !=
               dt::DConcurrentRunOutcome::timed_out);

    D_HU_CHECK(dt::DDeadlockEventKind::timeout !=
               dt::DDeadlockEventKind::cycle);

    return true;
}

bool tests_ureach_factories()
{
    // the thread factories ...
    std::atomic<int> hits(0);

    dt::DTestThread t =
        dt::make_test_thread(
            0,
            [&hits](std::size_t)
            {
                hits.fetch_add(1, std::memory_order_acq_rel);
            });
    D_HU_CHECK(t.id() == 0u);

    dt::DTestThread named =
        dt::make_named_test_thread(
            1, std::string("n"), [](std::size_t) {});
    D_HU_CHECK(named.name() == "n");

    // ... and the execution patterns, which must also be callable
    const dt::DConcurrentRunReport rep =
        dt::run_simultaneous(
            2,
            [&hits](std::size_t)
            {
                hits.fetch_add(1, std::memory_order_acq_rel);
            });

    D_HU_CHECK(rep.outcome == dt::DConcurrentRunOutcome::success);
    D_HU_CHECK(hits.load(std::memory_order_acquire) == 2);

    return true;
}

NS_END  // testing
NS_END  // djinterp
