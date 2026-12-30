/*******************************************************************************
* djinterp [utility]                                                     git.cpp
*
* The definitions of git.hpp: the commit log, an operation's result, and the
* repository, over the git command-line client.
*   git runs through c/filesys's pipes, and so through a shell: sh on POSIX,
* cmd.exe on Windows. The two quote nothing alike, so each argument is quoted by
* the rules of the shell at hand, and both sets of rules are compiled, and
* tested, everywhere.
*   A pipe goes one way, so a command is read or it is written to. A commit's
* message is written: cmd.exe's command line ends where a line does, and after
* 8,191 characters, and Linux holds sh's to 131,072 bytes.
*
*
* requires:  C++11 <--> C++26
* path:      /src/djinterp/cpp/util/git.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.30
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../inc/djinterp/cpp/util/git.hpp"  // corresponding header
// djinterp
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*

// FLOOR, FOR NOW: below C++11 this file is empty, as git.hpp is.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t, NULL
#include <cstdlib>  // std::strtoll
#include <ctime>    // std::time_t
#include <limits>   // std::numeric_limits
#include <sstream>  // std::istringstream
#include <string>   // std::string, std::to_string
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/config/cfg_common.h"          // D_CFG_IS_ON
#include "../../../../inc/djinterp/config/c/filesys/cfg_file_common.h"  // D_CFG_FILE_HAS_WIN32
#include "../../../../inc/djinterp/cpp/filesys/file_common.hpp"  // DError
#include "../../../../inc/djinterp/cpp/filesys/file_pipe.hpp"    // DProcess


NS_DJINTERP
NS_GIT


//==============================================================================
// 1.  THE COMMAND LINE
//==============================================================================

NS_INTERNAL

    // shell_is_cmd
    //   constant: whether the shell that runs a command is Windows' cmd.exe
    // rather than sh.
    static D_CONSTEXPR_VAR bool shell_is_cmd =
        D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32);

    /**
     * @brief Quotes an argument for sh, which hands it on byte for byte.
     *
     * @param[in] _argument  the argument, with no NUL in it.
     * @return the argument, quoted.
     *
     * Between single quotes nothing is special but the quote that ends them.
     * Each quote of the argument's own ends them, stands behind a backslash,
     * and begins them again.
     */
    static
    std::string
    quote_for_sh(
        const std::string& _argument
    )
    {
        std::string quoted = "'";

        for (const char each : _argument)
        {
            // a quote of the argument's own
            if (each == '\'')
            {
                quoted += "'\\''";
            }
            else
            {
                quoted += each;
            }
        }

        quoted += '\'';

        return quoted;
    }

    /**
     * @brief Quotes an argument for a program that cmd.exe runs, which gets it
     *        character for character.
     *
     * @param[in] _argument  the argument, in UTF-8, with no NUL and no line's
     *                       end in it.
     * @return the argument, quoted.
     *
     * Two readers take the line apart, and it is written for the last first.
     *   The program's C runtime ends an argument at a blank that no double
     * quotes hold, and reads a backslash as itself but before a quote, where
     * two are one and an odd one makes the quote the argument's. So the
     * argument stands in quotes, a quote of its own behind a backslash, and
     * the backslashes before a quote, the last one's among them, are doubled.
     *   cmd.exe comes before that. Outside quotes it reads & | < > ( ) and ^,
     * and in them or out a name between percent signs is a variable's. A caret
     * makes the character after it plain, where no quote is open. So every
     * character takes one: a quote then opens nothing, and a name after a
     * percent sign begins with a caret, as no variable's does. A character of
     * several bytes takes one, before its first.
     */
    static
    std::string
    quote_for_cmd(
        const std::string& _argument
    )
    {
        std::string plain       = "\"";
        std::size_t backslashes = 0;

        for (const char each : _argument)
        {
            // a quote of the argument's own, and the backslashes before it
            if (each == '"')
            {
                plain.append(backslashes + 1,
                             '\\');
            }

            backslashes  = (each == '\\') ? (backslashes + 1) : 0;
            plain       += each;
        }

        plain.append(backslashes,
                     '\\');
        plain += '"';

        std::string quoted;

        for (const char each : plain)
        {
            // every byte but a UTF-8 character's second, third and fourth
            if ((static_cast<unsigned char>(each) & 0xC0u) != 0x80u)
            {
                quoted += '^';
            }

            quoted += each;
        }

        return quoted;
    }

    /**
     * @brief Whether a command line can hold an argument, whatever its quotes.
     *
     * @param[in] _argument  the argument.
     * @param[in] _for_cmd   whether the line is cmd.exe's rather than sh's.
     * @return false for an argument with a NUL, which ends either's line, or,
     *         for cmd.exe, with a line's end, which ends its.
     */
    static
    bool
    fits_a_command(
        const std::string& _argument,
        bool               _for_cmd
    )
    {
        const std::string ends("\0\n\r",
                               (_for_cmd) ? 3 : 1);

        return (_argument.find_first_of(ends) == std::string::npos);
    }

    /**
     * @brief Writes the command line that runs git in a work tree.
     *
     * @param[in]  _work_tree  the work tree's path; empty for the current
     *                         directory.
     * @param[in]  _args       git's arguments, its sub-command first.
     * @param[in]  _for_cmd    whether the line is for cmd.exe rather than sh.
     * @param[out] _command    receives the line, with nothing redirected.
     * @return true, or false where the line cannot hold an argument.
     */
    static
    bool
    compose_command(
        const std::string&              _work_tree,
        const std::vector<std::string>& _args,
        bool                            _for_cmd,
        std::string&                    _command
    )
    {
        std::vector<std::string> words;

        words.push_back("-C");
        words.push_back(_work_tree);
        words.insert(words.end(),
                     _args.begin(),
                     _args.end());

        _command = "git";

        for (const std::string& word : words)
        {
            // the line would end inside this argument
            if (!fits_a_command(word,
                                _for_cmd))
            {
                return false;
            }

            _command += ' ';
            _command += (_for_cmd) ? quote_for_cmd(word)
                                   : quote_for_sh(word);
        }

        return true;
    }

