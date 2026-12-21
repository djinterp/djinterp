/*******************************************************************************
* djinterp [test.sync]                            test_invariant_tests_scope.cpp
*
*   Section TU: DInvariantScope - RAII monitoring around a block.  The ctor
* starts the monitor and the dtor stops it, so the report taken after the
* scope closes covers the whole guarded region.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_invariant_tests_scope.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <atomic>  // std::memory_order_release
#include <chrono>  // std::chrono::milliseconds
// djinterp
#include "test_invariant_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

bool tests_iscope_reports_on_exit()
{
    DHiFlag flag;
    dt::DInvariantReport captured;

    {
        dt::DInvariantScope scope(hi_predicate(flag));

        hi_settle();

        // the report is readable while the scope is open
        captured = scope.report();
    }

    D_HI_CHECK(captured.checks_performed > 0u);
    D_HI_CHECK(captured.violation_count == 0u);
    D_HI_CHECK(captured.success());

    return true;
}

bool tests_iscope_interval_construct()
{
    DHiFlag flag;

    dt::DInvariantScope scope(
        hi_predicate(flag),
        std::chrono::milliseconds(1));

    // the cadence-taking ctor starts the monitor too
    D_HI_CHECK(scope.monitor().running());

    hi_settle();

    D_HI_CHECK(scope.report().checks_performed > 0u);

    return true;
}

bool tests_iscope_monitor_access()
{
    DHiFlag flag;
    dt::DInvariantScope scope(hi_predicate(flag));

    // monitor() hands back the live, running monitor
    dt::DInvariantMonitor& mon = scope.monitor();

    D_HI_CHECK(mon.running());
    D_HI_CHECK(mon.success());

    return true;
}

bool tests_iscope_check_now_through_monitor()
{
    DHiFlag flag;
    flag.ok.store(false, std::memory_order_release);

    dt::DInvariantScope scope(hi_predicate(flag));

    // a synchronous check placed through the scope is recorded like any other
    D_HI_CHECK(!scope.monitor().check_now());
    D_HI_CHECK(scope.report().violation_count > 0u);

    return true;
}

bool tests_iscope_detects_violation()
{
    DHiFlag flag;
    dt::DInvariantReport captured;

    {
        dt::DInvariantScope scope(
            hi_predicate(flag),
            std::chrono::milliseconds(1));

        // break the invariant and leave it broken, so the polling monitor
        // cannot miss it before the scope closes
        flag.ok.store(false, std::memory_order_release);
        hi_settle();

        captured = scope.report();
    }

    D_HI_CHECK(captured.violation_count > 0u);
    D_HI_CHECK(!captured.violations.empty());
    D_HI_CHECK(!captured.success());

    return true;
}

NS_END  // testing
NS_END  // djinterp
