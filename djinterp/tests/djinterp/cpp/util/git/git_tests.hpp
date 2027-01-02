/*******************************************************************************
* djinterp [utility]                                               git_tests.hpp
*
* The suite of cpp/util/git.hpp, in DTest's C face
* (modules/test/c/test_suite.h), so that it runs from C++14, that face's floor.
*   Four blocks: the command line, whose two quotings are checked on every
* platform, and against git itself through the shell this one has; what git
* prints, and how it is read; the values, a log and a result; and the
* repository, in a work tree of the test's own whose name holds what either
* shell reads for itself. A test that runs git is unsupported where there is
* none (the probe git).
*
*
* requires:  C++14 <--> C++26
* path:      /tests/djinterp/cpp/util/git/git_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  A repository to test in (git_tests_command.cpp)
2.  TESTS
    -----
    1.  The command line (git_tests_command.cpp)
    2.  What git prints (git_tests_command.cpp)
    3.  The values (git_tests_values.cpp)
    4.  The repository (git_tests_repository.cpp)
3.  SPEC
    ----
    1.  The provider
         1.  tests_git_spec
*/

#ifndef DJINTERP_TESTS_CPP_UTIL_GIT_TESTS_HPP
#define DJINTERP_TESTS_CPP_UTIL_GIT_TESTS_HPP 1

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    A repository to test in (git_tests_command.cpp)
//------------------------------------------------------------------------------
/**
 * @brief Runs git in a directory, the way the module does.
 *
 * @param[in]  _directory  the directory.
 * @param[in]  _args       git's arguments, its sub-command first.
 * @param[out] _output     receives what it prints.
 * @return its exit code, or -1 where it was not run.
 */
int
tests_git_run(
    const std::string&              _directory,
    const std::vector<std::string>& _args,
    std::string&                    _output
);

/**
 * @brief Writes a file in a directory.
 *
 * @param[in] _directory  the directory.
 * @param[in] _name       the file's name.
 * @param[in] _text       the file's bytes.
 * @return true when it was written.
 */
bool
tests_git_write(
    const std::string& _directory,
    const std::string& _name,
    const std::string& _text
);

/**
 * @brief Makes a directory for the test running, under a name that holds what
 *        sh and cmd.exe read for themselves, and keeps git from the machine's
 *        own repositories and system settings while the test runs.
 *
 * @return its path; empty where it could not be made.
 */
std::string
tests_git_make_directory();

/**
 * @brief Makes a directory in a directory.
 *
 * @param[in] _directory  the directory.
 * @param[in] _name       the new one's name.
 * @return true when it was made.
 */
bool
tests_git_make_subdirectory(
    const std::string& _directory,
    const std::string& _name
);

/**
 * @brief Makes a repository as tests_git_make_directory makes a directory, with
 *        settings of its own for all that the tests stand on.
 *
 * @return its work tree's path; empty where it could not be made.
 */
std::string
tests_git_make_repository();


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    The command line (git_tests_command.cpp)
//------------------------------------------------------------------------------
bool
tests_git_quote_for_sh();

bool
tests_git_quote_for_cmd();

bool
tests_git_fits_a_command();

bool
tests_git_compose_command();

bool
tests_git_shell_round_trip();

bool
tests_git_long_output();

// 2.2    What git prints (git_tests_command.cpp)
//------------------------------------------------------------------------------
bool
tests_git_read_fields();

bool
tests_git_read_commits();

// 2.3    The values (git_tests_values.cpp)
//------------------------------------------------------------------------------
bool
tests_git_commit_log();

bool
tests_git_result();

// 2.4    The repository (git_tests_repository.cpp)
//------------------------------------------------------------------------------
bool
tests_git_no_repository();

bool
tests_git_stage();

bool
tests_git_stage_literal();

bool
tests_git_staged_rename();

bool
tests_git_staged_paths();

bool
tests_git_unstage();

bool
tests_git_commit();

bool
tests_git_commit_time();

bool
tests_git_commit_message();

bool
tests_git_commit_refused();

bool
tests_git_settings();

bool
tests_git_log();

bool
tests_git_log_merge();


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
inline
const struct dj_test_module_spec*
tests_git_spec()
{
    static const struct dj_test_case_spec COMMAND[] =
    {
        D_TEST_CASE(tests_git_quote_for_sh,
                    "sh's quoting"),
        D_TEST_CASE(tests_git_quote_for_cmd,
                    "cmd.exe's quoting"),
        D_TEST_CASE(tests_git_fits_a_command,
                    "an argument no command line can hold"),
        D_TEST_CASE(tests_git_compose_command,
                    "a command line, for either shell"),
        D_TEST_CASE_TAGS(tests_git_shell_round_trip,
                         "every argument reaches git as it was given",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_long_output,
                         "an output of many reads, and git's exit code",
                         "requires:git")
    };
    static const struct dj_test_case_spec ANSWERS[] =
    {
        D_TEST_CASE(tests_git_read_fields,
                    "fields of any bytes, a NUL after each"),
        D_TEST_CASE(tests_git_read_commits,
                    "commits, field by field, and what is none")
    };
    static const struct dj_test_case_spec VALUES[] =
    {
        D_TEST_CASE(tests_git_commit_log,
                    "a log's commits, in order"),
        D_TEST_CASE(tests_git_result,
                    "a result that succeeded, and one that did not")
    };
    static const struct dj_test_case_spec REPOSITORY[] =
    {
        D_TEST_CASE_TAGS(tests_git_no_repository,
                         "each operation says that there is no repository",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_stage,
                         "paths of any characters are staged",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_stage_literal,
                         "a path is a name and never a pattern",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_staged_rename,
                         "a renamed file is staged by both its names",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_staged_paths,
                         "what is staged is listed as it is, from the top",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_unstage,
                         "a path is taken out of the index",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_commit,
                         "what is staged is committed",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_commit_time,
                         "a commit's author wrote it when he says",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_commit_message,
                         "a message of any characters, lines and length",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_commit_refused,
                         "a commit git refuses before it reads the message",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_settings,
                         "what a user has git do changes nothing here",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_log,
                         "the history, the newest first",
                         "requires:git"),
        D_TEST_CASE_TAGS(tests_git_log_merge,
                         "a merge and its parents",
                         "requires:git")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "command",
          "git's command line, quoted for the shell that runs it",
          COMMAND,
          D_ARRAY_COUNT(COMMAND) },
        { "answers",
          "what git prints, and how it is read",
          ANSWERS,
          D_ARRAY_COUNT(ANSWERS) },
        { "values",
          "a commit log and a result",
          VALUES,
          D_ARRAY_COUNT(VALUES) },
        { "repository",
          "a repository's operations, on one of the test's own",
          REPOSITORY,
          D_ARRAY_COUNT(REPOSITORY) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "git",
        "cpp/util/git: a work tree through git's command-line client",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_UTIL_GIT_TESTS_HPP
