/*******************************************************************************
* djinterp [interp]                                           skeleton_tests.cpp
*
* The suite of the interpreter's skeleton, declared in skeleton_tests.hpp.
*   Each reading case is a text and the term it reads as, written as an
* s-expression (script::sexpr), compared as text by DTest's text check
* (check_text), which notes where two texts part; each refusal a text and the
* place of its first error. The running cases use a table of small commands:
* `echo` gives its words as text, `upper` its input upper-cased, `count` its
* input's length, `no` comes to status 1, `fail` to trouble, `throws` throws,
* and `seen` notes that it ran, so that a case can say which stages a pipeline
* ran, and which operands a predicate did. `quiet` and `nope` come to nothing,
* status 0 and 1, a status alone; `pair` and `reals` to lists, `rec` and `cer`
* to records, alike by the language's rule; `words` to its words, a list of
* texts. Four take blocks: `each` runs its block on each item of its input,
* a list of what each came to; `where` keeps the items its block comes to yes
* for; `once` runs its block once, on its input; and `blocks` says how many
* words, blocks and empty blocks it was given.
*   The raw blocks' cases read with a resolver of their own, raw_of: its
* dialect's block ends at the first `}` outside double quotes, and refuses
* a `@`; `past` finds an end past the text, as no `block_end` should.
*
*
* requires:  C++11 <--> C++23
* path:      /tests/djinterp/modules/interp/cpp/skeleton_tests.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./skeleton_tests.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cctype>     // std::toupper
#include <cstddef>    // std::size_t
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
#include <utility>    // std::move
#include <vector>     // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // the sink
#include "../../../../../inc/djinterp/modules/interp/cpp/evaluate.hpp"  // the fold
#include "../../../../../inc/djinterp/modules/interp/cpp/language.hpp"  // the reader
#include "../../../../../inc/djinterp/modules/interp/cpp/spine.hpp"  // the spine, beside it
#include "../../../../../inc/djinterp/modules/test/cpp/test_text.hpp"  // check_text
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t, re_std::uint32_t


using djinterp::interp::DBlock;
using djinterp::interp::DBlockEndFn;
using djinterp::interp::DCommands;
using djinterp::interp::DOutcome;
using djinterp::interp::DRawBlocks;
using djinterp::interp::DScript;
using djinterp::interp::DValue;
using djinterp::interp::evaluate;
using djinterp::interp::evaluate_each;
using djinterp::interp::parse_script;
using djinterp::interp::parse_script_argv;


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// DReadCase
//   struct: a text, and the term it reads as.
struct DReadCase
{
    const char* text;
    const char* term;
};

/**
 * @brief Whether each case reads, without an error, as its term.
 *
 * @param[in] _cases  the cases: a text, and the term it reads as.
 * @param[in] _count  how many cases.
 * @param[in] _raw    the reader's resolver of raw blocks; empty, the
 *                    default, for none.
 * @return `true` if every case held.
 *
 * The term is checked as text, named by the case's text; an error is said with
 * its message.
 */
static
bool
reads_as(
    const DReadCase*  _cases,
    std::size_t       _count,
    const DRawBlocks& _raw = DRawBlocks()
)
{
    bool held = true;

    // each case
    for (std::size_t i = 0u; i < _count; ++i)
    {
        const DScript read = parse_script(_cases[i].text,
                                          _raw);

        // an error: said with its message
        if ( (!read.ok()) &&
             (!read.errors().empty()) )
        {
            D_TEST_NOTE("'%s' read with an error: %s",
                        _cases[i].text,
                        read.errors().front().message.c_str());
        }

        held = ( (D_TEST_EXPECT(read.ok())) &&
                 (held) );
        held = ( (djinterp::test::check_text(_cases[i].text,
                                             read.sexpr(),
                                             _cases[i].term)) &&
                 (held) );
    }

    return held;
}

/**
 * @brief Finds where a raw block of the suite's dialect ends: at the first
 *        `}` outside double quotes, in which `\` escapes the next byte.
 *
 * @param[in]     _text    the bytes after the opening brace.
 * @param[in]     _length  how many.
 * @param[in]     _at      where they start, for the sink's spans; may be
 *                         null.
 * @param[in,out] _diag    the sink, for why not; may be null.
 * @param[out]    _end     the closing brace's offset among the bytes.
 * @return `true` where the block closed; `false` where the text ran out
 *         inside it, said as incomplete, or where a `@` stands outside
 *         quotes, which the dialect refuses.
 */
static
bool
quoted_end(
    const char*                 _text,
    std::size_t                 _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    std::size_t*                _end
)
{
    const re_std::uint32_t from   = (_at != nullptr) ? _at->offset : 0u;
    bool                   quoted = false;

    // each byte, to the brace that closes the block
    for (std::size_t i = 0u; i < _length; ++i)
    {
        const char             c    = _text[i];
        const struct dj_parse_span here =
        {
            0u,
            from + (re_std::uint32_t)i,
            1u,
            0u,
            0u
        };

        // an escape in quotes: the next byte taken with it
        if ( (quoted) &&
             (c == '\\') )
        {
            ++i;

            continue;
        }

        // a quote: in, or out
        if (c == '"')
        {
            quoted = !quoted;

            continue;
        }

        // the closing brace
        if ( (!quoted) &&
             (c == '}') )
        {
            *_end = i;

            return true;
        }

        // a byte the dialect refuses: an error the end did not leave open
        if ( (!quoted) &&
             (c == '@') )
        {
            (void)d_parse_diag_emit_flagged(_diag,
                                            D_PARSE_SEVERITY_ERROR,
                                            D_PARSE_DIAG_DOMAIN_USER,
                                            1u,
                                            0u,
                                            here,
                                            "the dialect refuses '@'");

            return false;
        }
    }

    const struct dj_parse_span end =
    {
        0u,
        from + (re_std::uint32_t)_length,
        0u,
        0u,
        0u
    };

    (void)d_parse_diag_emit_flagged(_diag,
                                    D_PARSE_SEVERITY_ERROR,
                                    D_PARSE_DIAG_DOMAIN_USER,
                                    2u,
                                    D_PARSE_DIAG_FLAG_INCOMPLETE,
                                    end,
                                    "the raw block's text ran out");

    return false;
}

/**
 * @brief Finds a raw block's end past its text, as no `block_end` should.
 *
 * @param[in]  _text    the bytes; unused.
 * @param[in]  _length  how many.
 * @param[in]  _at      where they start; unused.
 * @param[in]  _diag    the sink; unused.
 * @param[out] _end     an offset past the bytes.
 * @return `true`.
 */
static
bool
past_end(
    const char*                 _text,
    std::size_t                 _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    std::size_t*                _end
)
{
    (void)_text;
    (void)_at;
    (void)_diag;
    *_end = _length + 5u;

    return true;
}

/**
 * @brief The suite's resolver of raw blocks: `awkish`, `runraw` and `plain`
 *        take a raw block of the suite's dialect, and `past` one whose end
 *        is found past its text.
 *
 * @param[in] _words  the words since the command began, its verb first.
 * @return the verb's `block_end`; `nullptr` for any other verb.
 */
