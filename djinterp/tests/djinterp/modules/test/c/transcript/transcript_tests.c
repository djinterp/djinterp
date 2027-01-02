/*******************************************************************************
* djinterp [test]                                             transcript_tests.c
*
* Transcripts (test_transcript.h): a transcript every line of which holds,
* and a folder of them, by the forms that register them; a folder's cases;
* a run that differs, settled as each snapshot mode says (failed, rewritten
* in place, written beside itself, filled in where nothing was written), and
* the lines a rewrite escapes read back; a shell that ends early; the
* transcripts that are not well formed; and the options: the variables, the
* shell, its dialect and the suite's. Registered tests, run by
* djinterp_c_test_main's main. The tests that run a shell ask the probe
* dtest_sh, which holds where a sh runs the transcripts.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/transcript/transcript_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#define D_TEST_MODULE transcript
// std
#include <stdio.h>   // snprintf, FILE, fseek, fread, fclose
#include <string.h>  // memcpy, strcmp, strlen, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_dir.h"   // entry_path
#include "../../../../../../inc/djinterp/c/filesys/file_io.h"    // write_all
#include "../../../../../../inc/djinterp/c/filesys/file_pipe.h"  // AVAILABLE
#include "../../../../../../inc/djinterp/c/filesys/file_stat.h"  // exists
#include "../../../../../../inc/djinterp/c/filesys/file_temp.h"  // stream
#include "../../../../../../inc/djinterp/config/c/filesys/cfg_file_common.h"  // FREE
#include "../../../../../../inc/djinterp/modules/test/c/test_probe.h"  // probe
#include "../../../../../../inc/djinterp/modules/test/c/test_scope.h"  // temp
#include "../../../../../../inc/djinterp/modules/test/c/test_snapshot.h"  // modes
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST
#include "../../../../../../inc/djinterp/modules/test/c/test_transcript.h"  // tested


// the probe
//------------------------------------------------------------------------------

/**
 * @brief Whether a sh runs the transcripts: a build with process pipes, and
 *        the run's shell one that reads sh.
 *
 * @param[in]  _context  unused.
 * @param[out] _why      receives why not.
 * @param[in]  _size     its room.
 * @return `true` when a sh runs them.
 */
static bool
d_internal_tests_transcript_sh(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    char shell[260] = {0};

    (void)_context;
    (void)d_test_transcript_shell(d_test_suite_transcript_shell(NULL),
                                  shell,
                                  sizeof(shell));

#if !D_FILE_PIPE_IS_AVAILABLE
    (void)snprintf(_why,
                   _size,
                   "this build has no process pipes");

    return false;
#else
    // a shell that reads no sh
    if (d_test_transcript_dialect(shell) != D_TEST_TRANSCRIPT_DIALECT_SH)
    {
        (void)snprintf(_why,
                       _size,
                       "the transcripts' shell, %s, reads no sh",
                       shell);

        return false;
    }

    return true;
#endif  // D_FILE_PIPE_IS_AVAILABLE
}

D_TEST_PROBE(dtest_sh,
             d_internal_tests_transcript_sh,
             NULL,
             "a sh runs the transcripts")

// the pieces
//------------------------------------------------------------------------------

// dj_tests_transcript_ran
//   struct: an inner run of one transcript: the check's value, the run's
// counts and its report.
struct dj_tests_transcript_ran
{
    bool                   held;
    struct dj_test_summary summary;
    char                   report[16384];
};

/**
 * @brief Writes a transcript into the test's own directory.
 *
 * @param[in]  _name  its file's name.
 * @param[in]  _text  what it holds.
 * @param[out] _path  receives its path.
 * @param[in]  _size  its room.
 * @return `true` when written.
 */
static bool
d_internal_tests_transcript_put(
    const char* _name,
    const char* _text,
    char*       _path,
    size_t      _size
)
{
    const char* const dir = d_test_temp_dir();

    return ( (dir)                              &&
             (d_dir_entry_path(_path,
                               _size,
                               dir,
                               _name) != NULL)  &&
             (d_file_write_all(_path,
                               _text,
                               strlen(_text)) == 0) );
}

