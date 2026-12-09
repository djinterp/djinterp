/*******************************************************************************
* djinterp [cpp][interp]                                         spine_tests.cpp
*
* The spine's suite: what interp/spine.hpp does as it moved from parse's
* functional_cli.hpp - the reader's tokens, the grammar's pipeline and each
* invocation's options, and the fold's value threaded through `|` and
* stopped at the first failure - so that joining its legs to expression core
* v2 changes only what the design says it changes (docs/djinterp/interp/
* DESIGN.html, sections 3 and 4). The splitting of `-xvf` into three flags,
* which decision 2 takes out, is held here as the spine does it today.
*   A suite is a table of sections, each a function that checks one thing
* and says which check failed, the runner a loop over the table that prints
* each verdict and the totals. It is a plain main, built by its leaf, until
* it moves onto DTest's C face with the interpreter's skeleton; below C++11,
* where the spine is empty, it has no sections.
*
*
* path:      /tests/djinterp/modules/interp/cpp/spine_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.11.11
*******************************************************************************/
// std
#include <cstdio>  // std::printf
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include <djinterp/modules/interp/cpp/spine.hpp>  // the spine


#if D_ENV_LANG_IS_CPP11_OR_HIGHER

namespace
{

using namespace ::djinterp;          // result, maybe, ok, err
using namespace ::djinterp::interp;

int g_failed = 0;

/**
 * @brief Counts and names a check that failed.
 *
 * @param[in] _held  whether the check held.
 * @param[in] _what  what it checked.
 */
void
expect(
    bool        _held,
    const char* _what
)
{
    // a failure: said, and counted
    if (!_held)
    {
        std::printf("    failed: %s\n",
                    _what);
        ++g_failed;
    }

    return;
}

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
    static const char LETTERS[] = { 'W', 'L', 'S', 'T', 'P' };
    std::string       out;

    // each token's kind, as a letter
    for (std::size_t i = 0; i < _tokens.size(); ++i)
    {
        out.push_back(LETTERS[_tokens[i].kind]);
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

    expect(kinds_of(a) == "WSLPWS",
           "options, a pipe and words, by shape");
    expect(( (a[2].name == "color") &&
             (a[2].has_value)       &&
             (a[2].value == "auto") ),
           "--name=value, its name and value apart");
    expect(( (b.size() == 3)      &&
             (b[1].name == "a b") &&
             (b[2].name == "c|d") ),
           "quoted spans kept whole, a quoted `|` a character");
    expect(kinds_of(c) == "WTWW",
           "after `--`, every word an operand");
    expect(read_line("  ").empty(),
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

    expect(kinds_of(t) == "WSPWW",
           "words, an option and a pipe, by shape");
    expect(t[4].name == "c d",
           "a word with a space, one token");
    expect(from_argv(3,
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
    result<DCommandPipeline, DCliStatus> p =
        parse_line("tar -xvf --out=a.tar f1 f2 | gzip --best");

    expect(( (p.is_ok()) &&
             (p.value().size() == 2) ),
           "two stages");

    // two stages, parsed
    if ( (p.is_ok()) &&
         (p.value().size() == 2) )
    {
        const DCommandInvocation& first = p.value()[0];

        expect(first.verb == "tar",
               "the verb");
        expect(( (first.options.has_flag("x")) &&
                 (first.options.has_flag("v")) &&
                 (first.options.has_flag("f")) ),
               "-xvf, as the spine splits it today: three flags");
        expect(( (first.options.value_of("out").has_value()) &&
                 (first.options.value_of("out").value() == "a.tar") ),
               "--out=a.tar, a value");
        expect(first.options.operands().size() == 2,
               "two operands");
        expect(p.value()[1].options.has_flag("best"),
               "--best, a flag");
    }

    expect(parse_line("| a").is_err(),
           "a pipe before any command, refused");
    expect(parse_line("a |").is_err(),
           "a pipe after the last, refused");
    expect(parse_argv({ "a", "|", "b" }).is_ok(),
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
                 const maybe<std::string> n = _o.value_of("n");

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
    result<int, DCliStatus>     a = evaluate("add --n=2 | twice | add",
                                             r,
                                             1);
    result<int, DCliStatus>     b = evaluate("add | nonesuch | add",
                                             r,
                                             0);
    result<int, DCliStatus>     c = evaluate("add | fail | add",
                                             r,
                                             0);
    result<int, DCliStatus>     d = evaluate("| add",
                                             r,
                                             0);
    result<int, DCliStatus>     e =
        evaluate_argv({ "twice", "|", "twice" },
                      r,
                      3);

    expect(( (a.is_ok()) &&
             (a.value() == 7) ),
           "((1 + 2) * 2) + 1 is 7");
    expect(( (b.is_err()) &&
             (b.error() == cli_status_unknown_command) ),
           "an unknown command, its status");
    expect(( (c.is_err()) &&
             (c.error() == cli_status_user_base + 1) ),
           "a failing command, its own status, the rest not run");
    expect(( (d.is_err()) &&
             (d.error() == cli_status_parse_error) ),
           "a line that does not parse, the parse's status");
    expect(( (e.is_ok()) &&
             (e.value() == 12) ),
           "an argv pipeline, 3 * 2 * 2");
    expect(( (r.contains("twice"))   &&
             (!r.contains("thrice")) &&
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
    expect(is_command_spec<DCommandSpec<int>>::value,
           "a spec is a spec");
    expect(!is_command_spec<int>::value,
           "an int is not");
    expect(is_command_registry<DCommandRegistry<int>>::value,
           "a registry is a registry");
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    expect(( (is_command_spec_v<DCommandSpec<int>>) &&
             (!is_command_registry_v<int>) ),
           "the variable templates agree");
#endif

    return;
}

// DSection
//   struct: a section of the suite: its name, and the function that runs it.
struct DSection
{
    const char* name;
    void      (*run)();
};

const DSection SECTIONS[] = {
    { "reader: a line",          reader_line },
    { "reader: an argv",         reader_argv },
    { "grammar: a pipeline",     grammar_pipeline },
    { "fold: a value threaded",  fold_threads },
    { "traits",                  traits_hold }
};

}  // namespace

/**
 * @brief Runs each section, and says how many passed and failed.
 *
 * @return 0 when every section passed, and 1 otherwise.
 *
 * Runs each section, counting it passed when it adds no failure, and says how
 * many passed and failed; the status is 0 when every section passed, and 1
 * otherwise.
 */
int
main()
{
    int passed = 0;
    int failed = 0;

    // each section
    for (const DSection& each : SECTIONS)
    {
        const int before = g_failed;

        each.run();

        // it added no failure
        if (g_failed == before)
        {
            ++passed;
            std::printf("[pass] %s\n",
                        each.name);
        }
        else
        {
            ++failed;
            std::printf("[FAIL] %s\n",
                        each.name);
        }
    }

    std::printf("passed: %d   failed: %d\n",
                passed,
                failed);

    return (failed == 0) ? 0 : 1;
}

#else

/*
main
  Below C++11 there is nothing to test: no section ran, and none failed.
*/
int
main()
{
    std::printf("passed: 0   failed: 0\n");

    return 0;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