#if D_FILE_PIPE_IS_AVAILABLE

    /**
     * @brief Runs a command and reads its output.
     *
     * @param[in]  _command  the command line.
     * @param[out] _output   receives the bytes of its standard output.
     * @return the command's exit code, or -1 where it was not run or its
     *         output was not read whole.
     *
     * The pipe is a binary one on Windows, where a text one would end at the
     * first 0x1A; elsewhere there is one kind, and popen refuses the letter.
     */
    static
    int
    read_command(
        const std::string& _command,
        std::string&       _output
    )
    {
        DProcess process;
        DError   error;

        // the command did not start
        if (!process.open(_command.c_str(),
                          (shell_is_cmd) ? "rb" : "r",
                          error))
        {
            return -1;
        }

        char        buffer[4096];  // filled before it is read
        std::size_t got = 0;

        // a short read is the output's end, or an error
        do
        {
            got = process.read(buffer,
                               sizeof(buffer),
                               error);
            _output.append(buffer,
                           got);
        }
        while (got == sizeof(buffer));

        const bool whole = !error.failed();

        // the command is waited for, whether its output was read or not
        if ( (!process.close(error)) ||
             (!whole) )
        {
            return -1;
        }

        return process.exit_status();
    }

    /**
     * @brief Runs a command and writes its input.
     *
     * @param[in] _command  the command line, which reads the input to its end.
     * @param[in] _input    the bytes of its standard input.
     * @return the command's exit code, or -1 where it was not run, or ended
     *         well without its whole input.
     */
    static
    int
    feed_command(
        const std::string& _command,
        const std::string& _input
    )
    {
        DProcess process;
        DError   error;

        // the command did not start
        if (!process.open(_command.c_str(),
                          (shell_is_cmd) ? "wb" : "w",
                          error))
        {
            return -1;
        }

        const bool given = ( (process.write(_input.data(),
                                            _input.size(),
                                            error) == _input.size()) &&
                             (process.flush(error)) );

        // the command could not be waited for
        if (!process.close(error))
        {
            return -1;
        }

        // a command that failed says why; one that did not had it all
        if ( (process.exit_status() == 0) &&
             (!given) )
        {
            return -1;
        }

        return process.exit_status();
    }

