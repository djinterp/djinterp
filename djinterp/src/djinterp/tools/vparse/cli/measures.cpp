/*******************************************************************************
* djinterp [tools]                                                  measures.cpp
*
* Definitions for commands.hpp's measures: bench, corpus and compare, which
* run grammars over many inputs - those given, the grammar's own corpus
* (corpus.hpp), or both - and say what the runs did.
*   A grammar is judged and built once, by the model's execute() over no
* input, so a measure refuses a grammar in the words every other subcommand
* refuses one in, said as an error. The runs over the inputs are then the
* library's own, untraced: each counted by its profile, and timed apart from
* it. Steps repeat exactly, run after run and machine after machine; time
* does not, so an input's time is the fastest of several runs, and the two
* are never mixed.
*   --memoize auto chooses once, for the whole corpus: every input is run
* without the memo and counted, the profiles are added, and the rules the
* sum says a memo pays for are the ones the program measured calls through
* it. compare's memo is the second program's, so that a program and its
* memoized self can be held to each other.
*   LEVELS. The command line's floor is the model's, C++17, so this file's
* is: below it the file is empty rather than an error.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/vparse/cli/measures.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.17
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./commands.hpp"  // the records, subcommand::*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // the floor the header has

// std
#include <algorithm>     // std::max, std::min
#include <chrono>        // std::chrono::steady_clock
#include <cstddef>       // std::size_t
#include <cstdio>        // std::snprintf
#include <filesystem>    // std::filesystem
#include <string>        // std::string, std::to_string
#include <system_error>  // std::error_code
#include <vector>        // std::vector
// djinterp
#include "djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_option
#include "djinterp/modules/parsegen/cpp/vparse/corpus.hpp"       // generate,
                                                                 // compare
#include "djinterp/modules/parsegen/cpp/vparse/ebnf.hpp"         // ebnf::parse
#include "djinterp/modules/parsegen/cpp/vparse/peg.hpp"          // run,
                                                                 // DProfile,
                                                                 // memoized
#include "djinterp/tools/cli/c/cli_io.h"  // d_cli_write_file
#include "djinterp/tools/cli/c/cli_program.h"  // d_cli_file_error
// vparse
#include "./common.hpp"                                        // options,
                                                               // reading,
                                                               // endings,
                                                               // requests
#include "./report.hpp"                                        // DJsonObject,
                                                               // DJsonArray,
                                                               // json_strings,
                                                               // clipped
#include "../../../../../inc/djinterp/tools/vparse/run.hpp"    // execute,
                                                               // memo_rules
#include "../../../../../inc/djinterp/tools/vparse/store.hpp"  // listing_text,
                                                               // UTF-8 paths


namespace vparse
{
namespace cli
{

namespace
{

namespace fs = std::filesystem;
namespace pr = ::djinterp::parse;
namespace vp = ::djinterp::parsegen::vparse;
namespace wb = ::vparse::workbench;

using DSteady = std::chrono::steady_clock;

// SHOWN_MOST
//   constant: the most bytes of a corpus input that its name shows.
const std::size_t SHOWN_MOST = 40u;

// TIMES_FALLBACK
//   constant: how many runs of each input are timed where --times cannot be
// read; the option's own default is the same.
const long TIMES_FALLBACK = 3L;

// DItem
//   struct: one input a measure runs: the name a reader knows it by, the
// argument that named it (the text itself, for an input the corpus made),
// its bytes, and where it came from: "given", "walk" or "miss".
struct DItem
{
    std::string m_name;
    std::string m_argument;
    std::string m_bytes;
    std::string m_kind;
};

// DMeasured
//   struct: one input's run: what the program said of it, what the run
// counted, and the fastest time of the runs timed.
struct DMeasured
{
    vp::corpus::DVerdict m_verdict;
    vp::peg::DProfile    m_counts;
    double               m_ms = 0.0;
};

// DBenchReport
//   struct: what bench found: the grammar's name and the frontend that read
// it, the memo setting and the rules it chose, the steps the inputs took
// without the memo where auto chose, each input and its run, the runs'
// profiles added, and the totals.
struct DBenchReport
{
    std::string              m_grammar;
    std::string              m_frontend;
    std::string              m_memo;
    std::vector<std::string> m_memoized;
    long                     m_without    = -1;
    std::vector<DItem>       m_items;
    std::vector<DMeasured>   m_runs;
    vp::peg::DProfile        m_total;
    long                     m_steps      = 0;
    double                   m_ms         = 0.0;
    std::size_t              m_matched    = 0u;
    std::size_t              m_unfinished = 0u;
    long                     m_times      = 1;
};

// DCompareReport
//   struct: what compare found: each grammar's name and frontend, the memo
// setting and the rules it chose for the second program, the inputs, and
// the comparison.
struct DCompareReport
{
    std::string              m_first;
    std::string              m_second;
    std::string              m_first_frontend;
    std::string              m_second_frontend;
    std::string              m_memo;
    std::vector<std::string> m_memoized;
    std::vector<DItem>       m_items;
    vp::corpus::DComparison  m_found;
};

//------------------------------------------------------------------------------
// the corpus
//------------------------------------------------------------------------------
/**
 * @brief Reads how a subcommand makes its corpus.
 *
 * @param[in] _corpus  the subcommand's corpus options.
 * @return the settings, each option's value, or its default.
 */
