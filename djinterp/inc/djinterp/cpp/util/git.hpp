/*******************************************************************************
* djinterp [utility]                                                     git.hpp
*
* A git work tree, through the git command-line client.
*   A repository stages and unstages paths, commits what is staged and walks
* the history, each by running git and waiting for it; a result says what an
* operation came to, a commit describes one commit, and a commit_log holds
* those a walk returned.
*   Every argument reaches git as it was given, whatever characters it holds: it
* is quoted for the shell that runs the command, sh or, on Windows, cmd.exe, and
* a commit's message goes to git's input, so a message may have as many lines as
* it likes. An argument no command line can hold, one with a NUL or, on Windows,
* with the end of a line, fails its operation, and git is not run.
*   git is whichever the shell finds: the PATH's, and on Windows one in the
* current directory before that.
*   The repository reaches git by two private members, m_run and m_feed, so that
* another backend, libgit2 say, can take their place behind the same interface.
*
* HOW TO USE
* ----------
*   Make a repository of a work tree's path and ask it. A result converts to
* true where the operation succeeded, and says why where it did not:
*
*     djinterp::git::repository tree("path/to/tree");
*
*     if (!tree.stage("notes.txt"))
*     {
*         return false;
*     }
*
*   The definitions are in git.cpp, in the library djinterp_cpp.
*
* OPTIONS
* -------
*   The work tree a repository is made of, and the most commits a walk returns.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. A build without pipes, where
* D_FILE_PIPE_IS_AVAILABLE is 0 (config/c/filesys/cfg_file_pipe.h), cannot run
* git, and every operation fails as though it were not installed.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/git.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMES
    -----
    1.  The module's namespace
         1.  D_KEYWORD_GIT
         2.  NS_GIT
2.  VALUE TYPES
    -----------
    1.  A commit and its parts
         1.  object_id
         2.  signature
         3.  commit
3.  COMMIT LOG
    ----------
    1.  The container
         1.  commit_log
4.  RESULTS
    -------
    1.  What an operation came to
         1.  status
         2.  result
5.  REPOSITORY
    ----------
    1.  The facade
         1.  repository
*/

#ifndef DJINTERP_UTIL_GIT_HPP
#define DJINTERP_UTIL_GIT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t, std::ptrdiff_t
#include <ctime>    // std::time_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../djinterp.hpp"  // framework root


//==============================================================================
// 1.  NAMES
//==============================================================================

// 1.1    The module's namespace
//------------------------------------------------------------------------------
// 1.1.1
// D_KEYWORD_GIT
//   keyword: resolves to `git`.
#ifndef D_KEYWORD_GIT
    #define D_KEYWORD_GIT git
#endif  // D_KEYWORD_GIT

// 1.1.2
// NS_GIT
//   namespace: opens `git`, which holds this module's types.
#ifndef NS_GIT
    #define NS_GIT D_NAMESPACE(D_KEYWORD_GIT)
#endif  // NS_GIT

NS_DJINTERP
NS_GIT


//==============================================================================
// 2.  VALUE TYPES
//==============================================================================

// 2.1    A commit and its parts
//------------------------------------------------------------------------------
// 2.1.1
// object_id
//   type: a git object's name, its hash in hexadecimal: 40 digits of SHA-1 or
// 64 of SHA-256.
using object_id = std::string;

// 2.1.2
// signature
//   struct: who wrote or recorded a commit, and when, in seconds from the start
// of 1970 as git counts them; `when` is 0 where the time is not known.
struct signature
{
    std::string name;
    std::string email;
    std::time_t when;
};

// 2.1.3
// commit
//   struct: what describes one commit. `message` is all of it but the newline
// that ends it; `parents` is empty for a root commit and holds two or more for
// a merge, the branch that was merged into first.
struct commit
{
    object_id              id;
    signature              author;
    signature              committer;
    std::string            message;
    std::vector<object_id> parents;
};


