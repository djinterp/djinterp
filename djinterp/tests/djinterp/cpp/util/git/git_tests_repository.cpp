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
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./git_tests.hpp"  // corresponding header
// std
#include <algorithm>  // std::sort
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
git::signature
an_author()
{
    git::signature author = {};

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
    git::repository&   _tree,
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

    git::repository tree(path);

    D_TEST_EXPECT(!git::repository(path + "-not-there").is_repository());
    D_TEST_EXPECT(!tree.is_repository());
    D_TEST_EXPECT(tree.stage("a").code() == git::status::not_a_repository);
    D_TEST_EXPECT(tree.unstage("a").code() == git::status::not_a_repository);
    D_TEST_EXPECT(tree.commit("a",
                              an_author()).code() ==
                  git::status::not_a_repository);
    D_TEST_EXPECT(tree.log().code() == git::status::not_a_repository);
    D_TEST_EXPECT(tree.staged_paths().empty());
    D_TEST_EXPECT(tree.work_tree() == path);

    return true;
}

/*
tests_git_stage
  Tests the following:
  - a plain name, one that begins as an option does, and one that holds what a
    shell reads for itself are staged and listed
  - a name that is not ASCII is staged, and listed as git writes it
  - a path that is not there is refused, and one no command line can hold,
    whose beginning is there
*/
bool
tests_git_stage()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::repository          tree(path);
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

    names.back() = "\"caf\\303\\251.txt\"";
    std::sort(names.begin(),
              names.end());
    std::sort(staged.begin(),
              staged.end());
    D_TEST_EXPECT(staged == names);

    D_TEST_REQUIRE(tests_git_write(path,
                                   "late.txt",
                                   "text"));
    D_TEST_EXPECT(tree.stage("not there").code() ==
                  git::status::backend_failure);
    D_TEST_EXPECT(tree.stage(std::string("late.txt\0x",
                                         10)).code() ==
                  git::status::backend_failure);
    D_TEST_EXPECT(tree.staged_paths().size() == names.size());

    return true;
}

/*
tests_git_unstage
  Tests the following:
  - before the first commit git has nothing to restore from, and refuses
  - after it, a path staged is staged no more, and its file is as it was
*/
bool
tests_git_unstage()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::repository tree(path);
    std::string     output;

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a b",
                                   "first"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a b")));
    D_TEST_EXPECT(tree.unstage("a b").code() == git::status::backend_failure);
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

    return true;
}

/*
tests_git_commit
  Tests the following:
  - with nothing staged there is nothing to commit, before the first commit and
    after it
  - a commit has the id git gave it, its author and its message; git has them
    too, and a committer of its own
*/
bool
tests_git_commit()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::repository tree(path);

    D_TEST_EXPECT(tree.commit("nothing",
                              an_author()).code() ==
                  git::status::nothing_to_commit);
    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "a"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));

    const git::result<git::commit> made = tree.commit("A subject",
                                                      an_author());

    D_TEST_REQUIRE(static_cast<bool>(made));
    D_TEST_EXPECT(made.value().id.size() >= 40u);
    D_TEST_EXPECT(newest(path,
                         "%H|%an|%ae|%cn|%s") ==
                  made.value().id +
                      "|An O'Author|user@example.com|A Committer|A subject\n");
    D_TEST_EXPECT( (made.value().author.name == "An O'Author")  &&
                   (made.value().message == "A subject")        &&
                   (made.value().parents.empty()) );
    D_TEST_EXPECT(tree.commit("again",
                              an_author()).code() ==
                  git::status::nothing_to_commit);

    return true;
}

/*
tests_git_commit_message
  Tests the following:
  - a message of many lines, which holds what a shell and a C runtime read for
    themselves, reaches git whole
  - so does one longer than either platform's command line
*/
bool
tests_git_commit_message()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::repository   tree(path);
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

    git::repository      tree(path);
    const git::signature nobody = {};
    git::signature       broken = an_author();

    broken.name.push_back('\0');

    D_TEST_REQUIRE(tests_git_write(path,
                                   "a",
                                   "a"));
    D_TEST_REQUIRE(static_cast<bool>(tree.stage("a")));
    D_TEST_EXPECT(tree.commit(std::string(300000,
                                          'x'),
                              nobody).code() ==
                  git::status::backend_failure);
    D_TEST_EXPECT(tree.commit("a",
                              broken).code() ==
                  git::status::backend_failure);
    D_TEST_EXPECT(tree.commit("",
                              an_author()).code() ==
                  git::status::backend_failure);
    D_TEST_EXPECT(tree.staged_paths().size() == 1u);
    D_TEST_EXPECT(newest(path,
                         "%H").empty());

    return true;
}

/*
tests_git_log
  Tests the following:
  - before the first commit git refuses the walk
  - after it, the newest first, each with its id, its author and its message's
    first line, and nothing else
  - as many as were asked for, and all of them for 0
*/
bool
tests_git_log()
{
    const std::string path = tests_git_make_repository();

    D_TEST_REQUIRE(!path.empty());

    git::repository tree(path);

    D_TEST_EXPECT(tree.log().code() == git::status::backend_failure);
    D_TEST_REQUIRE(commit_file(tree,
                               "a",
                               "The first\n\nMore of it."));
    D_TEST_REQUIRE(commit_file(tree,
                               "b",
                               "The \x1F second"));

    const git::result<git::commit_log> all = tree.log();

    D_TEST_REQUIRE(static_cast<bool>(all));
    D_TEST_REQUIRE(all.value().size() == 2u);

    const git::commit& second = all.value().at(0);
    const git::commit& first  = all.value().at(1);

    D_TEST_EXPECT( (second.message == "The \x1F second") &&
                   (first.message == "The first") );
    D_TEST_EXPECT(second.id + "\n" == newest(path,
                                             "%H"));
    D_TEST_EXPECT( (first.author.name == "An O'Author")        &&
                   (first.author.email == "user@example.com")  &&
                   (first.author.when == 0)                    &&
                   (first.committer.name.empty())              &&
                   (first.parents.empty()) );
    D_TEST_EXPECT(tree.log(1).value().size() == 1u);
    D_TEST_EXPECT(tree.log(1).value().front().id == second.id);
    D_TEST_EXPECT(tree.log(5).value().size() == 2u);

    return true;
}

NS_END  // testing
NS_END  // djinterp
