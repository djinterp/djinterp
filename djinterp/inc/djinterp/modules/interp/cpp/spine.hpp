/*******************************************************************************
* djinterp [interp]                                                    spine.hpp
*
*   The runtime spine of the functional command line.  Where the parse
* subframework builds parsers and the paradigm subframework matches and
* dispatches, this module wires them into a running interpreter: read a
* line into tokens, parse those tokens into a command term, and fold the
* term into an effect - threading a value through a `|` pipeline and
* short-circuiting on the first failure.
*   It was parse's functional_cli.hpp, and moved here, to the interpreter's
* module (docs/djinterp/modules/interp/cpp/DESIGN.html, decision 1). It runs the
* subset of djinterp.peg it always ran - commands joined by `|` - until its legs
* are joined to expression core v2 (DESIGN.html, section 3); its namespace is
* the interpreter's, djinterp::interp.
*
*   THE SPINE, END TO END.
*     line / argv  --reader-->  Σ*            (a vector of arg_tokens)
*     Σ*           --grammar->  command term  (a pipeline of invocations)
*     term         --fold----->  DResult<Value>
*
* Each leg leans on an existing subframework: the reader is a small
* deterministic lexer; the grammar is a combinator parser over the token
* alphabet (parser/combinators.hpp); the fold is an ordered walk that
* resolves each command's head and threads the value through DResult /
* DMaybe (core/functional).
*
*   SURFACE (POSIX + GNU).  The reader classifies each word by shape:
* `--name` and `--name=value` long options, bundled `-xvf` short clusters,
* the `--` end-of-options terminator, the `|` pipeline separator, and bare
* words (the verb and its operands).  Options parse into a plain runtime
* representation - flags, key/value bindings, operands - with no
* dependency on the option subframework; that richer algebra (option_set,
* the optionator pipeline) layers on later.
*
*   VALUE PIPE.  `verb-a args | verb-b | verb-c` threads a *value*, not
* text: each command receives the previous command's output and returns
* DResult<Value, DCliStatus>; the interpreter stops at the first error.
* The seed value opens the pipeline.
*
*   TWO DELIBERATE CALLS (see the delivery notes):
*     - The command term is realised concretely as DCommandPipeline (a
*       foldable sequence of invocations), the stand-in for the free-monad
*       term Free Omega A.  The generic functional free-monad carrier is
*       not wired in here; the term and interpreter are structured so the
*       carrier can be re-pointed onto functional::free<Omega, A> later
*       without touching the reader or the grammar.
*     - Command-head dispatch is ordered first-match by name in the
*       registry - the degenerate case of the paradigm matcher (name
*       equality as the pattern).  The matcher earns its keep in the
*       separate find-style expression module, where dispatch is by
*       pattern rather than by exact name.
*
* HOW TO USE
* ----------
*   Read a line or an argv into tokens, parse them into a command term, and fold
* the term against a table of verbs into an effect, as the spine's three stages
* give them; a program supplies the verbs.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The grammar is the `|`
* subset of djinterp.peg, and the verbs are the program's.
*
* CONFIGURATION
* -------------
*   Nothing at build time; the spine is header-only C++ and needs no library.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/interp/cpp/spine.hpp
* link(s):   ch-command.tex, ch-behavior.tex, ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUS CODES
    ------------
2.  ARGUMENT TOKEN MODEL
    --------------------
3.  READER
    ------
    1.  Words
    2.  Lines and argument vectors
4.  PARSED OPTIONS
    --------------
5.  COMMAND TERM
    ------------
6.  COMMAND GRAMMAR
    ---------------
    1.  Token parsers
    2.  The command grammar
    3.  Parsing
7.  COMMAND SPEC AND REGISTRY
    -------------------------
8.  INTERPRETER
    -----------
9.  STRUCTURAL TRAITS
    -----------------
*/

#ifndef DJINTERP_INTERP_SPINE_HPP
#define DJINTERP_INTERP_SPINE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <string>       // std::string
#include <type_traits>  // std::true_type, std::false_type
#include <utility>      // std::move, std::pair, std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"               // framework root
#include "../../../cpp/meta/type_utility.hpp"      // void_t
#include "../../../cpp/functional/maybe.hpp"       // DMaybe
#include "../../../cpp/functional/result.hpp"      // DResult
#include "../../parse/cpp/parse.hpp"               // DParseState, DParseResult
#include "../../parse/cpp/parser/parser.hpp"       // DParser, bind
#include "../../parse/cpp/primitives.hpp"          // satisfy, eof
#include "../../parse/cpp/parser/combinators.hpp"  // or_, many, sep_by1
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t


