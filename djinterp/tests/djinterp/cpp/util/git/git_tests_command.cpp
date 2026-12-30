/*******************************************************************************
* djinterp [utility]                                       git_tests_command.cpp
*
* The tests of git's command line and of what git prints, and what the other
* tests run git with.
*   This unit includes git.cpp whole, for the file-local functions that write
* the one and read the other, and so is the suite's one copy of the module. Each
* quoting is
* checked by its text on every platform, and the one this platform's shell takes
* by what git says it was given: `git rev-parse --sq-quote` prints its arguments
* back.
*
*
* requires:  C++14 <--> C++26
* path:      /tests/djinterp/cpp/util/git/git_tests_command.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./git_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <ctime>    // std::time_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../src/djinterp/cpp/util/git.cpp"      // the unit, whole
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_create,
                                                             // d_dir_entry_path
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_write_all,
                                                            // d_file_append_all
#include "../../../../../inc/djinterp/modules/test/c/test_probe.h"  // D_TEST_PROBE


NS_DJINTERP
NS_TESTING

/**
 * @brief The question of the probe git: whether git can be run here.
 *
 * @param[out] _why   receives git's version, or that there is none.
 * @param[in]  _size  the room at `_why`.
 * @return true when it can.
 */
static
bool
git_is_here(
    void*,
    char*       _why,
    std::size_t _size
)
{
    std::string version;
    const bool  here = (tests_git_run("",
                                      { "--version" },
                                      version) == 0);

    std::snprintf(_why,
                  _size,
                  "%s",
                  (here) ? version.substr(0,
                                          version.find('\n')).c_str()
                         : "no git the shell can find");

    return here;
}

D_TEST_PROBE(git, git_is_here, nullptr, "git's command-line client")

/**
 * @brief A path to an entry of a directory.
 *
 * @param[in] _directory  the directory.
 * @param[in] _name       the entry's name.
 * @return the path; empty where it is too long.
 */
static
std::string
entry_path(
    const std::string& _directory,
    const std::string& _name
)
{
    char buffer[4096] = "";

    if (!d_dir_entry_path(buffer,
                          sizeof(buffer),
                          _directory.c_str(),
                          _name.c_str()))
    {
        return "";
    }

    return buffer;
}

/**
 * @brief What `git rev-parse --sq-quote` prints for arguments it was given.
 *
 * @param[in] _args  the arguments.
 * @return each in single quotes after a space, a quote or an exclamation mark
 *         behind a backslash outside them, and the line's end.
 */
static
std::string
printed_by_git(
    const std::vector<std::string>& _args
)
{
    std::string printed;

    for (const std::string& argument : _args)
    {
        printed += " '";

        for (const char each : argument)
        {
            // the two git does not leave in its quotes
            if ( (each == '\'') ||
                 (each == '!') )
            {
                printed += "'\\";
                printed += each;
                printed += "'";
            }
            else
            {
                printed += each;
            }
        }

        printed += "'";
    }

    return (printed + "\n");
}

/*
tests_git_run
  The module's own functions, which repository keeps to itself.
*/
int
tests_git_run(
    const std::string&              _directory,
    const std::vector<std::string>& _args,
    std::string&                    _output
)
{
    std::string command;

    _output.clear();

    if (!git::internal::compose_command(_directory,
                                        _args,
                                        git::internal::shell_is_cmd,
                                        command))
    {
        return -1;
    }

    // git's complaints would go to the terminal
    command += (git::internal::shell_is_cmd) ? " 2>NUL"
                                             : " 2>/dev/null";

    return git::internal::read_command(command,
                                       _output);
}

/*
tests_git_write
  By c/filesys, which takes a name in UTF-8 on Windows too.
*/
bool
tests_git_write(
    const std::string& _directory,
    const std::string& _name,
    const std::string& _text
)
{
    return (d_file_write_all(entry_path(_directory,
                                        _name).c_str(),
                             _text.data(),
                             _text.size()) == 0);
}

