/*******************************************************************************
* djinterp [interp]                                              spine_tests.cpp
*
* The spine's suite: what interp/spine.hpp does as it moved from parse's
* functional_cli.hpp - the reader's tokens, the grammar's pipeline and each
* invocation's options, and the fold's value threaded through `|` and
* stopped at the first failure - so that joining its legs to expression core
* v2 changes only what the design says it changes (docs/djinterp/interp/
* DESIGN.html, sections 3 and 4). The splitting of `-xvf` into three flags,
* which decision 2 takes out, is held here as the spine does it today.
*   The suite is a module of DTest's C face: a table of sections, each a
* test that checks one thing, every check recorded with its file and line
* and named by what it checks, and a main that hands the module to
* d_test_run_modules, so the command line is DTest's. Below C++11, where the
* spine is empty, the module has no blocks.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/interp/cpp/spine_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/interp/cpp/spine.hpp"  // the spine
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


namespace
{

// dj_internal_held
//   variable: whether every check of the running section has held.
bool dj_internal_held = true;

/**
 * @brief Counts a check in the running section's verdict.
 *
 * @param[in] _held  whether the check held, as DTest recorded it.
 * @return `_held`.
 */
bool
checked(
    bool _held
)
{
    dj_internal_held = ( (dj_internal_held) &&
                         (_held) );

    return _held;
}

/**
 * @brief Runs a section as a test of DTest's C face.
 *
 * @return whether every check of the section held.
 *
 * Its verdict is cleared, the section run, and the verdict returned; DTest
 * has each failed check already, with its file and line.
 */
template<void (*Section)()>
bool
section()
{
    dj_internal_held = true;
    Section();

    return dj_internal_held;
}

}  // namespace

// D_SP_CHECK
//   macro: records whether _held holds, as a check named _what of the
// running section, with its file and line, and goes on either way: a failed
// one fails the section. Evaluates _held once; its value is the verdict.
#define D_SP_CHECK(_held, _what)                                              \
    checked(d_test_suite_require(((_held) ? true : false),                    \
                                 (_what),                                     \
                                 __FILE__,                                    \
                                 __LINE__))