static
DBlockEndFn
raw_of(
    const std::vector<std::string>& _words
)
{
    const std::string& verb = _words.front();

    // the verbs of the dialect
    if ( (verb == "awkish")  ||
         (verb == "runraw")  ||
         (verb == "plain") )
    {
        return quoted_end;
    }

    return (verb == "past") ? past_end : nullptr;
}

// seen
//   variable: the stages `seen` ran, in order, each by its first word.
static std::string seen;

/**
 * @brief Makes the running cases' commands.
 *
 * @return the commands.
 */
static
DCommands
table()
{
    DCommands out;

    out.add("echo",
            [](const std::vector<std::string>& _argv,
               const DValue&)
            {
                std::string words;

                // the words after the verb, a space between each
                for (std::size_t i = 1u; i < _argv.size(); ++i)
                {
                    words += ( (i > 1u) ? " " : "" ) + _argv[i];
                }

                return DOutcome{ DValue::of_text(words), 0, "", 0u, 0u };
            });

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

    out.add("count",
            [](const std::vector<std::string>&,
               const DValue& _in)
            {
                return DOutcome{ DValue::of_integer((re_std::int64_t)
                                                  _in.as_text().size()),
                                 0, "", 0u, 0u };
            });

    out.add("no",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                return DOutcome{ DValue::of_text("n"), 1, "", 0u, 0u };
            });

    out.add("fail",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                return DOutcome{ DValue(), 2, "fail: failed", 0u, 0u };
            });

    out.add("throws",
            [](const std::vector<std::string>&,
               const DValue&) -> DOutcome
            {
                throw std::runtime_error("boom");
            });

    out.add("quiet",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                return DOutcome{ DValue(), 0, "", 0u, 0u };
            });

    out.add("nope",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                return DOutcome{ DValue(), 1, "", 0u, 0u };
            });

    out.add("pair",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                return DOutcome{ DValue::of_list({ DValue::of_integer(1),
                                                   DValue::of_integer(2) }),
                                 0, "", 0u, 0u };
            });

    out.add("reals",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                return DOutcome{ DValue::of_list({ DValue::of_real(1.0),
                                                   DValue::of_real(2.0) }),
                                 0, "", 0u, 0u };
            });

    out.add("rec",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                const DValue a = DValue::of_integer(1);
                const DValue b = DValue::of_text("x");

                return DOutcome{ DValue::of_record({ { "a", a },
                                                     { "b", b } }),
                                 0, "", 0u, 0u };
            });

    out.add("cer",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                const DValue b = DValue::of_text("x");
                const DValue a = DValue::of_real(1.0);

                return DOutcome{ DValue::of_record({ { "b", b },
                                                     { "a", a } }),
                                 0, "", 0u, 0u };
            });

    out.add("seen",
            [](const std::vector<std::string>& _argv,
               const DValue&                   _in)
            {
                seen += ( (seen.empty()) ? "" : "," ) +
                        ( (_argv.size() > 1u) ? _argv[1] : std::string("?") );

                return DOutcome{ _in, 0, "", 0u, 0u };
            });

    out.add("words",
            [](const std::vector<std::string>& _argv,
               const DValue&)
            {
                std::vector<DValue> items;

                // each word after the verb, a text
                for (std::size_t i = 1u; i < _argv.size(); ++i)
                {
                    items.push_back(DValue::of_text(_argv[i]));
                }

                return DOutcome{ DValue::of_list(items), 0, "", 0u, 0u };
            });

    out.add_blocks("each",
                   [](const std::vector<std::string>&,
                      const std::vector<DBlock>& _blocks,
                      const DValue&              _in) -> DOutcome
                   {
                       std::vector<DValue> results;

                       // each item, its block's value; trouble passed on
                       for (const DValue& item : _in.items())
                       {
                           const DOutcome one = _blocks.front().run(item);

                           // trouble: the whole's
                           if (one.status == 2)
                           {
                               return one;
                           }

                           results.push_back(one.result);
                       }

                       return DOutcome{ DValue::of_list(results), 0, "", 0u,
                                        0u };
                   });

    out.add_blocks("where",
                   [](const std::vector<std::string>&,
                      const std::vector<DBlock>& _blocks,
                      const DValue&              _in) -> DOutcome
                   {
                       std::vector<DValue> kept;

                       // each item its block comes to yes for, kept
                       for (const DValue& item : _in.items())
                       {
                           const DOutcome one = _blocks.front().run(item);

                           // trouble: the whole's
                           if (one.status == 2)
                           {
                               return one;
                           }

                           // yes: kept
                           if (one.status == 0)
                           {
                               kept.push_back(item);
                           }
                       }

                       return DOutcome{ DValue::of_list(kept), 0, "", 0u, 0u };
                   });

    out.add_blocks("once",
                   [](const std::vector<std::string>&,
                      const std::vector<DBlock>& _blocks,
                      const DValue&              _in) -> DOutcome
                   {
                       return (_blocks.empty())
                              ? DOutcome{ DValue(), 2, "once: no block", 0u,
                                          0u }
                              : _blocks.front().run(_in);
                   });

    out.add_blocks("blocks",
                   [](const std::vector<std::string>& _argv,
                      const std::vector<DBlock>&      _blocks,
                      const DValue&)
                   {
                       std::size_t empties = 0u;

                       // each block that holds nothing, counted
                       for (const DBlock& each : _blocks)
                       {
                           empties += (each.empty()) ? 1u : 0u;
                       }

                       return DOutcome{ DValue::of_text(
                                            std::to_string(_argv.size()) +
                                            ":" +
                                            std::to_string(_blocks.size()) +
                                            ":" +
                                            std::to_string(empties)),
                                        0, "", 0u, 0u };
                   });

    return out;
}

/**
 * @brief Whether a line comes to a value and a status.
 *
 * @param[in] _text    the line.
 * @param[in] _input   the value the line runs on.
 * @param[in] _value   the value it should come to.
 * @param[in] _status  the status it should come to.
 * @param[in] _seen    what `seen` should hold afterwards; it is cleared first.
 * @return `true` if the value, the status and `seen` are as given.
 */
static
bool
runs_as(
    const char*   _text,
    const DValue& _input,
    const DValue& _value,
    int           _status,
    const char*   _seen
)
{
    const DCommands table_of = table();

    seen = "";

    const DOutcome out  = evaluate(parse_script(_text),
                                   table_of,
                                   _input);
    const bool     held = ( (out.result == _value)   &&
                            (out.status == _status)  &&
                            (seen == _seen) );

    // it came to something else: said
    if (!held)
    {
        D_TEST_NOTE("'%s' came to %s, status %d, seen '%s' (%s)",
                    _text,
                    out.result.show().c_str(),
                    out.status,
                    seen.c_str(),
                    out.message.c_str());
    }

    return D_TEST_EXPECT(held);
}

/**
 * @brief Evaluates a text a statement at a time and says what each came to.
 *
 * @param[in]  _text   the text, read with no resolver.
 * @param[in]  _stop   how many outcomes to take before saying stop; 0 for
 *                     none.
 * @param[out] _given  receives each outcome given, its value shown and its
 *                     status after a colon, joined by commas.
 * @return what evaluate_each came to.
 */