vp::corpus::DSettings settings_of(
    const DCorpusOptions& _corpus
)
{
    const vp::corpus::DSettings fresh;
    vp::corpus::DSettings       out;

    out.m_walks   = static_cast<std::size_t>(
                      number_of(_corpus.m_walks,
                                static_cast<long>(fresh.m_walks)));
    out.m_depth   = static_cast<std::size_t>(
                      number_of(_corpus.m_depth,
                                static_cast<long>(fresh.m_depth)));
    out.m_length  = static_cast<std::size_t>(
                      number_of(_corpus.m_length,
                                static_cast<long>(fresh.m_length)));
    out.m_repeats = static_cast<std::size_t>(
                      number_of(_corpus.m_repeats,
                                static_cast<long>(fresh.m_repeats)));
    out.m_misses  = static_cast<std::size_t>(
                      number_of(_corpus.m_misses,
                                static_cast<long>(fresh.m_misses)));
    out.m_seed    = static_cast<re_std::uint64_t>(
                      number_of(_corpus.m_seed,
                                static_cast<long>(fresh.m_seed)));

    return out;
}

/**
 * @brief Makes a built grammar's corpus.
 *
 * @param[in] _built     the run that read and built the grammar.
 * @param[in] _settings  how to make it.
 * @return the samples generate() makes from the grammar's rules, as the
 *         frontend that read it reads them.
 */
std::vector<vp::corpus::DSample> corpus_of(
    const wb::DRunRecord&        _built,
    const vp::corpus::DSettings& _settings
)
{
    // the notation's rules are the run's
    if (_built.m_request.m_frontend != "ebnf")
    {
        return vp::corpus::generate(_built.m_rules,
                                    _settings);
    }

    bool       read   = false;
    const auto parsed = vp::ebnf::parse(_built.m_request.m_grammar,
                                        &read);

    return read ? vp::corpus::generate(parsed.first,
                                       _settings)
                : std::vector<vp::corpus::DSample>();
}

/**
 * @brief Lists what a measure runs: the inputs given, then the corpus.
 *
 * @param[in] _given  the inputs given, in order.
 * @param[in] _made   the corpus, in order.
 * @return each as an item, a corpus input named by its text, clipped.
 */
std::vector<DItem> items_of(
    const std::vector<DSource>&             _given,
    const std::vector<vp::corpus::DSample>& _made
)
{
    std::vector<DItem> out;

    // the inputs given, by the names they were given by
    for (const DSource& each : _given)
    {
        out.push_back(DItem{ each.m_name,
                             each.m_argument,
                             each.m_bytes,
                             "given" });
    }

    // the corpus, by its texts
    for (const vp::corpus::DSample& each : _made)
    {
        out.push_back(DItem{ "'" + clipped(wb::escape(each.m_text),
                                           SHOWN_MOST) + "'",
                             each.m_text,
                             each.m_text,
                             each.m_derived ? "walk" : "miss" });
    }

    return out;
}

/**
 * @brief Determines whether a measure runs its grammar's corpus.
 *
 * @param[in] _inputs  the inputs given.
 * @param[in] _walks   the subcommand's --walks.
 * @return whether no input was given, or --walks was.
 */
bool runs_corpus(
    const std::vector<DSource>& _inputs,
    struct dj_arg_option*       _walks
)
{
    return ( (_inputs.empty()) ||
             (given(_walks)) );
}

/**
 * @brief Counts a measure's inputs by where they came from, for a sentence.
 *
 * @param[in] _items  the inputs.
 * @return "N inputs", and, where the corpus made some, how many were walks
 *         and how many near-misses, in parentheses.
 */
std::string counted_inputs(
    const std::vector<DItem>& _items
)
{
    std::size_t walks  = 0u;
    std::size_t misses = 0u;

    // each made input, by kind
    for (const DItem& each : _items)
    {
        walks  += (each.m_kind == "walk") ? 1u : 0u;
        misses += (each.m_kind == "miss") ? 1u : 0u;
    }

    std::string out = std::to_string(_items.size()) +
                      ((_items.size() == 1u) ? " input" : " inputs");

    // the corpus's share
    if ( (walks != 0u) ||
         (misses != 0u) )
    {
        out += " (" + std::to_string(walks) + " walks, " +
               std::to_string(misses) + " near-misses)";
    }

    return out;
}

//------------------------------------------------------------------------------
// runs
//------------------------------------------------------------------------------
/**
 * @brief Gives the PEG operators, made once.
 *
 * @return the registry.
 */
const vp::DOpSet& operators()
{
    static const vp::DOpSet ops = vp::peg::make_ops();

    return ops;
}

/**
 * @brief Runs a program over an input, counted once and timed apart.
 *
 * @param[in] _program  the program.
 * @param[in] _input    the input.
 * @param[in] _limit    the step limit.
 * @param[in] _times    how many runs to time; at least 1.
 * @return what it said, what it counted, and the fastest timed run.
 */
DMeasured measure(
    const vp::peg::DProgram& _program,
    const std::string&       _input,
    long                     _limit,
    long                     _times
)
{
    DMeasured              out;
    pr::DParseState<char> counted(_input.data(),
                                  _input.size(),
                                  0);
    vp::DMachine           machine;
    vp::peg::DSinks        sinks;

    machine.m_step_limit = _limit;
    sinks.m_counts       = &out.m_counts;

    out.m_verdict.m_ok       = vp::peg::run(machine,
                                            counted,
                                            _program,
                                            operators(),
                                            sinks);
    out.m_verdict.m_consumed = out.m_verdict.m_ok ? counted.m_offset
                                          : 0u;
    out.m_verdict.m_steps    = machine.m_steps;
    out.m_verdict.m_finished = machine.m_halted;

    // each timed run, uncounted, the fastest kept
    for (long round = 0; round < _times; round++)
    {
        pr::DParseState<char>    timed(_input.data(),
                                       _input.size(),
                                       0);
        vp::DMachine              clocked;
        const DSteady::time_point start = DSteady::now();

        clocked.m_step_limit = _limit;
        (void)vp::peg::run(clocked,
                           timed,
                           _program,
                           operators());

        const double ms = std::chrono::duration<double, std::milli>(
                              DSteady::now() - start).count();

        out.m_ms = (round == 0) ? ms
                                : std::min(out.m_ms,
                                           ms);
    }

    return out;
}

