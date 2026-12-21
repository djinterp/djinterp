/*******************************************************************************
* djinterp [test.sync]                          test_invariant_tests_monitor.cpp
*
*   Section TU: DInvariantMonitor - synchronous checking, violation recording,
* and the background polling lifecycle.
*
*   check_now() is synchronous and therefore exact, so the recording contract
* is pinned there.  Background polling runs on a cadence, so the background
* tests assert only "at least one check happened" / "the violation was seen",
* never an exact poll count.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_invariant_tests_monitor.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <atomic>     // std::memory_order_release
#include <chrono>     // std::chrono::milliseconds
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
#include <thread>     // unused here
// djinterp
#include "test_invariant_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

bool tests_imonitor_default_construct()
{
    dt::DInvariantMonitor mon;

    D_HI_CHECK(!mon.running());
    D_HI_CHECK(mon.violation_count() == 0u);
    D_HI_CHECK(mon.success());

    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.checks_performed == 0u);
    D_HI_CHECK(rep.violations.empty());

    return true;
}

bool tests_imonitor_predicate_construct()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon(hi_predicate(flag));

    D_HI_CHECK(!mon.running());       // constructing does not start it

    // but the predicate is already bound and usable
    D_HI_CHECK(mon.check_now());
    D_HI_CHECK(mon.report().checks_performed == 1u);

    return true;
}

bool tests_imonitor_check_now_without_predicate()
{
    dt::DInvariantMonitor mon;   // no predicate

    // with nothing to check, the monitor reports success and records nothing
    D_HI_CHECK(mon.check_now());
    D_HI_CHECK(mon.report().checks_performed == 0u);
    D_HI_CHECK(mon.violation_count() == 0u);

    return true;
}

bool tests_imonitor_check_now_true()
{
    DHiFlag flag;                    // starts holding
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    D_HI_CHECK(mon.check_now());

    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.checks_performed == 1u);
    D_HI_CHECK(rep.violation_count == 0u);
    D_HI_CHECK(rep.violations.empty());
    D_HI_CHECK(mon.success());

    return true;
}

bool tests_imonitor_check_now_false()
{
    DHiFlag flag;
    flag.ok.store(false, std::memory_order_release);

    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    D_HI_CHECK(!mon.check_now());

    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.checks_performed == 1u);
    D_HI_CHECK(rep.violation_count == 1u);
    D_HI_CHECK(rep.violations.size() == 1u);
    D_HI_CHECK(!mon.success());

    return true;
}

bool tests_imonitor_check_now_accumulates()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    mon.check_now();                                     // ok
    mon.check_now();                                     // ok

    flag.ok.store(false, std::memory_order_release);
    mon.check_now();                                     // violation
    mon.check_now();                                     // violation

    flag.ok.store(true, std::memory_order_release);
    mon.check_now();                                     // ok again

    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.checks_performed == 5u);
    D_HI_CHECK(rep.violation_count == 2u);
    D_HI_CHECK(rep.violations.size() == 2u);

    return true;
}

bool tests_imonitor_check_now_throwing_predicate()
{
    dt::DInvariantMonitor mon;
    mon.set_predicate(
        dt::DInvariantMonitor::predicate_fn(
            []() -> bool
            {
                throw std::runtime_error("predicate threw");
            }));

    // the throw is swallowed and treated as a failed invariant
    D_HI_CHECK(!mon.check_now());

    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.checks_performed == 1u);
    D_HI_CHECK(rep.violation_count == 1u);

    return true;
}

bool tests_imonitor_detail_provider()
{
    DHiFlag flag;
    flag.ok.store(false, std::memory_order_release);

    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));
    mon.set_detail_provider(
        dt::DInvariantMonitor::detail_fn(
            []()
            {
                return std::string("count=-1");
            }));

    mon.check_now();

    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.violations.size() == 1u);
    D_HI_CHECK(rep.violations[0].detail == "count=-1");

    return true;
}

bool tests_imonitor_detail_provider_throws()
{
    DHiFlag flag;
    flag.ok.store(false, std::memory_order_release);

    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));
    mon.set_detail_provider(
        dt::DInvariantMonitor::detail_fn(
            []() -> std::string
            {
                throw std::runtime_error("detail threw");
            }));

    mon.check_now();

    // the violation is still recorded; only the detail string is lost
    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.violation_count == 1u);
    D_HI_CHECK(rep.violations.size() == 1u);
    D_HI_CHECK(rep.violations[0].detail.empty());

    return true;
}

bool tests_imonitor_max_violations_recorded()
{
    DHiFlag flag;
    flag.ok.store(false, std::memory_order_release);

    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));
    mon.set_max_violations_recorded(3);

    for (int i = 0; i < 10; ++i)
    {
        mon.check_now();
    }

    const dt::DInvariantReport rep = mon.report();

    // the cap bounds STORAGE, not the tally
    D_HI_CHECK(rep.checks_performed == 10u);
    D_HI_CHECK(rep.violation_count == 10u);
    D_HI_CHECK(rep.violations.size() == 3u);

    return true;
}

bool tests_imonitor_long_detail()
{
    // a detail past the C's room comes back whole
    DHiFlag               flag;
    const std::string     whole(300, 'd');
    dt::DInvariantMonitor mon;

    flag.ok.store(false, std::memory_order_release);
    mon.set_predicate(hi_predicate(flag));
    mon.set_detail_provider(
        dt::DInvariantMonitor::detail_fn(
            [&whole]() -> std::string { return whole; }));

    D_HI_CHECK(!mon.check_now());

    const dt::DInvariantReport rep = mon.report();

    D_HI_CHECK(rep.violations.size() == 1u);
    D_HI_CHECK( (rep.violations.size() == 1u) &&
                (rep.violations[0].detail == whole) );

    return true;
}

bool tests_imonitor_detail_only_when_kept()
{
    // the provider is asked only for a violation recorded in full
    DHiFlag               flag;
    int                   asked = 0;
    dt::DInvariantMonitor mon;

    flag.ok.store(false, std::memory_order_release);
    mon.set_predicate(hi_predicate(flag));
    mon.set_max_violations_recorded(2);
    mon.set_detail_provider(
        dt::DInvariantMonitor::detail_fn(
            [&asked]() -> std::string
            {
                ++asked;

                return std::string("n=") + std::to_string(asked);
            }));

    for (int i = 0; i < 6; ++i)
    {
        (void)mon.check_now();
    }

    const dt::DInvariantReport rep = mon.report();

    D_HI_CHECK(asked == 2);
    D_HI_CHECK(rep.violation_count == 6u);
    D_HI_CHECK(rep.violations.size() == 2u);
    D_HI_CHECK( (rep.violations.size() == 2u) &&
                (rep.violations[1].detail == "n=2") );

    return true;
}

bool tests_imonitor_start_stop_running()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    D_HI_CHECK(!mon.running());

    mon.start();
    D_HI_CHECK(mon.running());

    mon.stop();
    D_HI_CHECK(!mon.running());

    return true;
}

bool tests_imonitor_start_without_predicate()
{
    dt::DInvariantMonitor mon;   // no predicate

    mon.start();

    D_HI_CHECK(!mon.running());   // nothing to poll: start is a no-op

    return true;
}

bool tests_imonitor_start_twice()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    mon.start();
    D_HI_CHECK(mon.running());

    mon.start();                  // already running: no second thread
    D_HI_CHECK(mon.running());

    mon.stop();
    D_HI_CHECK(!mon.running());

    return true;
}

bool tests_imonitor_stop_idempotent()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    mon.stop();                   // never started: safe no-op
    D_HI_CHECK(!mon.running());

    mon.start();
    mon.stop();
    mon.stop();                   // already stopped: safe no-op
    D_HI_CHECK(!mon.running());

    return true;
}

bool tests_imonitor_start_resets_report()
{
    DHiFlag flag;
    flag.ok.store(false, std::memory_order_release);

    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    mon.check_now();
    mon.check_now();
    D_HI_CHECK(mon.report().violation_count == 2u);

    // the predicate holds again before the monitored run begins
    flag.ok.store(true, std::memory_order_release);

    mon.start();
    mon.stop();

    // start() clears whatever was accumulated beforehand
    D_HI_CHECK(mon.report().violation_count == 0u);
    D_HI_CHECK(mon.success());

    return true;
}

bool tests_imonitor_background_polls()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));
    mon.set_poll_interval(std::chrono::milliseconds(1));

    mon.start();
    hi_settle();
    mon.stop();

    // the cadence is not exact, so only "it polled at all" is asserted
    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.checks_performed > 0u);
    D_HI_CHECK(rep.violation_count == 0u);
    D_HI_CHECK(mon.success());

    return true;
}

bool tests_imonitor_background_detects_violation()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));
    mon.set_poll_interval(std::chrono::milliseconds(1));

    mon.start();

    // break the invariant and leave it broken for the rest of the window, so
    // the monitor cannot miss it
    flag.ok.store(false, std::memory_order_release);
    hi_settle();

    mon.stop();

    const dt::DInvariantReport rep = mon.report();
    D_HI_CHECK(rep.violation_count > 0u);
    D_HI_CHECK(!rep.violations.empty());
    D_HI_CHECK(!mon.success());

    return true;
}

bool tests_imonitor_success_and_violation_count()
{
    DHiFlag flag;
    dt::DInvariantMonitor mon;
    mon.set_predicate(hi_predicate(flag));

    D_HI_CHECK(mon.success());
    D_HI_CHECK(mon.violation_count() == mon.report().violation_count);

    flag.ok.store(false, std::memory_order_release);
    mon.check_now();

    D_HI_CHECK(!mon.success());
    D_HI_CHECK(mon.violation_count() == 1u);
    D_HI_CHECK(mon.violation_count() == mon.report().violation_count);

    return true;
}

NS_END  // testing
NS_END  // djinterp