#else

    /**
     * @brief Runs no command, in a build that has no pipes to run one through.
     *
     * @return -1.
     */
    static
    int
    read_command(
        const std::string&,
        std::string&
    )
    {
        return -1;
    }

    /**
     * @brief Runs no command, in a build that has no pipes to run one through.
     *
     * @return -1.
     */
    static
    int
    feed_command(
        const std::string&,
        const std::string&
    )
    {
        return -1;
    }

#endif  // D_FILE_PIPE_IS_AVAILABLE

NS_END  // internal


//==============================================================================
// 2.  WHAT GIT PRINTS
//==============================================================================

NS_INTERNAL

    // commit_format
    //   constant: what `git log` is to print of a commit: its id, its parents,
    // its author's name, address and time, its committer's, and its message.
    // Each ends with a NUL, which git keeps out of all of them; the last one's
    // is from the -z that goes with it.
    static const char* const commit_format =
        "--format=tformat:%H%x00%P%x00%an%x00%ae%x00%at%x00%cn%x00%ce%x00%ct"
        "%x00%B";

    // commit_fields
    //   constant: how many of them there are.
    static D_CONSTEXPR_VAR std::size_t commit_fields = 9;

    /**
     * @brief The arguments that have git print commits for read_commits.
     *
     * @param[in] _limit  the most commits to print; 0 for all of them.
     * @return git's arguments, its sub-command first.
     *
     * A signature's check would stand among the fields, where a user has asked
     * for it with every log (log.showSignature).
     */
    static
    std::vector<std::string>
    history_arguments(
        std::size_t _limit
    )
    {
        std::vector<std::string> args = { "log", "-z", "--no-show-signature",
                                          commit_format };

        // a bound, where the caller set one
        if (_limit > 0)
        {
            args.push_back("-n" + std::to_string(_limit));
        }

        return args;
    }

    /**
     * @brief Takes apart what git printed with a NUL after each field.
     *
     * @param[in]  _text    what git printed.
     * @param[out] _fields  receives the fields, whatever other bytes they hold.
     * @return true, or false where the last was cut short.
     */
    static
    bool
    read_fields(
        const std::string&        _text,
        std::vector<std::string>& _fields
    )
    {
        std::size_t at = 0;

        _fields.clear();

        while (at < _text.size())
        {
            const std::size_t end = _text.find('\0',
                                               at);

            // no NUL after it
            if (end == std::string::npos)
            {
                return false;
            }

            _fields.push_back(_text.substr(at,
                                           end - at));
            at = end + 1;
        }

        return true;
    }

    /**
     * @brief Reads a name, an address and a time.
     *
     * @param[in] _fields  the three fields, the time in seconds from 1970's
     *                     start.
     * @return the signature; its time is 0 where git knows none, and where a
     *         time_t has no room for it.
     */
    static
    signature
    read_signature(
        const std::string* _fields
    )
    {
        const long long seconds = std::strtoll(_fields[2].c_str(),
                                               NULL,
                                               10);
        signature       who     = {};

        who.name  = _fields[0];
        who.email = _fields[1];
        who.when  = static_cast<std::time_t>(seconds);

        // a time_t of 32 bits ends in 2038
        if (static_cast<long long>(who.when) != seconds)
        {
            who.when = 0;
        }

        return who;
    }

    /**
     * @brief Reads the commits that git printed by commit_format.
     *
     * @param[in]  _text     what git printed.
     * @param[out] _commits  receives them, after those it holds.
     * @return true, or false where the text is not whole commits.
     */
    static
    bool
    read_commits(
        const std::string& _text,
        commit_log&        _commits
    )
    {
        std::vector<std::string> fields;

        if ( (!read_fields(_text,
                           fields)) ||
             ((fields.size() % commit_fields) != 0) )
        {
            return false;
        }

        for (std::size_t at = 0; at < fields.size(); at += commit_fields)
        {
            std::istringstream parents(fields[at + 1]);
            object_id          parent;
            commit             record = {};

            record.id        = fields[at];
            record.author    = read_signature(&fields[at + 2]);
            record.committer = read_signature(&fields[at + 5]);
            record.message   = fields[at + 8];

            // a space between two ids
            while (parents >> parent)
            {
                record.parents.push_back(parent);
            }

            // the newline git ends a message with
            if ( (!record.message.empty()) &&
                 (record.message.back() == '\n') )
            {
                record.message.pop_back();
            }

            _commits.push_back(record);
        }

        return true;
    }

