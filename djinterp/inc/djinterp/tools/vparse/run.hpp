/*******************************************************************************
* djinterp [tools]                                                       run.hpp
*
* One vparse run, kept whole: every stage, its trace, and what the trace says.
*   A run takes a grammar text and an input through vparse's three stages and
* records each one:
*
*     reading     the grammar text becomes rules. For notation this is itself
*                 a PEG run (the meta-grammar's program over the text), so it
*                 is traced like any other; for EBNF it is ebnf::parse.
*     building    the rules become a PEG program - through a generation plan
*                 for notation, directly for EBNF.
*     running     the program runs over the input.
*
*   From each traced PEG run the record derives the rules that matched (a tree
* of spans over the text) and, when the run failed, its frontier: the furthest
* character reached, the rules active there, and what they expected. Every
* part of the run is also laid out as a listing - rows of text - which is
* what the workbench displays, compares between runs, and saves to files.
*   Every PEG run is counted as it runs, traced or not (peg::profile): its
* steps, arrivals and revisits by rule, its calls and the calls it repeated,
* and its stacks' peaks. A request can have the program call some of its
* rules through the memo: every rule, the rules it names, or the rules a run
* without the memo says the memo pays for.
*
* HOW TO USE
* ----------
*   Fill in a DRunRequest and execute it; the run that comes back keeps every
* stage, its trace and what the trace says.
*
* OPTIONS
* -------
*   DRunRequest: the grammar, the input, the front end and the trace and
* step-limit settings, chosen at run time for each run.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/vparse/run.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTS OF A RUN
    --------------
    1.  DTraceStep
    2.  DSpan
    3.  DFrontier
    4.  DParsePass
    5.  DListing
2.  THE RUN
    -------
    1.  DRunRequest
    2.  DRunRecord
    3.  DRefusal
3.  OPERATIONS
    ----------
    1.  Running
         1.  execute
         2.  memo_rules
         3.  frontend_for_file
    2.  Describing
         1.  headline
         2.  part_names
             part_title
         3.  part_listing
         4.  escape / line_col
         5.  disassemble
         6.  refusal_of
*/

#ifndef DJINTERP_TOOLS_VPARSE_RUN_HPP
#define DJINTERP_TOOLS_VPARSE_RUN_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error, as the
// rest of the workbench is: its floor is uxoxo's.
#include "djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <map>      // std::map
#include <memory>   // std::shared_ptr
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "djinterp/modules/parsegen/cpp/vparse/gen.hpp"      // DGenProgram,
                                                             // plan
#include "djinterp/modules/parsegen/cpp/vparse/peg.hpp"      // DProgram,
                                                             // DCapture
#include "djinterp/modules/parsegen/cpp/vparse/ruleset.hpp"  // DRuleset


namespace vparse
{
namespace workbench
{

namespace vp = ::djinterp::parsegen::vparse;

// DHeatSpace
//   struct: where a run spent its work; defined in workbench_heat.hpp.
struct DHeatSpace;


//==============================================================================
// 1.  PARTS OF A RUN
//==============================================================================

// 1.1    trace_step
//------------------------------------------------------------------------------
// 1.1.1
// DTraceStep
//   struct: the machine's state before one dispatch, parsed from the line
// peg::run writes to machine::trace. The instruction is program[ip].
struct DTraceStep
{
    int m_ip    = 0;
    int m_off   = 0;
    int m_calls = 0;
    int m_back  = 0;
    int m_marks = 0;
    int m_caps  = 0;
};

// 1.2    span
//------------------------------------------------------------------------------
// 1.2.1
// DSpan
//   struct: a rule that matched text [start, end), nested depth levels deep.
struct DSpan
{
    std::string m_rule;
    int         m_start = 0;
    int         m_end   = 0;
    int         m_depth = 0;
};

// 1.3    frontier
//------------------------------------------------------------------------------
// 1.3.1
// DFrontier
//   struct: where a failing parse got furthest - the offset, the rules that
// were active there (outermost first), what the failing steps expected, and
// the trace step of the last failure there.
struct DFrontier
{
    int                      m_offset = -1;
    std::vector<std::string> m_stack;
    std::vector<std::string> m_expected;
    int                      m_step   = -1;
};

// 1.4    parse_pass
//------------------------------------------------------------------------------
// 1.4.1
// DParsePass
//   struct: one PEG run over one text, what it counted as it ran, and what
// its trace shows.
struct DParsePass
{
    bool                          m_ran      = false;
    bool                          m_matched  = false;
    std::size_t                   m_consumed = 0;
    long                          m_steps    = 0;
    std::string                   m_error;
    std::vector<vp::peg::DCapture> m_captures;
    vp::peg::DProfile              m_counts;
    std::vector<DTraceStep>       m_trace;
    std::vector<DSpan>             m_matches;   // pre-order: parents first
    DFrontier                      m_far;
    double                        m_ms = 0.0;
};

// 1.5    listing
//------------------------------------------------------------------------------
// 1.5.1
// DListing
//   struct: one part of a run as rows of text. keys are what two runs are
// compared by (a row's text without its position), marks tint a row (0 plain,
// 1 muted, 2 error, 3 a rule entry), and note explains an empty listing.
struct DListing
{
    std::vector<std::string>              m_columns;
    std::vector<std::vector<std::string>> m_rows;
    std::vector<std::string>              m_keys;
    std::vector<int>                      m_marks;
    std::string                           m_note;
};


//==============================================================================
// 2.  THE RUN
//==============================================================================

// 2.1    run_request
//------------------------------------------------------------------------------
// 2.1.1
// DRunRequest
//   struct: what to run. frontend is "notation" or "ebnf"; memoize is which
// rules the program calls through the memo - "none", "all", "auto", or
// rule names separated by commas (memo_rules); origin says where the request
// came from (typed in, or a saved run's folder).
struct DRunRequest
{
    std::string m_frontend   = "notation";
    std::string m_grammar;
    std::string m_input;
    bool        m_trace      = true;
    long        m_step_limit = 100000;
    std::string m_memoize    = "none";
    std::string m_origin;
};

// 2.2    run_record
//------------------------------------------------------------------------------
// 2.2.1
// DRunRecord
//   struct: a finished run, every stage kept.
struct DRunRecord
{
    int         m_id = 0;
    std::string m_when;
    DRunRequest m_request;