/**
 * @brief Reads a file whole, terminated, into the caller's room.
 *
 * @param[in]  _path  the file.
 * @param[out] _out   receives it.
 * @param[in]  _size  its room.
 * @return `true` when read and it fits.
 */
static bool
d_internal_tests_transcript_get(
    const char* _path,
    char*       _out,
    size_t      _size
)
{
    size_t      size  = 0u;
    void* const bytes = d_file_read_all(_path,
                                        &size);
    const bool  fits  = ( (bytes) &&
                          (size < _size) );

    // it fits: copied
    if (fits)
    {
        memcpy(_out,
               bytes,
               size);
        _out[size] = '\0';
    }

    D_CFG_FILE_FREE(bytes);

    return fits;
}

/**
 * @brief Runs one transcript as an inner suite's one test, in a snapshot
 *        mode, every check in its report.
 *
 * @param[in]  _path     the transcript.
 * @param[in]  _mode     D_TEST_SNAPSHOT_*.
 * @param[in]  _update   the update mode.
 * @param[in]  _options  the check's options; may be `NULL`.
 * @param[out] _ran      receives the check's value, the counts and the
 *                       report.
 * @return `true` when the suite ran.
 */
static bool
d_internal_tests_transcript_inner(
    const char*                              _path,
    int                                      _mode,
    bool                                     _update,
    const struct dj_test_transcript_options* _options,
    struct dj_tests_transcript_ran*          _ran
)
{
    struct dj_test_suite_options options;
    struct dj_test_suite* const  suite  = d_test_suite_new();
    FILE* const                  stream = d_file_temp_stream();
    size_t                       got    = 0u;

    memset(_ran,
           0,
           sizeof(*_ran));

    // no suite, or no stream
    if ( (!suite) ||
         (!stream) )
    {
        d_test_suite_free(suite);

        if (stream)
        {
            (void)fclose(stream);
        }

        return false;
    }

    d_test_suite_options_init(&options);
    options.stream   = stream;
    options.show     = D_TEST_SUITE_SHOW_CHECKS;
    options.color    = D_TEST_SUITE_COLOR_NEVER;
    options.snapshot = _mode;
    options.update   = _update;
    d_test_suite_set_options(suite,
                             &options);
    (void)d_test_suite_module(suite,
                              "inner");
    (void)d_test_suite_block(suite,
                             "b");
    (void)d_test_suite_test(suite,
                            "t");
    _ran->held = d_test_transcript_check(suite,
                                         _path,
                                         _options,
                                         NULL,
                                         1);
    (void)d_test_suite_run(suite,
                           &_ran->summary);
    d_test_suite_free(suite);

    // the report, read back
    if (fseek(stream,
              0L,
              SEEK_SET) == 0)
    {
        got = fread(_ran->report,
                    1u,
                    sizeof(_ran->report) - 1u,
                    stream);
    }

    _ran->report[got] = '\0';
    (void)fclose(stream);

    return true;
}

// dj_tests_transcript_differs
//   variable: a transcript one command of which differs: the first holds,
// the second prints 2 where three is written, a regex line kept beside it.
static const char* const dj_tests_transcript_differs =
    "Prose stays.\n"
    "\n"
    "  $ echo one\n"
    "  one\n"
    "  $ printf 'x7\\n2\\n'\n"
    "  x[0-9] (re)\n"
    "  three\n"
    "  $ echo last\n"
    "  last\n";

// dj_tests_transcript_rewritten
//   variable: dj_tests_transcript_differs as a rewrite leaves it.
static const char* const dj_tests_transcript_rewritten =
    "Prose stays.\n"
    "\n"
    "  $ echo one\n"
    "  one\n"
    "  $ printf 'x7\\n2\\n'\n"
    "  x[0-9] (re)\n"
    "  2\n"
    "  $ echo last\n"
    "  last\n";

/******************************************************************************
 * forms
 *****************************************************************************/

D_TEST_TRANSCRIPT_TAGGED(forms,
                         holds,
                         "t/holds.t",
                         "requires:dtest_sh")

D_TEST_TRANSCRIPTS_TAGGED(forms,
                          each,
                          "t/each",
                          "requires:dtest_sh")

