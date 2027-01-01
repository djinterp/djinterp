/*******************************************************************************
* djinterp [interp]                                              djins_tests.cpp
*
* The suite of a djin's commands run by the command language, declared in
* djins_tests.hpp.
*   Its djin is `probe`, registered in a set of its own, with a command for
* each case. `say` writes its words, a space between each and a newline
* after, upper-cased with -u (--upper); `sum` leaves the sum of its
* operands and of an integer input, status 1 where it is 0; `has` leaves
* whether it was given an input, and takes no operand; `warn` writes "done"
* and, to standard error, "careful"; `quiet` does nothing; `fail` writes why
* to standard error and comes to trouble; `bad` comes to status 7; `later`
* has nothing to run yet. Three take blocks: `each` runs its one block of
* the language on each of its words, a list of what each came to; `info`
* writes each block's place and text; and `raw`, which takes a raw block
* that ends at its first `}`, writes the same with an `r` after the place.
* A second djin, `empty`, has no command. The scripts run with
* the set's djins and one command of their own, `upper`, which upper-cases
* its input, so that a block given to a djin's command runs the script's
* commands.
*
*
* requires:  C++11 <--> C++23
* path:      /tests/djinterp/modules/interp/cpp/djins_tests.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./djins_tests.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cctype>   // std::toupper
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <cstring>  // std::strlen
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // d_value_*
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/interp/c/djin.h"  // the records
#include "../../../../../inc/djinterp/modules/interp/cpp/djins.hpp"  // run, add_djins
#include "../../../../../inc/djinterp/modules/interp/cpp/evaluate.hpp"  // the fold
#include "../../../../../inc/djinterp/modules/interp/cpp/language.hpp"  // the reader
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // the sink
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // the kit's parser
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


using djinterp::interp::DBlockEndFn;
using djinterp::interp::DCommands;
using djinterp::interp::DOutcome;
using djinterp::interp::DRawBlocks;
using djinterp::interp::DValue;
using djinterp::interp::add_djins;
using djinterp::interp::evaluate;
using djinterp::interp::parse_script;
using djinterp::interp::raw_blocks;
using djinterp::interp::run;


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// PROBE_WORDS
//   constant: the name of the operands of `say`, `sum`, `each` and `info`.
static const char* const PROBE_WORDS = "WORDS";

// PROBE_UPPER
//   constant: the names of `say`'s flag.
static const char* const PROBE_UPPER = "-u,--upper";

/**
 * @brief Writes a NUL-terminated text to a sink.
 *
 * @param[in] _sink  the sink.
 * @param[in] _text  the text.
 */
static
void
write_to(
    const struct dj_pack_sink& _sink,
    const char*                _text
)
{
    (void)_sink.write(_sink.context,
                      _text,
                      std::strlen(_text));

    return;
}

/**
 * @brief Copies a call's operands, its WORDS.
 *
 * @param[in] _call  the call.
 * @return the operands, in order.
 */
static
std::vector<std::string>
operands_of(
    const struct dj_djin_call* _call
)
{
    std::vector<std::string>         out;
    std::size_t                      count = 0u;
    const struct dj_pack_text* const value =
        d_arg_option_values(d_arg_command_option(_call->parsed,
                                                 PROBE_WORDS),
                            &count);

    // no operands
    if (value == nullptr)
    {
        return out;
    }

    // each operand
    for (std::size_t i = 0u; i < count; ++i)
    {
        out.push_back(std::string(value[i].data,
                                  value[i].length));
    }

    return out;
}

/**
 * @brief Defines a command's operands: any number of WORDS.
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY where it was not added.
 */
static
int
probe_words_define(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    struct dj_arg_option* const words =
        d_arg_command_add_option(_command,
                                 PROBE_WORDS,
                                 "the words");

    (void)_program;

    // not added
    if (words == nullptr)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    d_arg_option_set_expected_range(words,
                                    0,
                                    -1);

    return D_ARG_OK;
}

/**
 * @brief Defines `say`: its WORDS, and its flag, -u (--upper).
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
probe_say_define(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    const int made = probe_words_define(_program,
                                        _command);

    // the words not added
    if (made != D_ARG_OK)
    {
        return made;
    }

    return (d_arg_command_add_flag(_command,
                                   PROBE_UPPER,
                                   "upper-case the words") != nullptr)
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief Runs `say`: its words, a space between each, and a newline.
 *
 * @param[in,out] _call  the call.
 * @return 0.
 */