NS_END  // internal


//==============================================================================
// 3.  COMMIT LOG
//==============================================================================

// commit_log::max_size
//   constant: as many commits as a size_type counts.
const commit_log::size_type commit_log::max_size =
    (std::numeric_limits<commit_log::size_type>::max)();

/*
commit_log::commit_log
  The vector's own.
*/
commit_log::commit_log()
    : m_commits()
{}

/*
commit_log::commit_log
  A copy of the caller's.
*/
commit_log::commit_log(
    const std::vector<commit>& _commits
)
    : m_commits(_commits)
{}

/*
commit_log::push_back
  The vector's own.
*/
void commit_log::push_back(
    const commit& _commit
)
{
    m_commits.push_back(_commit);

    return;
}

/*
commit_log::clear
  The vector's own.
*/
void commit_log::clear()
{
    m_commits.clear();

    return;
}

/*
commit_log::empty
  The vector's own.
*/
bool commit_log::empty() const
{
    return m_commits.empty();
}

/*
commit_log::size
  The vector's own.
*/
commit_log::size_type commit_log::size() const
{
    return m_commits.size();
}

/*
commit_log::front
  The vector's own, unchecked.
*/
commit_log::reference commit_log::front()
{
    return m_commits.front();
}

/*
commit_log::front
  The vector's own, unchecked.
*/
commit_log::const_reference commit_log::front() const
{
    return m_commits.front();
}

/*
commit_log::at
  The vector's own, which checks the position.
*/
commit_log::reference commit_log::at(
    size_type _index
)
{
    return m_commits.at(_index);
}

/*
commit_log::at
  The vector's own, which checks the position.
*/
commit_log::const_reference commit_log::at(
    size_type _index
) const
{
    return m_commits.at(_index);
}

/*
commit_log::begin
  The vector's own.
*/
commit_log::iterator commit_log::begin()
{
    return m_commits.begin();
}

/*
commit_log::end
  The vector's own.
*/
commit_log::iterator commit_log::end()
{
    return m_commits.end();
}

/*
commit_log::begin
  The vector's own.
*/
commit_log::const_iterator commit_log::begin() const
{
    return m_commits.begin();
}

/*
commit_log::end
  The vector's own.
*/
commit_log::const_iterator commit_log::end() const
{
    return m_commits.end();
}

/*
commit_log::cbegin
  The vector's own.
*/
commit_log::const_iterator commit_log::cbegin() const
{
    return m_commits.cbegin();
}

/*
commit_log::cend
  The vector's own.
*/
commit_log::const_iterator commit_log::cend() const
{
    return m_commits.cend();
}


//==============================================================================
// 4.  RESULTS
//==============================================================================

/*
result::result
  A default value stands where the operation made none.
*/
template<typename Value>
result<Value>::result(
    status      _code,
    std::string _detail
)
    : m_code(_code),
      m_value(),
      m_detail(_detail)
{}

/*
result::result
  A value is what an operation that succeeded makes, so the status is ok.
*/
template<typename Value>
result<Value>::result(
    value_type  _value,
    std::string _detail
)
    : m_code(status::ok),
      m_value(_value),
      m_detail(_detail)
{}

/*
result::operator bool
  Of the statuses, ok alone is a success.
*/
template<typename Value>
result<Value>::operator bool() const
{
    return (m_code == status::ok);
}

