/*******************************************************************************
* djinterp [utility]                                        git_tests_values.cpp
*
* The tests of git.hpp's values: a log of commits, and an operation's result.
* None runs git.
*
*
* requires:  C++14 <--> C++26
* path:      /tests/djinterp/cpp/util/git/git_tests_values.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./git_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/util/git.hpp"  // DCommitLog, DResult


NS_DJINTERP
NS_TESTING

/**
 * @brief A commit with an id and nothing else.
 *
 * @param[in] _id  the id.
 * @return the commit.
 */
static
git::DCommit
commit_named(
    const std::string& _id
)
{
    git::DCommit made = {};

    made.id = _id;

    return made;
}

/*
tests_git_commit_log
  Tests the following:
  - an empty log, and one made of a vector of commits
  - commits added after the last, and found first, by position and in a walk,
    changed in place or read alone
  - a log cleared, and the most one can count
*/
bool
tests_git_commit_log()
{
    git::DCommitLog log;

    D_TEST_EXPECT( (log.empty())      &&
                   (log.size() == 0)  &&
                   (log.begin() == log.end()) );

    log.push_back(commit_named("one"));
    log.push_back(commit_named("two"));
    log.at(1).id += "!";

    const git::DCommitLog& read = log;
    std::string            walked;

    for (const git::DCommit& each : read)
    {
        walked += each.id + ".";
    }

    D_TEST_EXPECT(walked == "one.two!.");
    D_TEST_EXPECT( (!read.empty())               &&
                   (read.size() == 2)            &&
                   (read.front().id == "one")    &&
                   (&log.front() == &log.at(0))  &&
                   (read.at(1).id == "two!") );
    D_TEST_EXPECT( (read.cend() - read.cbegin()) == 2);

    const std::vector<git::DCommit> three(3,
                                          commit_named("same"));

    D_TEST_EXPECT(git::DCommitLog(three).size() == 3);

    log.clear();

    D_TEST_EXPECT(log.empty());
    D_TEST_EXPECT(git::DCommitLog::max_size == static_cast<std::size_t>(-1));

    return true;
}

/*
tests_git_result
  Tests the following:
  - one made of a value converts to true, with its value and its words
  - one made of a status converts to false, with a default value
*/
bool
tests_git_result()
{
    const git::DResult<bool> done(true,
                                  "done");
    const git::DResult<bool> failed(git::DStatus::backend_failure,
                                    "refused");

    D_TEST_EXPECT( (static_cast<bool>(done))          &&
                   (done.code() == git::DStatus::ok)  &&
                   (done.value())                     &&
                   (done.detail() == "done") );
    D_TEST_EXPECT( (!static_cast<bool>(failed))                      &&
                   (failed.code() == git::DStatus::backend_failure)  &&
                   (!failed.value())                                 &&
                   (failed.detail() == "refused") );

    return true;
}

NS_END  // testing
NS_END  // djinterp