static
int
probe_say_run(
    struct dj_djin_call* _call
)
{
    const std::vector<std::string> words = operands_of(_call);
    const bool                     upper =
        (d_arg_option_count(d_arg_command_option(_call->parsed,
                                                 "--upper")) > 0u);
    std::string                    text;

    // each word, a space before each but the first
    for (std::size_t i = 0u; i < words.size(); ++i)
    {
        text += ( (i > 0u) ? " " : "" ) + words[i];
    }

    // -u: each letter upper-cased
    if (upper)
    {
        for (char& c : text)
        {
            c = (char)std::toupper((unsigned char)c);
        }
    }

    text += "\n";
    write_to(_call->out,
             text.c_str());

    return 0;
}

/**
 * @brief Runs `sum`: the sum of its operands and of an integer input.
 *
 * @param[in,out] _call  the call.
 * @return 0; 1 where the sum is 0.
 */
static
int
probe_sum_run(
    struct dj_djin_call* _call
)
{
    const std::vector<std::string> words = operands_of(_call);
    re_std::int64_t                sum   = 0;
    re_std::int64_t                given = 0;

    // an integer input: added
    if ( (_call->input != nullptr) &&
         (d_value_get_integer(_call->input,
                              &given)) )
    {
        sum += given;
    }

    // each operand, as a decimal integer
    for (std::size_t i = 0u; i < words.size(); ++i)
    {
        sum += (re_std::int64_t)std::stoll(words[i]);
    }

    d_value_set_integer(_call->output,
                        sum);

    return (sum == 0) ? 1 : 0;
}

/**
 * @brief Runs `has`: whether it was given an input.
 *
 * @param[in,out] _call  the call.
 * @return 0.
 */
static
int
probe_has_run(
    struct dj_djin_call* _call
)
{
    d_value_set_boolean(_call->output,
                        (_call->input != nullptr));

    return 0;
}

/**
 * @brief Runs `warn`: "done", and "careful" to standard error.
 *
 * @param[in,out] _call  the call.
 * @return 0.
 */
static
int
probe_warn_run(
    struct dj_djin_call* _call
)
{
    write_to(_call->out,
             "done");
    write_to(_call->err,
             "careful\n");

    return 0;
}

/**
 * @brief Runs `quiet`: nothing.
 *
 * @param[in,out] _call  the call; unused.
 * @return 0.
 */
static
int
probe_quiet_run(
    struct dj_djin_call* _call
)
{
    (void)_call;

    return 0;
}

/**
 * @brief Runs `fail`: why, to standard error, and trouble.
 *
 * @param[in,out] _call  the call.
 * @return 2.
 */
static
int
probe_fail_run(
    struct dj_djin_call* _call
)
{
    write_to(_call->err,
             "probe fail: no good\n");

    return 2;
}

/**
 * @brief Runs `bad`: a status past 2.
 *
 * @param[in,out] _call  the call; unused.
 * @return 7.
 */
static
int
probe_bad_run(
    struct dj_djin_call* _call
)
{
    (void)_call;

    return 7;
}

/**
 * @brief Runs `each`: its one block on each of its words, a list of what
 *        each came to.
 *
 * @param[in,out] _call  the call.
 * @return 0; 2 for no `run_block`, a count of blocks other than one, or
 *         trouble a block came to.
 */
static
int
probe_each_run(
    struct dj_djin_call* _call
)
{
    // no interpreter, or not one block
    if ( (_call->run_block == nullptr) ||
         (_call->block_count != 1u) )
    {
        return 2;
    }

    const std::vector<std::string> words = operands_of(_call);

    (void)d_value_set_list(_call->output);

    // each word, an item the block runs on
    for (std::size_t i = 0u; i < words.size(); ++i)
    {
        struct dj_value  item;  // filled before it is read
        struct dj_value* slot = d_value_list_push(_call->output);

        d_value_init(&item);
        (void)d_value_set_text(&item,
                               words[i].data(),
                               words[i].size());

        const int status = _call->run_block(_call,
                                            &_call->blocks[0],
                                            &item,
                                            slot);

        d_value_clear(&item);

        // trouble the block came to
        if (status == 2)
        {
            return 2;
        }
    }

    return 0;
}