static
DOutcome
each_of(
    const char*  _text,
    std::size_t  _stop,
    std::string* _given
)
{
    const DCommands table_of = table();
    std::size_t     taken    = 0u;

    *_given = "";
    seen    = "";

    return evaluate_each(parse_script(_text),
                         table_of,
                         [&](const DOutcome& _outcome) -> bool
                         {
                             *_given += (_given->empty()) ? "" : ",";
                             *_given += _outcome.result.show() + ":" +
                                        std::to_string(_outcome.status);
                             ++taken;

                             return ( (_stop == 0u) ||
                                      (taken < _stop) );
                         });
}


//==============================================================================
// 1.  READING A LINE
//==============================================================================

/*
d_tests_interp_read_terms
  Lines read as their terms: commands, `;`, `|`, newlines, groups.
  Tests the following:
  - a command takes the words after its verb as leaves
  - `|` and `;` flatten into one node each, `;` the looser
  - a newline is `;`; blank lines, and a newline after `|`, `;` or `(`, or
    before `)`, are passed over
  - a `;` may end a sequence, inside brackets too
  - brackets group, and leave no node
*/
bool
d_tests_interp_read_terms()
{
    static const DReadCase cases[] =
    {
        { "ls -l | grep x ; echo done",
          "seq(pipe(cmd(ls, -l), cmd(grep, x)), cmd(echo, done))" },
        { "a | b | c",          "pipe(cmd(a), cmd(b), cmd(c))" },
        { "a ; b ; c",          "seq(cmd(a), cmd(b), cmd(c))" },
        { "(a ; b) | c",        "pipe(seq(cmd(a), cmd(b)), cmd(c))" },
        { "a | (b ; c) | d",    "pipe(cmd(a), seq(cmd(b), cmd(c)), cmd(d))" },
        { "((a))",              "cmd(a)" },
        { "a\nb",               "seq(cmd(a), cmd(b))" },
        { "\n\na x\n\n\nb\n",   "seq(cmd(a, x), cmd(b))" },
        { "a |\n  b",           "pipe(cmd(a), cmd(b))" },
        { "a ;\nb",             "seq(cmd(a), cmd(b))" },
        { "a ;",                "cmd(a)" },
        { "(a ;) | b",          "pipe(cmd(a), cmd(b))" },
        { "(\n a\n)",           "cmd(a)" }
    };

    return reads_as(cases,
                    sizeof(cases) / sizeof(cases[0]));
}

/*
d_tests_interp_read_words
  Words: quotes, escapes, comments, words as written.
  Tests the following:
  - a word is a run of bare and quoted parts, quotes taken off: single
    quotes literal, `\"` and `\\` read in double quotes
  - a keyword or an operator quoted is a word
  - `#` begins a comment only where a token could
  - `=`, `-1`, `-ofile`, a dotted option and a path are words as written
*/
bool
d_tests_interp_read_words()
{
    static const DReadCase cases[] =
    {
        { "echo 'a b' \"c \\\"d\\\" \\\\\" e'f'g",
          "cmd(echo, a b, c \"d\" \\, efg)" },
        { "echo 'and' \"|\" ';'",       "cmd(echo, and, |, ;)" },
        { "echo x # a comment\ny",      "seq(cmd(echo, x), cmd(y))" },
        { "echo C# a#b",                "cmd(echo, C#, a#b)" },
        { "# only a comment\necho",     "cmd(echo)" },
        { "make CC=gcc -j4",            "cmd(make, CC=gcc, -j4)" },
        { "ls -1 -ofile --a.b=2 ./x/y", "cmd(ls, -1, -ofile, --a.b=2, ./x/y)" },
        { "echo a\tb",                  "cmd(echo, a, b)" },
        { "echo a\r\nb",                "seq(cmd(echo, a), cmd(b))" }
    };

    return reads_as(cases,
                    sizeof(cases) / sizeof(cases[0]));
}

/*
d_tests_interp_read_refused
  What a line cannot be, each at its first error.
  Tests the following:
  - an operand missing, at either side of `|` or between two `;`
  - an unclosed bracket, and an unopened one
  - a second comparison beside a first; a keyword or a comparison with an
    operand missing; a literal followed by a word
  - a brace where no verb takes it, one never opened, one left open, and a
    block a `)` breaks into
  - an unclosed quote, at the quote
  - nothing to read
  - each with its first error's place, and no root
*/
bool
d_tests_interp_read_refused()
{
    static const struct
    {
        const char*      text;
        re_std::uint32_t offset;
    } cases[] =
    {
        { "a |",       3u },
        { "| a",       0u },
        { "a ; ; b",   4u },
        { "(a",        0u },
        { "a )",       2u },
        { "a == b == c", 7u },
        { "a < b <= c", 6u },
        { "not",       3u },
        { "a and",     5u },
        { "or a",      0u },
        { "a ==",      4u },
        { "'x' y",     4u },
        { "{ a }",     0u },
        { "a | { b }", 4u },
        { "a }",       2u },
        { "a { b",     2u },
        { "a { b ) }", 6u },
        { "echo 'x",   5u },
        { "echo \"x",  5u },
        { "",          0u },
        { "\n  \n",    4u }
    };
    bool held = true;

    // each line the reader refuses
    for (const auto& each : cases)
    {
        const DScript read    = parse_script(each.text);
        const bool    refused = ( (!read.ok())              &&
                                  (!read.errors().empty())  &&
                                  (read.term() == nullptr)  &&
                                  (read.sexpr().empty()) );

        // read, or refused at another offset
        if ( (!refused) ||
             (read.errors().front().offset != each.offset) )
        {
            D_TEST_NOTE("'%s': %s at %u",
                        each.text,
                        (refused) ? read.errors().front().message.c_str()
                                  : "read without an error",
                        (refused) ? (unsigned)read.errors().front().offset
                                  : 0u);
        }

        held = ( (D_TEST_EXPECT( (refused) &&
                                 (read.errors().front().offset ==
                                  each.offset) )) &&
                 (held) );
    }

    return held;
}

