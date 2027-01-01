/*******************************************************************************
* djinterp [utility]                                    git_tests_repository.cpp
*
* The tests of git.hpp's repository, each on a work tree of its own that holds
* what the test puts there, and each against what git itself says after.
*
*
* requires:  C++14 <--> C++26
* path:      /tests/djinterp/cpp/util/git/git_tests_repository.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./git_tests.hpp"  // corresponding header
// std
#include <algorithm>  // std::sort
#include <ctime>      // std::time_t
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/util/git.hpp"  // the module tested


NS_DJINTERP
NS_TESTING

/**
 * @brief The author the tests commit as, who is not the committer.
 *
 * @return the author.
 */
static
git::DSignature
an_author()
{
    git::DSignature author = {};

    author.name  = "An O'Author";
    author.email = "user@example.com";

    return author;
}

/**
 * @brief What git's log says of the newest commit.
 *
 * @param[in] _tree    the work tree's path.
 * @param[in] _format  what to say, in git's format.
 * @return its words; empty where there is no commit.
 */
static
std::string
newest(
    const std::string& _tree,
    const std::string& _format
)
{
    std::string said;

    (void)tests_git_run(_tree,
                        { "log", "-1", "--pretty=tformat:" + _format },
                        said);

    return said;
}

/**
 * @brief Writes a file, stages it and commits it.
 *
 * @param[in,out] _tree     the repository.
 * @param[in]     _name     the file's name, which is its text as well.
 * @param[in]     _message  the commit's message.
 * @return true when it was committed.
 */
static
bool
commit_file(
    git::DRepository&  _tree,
    const std::string& _name,
    const std::string& _message
)
{
    return ( (tests_git_write(_tree.work_tree(),
                              _name,
                              _name))                 &&
             (static_cast<bool>(_tree.stage(_name)))  &&
             (static_cast<bool>(_tree.commit(_message,
                                             an_author()))) );
}

/**
 * @brief The commits of a log, the newest first.
 *
 * @param[in] _tree  the repository.
 * @return them; none where git refused.
 */
static
std::vector<git::DCommit>
history(
    const git::DRepository& _tree
)
{
    const git::DCommitLog log = _tree.log().value();

    return std::vector<git::DCommit>(log.begin(),
                                     log.end());
}

/*
tests_git_no_repository
  Tests the following:
  - a directory in no repository, and a path that is not there, are none
  - each operation says so, and nothing is staged there
*/
bool
tests_git_no_repository()
{
    const std::string path = tests_git_make_directory();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);

    D_TEST_EXPECT(!git::DRepository(path + "-not-there").is_repository());
    D_TEST_EXPECT(!tree.is_repository());
    D_TEST_EXPECT(tree.stage("a").code() == git::DStatus::not_a_repository);
    D_TEST_EXPECT(tree.unstage("a").code() == git::DStatus::not_a_repository);
    D_TEST_EXPECT(tree.commit("a",
                              an_author()).code() ==
                  git::DStatus::not_a_repository);
    D_TEST_EXPECT(tree.log().code() == git::DStatus::not_a_repository);
    D_TEST_EXPECT(tree.staged_paths().empty());
    D_TEST_EXPECT(tree.work_tree() == path);

    return true;
}

/*
tests_git_stage
  Tests the following:
  - a plain name, one that begins as an option does, one that holds what a
    shell reads for itself and one that is not ASCII are staged, and listed as
    they are
  - a path that is not there is said to be so; one that git ignores is refused,
    and one no command line can hold, whose beginning is there
*/
bool
tests_git_stage()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository         tree(path);
    std::vector<std::string> names = { "plain.txt",
                                       "-n",
                                       "it's 5% & %PATH% (x) ^ $HOME `y`!",
                                       "caf\xC3\xA9.txt" };

    D_TEST_EXPECT(tree.is_repository());
    D_TEST_EXPECT(tree.staged_paths().empty());

    for (const std::string& name : names)
    {
        D_TEST_REQUIRE(tests_git_write(path,
                                       name,
                                       "text"));
        D_TEST_EXPECT(static_cast<bool>(tree.stage(name)));
    }

    std::vector<std::string> staged = tree.staged_paths();

    std::sort(names.begin(),
              names.end());
    std::sort(staged.begin(),
              staged.end());
    D_TEST_EXPECT(staged == names);

    D_TEST_REQUIRE(tests_git_write(path,
                                   "late.txt",
                                   "text"));
    D_TEST_REQUIRE(tests_git_write(path,
                                   ".gitignore",
                                   "*.skip\n"));
    D_TEST_REQUIRE(tests_git_write(path,
                                   "a.skip",
                                   "text"));
    D_TEST_EXPECT(tree.stage("not there").code() ==
                  git::DStatus::path_not_found);
    D_TEST_EXPECT(tree.stage("a.skip").code() == git::DStatus::backend_failure);
    D_TEST_EXPECT(tree.stage(std::string("late.txt\0x",
                                         10)).code() ==
                  git::DStatus::backend_failure);
    D_TEST_EXPECT(tree.staged_paths().size() == names.size());

    return true;
}