/**
 * @brief Runs `info`, and `raw`: each block's place among the words and its
 *        text, as `PLACE[TEXT]`, an `r` after the place of a raw block.
 *
 * @param[in,out] _call  the call.
 * @return 0.
 */
static
int
probe_info_run(
    struct dj_djin_call* _call
)
{
    std::string text;

    // each block
    for (std::size_t i = 0u; i < _call->block_count; ++i)
    {
        const bool raw =
            (_call->blocks[i].kind == (re_std::uint32_t)D_DJIN_BLOCK_RAW);

        text += std::to_string(_call->blocks[i].argument) +
                ( (raw) ? "r" : "" ) + "[" +
                std::string(_call->blocks[i].text,
                            _call->blocks[i].length) + "]";
    }

    write_to(_call->out,
             text.c_str());

    return 0;
}

/**
 * @brief Finds where a raw block of `raw`'s ends: at its first `}`.
 *
 * @param[in]     _text    the bytes after the opening brace.
 * @param[in]     _length  how many.
 * @param[in]     _at      where they start; unused.
 * @param[in,out] _diag    the sink, for a text that runs out; may be null.
 * @param[out]    _end     the first `}`'s offset among the bytes.
 * @return `true` where there is one; `false`, said as incomplete, where the
 *         text ran out first.
 */
static
bool
probe_raw_end(
    const char*                 _text,
    std::size_t                 _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    std::size_t*                _end
)
{
    const struct dj_parse_span nowhere = D_PARSE_SPAN_UNKNOWN;

    (void)_at;

    // each byte, to the first `}`
    for (std::size_t i = 0u; i < _length; ++i)
    {
        // the closing brace
        if (_text[i] == '}')
        {
            *_end = i;

            return true;
        }
    }

    (void)d_parse_diag_emit_flagged(_diag,
                                    D_PARSE_SEVERITY_ERROR,
                                    D_PARSE_DIAG_DOMAIN_USER,
                                    1u,
                                    D_PARSE_DIAG_FLAG_INCOMPLETE,
                                    nowhere,
                                    "probe raw: the block ran out");

    return false;
}

/**
 * @brief Gives `raw`'s `block_end` for any words: a resolver that makes every
 *        `{` after a verb a raw block.
 *
 * @param[in] _words  the words; unused.
 * @return probe_raw_end.
 */
static
DBlockEndFn
every_block_raw(
    const std::vector<std::string>& _words
)
{
    (void)_words;

    return probe_raw_end;
}

// PROBE_COMMANDS
//   constant: probe's commands.
static const struct dj_djin_command PROBE_COMMANDS[] =
{
    D_DJIN_COMMAND("say",
                   "write the words",
                   probe_say_define,
                   probe_say_run),
    D_DJIN_COMMAND("sum",
                   "add the words and the input",
                   probe_words_define,
                   probe_sum_run),
    D_DJIN_COMMAND("has",
                   "say whether an input was given",
                   nullptr,
                   probe_has_run),
    D_DJIN_COMMAND("warn",
                   "write, and warn",
                   nullptr,
                   probe_warn_run),
    D_DJIN_COMMAND("quiet",
                   "do nothing",
                   nullptr,
                   probe_quiet_run),
    D_DJIN_COMMAND("fail",
                   "come to trouble",
                   nullptr,
                   probe_fail_run),
    D_DJIN_COMMAND("bad",
                   "come to a status past 2",
                   nullptr,
                   probe_bad_run),
    D_DJIN_COMMAND("later",
                   "nothing to run yet",
                   nullptr,
                   nullptr),
    D_DJIN_COMMAND_BLOCK("each",
                         "run the block on each word",
                         probe_words_define,
                         probe_each_run,
                         D_DJIN_BLOCK_LANGUAGE,
                         nullptr),
    D_DJIN_COMMAND_BLOCK("info",
                         "write each block's place and text",
                         probe_words_define,
                         probe_info_run,
                         D_DJIN_BLOCK_LANGUAGE,
                         nullptr),
    D_DJIN_COMMAND_BLOCK("raw",
                         "write each raw block's place and text",
                         probe_words_define,
                         probe_info_run,
                         D_DJIN_BLOCK_RAW,
                         probe_raw_end)
};