/*
d_tests_interp_read_logic
  `and`, `or`, `not`, the comparisons and literals, by precedence.
  Tests the following:
  - `or` looser than `and`, `and` than `not`, `not` than a comparison;
    `or` and `and` flattened; `|` looser than them all (decision 3)
  - each comparison a node of two, its operands commands or literals
  - a NUMBER and a STRING are literals where a command could stand, and a
    command's arguments after its verb; a STRING in quotes in the term
  - a predicate continued on the next line after its operator
  - a command line reads as its line
*/
bool
d_tests_interp_read_logic()
{
    static const DReadCase cases[] =
    {
        { "a and b",                "and(cmd(a), cmd(b))" },
        { "a and b and c",          "and(cmd(a), cmd(b), cmd(c))" },
        { "a or b and c",           "or(cmd(a), and(cmd(b), cmd(c)))" },
        { "a and b or c",           "or(and(cmd(a), cmd(b)), cmd(c))" },
        { "not a and b",            "and(not(cmd(a)), cmd(b))" },
        { "not not a",              "not(not(cmd(a)))" },
        { "not a == b",             "not(==(cmd(a), cmd(b)))" },
        { "test -f x and test -r x | report",
          "pipe(and(cmd(test, -f, x), cmd(test, -r, x)), cmd(report))" },
        { "size > 100",             ">(cmd(size), 100)" },
        { "a == 'x'",               "==(cmd(a), \"x\")" },
        { "a != b ; c <= -1.5",
          "seq(!=(cmd(a), cmd(b)), <=(cmd(c), -1.5))" },
        { "n >= 2 or name =~ 'a.*'",
          "or(>=(cmd(n), 2), =~(cmd(name), \"a.*\"))" },
        { "(a == b) == c",          "==(==(cmd(a), cmd(b)), cmd(c))" },
        { "a < (b)",                "<(cmd(a), cmd(b))" },
        { "echo 'x' 3 -1.5 \"y\"z", "cmd(echo, x, 3, -1.5, yz)" },
        { "-1 < 2",                 "<(-1, 2)" },
        { "'and'",                  "\"and\"" },
        { "a and\n  b",             "and(cmd(a), cmd(b))" },
        { "a ==\n b",               "==(cmd(a), cmd(b))" },
        { "not\n a",                "not(cmd(a))" }
    };
    const DScript          words   = djinterp::interp::parse_script_argv(
        { "size", ">", "100", "and", "not", "x", "==", "-2" });
    const DScript          line    = parse_script("size > 100 and not x == -2");
    bool                   held    = reads_as(cases,
                                              sizeof(cases) / sizeof(cases[0]));

    held = ( (D_TEST_EXPECT( (words.ok())                                     &&
                             (words.sexpr() == line.sexpr())                  &&
                             (words.sexpr() ==
                              "and(>(cmd(size), 100), not(==(cmd(x), -2)))")  &&
                             (words.tokens()[2].cls ==
                              djinterp::interp::token_number) )) &&
             (held) );

    return held;
}

/*
d_tests_interp_read_blocks
  Blocks: a command's arguments, read as sequences.
  Tests the following:
  - a block after a verb is a `block` node among the command's arguments, in
    the order written, words before and after it
  - its braces hold a sequence, with pipelines, predicates and groups, or
    nothing; braces need no blank beside them
  - a newline after `{` or before `}`, and a `;` before `}`, are passed over;
    a newline between two pipelines inside is `;`
  - a block inside a block, two blocks, and a block before `|`
  - a command line's `{` and `}` words read as the line's do
*/
bool
d_tests_interp_read_blocks()
{
    static const DReadCase cases[] =
    {
        { "each { a }",           "cmd(each, block(cmd(a)))" },
        { "x { }",                "cmd(x, block())" },
        { "x {}",                 "cmd(x, block())" },
        { "x {\n}",               "cmd(x, block())" },
        { "x {a}",                "cmd(x, block(cmd(a)))" },
        { "x { a | b ; c }",
          "cmd(x, block(seq(pipe(cmd(a), cmd(b)), cmd(c))))" },
        { "x {\n  a\n  b\n}",     "cmd(x, block(seq(cmd(a), cmd(b))))" },
        { "x { a ; }",            "cmd(x, block(cmd(a)))" },
        { "x a { b } c",          "cmd(x, a, block(cmd(b)), c)" },
        { "x { a } { b }",        "cmd(x, block(cmd(a)), block(cmd(b)))" },
        { "x { y { z } }",        "cmd(x, block(cmd(y, block(cmd(z)))))" },
        { "where { size > 100 }", "cmd(where, block(>(cmd(size), 100)))" },
        { "x { not a or b }",     "cmd(x, block(or(not(cmd(a)), cmd(b))))" },
        { "x { (a) }",            "cmd(x, block(cmd(a)))" },
        { "x { a } | y",          "pipe(cmd(x, block(cmd(a))), cmd(y))" },
        { "x { a }\ny",           "seq(cmd(x, block(cmd(a))), cmd(y))" }
    };
    const DScript argv = parse_script_argv({ "x", "{", "a", ">", "1", "}" });
    bool          held = reads_as(cases,
                                  sizeof(cases) / sizeof(cases[0]));

    held = ( (djinterp::test::check_text("x { a > 1 }, as words",
                                         argv.sexpr(),
                                         "cmd(x, block(>(cmd(a), 1)))")) &&
             (held) );

    return held;
}

/*
d_tests_interp_read_incomplete
  A text that ended before what it opened was closed, and one that did not.
  Tests the following:
  - a block, a bracket or a quote left open at the end, and an operator
    still waiting for its operand there, make the script incomplete
  - any other error does not, nor does a text read without one
*/
bool
d_tests_interp_read_incomplete()
{
    static const struct
    {
        const char* text;
        bool        incomplete;
    } cases[] =
    {
        { "x { a",       true },
        { "x {\n",       true },
        { "x { y { z }", true },
        { "echo 'x",     true },
        { "echo \"x",    true },
        { "(a",          true },
        { "a |",         true },
        { "a and",       true },
        { "a ==",        true },
        { "a )",         false },
        { "a ; ; b",     false },
        { "{ a }",       false },
        { "a }",         false },
        { "a { b ) }",   false },
        { "a == b == c", false },
        { "x { a }",     false },
        { "a | b",       false }
    };
    bool held = true;

    // each text, incomplete or not
    for (const auto& each : cases)
    {
        const DScript read = parse_script(each.text);

        // not as it should be: said
        if (read.incomplete() != each.incomplete)
        {
            D_TEST_NOTE("'%s': incomplete() is %s (%s)",
                        each.text,
                        (read.incomplete()) ? "true" : "false",
                        (read.errors().empty())
                        ? "no error"
                        : read.errors().front().message.c_str());
        }

        held = ( (D_TEST_EXPECT(read.incomplete() == each.incomplete)) &&
                 (held) );
    }

    return held;
}