/**
 * @brief Works out the rules a measured program calls through the memo.
 *
 * @param[in]  _built    the run that built the program, its entries
 *                       labelled.
 * @param[in]  _items    the inputs the program will run over.
 * @param[in]  _setting  the --memoize value.
 * @param[in]  _limit    the step limit.
 * @param[out] _unknown  receives a name the setting gives that no rule has.
 * @param[out] _without  receives, for "auto", the steps the inputs took
 *                       without the memo; left alone otherwise.
 * @return the rules, by their first addresses; none where a name is
 *         unknown.
 *
 * "auto" counts every input's run without the memo and chooses from the sum
 * (peg::accumulate, peg::worth_memoizing), so that one choice serves the
 * whole corpus, as one program does.
 */
std::vector<int> memo_for(
    const wb::DRunRecord&     _built,
    const std::vector<DItem>& _items,
    const std::string&        _setting,
    long                      _limit,
    std::string&              _unknown,
    long&                     _without
)
{
    // names, all, or none
    if (_setting != "auto")
    {
        return wb::memo_rules(_built,
                              _setting,
                              &_unknown);
    }

    vp::peg::DProfile total;

    _without = 0;

    // every input, without the memo, counted
    for (const DItem& each : _items)
    {
        const DMeasured run = measure(_built.m_program,
                                      each.m_bytes,
                                      _limit,
                                      0);

        vp::peg::accumulate(total,
                            run.m_counts);
        _without += run.m_verdict.m_steps;
    }

    return vp::peg::worth_memoizing(total);
}

/**
 * @brief Names a measured program's memoized rules.
 *
 * @param[in] _built   the run that built the program.
 * @param[in] _starts  the rules, by their first addresses.
 * @return their names, in the order given.
 */
std::vector<std::string> names_of(
    const wb::DRunRecord&   _built,
    const std::vector<int>& _starts
)
{
    std::vector<std::string> out;

    // each by the label at its start
    for (const int start : _starts)
    {
        const std::size_t at = static_cast<std::size_t>(start);

        out.push_back( (at < _built.m_entry.size()) &&
                       (!_built.m_entry[at].empty())
                           ? _built.m_entry[at]
                           : "@" + std::to_string(start));
    }

    return out;
}

//------------------------------------------------------------------------------
// what is printed
//------------------------------------------------------------------------------
/**
 * @brief Writes milliseconds as text: three decimals.
 *
 * @param[in] _ms  the time.
 * @return the number, for text and for JSON alike.
 */
std::string ms_of(
    double _ms
)
{
    char text[32] = {};

    (void)std::snprintf(text,
                        sizeof(text),
                        "%.3f",
                        _ms);

    return std::string(text);
}

/**
 * @brief Says what a run said of its input, in a word or three.
 *
 * @param[in] _verdict  the run's verdict.
 * @return "matched", "did not match", or "ran out of steps".
 */
std::string said(
    const vp::corpus::DVerdict& _verdict
)
{
    // the step limit stopped it
    if (!_verdict.m_finished)
    {
        return "ran out of steps";
    }

    return _verdict.m_ok ? "matched"
                         : "did not match";
}

/**
 * @brief Says what the memo did over a measure's inputs.
 *
 * @param[in] _report  what bench found.
 * @return the sentence, its period included.
 */
std::string memo_sentence(
    const DBenchReport& _report
)
{
    const bool chose = (_report.m_memo == "auto");

    // none asked for
    if ( (_report.m_memo.empty()) ||
         (_report.m_memo == "none") )
    {
        return "Memo: none.";
    }

    // asked for, and nothing to call through it
    if (_report.m_memoized.empty())
    {
        return chose ? "Memo: auto - no rule repeats enough work to pay "
                       "for it."
                     : "Memo: none.";
    }

    std::string out = "Memo: " + std::string(chose ? "auto - " : "") +
                      joined(_report.m_memoized) + "; " +
                      std::to_string(_report.m_total.m_memo_entries) +
                      " results kept at most, " +
                      std::to_string(_report.m_total.m_memo_hits) +
                      " calls answered";

    // where a run without it was counted
    if (_report.m_without >= 0)
    {
        out += "; " + std::to_string(_report.m_without) + " steps without it";
    }

    return out + ".";
}

/**
 * @brief Lays out bench's inputs, a row each.
 *
 * @param[in] _report  what bench found.
 * @return the listing: an input, what the program said, its steps, its
 *         revisits, and its time.
 */
wb::DListing inputs_listing(
    const DBenchReport& _report
)
{
    wb::DListing out;

    out.m_columns = { "input", "result", "steps", "revisits", "ms" };
    out.m_note    = "No input was run.";

    // a row an input, in order
    for (std::size_t at = 0u; at < _report.m_items.size(); at++)
    {
        const DMeasured& run = _report.m_runs[at];

        out.m_rows.push_back({ _report.m_items[at].m_name,
                               said(run.m_verdict),
                               std::to_string(run.m_verdict.m_steps),
                               std::to_string(run.m_counts.m_revisits),
                               ms_of(run.m_ms) });
        out.m_marks.push_back(run.m_verdict.m_finished ? 0 : 2);
    }

    return out;
}

/**
 * @brief Lays out bench's rules, a row each, over every input.
 *
 * @param[in] _report  what bench found.
 * @param[in] _built   the run that built the program, for the rules' names.
 * @return the listing, as a run's profile part lays one out.
 */