// the interpreter's namespace, djinterp::interp, is the root's
// (D_KEYWORD_INTERP in djinterp.h, NS_INTERP in djinterp_cpp.h)
NS_DJINTERP
NS_INTERP

//   the spine introduces no new carrier: tokens are lexed into a
// plain vector, the grammar is composed from parser/combinators.hpp, the
// command term is a std::vector of invocations, and the interpreter folds
// it into DResult / DMaybe (core/functional).  Everything here is wiring
// over surfaces defined elsewhere.


//==============================================================================
// 1.  STATUS CODES
//==============================================================================

// DCliStatus
//   typedef: classifies the outcome of a CLI operation.  Mirrors
// DParseStatus / match_status so the status vocabularies read alike.
typedef re_std::int32_t DCliStatus;

// cli_status_*
//   constants: standard CLI status codes.  Command handlers may return
// additional codes at or above cli_status_user_base.
constexpr DCliStatus cli_status_ok             =  0;
constexpr DCliStatus cli_status_parse_error     =  1;
constexpr DCliStatus cli_status_unknown_command =  2;
constexpr DCliStatus cli_status_arity_error     =  3;
constexpr DCliStatus cli_status_pipeline_abort  =  4;
constexpr DCliStatus cli_status_user_base       = 64;


//==============================================================================
// 2.  ARGUMENT TOKEN MODEL
//==============================================================================

// DArgKind
//   typedef: classifies a lexed argument token by its surface shape.
// One concrete instance of the terminal alphabet Sigma consumed by the
// command grammar.
typedef re_std::int32_t DArgKind;

// arg_kind_*
//   constants: the argument token kinds the reader produces.
constexpr DArgKind arg_kind_word       = 0;   // a verb or an operand
constexpr DArgKind arg_kind_long       = 1;   // --name  or  --name=value
constexpr DArgKind arg_kind_short      = 2;   // -x  or a bundled cluster -xvf
constexpr DArgKind arg_kind_terminator = 3;   // -  (end of options)
constexpr DArgKind arg_kind_pipe       = 4;   // |  (pipeline stage separator)

// DArgToken
//   struct: one lexed argument - a shape kind plus the payload the
// reader extracted.  For a long option, name holds the option name and
// value / has_value hold an attached =value; for a short cluster, name
// holds the undivided letters; for a word, name holds the text.
struct DArgToken
{
    DArgKind    kind;
    std::string name;
    std::string value;
    bool        has_value;

    /**
     * @brief Makes a bare word with no value.
     */
    DArgToken()
        : kind(arg_kind_word),
          name(),
          value(),
          has_value(false)
    {}

    /**
     * @brief Makes a token of a kind, with its parts.
     *
     * @param[in] _kind       the kind.
     * @param[in] _name       the word, or the option's name.
     * @param[in] _value      the value attached to it, if any.
     * @param[in] _has_value  whether one is.
     */
    DArgToken(
        DArgKind    _kind,
        std::string _name,
        std::string _value,
        bool        _has_value
    )
        : kind(_kind),
          name(std::move(_name)),
          value(std::move(_value)),
          has_value(_has_value)
    {}
};

/**
 * @brief Makes a bare word: a verb or an operand.
 *
 * @param[in] _text  the word.
 * @return the token.
 */
D_NODISCARD inline
DArgToken
word_token(
    const std::string& _text
)
{
    return DArgToken(arg_kind_word,
                     _text,
                     std::string(),
                     false);
}

/**
 * @brief Makes a long option, with the value attached to it, if any.
 *
 * @param[in] _name       the option's name.
 * @param[in] _value      the value attached.
 * @param[in] _has_value  whether one is.
 * @return the token.
 */
D_NODISCARD inline
DArgToken
long_token(
    const std::string& _name,
    const std::string& _value,
    bool               _has_value
)
{
    return DArgToken(arg_kind_long,
                     _name,
                     _value,
                     _has_value);
}

