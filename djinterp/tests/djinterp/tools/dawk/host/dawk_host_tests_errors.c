/*******************************************************************************
* djinterp [tools]                                      dawk_host_tests_errors.c
*
* The dawk host suite's error sink: what print and printf write to
* "/dev/stderr", its flushes, and its refusals.
*
*
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_errors.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp, memset, strlen


/**
 * @brief Gives a run an error sink that keeps what it is given in `_sink`.
 *
 * @param[in,out] _run   the run.
 * @param[out]    _sink  receives what the error sink is given.
 * @return true when the run took the sink; false otherwise.
 */
static
bool
d_tests_dawk_errors_hold(
    struct dj_tests_dawk_run*  _run,
    struct dj_tests_dawk_sink* _sink
)
{
    struct dj_awk_sink sink = {0};

    memset(_sink,
           0,
           sizeof(*_sink));

    sink.user  = _sink;
    sink.write = d_tests_dawk_sink_write;
    sink.flush = d_tests_dawk_sink_flush;

    return d_awk_interp_set_error_output(_run->interp,
                                         &sink);
}

/**
 * @brief Whether an error sink holds exactly _expected.
 *
 * @param[in] _sink      the sink.
 * @param[in] _expected  what is expected.
 * @return true when it does; false otherwise.
 */
static
bool
d_tests_dawk_errors_held(
    const struct dj_tests_dawk_sink* _sink,
    const char*                      _expected
)
{
    const size_t length = strlen(_expected);

    return ( (!_sink->overflowed)                           &&
             (_sink->length == length)                      &&
             (memcmp(_sink->bytes,
                     _expected,
                     length) == 0) );
}

/*
d_tests_dawk_errors_print
  print and printf to "/dev/stderr" write to the error sink.
  Tests the following:
  - print's text, ORS with it, and printf's as it formats it
  - what had no redirection still goes to the output sink, and only there
  - close("/dev/stderr") closes nothing the sink needs: later prints reach it
*/
bool
d_tests_dawk_errors_print(void)
{
    struct dj_tests_dawk_run  run = {0};
    struct dj_tests_dawk_sink err = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print \"e1\" > \"/dev/stderr\"; "
                                     "print \"o\"; "
                                     "printf \"%s:%d\", \"e2\", 3 >> "
                                     "\"/dev/stderr\"; "
                                     "close(\"/dev/stderr\"); "
                                     "print \"e3\" > \"/dev/stderr\" }"));
    D_TEST_REQUIRE(d_tests_dawk_errors_hold(&run,
                                            &err));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_errors_held(&err,
                                           "e1\ne2:3e3\n"));
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "o\n"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_errors_flush
  The error sink's flush, called as fflush() and the run's end ask.
  Tests the following:
  - fflush("/dev/stderr") flushes the error sink alone, and gives 0
  - fflush() flushes both sinks, and gives 0
  - the run's end flushes each once more
  - fflush("/dev/stdout") does not flush the error sink
*/
bool
d_tests_dawk_errors_flush(void)
{
    struct dj_tests_dawk_run  run = {0};
    struct dj_tests_dawk_sink err = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { a = fflush(\"/dev/stderr\"); "
                                     "b = fflush(); "
                                     "fflush(\"/dev/stdout\"); "
                                     "printf \"%d%d\", a, b }"));
    D_TEST_REQUIRE(d_tests_dawk_errors_hold(&run,
                                            &err));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "00"));
    D_TEST_EXPECT(err.flushes == 3u);
    D_TEST_EXPECT(run.out.flushes == 3u);
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_errors_refused
  A write the error sink refuses.
  Tests the following:
  - the run stops with status 2, END not run
  - its error names the error sink
  - what the output sink took before the refusal stays taken
*/
bool
d_tests_dawk_errors_refused(void)
{
    struct dj_tests_dawk_run  run = {0};
    struct dj_tests_dawk_sink err = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print \"before\"; "
                                     "print \"x\" > \"/dev/stderr\"; "
                                     "print \"after\" } "
                                     "END { print \"end\" }"));
    D_TEST_REQUIRE(d_tests_dawk_errors_hold(&run,
                                            &err));
    err.refuse_from = 1u;
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 2);
    D_TEST_EXPECT(d_tests_dawk_error_has(&run,
                                         "error sink"));
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "before\n"));
    D_TEST_EXPECT(err.writes == 1u);
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_errors_flush_fails
  A flush the error sink cannot do.
  Tests the following:
  - fflush("/dev/stderr") and fflush() give the program -1
  - the run's end, flushing too, is not an error: nothing written to
    standard error decides a run's status
*/
bool
d_tests_dawk_errors_flush_fails(void)
{
    struct dj_tests_dawk_run  run = {0};
    struct dj_tests_dawk_sink err = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"%d%d\", "
                                     "fflush(\"/dev/stderr\"), fflush() }"));
    D_TEST_REQUIRE(d_tests_dawk_errors_hold(&run,
                                            &err));
    err.flush_fails = true;
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "-1-1"));
    D_TEST_EXPECT(d_awk_interp_error(run.interp) == NULL);
    D_TEST_EXPECT(err.flushes == 3u);
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_errors_reset
  Setting no error sink, and setting one that cannot write.
  Tests the following:
  - a sink with no write is refused, and the sink in place stays
  - no interpreter is refused
  - NULL gives standard error back: the sink then hears nothing
*/
bool
d_tests_dawk_errors_reset(void)
{
    struct dj_tests_dawk_run  run    = {0};
    struct dj_tests_dawk_sink err    = {0};
    struct dj_awk_sink        broken = { NULL, NULL, NULL };

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"x\" > "
                                     "\"/dev/stderr\" }"));
    D_TEST_REQUIRE(d_tests_dawk_errors_hold(&run,
                                            &err));
    D_TEST_EXPECT(!d_awk_interp_set_error_output(run.interp,
                                                 &broken));
    D_TEST_EXPECT(!d_awk_interp_set_error_output(NULL,
                                                 NULL));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_errors_held(&err,
                                           "x"));
    d_tests_dawk_close(&run);

    // printf "" writes nothing to standard error, and nothing to the sink
    D_TEST_REQUIRE(d_tests_dawk_open(
                       &run,
                       "BEGIN { printf \"\" > \"/dev/stderr\" }"));
    D_TEST_REQUIRE(d_tests_dawk_errors_hold(&run,
                                            &err));
    D_TEST_EXPECT(d_awk_interp_set_error_output(run.interp,
                                                NULL));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT( (err.writes == 0u) &&
                   (err.flushes == 0u) );
    d_tests_dawk_close(&run);

    return true;
}