/*
d_tests_interp_raw_blocks
  Raw blocks: text in a command's dialect, its end found by the command.
  Tests the following:
  - where the resolver gives the words since a command began a
    `block_end`, the `{` after them opens a raw block, one leaf among the
    command's words, in the order written, its text as written
  - a brace, a `;` or a `)` inside the dialect's text closes nothing
  - a raw block inside a block of the language, after a pipe or a group's
    bracket, and two of them; a word before the verb that takes one, or no
    resolver, leaves a block of the language
  - a raw block the text ends inside is incomplete where its `block_end`
    says so; an error it says otherwise is not, and neither is an end
    found past the text
  - a command given raw blocks has them with their text, place and kind;
    a raw block does not run, and one given to a command that takes no
    block is trouble
*/
bool
d_tests_interp_raw_blocks()
{
    static const DReadCase cases[] =
    {
        { "awkish { print \"}\" }", "cmd(awkish, { print \"}\" })" },
        { "awkish -F, { a } b",     "cmd(awkish, -F,, { a }, b)" },
        { "awkish {}",              "cmd(awkish, {})" },
        { "x | awkish { a; b }",    "pipe(cmd(x), cmd(awkish, { a; b }))" },
        { "each { awkish { a } }",  "cmd(each, block(cmd(awkish, { a })))" },
        { "awkish { a }\ny",        "seq(cmd(awkish, { a }), cmd(y))" },
        { "x { a } ; awkish { b ) }",
          "seq(cmd(x, block(cmd(a))), cmd(awkish, { b ) }))" },
        { "(awkish { a })",         "cmd(awkish, { a })" },
        { "x awkish { a }",         "cmd(x, awkish, block(cmd(a)))" },
        { "x { y } awkish { z }",
          "cmd(x, block(cmd(y)), awkish, block(cmd(z)))" },
        { "awkish { a } { b }",     "cmd(awkish, { a }, { b })" },
        { "each { a } | awkish {\n  p\n}",
          "pipe(cmd(each, block(cmd(a))), cmd(awkish, {\n  p\n}))" }
    };
    static const struct
    {
        const char* text;
        bool        incomplete;
        const char* message;
    } refused[] =
    {
        { "awkish { print",  true,  "the raw block's text ran out" },
        { "awkish { \"}",    true,  "the raw block's text ran out" },
        { "awkish {",        true,  "the raw block's text ran out" },
        { "awkish { @ }",    false, "the dialect refuses '@'" },
        { "past { a }",      false, "a raw block's end past the text" }
    };
    const DRawBlocks raw = raw_of;
    DCommands        commands;
    bool             held  = reads_as(cases,
                                      sizeof(cases) / sizeof(cases[0]),
                                      raw);
    const DScript    plain = parse_script("awkish { print \"}\" }");

    held = ( (djinterp::test::check_text(
                  "with no resolver",
                  plain.sexpr(),
                  "cmd(awkish, block(cmd(print, })))")) &&
             (held) );

    // each refused text, incomplete or not, with its message
    for (const auto& each : refused)
    {
        const DScript read = parse_script(each.text,
                                          raw);
        const bool    as   = ( (!read.ok())                            &&
                               (read.incomplete() == each.incomplete)  &&
                               (!read.errors().empty())                &&
                               (read.errors().front().message ==
                                each.message) );

        // not as it should be: said
        if (!as)
        {
            D_TEST_NOTE("'%s': incomplete() is %s (%s)",
                        each.text,
                        (read.incomplete()) ? "true" : "false",
                        (read.errors().empty())
                        ? "no error"
                        : read.errors().front().message.c_str());
        }

        held = ( (D_TEST_EXPECT(as)) &&
                 (held) );
    }

    commands.add_blocks("awkish",
                        [](const std::vector<std::string>&,
                           const std::vector<DBlock>& _blocks,
                           const DValue&)
                        {
                            std::string out;

                            // each block: its kind, place and text
                            for (const DBlock& block : _blocks)
                            {
                                out += ( (block.raw()) ? "r" : "l" ) +
                                       std::to_string(block.argument()) +
                                       ( (block.empty()) ? "e" : "" ) + "[" +
                                       block.text() + "]";
                            }

                            return DOutcome{ DValue::of_text(out), 0, "", 0u,
                                             0u };
                        });
    commands.add_blocks("runraw",
                        [](const std::vector<std::string>&,
                           const std::vector<DBlock>& _blocks,
                           const DValue&)
                        {
                            return _blocks.front().run(DValue());
                        });
    commands.add("plain",
                 [](const std::vector<std::string>&,
                    const DValue&)
                 {
                     return DOutcome{ DValue(), 0, "", 0u, 0u };
                 });

    const DOutcome given = evaluate(parse_script("awkish -F, { a } b {}",
                                                 raw),
                                    commands);
    const DOutcome ran   = evaluate(parse_script("runraw { x }",
                                                 raw),
                                    commands);
    const DOutcome none  = evaluate(parse_script("plain { x }",
                                                 raw),
                                    commands);

    held = ( (djinterp::test::check_text("awkish -F, { a } b {}",
                                         given.result.as_text(),
                                         "r1[ a ]r2e[]")) &&
             (held) );
    held = ( (D_TEST_EXPECT( ( (ran.status == 2)                         &&
                               (ran.message ==
                                "a raw block is its command's to read")  &&
                               (ran.offset == 7u)                        &&
                               (ran.length == 5u) ) )) &&
             (held) );
    held = ( (D_TEST_EXPECT(
                  ( (none.status == 2) &&
                    (none.message == "'plain' takes no block") ) )) &&
             (held) );

    return held;
}


//==============================================================================
// 2.  READING A COMMAND LINE
//==============================================================================

/*
d_tests_interp_read_argv
  A command line a token a word, as its line reads.
  Tests the following:
  - a word the shell split is one token, whatever its characters; only a
    word that is wholly an operator or a keyword is one
  - the text is the words joined by a space, and each token's span is its
    word's in it
  - a line and its words read as the same term
*/
bool
d_tests_interp_read_argv()
{
    const DScript words = djinterp::interp::parse_script_argv(
        { "ls", "-l", "|", "grep", "x", ";", "echo", "done" });
    const DScript line  = parse_script("ls -l | grep x ; echo done");
    const DScript whole = djinterp::interp::parse_script_argv(
        { "echo", "a;b", "|x", "a b", "(" });
    const DScript split = djinterp::interp::parse_script_argv(
        { "echo", "a;b", "|x", "a b" });
    bool          held  = true;

    held = ( (D_TEST_EXPECT( (words.ok())                      &&
                             (words.tokens().size() == 8u)     &&
                             (words.tokens()[3].offset == 8u)  &&
                             (words.tokens()[3].length == 4u) )) &&
             (held) );
    held = ( (djinterp::test::check_text("words: the line's term",
                                         words.sexpr(),
                                         line.sexpr())) &&
             (held) );
    held = ( (djinterp::test::check_text("words: the text",
                                         words.text(),
                                         "ls -l | grep x ; echo done")) &&
             (held) );
    held = ( (D_TEST_EXPECT(split.ok())) &&
             (held) );
    held = ( (djinterp::test::check_text("words: each one token",
                                         split.sexpr(),
                                         "cmd(echo, a;b, |x, a b)")) &&
             (held) );
    held = ( (D_TEST_EXPECT( (!whole.ok()) &&
                             (!whole.errors().empty()) )) &&
             (held) );

    return held;
}

/*
d_tests_interp_read_beside_spine
  The reader beside the spine, both headers in one unit, as this one has
them: the reader's parse_script and parse_script_argv are named apart from
the spine's parse_line and parse_argv (the audit of 2026-12-21), so that the
unit compiles and each call is the one meant.
  Tests the following:
  - a line read by each: the reader's script of two stages, and the spine's
    pipeline of two, its verbs the line's
  - a command line read by each, as its line reads
*/
bool
d_tests_interp_read_beside_spine()
{
    const std::vector<std::string> words = { "echo", "a", "|", "upper" };
    const DScript                  line  = parse_script("echo a | upper");
    const DScript                  argv  = parse_script_argv(words);
    const djinterp::DResult<djinterp::interp::DCommandPipeline,
                            djinterp::interp::DCliStatus>
        spine_line = djinterp::interp::parse_line("echo a | upper");
    const djinterp::DResult<djinterp::interp::DCommandPipeline,
                            djinterp::interp::DCliStatus>
        spine_argv = djinterp::interp::parse_argv(words);
    bool held = ( (D_TEST_EXPECT(line.ok())) &&
                  (D_TEST_EXPECT(argv.ok())) );

    held = ( (djinterp::test::check_text("the reader's line and its words",
                                         argv.sexpr(),
                                         line.sexpr()))                  &&
             (D_TEST_EXPECT( (spine_line.is_ok())                    &&
                             (spine_line.value().size() == 2u)       &&
                             (spine_line.value()[0].verb == "echo")  &&
                             (spine_line.value()[1].verb == "upper") ))  &&
             (D_TEST_EXPECT( (spine_argv.is_ok()) &&
                             (spine_argv.value().size() == 2u) ))        &&
             (held) );

    return held;
}


