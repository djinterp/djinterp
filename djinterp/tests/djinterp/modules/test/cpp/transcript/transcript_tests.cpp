/*******************************************************************************
* djinterp [test]                                           transcript_tests.cpp
*
* The C++ face's transcripts: its runner gives a transcript checked with no
* suite the run's shell (the option transcript_shell) and its update mode,
* as a C suite's options give them, and gives the process's defaults back
* after; a shell that cannot run the script fails the test, saying so.
* Registered tests, run by djinterp_c_test_main's main, each running an
* inner module under the C++ face's runner; they ask the probe dtest_sh,
* which holds where a sh runs the transcripts.
*
*
* requires:  C++17
* path:      /tests/djinterp/modules/test/cpp/transcript/transcript_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#define D_TEST_MODULE transcript_cpp
// std
#include <cstdio>   // std::snprintf
#include <cstring>  // std::strcmp, std::strlen
#include <string>   // std::string
// djinterp
#include "djinterp/c/filesys/file_dir.h"                // d_dir_entry_path
#include "djinterp/c/filesys/file_io.h"                 // d_file_write_all
#include "djinterp/c/filesys/file_pipe.h"               // D_FILE_PIPE_*
#include "djinterp/config/c/filesys/cfg_file_common.h"  // D_CFG_FILE_FREE
#include "djinterp/modules/test/c/test_probe.h"         // D_TEST_PROBE
#include "djinterp/modules/test/c/test_scope.h"         // d_test_temp_dir
#include "djinterp/modules/test/c/test_suite.h"         // D_TEST
#include "djinterp/modules/test/c/test_transcript.h"    // under test
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests


namespace
{

// dj_tests_transcript_path
//   variable: the transcript the inner test checks.
std::string dj_tests_transcript_path;

// dj_tests_transcript_seen
//   variable: the shell the inner test was given.
std::string dj_tests_transcript_seen;

/**
 * @brief Whether a sh runs the transcripts: a build with process pipes,
 *        and the run's shell one that reads sh.
 *
 * @param[in]  _context  unused.
 * @param[out] _why      receives why not.
 * @param[in]  _size     its room.
 * @return `true` when a sh runs them.
 */
bool
tests_transcript_sh(
    void*       _context,
    char*       _why,
    std::size_t _size
)
{
    char shell[260] = {0};

    (void)_context;
    (void)d_test_transcript_shell(d_test_suite_transcript_shell(nullptr),
                                  shell,
                                  sizeof(shell));
#if !D_FILE_PIPE_IS_AVAILABLE
    (void)std::snprintf(_why,
                        _size,
                        "this build has no process pipes");

    return false;
#else
    // a shell that reads no sh
    if (d_test_transcript_dialect(shell) != D_TEST_TRANSCRIPT_DIALECT_SH)
    {
        (void)std::snprintf(_why,
                            _size,
                            "the transcripts' shell, %s, reads no sh",
                            shell);

        return false;
    }

    return true;
#endif  // D_FILE_PIPE_IS_AVAILABLE
}

/**
 * @brief The inner test: the shell it was given kept, then its transcript
 *        checked with no suite.
 *
 * @return the check's value.
 */
bool
tests_inner_transcript()
{
    const char* const shell = d_test_suite_transcript_shell(nullptr);

    dj_tests_transcript_seen = (shell != nullptr) ? shell : "(none)";

    return D_TEST_CHECK_TRANSCRIPT(nullptr,
                                   dj_tests_transcript_path.c_str());
}

/**
 * @brief Runs the inner test under the C++ face's runner.
 *
 * @param[in] _shell   the run's transcript_shell.
 * @param[in] _update  the run's update mode.
 * @return the run.
 */
::djinterp::test::DModuleRun
tests_transcript_run(
    const std::string& _shell,
    bool               _update
)
{
    static const ::djinterp::test::DModuleSpec module = []()
    {
        ::djinterp::test::DBlockSpec  block;
        ::djinterp::test::DModuleSpec made;

        block.name  = "b";
        block.tests = { D_TEST_CASE(tests_inner_transcript,
                                    "a transcript checked with no suite") };
        made.name   = "m";
        made.blocks = { block };

        return made;
    }();
    ::djinterp::test::DTestOptionSet           opts   =
        ::djinterp::test::default_test_options();
    ::djinterp::test::DTestRunControl          control;

    opts.transcript_shell = _shell;
    opts.update           = _update;

    return ::djinterp::test::run_module_tests(module,
                                              opts,
                                              control);
}

