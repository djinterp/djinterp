/*******************************************************************************
* djinterp [event]                              event_registry_tests_results.cpp
*
*   Section I - DISPATCH AND RUN RESULTS.  Covers the two result aggregates:
* DDispatchResult (the enriched (invoked, outcome) pair, with consumed() true
* exactly when the outcome is DVerdict::consume) and DRunResult (the trace
* aggregate of occurrences / handlers_invoked / consumed_count - a plain data
* holder whose fields are independently stored).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_registry_tests_results.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "event_registry_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_dispatch_result_fields_and_consumed
bool tests_dispatch_result_fields_and_consumed()
{
    bool ok = true;

    // fields are independently stored.
    DDispatchResult r;
    r.m_invoked = 4;
    r.m_outcome = DVerdict::consume;
    ok = D_ER_CHECK(r.m_invoked == 4u) && ok;

    // consumed() is true exactly for DVerdict::consume.
    ok = D_ER_CHECK(r.consumed()) && ok;

    r.m_outcome = DVerdict::pass;
    ok = D_ER_CHECK(!r.consumed()) && ok;

    return ok;
}

// tests_run_result_aggregate
bool tests_run_result_aggregate()
{
    bool ok = true;

    // the run aggregate is a plain triple; each field reads back what was
    // written.
    DRunResult a;
    a.m_occurrences      = 10;
    a.m_handlers_invoked = 27;
    a.m_consumed_count   = 3;

    ok = D_ER_CHECK(a.m_occurrences == 10u) && ok;
    ok = D_ER_CHECK(a.m_handlers_invoked == 27u) && ok;
    ok = D_ER_CHECK(a.m_consumed_count == 3u) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
