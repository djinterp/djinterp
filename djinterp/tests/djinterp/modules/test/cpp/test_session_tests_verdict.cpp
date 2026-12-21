/*******************************************************************************
* djinterp [test]                                 test_session_tests_verdict.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_session_tests_verdict.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.26
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "test_session_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

//   current_verdict() is private; it is reached through the non-idle
// early-return of run(handler), which returns the verdict computed from the
// session's current counters WITHOUT walking the tree.  Each test below sets
// the counters directly, moves the session out of idle (so run(handler) takes
// the early-return path), and inspects the returned verdict.  A fresh
// default-constructed DTestHandler is supplied to satisfy the signature; its
// walk is never invoked.

/*
tests_session_current_verdict_empty
  Verifies the verdict is empty when nothing has been observed.
  Tests the following:
  - total == 0 -> DSessionVerdict::empty
*/
bool tests_session_current_verdict_empty()
{
    session_type  s;
    DTestHandler  h;

    s.run();   // idle -> running (so the next run(handler) early-returns)

    const DSessionVerdict v = s.run(h);

    return (v == DSessionVerdict::empty);
}

/*
tests_session_current_verdict_failed_on_failed
  Verifies a non-zero failed count yields a failed verdict (first operand of
  the failure guard).
  Tests the following:
  - failed > 0 -> DSessionVerdict::failed
*/
bool tests_session_current_verdict_failed_on_failed()
{
    session_type  s;
    DTestHandler  h;

    s.failed().increment(2);
    s.run();

    const DSessionVerdict v = s.run(h);

    return (v == DSessionVerdict::failed);
}

/*
tests_session_current_verdict_failed_on_error
  Verifies a non-zero error count yields a failed verdict (second operand of
  the failure guard, with failed == 0).
  Tests the following:
  - errors > 0 (and failed == 0) -> DSessionVerdict::failed
*/
bool tests_session_current_verdict_failed_on_error()
{
    session_type  s;
    DTestHandler  h;

    s.errors().increment(1);
    s.run();

    const DSessionVerdict v = s.run(h);

    return (v == DSessionVerdict::failed);
}

/*
tests_session_current_verdict_pending
  Verifies a non-zero pending count (with no failures or errors) yields a
  pending verdict.
  Tests the following:
  - pending > 0, failed == 0, errors == 0 -> DSessionVerdict::pending
*/
bool tests_session_current_verdict_pending()
{
    session_type  s;
    DTestHandler  h;

    s.pending().increment(3);
    s.run();

    const DSessionVerdict v = s.run(h);

    return (v == DSessionVerdict::pending);
}

/*
tests_session_current_verdict_passed
  Verifies the passed verdict when work was observed and nothing failed,
  errored, or remains pending.
  Tests the following:
  - passed > 0, failed == 0, errors == 0, pending == 0 -> passed
*/
bool tests_session_current_verdict_passed()
{
    session_type  s;
    DTestHandler  h;

    s.passed().increment(4);
    s.run();

    const DSessionVerdict v = s.run(h);

    return (v == DSessionVerdict::passed);
}

NS_END  // testing
NS_END  // djinterp
