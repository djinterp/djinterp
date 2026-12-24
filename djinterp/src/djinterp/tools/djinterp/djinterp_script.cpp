/*******************************************************************************
* djinterp [tools]                                           djinterp_script.cpp
*
* The djinterp program's scripts, declared in djinterp_script.h: the reader
* given the djins' raw blocks, evaluate_each given a table of the djins'
* commands, and the kit's reports and watched output.
*   A run makes its table once, each djin of the set added under its name,
* with the program to report through, so that a djin's -q and -v are the
* run's, and each of the program's own commands under its own. Each
* statement's outcome is written, or said, as it comes; writing stops at
* the first write the output refuses, and the run is then trouble,
* said with the system's reason (d_cli_output_error).
*   Nothing thrown leaves the face, which C calls: the want of memory is said
* as the kit says it, and any other throw as the interpreter's failure.
*   The prompt reads lines with fgets, joins them after a newline while what
* it has read is incomplete, and reads the whole again: a script typed at a
* prompt is short, and reading it whole keeps the reader the one place where
* a script's end is decided.
*
*
* requires:  C++11 <--> C++26
* path:      /src/djinterp/tools/djinterp/djinterp_script.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./djinterp_script.h"  // corresponding header
// std
#include <cerrno>   // errno
#include <cstddef>  // std::size_t
#include <cstdio>   // std::fgets, std::fputs, std::fflush, std::ferror
#include <new>      // std::bad_alloc
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/c/util/sink_common.h"          // d_sink_emit
#include "../../../../inc/djinterp/modules/interp/c/djin.h"       // dj_djin_set
#include "../../../../inc/djinterp/modules/interp/cpp/djins.hpp"  // add_djins
#include "../../../../inc/djinterp/modules/interp/cpp/evaluate.hpp"  // evaluate_each
#include "../../../../inc/djinterp/modules/interp/cpp/language.hpp"  // parse_script
#include "../../../../inc/djinterp/tools/cli/c/cli_program.h"     // reports,
                                                                  // output
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (RE_STD_HAS_INT64) )


using djinterp::interp::DBlock;
using djinterp::interp::DCommands;
using djinterp::interp::DOutcome;
using djinterp::interp::DRawBlocks;
using djinterp::interp::DScript;
using djinterp::interp::DStatementFn;
using djinterp::interp::DValue;
using djinterp::interp::STATUS_NO;
using djinterp::interp::STATUS_TROUBLE;
using djinterp::interp::STATUS_YES;
using djinterp::interp::add_djins;
using djinterp::interp::evaluate_each;
using djinterp::interp::parse_script;
using djinterp::interp::raw_blocks;
using djinterp::interp::run;


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_CFG_DJINTERP_PROMPT
//   knob: the prompt written before a script's first line.
#ifndef D_CFG_DJINTERP_PROMPT
    #define D_CFG_DJINTERP_PROMPT "djinterp> "
#endif  // D_CFG_DJINTERP_PROMPT

// D_CFG_DJINTERP_PROMPT_MORE
//   knob: the prompt written before each further line a script that has not
// ended needs; as wide as D_CFG_DJINTERP_PROMPT, so the lines align.
#ifndef D_CFG_DJINTERP_PROMPT_MORE
    #define D_CFG_DJINTERP_PROMPT_MORE "     ...> "
#endif  // D_CFG_DJINTERP_PROMPT_MORE

// D_INTERNAL_DJINTERP_LINE_ROOM
//   constant: the bytes fgets is given at a time; a longer line is read in
// parts.
#define D_INTERNAL_DJINTERP_LINE_ROOM 512

// DRun
//   struct: what a run holds while its statements come: the program, its
// djins' commands and the resolver of their raw blocks, the watch over the
// program's output and the sink through it, and the name its reports go by.
struct DRun
{
    struct dj_cli_program* program;
    DCommands              commands;
    DRawBlocks             raw;
    struct dj_cli_watch    watch;
    struct dj_pack_sink    out;
    const char*            name;
};

/**
 * @brief Readies a run: its table and resolver made from the djins and the
 *        program's own commands, and its sink over the program's watched
 *        output.
 *
 * @param[out]    _run      the run; it must not move after, the sink holding
 *                          its watch's address.
 * @param[in,out] _program  the program.
 * @param[in]     _set      the program's djins.
 * @param[in]     _own      the program's own commands; or `nullptr`.
 * @param[in]     _name     the name its reports go by.
 *
 * Throws std::bad_alloc where the table cannot be made. Each of the program's
 * own commands is the script's command of its name, run as a djin's command
 * is, its parse's name the program's and its own.
 */
