/*******************************************************************************
* djinterp [tools]                                       dawk_host_tests_input.c
*
* The dawk host suite's input: texts, read as file operands are, among the
* other operands, through getline and nextfile, and refused.
*
*
* requires:  C17
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_input.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header

// std
#include <stdio.h>   // remove
#include <string.h>  // strlen


/**
 * @brief Adds a NUL-terminated text, named, to a run.
 *
 * @param[in,out] _run   the run.
 * @param[in]     _name  the name.
 * @param[in]     _text  the text.
 * @return true when added; false when the run refuses it.
 */
static
bool
d_tests_dawk_input_add(
    struct dj_tests_dawk_run* _run,
    const char*               _name,
    const char*               _text
)
{
    return d_awk_interp_add_text(_run->interp,
                                 _name,
                                 _text,
                                 strlen(_text));
}

/*
d_tests_dawk_input_texts
  Texts read in turn, as files are.
  Tests the following:
  - each text's records, in the order the texts were added
  - FILENAME each text's name, FNR from 1 within it, NR across them all
  - FILENAME the last text's in END
*/
bool
d_tests_dawk_input_texts(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ print FILENAME, FNR, NR, $0 } "
                                     "END { print FILENAME }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "one",
                                          "a\nb\n"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "two",
                                          "c\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "one 1 1 a\none 2 2 b\ntwo 1 3 c\ntwo\n"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_input_rs
  A text split by RS.
  Tests the following:
  - a one-character RS, an empty record between two separators among them
  - RS = "": paragraphs, blank lines before and between them skipped, the
    last one's newline dropped
  - a last record with no separator after it
  - an empty text, and one given as NULL with no bytes, yield no record
*/
bool
d_tests_dawk_input_rs(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ printf \"[%s]\", $0 }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "RS",
                                             ";",
                                             1u));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "t",
                                          "a;b;;c"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[a][b][][c]"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ printf \"[%s]\", $0 }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "RS",
                                             "",
                                             0u));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "t",
                                          "\n\na\nb\n\n\nc\nd\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[a\nb][c\nd]"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ printf \"[%s]\", $0 }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "t",
                                          "x"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "empty",
                                          ""));
    D_TEST_REQUIRE(d_awk_interp_add_text(run.interp,
                                         "none",
                                         NULL,
                                         0u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[x]"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_input_rs_regex
  A text split by an RS of more than one character, a regular expression.
  Tests the following:
  - a match drops out, and the text after the last match is the last record
  - a match at the text's end leaves no empty record after it
  - `^` matches at each text's start, and nowhere else
  - a run of separators, matched whole by `+`, is one
*/
bool
d_tests_dawk_input_rs_regex(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ printf \"[%s]\", $0 }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "RS",
                                             "ab",
                                             2u));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "t",
                                          "xabyabz"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "u",
                                          "wab"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[x][y][z][w]"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ printf \"[%s]\", $0 }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "RS",
                                             "^x",
                                             2u));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "t",
                                          "xaxb"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "u",
                                          "xcxd"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[][axb][][cxd]"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ printf \"[%s:%d]\", $0, FNR }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "RS",
                                             "\n+",
                                             2u));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "t",
                                          "a\n\n\nb\nc\n\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[a:1][b:2][c:3]"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_input_argv
  A text is an ARGV entry, which a program may see and change.
  Tests the following:
  - ARGV holds each text's name, and ARGC counts them
  - an entry deleted in BEGIN is not read
  - a text named like an assignment is read as a text, nothing assigned
*/
bool
d_tests_dawk_input_argv(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print ARGV[1], ARGV[2], ARGC; "
                                     "delete ARGV[1] } "
                                     "{ print FILENAME \":\" $0 }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "one",
                                          "a\n"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "two",
                                          "b\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "one two 3\ntwo:b\n"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ print FILENAME, x \"-\" $0 } "
                                     "END { print length(x) }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "x=1",
                                          "z\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "x=1 -z\n0\n"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_input_operands
  Texts among the other operands.
  Tests the following:
  - an assignment operand takes effect when reached, before the text after
    it is read, and not before the one ahead of it
  - a file and texts read in the order they were added
*/
bool
d_tests_dawk_input_operands(void)
{
    static const char        path[] =
        D_TEST_OUTPUT_DIR "/dawk_host_operand.txt";
    struct dj_tests_dawk_run run    = {0};

    // the file, written by a run of its own
    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print \"f\" > path; "
                                     "close(path) }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "path",
                                             path,
                                             sizeof(path) - 1u));
    D_TEST_REQUIRE(d_awk_interp_run(run.interp) == 0);
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "{ print v, $0 }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "t",
                                          "z\n"));
    D_TEST_REQUIRE(d_awk_interp_add_input(run.interp,
                                          "v=5"));
    D_TEST_REQUIRE(d_awk_interp_add_input(run.interp,
                                          path));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "u",
                                          "y\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     " z\n5 f\n5 y\n"));
    d_tests_dawk_close(&run);
    (void)remove(path);

    return true;
}

/*
d_tests_dawk_input_getline
  The main input's other readers.
  Tests the following:
  - a plain getline reads the texts' records in turn, as the main loop would
  - nextfile leaves a text for the next
  - getline < name opens a file of that name, not the text: -1
*/
bool
d_tests_dawk_input_getline(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { while ((getline line) > 0) "
                                     "n++; print n, line, NR }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "one",
                                          "a\nb\n"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "two",
                                          "c\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "3 c 3\n"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "FNR == 1 { print; nextfile }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "one",
                                          "a\nb\n"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "two",
                                          "c\nd\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "a\nc\n"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print (getline x < "
                                     "\"dawk_host_no_such_text\") }"));
    D_TEST_REQUIRE(d_tests_dawk_input_add(&run,
                                          "dawk_host_no_such_text",
                                          "a\n"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "-1\n"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_input_refused
  What d_awk_interp_add_text refuses.
  Tests the following:
  - no run, no name, an empty name, or no bytes for a length
  - ARGC as it was after each
*/
bool
d_tests_dawk_input_refused(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print ARGC }"));
    D_TEST_EXPECT(!d_awk_interp_add_text(NULL,
                                         "n",
                                         "x",
                                         1u));
    D_TEST_EXPECT(!d_awk_interp_add_text(run.interp,
                                         NULL,
                                         "x",
                                         1u));
    D_TEST_EXPECT(!d_awk_interp_add_text(run.interp,
                                         "",
                                         "x",
                                         1u));
    D_TEST_EXPECT(!d_awk_interp_add_text(run.interp,
                                         "n",
                                         NULL,
                                         1u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "1\n"));
    d_tests_dawk_close(&run);

    return true;
}