wb::DListing rules_listing(
    const DBenchReport&   _report,
    const wb::DRunRecord& _built
)
{
    wb::DListing out;

    out.m_columns = { "rule", "calls", "repeats", "repeat steps", "memo hits",
                      "steps", "arrivals", "revisits" };
    out.m_note    = "No input was run, so nothing was counted.";

    // a row a rule, in program order
    for (const vp::peg::DProfile::DRuleCounts& each : _report.m_total.m_rules)
    {
        out.m_rows.push_back({ names_of(_built,
                                        { each.m_start })[0],
                               std::to_string(each.m_calls),
                               std::to_string(each.m_repeats),
                               std::to_string(each.m_repeat_steps),
                               std::to_string(each.m_hits),
                               std::to_string(each.m_steps),
                               std::to_string(each.m_arrivals),
                               std::to_string(each.m_revisits) });
        out.m_marks.push_back((each.m_repeats > 0u) ? 2 : 0);
    }

    return out;
}

/**
 * @brief Says what bench found, as text.
 *
 * @param[in] _report  what bench found.
 * @param[in] _built   the run that built the program.
 * @return the totals, a line each, then the inputs and the rules under
 *         their titles.
 */
std::string bench_text(
    const DBenchReport&   _report,
    const wb::DRunRecord& _built
)
{
    const vp::peg::DProfile& total = _report.m_total;
    std::string              out   =
        _report.m_grammar + " over " + counted_inputs(_report.m_items) + ": " +
        std::to_string(_report.m_matched) + " matched";

    // runs the step limit stopped
    if (_report.m_unfinished != 0u)
    {
        out += ", " + std::to_string(_report.m_unfinished) +
               " ran out of steps";
    }

    out += ".\nSteps: " + std::to_string(_report.m_steps) + " in all; " +
           std::to_string(total.m_revisits) + " revisits; at most " +
           std::to_string(total.m_peak_calls) + " calls, " +
           std::to_string(total.m_peak_back) + " backtrack points, " +
           std::to_string(total.m_peak_marks) + " marks, " +
           std::to_string(total.m_peak_caps) + " captures.\n" +
           memo_sentence(_report) + "\nTime: " + ms_of(_report.m_ms) +
           " ms in all, the fastest of " + std::to_string(_report.m_times) +
           ((_report.m_times == 1) ? " run" : " runs") + " of each input.\n";

    out += "\nInputs\n------\n" +
           wb::listing_text(inputs_listing(_report)) +
           "\nRules\n-----\n" +
           wb::listing_text(rules_listing(_report,
                                          _built));

    return out;
}

/**
 * @brief Writes bench's counts a rule, as JSON records.
 *
 * @param[in] _built  the run that built the program, which names the rules.
 * @param[in] _total  the counts over every input.
 * @return a record a rule.
 */
DJsonArray bench_rules(
    const wb::DRunRecord&    _built,
    const vp::peg::DProfile& _total
)
{
    DJsonArray rules;

    // a record a rule
    for (const vp::peg::DProfile::DRuleCounts& each : _total.m_rules)
    {
        DJsonObject rule;

        rule.add_string("rule",
                        names_of(_built,
                                 { each.m_start })[0])
            .add_count("calls",
                       each.m_calls)
            .add_count("repeats",
                       each.m_repeats)
            .add_count("repeat_steps",
                       each.m_repeat_steps)
            .add_count("hits",
                       each.m_hits)
            .add_count("steps",
                       each.m_steps)
            .add_count("arrivals",
                       each.m_arrivals)
            .add_count("revisits",
                       each.m_revisits);
        rules.add(rule.line());
    }

    return rules;
}

/**
 * @brief Writes bench's measure of each input, as JSON records.
 *
 * @param[in] _report  what bench found.
 * @return a record an input.
 */
DJsonArray bench_runs(
    const DBenchReport& _report
)
{
    DJsonArray runs;

    // a record an input
    for (std::size_t at = 0u; at < _report.m_items.size(); at++)
    {
        const DMeasured& one   = _report.m_runs[at];
        const long       steps = std::max(0L,
                                          one.m_verdict.m_steps);
        DJsonObject      run;

        run.add_string("input",
                       _report.m_items[at].m_argument)
           .add_string("kind",
                       _report.m_items[at].m_kind)
           .add_bool("matched",
                     one.m_verdict.m_ok)
           .add_count("consumed",
                      one.m_verdict.m_consumed)
           .add_count("steps",
                      static_cast<std::size_t>(steps))
           .add_bool("finished",
                     one.m_verdict.m_finished)
           .add_count("revisits",
                      one.m_counts.m_revisits)
           .add("ms",
                ms_of(one.m_ms));
        runs.add(run.line());
    }

    return runs;
}

/**
 * @brief Says what bench found, as JSON.
 *
 * @param[in] _report  what bench found.
 * @param[in] _built   the run that built the program.
 * @return the JSON document, and a newline.
 */
std::string bench_json(
    const DBenchReport&   _report,
    const wb::DRunRecord& _built
)
{
    const vp::peg::DProfile& total = _report.m_total;
    const DJsonArray         rules = bench_rules(_built,
                                                 total);
    const DJsonArray         runs  = bench_runs(_report);
    DJsonObject              peaks;
    DJsonObject              memo;

    peaks.add_count("calls",
                    total.m_peak_calls)
         .add_count("back",
                    total.m_peak_back)
         .add_count("marks",
                    total.m_peak_marks)
         .add_count("caps",
                    total.m_peak_caps);
    memo.add_count("entries",
                   total.m_memo_entries)
        .add_count("hits",
                   total.m_memo_hits)
        .add_count("misses",
                   total.m_memo_misses);

    DJsonObject out;

    out.add_string("grammar",
                   _report.m_grammar)
       .add_string("frontend",
                   _report.m_frontend)
       .add_bool("accepted",
                 true)
       .add_string("error",
                   std::string())
       .add_string("memoize",
                   _report.m_memo)
       .add("memoized",
            json_strings(_report.m_memoized))
       .add_count("inputs",
                  _report.m_items.size())
       .add_count("matched",
                  _report.m_matched)
       .add_count("unfinished",
                  _report.m_unfinished)
       .add_count("steps",
                  static_cast<std::size_t>(std::max(0L,
                                                    _report.m_steps)))
       .add("unmemoized_steps",
            (_report.m_without >= 0) ? std::to_string(_report.m_without)
                                     : std::string("null"))
       .add_count("revisits",
                  total.m_revisits)
       .add("peaks",
            peaks.line())
       .add("memo",
            memo.line())
       .add("ms",
            ms_of(_report.m_ms))
       .add_count("times",
                  static_cast<std::size_t>(_report.m_times))
       .add("rules",
            rules.text(2u))
       .add("runs",
            runs.text(2u));

    return out.text(0u) + "\n";
}