D_TEST(forms, folder, "a folder's cases: its .t files, in order")
{
    static const struct dj_test_transcripts each    = { __FILE__, "t/each" };
    static const struct dj_test_transcripts missing = { __FILE__,
                                                        "t/no-such" };
    char                                    scratch[512] = {0};
    char                                    name[64]     = {0};

    // two transcripts, the hidden one and the text file left out
    D_TEST_EXPECT(d_test_transcripts_count(&each) == 2u);
    D_TEST_REQUIRE(d_test_transcripts_at(&each,
                                         0u,
                                         scratch,
                                         sizeof(scratch)) == scratch);
    D_TEST_EXPECT(strcmp(scratch, "a.t") == 0);
    D_TEST_EXPECT(d_test_transcripts_name(&each,
                                          scratch,
                                          0u,
                                          name,
                                          sizeof(name)) == 1);
    D_TEST_EXPECT(strcmp(name, "a") == 0);
    D_TEST_REQUIRE(d_test_transcripts_at(&each,
                                         1u,
                                         scratch,
                                         sizeof(scratch)) == scratch);
    D_TEST_EXPECT(strcmp(scratch, "b.t") == 0);
    D_TEST_EXPECT(d_test_transcripts_at(&each,
                                        2u,
                                        scratch,
                                        sizeof(scratch)) == NULL);
    D_TEST_EXPECT(d_test_transcripts_at(&each,
                                        0u,
                                        scratch,
                                        2u) == NULL);

    // a folder that cannot be read: one case, none
    D_TEST_EXPECT(d_test_transcripts_count(&missing) == 1u);
    D_TEST_REQUIRE(d_test_transcripts_at(&missing,
                                         0u,
                                         scratch,
                                         sizeof(scratch)) == scratch);
    D_TEST_EXPECT(scratch[0] == '\0');
    (void)d_test_transcripts_name(&missing,
                                  scratch,
                                  0u,
                                  name,
                                  sizeof(name));
    D_TEST_EXPECT(strcmp(name, "none") == 0);

    return true;
}

D_TEST(forms, unreadable, "a folder that cannot be read fails, saying why")
{
    static const struct dj_test_transcripts missing = { __FILE__,
                                                        "t/no-such" };
    struct dj_test_suite_options            options;
    struct dj_test_suite* const             suite   = d_test_suite_new();
    FILE* const                             stream  = d_file_temp_stream();
    struct dj_test_summary                  summary = {0};
    char                                    report[4096] = {0};
    size_t                                  got     = 0u;

    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(stream != NULL);
    d_test_suite_options_init(&options);
    options.stream = stream;
    options.show   = D_TEST_SUITE_SHOW_CHECKS;
    options.color  = D_TEST_SUITE_COLOR_NEVER;
    d_test_suite_set_options(suite,
                             &options);
    (void)d_test_suite_module(suite,
                              "inner");
    (void)d_test_suite_block(suite,
                             "b");
    (void)d_test_suite_test(suite,
                            "t");
    D_TEST_EXPECT(!d_test_transcripts_check(suite,
                                            &missing,
                                            "",
                                            NULL,
                                            7));
    (void)d_test_suite_run(suite,
                           &summary);
    d_test_suite_free(suite);
    D_TEST_EXPECT(summary.checks == 1u);
    D_TEST_EXPECT(summary.checks_failed == 1u);
    D_TEST_REQUIRE(fseek(stream,
                         0L,
                         SEEK_SET) == 0);
    got         = fread(report,
                        1u,
                        sizeof(report) - 1u,
                        stream);
    report[got] = '\0';
    (void)fclose(stream);
    D_TEST_EXPECT(strstr(report,
                         "the folder t/no-such could not be read") != NULL);

    return true;
}

/******************************************************************************
 * settle
 *****************************************************************************/