namespace
{

using namespace ::djinterp;          // result, maybe, ok, err
using namespace ::djinterp::interp;

/**
 * @brief Writes the kinds of a token stream as a text: W L S T P.
 *
 * @param[in] _tokens  the tokens.
 * @return the text.
 */
std::string
kinds_of(
    const std::vector<DArgToken>& _tokens
)
{
    static const char letters[] = { 'W', 'L', 'S', 'T', 'P' };
    std::string       out;

    // each token's kind, as a letter
    for (std::size_t i = 0; i < _tokens.size(); ++i)
    {
        out.push_back(letters[_tokens[i].kind]);
    }

    return out;
}

/**
 * @brief Tests a line read into tokens.
 *
 * A line read into tokens: words, long and short options, the terminator, and
 * `|`, with quoted spans kept whole and their quotes taken out.
 */
void
reader_line()
{
    const std::vector<DArgToken> a = read_line("ls -la --color=auto | wc -l");
    const std::vector<DArgToken> b = read_line("echo \"a b\" 'c|d'");
    const std::vector<DArgToken> c = read_line("cmd -- -x --y");

    D_SP_CHECK(kinds_of(a) == "WSLPWS",
               "options, a pipe and words, by shape");
    D_SP_CHECK(( (a[2].name == "color")  &&
                 (a[2].has_value)        &&
                 (a[2].value == "auto") ),
               "--name=value, its name and value apart");
    D_SP_CHECK(( (b.size() == 3)       &&
                 (b[1].name == "a b")  &&
                 (b[2].name == "c|d") ),
               "quoted spans kept whole, a quoted `|` a character");
    D_SP_CHECK(kinds_of(c) == "WTWW",
               "after `--`, every word an operand");
    D_SP_CHECK(read_line("  ").empty(),
               "a blank line, no tokens");

    return;
}

/**
 * @brief Tests an argument vector read as words the shell split.
 *
 * An argument vector read as words the shell split: a lone `|` is a stage
 * separator, and a word keeps its spaces.
 */
void
reader_argv()
{
    const std::vector<std::string> args   = { "a", "-x", "|", "b", "c d" };
    const std::vector<DArgToken>   t      = read_argv(args);
    char                           p0[]   = "prog";
    char                           p1[]   = "x";
    char                           p2[]   = "y";
    char*                          argv[] = { p0, p1, p2 };

    D_SP_CHECK(kinds_of(t) == "WSPWW",
               "words, an option and a pipe, by shape");
    D_SP_CHECK(t[4].name == "c d",
               "a word with a space, one token");
    D_SP_CHECK(from_argv(3,
                         argv) == std::vector<std::string>({ "x", "y" }),
               "from_argv leaves the program's name out");

    return;
}

/**
 * @brief Tests tokens parsed into a pipeline of invocations.
 *
 * Tokens parsed into a pipeline of invocations, each with its verb, flags,
 * values and operands; and a line that is not a pipeline refused.
 */
void
grammar_pipeline()
{
    DResult<DCommandPipeline, DCliStatus> p =
        parse_line("tar -xvf --out=a.tar f1 f2 | gzip --best");

    D_SP_CHECK(( (p.is_ok()) &&
                 (p.value().size() == 2) ),
               "two stages");

    // two stages, parsed
    if ( (p.is_ok()) &&
         (p.value().size() == 2) )
    {
        const DCommandInvocation& first = p.value()[0];

        D_SP_CHECK(first.verb == "tar",
                   "the verb");
        D_SP_CHECK(( (first.options.has_flag("x"))  &&
                     (first.options.has_flag("v"))  &&
                     (first.options.has_flag("f")) ),
                   "-xvf, as the spine splits it today: three flags");
        D_SP_CHECK(( (first.options.value_of("out").has_value()) &&
                     (first.options.value_of("out").value() == "a.tar") ),
                   "--out=a.tar, a value");
        D_SP_CHECK(first.options.operands().size() == 2,
                   "two operands");
        D_SP_CHECK(p.value()[1].options.has_flag("best"),
                   "--best, a flag");
    }

    D_SP_CHECK(parse_line("| a").is_err(),
               "a pipe before any command, refused");
    D_SP_CHECK(parse_line("a |").is_err(),
               "a pipe after the last, refused");
    D_SP_CHECK(parse_argv({ "a", "|", "b" }).is_ok(),
               "an argv pipeline");

    return;
}

/**
 * @brief Makes three commands over an int: `add --n=N` adds N, `twice` doubles,
 *        `fail` fails with a status of its own.
 *
 * @return the registry.
 */
DCommandRegistry<int>
registry()
{
    DCommandRegistry<int> r;

    r.define("add",
             [](const DParsedOptions& _o, const int& _in)
             {
                 const DMaybe<std::string> n = _o.value_of("n");

                 return ok<int, DCliStatus>(
                     _in + (n.has_value() ? std::stoi(n.value()) : 1));
             })
     .define("twice",
             [](const DParsedOptions&, const int& _in)
             {
                 return ok<int, DCliStatus>(_in * 2);
             })
     .define("fail",
             [](const DParsedOptions&, const int&)
             {
                 return err<int, DCliStatus>(cli_status_user_base + 1);
             });

    return r;
}

/**
 * @brief Tests the fold that threads a value through `|`.
 *
 * The fold threads a value through `|` from the seed, resolving each verb in
 * the registry, and stops at the first failure: an unknown command, a command
 * that fails, or a line that does not parse.
 */
void
fold_threads()
{
    const DCommandRegistry<int> r = registry();
    DResult<int, DCliStatus>     a = evaluate("add --n=2 | twice | add",
                                              r,
                                              1);
    DResult<int, DCliStatus>     b = evaluate("add | nonesuch | add",
                                              r,
                                              0);
    DResult<int, DCliStatus>     c = evaluate("add | fail | add",
                                              r,
                                              0);
    DResult<int, DCliStatus>     d = evaluate("| add",
                                              r,
                                              0);
    DResult<int, DCliStatus>     e = evaluate_argv({ "twice", "|", "twice" },
                                                   r,
                                                   3);

    D_SP_CHECK(( (a.is_ok()) &&
                 (a.value() == 7) ),
               "((1 + 2) * 2) + 1 is 7");
    D_SP_CHECK(( (b.is_err()) &&
                 (b.error() == cli_status_unknown_command) ),
               "an unknown command, its status");
    D_SP_CHECK(( (c.is_err()) &&
                 (c.error() == cli_status_user_base + 1) ),
               "a failing command, its own status, the rest not run");
    D_SP_CHECK(( (d.is_err()) &&
                 (d.error() == cli_status_parse_error) ),
               "a line that does not parse, the parse's status");
    D_SP_CHECK(( (e.is_ok()) &&
                 (e.value() == 12) ),
               "an argv pipeline, 3 * 2 * 2");
    D_SP_CHECK(( (r.contains("twice"))    &&
                 (!r.contains("thrice"))  &&
                 (r.size() == 3) ),
               "the registry, by name");

    return;
}

/**
 * @brief Tests the structural traits.
 *
 * The structural traits, and their variable templates where the language has
 * them.
 */
void
traits_hold()
{
    D_SP_CHECK(is_command_spec<DCommandSpec<int>>::value,
               "a spec is a spec");
    D_SP_CHECK(!is_command_spec<int>::value,
               "an int is not");
    D_SP_CHECK(is_command_registry<DCommandRegistry<int>>::value,
               "a registry is a registry");
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_SP_CHECK(( (is_command_spec_v<DCommandSpec<int>>) &&
                 (!is_command_registry_v<int>) ),
               "the variable templates agree");
#endif

    return;
}

// SECTIONS
//   constant: the suite's sections, in the order they run.
const struct dj_test_case_spec SECTIONS[] =
{
    { "reader_line",
      "reader: a line read into tokens",
      section<reader_line>,
      0 },
    { "reader_argv",
      "reader: an argv read as the shell split it",
      section<reader_argv>,
      0 },
    { "grammar_pipeline",
      "grammar: tokens parsed into a pipeline",
      section<grammar_pipeline>,
      0 },
    { "fold_threads",
      "fold: a value threaded through a pipeline",
      section<fold_threads>,
      0 },
    { "traits_hold",
      "traits: the structural traits",
      section<traits_hold>,
      0 }
};

// BLOCKS
//   constant: the suite's one block.
const struct dj_test_block_spec BLOCKS[] =
{
    { "spine",
      "the reader, the grammar and the fold, as spine.hpp has them",
      SECTIONS,
      sizeof(SECTIONS) / sizeof(SECTIONS[0]),
      NULL,
      NULL,
      NULL,
      NULL }
};

}  // namespace

// d_tests_interp_spine_module
//   constant: the suite, as a module of DTest's C face.
const struct dj_test_module_spec d_tests_interp_spine_module =
{
    "interp",
    "the interpreter's spine (spine.hpp)",
    BLOCKS,
    1u,
    NULL,
    NULL
};

#else  // below C++11

// d_tests_interp_spine_module
//   constant: below the spine's floor, a module with no blocks.
const struct dj_test_module_spec d_tests_interp_spine_module =
{
    "interp",
    "the interpreter's spine: none below C++11",
    NULL,
    0u,
    NULL,
    NULL
};

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Runs the suite's one module, as the command line asks.
 *
 * @param[in]     _argc  the argument count.
 * @param[in,out] _argv  the arguments.
 * @return the suite's status: DTest's exit status.
 */
int
main(
    int    _argc,
    char** _argv
)
{
    static const struct dj_test_module_spec* const modules[] =
    {
        &d_tests_interp_spine_module
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp interpreter spine",
                              modules,
                              1u);
}