static
void
start(
    DRun*                     _run,
    struct dj_cli_program*    _program,
    const struct dj_djin_set& _set,
    const struct dj_djin*     _own,
    const char*               _name
)
{
    _run->program = _program;
    _run->name    = _name;
    _run->raw     = raw_blocks(_set);
    _run->out     = d_cli_program_watched(_program,
                                          &_run->watch);
    add_djins(_run->commands,
              _set,
              _program);

    // no commands of the program's own
    if (_own == nullptr)
    {
        return;
    }

    // the program's own commands, each under its name
    for (std::size_t i = 0u; i < _own->command_count; ++i)
    {
        const struct dj_djin_command* const command = &_own->commands[i];

        _run->commands.add(command->name,
                           [_own, command, _program](
                               const std::vector<std::string>& _argv,
                               const DValue&                   _input)
                               -> DOutcome
                           {
                               return run(*_own,
                                          *command,
                                          _argv,
                                          _input,
                                          std::vector<DBlock>(),
                                          _program);
                           });
    }

    return;
}

/**
 * @brief Finds a byte's place in a text: its line and its column.
 *
 * @param[in]  _text    the text.
 * @param[in]  _offset  the byte; one past the end stands after the last.
 * @param[in]  _first   the text's first line's number.
 * @param[out] _line    receives the line's number.
 * @param[out] _column  receives the column, 1 the first, in characters:
 *                      each byte that begins a UTF-8 sequence counts one.
 */
static
void
place_of(
    const std::string& _text,
    std::size_t        _offset,
    long               _first,
    long*              _line,
    long*              _column
)
{
    const std::size_t end    = (_offset < _text.size()) ? _offset
                                                        : _text.size();
    long              line   = _first;
    long              column = 1L;

    // each byte before it
    for (std::size_t i = 0u; i < end; ++i)
    {
        const unsigned char c = (unsigned char)_text[i];

        // a newline: the next line's first column
        if (c == '\n')
        {
            ++line;
            column = 1L;
        }
        // a character's first byte: the next column
        else if ((c & 0xC0u) != 0x80u)
        {
            ++column;
        }
    }

    *_line   = line;
    *_column = column;

    return;
}

/**
 * @brief Says an error at its place in a script.
 *
 * @param[in] _run      the run: the program, and the script's name.
 * @param[in] _text     the script's text.
 * @param[in] _first    its first line's number.
 * @param[in] _message  the error's words; a newline they end in is taken off,
 *                      the report ending its own line.
 * @param[in] _offset   the byte it stands at.
 */
static
void
say(
    const DRun&        _run,
    const std::string& _text,
    long               _first,
    const std::string& _message,
    std::size_t        _offset
)
{
    long        line   = 0L;
    long        column = 0L;
    std::string words  = _message;

    place_of(_text,
             _offset,
             _first,
             &line,
             &column);

    // its line ends taken off
    while ( (!words.empty()) &&
            ( (words[words.size() - 1u] == '\n') ||
              (words[words.size() - 1u] == '\r') ) )
    {
        words.erase(words.size() - 1u);
    }

    d_cli_report_at(_run.program,
                    D_CLI_SEVERITY_ERROR,
                    _run.name,
                    line,
                    column,
                    "%s",
                    (words.empty()) ? "trouble, with no word of why"
                                    : words.c_str());

    return;
}

/**
 * @brief Writes what a statement came to: a text as it is, ended by a
 *        newline where it has none; any other value as the language shows
 *        it, on a line; nothing, and an empty text, as nothing.
 *
 * @param[in,out] _run      the run: its sink.
 * @param[in]     _outcome  the outcome.
 * @return whether the output took every byte.
 */