/*
tests_git_make_directory
  In the test's own directory, which DTest removes. git looks no higher than
that one for a repository, and at none that the environment names.
*/
std::string
tests_git_make_directory()
{
    const char* const root = d_test_temp_dir();

    if ( (root == nullptr)          ||
         (!d_test_setenv("GIT_CEILING_DIRECTORIES",
                         root))     ||
         (!d_test_setenv("GIT_CONFIG_NOSYSTEM",
                         "1"))      ||
         (!d_test_setenv("GIT_DIR",
                         nullptr))  ||
         (!d_test_setenv("GIT_WORK_TREE",
                         nullptr))  ||
         (!d_test_setenv("GIT_INDEX_FILE",
                         nullptr)) )
    {
        return "";
    }

    const std::string path =
        entry_path(root,
                   "it's 100% of %PATH% & $HOME (a;b,c=d) ^e `f`!");

    return (d_dir_create(path.c_str(),
                         0700u) == 0) ? path : "";
}

/*
tests_git_make_subdirectory
  By c/filesys, as the directory itself.
*/
bool
tests_git_make_subdirectory(
    const std::string& _directory,
    const std::string& _name
)
{
    return (d_dir_create(entry_path(_directory,
                                    _name).c_str(),
                         0700u) == 0);
}

/*
tests_git_make_repository
  The settings are the repository's, which win over the user's: who commits, no
signature, no hook, no line's end changed, and a path out of the ordinary
written as git writes one by default.
*/
std::string
tests_git_make_repository()
{
    static const char SETTINGS[] =
        "[user]\n"
        "    name = A Committer\n"
        "    email = user@example.com\n"
        "[commit]\n"
        "    gpgsign = false\n"
        "[core]\n"
        "    autocrlf = false\n"
        "    hooksPath = no-hooks\n"
        "    quotePath = true\n";

    const std::string path = tests_git_make_directory();
    std::string       output;

    if ( (path.empty())                ||
         (tests_git_run(path,
                        { "init", "-q" },
                        output) != 0)  ||
         (d_file_append_all(entry_path(entry_path(path,
                                                  ".git"),
                                       "config").c_str(),
                            SETTINGS,
                            sizeof(SETTINGS) - 1) != 0) )
    {
        return "";
    }

    return path;
}

/*
tests_git_quote_for_sh
  Tests the following:
  - a word, a blank, and nothing at all, each in single quotes
  - a quote of the argument's own, first, last and alone
  - what sh reads for itself elsewhere, a line's end among it, left as it is
*/
bool
tests_git_quote_for_sh()
{
    D_TEST_EXPECT(git::internal::quote_for_sh("word") == "'word'");
    D_TEST_EXPECT(git::internal::quote_for_sh("two words") == "'two words'");
    D_TEST_EXPECT(git::internal::quote_for_sh("") == "''");
    D_TEST_EXPECT(git::internal::quote_for_sh("it's") == "'it'\\''s'");
    D_TEST_EXPECT(git::internal::quote_for_sh("'") == "''\\'''");
    D_TEST_EXPECT(git::internal::quote_for_sh("'a'") == "''\\''a'\\'''");
    D_TEST_EXPECT(git::internal::quote_for_sh("$HOME `x` \\ \"\n") ==
                  "'$HOME `x` \\ \"\n'");

    return true;
}

/*
tests_git_quote_for_cmd
  Tests the following:
  - every character behind a caret, the quotes around them too
  - a variable's name never whole between its percent signs
  - a quote of the argument's own behind a backslash, the backslashes before it
    doubled, and those before the last quote; any other backslash left alone
  - a character of several bytes behind one caret
*/
bool
tests_git_quote_for_cmd()
{
    D_TEST_EXPECT(git::internal::quote_for_cmd("word") ==
                  "^\"^w^o^r^d^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("") == "^\"^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("a b&c") ==
                  "^\"^a^ ^b^&^c^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("%A%") ==
                  "^\"^%^A^%^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("^") == "^\"^^^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("a\"b") ==
                  "^\"^a^\\^\"^b^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("a\\\"b") ==
                  "^\"^a^\\^\\^\\^\"^b^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("a\\b\\") ==
                  "^\"^a^\\^b^\\^\\^\"");
    D_TEST_EXPECT(git::internal::quote_for_cmd("\xC3\xA9\xE2\x82\xAC") ==
                  "^\"^\xC3\xA9^\xE2\x82\xAC^\"");

    return true;
}