//==============================================================================
// 3.  COMMIT LOG
//==============================================================================

// 3.1    The container
//------------------------------------------------------------------------------
// 3.1.1
// commit_log
//   class: commits in order, the newest first as a walk returns them.
class commit_log
{
private:
    using storage_type = std::vector<commit>;

public:
    using value_type      = commit;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = value_type&;
    using const_reference = const value_type&;
    using pointer         = value_type*;
    using const_pointer   = const value_type*;
    using iterator        = storage_type::iterator;
    using const_iterator  = storage_type::const_iterator;

    // max_size
    //   constant: the most commits a log can count, which the framework's
    // has_max_size and is_bounded traits look for.
    static const size_type max_size;

    /**
     * @brief Makes a log with no commit in it.
     */
    commit_log();

    /**
     * @brief Makes a log of commits.
     *
     * @param[in] _commits  the commits, copied in their order.
     */
    explicit
    commit_log(
        const std::vector<commit>& _commits
    );

    /**
     * @brief Adds a commit after the last.
     *
     * @param[in] _commit  the commit, copied.
     * @post Every iterator and reference into the log is invalid.
     */
    void push_back(
        const commit& _commit
    );

    /**
     * @brief Removes every commit.
     *
     * @post Every iterator and reference into the log is invalid.
     */
    void clear();

    // what the log holds: neither changes it
    bool empty() const;

    size_type size() const;

    /**
     * @brief The first commit, a walk's newest.
     *
     * @pre The log is not empty.
     * @return the commit, in place.
     */
    reference front();

    const_reference front() const;

    /**
     * @brief The commit at a position.
     *
     * @param[in] _index  the position, from 0.
     * @throws std::out_of_range where the log has no such position, as
     *         std::vector's at does.
     * @return the commit, in place.
     */
    reference at(
        size_type _index
    );

    const_reference at(
        size_type _index
    ) const;

    // the commits from the first to past the last
    iterator begin();

    iterator end();

    const_iterator begin() const;

    const_iterator end() const;

    const_iterator cbegin() const;

    const_iterator cend() const;

private:
    storage_type m_commits;
};


//==============================================================================
// 4.  RESULTS
//==============================================================================

// 4.1    What an operation came to
//------------------------------------------------------------------------------
// 4.1.1
// status
//   enum: how an operation on a repository ended.
enum class status
{
    ok,
    not_a_repository,
    nothing_to_commit,
    path_not_found,
    backend_failure
};

// 4.1.2
// result
//   class: an operation's status, the value it made, and what it says of itself
// in words. Its definitions are in git.cpp, for the values repository returns.
template<typename Value>
class result
{
public:
    using value_type = Value;

    /**
     * @brief Makes the result of an operation that made no value.
     *
     * @param[in] _code    the status.
     * @param[in] _detail  what happened, in words.
     */
    result(
        status      _code,
        std::string _detail
    );

    /**
     * @brief Makes the result of an operation that succeeded.
     *
     * @param[in] _value   what it made.
     * @param[in] _detail  what happened, in words.
     */
    result(
        value_type  _value,
        std::string _detail
    );

    /**
     * @brief Whether the operation succeeded.
     *
     * @return true where code() is status::ok.
     */
    explicit
    operator bool() const;

    // the parts: the value is a default one where the operation failed
    status code() const;

    const value_type& value() const;

    const std::string& detail() const;

private:
    status      m_code;
    value_type  m_value;
    std::string m_detail;
};


//==============================================================================
// 5.  REPOSITORY
//==============================================================================

// 5.1    The facade
//------------------------------------------------------------------------------
// 5.1.1
// repository
//   class: one git work tree, whose operations each run git in it.
class repository
{
public:
    /**
     * @brief Makes a repository of a work tree. Nothing is asked of git yet.
     *
     * @param[in] _work_tree  the work tree's path, or a directory's in it;
     *                        empty for the current directory.
     */
    explicit
    repository(
        std::string _work_tree
    );