/**
 * @brief Makes a short option, or a cluster of them: the letters, undivided.
 *
 * @param[in] _cluster  the letters.
 * @return the token.
 */
D_NODISCARD inline
DArgToken
short_token(
    const std::string& _cluster
)
{
    return DArgToken(arg_kind_short,
                     _cluster,
                     std::string(),
                     false);
}

/**
 * @brief Makes the `--` that ends the options.
 *
 * @return the token.
 */
D_NODISCARD inline
DArgToken
terminator_token()
{
    return DArgToken(arg_kind_terminator,
                     std::string(),
                     std::string(),
                     false);
}

/**
 * @brief Makes the `|` between a pipeline's stages.
 *
 * @return the token.
 */
D_NODISCARD inline
DArgToken
pipe_token()
{
    return DArgToken(arg_kind_pipe,
                     std::string(),
                     std::string(),
                     false);
}


//==============================================================================
// 3.  READER
//==============================================================================
// a line or an argument vector read into a token stream, Σ*

// 3.1    Words
//------------------------------------------------------------------------------
/**
 * @brief Reads one word of a line.
 *
 * @param[in]     _line  the line.
 * @param[in,out] _pos   where the word starts, on a character that is not
 *                       whitespace; moved past it.
 * @return the word: a run to the next unquoted whitespace or `|`, a double- or
 *         single-quoted span taken without its quotes, so that a quoted operand
 *         may hold spaces or a literal `|`.
 */
D_NODISCARD inline
std::string
read_word(
    const std::string& _line,
    std::size_t&       _pos
)
{
    std::string       word;
    const std::size_t n = _line.size();

    // each character of the word
    while (_pos < n)
    {
        const char c = _line[_pos];

        // an unquoted separator ends the word
        if ( (c == ' ')   ||
             (c == '\t')  ||
             (c == '|') )
        {
            break;
        }

        // a quoted span contributes its contents, minus the quotes
        if ( (c == '"') ||
             (c == '\'') )
        {
            const char quote = c;
            ++_pos;

            // the quoted span, to its closing quote
            while ( (_pos < n) &&
                    (_line[_pos] != quote) )
            {
                word.push_back(_line[_pos]);
                ++_pos;
            }

            // a closing quote, if the line has one
            if (_pos < n)
            {
                ++_pos;   // consume the closing quote
            }

            continue;
        }

        word.push_back(c);
        ++_pos;
    }

    return word;
}

/**
 * @brief Takes a word, already read, as a token.
 *
 * @param[in] _raw            the word.
 * @param[in] _operands_only  whether a `--` came before it, after which every
 *                            word is an operand.
 * @return the token; a lone `-` is a word, not a short option.
 */
D_NODISCARD inline
DArgToken
classify_word(
    const std::string& _raw,
    bool               _operands_only
)
{
    // after a `--` terminator, everything remaining is an operand
    if (_operands_only)
    {
        return word_token(_raw);
    }

    // the bare `--` end-of-options terminator
    if (_raw == "--")
    {
        return terminator_token();
    }

    // a long option: --name  or  --name=value
    if ( (_raw.size() >= 2)  &&
         (_raw[0] == '-')    &&
         (_raw[1] == '-') )
    {
        const std::string            body = _raw.substr(2);
        const std::string::size_type eq   = body.find('=');

        // a long option with no `=`: no value
        if (eq == std::string::npos)
        {
            return long_token(body,
                              std::string(),
                              false);
        }

        return long_token(body.substr(0,
                                      eq),
                          body.substr(eq + 1),
                          true);
    }

    // a short option or bundled cluster: -x , -xvf   (but not a lone `-`)
    if ( (_raw.size() >= 2) &&
         (_raw[0] == '-') )
    {
        return short_token(_raw.substr(1));
    }

    // otherwise a plain word: the verb or an operand
    return word_token(_raw);
}

// 3.2    Lines and argument vectors
//------------------------------------------------------------------------------
/**
 * @brief Reads a whole command line as a token stream, Σ*.
 *
 * @param[in] _line  the line.
 * @return the tokens: words split at unquoted whitespace, and a `|` between
 *         stages, which starts the options afresh for the next stage.
 */