//==============================================================================
// 3.  VALUES
//==============================================================================

/*
d_tests_interp_values
  The value's stand-in: each tag, shown and compared.
  Tests the following:
  - each tag made, read back, written as the suites write it
  - equal by tag and payload: an integer is not a real nor a text of it
  - text that is not UTF-8 comes in as bytes
  - a record's key put again keeps its place and takes the later value
  - a copy is deep, a value moved from is nothing, and the tagged value it
    holds reads back as the same value
*/
bool
d_tests_interp_values()
{
    const DValue list   = DValue::of_list({ DValue::of_integer(1),
                                            DValue::of_text("a") });
    const DValue fields = DValue::of_record({ { "k", DValue::of_truth(true) },
                                              { "n", DValue() } });
    bool         held   = true;

    held = ( (D_TEST_EXPECT(DValue().kind() == DValue::nothing)) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: nothing",
                                         DValue().show(),
                                         "nothing")) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: a truth",
                                         DValue::of_truth(false).show(),
                                         "false")) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: an integer",
                                         DValue::of_integer(-3).show(),
                                         "-3")) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: a real",
                                         DValue::of_real(2.5).show(),
                                         "2.5")) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: a text",
                                         DValue::of_text("t").show(),
                                         "\"t\"")) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: bytes",
                                         DValue::of_bytes("abc").show(),
                                         "bytes(3)")) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: a list",
                                         list.show(),
                                         "[1, \"a\"]")) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: a record",
                                         fields.show(),
                                         "{k: true, n: nothing}")) &&
             (held) );
    held =
        ( (D_TEST_EXPECT( (DValue::of_integer(1) == DValue::of_integer(1))  &&
                          (DValue::of_integer(1) != DValue::of_real(1.0))   &&
                          (DValue::of_integer(1) != DValue::of_text("1"))   &&
                          (DValue::of_text("x") != DValue::of_bytes("x"))   &&
                          (list == DValue::of_list(list.items()))           &&
                          (list.items().size() == 2u)                       &&
                          (fields.fields()[0].first == "k") )) &&
          (held) );
    held = ( (D_TEST_EXPECT(DValue::of_text(std::string("\xff",
                                                        1)).kind() ==
                           DValue::bytes)) &&
             (held) );
    held = ( (djinterp::test::check_text("shown: a key put again",
                                         DValue::of_record(
                                            { { "a", DValue::of_integer(1) },
                                              { "b", DValue::of_integer(2) },
                                              { "a", DValue::of_integer(3) } })
                                            .show(),
                                         "{a: 3, b: 2}")) &&
             (held) );

    DValue copy  = list;
    DValue moved = std::move(copy);

    held = ( (D_TEST_EXPECT( (copy.kind() == DValue::nothing)                 &&
                             (moved == list)                                  &&
                             (moved.get() != list.get())                      &&
                             (d_value_tag(list.get()) == D_VALUE_LIST)        &&
                             (DValue::of(list.get()) == list)                 &&
                             (DValue::of(nullptr).kind() == DValue::nothing)  &&
                             (list.size() == 2u)                              &&
                             (fields.size() == 2u)                            &&
                             (DValue::of_integer(1).size() == 0u) )) &&
             (held) );

    return held;
}


//==============================================================================
// 4.  RUNNING
//==============================================================================