/*
tests_git_stage_literal
  Tests the following:
  - a path with brackets is a name: a file that they would match as a pattern is
    neither staged with it nor taken back with it
  - one that is not there is said to be so, though it would match as a pattern
*/
bool
tests_git_stage_literal()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);
    std::string      output;

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a[1].txt",
                                   "text"));
    D_TEST_REQUIRE(tests_git_write(path,
                                   "a1.txt",
                                   "text"));
    D_TEST_EXPECT(static_cast<bool>(tree.stage("a[1].txt")));
    D_TEST_EXPECT(tree.staged_paths() ==
                  std::vector<std::string>(1,
                                           "a[1].txt"));
    D_TEST_EXPECT(tree.stage("a[!2].txt").code() ==
                  git::DStatus::path_not_found);
    D_TEST_REQUIRE(static_cast<bool>(tree.commit("first",
                                                 an_author())));

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a[1].txt",
                                   "more"));
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "add", "-A" },
                                 output) == 0);
    D_TEST_EXPECT(static_cast<bool>(tree.unstage("a[1].txt")));
    D_TEST_EXPECT(tree.staged_paths() ==
                  std::vector<std::string>(1,
                                           "a1.txt"));
    D_TEST_EXPECT(tree.unstage("a[!2].txt").code() ==
                  git::DStatus::path_not_found);

    return true;
}

/*
tests_git_staged_rename
  Tests the following:
  - a file that was renamed is staged by both its names
  - with both taken back, nothing is staged
*/
bool
tests_git_staged_rename()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);
    std::string      output;

    D_TEST_REQUIRE(commit_file(tree,
                               "old",
                               "first"));
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "mv", "old", "new" },
                                 output) == 0);

    const std::vector<std::string> staged = tree.staged_paths();

    D_TEST_REQUIRE(staged ==
                   std::vector<std::string>({ "new", "old" }));

    for (const std::string& each : staged)
    {
        D_TEST_EXPECT(static_cast<bool>(tree.unstage(each)));
    }

    D_TEST_EXPECT(tree.staged_paths().empty());

    return true;
}

/*
tests_git_staged_paths
  Tests the following:
  - a repository made of a directory in the work tree lists what is staged
    beside it as well, each path from the top, whatever the user's diff.relative
    says, and though his diff.orderFile is not there
  - each path listed is one the repository takes back
  - one beside it whose removal is staged, and which git will not take back
    while another git holds the index, is not said to be missing
*/
bool
tests_git_staged_paths()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());
    D_TEST_REQUIRE(tests_git_make_subdirectory(path,
                                               "in"));

    git::DRepository tree(path);
    git::DRepository in(path + "/in");
    std::string      output;

    D_TEST_REQUIRE(commit_file(tree,
                               "a",
                               "first"));
    D_TEST_REQUIRE(tests_git_write(path,
                                   "\xE2\x82\xAC 1",
                                   "text"));
    D_TEST_REQUIRE(tests_git_write(path + "/in",
                                   "caf\xC3\xA9",
                                   "text"));
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "config", "diff.relative", "true" },
                                 output) == 0);
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "config", "diff.orderFile", "missing" },
                                 output) == 0);
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "add", "-A" },
                                 output) == 0);

    const std::vector<std::string> staged = in.staged_paths();

    D_TEST_REQUIRE(staged.size() == 2u);
    D_TEST_EXPECT(staged.at(0) == "in/caf\xC3\xA9");
    D_TEST_EXPECT(staged.at(1) == "\xE2\x82\xAC 1");
    D_TEST_EXPECT(tree.staged_paths() == staged);

    for (const std::string& each : staged)
    {
        D_TEST_EXPECT(static_cast<bool>(tree.unstage(each)));
    }

    D_TEST_EXPECT(tree.staged_paths().empty());

    D_TEST_REQUIRE(tests_git_run(path,
                                 { "rm", "-q", "--cached", "a" },
                                 output) == 0);
    D_TEST_REQUIRE(tests_git_write(path + "/.git",
                                   "index.lock",
                                   "text"));
    D_TEST_EXPECT(in.unstage("../a").code() == git::DStatus::backend_failure);
    D_TEST_EXPECT(in.unstage("../b").code() == git::DStatus::path_not_found);

    return true;
}