/**
 * @brief Ends a measure that ran nothing, a grammar refused: the refusal
 *        said as an error, and, for JSON, printed as a document too.
 *
 * @param[in] _output   the subcommand's output options.
 * @param[in] _context  the run of the command line.
 * @param[in] _print    whether to print the document: false where -q leaves
 *                      out what the status says.
 * @param[in] _name     the grammar's name.
 * @param[in] _run      the run that found it refused.
 * @return exit_status::REFUSED.
 */
int refused(
    const DOutputOptions& _output,
    const DContext&       _context,
    bool                  _print,
    const std::string&    _name,
    const wb::DRunRecord& _run
)
{
    const int said = refuse(_context,
                            _name,
                            _run);

    // text has nothing more to say
    if ( (!wants_json(_output)) ||
         (!_print) )
    {
        return said;
    }

    DJsonObject out;

    out.add_string("grammar",
                   _name)
       .add_string("frontend",
                   _run.m_request.m_frontend)
       .add_bool("accepted",
                 false)
       .add_string("error",
                   wb::headline(_run));

    return emit(_context,
                out.text(0u) + "\n",
                said);
}

/**
 * @brief Says what one program said of an input, for compare's sentence.
 *
 * @param[in] _name     the program's grammar.
 * @param[in] _verdict  what it said.
 * @param[in] _length   whether to say how far a match read.
 * @return "NAME matched", with the length where asked, "NAME did not
 *         match" or "NAME ran out of steps".
 */
std::string said_by(
    const std::string&          _name,
    const vp::corpus::DVerdict& _verdict,
    bool                        _length
)
{
    std::string out = _name + " " + said(_verdict);

    // two matches that read different lengths say how far
    if ( (_verdict.m_ok) &&
         (_length) )
    {
        out += " " + std::to_string(_verdict.m_consumed) + " characters";
    }

    return out;
}

/**
 * @brief Says what compare found, as text.
 *
 * @param[in] _report  what compare found.
 * @return whether the programs agreed, each input they did not agree on, a
 *         line each, and each program's steps.
 */
std::string compare_text(
    const DCompareReport& _report
)
{
    const vp::corpus::DComparison& found = _report.m_found;
    std::string                    out;

    // agreed: one sentence
    if (found.m_differences.empty())
    {
        out = _report.m_first + " and " + _report.m_second + " agree over " +
              counted_inputs(_report.m_items) + ": " +
              std::to_string(found.m_matched) + " matched by both.\n";
    }
    else
    {
        out = _report.m_first + " and " + _report.m_second + " differ on " +
              std::to_string(found.m_differences.size()) + " of " +
              counted_inputs(_report.m_items) + ":\n";

        // a line an input, as each program said it
        for (const vp::corpus::DDifference& each : found.m_differences)
        {
            const bool length = ( (each.m_first.m_ok) &&
                                  (each.m_second.m_ok) );

            out += "  " + _report.m_items[each.m_index].m_name + ": " +
                   said_by(_report.m_first,
                           each.m_first,
                           length) + "; " +
                   said_by(_report.m_second,
                           each.m_second,
                           length) + ".\n";
        }
    }

    out += _report.m_first + " took " + std::to_string(found.m_first_steps) +
           " steps; " + _report.m_second + " " +
           std::to_string(found.m_second_steps);

    // the second program's memo, where it has one
    if (!_report.m_memoized.empty())
    {
        out += ", its memo for " + joined(_report.m_memoized) +
               ((_report.m_memo == "auto") ? " (auto)" : "");
    }

    return out + ".\n";
}

/**
 * @brief Writes one program's verdict on an input as a JSON object.
 *
 * @param[in] _verdict  the verdict.
 * @return the object, on one line.
 */
std::string verdict_json(
    const vp::corpus::DVerdict& _verdict
)
{
    DJsonObject out;

    out.add_bool("matched",
                 _verdict.m_ok)
       .add_count("consumed",
                  _verdict.m_consumed)
       .add_count("steps",
                  static_cast<std::size_t>(std::max(0L,
                                                    _verdict.m_steps)))
       .add_bool("finished",
                 _verdict.m_finished);

    return out.line();
}

/**
 * @brief Says what compare found, as JSON.
 *
 * @param[in] _report  what compare found.
 * @return the JSON document, and a newline.
 */
std::string compare_json(
    const DCompareReport& _report
)
{
    const vp::corpus::DComparison& found = _report.m_found;
    DJsonArray                     differences;

    // a record an input they did not agree on
    for (const vp::corpus::DDifference& each : found.m_differences)
    {
        DJsonObject one;

        one.add_string("input",
                       _report.m_items[each.m_index].m_argument)
           .add_string("kind",
                       _report.m_items[each.m_index].m_kind)
           .add("first",
                verdict_json(each.m_first))
           .add("second",
                verdict_json(each.m_second));
        differences.add(one.line());
    }

    DJsonObject out;

    out.add_string("first",
                   _report.m_first)
       .add_string("second",
                   _report.m_second)
       .add_string("first_frontend",
                   _report.m_first_frontend)
       .add_string("second_frontend",
                   _report.m_second_frontend)
       .add_bool("accepted",
                 true)
       .add_string("error",
                   std::string())
       .add_string("memoize",
                   _report.m_memo)
       .add("memoized",
            json_strings(_report.m_memoized))
       .add_count("inputs",
                  found.m_inputs)
       .add_count("matched",
                  found.m_matched)
       .add_bool("agreed",
                 found.m_differences.empty())
       .add("differences",
            differences.text(2u))
       .add_count("first_steps",
                  static_cast<std::size_t>(std::max(0L,
                                                    found.m_first_steps)))
       .add_count("second_steps",
                  static_cast<std::size_t>(std::max(0L,
                                                    found.m_second_steps)));

    return out.text(0u) + "\n";
}

