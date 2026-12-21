/*******************************************************************************
* djinterp [tools]                                      dawk_host_tests_output.c
*
* The dawk host suite's output: the sink, what reaches it and what does not,
* its flushes, and its refusals.
*
*
* requires:  C17
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_output.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header

// std
#include <stdio.h>  // remove


/*
d_tests_dawk_output_print
  print and printf, with no redirection, write to the sink.
  Tests the following:
  - print's arguments joined by OFS and ended by ORS, as the program set them
  - printf's text as it formats it, with no ORS
  - a number printed by OFMT
  - nothing on standard output: every byte reached the sink
*/
bool
d_tests_dawk_output_print(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print \"a\", \"b\"; "
                                     "OFS = \"-\"; ORS = \"|\"; "
                                     "print \"c\", \"d\"; "
                                     "printf \"%d:%s\", 7, \"x\"; "
                                     "print 0.1 + 0.2 }"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "a b\nc-d|7:x0.3|"));
    D_TEST_EXPECT(run.out.writes >= 4u);
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_output_unredirected
  The other two roads to standard output reach the sink.
  Tests the following:
  - a rule with no action prints its record to the sink
  - print > "/dev/stdout" and printf >> "/dev/stdout" write to the sink
  - close("/dev/stdout") closes nothing the sink needs: later prints reach it
*/
bool
d_tests_dawk_output_unredirected(void)
{
    static const char        input[] = "x\ny\n";
    struct dj_tests_dawk_run run     = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "/y/ "
                                     "{ print \"out\" > \"/dev/stdout\" } "
                                     "/x/ "
                                     "END { printf \"%s\", \"e\" >> "
                                     "\"/dev/stdout\"; "
                                     "close(\"/dev/stdout\"); "
                                     "print \"after\" }"));
    D_TEST_REQUIRE(d_awk_interp_add_text(run.interp,
                                         "input",
                                         input,
                                         sizeof(input) - 1u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "x\nout\neafter\n"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_output_redirected
  A redirection to a file goes to the file.
  Tests the following:
  - the sink holds only what had no redirection
  - the file holds what print > file wrote, as a second run reads it back
*/
bool
d_tests_dawk_output_redirected(void)
{
    static const char path[] = D_TEST_OUTPUT_DIR "/dawk_host_redirected.txt";

    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print \"to file\" > path; "
                                     "close(path); print \"to sink\" }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "path",
                                             path,
                                             sizeof(path) - 1u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "to sink\n"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ print }"));
    D_TEST_REQUIRE(d_awk_interp_add_input(run.interp,
                                          path));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "to file\n"));
    d_tests_dawk_close(&run);
    (void)remove(path);

    return true;
}

/*
d_tests_dawk_output_flush
  The sink's flush, called as fflush() and the run's end ask.
  Tests the following:
  - fflush() and fflush("/dev/stdout") each flush the sink once, and give 0
  - fflush("/dev/stderr") does not flush it
  - the run's end flushes it once more
  - a sink with no flush is flushed by nothing, and fflush() gives 0
*/
bool
d_tests_dawk_output_flush(void)
{
    struct dj_tests_dawk_run run  = {0};
    struct dj_awk_sink       sink = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { a = fflush(); "
                                     "b = fflush(\"/dev/stdout\"); "
                                     "fflush(\"/dev/stderr\"); "
                                     "printf \"%d%d\", a, b }"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "00"));
    D_TEST_EXPECT(run.out.flushes == 3u);
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"%d\", fflush() }"));
    sink.user  = &run.out;
    sink.write = d_tests_dawk_sink_write;
    sink.flush = NULL;
    D_TEST_REQUIRE(d_awk_interp_set_output(run.interp,
                                           &sink));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "0"));
    D_TEST_EXPECT(run.out.flushes == 0u);
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_output_refused
  A write the sink refuses.
  Tests the following:
  - the run stops with status 2, END not run
  - its error names the sink
  - what the sink took before the refusal stays taken
*/
bool
d_tests_dawk_output_refused(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print \"one\"; print \"two\"; "
                                     "print \"three\" } "
                                     "END { print \"end\" }"));
    run.out.refuse_from = 2u;
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 2);
    D_TEST_EXPECT(d_tests_dawk_error_has(&run,
                                         "sink"));
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "one"));
    D_TEST_EXPECT(run.out.writes == 2u);
    d_tests_dawk_close(&run);

    // a rule with no action stops the same way
    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "1"));
    D_TEST_REQUIRE(d_awk_interp_add_text(run.interp,
                                         "in",
                                         "a\nb\n",
                                         4u));
    run.out.refuse_from = 1u;
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 2);
    D_TEST_EXPECT(d_tests_dawk_error_has(&run,
                                         "sink"));
    D_TEST_EXPECT(run.out.writes == 1u);
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_output_flush_fails
  A flush the sink cannot do.
  Tests the following:
  - fflush() gives the program -1
  - the run's end, flushing too, is an error: status 2, the sink named
*/
bool
d_tests_dawk_output_flush_fails(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"%d\", fflush() }"));
    run.out.flush_fails = true;
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 2);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "-1"));
    D_TEST_EXPECT(d_tests_dawk_error_has(&run,
                                         "sink"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_output_reset
  Setting no sink, and setting one that cannot write.
  Tests the following:
  - a sink with no write is refused, and the sink in place stays
  - no interpreter is refused
  - NULL gives standard output back: the sink then hears nothing
*/
bool
d_tests_dawk_output_reset(void)
{
    struct dj_tests_dawk_run run    = {0};
    struct dj_awk_sink       broken = { NULL, NULL, NULL };

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"x\" }"));
    D_TEST_EXPECT(!d_awk_interp_set_output(run.interp,
                                           &broken));
    D_TEST_EXPECT(!d_awk_interp_set_output(NULL,
                                           NULL));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "x"));
    d_tests_dawk_close(&run);

    // printf "" writes nothing to standard output, and nothing to the sink
    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"\" }"));
    D_TEST_EXPECT(d_awk_interp_set_output(run.interp,
                                          NULL));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT( (run.out.writes == 0u) &&
                   (run.out.flushes == 0u) );
    d_tests_dawk_close(&run);

    return true;
}