D_TEST_TAGGED(settle, differs, "a command that differs fails; the rest hold",
              "requires:dtest_sh")
{
    struct dj_tests_transcript_ran ran;
    char                           path[1024] = {0};
    char                           text[2048] = {0};

    D_TEST_REQUIRE(d_internal_tests_transcript_put("differs.t",
                                                   dj_tests_transcript_differs,
                                                   path,
                                                   sizeof(path)));
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(!ran.held);
    D_TEST_EXPECT(ran.summary.checks == 3u);
    D_TEST_EXPECT(ran.summary.checks_failed == 1u);
    D_TEST_EXPECT(ran.summary.checks_updated == 0u);

    // the check named for its command, at its line; the regex line that
    // matched counts as written, so the second line is the one that
    // differs, what it printed beside what is written
    D_TEST_EXPECT(strstr(ran.report,
                         "differs.t:5: $ printf 'x7\\n2\\n'") != NULL);
    D_TEST_EXPECT(strstr(ran.report,
                         "line 2 differs") != NULL);
    D_TEST_EXPECT(strstr(ran.report,
                         "\"three\"") != NULL);

    // the transcript left as it was
    D_TEST_REQUIRE(d_internal_tests_transcript_get(path,
                                                   text,
                                                   sizeof(text)));
    D_TEST_EXPECT(strcmp(text, dj_tests_transcript_differs) == 0);

    return true;
}

D_TEST_TAGGED(settle, rewrite, "--update writes what each command printed",
              "requires:dtest_sh")
{
    struct dj_tests_transcript_ran ran;
    char                           path[1024] = {0};
    char                           text[2048] = {0};

    D_TEST_REQUIRE(d_internal_tests_transcript_put("rewrite.t",
                                                   dj_tests_transcript_differs,
                                                   path,
                                                   sizeof(path)));

    // the update mode: rewritten in place, counted as updated
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     true,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(!ran.held);
    D_TEST_EXPECT(ran.summary.checks == 3u);
    D_TEST_EXPECT(ran.summary.checks_updated == 1u);
    D_TEST_REQUIRE(d_internal_tests_transcript_get(path,
                                                   text,
                                                   sizeof(text)));
    D_TEST_EXPECT(strcmp(text, dj_tests_transcript_rewritten) == 0);

    // then it holds
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(ran.held);
    D_TEST_EXPECT(ran.summary.checks_failed == 0u);

    // the mode rewrite does as --update does, its lines ending as the
    // file's first did
    D_TEST_REQUIRE(d_internal_tests_transcript_put("crlf.t",
                                                   "  $ echo a\r\n"
                                                   "  b\r\n",
                                                   path,
                                                   sizeof(path)));
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_REWRITE,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(ran.summary.checks_updated == 1u);
    D_TEST_REQUIRE(d_internal_tests_transcript_get(path,
                                                   text,
                                                   sizeof(text)));
    D_TEST_EXPECT(strcmp(text, "  $ echo a\r\n  a\r\n") == 0);

    return true;
}

D_TEST_TAGGED(settle, pending, "pending writes NAME.t.new, the file kept",
              "requires:dtest_sh")
{
    struct dj_tests_transcript_ran ran;
    char                           path[1024]  = {0};
    char                           aside[1040] = {0};
    char                           text[2048]  = {0};

    D_TEST_REQUIRE(d_internal_tests_transcript_put("pending.t",
                                                   dj_tests_transcript_differs,
                                                   path,
                                                   sizeof(path)));
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_PENDING,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(!ran.held);
    D_TEST_EXPECT(ran.summary.checks_failed == 1u);
    D_TEST_EXPECT(ran.summary.checks_updated == 0u);
    D_TEST_EXPECT(strstr(ran.report,
                         "pending.t.new") != NULL);
    (void)snprintf(aside,
                   sizeof(aside),
                   "%s.new",
                   path);
    D_TEST_REQUIRE(d_internal_tests_transcript_get(aside,
                                                   text,
                                                   sizeof(text)));
    D_TEST_EXPECT(strcmp(text, dj_tests_transcript_rewritten) == 0);
    D_TEST_REQUIRE(d_internal_tests_transcript_get(path,
                                                   text,
                                                   sizeof(text)));
    D_TEST_EXPECT(strcmp(text, dj_tests_transcript_differs) == 0);

    return true;
}