/**
 * @brief Writes the transcript the inner test checks, in the outer test's
 *        own directory.
 *
 * @param[in] _text  what it holds.
 * @return `true` when written.
 */
bool
tests_transcript_put(
    const char* _text
)
{
    const char* const dir        = d_test_temp_dir();
    char              path[1024] = {0};

    // no directory, or not written
    if ( (dir == nullptr)                        ||
         (d_dir_entry_path(path,
                           sizeof(path),
                           dir,
                           "run.t") == nullptr)  ||
         (d_file_write_all(path,
                           _text,
                           std::strlen(_text)) != 0) )
    {
        return false;
    }

    dj_tests_transcript_path = path;

    return true;
}

/**
 * @brief Whether a run said a line holding a text.
 *
 * @param[in] _run   the test's run.
 * @param[in] _part  the text.
 * @return `true` when a line holds it.
 */
bool
tests_transcript_said(
    const ::djinterp::test::DTestRun& _run,
    const std::string&                _part
)
{
    for (const std::string& line : _run.said)
    {
        if (line.find(_part) != std::string::npos)
        {
            return true;
        }
    }

    return false;
}

}  // namespace

D_TEST_PROBE(dtest_sh,
             tests_transcript_sh,
             nullptr,
             "a sh runs the transcripts")

D_TEST_TAGGED(runner, shell, "a run gives its transcripts its shell",
              "serial requires:dtest_sh")
{
    D_TEST_REQUIRE(tests_transcript_put("  $ echo cpp\n"
                                        "  cpp\n"));

    // the run's shell, given to a check made with no suite
    ::djinterp::test::DModuleRun run = tests_transcript_run("sh",
                                                            false);

    D_TEST_REQUIRE( (run.blocks.size() == 1u) &&
                    (run.blocks[0].size() == 1u) );
    D_TEST_EXPECT(run.blocks[0][0].passed());
    D_TEST_EXPECT(run.blocks[0][0].checks == 1u);
    D_TEST_EXPECT(dj_tests_transcript_seen == "sh");

    // a shell that cannot run the script: the test fails, saying so
    run = tests_transcript_run("dtest-no-such-shell",
                               false);
    D_TEST_REQUIRE( (run.blocks.size() == 1u) &&
                    (run.blocks[0].size() == 1u) );
    D_TEST_EXPECT(!run.blocks[0][0].passed());
    D_TEST_EXPECT(dj_tests_transcript_seen == "dtest-no-such-shell");
    D_TEST_EXPECT(tests_transcript_said(run.blocks[0][0],
                                        "the shell did not run the script"));

    // the process's default given back after each run
    const char* const was = d_test_suite_set_transcript_shell_default("x");

    D_TEST_EXPECT( (was != nullptr) &&
                   (std::strcmp(was,
                                D_CFG_TEST_TRANSCRIPT_SHELL) == 0) );
    (void)d_test_suite_set_transcript_shell_default(was);

    return true;
}

D_TEST_TAGGED(runner, update, "a run's update mode rewrites its transcripts",
              "serial requires:dtest_sh")
{
    D_TEST_REQUIRE(tests_transcript_put("  $ echo new\n"
                                        "  old\n"));

    const ::djinterp::test::DModuleRun run = tests_transcript_run("",
                                                                  true);
    std::size_t                        size  = 0u;
    void* const                        bytes =
        d_file_read_all(dj_tests_transcript_path.c_str(),
                        &size);
    const std::string                  text  =
        (bytes != nullptr) ? std::string(static_cast<const char*>(bytes),
                                         size)
                           : std::string();

    D_CFG_FILE_FREE(bytes);
    D_TEST_REQUIRE( (run.blocks.size() == 1u) &&
                    (run.blocks[0].size() == 1u) );
    D_TEST_EXPECT(run.blocks[0][0].checks_updated == 1u);
    D_TEST_EXPECT(text == "  $ echo new\n  new\n");

    return true;
}
