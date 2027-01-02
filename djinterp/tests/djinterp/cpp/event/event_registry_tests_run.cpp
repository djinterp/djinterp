/*******************************************************************************
* djinterp [event]                                  event_registry_tests_run.cpp
*
*   Section III (run) - the outer fold over a homogeneous trace.  run folds
* dispatch across [first, last), building one payload per element, and returns
* the aggregate (occurrences, handlers_invoked, consumed_count).  Covers the
* empty trace (all zero); a trace with an all-pass handler (occurrences and
* handlers_invoked both equal the trace length, none consumed); a consuming
* handler (every occurrence consumed); a trace with no handlers (occurrences
* counted, nothing invoked); and per-occurrence accumulation of handlers_invoked
* under a mid-word consume (each occurrence contributes only the handlers it
* actually ran before the left zero); and a handler that changes its payload by
* reference (the handlers after it see the change, the trace keeps its values).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_registry_tests_run.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "event_registry_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_run_empty_trace
bool tests_run_empty_trace()
{
    bool ok = true;

    DEventRegistry reg;
    int sink = 0;
    reg.bind<DEvInt>(DSumming{&sink});

    // an empty trace yields a fully-zero aggregate and invokes nothing.
    std::vector<int> trace;
    DRunResult r = reg.run<DEvInt>(trace.begin(), trace.end());

    ok = D_ER_CHECK(r.m_occurrences == 0u) && ok;
    ok = D_ER_CHECK(r.m_handlers_invoked == 0u) && ok;
    ok = D_ER_CHECK(r.m_consumed_count == 0u) && ok;
    ok = D_ER_CHECK(sink == 0) && ok;

    return ok;
}

// tests_run_counts_pass
bool tests_run_counts_pass()
{
    bool ok = true;

    // one all-pass handler over a four-element trace: four occurrences, four
    // invocations, none consumed; each element's payload is delivered.
    DEventRegistry reg;
    int sink = 0;
    reg.bind<DEvInt>(DSumming{&sink});

    int data[] = { 1, 2, 3, 4 };
    DRunResult r = reg.run<DEvInt>(data, data + 4);

    ok = D_ER_CHECK(r.m_occurrences == 4u) && ok;
    ok = D_ER_CHECK(r.m_handlers_invoked == 4u) && ok;
    ok = D_ER_CHECK(r.m_consumed_count == 0u) && ok;
    ok = D_ER_CHECK(sink == 10) && ok;   // 1+2+3+4

    return ok;
}

// tests_run_consumed_count
bool tests_run_consumed_count()
{
    bool ok = true;

    // a consuming handler ends every occurrence in a consume.
    DEventRegistry reg;
    reg.bind<DEvInt>(DUnaryRec{0, 1, DVerdict::consume});

    int data[] = { 1, 2, 3 };
    DRunResult r = reg.run<DEvInt>(data, data + 3);

    ok = D_ER_CHECK(r.m_occurrences == 3u) && ok;
    ok = D_ER_CHECK(r.m_handlers_invoked == 3u) && ok;   // one per occurrence
    ok = D_ER_CHECK(r.m_consumed_count == 3u) && ok;

    return ok;
}

// tests_run_no_handlers
bool tests_run_no_handlers()
{
    bool ok = true;

    // with no handlers registered, occurrences are still counted but nothing
    // is invoked or consumed.
    DEventRegistry reg;

    int data[] = { 1, 2, 3, 4, 5 };
    DRunResult r = reg.run<DEvInt>(data, data + 5);

    ok = D_ER_CHECK(r.m_occurrences == 5u) && ok;
    ok = D_ER_CHECK(r.m_handlers_invoked == 0u) && ok;
    ok = D_ER_CHECK(r.m_consumed_count == 0u) && ok;

    return ok;
}

// tests_run_short_circuit_accumulation
bool tests_run_short_circuit_accumulation()
{
    bool ok = true;

    // first handler passes, second consumes, third would run but is cut off;
    // so each occurrence contributes exactly two invocations and one consume.
    DEventRegistry reg;
    reg.bind<DEvInt>(DUnaryRec{0, 1, DVerdict::pass});
    reg.bind<DEvInt>(DUnaryRec{0, 2, DVerdict::consume});
    reg.bind<DEvInt>(DUnaryRec{0, 3, DVerdict::pass});

    int data[] = { 10, 20, 30 };
    DRunResult r = reg.run<DEvInt>(data, data + 3);

    ok = D_ER_CHECK(r.m_occurrences == 3u) && ok;
    ok = D_ER_CHECK(r.m_handlers_invoked == 6u) && ok;   // 2 per occurrence * 3
    ok = D_ER_CHECK(r.m_consumed_count == 3u) && ok;

    return ok;
}

// tests_run_payload_by_reference
bool tests_run_payload_by_reference()
{
    bool ok = true;

    // the first handler doubles the payload, the second sums what it is given:
    // the change reaches it within the occurrence, and not the trace, whose
    // element was copied.
    DEventRegistry reg;
    int sink = 0;
    reg.bind<DEvInt>([](int& _value) { _value *= 2; });
    reg.bind<DEvInt>(DSumming{&sink});

    int data[] = { 1, 2, 3 };
    DRunResult r = reg.run<DEvInt>(data, data + 3);

    ok = D_ER_CHECK(r.m_handlers_invoked == 6u) && ok;
    ok = D_ER_CHECK(sink == 12) && ok;   // 2+4+6
    ok = D_ER_CHECK((data[0] == 1) && (data[1] == 2) && (data[2] == 3)) && ok;

    // so it does for an occurrence dispatched alone, and the caller's value
    // stays as it was.
    int given = 5;
    sink = 0;
    reg.dispatch<DEvInt>(given);

    ok = D_ER_CHECK(sink == 10) && ok;
    ok = D_ER_CHECK(given == 5) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