/*
d_tests_interp_run_sequences
  `a ; b`: both run, b's outcome; a newline as `;`.
  Tests the following:
  - `a ; b` runs both, and comes to b's value and status, whatever a's
  - each pipeline of a sequence is given the sequence's input
  - a newline runs as `;` does
  - a group's value goes on down a pipeline
*/
bool
d_tests_interp_run_sequences()
{
    bool held = true;

    held = ( (runs_as("echo a ; echo b",
                      DValue(),
                      DValue::of_text("b"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("fail ; seen x",
                      DValue(),
                      DValue(),
                      0,
                      "x")) &&
             (held) );
    held = ( (runs_as("seen x ; no",
                      DValue(),
                      DValue::of_text("n"),
                      1,
                      "x")) &&
             (held) );
    held = ( (runs_as("upper ; seen a ; upper",
                      DValue::of_text("in"),
                      DValue::of_text("IN"),
                      0,
                      "a")) &&
             (held) );
    held = ( (runs_as("seen a\nseen b",
                      DValue(),
                      DValue(),
                      0,
                      "a,b")) &&
             (held) );
    held = ( (runs_as("(echo a ; echo b) | upper",
                      DValue(),
                      DValue::of_text("B"),
                      0,
                      "")) &&
             (held) );

    return held;
}

/*
d_tests_interp_run_each
  A script a statement at a time: each outcome as it comes.
  Tests the following:
  - each statement of the root's sequence is given in turn, a newline's too
  - the last is what evaluate comes to for the same script
  - one statement is given once, a pipeline whole
  - trouble in one is given, and the next runs
  - the caller's stop ends it there, the statements after not run
  - a script of no statement gives nothing and comes to nothing, status 0
  - a script that does not read gives nothing and is trouble
*/
bool
d_tests_interp_run_each()
{
    const DCommands table_of = table();
    bool            held     = true;
    std::string     given;

    const DOutcome two  = each_of("echo a ; echo b\necho c",
                                  0u,
                                  &given);
    const DOutcome same = evaluate(parse_script("echo a ; echo b\necho c"),
                                   table_of);

    held = ( (djinterp::test::check_text("each: three statements",
                                         given,
                                         "\"a\":0,\"b\":0,\"c\":0"))  &&
             (D_TEST_EXPECT( (two.result == same.result) &&
                             (two.status == same.status) ))           &&
             (held) );

    (void)each_of("echo hi | upper",
                  0u,
                  &given);
    held = ( (djinterp::test::check_text("each: a pipeline, once",
                                         given,
                                         "\"HI\":0")) &&
             (held) );

    const DOutcome after = each_of("fail ; seen x",
                                   0u,
                                   &given);

    held = ( (djinterp::test::check_text("each: trouble, then the next",
                                         given,
                                         "nothing:2,nothing:0"))  &&
             (djinterp::test::check_text("each: the next ran",
                                         seen,
                                         "x"))                    &&
             (D_TEST_EXPECT(after.status == 0))                   &&
             (held) );

    const DOutcome stopped = each_of("seen a ; seen b ; seen c",
                                     2u,
                                     &given);

    held = ( (djinterp::test::check_text("each: stopped after two",
                                         given,
                                         "nothing:0,nothing:0"))  &&
             (djinterp::test::check_text("each: c not run",
                                         seen,
                                         "a,b"))                  &&
             (D_TEST_EXPECT(stopped.status == 0))                 &&
             (held) );

    const DOutcome none = each_of("  # a comment alone\n",
                                  0u,
                                  &given);

    held = ( (djinterp::test::check_text("each: no statement",
                                         given,
                                         ""))              &&
             (D_TEST_EXPECT( (none.status == 0) &&
                             (none.result == DValue()) ))  &&
             (held) );

    const DOutcome refused = each_of("echo (",
                                     0u,
                                     &given);

    held = ( (djinterp::test::check_text("each: a script that does not read",
                                         given,
                                         ""))      &&
             (D_TEST_EXPECT(refused.status == 2))  &&
             (held) );

    return held;
}

/*
d_tests_interp_run_pipelines
  `a | b`: each stage the value of the one before.
  Tests the following:
  - each stage takes the value of the one before; the first the input
  - a stage that comes to no (1) does not end the pipeline
  - a pipeline in a group, and a group in a pipeline
*/
bool
d_tests_interp_run_pipelines()
{
    bool held = true;

    held = ( (runs_as("echo hi | upper",
                      DValue(),
                      DValue::of_text("HI"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("upper | count",
                      DValue::of_text("four"),
                      DValue::of_integer(4),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("no | upper",
                      DValue(),
                      DValue::of_text("N"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("echo x | seen a | seen b | upper",
                      DValue(),
                      DValue::of_text("X"),
                      0,
                      "a,b")) &&
             (held) );
    held = ( (runs_as("echo ab | (seen a | count)",
                      DValue(),
                      DValue::of_integer(2),
                      0,
                      "a")) &&
             (held) );

    return held;
}

/*
d_tests_interp_run_trouble
  Trouble ends a pipeline; unknown verbs, throws, bad scripts.
  Tests the following:
  - a stage in trouble ends its pipeline: the stages after it not run, its
    outcome the pipeline's, with its span
  - a sequence goes on after a pipeline in trouble
  - a verb no command has, and a command that throws, are trouble
  - a script read with errors is trouble, its first error the message
*/
bool
d_tests_interp_run_trouble()
{
    const DCommands table_of = table();
    bool            held     = true;

    held = ( (runs_as("echo x | fail | seen z",
                      DValue(),
                      DValue(),
                      2,
                      "")) &&
             (held) );
    held = ( (runs_as("fail | seen x ; seen y",
                      DValue(),
                      DValue(),
                      0,
                      "y")) &&
             (held) );
    held = ( (runs_as("seen a | (fail ; seen b) | seen c",
                      DValue(),
                      DValue(),
                      0,
                      "a,b,c")) &&
             (held) );

    DOutcome out = evaluate(parse_script("echo x | fail | seen z"),
                            table_of);

    held = ( (D_TEST_EXPECT( (out.status == 2)   &&
                             (out.offset == 9u)  &&
                             (out.length == 4u) )) &&
             (held) );
    held = ( (djinterp::test::check_text("trouble: a stage's",
                                         out.message,
                                         "fail: failed")) &&
             (held) );
    out  = evaluate(parse_script("echo | nosuch a"),
                    table_of);
    held = ( (D_TEST_EXPECT( (out.status == 2)   &&
                             (out.offset == 7u)  &&
                             (out.length == 8u) )) &&
             (held) );
    held = ( (djinterp::test::check_text("trouble: no such command",
                                         out.message,
                                         "no command is named 'nosuch'")) &&
             (held) );
    out  = evaluate(parse_script("throws now"),
                    table_of);
    held = ( (D_TEST_EXPECT(out.status == 2)) &&
             (held) );
    held = ( (djinterp::test::check_text("trouble: a command that throws",
                                         out.message,
                                         "throws: boom")) &&
             (held) );
    out  = evaluate(parse_script("a |"),
                    table_of);
    held = ( (D_TEST_EXPECT( (out.status == 2)       &&
                             (!out.message.empty())  &&
                             (out.offset == 3u) )) &&
             (held) );

    return held;
}

/*
d_tests_interp_run_logic
  `and` and `or` by truth, short-circuiting; `not`; trouble in an operand.
  Tests the following:
  - `and` runs its next operand only while each before is true, `or` only
    while each is false; each comes to the operand that decided it, its
    status 0 where that is true and 1 where false
  - truth: a text true unless empty, a number unless zero; a command that
    comes to nothing, its status alone, true where it is 0
  - `not` the opposite truth value
  - an operand in trouble is the whole's trouble, the rest not run
  - each operand given the construct's input
*/
bool
d_tests_interp_run_logic()
{
    bool held = true;

    held = ( (runs_as("echo x and echo y",
                      DValue(),
                      DValue::of_text("y"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("echo and seen z",
                      DValue(),
                      DValue::of_text(""),
                      1,
                      "")) &&
             (held) );
    held = ( (runs_as("echo or seen z",
                      DValue(),
                      DValue(),
                      0,
                      "z")) &&
             (held) );
    held = ( (runs_as("echo x or seen z",
                      DValue(),
                      DValue::of_text("x"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("nope or quiet",
                      DValue(),
                      DValue(),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("quiet and nope",
                      DValue(),
                      DValue(),
                      1,
                      "")) &&
             (held) );
    held = ( (runs_as("0 or 2",
                      DValue(),
                      DValue::of_integer(2),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("1 and 0.0",
                      DValue(),
                      DValue::of_real(0.0),
                      1,
                      "")) &&
             (held) );
    held = ( (runs_as("not echo",
                      DValue(),
                      DValue::of_truth(true),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("not echo x",
                      DValue(),
                      DValue::of_truth(false),
                      1,
                      "")) &&
             (held) );
    held = ( (runs_as("fail and seen z",
                      DValue(),
                      DValue(),
                      2,
                      "")) &&
             (held) );
    held = ( (runs_as("fail or seen z",
                      DValue(),
                      DValue(),
                      2,
                      "")) &&
             (held) );
    held = ( (runs_as("not fail",
                      DValue(),
                      DValue(),
                      2,
                      "")) &&
             (held) );
    held = ( (runs_as("seen a and seen b or seen c",
                      DValue::of_text("in"),
                      DValue::of_text("in"),
                      0,
                      "a,b")) &&
             (held) );
    held = ( (runs_as("upper | count == 2 and seen z",
                      DValue::of_text("ab"),
                      DValue::of_text("AB"),
                      0,
                      "z")) &&
             (held) );

    return held;
}

/*
d_tests_interp_run_compare
  Comparisons by number, by text, by structure; `=~` by ERE.
  Tests the following:
  - two numbers numerically, an integer and a real alike; a number and a
    text that reads wholly as one numerically; two texts by code point,
    UTF-8's bytes in its code points' order
  - `==` and `!=` on lists item by item, on records whatever their keys'
    order, the scalars inside by the same rule; on anything else by
    structure
  - an ordering of two values it cannot order is trouble, at the
    comparison
  - `=~` a POSIX ERE matched anywhere in the text; a pattern that does not
    compile is trouble
  - a comparison comes to a truth value, status 0 for true and 1 for false
*/
bool
d_tests_interp_run_compare()
{
    const DValue yes  = DValue::of_truth(true);
    const DValue no   = DValue::of_truth(false);
    bool         held = true;

    held = ( (runs_as("3 < 10",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("'3' < '10'",
                      DValue(),
                      no,
                      1,
                      "")) &&
             (held) );
    held = ( (runs_as("echo 3 < 10",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("1 == 1.0 and 2 != 2.5",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("'1' == '1.0'",
                      DValue(),
                      no,
                      1,
                      "")) &&
             (held) );
    held = ( (runs_as("'\xc3\xa9' > 'z' and 'b' >= 'b'",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("count >= 2",
                      DValue::of_text("ab"),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("pair == reals and rec == cer",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("pair != rec",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("quiet == quiet",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("echo abc =~ 'b+c$'",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("echo abc =~ '^b'",
                      DValue(),
                      no,
                      1,
                      "")) &&
             (held) );
    held = ( (runs_as("not 1 == 2",
                      DValue(),
                      yes,
                      0,
                      "")) &&
             (held) );

    // trouble: at the comparison, with why
    const DCommands table_of = table();
    const DOutcome  order    = evaluate(parse_script("echo x ; 'x' < 3"),
                                        table_of);
    const DOutcome  lists    = evaluate(parse_script("pair < reals"),
                                        table_of);
    const DOutcome  pattern  = evaluate(parse_script("echo x =~ '('"),
                                        table_of);

    held = ( (D_TEST_EXPECT( (order.status == 2)                 &&
                             (order.message ==
                              "'<' does not order \"x\" and 3")  &&
                             (order.offset == 9u)                &&
                             (order.length == 7u) )) &&
             (held) );
    held = ( (D_TEST_EXPECT( (lists.status == 2) &&
                             (lists.message ==
                              "'<' does not order [1, 2] and [1, 2]") )) &&
             (held) );
    held = ( (D_TEST_EXPECT( (pattern.status == 2) &&
                             (pattern.message.find("'(' is not a pattern") ==
                              0u) )) &&
             (held) );

    return held;
}

/*
d_tests_interp_run_blocks
  Blocks run by the commands given them: on each item, or once.
  Tests the following:
  - a command that takes blocks is given its words without them and its
    blocks in the order written; braces holding nothing are empty
  - a block runs its sequence with the item as its input, once for each
    item or once, as its command says; a block inside a block
  - braces holding nothing come to nothing, status 0
  - trouble inside a block keeps its own span where its command passes it
    on; a block given to a command that takes none is trouble, at the
    command's span
*/
bool
d_tests_interp_run_blocks()
{
    const DCommands table_of = table();
    bool            held     = true;

    held = ( (runs_as("words a bb ccc | each { count }",
                      DValue(),
                      DValue::of_list({ DValue::of_integer(1),
                                        DValue::of_integer(2),
                                        DValue::of_integer(3) }),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("words a bb ccc | where { count > 1 }",
                      DValue(),
                      DValue::of_list({ DValue::of_text("bb"),
                                        DValue::of_text("ccc") }),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("words a b | each { seen x }",
                      DValue(),
                      DValue::of_list({ DValue::of_text("a"),
                                        DValue::of_text("b") }),
                      0,
                      "x,x")) &&
             (held) );
    held = ( (runs_as("words ab | each { upper }",
                      DValue(),
                      DValue::of_list({ DValue::of_text("AB") }),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("words a b | where { no }",
                      DValue(),
                      DValue::of_list({}),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("echo x | once { upper }",
                      DValue(),
                      DValue::of_text("X"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("words a bb | each { echo y | once { upper } }",
                      DValue(),
                      DValue::of_list({ DValue::of_text("Y"),
                                        DValue::of_text("Y") }),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("once { }",
                      DValue(),
                      DValue(),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("blocks x { } y { a }",
                      DValue(),
                      DValue::of_text("3:2:1"),
                      0,
                      "")) &&
             (held) );
    held = ( (runs_as("blocks",
                      DValue(),
                      DValue::of_text("1:0:0"),
                      0,
                      "")) &&
             (held) );

    const DOutcome inside  = evaluate(parse_script("words a b | each { fail }"),
                                      table_of);
    const DOutcome refused = evaluate(parse_script("echo x { a }"),
                                      table_of);
    const DOutcome no_verb = evaluate(parse_script("nosuch { a }"),
                                      table_of);

    held = ( (D_TEST_EXPECT( (inside.status == 2)                &&
                             (inside.message == "fail: failed")  &&
                             (inside.offset == 19u)              &&
                             (inside.length == 4u) )) &&
             (held) );
    held = ( (D_TEST_EXPECT( (refused.status == 2)                         &&
                             (refused.message == "'echo' takes no block")  &&
                             (refused.offset == 0u)                        &&
                             (refused.length == 12u) )) &&
             (held) );
    held = ( (D_TEST_EXPECT( (no_verb.status == 2) &&
                             (no_verb.message ==
                              "no command is named 'nosuch'") )) &&
             (held) );

    return held;
}


//==============================================================================
// THE SUITE
//==============================================================================

// dj_tests_interp_skeleton
//   constant: the suite's sections, in the order they run.
static const struct dj_test_case_spec dj_tests_interp_skeleton[] =
{
    { "interp_read_terms",
      "lines read as their terms: commands, ;, |, newlines, groups",
      d_tests_interp_read_terms, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_read_words",
      "words: quotes, escapes, comments, words as written",
      d_tests_interp_read_words, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_read_refused",
      "what a line cannot be, each at its first error",
      d_tests_interp_read_refused, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_read_logic",
      "and, or, not, the comparisons and literals, by precedence",
      d_tests_interp_read_logic, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_read_blocks",
      "blocks: a command's arguments, read as sequences",
      d_tests_interp_read_blocks, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_read_incomplete",
      "a text that ended before what it opened was closed",
      d_tests_interp_read_incomplete, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_raw_blocks",
      "raw blocks: text in a command's dialect, its end the command's",
      d_tests_interp_raw_blocks, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_read_argv",
      "a command line a token a word, as its line reads",
      d_tests_interp_read_argv, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_read_beside_spine",
      "the reader and the spine in one unit, each read its own way",
      d_tests_interp_read_beside_spine, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_values",
      "the value's stand-in: each tag, shown and compared",
      d_tests_interp_values, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_run_sequences",
      "a ; b: both run, b's outcome; a newline as ;",
      d_tests_interp_run_sequences, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_run_each",
      "a script a statement at a time: each outcome as it comes",
      d_tests_interp_run_each, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_run_pipelines",
      "a | b: each stage the value of the one before",
      d_tests_interp_run_pipelines, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_run_trouble",
      "trouble ends a pipeline; unknown verbs, throws, bad scripts",
      d_tests_interp_run_trouble, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_run_logic",
      "and and or by truth, short-circuiting; not; trouble in an operand",
      d_tests_interp_run_logic, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_run_compare",
      "comparisons by number, by text, by structure; =~ by ERE",
      d_tests_interp_run_compare, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_run_blocks",
      "blocks run by the commands given them: on each item, or once",
      d_tests_interp_run_blocks, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_tests_interp_skeleton_blocks
//   constant: the suite's one block.
static const struct dj_test_block_spec dj_tests_interp_skeleton_blocks[] =
{
    { "skeleton",
      "the interpreter's third step: sequences, pipelines, predicates, blocks",
      dj_tests_interp_skeleton,
      sizeof(dj_tests_interp_skeleton) / sizeof(dj_tests_interp_skeleton[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

const struct dj_test_module_spec dj_tests_interp_skeleton_module =
{
    "interp",
    "the interpreter (language.hpp, evaluate.hpp)",
    dj_tests_interp_skeleton_blocks,
    1u,
    NULL,
    NULL,
    NULL
};

#else  // below C++11

// below the skeleton's floor the module has no blocks
const struct dj_test_module_spec dj_tests_interp_skeleton_module =
{
    "interp",
    "the interpreter: none below C++11",
    NULL,
    0u,
    NULL,
    NULL,
    NULL
};


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