/**
 * @brief Lays out a corpus, an input a row.
 *
 * @param[in] _samples  the corpus.
 * @return the listing: each input's number, kind and text.
 */
wb::DListing corpus_listing(
    const std::vector<vp::corpus::DSample>& _samples
)
{
    wb::DListing out;

    out.m_columns = { "#", "kind", "text" };
    out.m_note    = "No walk of the grammar ends: its start rule has no way "
                  "out, every alternative reaching it again before any text.";

    // a row an input, in order
    for (std::size_t at = 0u; at < _samples.size(); at++)
    {
        out.m_rows.push_back({ std::to_string(at + 1u),
                               _samples[at].m_derived ? "walk" : "miss",
                               wb::escape(_samples[at].m_text) });
        out.m_marks.push_back(_samples[at].m_derived ? 0 : 1);
    }

    return out;
}

/**
 * @brief Names the file a corpus input is written to.
 *
 * @param[in] _index   the input's place in the corpus, from 0.
 * @param[in] _count   how many inputs there are.
 * @param[in] _sample  the input.
 * @return its number, zero-padded to the widest number, then its kind:
 *         `0001-walk.txt`.
 */
std::string file_name(
    std::size_t                _index,
    std::size_t                _count,
    const vp::corpus::DSample& _sample
)
{
    const std::size_t width  = std::max<std::size_t>(4u,
                                                     std::to_string(_count)
                                                         .size());
    std::string       number = std::to_string(_index + 1u);

    number.insert(0u,
                  width - std::min(width,
                                   number.size()),
                  '0');

    return number + (_sample.m_derived ? "-walk.txt" : "-miss.txt");
}

/**
 * @brief Writes a corpus, an input a file, to a folder, each file whole or
 *        not at all, as the kit writes one (GRAMMAR.html, R20).
 *
 * @param[in]  _folder   the folder, in UTF-8; made if it is not there.
 * @param[in]  _samples  the corpus.
 * @param[in]  _context  the run of the command line, which says a failure.
 * @param[out] _files    receives each file's path, in UTF-8, in order.
 * @return exit_status::PASSED when every file was written; REFUSED, said,
 *         when the folder could not be made, or a file not written - the
 *         files before it written, and the one that failed as it was.
 */
int write_corpus(
    const std::string&                      _folder,
    const std::vector<vp::corpus::DSample>& _samples,
    const DContext&                         _context,
    std::vector<std::string>&               _files
)
{
    const fs::path  folder = wb::path_from_utf8(_folder);
    std::error_code code;

    fs::create_directories(folder,
                           code);

    // a folder that is not there, and cannot be made
    if ( (code) &&
         (!fs::is_directory(folder)) )
    {
        return fail(_context,
                    "cannot make '" + _folder + "': " + code.message());
    }

    // a file an input
    for (std::size_t at = 0u; at < _samples.size(); at++)
    {
        const std::string file   =
            wb::utf8_from_path(folder / file_name(at,
                                                  _samples.size(),
                                                  _samples[at]));
        const int         failed = d_cli_write_file(file.c_str(),
                                                    _samples[at].m_text.data(),
                                                    _samples[at].m_text.size());

        // a file that cannot be written ends the writing
        if (failed != 0)
        {
            return d_cli_file_error(_context.m_program,
                                    "write",
                                    file.c_str(),
                                    failed);
        }

        _files.push_back(file);
    }

    return DExitStatus::PASSED;
}

/**
 * @brief Says what corpus made, as text.
 *
 * @param[in] _grammar  the grammar's name.
 * @param[in] _samples  the corpus.
 * @param[in] _folder   the folder it was written to; empty when it was not.
 * @return the listing, or the sentence saying where the files went.
 */
std::string corpus_text(
    const std::string&                      _grammar,
    const std::vector<vp::corpus::DSample>& _samples,
    const std::string&                      _folder
)
{
    // listed, where it was not written
    if (_folder.empty())
    {
        return wb::listing_text(corpus_listing(_samples));
    }

    std::size_t walks = 0u;

    // the walks among them
    for (const vp::corpus::DSample& each : _samples)
    {
        walks += each.m_derived ? 1u : 0u;
    }

    return "Wrote " + std::to_string(_samples.size()) + " inputs from " +
           _grammar + " to " + _folder + ": " + std::to_string(walks) +
           " walks and " + std::to_string(_samples.size() - walks) +
           " near-misses.\n";
}

/**
 * @brief Says what corpus made, as JSON.
 *
 * @param[in] _grammar   the grammar's name.
 * @param[in] _settings  how the corpus was made.
 * @param[in] _samples   the corpus.
 * @param[in] _files     each input's file; none when it was not written.
 * @return the JSON document, and a newline.
 */