    // reading the grammar
    bool                     m_read_ok = false;
    std::string              m_read_error;
    DParsePass               m_reading;       // notation: the meta-grammar run
    vp::peg::DProgram         m_reader;        // notation: the meta-program
    std::vector<std::string> m_reader_entry;  // its rule names by address
    vp::DRuleset              m_rules;         // notation
    std::vector<std::string> m_rule_names;    // both front ends, in order
    std::vector<std::string> m_ebnf_rules;    // EBNF: "name = definition"
    std::vector<std::string> m_ebnf_tree;     // EBNF: the syntax tree, indented
    double                   m_read_ms = 0.0;

    // building the program
    bool                     m_built = false;
    std::string              m_build_error;
    vp::gen::DGenProgram     m_plan;          // notation only
    vp::peg::DProgram         m_program;
    std::vector<std::string> m_entry;         // rule name by address, or ""
    double                   m_build_ms = 0.0;

    // the memo: the rules the program calls through it, in program order,
    // and, where "auto" chose them, the steps the program took without it
    std::vector<std::string> m_memoized;
    long                     m_unmemoized_steps = -1;

    // running the program over the input
    DParsePass m_recognition;

    // where the recognition pass spent its work (null without a trace)
    std::shared_ptr<const DHeatSpace> m_heat;

    // every part as a listing, keyed by part name (trace parts excepted)
    std::map<std::string, DListing> m_parts;
};

// 2.3    refusal
//------------------------------------------------------------------------------
// 2.3.1
// DRefusal
//   struct: why a run's grammar was refused, for a diagnostic that puts the
// place first, as a compiler writes one: the 1-based line and column in the
// grammar where its reader stopped, both 0 where there is no place - the
// reader's step limit, the EBNF reader, a program that was not built - and
// the headline's sentence, the place taken out of it.
struct DRefusal
{
    int         m_line   = 0;
    int         m_column = 0;
    std::string m_sentence;
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    Running
//------------------------------------------------------------------------------
// 3.1.1
// execute
//   function: runs _request through every stage and returns the record, with
// its listings built. Never throws for a bad grammar or input; problems are
// recorded in the run.
DRunRecord execute(
    int                _id,
    const DRunRequest& _request
);

// 3.1.2
// memo_rules
//   function: the rules a memo setting names, by their first addresses in
// _run's program, in program order: every rule for "all"; none for "none"
// or nothing; and for names separated by commas, each rule named. A name no
// rule has is written to _unknown, when it is given, and none is then
// returned. "auto" names no rule: execute() chooses its rules from a run.
std::vector<int> memo_rules(
    const DRunRecord&  _run,
    const std::string& _setting,
    std::string*       _unknown
);

// 3.1.3
// frontend_for_file
//   function: the frontend a grammar's file name calls for, when nothing else
// says which: "ebnf" for a name that ends in ".ebnf", in any case, and
// "notation" for any other. Both programs open a grammar file by it.
std::string frontend_for_file(
    const std::string& _name
);

// 3.2    Describing
//------------------------------------------------------------------------------
// 3.2.1
// headline
//   function: the run's outcome as one sentence.
std::string headline(
    const DRunRecord& _run
);

// 3.2.2
// part_names / part_title
//   functions: the parts of a run in display order, and each one's title.
const std::vector<std::string>& part_names();
std::string part_title(
    const std::string& _part
);

// 3.2.3
// part_listing
//   function: the listing for _part. The trace parts are built here on demand
// (they can run to a hundred thousand rows); the rest come from run.parts.
DListing part_listing(
    const DRunRecord&  _run,
    const std::string& _part
);

// trace_row
//   function: one row of a trace listing, built without building the rest.
std::vector<std::string> trace_row(
    const DRunRecord&  _run,
    const std::string& _part,
    std::size_t        _row
);

// trace_rows
//   function: how many rows a trace part has.
std::size_t trace_rows(
    const DRunRecord&  _run,
    const std::string& _part
);

// 3.2.4
// escape / line_col
//   functions: control characters written visibly (\n, \t, \x01), and the
// 1-based line and column of _offset in _text.
std::string escape(
    const std::string& _text
);
std::pair<int, int> line_col(
    const std::string& _text,
    int                _offset
);

// 3.2.5
// disassemble
//   function: one instruction as vparse's fmt writes it, with a SET's members
// compressed to ranges ("SET [0-9]") and control characters escaped.
std::string disassemble(
    const vp::peg::DInstr& _instr
);

// 3.2.6
// refusal_of
//   function: the refusal of a run whose grammar was refused; for any other
// run, its headline, with no place.
DRefusal refusal_of(
    const DRunRecord& _run
);

}  // namespace workbench
}  // namespace vparse

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_VPARSE_RUN_HPP