/*
tests_git_fits_a_command
  Tests the following:
  - a NUL fits neither shell's line, wherever it stands
  - a line's end, or half of one, fits sh's and not cmd.exe's
  - anything else fits both
*/
bool
tests_git_fits_a_command()
{
    const std::string nul("a\0b",
                          3);

    D_TEST_EXPECT(!git::internal::fits_a_command(nul,
                                                 false));
    D_TEST_EXPECT(!git::internal::fits_a_command(nul,
                                                 true));
    D_TEST_EXPECT(git::internal::fits_a_command("a\nb",
                                                false));
    D_TEST_EXPECT(!git::internal::fits_a_command("a\nb",
                                                 true));
    D_TEST_EXPECT(git::internal::fits_a_command("a\r",
                                                false));
    D_TEST_EXPECT(!git::internal::fits_a_command("a\r",
                                                 true));
    D_TEST_EXPECT(git::internal::fits_a_command("",
                                                true));
    D_TEST_EXPECT(git::internal::fits_a_command("%\"'^\t\\",
                                                true));

    return true;
}

/*
tests_git_compose_command
  Tests the following:
  - git, the work tree, and each argument, quoted for the shell named
  - a line that cannot hold the work tree, or an argument, is not written
*/
bool
tests_git_compose_command()
{
    std::string command;

    D_TEST_EXPECT(git::internal::compose_command("a b",
                                                 { "log", "it's" },
                                                 false,
                                                 command));
    D_TEST_EXPECT(command == "git '-C' 'a b' 'log' 'it'\\''s'");
    D_TEST_EXPECT(git::internal::compose_command("",
                                                 { "log" },
                                                 true,
                                                 command));
    D_TEST_EXPECT(command == "git ^\"^-^C^\" ^\"^\" ^\"^l^o^g^\"");
    D_TEST_EXPECT(!git::internal::compose_command("a\nb",
                                                  { "log" },
                                                  true,
                                                  command));
    D_TEST_EXPECT(!git::internal::compose_command("",
                                                  { "add",
                                                    std::string(1,
                                                                '\0') },
                                                  false,
                                                  command));

    return true;
}

/*
tests_git_shell_round_trip
  Tests the following:
  - what either shell reads for itself, a program's C runtime too, reaches git
    as it was given, through the shell this platform has
  - so does every printing character, a tab, and text that is not ASCII
*/
bool
tests_git_shell_round_trip()
{
    std::vector<std::string> args = { "",
                                      " ",
                                      "it's",
                                      "say \"hi\"",
                                      "%PATH%",
                                      "%PATH:~0,3%",
                                      "100%",
                                      "$HOME $(echo x) `echo x`",
                                      "a&b|c<d>e;f",
                                      "(a) {b} [c]",
                                      "^a^^",
                                      "!PATH!",
                                      "*.c ?",
                                      "ends in \\",
                                      "\\\\server\\share\\",
                                      "a\\\"b\\\\\"c",
                                      "a\tb",
                                      "~ # = , @",
                                      "caf\xC3\xA9 \xE2\x82\xAC" };
    std::string              all;
    std::string              output;

    for (char each = ' '; each <= '~'; ++each)
    {
        all += each;
    }

    args.push_back(all);

    std::vector<std::string> asked = { "rev-parse", "--sq-quote" };

    asked.insert(asked.end(),
                 args.begin(),
                 args.end());
    D_TEST_REQUIRE(tests_git_run("",
                                 asked,
                                 output) == 0);
    D_TEST_EXPECT(output == printed_by_git(args));

    return true;
}