D_NODISCARD inline
std::vector<DArgToken>
read_line(
    const std::string& _line
)
{
    std::vector<DArgToken> out;
    std::size_t            pos           = 0;
    const std::size_t      n             = _line.size();
    bool                   operands_only = false;

    // each word of the line
    while (pos < n)
    {
        // skip inter-word whitespace
        while ( (pos < n) &&
                ( (_line[pos] == ' ') ||
                  (_line[pos] == '\t') ) )
        {
            ++pos;
        }

        // only whitespace was left
        if (pos >= n)
        {
            break;
        }

        // a pipeline separator opens a fresh stage
        if (_line[pos] == '|')
        {
            out.push_back(pipe_token());
            operands_only = false;
            ++pos;
            continue;
        }

        const std::string raw = read_word(_line,
                                          pos);
        const DArgToken   tok = classify_word(raw,
                                              operands_only);

        // a `--`: every word after it is an operand
        if (tok.kind == arg_kind_terminator)
        {
            operands_only = true;
        }

        out.push_back(tok);
    }

    return out;
}

/**
 * @brief Reads an argument vector, already split, as a token stream.
 *
 * @param[in] _args  the arguments.
 * @return the tokens: each entry a word, the shell having done the splitting;
 *         an entry that is `|` a stage's end.
 */
D_NODISCARD inline
std::vector<DArgToken>
read_argv(
    const std::vector<std::string>& _args
)
{
    std::vector<DArgToken> out;
    bool                   operands_only = false;

    // each entry, a word
    for (std::size_t i = 0; i < _args.size(); ++i)
    {
        const std::string& raw = _args[i];

        // a `|` between stages, before any `--`: the options start afresh
        if ( (!operands_only) &&
             (raw == "|") )
        {
            out.push_back(pipe_token());
            operands_only = false;
            continue;
        }

        const DArgToken tok = classify_word(raw,
                                            operands_only);

        // a `--`: every word after it is an operand
        if (tok.kind == arg_kind_terminator)
        {
            operands_only = true;
        }

        out.push_back(tok);
    }

    return out;
}

/**
 * @brief Takes a C (argc, argv) pair as words.
 *
 * @param[in]     _argc  the count.
 * @param[in,out] _argv  the arguments.
 * @return the words, argv[0], the program's name, left out.
 */
D_NODISCARD inline
std::vector<std::string>
from_argv(
    int    _argc,
    char** _argv
)
{
    std::vector<std::string> args;

    // each word, argv[0] left out
    for (int i = 1; i < _argc; ++i)
    {
        args.push_back(std::string(_argv[i]));
    }

    return args;
}


//==============================================================================
// 4.  PARSED OPTIONS
//==============================================================================

// DParsedOptions
//   class: the plain runtime representation of one command's arguments -
// the flags it was given, its --key=value bindings, and its positional
// operands.  Deliberately not the option subframework's option_set: no
// schema, polarity, or algebra, just what the reader observed.  The
// richer model layers on later.
class DParsedOptions
{
public:
    /**
     * @brief Makes options with no flags, bindings or operands.
     */
    DParsedOptions()
        : m_flags(),
          m_values(),
          m_operands()
    {}

    // builders, which the grammar uses as it makes an invocation

    /**
     * @brief Adds a flag: -x, or --name with no value.
     *
     * @param[in] _name  the flag's name.
     */
    void add_flag(
        const std::string& _name
    )
    {
        m_flags.push_back(_name);

        return;
    }

    /**
     * @brief Adds a --key=value binding.
     *
     * @param[in] _key    the key.
     * @param[in] _value  its value.
     */
    void add_value(
        const std::string& _key,
        const std::string& _value
    )
    {
        m_values.push_back(std::make_pair(_key,
                                          _value));

        return;
    }

    /**
     * @brief Adds a positional operand.
     *
     * @param[in] _operand  the operand.
     */
    void add_operand(
        const std::string& _operand
    )
    {
        m_operands.push_back(_operand);

        return;
    }

    // queries