std::string corpus_json(
    const std::string&                      _grammar,
    const vp::corpus::DSettings&            _settings,
    const std::vector<vp::corpus::DSample>& _samples,
    const std::vector<std::string>&         _files
)
{
    DJsonArray inputs;

    // a record an input
    for (std::size_t at = 0u; at < _samples.size(); at++)
    {
        DJsonObject one;

        one.add_string("text",
                       _samples[at].m_text)
           .add_string("kind",
                       _samples[at].m_derived ? "walk" : "miss")
           .add_string("file",
                       (at < _files.size()) ? _files[at]
                                            : std::string());
        inputs.add(one.line());
    }

    DJsonObject out;

    out.add_string("grammar",
                   _grammar)
       .add_bool("accepted",
                 true)
       .add_string("error",
                   std::string())
       .add_count("walks",
                  _settings.m_walks)
       .add_count("depth",
                  _settings.m_depth)
       .add_count("seed",
                  static_cast<std::size_t>(_settings.m_seed))
       .add("inputs",
            inputs.text(2u))
       .add_count("length",
                  _settings.m_length)
       .add_count("repeats",
                  _settings.m_repeats)
       .add_count("misses",
                  _settings.m_misses);

    return out.text(0u) + "\n";
}

//------------------------------------------------------------------------------
// reading compare's grammars
//------------------------------------------------------------------------------
/**
 * @brief Works out which frontend reads compare's second grammar.
 *
 * @param[in] _command  the subcommand.
 * @return --ebnf's or --frontend's, as for the first; and, when neither was
 *         given, the one the second grammar's own name calls for.
 */
std::string second_frontend(
    const DCompareCommand& _command
)
{
    // said outright, for both
    if ( (given(_command.m_source.m_ebnf)) ||
         (given(_command.m_source.m_frontend)) )
    {
        return frontend_of(_command.m_source);
    }

    return wb::frontend_for_file(value_of(_command.m_second));
}

/**
 * @brief Reads what compare is given: both grammars, then the inputs, the
 *        standard input at most once among them.
 *
 * @param[in]  _command  the subcommand.
 * @param[in]  _context  the standard input `-` reads, and where a failure
 *                       is written.
 * @param[out] _read     receives the first grammar and the inputs.
 * @param[out] _second   receives the second grammar.
 * @return exit_status::PASSED when everything was read; otherwise REFUSED,
 *         the failure said.
 */
int read_compared(
    const DCompareCommand& _command,
    const DContext&        _context,
    DSources&              _read,
    DSource&               _second
)
{
    const bool                     as_text  = given(_command.m_text);
    const std::vector<std::string> names    = values_of(_command.m_inputs);
    const std::size_t              standard =
        standard_inputs(names,
                        as_text) +
        ((value_of(_command.m_source.m_grammar) == STANDARD_INPUT) ? 1u : 0u) +
        ((value_of(_command.m_second) == STANDARD_INPUT) ? 1u : 0u);

    // '-' named for more than one of them
    if (standard > 1u)
    {
        return usage_error(_command.m_command,
                           "standard input can be read once: - may stand "
                           "for one grammar or for one input",
                           _context);
    }

    std::string unread = read_grammar(_command.m_source,
                                      _context,
                                      _read.m_grammar);
    std::string error;

    // the second grammar, once the first is read
    if ( (unread.empty()) &&
         (!read_source(value_of(_command.m_second),
                       false,
                       _context,
                       _second,
                       error)) )
    {
        unread = error;
    }

    // the inputs, once both grammars are read
    if (unread.empty())
    {
        unread = read_inputs(names,
                             as_text,
                             _context,
                             _read.m_inputs);
    }

    // a file that cannot be read
    if (!unread.empty())
    {
        return fail(_context,
                    unread);
    }

    return DExitStatus::PASSED;
}

/**
 * @brief Gives the inputs' bytes, in order.
 *
 * @param[in] _items  the inputs.
 * @return their bytes, an input a text.
 */
std::vector<std::string> texts_of(
    const std::vector<DItem>& _items
)
{
    std::vector<std::string> texts;

    // each input, in order
    for (const DItem& each : _items)
    {
        texts.push_back(each.m_bytes);
    }

    return texts;
}

}  // anonymous namespace