/*
tests_git_unstage
  Tests the following:
  - before the first commit git has nothing to restore from, and refuses
  - after it, a path staged is staged no more, and its file is as it was
  - so is a removal, whose path the index no longer has
  - a path that neither the index nor the last commit has is said to be missing,
    before that commit as well, though its file is there
*/
bool
tests_git_unstage()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);
    std::string      output;

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a b",
                                   "first"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a b")));
    D_TEST_EXPECT(tree.unstage("a b").code() == git::DStatus::backend_failure);
    D_TEST_EXPECT(tree.unstage("c").code() == git::DStatus::path_not_found);
    D_TEST_REQUIRE(static_cast<bool>(tree.commit("first",
                                                 an_author())));
    D_TEST_REQUIRE(tests_git_write(path,
                                   "a b",
                                   "second"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a b")));
    D_TEST_EXPECT(tree.staged_paths().size() == 1u);
    D_TEST_EXPECT(static_cast<bool>(tree.unstage("a b")));
    D_TEST_EXPECT(tree.staged_paths().empty());
    D_TEST_EXPECT(tests_git_run(path,
                                { "diff", "--name-only" },
                                output) == 0);
    D_TEST_EXPECT(output == "a b\n");

    D_TEST_REQUIRE(tests_git_run(path,
                                 { "rm", "-q", "--cached", "a b" },
                                 output) == 0);
    D_TEST_EXPECT(tree.staged_paths().size() == 1u);
    D_TEST_EXPECT(static_cast<bool>(tree.unstage("a b")));
    D_TEST_EXPECT(tree.staged_paths().empty());

    D_TEST_REQUIRE(tests_git_write(path,
                                   "c",
                                   "text"));
    D_TEST_EXPECT(tree.unstage("c").code() == git::DStatus::path_not_found);

    return true;
}

/*
tests_git_commit
  Tests the following:
  - with nothing staged there is nothing to commit, before the first commit and
    after it
  - a commit has the id git gave it, its author, the committer git has of its
    own, and its message; it has no parent, and the next one has it
  - an author without a time wrote it when it was committed
*/
bool
tests_git_commit()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);

    D_TEST_EXPECT(tree.commit("nothing",
                              an_author()).code() ==
                  git::DStatus::nothing_to_commit);
    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "a"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));

    const git::DResult<git::DCommit> made = tree.commit("A subject",
                                                        an_author());

    D_TEST_REQUIRE(static_cast<bool>(made));
    D_TEST_EXPECT(made.value().id.size() >= 40u);
    D_TEST_EXPECT(newest(path,
                         "%H|%an|%ae|%cn|%s") ==
                  made.value().id +
                      "|An O'Author|user@example.com|A Committer|A subject\n");
    D_TEST_EXPECT( (made.value().author.name == "An O'Author")           &&
                   (made.value().author.email == "user@example.com")     &&
                   (made.value().committer.name == "A Committer")        &&
                   (made.value().committer.email == "user@example.com")  &&
                   (made.value().message == "A subject")                 &&
                   (made.value().parents.empty()) );
    D_TEST_EXPECT( (made.value().committer.when > 1700000000) &&
                   (made.value().author.when ==
                    made.value().committer.when) );
    D_TEST_EXPECT(tree.commit("again",
                              an_author()).code() ==
                  git::DStatus::nothing_to_commit);

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "b"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));

    const git::DResult<git::DCommit> next = tree.commit("Another",
                                                        an_author());

    D_TEST_REQUIRE(next.value().parents.size() == 1u);
    D_TEST_EXPECT(next.value().parents.front() == made.value().id);

    return true;
}