    /**
     * @brief Says whether a flag was given.
     *
     * @param[in] _name  the flag's name.
     * @return whether it was.
     */
    D_NODISCARD
    bool has_flag(
        const std::string& _name
    ) const
    {
        // each flag given
        for (std::size_t i = 0; i < m_flags.size(); ++i)
        {
            // the flag sought
            if (m_flags[i] == _name)
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief The value bound to a key.
     *
     * @param[in] _key  the key.
     * @return the value of the first binding of the key, or nothing when it has
     *         none.
     */
    D_NODISCARD
    DMaybe<std::string> value_of(
        const std::string& _key
    ) const
    {
        // each binding, in the order given
        for (std::size_t i = 0; i < m_values.size(); ++i)
        {
            // the key's first binding
            if (m_values[i].first == _key)
            {
                return just(m_values[i].second);
            }
        }

        return nothing<std::string>();
    }

    /**
     * @brief The flags, in the order given.
     *
     * @return the flags.
     */
    D_NODISCARD
    const std::vector<std::string>& flags() const { return m_flags; }

    /**
     * @brief The --key=value bindings, in the order given.
     *
     * @return the bindings.
     */
    D_NODISCARD
    const std::vector<std::pair<std::string, std::string>>& values() const
    {
        return m_values;
    }

    /**
     * @brief The operands, in the order given.
     *
     * @return the operands.
     */
    D_NODISCARD
    const std::vector<std::string>& operands() const { return m_operands; }

private:
    std::vector<std::string>                         m_flags;
    std::vector<std::pair<std::string, std::string>> m_values;
    std::vector<std::string>                         m_operands;
};


//==============================================================================
// 5.  COMMAND TERM
//==============================================================================

// DCommandInvocation
//   struct: one node of a parsed command term - a verb naming the
// command plus the options and operands bound to it.  The concrete
// Omega-application: "apply the command named `verb` with these
// arguments".
struct DCommandInvocation
{
    std::string    verb;
    DParsedOptions options;

    /**
     * @brief Makes an invocation with no verb, and no options.
     */
    DCommandInvocation()
        : verb(),
          options()
    {}
};

// DCommandPipeline
//   type: a parsed command term - a sequence of invocations threaded by
// the value pipe `|`.  This is the concrete stand-in for the free-monad
// term Free Omega A: a foldable program the interpreter walks.  When the
// functional free-monad carrier is wired into the CLI it can be re-
// pointed onto functional::free<Omega, A> without disturbing the reader,
// the grammar, or the interpreter - exactly as the parser strata in
// parser/free.hpp will be re-pointed at their functional companions.
typedef std::vector<DCommandInvocation> DCommandPipeline;


//==============================================================================
// 6.  COMMAND GRAMMAR
//==============================================================================
// a token stream parsed into a command term

// 6.1    Token parsers
//------------------------------------------------------------------------------
/**
 * @brief Makes a parser of one token that passes a predicate.
 *
 * @note satisfy() takes char as its element by default, so the element is
 *       pinned to DArgToken here.
 *
 * @param[in] _predicate  the predicate.
 * @param[in] _label      what a failure says was expected.
 * @return the parser, erased to a handle, for composing alike.
 */
template<typename Predicate>
D_NODISCARD
parse::DParser<DArgToken, DArgToken>
token_satisfy(
    Predicate          _predicate,
    const std::string& _label
)
{
    return parse::satisfy<Predicate, DArgToken>(_predicate,
                                                _label);
}

// 6.2    The command grammar
//------------------------------------------------------------------------------
/**
 * @brief Folds a verb token and its items into a DCommandInvocation.
 *
 * @param[in] _verb   the verb.
 * @param[in] _items  its options and operands.
 * @return the invocation: a long option a flag or a key's binding, a short
 *         cluster a flag for each letter, and a word an operand.
 */
D_NODISCARD inline
DCommandInvocation
build_invocation(
    const DArgToken&              _verb,
    const std::vector<DArgToken>& _items
)
{
    DCommandInvocation inv;
    inv.verb = _verb.name;

    // each item after the verb
    for (std::size_t i = 0; i < _items.size(); ++i)
    {
        const DArgToken& it = _items[i];

        // a long option: a flag, or a key's binding
        if (it.kind == arg_kind_long)
        {
            // with a value: a binding
            if (it.has_value)
            {
                inv.options.add_value(it.name,
                                      it.value);
            }
            else
            {
                inv.options.add_flag(it.name);
            }
        }
        else if (it.kind == arg_kind_short)
        {
            // a bundled cluster -xvf expands to flags x, v, f
            for (std::size_t k = 0; k < it.name.size(); ++k)
            {
                inv.options.add_flag(std::string(1,
                                                 it.name[k]));
            }
        }
        else   // arg_kind_word
        {
            inv.options.add_operand(it.name);
        }
    }

    return inv;
}

/**
 * @brief Makes the parser of one pipeline stage: a verb and then any options
 *        and operands.
 *
 * @return the parser, mapped into a DCommandInvocation.
 */
D_NODISCARD inline
parse::DParser<DCommandInvocation, DArgToken>
stage_parser()
{
    parse::DParser<DArgToken, DArgToken> verb_p =
        token_satisfy(
            [](const DArgToken& _t) { return _t.kind == arg_kind_word; },
            "verb");

    parse::DParser<DArgToken, DArgToken> option_p =
        token_satisfy([](const DArgToken& _t)
                      {
                          return (_t.kind == arg_kind_long) ||
                                 (_t.kind == arg_kind_short);
                      },
                      "option");

    parse::DParser<DArgToken, DArgToken> operand_p =
        token_satisfy(
            [](const DArgToken& _t) { return _t.kind == arg_kind_word; },
            "operand");

    parse::DParser<DArgToken, DArgToken> item_p =
        parse::or_(option_p,
                   operand_p);

    // read the verb, then map its trailing items into the invocation
    return parse::bind(verb_p,
                       [item_p](const DArgToken& _verb)
                       {
                           // the invocation: the verb with its items
                           auto with_items =
                               [_verb](const std::vector<DArgToken>& _items)
                               {
                                   return build_invocation(_verb,
                                                           _items);
                               };

                           return parse::map(parse::many(item_p),
                                             with_items);
                       });
}

/**
 * @brief Makes the whole line's grammar: one stage or more, separated by `|`,
 *        taking all the input.
 *
 * @return the parser, which yields the command term, the pipeline.
 */
D_NODISCARD inline
parse::DParser<DCommandPipeline, DArgToken>
build_command_parser()
{
    parse::DParser<DCommandInvocation, DArgToken> stage_p = stage_parser();

    parse::DParser<DArgToken, DArgToken> pipe_p =
        token_satisfy(
            [](const DArgToken& _t) { return _t.kind == arg_kind_pipe; },
            "pipe");

    return parse::seq_l(parse::sep_by1(stage_p,
                                       pipe_p),
                        parse::eof<DArgToken>());
}

// 6.3    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Runs the command grammar over a token stream.
 *
 * @param[in] _tokens  the tokens.
 * @return the command term, or the parse's failure as a DCliStatus.
 */
D_NODISCARD inline
DResult<DCommandPipeline, DCliStatus>
parse_tokens(
    const std::vector<DArgToken>& _tokens
)
{
    parse::DParser<DCommandPipeline, DArgToken> grammar =
        build_command_parser();

    parse::DParseState<DArgToken>  state(_tokens.data(),
                                         _tokens.size());
    parse::DParseResult<DCommandPipeline> outcome = grammar.parse(state);

    // the grammar took the tokens
    if (outcome.ok())
    {
        return ok<DCommandPipeline, DCliStatus>(outcome.value());
    }

    return err<DCommandPipeline, DCliStatus>(cli_status_parse_error);
}

/**
 * @brief Reads a command line and parses it into a command term.
 *
 * @param[in] _line  the line.
 * @return the command term, or the parse's failure as a DCliStatus.
 */
D_NODISCARD inline
DResult<DCommandPipeline, DCliStatus>
parse_line(
    const std::string& _line
)
{
    return parse_tokens(read_line(_line));
}

/**
 * @brief Reads an argument vector and parses it into a command term.
 *
 * @param[in] _args  the words, already split.
 * @return the command term, or the parse's failure as a DCliStatus.
 */
D_NODISCARD inline
DResult<DCommandPipeline, DCliStatus>
parse_argv(
    const std::vector<std::string>& _args
)
{
    return parse_tokens(read_argv(_args));
}


//==============================================================================
// 7.  COMMAND SPEC AND REGISTRY
//==============================================================================

// DCommandSpec
//   class: a registered command - a name and the effect it performs.
// The effect (the handler) receives the command's parsed options and the
// value threaded in from the pipeline, and returns the value to thread
// on, or an error to abort the pipeline.  Value is the type carried by
// the `|` pipe.
template<typename Value>
class DCommandSpec
{
public:
    using value_type   = Value;
    using handler_type =
        std::function<DResult<Value, DCliStatus>(
            const DParsedOptions&,
            const Value&)>;

    /**
     * @brief Makes a command, by its name, and its handler.
     *
     * @param[in] _name     the name.
     * @param[in] _handler  the handler.
     */
    DCommandSpec(
        std::string  _name,
        handler_type _handler
    )
        : m_name(std::move(_name)),
          m_handler(std::move(_handler))
    {}

    /**
     * @brief The command's name.
     *
     * @return the name.
     */
    D_NODISCARD
    const std::string& name() const { return m_name; }

    /**
     * @brief Applies the command's handler to its options and the value
     *        threaded in.
     *
     * @param[in] _options  the options the stage was given.
     * @param[in] _input    the value from the stage before, or the seed.
     * @return the handler's value, or its failure.
     */
    D_NODISCARD
    DResult<Value, DCliStatus> invoke(
        const DParsedOptions& _options,
        const Value&          _input
    ) const
    {
        return m_handler(_options,
                         _input);
    }

private:
    std::string  m_name;
    handler_type m_handler;
};

// DCommandRegistry
//   class: the set of commands the interpreter can dispatch - the
// concrete Omega.  resolve() performs command-head dispatch: ordered
// first-match by name, the same ordered-choice device as the paradigm
// matcher and the parser's or_.
template<typename Value>
class DCommandRegistry
{
public:
    using value_type   = Value;
    using spec_type    = DCommandSpec<Value>;
    using handler_type = typename spec_type::handler_type;

    /**
     * @brief Makes a registry of no commands.
     */
    DCommandRegistry()
        : m_specs()
    {}

    /**
     * @brief Registers a command by its name and handler; the order of
     *        registration is the order of dispatch.
     *
     * @param[in] _name     the name.
     * @param[in] _handler  the handler.
     * @return *this, for chaining.
     */
    DCommandRegistry& define(
        std::string  _name,
        handler_type _handler
    )
    {
        m_specs.push_back(spec_type(std::move(_name),
                                    std::move(_handler)));

        return *this;
    }

    /**
     * @brief The command a name is bound to.
     *
     * @param[in] _name  the name.
     * @return the first command registered under the name, or nothing.
     */
    D_NODISCARD
    DMaybe<spec_type> resolve(
        const std::string& _name
    ) const
    {
        // each command, in the order registered
        for (std::size_t i = 0; i < m_specs.size(); ++i)
        {
            // the name sought
            if (m_specs[i].name() == _name)
            {
                return just(m_specs[i]);
            }
        }

        return nothing<spec_type>();
    }

    /**
     * @brief Says whether a command of a name is registered.
     *
     * @param[in] _name  the name.
     * @return whether one is.
     */
    D_NODISCARD
    bool contains(
        const std::string& _name
    ) const
    {
        return resolve(_name).has_value();
    }

    /**
     * @brief Says how many commands are registered.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t size() const { return m_specs.size(); }

    /**
     * @brief Says whether no command is registered.
     *
     * @return whether none is.
     */
    D_NODISCARD
    bool empty() const { return m_specs.empty(); }

private:
    std::vector<spec_type> m_specs;
};


//==============================================================================
// 8.  INTERPRETER
//==============================================================================
// a command term folded into a DResult<Value>

/**
 * @brief Interprets a command term: the fold.
 *
 * @param[in] _pipeline  the command term.
 * @param[in] _registry  the commands, by name.
 * @param[in] _seed      the value the pipeline opens with.
 * @return the last stage's value, or the first failure: an unknown command, or
 *         a handler's.
 *
 * Walks the pipeline from the left, resolving each invocation's verb in the
 * registry and threading the value through its effect; it stops at the first
 * failure. This is the fold over Free Omega A that dispatches each node on its
 * head, made concrete: DCommandPipeline stands for the free term, and the
 * registry for the interpretation's algebra.
 */
template<typename Value>
D_NODISCARD
DResult<Value, DCliStatus>
run(
    const DCommandPipeline&        _pipeline,
    const DCommandRegistry<Value>& _registry,
    const Value&                   _seed
)
{
    DResult<Value, DCliStatus> acc = ok<Value, DCliStatus>(_seed);

    // each stage, the last one's value its input
    for (std::size_t i = 0; i < _pipeline.size(); ++i)
    {
        // a prior stage failed - stop threading
        if (acc.is_err())
        {
            break;
        }

        const DCommandInvocation&  inv  = _pipeline[i];
        DMaybe<DCommandSpec<Value>> spec = _registry.resolve(inv.verb);

        // no command of the verb's name
        if (spec.is_nothing())
        {
            return err<Value, DCliStatus>(cli_status_unknown_command);
        }

        acc = spec.value().invoke(inv.options,
                                  acc.value());
    }

    return acc;
}

/**
 * @brief The whole spine for a command line: read, parse and run.
 *
 * @param[in] _line      the line.
 * @param[in] _registry  the commands, by name.
 * @param[in] _seed      the value the pipeline opens with.
 * @return the pipeline's value, or the failure; a failed parse is reported
 *         before any command runs.
 */
template<typename Value>
D_NODISCARD
DResult<Value, DCliStatus>
evaluate(
    const std::string&             _line,
    const DCommandRegistry<Value>& _registry,
    const Value&                   _seed
)
{
    DResult<DCommandPipeline, DCliStatus> parsed = parse_line(_line);

    // the line did not parse
    if (parsed.is_err())
    {
        return err<Value, DCliStatus>(parsed.error());
    }

    return run(parsed.value(),
               _registry,
               _seed);
}

/**
 * @brief The whole spine for an argument vector: read, parse and run.
 *
 * @param[in] _args      the words, already split.
 * @param[in] _registry  the commands, by name.
 * @param[in] _seed      the value the pipeline opens with.
 * @return the pipeline's value, or the failure; a failed parse is reported
 *         before any command runs.
 */
template<typename Value>
D_NODISCARD
DResult<Value, DCliStatus>
evaluate_argv(
    const std::vector<std::string>& _args,
    const DCommandRegistry<Value>&  _registry,
    const Value&                    _seed
)
{
    DResult<DCommandPipeline, DCliStatus> parsed = parse_argv(_args);

    // the vector did not parse
    if (parsed.is_err())
    {
        return err<Value, DCliStatus>(parsed.error());
    }

    return run(parsed.value(),
               _registry,
               _seed);
}


//==============================================================================
// 9.  STRUCTURAL TRAITS
//==============================================================================

// is_command_spec
//   trait: detects a command-spec-shaped type - a nested value_type plus
// a name() face.
template<typename Type,
         typename = void>
struct is_command_spec : std::false_type
{};

// is_command_spec
//   trait: the success case: a type with a nested value_type and a name().
template<typename Type>
struct is_command_spec<Type, void_t<
    typename Type::value_type,
    decltype(std::declval<const Type&>().name())
>> : std::true_type
{};

// is_command_registry
//   trait: detects a registry-shaped type - a nested spec_type plus a
// resolve(name) face.
template<typename Type,
         typename = void>
struct is_command_registry : std::false_type
{};

// is_command_registry
//   trait: the success case: a type with a nested spec_type and a
// resolve(name).
template<typename Type>
struct is_command_registry<Type, void_t<
    typename Type::spec_type,
    decltype(
        std::declval<const Type&>().resolve(
            std::declval<const std::string&>()))
>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// is_command_spec_v
//   constant: shorthand for is_command_spec<Type>::value.
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool is_command_spec_v = is_command_spec<Type>::value;

// is_command_registry_v
//   constant: shorthand for is_command_registry<Type>::value.
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool is_command_registry_v =
    is_command_registry<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

#if ( defined(D_ENV_CPP_FEATURE_LANG_CONCEPTS) &&                             \
      (D_ENV_CPP_FEATURE_LANG_CONCEPTS == 1) )

// command_spec_c
//   concept: satisfied by types exposing the command-spec surface.
template<typename Type>
concept command_spec_c = is_command_spec<Type>::value;

// command_registry_c
//   concept: satisfied by types exposing the registry surface.
template<typename Type>
concept command_registry_c = is_command_registry<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // interp
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_INTERP_SPINE_HPP
