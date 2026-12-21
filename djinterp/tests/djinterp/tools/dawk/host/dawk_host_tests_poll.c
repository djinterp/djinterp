/*******************************************************************************
* djinterp [tools]                                        dawk_host_tests_poll.c
*
* The dawk host suite's poll: how often a run asks whether to go on, and what
* a run told to stop does.
*
*
* requires:  C17
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_poll.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header


// dj_tests_dawk_poll_state
//   struct: what a poll was asked, and from which question on it says stop.
struct dj_tests_dawk_poll_state
{
    unsigned asked;
    unsigned stop_from;  // the first question answered "stop", from 1; 0
                         // for none
};

/**
 * @brief The poll: counts the questions, and says stop from the one a test
 *        names.
 *
 * @param[in,out] _user  the poll's state.
 * @return true to stop; false to go on.
 */
static
bool
d_tests_dawk_poll(
    void* _user
)
{
    struct dj_tests_dawk_poll_state* const state =
        (struct dj_tests_dawk_poll_state*)_user;

    state->asked++;

    return ( (state->stop_from == 0u) ||
             (state->asked < state->stop_from) );
}

/*
d_tests_dawk_poll_every
  A run asks every D_AWK_POLL_EVERY statements, and goes on when told to.
  Tests the following:
  - a run of fewer statements than that is never asked
  - a long run is asked, more than once, and finishes as it would unasked
*/
bool
d_tests_dawk_poll_every(void)
{
    struct dj_tests_dawk_run        run   = {0};
    struct dj_tests_dawk_poll_state state = { 0u, 0u };

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { for (i = 0; i < 100; i++) "
                                     "n++; print n }"));
    D_TEST_REQUIRE(d_awk_interp_set_poll(run.interp,
                                         d_tests_dawk_poll,
                                         &state));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "100\n"));
    D_TEST_EXPECT(state.asked == 0u);
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { for (i = 0; i < 20000; i++) "
                                     "n++; print n }"));
    D_TEST_REQUIRE(d_awk_interp_set_poll(run.interp,
                                         d_tests_dawk_poll,
                                         &state));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "20000\n"));
    D_TEST_EXPECT(state.asked >= 2u);
    D_TEST_EXPECT(state.asked <= (40000u / D_AWK_POLL_EVERY) + 2u);
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_poll_stops
  A run told to stop.
  Tests the following:
  - a loop that never ends stops at the question that says so, and is asked
    no more
  - the run's status is 2 and its error says it was stopped
  - END does not run, and what was printed before the stop stays printed
  - an empty body is a statement too: `while (1) ;` stops
*/
bool
d_tests_dawk_poll_stops(void)
{
    struct dj_tests_dawk_run        run   = {0};
    struct dj_tests_dawk_poll_state state = { 0u, 3u };

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print \"start\"; "
                                     "while (1) n++ } "
                                     "END { print \"end\" }"));
    D_TEST_REQUIRE(d_awk_interp_set_poll(run.interp,
                                         d_tests_dawk_poll,
                                         &state));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 2);
    D_TEST_EXPECT(state.asked == 3u);
    D_TEST_EXPECT(d_tests_dawk_error_has(&run,
                                         "stopped"));
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "start\n"));
    d_tests_dawk_close(&run);

    state.asked     = 0u;
    state.stop_from = 1u;

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { while (1) ; }"));
    D_TEST_REQUIRE(d_awk_interp_set_poll(run.interp,
                                         d_tests_dawk_poll,
                                         &state));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 2);
    D_TEST_EXPECT(state.asked == 1u);
    D_TEST_EXPECT(d_tests_dawk_error_has(&run,
                                         "stopped"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_poll_records
  A run over its input is asked as it goes, and stops between records.
  Tests the following:
  - an action run for each record counts toward the question
  - told to stop, the run reads no further record, and END does not run
*/
bool
d_tests_dawk_poll_records(void)
{
    static char                     input[(D_AWK_POLL_EVERY * 4u) + 1u];
    struct dj_tests_dawk_run        run   = {0};
    struct dj_tests_dawk_poll_state state = { 0u, 1u };

    // as many one-character lines as four questions' worth of statements
    for (size_t at = 0u; at < (D_AWK_POLL_EVERY * 4u); at += 2u)
    {
        input[at]      = 'x';
        input[at + 1u] = '\n';
    }

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ n++ } "
                                     "END { print \"end\", n }"));
    D_TEST_REQUIRE(d_awk_interp_add_text(run.interp,
                                         "input",
                                         input,
                                         D_AWK_POLL_EVERY * 4u));
    D_TEST_REQUIRE(d_awk_interp_set_poll(run.interp,
                                         d_tests_dawk_poll,
                                         &state));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 2);
    D_TEST_EXPECT(state.asked == 1u);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     ""));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_poll_none
  No poll, and a poll taken away.
  Tests the following:
  - no interpreter is refused
  - NULL asks nothing: a poll set and then taken away is never asked
*/
bool
d_tests_dawk_poll_none(void)
{
    struct dj_tests_dawk_run        run   = {0};
    struct dj_tests_dawk_poll_state state = { 0u, 1u };

    D_TEST_EXPECT(!d_awk_interp_set_poll(NULL,
                                         d_tests_dawk_poll,
                                         &state));

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { for (i = 0; i < 20000; i++) "
                                     "n++; print n }"));
    D_TEST_REQUIRE(d_awk_interp_set_poll(run.interp,
                                         d_tests_dawk_poll,
                                         &state));
    D_TEST_REQUIRE(d_awk_interp_set_poll(run.interp,
                                         NULL,
                                         NULL));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "20000\n"));
    D_TEST_EXPECT(state.asked == 0u);
    d_tests_dawk_close(&run);

    return true;
}