/*
tests_git_commit_time
  Tests the following:
  - the author's time is recorded, in UTC, and returned; the committer's is the
    time git ran at
  - so is one too small to be told from a year or a day without its mark
  - a time before 1970 is refused, and what was staged is staged still
*/
bool
tests_git_commit_time()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);
    git::DSignature  author = an_author();

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "a"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));

    author.when = static_cast<std::time_t>(-86400);
    D_TEST_EXPECT(tree.commit("early",
                              author).code() ==
                  git::DStatus::backend_failure);
    D_TEST_EXPECT(tree.staged_paths().size() == 1u);

    author.when = static_cast<std::time_t>(1234567890);

    const git::DResult<git::DCommit> made = tree.commit("in 2009",
                                                        author);

    D_TEST_REQUIRE(static_cast<bool>(made));
    D_TEST_EXPECT(made.value().author.when == author.when);
    D_TEST_EXPECT(made.value().committer.when > 1700000000);
    D_TEST_EXPECT(newest(path,
                         "%ai") == "2009-02-13 23:31:30 +0000\n");

    author.when = static_cast<std::time_t>(7);
    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "b"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));
    D_TEST_EXPECT(tree.commit("in 1970",
                              author).value().author.when == author.when);
    D_TEST_EXPECT(newest(path,
                         "%ai") == "1970-01-01 00:00:07 +0000\n");

    return true;
}

/*
tests_git_commit_message
  Tests the following:
  - a message of many lines, which holds what a shell and a C runtime read for
    themselves, reaches git whole
  - so does one longer than either platform's command line
  - one that git tidies is returned as git has it
*/
bool
tests_git_commit_message()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository  tree(path);
    const std::string awkward =
        "It's \"100%\" of %PATH% & $HOME `x` ^ | < > (y)\n"
        "\n"
        "-F is no option here, # begins no comment,\n"
        "\tand a line may end in a backslash \\\n"
        "caf\xC3\xA9 \xE2\x82\xAC";
    std::string       lines   = "A long one\n\n";

    for (int each = 0; each < 4000; ++each)
    {
        lines += "The quick brown fox jumps over the lazy dog, again.\n";
    }

    D_TEST_REQUIRE(commit_file(tree,
                               "a",
                               awkward));
    D_TEST_EXPECT(newest(path,
                         "%B") == awkward + "\n\n");
    D_TEST_REQUIRE(commit_file(tree,
                               "b",
                               lines));
    D_TEST_EXPECT(newest(path,
                         "%B") == lines + "\n");

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "again"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));
    D_TEST_EXPECT(tree.commit("\nA subject  \n\n\n\nand more\t\n\n",
                              an_author()).value().message ==
                  "A subject\n\nand more");

    return true;
}

/*
tests_git_commit_refused
  Tests the following:
  - an author git refuses, which it does before it reads the message, fails the
    commit and nothing more, though the message is longer than a pipe holds
  - so does an author no command line can hold, and an empty message
  - what was staged is staged still
*/
bool
tests_git_commit_refused()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository      tree(path);
    const git::DSignature nobody = {};
    git::DSignature       broken = an_author();

    broken.name.push_back('\0');

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "a"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));
    D_TEST_EXPECT(tree.commit(std::string(300000,
                                          'x'),
                              nobody).code() ==
                  git::DStatus::backend_failure);
    D_TEST_EXPECT(tree.commit("a",
                              broken).code() ==
                  git::DStatus::backend_failure);
    D_TEST_EXPECT(tree.commit("",
                              an_author()).code() ==
                  git::DStatus::backend_failure);
    D_TEST_EXPECT(tree.staged_paths().size() == 1u);
    D_TEST_EXPECT(newest(path,
                         "%H").empty());

    return true;
}

/*
tests_git_settings
  Tests the following:
  - a message keeps its lines that begin with #, and those after the line git
    ends one with in an editor, and is UTF-8 in the commit and from it, whatever
    the user has git do with messages
  - a submodule that is staged is listed and committed, though the user has git
    leave submodules out
*/
bool
tests_git_settings()
{
    static const char* const SETTINGS[][2] =
    {
        { "commit.cleanup",         "strip" },
        { "commit.verbose",         "true" },
        { "i18n.commitEncoding",    "ISO-8859-1" },
        { "i18n.logOutputEncoding", "ISO-8859-1" },
        { "diff.ignoreSubmodules",  "all" }
    };

    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository  tree(path);
    const std::string message = "caf\xC3\xA9\n\n#12 is mended\n"
                                "# ------------------------ >8 "
                                "------------------------\nand more";
    std::string       output;

    D_TEST_REQUIRE(commit_file(tree,
                               "a",
                               "first"));

    for (const char* const (&setting)[2] : SETTINGS)
    {
        D_TEST_REQUIRE(tests_git_run(path,
                                     { "config", setting[0], setting[1] },
                                     output) == 0);
    }

    // a submodule in the index is a commit's id, whether it is there or not
    const std::string link = "160000," + history(tree).front().id + ",sub";

    D_TEST_REQUIRE(tests_git_run(path,
                                 { "update-index", "--add", "--cacheinfo",
                                   link },
                                 output) == 0);
    D_TEST_EXPECT(tree.staged_paths() ==
                  std::vector<std::string>(1,
                                           "sub"));

    const git::DResult<git::DCommit> made = tree.commit(message,
                                                        an_author());

    D_TEST_REQUIRE(static_cast<bool>(made));
    D_TEST_EXPECT(made.value().message == message);
    D_TEST_EXPECT(history(tree).front().message == message);
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "cat-file", "commit", "HEAD" },
                                 output) == 0);
    D_TEST_EXPECT(output.find("\nencoding ") == std::string::npos);
    D_TEST_EXPECT(output.find("\n\n" + message + "\n") != std::string::npos);

    return true;
}