// PROBE
//   constant: the probe djin.
static const struct dj_djin PROBE =
    D_DJIN("probe",
           "1.0.0",
           "a djin for the suite",
           PROBE_COMMANDS,
           sizeof(PROBE_COMMANDS) / sizeof(PROBE_COMMANDS[0]),
           nullptr);

// EMPTY
//   constant: a djin with no command.
static const struct dj_djin EMPTY =
    D_DJIN("empty",
           "1.0.0",
           "a djin with no command",
           nullptr,
           0u,
           nullptr);

/**
 * @brief Gives the suite's set: probe and empty, registered once.
 *
 * @return the set; `nullptr` where a djin was refused.
 */
static
const struct dj_djin_set*
probe_set()
{
    static const struct dj_djin* room[2];  // filled before it is read
    static struct dj_djin_set    set;      // filled before it is read
    static const bool            made    =
        ( (d_djin_set_init(&set,
                           room,
                           2u,
                           nullptr,
                           nullptr) == D_DJIN_STATUS_OK)  &&
          (d_djin_register(&set,
                           &PROBE) == D_DJIN_STATUS_OK)   &&
          (d_djin_register(&set,
                           &EMPTY) == D_DJIN_STATUS_OK) );

    return (made) ? &set : nullptr;
}

/**
 * @brief Finds one of probe's commands by its name.
 *
 * @param[in] _name  the name.
 * @return the command.
 */
static
const struct dj_djin_command&
command_of(
    const char* _name
)
{
    const struct dj_djin_command* const found =
        d_djin_command_find(&PROBE,
                            _name,
                            std::strlen(_name));

    return (found != nullptr) ? *found : PROBE_COMMANDS[0];
}

/**
 * @brief Makes the scripts' commands: the set's djins, and `upper`.
 *
 * @return the commands.
 */
static
DCommands
table()
{
    DCommands out;

    out.add("upper",
            [](const std::vector<std::string>&,
               const DValue& _in)
            {
                std::string text = _in.as_text();

                // each letter, upper-cased
                for (char& c : text)
                {
                    c = (char)std::toupper((unsigned char)c);
                }

                return DOutcome{ DValue::of_text(text), 0, "", 0u, 0u };
            });

    // the djins, where the set was made
    if (probe_set() != nullptr)
    {
        add_djins(out,
                  *probe_set());
    }

    return out;
}

/**
 * @brief Whether an outcome is the value, status and message given.
 *
 * @param[in] _what     what came to it, for the note.
 * @param[in] _out      the outcome.
 * @param[in] _value    the value it should be.
 * @param[in] _status   the status it should be.
 * @param[in] _message  the message it should be.
 * @return `true` if it is.
 */
static
bool
came_to(
    const char*     _what,
    const DOutcome& _out,
    const DValue&   _value,
    int             _status,
    const char*     _message
)
{
    const bool held = ( (_out.result == _value)   &&
                        (_out.status == _status)  &&
                        (_out.message == _message) );

    // it came to something else: said
    if (!held)
    {
        D_TEST_NOTE("%s came to %s, status %d, message '%s'",
                    _what,
                    _out.result.show().c_str(),
                    _out.status,
                    _out.message.c_str());
    }

    return D_TEST_EXPECT(held);
}

/**
 * @brief Whether a line, run with the scripts' commands, comes to the value,
 *        status and message given.
 *
 * @param[in] _text     the line.
 * @param[in] _value    the value it should come to.
 * @param[in] _status   the status it should come to.
 * @param[in] _message  the message it should come to.
 * @return `true` if it does.
 */
static
bool
runs_as(
    const char*   _text,
    const DValue& _value,
    int           _status,
    const char*   _message
)
{
    const DCommands table_of = table();

    return came_to(_text,
                   evaluate(parse_script(_text),
                            table_of),
                   _value,
                   _status,
                   _message);
}

/**
 * @brief Whether a text holds another.
 *
 * @param[in] _what    what the text is, for the note.
 * @param[in] _text    the text.
 * @param[in] _needle  what it should hold.
 * @return `true` if it does.
 */
static
bool
holds(
    const char*        _what,
    const std::string& _text,
    const char*        _needle
)
{
    const bool held = (_text.find(_needle) != std::string::npos);

    // it does not: said
    if (!held)
    {
        D_TEST_NOTE("%s does not hold '%s': '%s'",
                    _what,
                    _needle,
                    _text.c_str());
    }

    return D_TEST_EXPECT(held);
}