/*
tests_git_long_output
  Tests the following:
  - an output longer than one read is read whole
  - a refusal's exit code is git's, 128, and not what the platform waits with
*/
bool
tests_git_long_output()
{
    const std::string marks(1500,
                            '!');
    std::string       output;

    D_TEST_REQUIRE(tests_git_run("",
                                 { "rev-parse", "--sq-quote", marks },
                                 output) == 0);
    D_TEST_EXPECT(output.size() > 4096u);
    D_TEST_EXPECT(output == printed_by_git({ marks }));

    const std::string directory = tests_git_make_directory();

    D_TEST_REQUIRE(!directory.empty());
    D_TEST_EXPECT(tests_git_run(directory,
                                { "rev-parse", "--git-dir" },
                                output) == 128);

    return true;
}

/*
tests_git_read_fields
  Tests the following:
  - no output is no field, and two NULs one after the other hold an empty one
  - a field holds a line's end, a quote and a backslash as it holds any byte
  - one without its NUL is not whole; those before it are read
*/
bool
tests_git_read_fields()
{
    static const char PRINTED[] = "a b\0" "\0" "\"\\\n\xE9\0";

    const std::string        output(PRINTED,
                                    sizeof(PRINTED) - 1);
    std::vector<std::string> fields(1,
                                    "stale");

    D_TEST_EXPECT(git::internal::read_fields("",
                                             fields));
    D_TEST_EXPECT(fields.empty());
    D_TEST_EXPECT(git::internal::read_fields(output,
                                             fields));
    D_TEST_EXPECT(fields ==
                  std::vector<std::string>({ "a b", "", "\"\\\n\xE9" }));
    D_TEST_EXPECT(!git::internal::read_fields(output + "c",
                                              fields));
    D_TEST_EXPECT(fields.size() == 3u);

    return true;
}

/*
tests_git_read_commits
  Tests the following:
  - no output is no commit
  - two commits, each field its own; a message keeps every line's end but one
  - a time git does not know is 0
  - an output cut short anywhere is not read as commits
*/
bool
tests_git_read_commits()
{
    static const char FIRST[]  =
        "a1\0" "b2 c3 d4\0" "An O'Author\0" "a@b\0" "1234567890\0"
        "Another\0" "\0" "\0" "one\n\ntwo\n\n\0";
    static const char SECOND[] =
        "e5\0" "\0" "\0" "\0" "0\0" "\0" "\0" "5\0" "\0";

    const std::string first(FIRST,
                            sizeof(FIRST) - 1);
    const std::string second(SECOND,
                             sizeof(SECOND) - 1);
    git::DCommitLog   none;
    git::DCommitLog   both;

    D_TEST_EXPECT(git::internal::read_commits("",
                                              none));
    D_TEST_EXPECT(none.empty());
    D_TEST_REQUIRE(git::internal::read_commits(first + second,
                                               both));
    D_TEST_REQUIRE(both.size() == 2u);

    const git::DCommit& one = both.at(0);
    const git::DCommit& two = both.at(1);

    D_TEST_EXPECT( (one.id == "a1")                                  &&
                   (one.parents ==
                    std::vector<std::string>({ "b2", "c3", "d4" }))  &&
                   (one.author.name == "An O'Author")                &&
                   (one.author.email == "a@b")                       &&
                   (one.author.when == static_cast<std::time_t>(1234567890)) );
    D_TEST_EXPECT( (one.committer.name == "Another")  &&
                   (one.committer.email.empty())      &&
                   (one.committer.when == 0)          &&
                   (one.message == "one\n\ntwo\n") );
    D_TEST_EXPECT( (two.id == "e5")           &&
                   (two.parents.empty())      &&
                   (two.committer.when == 5)  &&
                   (two.message.empty()) );

    for (std::size_t size = 1; size < first.size(); ++size)
    {
        git::DCommitLog cut;

        D_TEST_EXPECT(!git::internal::read_commits(first.substr(0,
                                                                size),
                                                   cut));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