static
bool
write_result(
    DRun&           _run,
    const DOutcome& _outcome
)
{
    const DValue::kind_t kind = _outcome.result.kind();

    // nothing: nothing to write
    if (kind == DValue::nothing)
    {
        return true;
    }

    std::string shown = (kind == DValue::text) ? _outcome.result.as_text()
                                               : _outcome.result.show();

    // an empty text: nothing to write
    if (shown.empty())
    {
        return true;
    }

    // the line ended
    if (shown[shown.size() - 1u] != '\n')
    {
        shown += '\n';
    }

    return (d_sink_emit(_run.out,
                        shown.data(),
                        shown.size()) == 1);
}

/**
 * @brief Runs a script read: each error said where it does not read; else
 *        each statement in turn, its result written or its trouble said.
 *
 * @param[in,out] _run     the run.
 * @param[in]     _script  the script, read.
 * @param[in]     _text    its text, for the places of what is said.
 * @param[in]     _first   its first line's number.
 * @return the last statement's status, a D_CLI_EXIT_*: OK for a script of no
 *         statement; TROUBLE for one that does not read, and, said, for an
 *         output that refused a result.
 */
static
int
run_script(
    DRun&              _run,
    const DScript&     _script,
    const std::string& _text,
    long               _first
)
{
    // a script that does not read: each error at its place
    if ( (!_script.ok()) &&
         (!_script.tokens().empty()) )
    {
        for (const auto& error : _script.errors())
        {
            say(_run,
                _text,
                _first,
                error.message,
                error.offset);
        }

        return D_CLI_EXIT_TROUBLE;
    }

    bool               refused = false;
    const DStatementFn each    = [&](const DOutcome& _outcome) -> bool
    {
        // trouble: said where it stands, and the next statement runs
        if (_outcome.status == STATUS_TROUBLE)
        {
            say(_run,
                _text,
                _first,
                _outcome.message,
                _outcome.offset);

            return true;
        }

        refused = !write_result(_run,
                                _outcome);

        return !refused;
    };
    const DOutcome     last    = evaluate_each(_script,
                                               _run.commands,
                                               each);

    // the output refused a result
    if (refused)
    {
        return d_cli_output_error(_run.program,
                                  &_run.watch);
    }

    // done, and yes
    if (last.status == STATUS_YES)
    {
        return D_CLI_EXIT_OK;
    }

    // done, and no
    if (last.status == STATUS_NO)
    {
        return D_CLI_EXIT_NO;
    }

    return D_CLI_EXIT_TROUBLE;
}

/**
 * @brief Reads a line, without its newline, or a carriage return before it.
 *
 * @param[in,out] _in    where it is read from.
 * @param[out]    _line  receives the line.
 * @return whether a line was read: `false` at the input's end, or where it
 *         could not be read, with nothing.
 *
 * A NUL in the line ends what is kept of the part fgets read it in.
 */
static
bool
read_line(
    std::FILE*   _in,
    std::string* _line
)
{
    char room[D_INTERNAL_DJINTERP_LINE_ROOM];  // filled before it is read
    bool any = false;

    _line->clear();

    // each part, to the line's end
    while (std::fgets(room,
                      (int)sizeof(room),
                      _in) != nullptr)
    {
        any = true;
        _line->append(room);

        // the line's end: taken off
        if ( (!_line->empty()) &&
             ((*_line)[_line->size() - 1u] == '\n') )
        {
            _line->erase(_line->size() - 1u);

            break;
        }
    }

    // a CRLF line's carriage return: taken off
    if ( (!_line->empty()) &&
         ((*_line)[_line->size() - 1u] == '\r') )
    {
        _line->erase(_line->size() - 1u);
    }

    return any;
}

/**
 * @brief Writes a prompt and flushes it, where there is a stream to write
 *        it to.
 *
 * @param[in,out] _prompt  the stream; NULL for none.
 * @param[in]     _text    the prompt.
 */
static
void
ask(
    std::FILE*  _prompt,
    const char* _text
)
{
    // a stream to prompt on
    if (_prompt != nullptr)
    {
        (void)std::fputs(_text,
                         _prompt);
        (void)std::fflush(_prompt);
    }

    return;
}

/**
 * @brief The prompt's loop: a line at a time, each script run as it ends.
 *
 * @param[in,out] _run     the run.
 * @param[in,out] _in      where the lines are read from.
 * @param[in,out] _prompt  where the prompt is written; NULL for none.
 * @return the last script's status; D_CLI_EXIT_OK where none ran; trouble,
 *         said, for a script the input ended inside, an input that could not
 *         be read, and an output that refused a result.
 *
 * A text of no token, a blank line or a comment, runs nothing and keeps the
 * status. A text that is incomplete waits for the next line, joined after a
 * newline; the whole is read again, so that its places count from the line
 * its script began on.
 */