    /**
     * @brief Whether the path is in a git repository.
     *
     * @return true in a work tree and in a bare repository; false anywhere
     *         else, and where git could not be run.
     */
    bool is_repository() const;

    /**
     * @brief Stages a path, by `git add`.
     *
     * @param[in] _path  a file or a directory, relative to the work tree.
     * @return true, or status::not_a_repository, status::path_not_found where
     *         neither the work tree nor the index has such a path, or
     *         status::backend_failure where git refused for another reason, as
     *         it does a path that is ignored.
     */
    result<bool> stage(
        const std::string& _path
    );

    /**
     * @brief Takes a path out of the index, by `git restore --staged`. The
     *        file itself is left as it is.
     *
     * @param[in] _path  a file or a directory, relative to the work tree.
     * @return true, or status::not_a_repository, status::path_not_found where
     *         neither the index nor the last commit has such a path, or
     *         status::backend_failure where git refused for another reason, as
     *         it does before the first commit.
     */
    result<bool> unstage(
        const std::string& _path
    );

    /**
     * @brief Lists the paths that are staged, by
     *        `git diff --cached --name-only`.
     *
     * @return the paths, byte for byte as the index has them and relative to
     *         the top of the work tree; none where nothing is staged, and where
     *         git could not say.
     */
    std::vector<std::string> staged_paths() const;

    /**
     * @brief Commits what is staged, by `git commit`.
     *
     * @note The type is written `struct commit`, since in the class the name
     *       alone is this function's.
     * @note git tidies a message, blanks at a line's end and empty lines among
     *       the rest; the commit that is returned has it as git recorded it.
     *
     * @param[in] _message  the message, of any length and any number of lines.
     * @param[in] _author   who wrote it, and when: 0 for the time git runs at,
     *                      and otherwise recorded as a time in UTC, a time_t
     *                      having no zone. git has no time before 1970. The
     *                      committer is git's own.
     * @return the commit as git recorded it. Where git made it and could not
     *         then show it, the id is empty and the author and the message are
     *         those given. Or status::not_a_repository,
     *         status::nothing_to_commit where nothing is staged, or
     *         status::backend_failure where git refused.
     */
    result<struct commit> commit(
        const std::string& _message,
        const signature&   _author
    );

    /**
     * @brief Walks the history, the newest commit first, by `git log`.
     *
     * @param[in] _limit  the most commits to return; 0 for all of them.
     * @return the commits, each whole; or status::not_a_repository, or
     *         status::backend_failure where git refused, as it does before the
     *         first commit.
     */
    result<commit_log> log(
        std::size_t _limit = 0
    ) const;

    // the path the repository was made of
    const std::string& work_tree() const;

private:
    /**
     * @brief Runs git in the work tree and reads what it prints.
     *
     * @param[in]  _args    git's arguments, its sub-command first.
     * @param[out] _output  receives the bytes of its standard output.
     * @return git's exit code, or -1 where it was not run or its output was
     *         not read whole.
     */
    int m_run(
        const std::vector<std::string>& _args,
        std::string&                    _output
    ) const;

    /**
     * @brief Whether git looked for paths and found none.
     *
     * @param[in] _args  the arguments of a command that prints each path it
     *                   finds, and nothing else.
     * @return true where git ran it and printed nothing; false where it named a
     *         path, or could not say.
     */
    bool m_finds_none(
        const std::vector<std::string>& _args
    ) const;

    /**
     * @brief Runs git in the work tree and gives it its input. What it prints
     *        is dropped.
     *
     * @param[in] _args   git's arguments, its sub-command first.
     * @param[in] _input  the bytes of its standard input.
     * @return git's exit code, or -1 where it was not run, or ended well
     *         without its whole input.
     */
    int m_feed(
        const std::vector<std::string>& _args,
        const std::string&              _input
    ) const;

    std::string m_work_tree;
};

NS_END  // git
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_GIT_HPP