namespace subcommand
{

/*
subcommand::bench
  The grammar is built once, by a run over no input; then every input, given
or made, is run by the library on the program the memo setting makes of it,
counted once and timed --times over. Nothing is traced: a corpus of
thousands would be a trace of millions of lines, and the profile counts
what the heat map would, without one.
*/
int bench(
    const DBenchCommand& _command,
    const DContext&      _context
)
{
    DSources  read;
    const int status = read_all(_command,
                                _context,
                                read);

    // a file named wrongly, or '-' named twice
    if (status != DExitStatus::PASSED)
    {
        return status;
    }

    const std::string    frontend = frontend_of(_command.m_source);
    const long           limit    = step_limit_of(_command.m_run);
    const wb::DRunRecord built    = wb::execute(1,
                                                request_for(frontend,
                                                            read.m_grammar,
                                                            DSource(),
                                                            false,
                                                            limit));

    // refused: the run's own sentence says why
    if (!accepted(built))
    {
        return refused(_command.m_output,
                       _context,
                       true,
                       read.m_grammar.m_name,
                       built);
    }

    DBenchReport report;
    std::string  unknown;

    report.m_grammar  = read.m_grammar.m_name;
    report.m_frontend = frontend;
    report.m_memo     = memo_of(_command.m_run.m_memoize);
    report.m_times    = std::max(1L,
                                 number_of(_command.m_times,
                                           TIMES_FALLBACK));
    report.m_items    = items_of(read.m_inputs,
                                 runs_corpus(read.m_inputs,
                                             _command.m_corpus.m_walks)
                                     ? corpus_of(built,
                                                 settings_of(_command.m_corpus))
                                     : std::vector<vp::corpus::DSample>());

    const std::vector<int> starts = memo_for(built,
                                             report.m_items,
                                             report.m_memo,
                                             limit,
                                             unknown,
                                             report.m_without);

    // a name no rule has: the request is refused, as a run refuses it
    if (!unknown.empty())
    {
        return fail(_context,
                    read.m_grammar.m_name + ": no rule is named " + unknown +
                        ", to be called through the memo");
    }

    const vp::peg::DProgram program = vp::peg::memoized(built.m_program,
                                                        starts);

    report.m_memoized = names_of(built,
                                 starts);

    // every input, counted and timed
    for (const DItem& each : report.m_items)
    {
        const DMeasured run = measure(program,
                                      each.m_bytes,
                                      limit,
                                      report.m_times);

        vp::peg::accumulate(report.m_total,
                            run.m_counts);
        report.m_steps      += run.m_verdict.m_steps;
        report.m_ms         += run.m_ms;
        report.m_matched    += run.m_verdict.m_ok ? 1u : 0u;
        report.m_unfinished += run.m_verdict.m_finished ? 0u : 1u;
        report.m_runs.push_back(run);
    }

    return emit(_context,
                wants_json(_command.m_output) ? bench_json(report,
                                                           built)
                                            : bench_text(report,
                                                         built),
                DExitStatus::PASSED);
}

/*
subcommand::corpus
  The grammar is built as every subcommand builds one, so a grammar refused
anywhere is refused here; the corpus is then made from the rules as the
frontend read them.
*/
int corpus(
    const DCorpusCommand& _command,
    const DContext&       _context
)
{
    DSource           grammar;
    const std::string unread = read_grammar(_command.m_source,
                                            _context,
                                            grammar);

    // a grammar that cannot be read
    if (!unread.empty())
    {
        return fail(_context,
                    unread);
    }

    const wb::DRunRecord built =
        wb::execute(1,
                    request_for(frontend_of(_command.m_source),
                                grammar,
                                DSource(),
                                false,
                                wb::DRunRequest().m_step_limit));

    // refused: the run's own sentence says why
    if (!accepted(built))
    {
        return refused(_command.m_output,
                       _context,
                       true,
                       grammar.m_name,
                       built);
    }

    const vp::corpus::DSettings            settings =
        settings_of(_command.m_corpus);
    const std::vector<vp::corpus::DSample> samples  = corpus_of(built,
                                                                settings);
    const std::string                      folder   =
        value_of(_command.m_folder);
    std::vector<std::string>               files;
    const int                              written  =
        folder.empty() ? static_cast<int>(DExitStatus::PASSED)
                       : write_corpus(folder,
                                      samples,
                                      _context,
                                      files);

    // written before anything is printed, so a failure prints only itself
    if (written != DExitStatus::PASSED)
    {
        return written;
    }

    return emit(_context,
                wants_json(_command.m_output) ? corpus_json(grammar.m_name,
                                                            settings,
                                                            samples,
                                                            files)
                                            : corpus_text(grammar.m_name,
                                                          samples,
                                                          folder),
                DExitStatus::PASSED);
}

/*
subcommand::compare
  Both grammars are built as every subcommand builds one, the corpus is the
first's, and corpus::compare() runs the two programs over every input: the
first as built, the second as the memo setting makes it.
*/
int compare(
    const DCompareCommand& _command,
    const DContext&        _context
)
{
    DSources  read;
    DSource   second;
    const int status = read_compared(_command,
                                     _context,
                                     read,
                                     second);

    // a file named wrongly, or '-' named twice
    if (status != DExitStatus::PASSED)
    {
        return status;
    }

    DCompareReport report;

    report.m_first           = read.m_grammar.m_name;
    report.m_second          = second.m_name;
    report.m_first_frontend  = frontend_of(_command.m_source);
    report.m_second_frontend = second_frontend(_command);
    report.m_memo            = memo_of(_command.m_run.m_memoize);

    const long           limit = step_limit_of(_command.m_run);
    const wb::DRunRecord one   =
        wb::execute(1,
                    request_for(report.m_first_frontend,
                                read.m_grammar,
                                DSource(),
                                false,
                                limit));
    const wb::DRunRecord other =
        wb::execute(1,
                    request_for(report.m_second_frontend,
                                second,
                                DSource(),
                                false,
                                limit));

    // either refused: its own sentence says why
    if ( (!accepted(one)) ||
         (!accepted(other)) )
    {
        const bool first_refused = !accepted(one);

        return refused(_command.m_output,
                       _context,
                       !quiet(_context),
                       first_refused ? report.m_first
                                     : report.m_second,
                       first_refused ? one
                                     : other);
    }

    std::string unknown;
    long        without = -1;

    report.m_items = items_of(read.m_inputs,
                              runs_corpus(read.m_inputs,
                                          _command.m_corpus.m_walks)
                                  ? corpus_of(one,
                                              settings_of(_command.m_corpus))
                                  : std::vector<vp::corpus::DSample>());

    const std::vector<int> starts = memo_for(other,
                                             report.m_items,
                                             report.m_memo,
                                             limit,
                                             unknown,
                                             without);

    // a name the second grammar has no rule for
    if (!unknown.empty())
    {
        return fail(_context,
                    report.m_second + ": no rule is named " + unknown +
                        ", to be called through the memo");
    }

    const std::vector<std::string> texts = texts_of(report.m_items);

    report.m_memoized = names_of(other,
                                 starts);
    report.m_found    = vp::corpus::compare(one.m_program,
                                            vp::peg::memoized(other.m_program,
                                                              starts),
                                            texts,
                                            limit);

    const int verdict = report.m_found.m_differences.empty()
                            ? DExitStatus::PASSED
                            : DExitStatus::NO_MATCH;

    // quiet, the status says it all
    return quiet(_context)
           ? verdict
           : emit(_context,
                  wants_json(_command.m_output) ? compare_json(report)
                                                : compare_text(report),
                  verdict);
}

}  // namespace subcommand

}  // namespace cli
}  // namespace vparse


#endif  // floor, for now
