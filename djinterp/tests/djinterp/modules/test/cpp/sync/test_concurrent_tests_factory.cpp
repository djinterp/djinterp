/*******************************************************************************
* djinterp [test.sync]                         test_concurrent_tests_factory.cpp
*
*   Section TU: make_concurrent_runner.
*
*   The whole body is gated on D_HC_FACTORY_RETURNABLE, which defaults to 0
* because DConcurrentRunner currently deletes its copy constructor and does
* not declare a move constructor - so `return runner;` inside
* make_concurrent_runner() selects a deleted constructor and the template is
* ill-formed on instantiation.  See the suite header banner for the one-line
* fix; with it applied, build this TU with -DD_HC_FACTORY_RETURNABLE=1 (the
* matching declarations and spec rows are gated on the same macro).
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_concurrent_tests_factory.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "test_concurrent_tests.hpp"  // corresponding header

#if D_HC_FACTORY_RETURNABLE

// std
#include <atomic>  // std::memory_order_acquire


NS_DJINTERP
NS_TESTING

bool tests_cfactory_make_concurrent_runner()
{
    DHcCounter sink;

    dt::DConcurrentRunner runner =
        dt::make_concurrent_runner(3, hc_bump(sink));

    D_HC_CHECK(runner.thread_count() == 3u);
    D_HC_CHECK(sink.calls.load(std::memory_order_acquire) == 0);  // not run yet

    return true;
}

bool tests_cfactory_make_and_run()
{
    DHcCounter sink;

    dt::DConcurrentRunner runner =
        dt::make_concurrent_runner(4, hc_bump(sink));

    const dt::DConcurrentRunReport rep = runner.run();

    D_HC_CHECK(rep.outcome == dt::DConcurrentRunOutcome::success);
    D_HC_CHECK(rep.thread_count == 4u);
    D_HC_CHECK(sink.calls.load(std::memory_order_acquire) == 4);

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_HC_FACTORY_RETURNABLE