/*
result::code
  The status, as it was made.
*/
template<typename Value>
status result<Value>::code() const
{
    return m_code;
}

/*
result::value
  The value, in place.
*/
template<typename Value>
const typename result<Value>::value_type& result<Value>::value() const
{
    return m_value;
}

/*
result::detail
  The words, in place.
*/
template<typename Value>
const std::string& result<Value>::detail() const
{
    return m_detail;
}

// the results repository's operations return, made here since the template's
// definitions are
template class result<bool>;
template class result<commit>;
template class result<commit_log>;


//==============================================================================
// 5.  REPOSITORY
//==============================================================================

/*
repository::repository
  The path is git's to judge, when it is first asked something.
*/
repository::repository(
    std::string _work_tree
)
    : m_work_tree(_work_tree)
{}

/*
repository::is_repository
  git's answer is its exit code: 128 outside a repository. What it prints says
only whether the path is in a work tree or in the repository's own directory.
*/
bool repository::is_repository() const
{
    std::string output;

    return (m_run({ "rev-parse", "--is-inside-work-tree" },
                  output) == 0);
}

/*
repository::stage
  The two dashes end git's options, so a path may begin with one. git's exit
code is the same for a path that is not there and for one it will not take, so
where it refused it is asked whether it sees the path at all, ignored or not.
*/
result<bool> repository::stage(
    const std::string& _path
)
{
    // git's refusal alone would not say which of the two it was
    if (!is_repository())
    {
        return result<bool>(status::not_a_repository,
                            "work tree is not a git repository");
    }

    std::string output;

    // git refused the path
    if (m_run({ "add", "--", _path },
              output) != 0)
    {
        if (m_finds_none({ "ls-files", "-z", "--cached", "--others", "--",
                           _path }))
        {
            return result<bool>(status::path_not_found,
                                "no such path in the work tree or the index");
        }

        return result<bool>(status::backend_failure,
                            "git add failed");
    }

    return result<bool>(true,
                        "staged");
}

/*
repository::unstage
  The two dashes end git's options, so a path may begin with one. A path whose
removal is staged is in the last commit and not in the index, so that where git
refused, both are asked for it.
*/
result<bool> repository::unstage(
    const std::string& _path
)
{
    // git's refusal alone would not say which of the two it was
    if (!is_repository())
    {
        return result<bool>(status::not_a_repository,
                            "work tree is not a git repository");
    }

    std::string output;

    // git refused the path
    if (m_run({ "restore", "--staged", "--", _path },
              output) != 0)
    {
        if ( (m_finds_none({ "ls-files", "-z", "--cached", "--",
                             _path })) &&
             (m_finds_none({ "diff", "--cached", "--name-only", "-z", "--",
                             _path })) )
        {
            return result<bool>(status::path_not_found,
                                "no such path in the index or the last commit");
        }

        return result<bool>(status::backend_failure,
                            "git restore --staged failed");
    }

    return result<bool>(true,
                        "unstaged");
}

/*
repository::staged_paths
  With -z git writes each path as it is, and a NUL after it; without, it writes
one with a character out of the ordinary in quotes, its bytes as escapes. A user
may have git name paths from the directory it runs in, and leave out those
beside it (diff.relative), which is asked not to be.
*/
std::vector<std::string> repository::staged_paths() const
{
    std::vector<std::string> paths;
    std::string              output;

    // a git that failed has nothing to say
    if (m_run({ "-c", "diff.relative=false", "diff", "--cached", "--name-only",
                "-z" },
              output) == 0)
    {
        (void)internal::read_fields(output,
                                    paths);
    }

    return paths;
}