D_TEST_TAGGED(settle, fills, "new writes a command's output where none is",
              "requires:dtest_sh")
{
    struct dj_tests_transcript_ran ran;
    char                           path[1024] = {0};
    char                           text[2048] = {0};

    D_TEST_REQUIRE(d_internal_tests_transcript_put("new.t",
                                                   "  $ echo filled\n"
                                                   "  $ echo two\n"
                                                   "  three\n",
                                                   path,
                                                   sizeof(path)));
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_NEW,
                                                     false,
                                                     NULL,
                                                     &ran));

    // the first written and held; the second, which has lines, fails
    D_TEST_EXPECT(!ran.held);
    D_TEST_EXPECT(ran.summary.checks == 2u);
    D_TEST_EXPECT(ran.summary.checks_failed == 1u);
    D_TEST_EXPECT(strstr(ran.report,
                         "written") != NULL);
    D_TEST_REQUIRE(d_internal_tests_transcript_get(path,
                                                   text,
                                                   sizeof(text)));
    D_TEST_EXPECT(strcmp(text,
                         "  $ echo filled\n"
                         "  filled\n"
                         "  $ echo two\n"
                         "  three\n") == 0);

    return true;
}

D_TEST_TAGGED(settle, ended, "a shell that ends in a command: the rest not run",
              "requires:dtest_sh")
{
    struct dj_tests_transcript_ran ran;
    char                           path[1024] = {0};

    D_TEST_REQUIRE(d_internal_tests_transcript_put("ended.t",
                                                   "  $ echo before\n"
                                                   "  before\n"
                                                   "  $ exit 3\n"
                                                   "  [3]\n"
                                                   "  $ echo after\n"
                                                   "  after\n",
                                                   path,
                                                   sizeof(path)));
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     true,
                                                     NULL,
                                                     &ran));

    // the exit held, with the shell's status; the last not run, and kept
    D_TEST_EXPECT(ran.summary.checks == 3u);
    D_TEST_EXPECT(ran.summary.checks_failed == 1u);
    D_TEST_EXPECT(ran.summary.checks_updated == 0u);
    D_TEST_EXPECT(strstr(ran.report,
                         "not run: the shell ended in line 3's command, "
                         "with status 3") != NULL);

    return true;
}

D_TEST_TAGGED(settle, escaped, "a rewrite escapes what would not read back",
              "requires:dtest_sh")
{
    static const char* const printed =
        "  $ printf 'a\\tb\\n$ c\\n> d\\nx (re)\\ny (no-eol)\\n\\001\\n"
        "\\303\\251\\n\\377\\nback\\\\slash\\nlast'\n";
    struct dj_tests_transcript_ran ran;
    char                           path[1024] = {0};
    char                           text[2048] = {0};

    D_TEST_REQUIRE(d_internal_tests_transcript_put("escaped.t",
                                                   printed,
                                                   path,
                                                   sizeof(path)));
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_REWRITE,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(ran.summary.checks_updated == 1u);
    D_TEST_REQUIRE(d_internal_tests_transcript_get(path,
                                                   text,
                                                   sizeof(text)));

    // a tab, a command's start, a going-on's start, a mark's end, a
    // control byte and a byte of no UTF-8 escaped; UTF-8 and a backslash
    // in a plain line as they are; the last, no newline ended it
    D_TEST_EXPECT(strcmp(text,
                         "  $ printf 'a\\tb\\n$ c\\n> d\\nx (re)\\n"
                         "y (no-eol)\\n\\001\\n\\303\\251\\n\\377\\n"
                         "back\\\\slash\\nlast'\n"
                         "  a\\tb (esc)\n"
                         "  \\x24 c (esc)\n"
                         "  \\x3e d (esc)\n"
                         "  x \\x28re) (esc)\n"
                         "  y \\x28no-eol) (esc)\n"
                         "  \\x01 (esc)\n"
                         "  \xc3\xa9\n"
                         "  \\xff (esc)\n"
                         "  back\\slash\n"
                         "  last (no-eol)\n") == 0);

    // and reads back as it was printed
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(ran.held);

    return true;
}

/******************************************************************************
 * bad
 *****************************************************************************/