static
int
prompt_loop(
    DRun&      _run,
    std::FILE* _in,
    std::FILE* _prompt
)
{
    std::string pending;
    std::string line;
    long        read   = 0L;
    long        first  = 1L;
    int         status = D_CLI_EXIT_OK;

    ask(_prompt,
        D_CFG_DJINTERP_PROMPT);

    // each line, while there is one
    while (read_line(_in,
                     &line))
    {
        ++read;
        first    = (pending.empty()) ? read : first;
        pending += (pending.empty()) ? "" : "\n";
        pending += line;

        const DScript script = parse_script(pending,
                                            _run.raw);

        // an incomplete script: its next line
        if ( (script.incomplete()) &&
             (!script.tokens().empty()) )
        {
            ask(_prompt,
                D_CFG_DJINTERP_PROMPT_MORE);

            continue;
        }

        // a script, unless it was blank
        if (!script.tokens().empty())
        {
            status = run_script(_run,
                                script,
                                pending,
                                first);
        }

        pending.clear();

        // the output refused a result, said: no more
        if (_run.watch.errnum != 0)
        {
            return status;
        }

        ask(_prompt,
            D_CFG_DJINTERP_PROMPT);
    }

    const int errnum = errno;

    ask(_prompt,
        "\n");

    // the input could not be read
    if (std::ferror(_in) != 0)
    {
        return d_cli_file_error(_run.program,
                                "read",
                                "-",
                                errnum);
    }

    // the input ended inside a script: why it does not read
    if (!pending.empty())
    {
        return run_script(_run,
                          parse_script(pending,
                                       _run.raw),
                          pending,
                          first);
    }

    return status;
}


//==============================================================================
// THE PROGRAM'S FACE
//==============================================================================

/*
d_djinterp_script_run
  The run readied, the text read with the djins' raw blocks, and run; what
was thrown said, as the program says it, and trouble.
*/
int
d_djinterp_script_run(
    struct dj_cli_program*    _program,
    const struct dj_djin_set* _set,
    const struct dj_djin*     _own,
    const char*               _name,
    const char*               _text,
    size_t                    _length
)
{
    // no program, or no djins
    if ( (_program == nullptr) ||
         (_set == nullptr) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    try
    {
        DRun state{};

        start(&state,
              _program,
              *_set,
              _own,
              _name);

        const std::string text = (_length == 0u)
                                 ? std::string()
                                 : std::string(_text,
                                               _length);

        return run_script(state,
                          parse_script(text,
                                       state.raw),
                          text,
                          1L);
    }
    catch (const std::bad_alloc&)
    {
        d_cli_report(_program,
                     D_CLI_SEVERITY_ERROR,
                     "out of memory");
    }
    catch (...)
    {
        d_cli_report(_program,
                     D_CLI_SEVERITY_ERROR,
                     "the interpreter failed");
    }

    return D_CLI_EXIT_TROUBLE;
}

/*
d_djinterp_script_prompt
  The run readied, its reports named "-", and the prompt's loop; what was
thrown said, as the program says it, and trouble.
*/
int
d_djinterp_script_prompt(
    struct dj_cli_program*    _program,
    const struct dj_djin_set* _set,
    const struct dj_djin*     _own,
    FILE*                     _in,
    FILE*                     _prompt
)
{
    // no program, no djins, or no input
    if ( (_program == nullptr)  ||
         (_set == nullptr)      ||
         (_in == nullptr) )
    {
        return D_CLI_EXIT_TROUBLE;
    }

    try
    {
        DRun state{};

        start(&state,
              _program,
              *_set,
              _own,
              "-");

        return prompt_loop(state,
                           _in,
                           _prompt);
    }
    catch (const std::bad_alloc&)
    {
        d_cli_report(_program,
                     D_CLI_SEVERITY_ERROR,
                     "out of memory");
    }
    catch (...)
    {
        d_cli_report(_program,
                     D_CLI_SEVERITY_ERROR,
                     "the interpreter failed");
    }

    return D_CLI_EXIT_TROUBLE;
}


#endif  // floor, for now, and the 64-bit integer