/*
repository::commit
  The message is git's input rather than an argument (see the banner). That
nothing is staged is asked beforehand, since git's exit code for it is the one
it has for any refusal, and so is a time before 1970, which git would read as
another. What it recorded, the committer, the times and the message as it tidied
it, is git's to say, so the commit is read back.
*/
result<struct commit> repository::commit(
    const std::string& _message,
    const signature&   _author
)
{
    // git's refusal alone would not say which of the two it was
    if (!is_repository())
    {
        return result<struct commit>(status::not_a_repository,
                                     "work tree is not a git repository");
    }

    // an empty commit is not made
    if (staged_paths().empty())
    {
        return result<struct commit>(status::nothing_to_commit,
                                     "no staged changes to commit");
    }

    // no commit has such a time
    if (_author.when < 0)
    {
        return result<struct commit>(status::backend_failure,
                                     "git has no time before 1970");
    }

    std::vector<std::string> args = { "commit", "-F", "-", "--author",
                                      _author.name + " <" + _author.email +
                                          ">" };

    // the seconds and a zone, which git reads as they are after an @
    if (_author.when > 0)
    {
        args.push_back("--date=@" + std::to_string(_author.when) + " +0000");
    }

    // git refused the commit
    if (m_feed(args,
               _message) != 0)
    {
        return result<struct commit>(status::backend_failure,
                                     "git commit failed");
    }

    std::string output;
    commit_log  newest;

    // it is made, whether git can show it or not
    if ( (m_run(internal::history_arguments(1),
                output) != 0)               ||
         (!internal::read_commits(output,
                                  newest))  ||
         (newest.empty()) )
    {
        struct commit given = {};

        given.author  = _author;
        given.message = _message;

        return result<struct commit>(given,
                                     "committed, and could not be read back");
    }

    return result<struct commit>(newest.front(),
                                 "committed");
}

/*
repository::log
  Every field of each commit, as commit_format has git print them.
*/
result<commit_log> repository::log(
    std::size_t _limit
) const
{
    // git's refusal alone would not say which of the two it was
    if (!is_repository())
    {
        return result<commit_log>(status::not_a_repository,
                                  "work tree is not a git repository");
    }

    std::string output;
    commit_log  history;

    // git refused the walk
    if (m_run(internal::history_arguments(_limit),
              output) != 0)
    {
        return result<commit_log>(status::backend_failure,
                                  "git log failed");
    }

    // a git that does not know the format
    if (!internal::read_commits(output,
                                history))
    {
        return result<commit_log>(status::backend_failure,
                                  "git log's answer could not be read");
    }

    return result<commit_log>(history,
                              "history walked");
}

/*
repository::work_tree
  The path, in place.
*/
const std::string& repository::work_tree() const
{
    return m_work_tree;
}

/*
repository::m_run
  git's complaints are dropped: they go to the terminal otherwise, and a result
says what failed.
*/
int repository::m_run(
    const std::vector<std::string>& _args,
    std::string&                    _output
) const
{
    std::string command;

    _output.clear();

    // no command line can hold an argument: git is not run
    if (!internal::compose_command(m_work_tree,
                                   _args,
                                   internal::shell_is_cmd,
                                   command))
    {
        return -1;
    }

    command += (internal::shell_is_cmd) ? " 2>NUL"
                                        : " 2>/dev/null";

    return internal::read_command(command,
                                  _output);
}

/*
repository::m_finds_none
  A command that failed says nothing of the paths either.
*/
bool repository::m_finds_none(
    const std::vector<std::string>& _args
) const
{
    std::string output;

    return ( (m_run(_args,
                    output) == 0) &&
             (output.empty()) );
}

/*
repository::m_feed
  git may refuse before it reads its input, and on POSIX a write to a pipe that
nothing reads any more ends the program that writes, by SIGPIPE. So sh reads
what git left, and ends with git's own exit code. On Windows such a write fails,
and that is all.
*/
int repository::m_feed(
    const std::vector<std::string>& _args,
    const std::string&              _input
) const
{
    std::string command;

    // no command line can hold an argument: git is not run
    if (!internal::compose_command(m_work_tree,
                                   _args,
                                   internal::shell_is_cmd,
                                   command))
    {
        return -1;
    }

    command += (internal::shell_is_cmd)
                   ? " >NUL 2>NUL"
                   : " >/dev/null 2>/dev/null; "
                     "code=$?; cat >/dev/null; exit $code";

    return internal::feed_command(command,
                                  _input);
}

NS_END  // git
NS_END  // djinterp


#endif  // floor, for now