D_TEST(bad, faults, "a transcript that is not well formed fails, saying why")
{
    static const char* const texts[6][2] =
    {
        { "  stray\n  $ true\n",
          "line 1 of the transcript: output with no command before it" },
        { "  $ true\n  \\q (esc)\n",
          "line 2 of the transcript: \\q is no escape" },
        { "  $ true\n  \\x4 (esc)\n",
          "line 2 of the transcript: \\x4 is no escape" },
        { "  $ true\n  a( (re)\n",
          "line 2 of the transcript: the regex a(:" },
        { "Prose alone.\n",
          "the transcript holds no command" },
        { "",
          "the transcript holds no command" }
    };
    struct dj_tests_transcript_ran ran;
    char                           path[1024] = {0};

    for (size_t i = 0u; i < 6u; ++i)
    {
        D_TEST_REQUIRE(d_internal_tests_transcript_put("bad.t",
                                                       texts[i][0],
                                                       path,
                                                       sizeof(path)));
        D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                         D_TEST_SNAPSHOT_CHECK,
                                                         true,
                                                         NULL,
                                                         &ran));
        D_TEST_EXPECT(!ran.held);
        D_TEST_EXPECT(ran.summary.checks == 1u);
        D_TEST_EXPECT(ran.summary.checks_failed == 1u);
        D_TEST_EXPECT(strstr(ran.report,
                             texts[i][1]) != NULL);
    }

    // none, none named, and a file not there
    D_TEST_REQUIRE(d_internal_tests_transcript_inner("/no/such/dir/x.t",
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(!ran.held);
    D_TEST_EXPECT(strstr(ran.report,
                         "the transcript /no/such/dir/x.t could not be "
                         "read") != NULL);
    D_TEST_REQUIRE(d_internal_tests_transcript_inner("",
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     NULL,
                                                     &ran));
    D_TEST_EXPECT(strstr(ran.report,
                         "no transcript named") != NULL);

    return true;
}

/******************************************************************************
 * options
 *****************************************************************************/

D_TEST_TAGGED(options, env, "the variables given, exported as written",
              "requires:dtest_sh")
{
    static const char* const env[]     = { "GREETING=it's 100% $HOME",
                                           "EMPTY=",
                                           NULL };
    static const char* const refused[] = { "1BAD=x", NULL };
    struct dj_test_transcript_options options =
        D_TEST_TRANSCRIPT_OPTIONS_INIT;
    struct dj_tests_transcript_ran    ran;
    char                              path[1024] = {0};

    options.env = env;
    D_TEST_REQUIRE(d_internal_tests_transcript_put("env.t",
                                                   "  $ echo \"$GREETING\"\n"
                                                   "  it's 100% $HOME\n"
                                                   "  $ echo \"[$EMPTY]\"\n"
                                                   "  []\n",
                                                   path,
                                                   sizeof(path)));
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     &options,
                                                     &ran));
    D_TEST_EXPECT(ran.held);
    D_TEST_EXPECT(ran.summary.checks == 2u);

    // a name that is none: refused, and nothing run
    options.env = refused;
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     &options,
                                                     &ran));
    D_TEST_EXPECT(!ran.held);
    D_TEST_EXPECT(ran.summary.checks == 1u);
    D_TEST_EXPECT(strstr(ran.report,
                         "the variable 1BAD=x given is not NAME=VALUE") !=
                  NULL);

    return true;
}

D_TEST_TAGGED(options, shell, "a shell named, and one that cannot run it",
              "requires:dtest_sh")
{
    struct dj_test_transcript_options options =
        D_TEST_TRANSCRIPT_OPTIONS_INIT;
    struct dj_tests_transcript_ran    ran;
    char                              path[1024] = {0};

    D_TEST_REQUIRE(d_internal_tests_transcript_put("shell.t",
                                                   "  $ echo $0\n"
                                                   "  *run.sh (glob)\n",
                                                   path,
                                                   sizeof(path)));
    options.shell = "sh";
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     false,
                                                     &options,
                                                     &ran));
    D_TEST_EXPECT(ran.held);

    // a shell not there: the script never began, and nothing is rewritten
    options.shell = "dtest-no-such-shell";
    D_TEST_REQUIRE(d_internal_tests_transcript_inner(path,
                                                     D_TEST_SNAPSHOT_CHECK,
                                                     true,
                                                     &options,
                                                     &ran));
    D_TEST_EXPECT(!ran.held);
    D_TEST_EXPECT(ran.summary.checks == 1u);
    D_TEST_EXPECT(ran.summary.checks_updated == 0u);
    D_TEST_EXPECT(strstr(ran.report,
                         "the shell did not run the script "
                         "(dtest-no-such-shell") != NULL);

    return true;
}