//==============================================================================
// 1.  A CALL
//==============================================================================

/*
d_tests_interp_djins_run
  A djin's command run: its words parsed by its own `define`, and what it
came to.
  Tests the following:
  - the command's words are parsed by its `define`, its name first: its
    operands, and a flag by its short name
  - a command that leaves no value comes to the text it wrote; one that
    leaves a value, to the value; one that does neither, to nothing
  - its status: 0 yes, 1 no
  - the value given is the call's input, and nothing is none
  - what it wrote to standard error is the message, whatever its status,
    its last newline left off
  - no words at all run the command with none
*/
bool
d_tests_interp_djins_run()
{
    bool held = D_TEST_EXPECT(probe_set() != nullptr);

    held = ( (came_to("say a b",
                      run(PROBE,
                          command_of("say"),
                          { "say", "a", "b" },
                          DValue()),
                      DValue::of_text("a b\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("say -u a b",
                      run(PROBE,
                          command_of("say"),
                          { "say", "-u", "a", "b" },
                          DValue()),
                      DValue::of_text("A B\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("sum 2 3",
                      run(PROBE,
                          command_of("sum"),
                          { "sum", "2", "3" },
                          DValue()),
                      DValue::of_integer(5),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("sum 4, given 10",
                      run(PROBE,
                          command_of("sum"),
                          { "sum", "4" },
                          DValue::of_integer(10)),
                      DValue::of_integer(14),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("sum",
                      run(PROBE,
                          command_of("sum"),
                          { "sum" },
                          DValue()),
                      DValue::of_integer(0),
                      1,
                      "")) &&
             (held) );
    held = ( (came_to("sum, no words",
                      run(PROBE,
                          command_of("sum"),
                          {},
                          DValue()),
                      DValue::of_integer(0),
                      1,
                      "")) &&
             (held) );
    held = ( (came_to("has",
                      run(PROBE,
                          command_of("has"),
                          { "has" },
                          DValue()),
                      DValue::of_truth(false),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("has, given x",
                      run(PROBE,
                          command_of("has"),
                          { "has" },
                          DValue::of_text("x")),
                      DValue::of_truth(true),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("warn",
                      run(PROBE,
                          command_of("warn"),
                          { "warn" },
                          DValue()),
                      DValue::of_text("done"),
                      0,
                      "careful")) &&
             (held) );
    held = ( (came_to("quiet",
                      run(PROBE,
                          command_of("quiet"),
                          { "quiet" },
                          DValue()),
                      DValue(),
                      0,
                      "")) &&
             (held) );

    return held;
}

/*
d_tests_interp_djins_parse
  The words a command's parse does not go on with.
  Tests the following:
  - --help writes the command's help, named as the djin and its command,
    status 0, and the command does not run
  - an option the command has not, and an operand one that takes none was
    given, are trouble, the parse's failure the message
*/
bool
d_tests_interp_djins_parse()
{
    const DOutcome help    = run(PROBE,
                                 command_of("say"),
                                 { "say", "--help" },
                                 DValue());
    const DOutcome unknown = run(PROBE,
                                 command_of("say"),
                                 { "say", "--nope", "a" },
                                 DValue());
    const DOutcome extra   = run(PROBE,
                                 command_of("has"),
                                 { "has", "x" },
                                 DValue());
    bool           held    = true;

    held = ( (D_TEST_EXPECT(help.status == 0)) &&
             (held) );
    held = ( (holds("say --help",
                    help.result.as_text(),
                    "probe say")) &&
             (held) );
    held = ( (holds("say --help",
                    help.result.as_text(),
                    "--upper")) &&
             (held) );
    held = ( (D_TEST_EXPECT( ( (unknown.status == 2) &&
                               (unknown.result == DValue()) ) )) &&
             (held) );
    held = ( (holds("say --nope a",
                    unknown.message,
                    "--nope")) &&
             (held) );
    held = ( (D_TEST_EXPECT(extra.status == 2)) &&
             (held) );
    held = ( (holds("has x",
                    extra.message,
                    "x")) &&
             (held) );

    return held;
}

/*
d_tests_interp_djins_trouble
  A call's troubles.
  Tests the following:
  - a command with nothing to run yet is trouble, said so
  - blocks given to a command that takes none, or a raw block, are trouble
  - trouble a command came to takes what it wrote to standard error as its
    message; with nothing written, that it failed
  - a status past 2 is trouble
*/
bool
d_tests_interp_djins_trouble()
{
    bool held = true;

    held = ( (came_to("later",
                      run(PROBE,
                          command_of("later"),
                          { "later" },
                          DValue()),
                      DValue(),
                      2,
                      "probe later has nothing to run yet")) &&
             (held) );
    held = ( (runs_as("probe say x { a }",
                      DValue(),
                      2,
                      "probe say takes no block of the language")) &&
             (held) );
    held = ( (runs_as("probe raw { a }",
                      DValue(),
                      2,
                      "probe raw takes no block of the language")) &&
             (held) );
    held = ( (came_to("fail",
                      run(PROBE,
                          command_of("fail"),
                          { "fail" },
                          DValue()),
                      DValue(),
                      2,
                      "probe fail: no good")) &&
             (held) );
    held = ( (came_to("bad",
                      run(PROBE,
                          command_of("bad"),
                          { "bad" },
                          DValue()),
                      DValue(),
                      2,
                      "probe bad: failed")) &&
             (held) );

    return held;
}


//==============================================================================
// 2.  A SCRIPT
//==============================================================================

/*
d_tests_interp_djins_script
  A set's djins as a script's commands.
  Tests the following:
  - a djin's command is named by two words, the djin's and its own, the
    words after them its arguments
  - in a pipeline, each stage's value is the next one's input; in a
    sequence, the last command's outcome
  - a djin named alone, or with a command it has not, is trouble, its
    commands named
  - trouble a djin's command came to is said at the command's span
  - a djin with no command is no command
*/
bool
d_tests_interp_djins_script()
{
    const DCommands table_of = table();
    bool            held     = true;

    held = ( (runs_as("probe say a b",
                      DValue::of_text("a b\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe sum 2 3 | probe sum 1",
                      DValue::of_integer(6),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe sum 1 ; probe say -u x",
                      DValue::of_text("X\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe say ab | upper",
                      DValue::of_text("AB\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe",
                      DValue(),
                      2,
                      "probe: which command? its commands: say, sum, has, "
                      "warn, quiet, fail, bad, later, each, info, raw")) &&
             (held) );
    held = ( (runs_as("probe nosuch",
                      DValue(),
                      2,
                      "probe has no command 'nosuch'; its commands: say, "
                      "sum, has, warn, quiet, fail, bad, later, each, info, "
                      "raw")) &&
             (held) );
    held = ( (runs_as("empty x",
                      DValue(),
                      2,
                      "no command is named 'empty'")) &&
             (held) );

    const DOutcome failed = evaluate(parse_script("probe sum 1 ; probe fail"),
                                     table_of);

    held = ( (D_TEST_EXPECT( ( (failed.status == 2)                       &&
                               (failed.message == "probe fail: no good")  &&
                               (failed.offset == 14u)                     &&
                               (failed.length == 10u) ) )) &&
             (held) );

    return held;
}

/*
d_tests_interp_djins_blocks
  Blocks of the language given to a djin's command.
  Tests the following:
  - each block is given its text, between its braces as written, and its
    place: how many of the command's words came before it
  - `run_block` runs a block on an item, with the script's commands, a
    djin's among them, and gives what it came to
  - braces holding nothing come to nothing
  - trouble inside a block is passed on at its own span, its message kept
*/
bool
d_tests_interp_djins_blocks()
{
    const DCommands table_of = table();
    bool            held     = true;

    held = ( (runs_as("probe info a { x } b {y | z}",
                      DValue::of_text("1[ x ]2[y | z]"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe info { }",
                      DValue::of_text("0[ ]"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe each a bb { upper }",
                      DValue::of_list({ DValue::of_text("A"),
                                        DValue::of_text("BB") }),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe each a { probe say -u x | upper }",
                      DValue::of_list({ DValue::of_text("X\n") }),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe each a b { }",
                      DValue::of_list({ DValue(),
                                        DValue() }),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("probe each a { probe each b c { upper } }",
                      DValue::of_list({ DValue::of_list(
                                            { DValue::of_text("B"),
                                              DValue::of_text("C") }) }),
                      0,
                      "")) &&
             (held) );

    const DOutcome inside =
        evaluate(parse_script("probe each a b { probe fail }"),
                 table_of);

    held = ( (D_TEST_EXPECT( ( (inside.status == 2)                       &&
                               (inside.message == "probe fail: no good")  &&
                               (inside.offset == 17u)                     &&
                               (inside.length == 10u) ) )) &&
             (held) );

    return held;
}

/*
d_tests_interp_djins_raw
  Raw blocks given to a djin's command.
  Tests the following:
  - the set's resolver gives a command's `block_end` for its two words
    where it takes a raw block, and nothing for a djin or a command the set
    has not, or one that takes none
  - read with it, a raw block reaches its command with its text, its place
    among the command's operands and its kind, in a pipeline too
  - a raw block the text ends inside is incomplete, as `block_end` says
  - a raw block given to a command that takes blocks of the language is
    trouble
*/
bool
d_tests_interp_djins_raw()
{
    const DCommands  table_of = table();
    const DRawBlocks raw      = (probe_set() != nullptr)
                                ? raw_blocks(*probe_set())
                                : DRawBlocks();
    bool             held     = D_TEST_EXPECT(static_cast<bool>(raw));

    // no resolver: nothing more to check
    if (!held)
    {
        return false;
    }

    held = ( (D_TEST_EXPECT( ( (raw({ "probe", "raw" }) == probe_raw_end)  &&
                               (raw({ "probe", "say" }) == nullptr)        &&
                               (raw({ "probe", "nosuch" }) == nullptr)     &&
                               (raw({ "nope", "raw" }) == nullptr)         &&
                               (raw({ "probe" }) == nullptr) ) )) &&
             (held) );

    const DOutcome given = evaluate(parse_script("probe raw a { x \"y\" } b",
                                                 raw),
                                    table_of);
    const DOutcome piped = evaluate(parse_script("probe raw { x } | upper",
                                                 raw),
                                    table_of);
    const DOutcome wrong = evaluate(parse_script("probe info { x }",
                                                 every_block_raw),
                                    table_of);

    held = ( (came_to("probe raw a { x \"y\" } b",
                      given,
                      DValue::of_text("1r[ x \"y\" ]"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("probe raw { x } | upper",
                      piped,
                      DValue::of_text("0R[ X ]"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("probe info { x }, raw",
                      wrong,
                      DValue(),
                      2,
                      "probe info takes no raw block")) &&
             (held) );
    held = ( (D_TEST_EXPECT(parse_script("probe raw { x",
                                         raw).incomplete())) &&
             (held) );

    return held;
}


//==============================================================================
// THE SUITE
//==============================================================================

// dj_tests_interp_djins
//   constant: the suite's sections, in the order they run.
static const struct dj_test_case_spec dj_tests_interp_djins[] =
{
    { "interp_djins_run",
      "a djin's command: its words parsed by its define; what it came to",
      d_tests_interp_djins_run, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_djins_parse",
      "the words a command's parse does not go on with: help, refusals",
      d_tests_interp_djins_parse, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_djins_trouble",
      "nothing to run, blocks not taken, failures, a status past 2",
      d_tests_interp_djins_trouble, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_djins_script",
      "a set's djins as a script's commands, by their two words",
      d_tests_interp_djins_script, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_djins_blocks",
      "blocks given to a djin's command, run through run_block",
      d_tests_interp_djins_blocks, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_djins_raw",
      "raw blocks given to a djin's command, read by the set's resolver",
      d_tests_interp_djins_raw, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_tests_interp_djins_blocks_spec
//   constant: the suite's one block.
static const struct dj_test_block_spec dj_tests_interp_djins_blocks_spec[] =
{
    { "djins",
      "a djin's commands run by the command language",
      dj_tests_interp_djins,
      sizeof(dj_tests_interp_djins) / sizeof(dj_tests_interp_djins[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

const struct dj_test_module_spec dj_tests_interp_djins_module =
{
    "interp",
    "a djin's commands run by the interpreter (djins.hpp)",
    dj_tests_interp_djins_blocks_spec,
    1u,
    NULL,
    NULL,
    NULL
};

#else  // below C++11

// below the interpreter's floor the module has no blocks
const struct dj_test_module_spec dj_tests_interp_djins_module =
{
    "interp",
    "a djin's commands run by the interpreter: none below C++11",
    NULL,
    0u,
    NULL,
    NULL,
    NULL
};


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
