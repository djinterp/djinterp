/*******************************************************************************
* djinterp [test.sync]                                       test_sync_tests.hpp
*
*   DTest suite header for inc/djinterp/modules/test/cpp/sync/test_sync.hpp -
* the test coordination primitives (latch, barrier, gate, rendezvous,
* simultaneous start).
*
*   Two-faced per the DTest authoring guide (DTEST_SPEC_MODE).  Blocks map one
* to one onto section TUs:
*     latch         - DTestLatch (one-shot countdown)
*     barrier       - DTestBarrier (reusable N-way, optional completion)
*     gate          - DTestGate (manual open/close)
*     rendezvous    - DTestRendezvous<T> (two-thread payload exchange)
*     simultaneous  - DSimultaneousStart ("all go on my mark")
*     parity        - the five beside c/sync's dcoord.h, which they run on
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_sync_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_TEST_SYNC_TESTS_
#define DJINTERP_TESTS_TEST_SYNC_TESTS_ 1

// std
#include <atomic>  // unused here
#include <chrono>  // std::chrono::milliseconds
#include <cstdio>  // std::printf
#include <string>  // unused here
#include <thread>  // unused here
#include <vector>  // unused here
// djinterp
// - (part 1) mode-gated includes ------------------------------------------
#include <djinterp/cpp/djinterp.hpp>  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/sync/test_sync.hpp"  // the header under test (normal)
#endif
#ifdef DTEST_SPEC_MODE
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec +
                                                        // run_module (spec)
#endif

NS_DJINTERP
NS_TESTING

namespace dt = ::djinterp::test;

// D_HY_CHECK - unique two-letter suffix (sYnc).  Variadic routed helper.
// hy_failures
//   the failed checks of the test running now, counted from any thread: a
// check is a statement that goes on past its failure, so the count is what
// fails the test (hy_run).
inline
std::atomic<int>& hy_failures()
{
    static std::atomic<int> count(0);

    return count;
}

inline
bool hy_check(
    bool        _cond,
    const char* _expr,
    const char* _file,
    int         _line
)
{
    if (!_cond)
    {
        std::printf("    [FAIL] %s:%d: %s\n", _file, _line, _expr);

        (void)hy_failures().fetch_add(1, std::memory_order_relaxed);
    }

    return _cond;
}

// hy_run
//   runs a test as its spec row names it: it fails when the test returns
// `false` or any of its checks failed, on its thread or on another.
template<bool (*Test)()>
bool hy_run()
{
    hy_failures().store(0, std::memory_order_relaxed);

    const bool returned = Test();

    return ( (returned) &&
             (hy_failures().load(std::memory_order_relaxed) == 0) );
}

#define D_HY_CHECK(...)                                                        \
    ::djinterp::testing::hy_check(                                            \
        (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only

// hy_short / hy_settle
//   fixtures: canonical short timeout for negative (timeout) waits and a
// generous budget for positive coordination.  Kept small so the suite runs
// fast while remaining robust on a loaded machine.
inline std::chrono::milliseconds hy_short()  {
    return std::chrono::milliseconds(20); }
inline std::chrono::seconds      hy_settle() { return std::chrono::seconds(2); }

#endif  // !DTEST_SPEC_MODE  (fixtures)

// - (part 2) declarations - visible in BOTH modes -------------------------

// I.   TEST LATCH                      (test_sync_tests_latch.cpp)
bool tests_latch_construct();

bool tests_latch_count_down_single();

bool tests_latch_count_down_amount();

bool tests_latch_reaches_zero_opens();

bool tests_latch_count_down_clamped();

bool tests_latch_wait_returns_when_open();

bool tests_latch_wait_for_timeout();

bool tests_latch_wait_for_success();

bool tests_latch_arrival_count_tracks();

bool tests_latch_arrive_and_wait_single();

bool tests_latch_is_open_alias();

bool tests_latch_blocks_until_zero_mt();

bool tests_latch_arrive_and_wait_mt();

// II.  TEST BARRIER                    (test_sync_tests_barrier.cpp)
bool tests_barrier_construct();

bool tests_barrier_single_way_advances();

bool tests_barrier_reusable();

bool tests_barrier_completion_runs();

bool tests_barrier_arrive_returns_phase();

bool tests_barrier_nway_mt();

bool tests_barrier_completion_once_per_phase_mt();

bool tests_barrier_arrive_and_drop_mt();

// III. TEST GATE                       (test_sync_tests_gate.cpp)
bool tests_gate_starts_closed();

bool tests_gate_open_close();

bool tests_gate_wait_when_open();

bool tests_gate_wait_for_timeout();

bool tests_gate_wait_for_success();

bool tests_gate_pass_count_accumulates();

bool tests_gate_wait_for_no_increment_on_timeout();

bool tests_gate_reclose();

bool tests_gate_blocks_until_open_mt();

// IV.  TEST RENDEZVOUS                 (test_sync_tests_rendezvous.cpp)
bool tests_rendezvous_try_receive_empty();

bool tests_rendezvous_try_receive_null_empty();

bool tests_rendezvous_send_receive_mt();

bool tests_rendezvous_receive_first_mt();

bool tests_rendezvous_try_receive_after_send_mt();

bool tests_rendezvous_payload_string_mt();

bool tests_rendezvous_multiple_exchanges_mt();

// V.   SIMULTANEOUS START              (test_sync_tests_simultaneous.cpp)
bool tests_simultaneous_construct();

bool tests_simultaneous_ready_increments();

bool tests_simultaneous_wait_until_ready_immediate();

bool tests_simultaneous_wait_until_ready_for_timeout();

bool tests_simultaneous_signal_sets_fired();

bool tests_simultaneous_go_after_signal();

bool tests_simultaneous_ready_and_go_after_signal();

bool tests_simultaneous_full_cycle_mt();

bool tests_simultaneous_wait_then_signal_mt();

// VI.  PARITY WITH THE C FACE          (test_sync_tests_parity.cpp)
bool tests_sync_parity_latch();
bool tests_sync_parity_gate();
bool tests_sync_parity_barrier();
bool tests_sync_parity_rendezvous();
bool tests_sync_parity_start();
bool tests_sync_parity_wait_bounds();

// - (part 3) the spec provider - spec mode only ---------------------------
#ifdef DTEST_SPEC_MODE
inline
dt::DModuleSpec sync_spec()
{
    return dt::DModuleSpec{
        "test_sync",
        "Test-coordination primitives: one-shot latch, reusable N-way barrier "
        "with optional completion, manual gate, two-thread rendezvous, and a "
        "simultaneous-start helper.",
        {
            dt::DBlockSpec{
                "latch",
                "DTestLatch countdown, arrival accounting, clamping, and "
                "waited release.",
                {
                    { "tests_latch_construct",
                      "a fresh latch reports its initial count and is closed.",
                      &hy_run<&tests_latch_construct> },
                    { "tests_latch_count_down_single",
                      "count_down() reduces remaining by one and records an "
                      "arrival.",
                      &hy_run<&tests_latch_count_down_single> },
                    { "tests_latch_count_down_amount",
                      "count_down(n) reduces remaining by n.",
                      &hy_run<&tests_latch_count_down_amount> },
                    { "tests_latch_reaches_zero_opens",
                      "reaching zero opens the latch (try_wait/is_open true).",
                      &hy_run<&tests_latch_reaches_zero_opens> },
                    { "tests_latch_count_down_clamped",
                      "count_down past the remaining count is clamped, not "
                      "wrapped.",
                      &hy_run<&tests_latch_count_down_clamped> },
                    { "tests_latch_wait_returns_when_open",
                      "wait() returns immediately on an already-open latch.",
                      &hy_run<&tests_latch_wait_returns_when_open> },
                    { "tests_latch_wait_for_timeout",
                      "wait_for returns false when the latch stays closed.",
                      &hy_run<&tests_latch_wait_for_timeout> },
                    { "tests_latch_wait_for_success",
                      "wait_for returns true once the latch is open.",
                      &hy_run<&tests_latch_wait_for_success> },
                    { "tests_latch_arrival_count_tracks",
                      "arrival_count accumulates across count_down calls.",
                      &hy_run<&tests_latch_arrival_count_tracks> },
                    { "tests_latch_arrive_and_wait_single",
                      "arrive_and_wait on a 1-count latch opens it and does "
                      "not block.",
                      &hy_run<&tests_latch_arrive_and_wait_single> },
                    { "tests_latch_is_open_alias",
                      "is_open mirrors try_wait.",
                      &hy_run<&tests_latch_is_open_alias> },
                    { "tests_latch_blocks_until_zero_mt",
                      "a waiter blocks until another thread counts the latch "
                      "to zero.",
                      &hy_run<&tests_latch_blocks_until_zero_mt> },
                    { "tests_latch_arrive_and_wait_mt",
                      "N threads arrive_and_wait on an N-count latch and all "
                      "proceed.",
                      &hy_run<&tests_latch_arrive_and_wait_mt> },
                }
            },
            dt::DBlockSpec{
                "barrier",
                "DTestBarrier phase advance, reuse, completion callable, and "
                "arrive_and_drop.",
                {
                    { "tests_barrier_construct",
                      "a fresh barrier reports its expected count, zero "
                      "arrived, phase 0.",
                      &hy_run<&tests_barrier_construct> },
                    { "tests_barrier_single_way_advances",
                      "a 1-way barrier releases immediately and advances the "
                      "phase.",
                      &hy_run<&tests_barrier_single_way_advances> },
                    { "tests_barrier_reusable",
                      "the barrier is reusable across phases.",
                      &hy_run<&tests_barrier_reusable> },
                    { "tests_barrier_completion_runs",
                      "the completion callable runs when the barrier trips.",
                      &hy_run<&tests_barrier_completion_runs> },
                    { "tests_barrier_arrive_returns_phase",
                      "arrive_and_wait returns the phase the "
                      "caller arrived in.",
                      &hy_run<&tests_barrier_arrive_returns_phase> },
                    { "tests_barrier_nway_mt",
                      "N threads meet at an N-way barrier and the phase "
                      "advances once.",
                      &hy_run<&tests_barrier_nway_mt> },
                    { "tests_barrier_completion_once_per_phase_mt",
                      "the completion runs exactly once per tripped phase.",
                      &hy_run<&tests_barrier_completion_once_per_phase_mt> },
                    { "tests_barrier_arrive_and_drop_mt",
                      "arrive_and_drop releases the round and lowers the "
                      "expected count.",
                      &hy_run<&tests_barrier_arrive_and_drop_mt> },
                }
            },
            dt::DBlockSpec{
                "gate",
                "DTestGate open/close state, waited passage, and pass "
                "accounting.",
                {
                    { "tests_gate_starts_closed",
                      "a fresh gate is closed with pass_count 0.",
                      &hy_run<&tests_gate_starts_closed> },
                    { "tests_gate_open_close",
                      "open and close toggle is_open.",
                      &hy_run<&tests_gate_open_close> },
                    { "tests_gate_wait_when_open",
                      "wait() passes an open gate and bumps pass_count.",
                      &hy_run<&tests_gate_wait_when_open> },
                    { "tests_gate_wait_for_timeout",
                      "wait_for returns false on a closed gate.",
                      &hy_run<&tests_gate_wait_for_timeout> },
                    { "tests_gate_wait_for_success",
                      "wait_for returns true on an open gate.",
                      &hy_run<&tests_gate_wait_for_success> },
                    { "tests_gate_pass_count_accumulates",
                      "each passage increments pass_count.",
                      &hy_run<&tests_gate_pass_count_accumulates> },
                    { "tests_gate_wait_for_no_increment_on_timeout",
                      "a timed-out wait_for does not increment pass_count.",
                      &hy_run<&tests_gate_wait_for_no_increment_on_timeout> },
                    { "tests_gate_reclose",
                      "a re-closed gate blocks passage again.",
                      &hy_run<&tests_gate_reclose> },
                    { "tests_gate_blocks_until_open_mt",
                      "a waiter blocks on a closed gate until it is opened.",
                      &hy_run<&tests_gate_blocks_until_open_mt> },
                }
            },
            dt::DBlockSpec{
                "rendezvous",
                "test_rendezvous<T> hand-off: try_receive, blocking send/"
                "receive, and repeated exchange.",
                {
                    { "tests_rendezvous_try_receive_empty",
                      "try_receive on an empty rendezvous returns false and "
                      "leaves the out slot untouched.",
                      &hy_run<&tests_rendezvous_try_receive_empty> },
                    { "tests_rendezvous_try_receive_null_empty",
                      "try_receive tolerates a null out pointer when empty.",
                      &hy_run<&tests_rendezvous_try_receive_null_empty> },
                    { "tests_rendezvous_send_receive_mt",
                      "a sent value is delivered to a receiver on another "
                      "thread.",
                      &hy_run<&tests_rendezvous_send_receive_mt> },
                    { "tests_rendezvous_receive_first_mt",
                      "a receiver that arrives first blocks until a value is "
                      "sent.",
                      &hy_run<&tests_rendezvous_receive_first_mt> },
                    { "tests_rendezvous_try_receive_after_send_mt",
                      "try_receive observes a pending sent value.",
                      &hy_run<&tests_rendezvous_try_receive_after_send_mt> },
                    { "tests_rendezvous_payload_string_mt",
                      "a non-trivial payload transfers by value across the "
                      "rendezvous.",
                      &hy_run<&tests_rendezvous_payload_string_mt> },
                    { "tests_rendezvous_multiple_exchanges_mt",
                      "successive sends are consumed in order by successive "
                      "receives.",
                      &hy_run<&tests_rendezvous_multiple_exchanges_mt> },
                }
            },
            dt::DBlockSpec{
                "simultaneous",
                "simultaneous_start ready accounting, the go signal, and the "
                "coordinated release.",
                {
                    { "tests_simultaneous_construct",
                      "a fresh helper reports its expected count, zero ready, "
                      "not fired.",
                      &hy_run<&tests_simultaneous_construct> },
                    { "tests_simultaneous_ready_increments",
                      "ready() increments the ready count.",
                      &hy_run<&tests_simultaneous_ready_increments> },
                    { "tests_simultaneous_wait_until_ready_immediate",
                      "wait_until_ready returns once enough threads are ready.",
                      &hy_run<&tests_simultaneous_wait_until_ready_immediate> },
                    { "tests_simultaneous_wait_until_ready_for_timeout",
                      "wait_until_ready_for returns false before the quorum is "
                      "reached.",
                      &hy_run<
                          &tests_simultaneous_wait_until_ready_for_timeout> },
                    { "tests_simultaneous_signal_sets_fired",
                      "signal sets the fired flag.",
                      &hy_run<&tests_simultaneous_signal_sets_fired> },
                    { "tests_simultaneous_go_after_signal",
                      "go returns immediately once signalled.",
                      &hy_run<&tests_simultaneous_go_after_signal> },
                    { "tests_simultaneous_ready_and_go_after_signal",
                      "ready_and_go records readiness and returns when already "
                      "signalled.",
                      &hy_run<&tests_simultaneous_ready_and_go_after_signal> },
                    { "tests_simultaneous_full_cycle_mt",
                      "N workers wait at go until the coordinator signals, "
                      "then all proceed.",
                      &hy_run<&tests_simultaneous_full_cycle_mt> },
                    { "tests_simultaneous_wait_then_signal_mt",
                      "wait_then_signal blocks for the quorum before releasing "
                      "the workers.",
                      &hy_run<&tests_simultaneous_wait_then_signal_mt> },
                }
            },
            dt::DBlockSpec{
                "parity",
                "The five primitives beside c/sync's meeting points "
                "(dcoord.h), driven by one random script.",
                {
                    { "tests_sync_parity_latch",
                      "a latch's counts, clamping and opening agree with "
                      "dj_latch's.",
                      &hy_run<&tests_sync_parity_latch> },
                    { "tests_sync_parity_gate",
                      "a gate's state and passes agree with dj_gate's.",
                      &hy_run<&tests_sync_parity_gate> },
                    { "tests_sync_parity_barrier",
                      "a barrier's phases and completions agree with "
                      "dj_barrier's, on threads.",
                      &hy_run<&tests_sync_parity_barrier> },
                    { "tests_sync_parity_rendezvous",
                      "a rendezvous hands the same values in order as "
                      "dj_rendezvous.",
                      &hy_run<&tests_sync_parity_rendezvous> },
                    { "tests_sync_parity_start",
                      "a start's ready count and signal agree with "
                      "dj_start_line's.",
                      &hy_run<&tests_sync_parity_start> },
                    { "tests_sync_parity_wait_bounds",
                      "timeouts of none, below none, and past a deadline's "
                      "reach.",
                      &hy_run<&tests_sync_parity_wait_bounds> },
                }
            },
        }
    };
}
#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_TEST_SYNC_TESTS_