D_TEST(options, dialect, "a shell's dialect, by its program's name")
{
    char shell[8] = {0};

    D_TEST_EXPECT(d_test_transcript_dialect(NULL) ==
                  D_TEST_TRANSCRIPT_DIALECT_SH);
    D_TEST_EXPECT(d_test_transcript_dialect("sh") ==
                  D_TEST_TRANSCRIPT_DIALECT_SH);
    D_TEST_EXPECT(d_test_transcript_dialect("bash -e") ==
                  D_TEST_TRANSCRIPT_DIALECT_SH);
    D_TEST_EXPECT(d_test_transcript_dialect("cmdx") ==
                  D_TEST_TRANSCRIPT_DIALECT_SH);
    D_TEST_EXPECT(d_test_transcript_dialect("cmd") ==
                  D_TEST_TRANSCRIPT_DIALECT_CMD);
    D_TEST_EXPECT(d_test_transcript_dialect("  CMD.EXE /q") ==
                  D_TEST_TRANSCRIPT_DIALECT_CMD);
    D_TEST_EXPECT(d_test_transcript_dialect("C:\\Windows\\System32\\cmd.exe") ==
                  D_TEST_TRANSCRIPT_DIALECT_CMD);
    D_TEST_EXPECT(d_test_transcript_dialect("\"C:\\Program Files\\a b\\Cmd\""
                                            " /d") ==
                  D_TEST_TRANSCRIPT_DIALECT_CMD);
    D_TEST_EXPECT(d_test_transcript_dialect("/opt/cmd/sh") ==
                  D_TEST_TRANSCRIPT_DIALECT_SH);

    // the shell named, cut to fit; none named is sh where there is one
    D_TEST_EXPECT(d_test_transcript_shell("bash",
                                          shell,
                                          sizeof(shell)) == 4u);
    D_TEST_EXPECT(strcmp(shell, "bash") == 0);
    D_TEST_EXPECT(d_test_transcript_shell("bash",
                                          shell,
                                          3u) == 2u);
    D_TEST_EXPECT(strcmp(shell, "ba") == 0);
    D_TEST_EXPECT(d_test_transcript_shell("x",
                                          shell,
                                          0u) == 0u);
#if !defined(_WIN32)
    D_TEST_EXPECT(d_test_transcript_shell(NULL,
                                          shell,
                                          sizeof(shell)) == 2u);
    D_TEST_EXPECT(strcmp(shell, "sh") == 0);
    D_TEST_EXPECT(d_test_transcript_shell("",
                                          shell,
                                          sizeof(shell)) == 2u);
#endif  // _WIN32

    return true;
}

D_TEST(options, suite, "a suite's shell and snapshot mode, as checks read them")
{
    struct dj_test_suite_options options;
    struct dj_test_suite* const  suite = d_test_suite_new();

    D_TEST_REQUIRE(suite != NULL);
    d_test_suite_options_init(&options);
    D_TEST_EXPECT(strcmp(options.transcript_shell,
                         D_CFG_TEST_TRANSCRIPT_SHELL) == 0);
    options.transcript_shell = "bash";
    options.snapshot         = D_TEST_SNAPSHOT_PENDING;
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_EXPECT(strcmp(d_test_suite_transcript_shell(suite),
                         "bash") == 0);
    D_TEST_EXPECT(d_test_suite_snapshot_mode(suite) ==
                  D_TEST_SNAPSHOT_PENDING);
    d_test_suite_free(suite);

    // no suite: the run's own, which a C run always has
    D_TEST_EXPECT(d_test_suite_transcript_shell(NULL) != NULL);

    return true;
}