/*
tests_git_log
  Tests the following:
  - before the first commit git refuses the walk
  - after it, the newest first, each with its id, its parent, who wrote and who
    recorded it and when, and the whole of its message
  - as many as were asked for, and all of them for 0
*/
bool
tests_git_log()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);

    D_TEST_EXPECT(tree.log().code() == git::DStatus::backend_failure);
    D_TEST_REQUIRE(commit_file(tree,
                               "a",
                               "The first\n\nMore of it."));
    D_TEST_REQUIRE(commit_file(tree,
                               "b",
                               "The \x1F second"));

    const git::DResult<git::DCommitLog> all = tree.log();

    D_TEST_REQUIRE(static_cast<bool>(all));
    D_TEST_REQUIRE(all.value().size() == 2u);

    const git::DCommit& second = all.value().at(0);
    const git::DCommit& first  = all.value().at(1);

    D_TEST_EXPECT( (second.message == "The \x1F second") &&
                   (first.message == "The first\n\nMore of it.") );
    D_TEST_EXPECT(second.id + "\n" == newest(path,
                                             "%H"));
    D_TEST_EXPECT(first.parents.empty());
    D_TEST_EXPECT(second.parents == std::vector<std::string>(1,
                                                             first.id));
    D_TEST_EXPECT( (first.author.name == "An O'Author")        &&
                   (first.author.email == "user@example.com")  &&
                   (first.committer.name == "A Committer")     &&
                   (first.committer.email == "user@example.com") );
    D_TEST_EXPECT( (first.committer.when > 1700000000)          &&
                   (first.author.when == first.committer.when)  &&
                   (second.committer.when >= first.committer.when) );
    D_TEST_EXPECT(tree.log(1).value().size() == 1u);
    D_TEST_EXPECT(tree.log(1).value().front().id == second.id);
    D_TEST_EXPECT(tree.log(5).value().size() == 2u);

    return true;
}

/*
tests_git_log_merge
  Tests the following:
  - a merge has both its parents, the branch it was made on first
  - a commit with an empty message, which another client may make, is whole
*/
bool
tests_git_log_merge()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::DRepository tree(path);
    std::string      output;

    D_TEST_REQUIRE(commit_file(tree,
                               "a",
                               "root"));
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "checkout", "-q", "-b", "side" },
                                 output) == 0);
    D_TEST_REQUIRE(commit_file(tree,
                               "b",
                               "beside"));
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "checkout", "-q", "-" },
                                 output) == 0);
    D_TEST_REQUIRE(commit_file(tree,
                               "c",
                               "ahead"));

    const std::string ahead = history(tree).front().id;

    D_TEST_REQUIRE(tests_git_run(path,
                                 { "merge", "-q", "-m", "joined", "side" },
                                 output) == 0);
    D_TEST_REQUIRE(tests_git_run(path,
                                 { "commit", "-q", "--allow-empty",
                                   "--allow-empty-message", "-m", "" },
                                 output) == 0);

    const std::vector<git::DCommit> all = history(tree);

    D_TEST_REQUIRE(all.size() == 5u);
    D_TEST_EXPECT( (all.at(0).message.empty()) &&
                   (all.at(0).parents == std::vector<std::string>(
                                             1,
                                             all.at(1).id)) );
    D_TEST_REQUIRE(all.at(1).parents.size() == 2u);
    D_TEST_EXPECT( (all.at(1).message == "joined")     &&
                   (all.at(1).parents.at(0) == ahead)  &&
                   (all.at(1).parents.at(1) != ahead) );
    D_TEST_EXPECT( (all.at(4).message == "root") &&
                   (all.at(4).parents.empty()) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
