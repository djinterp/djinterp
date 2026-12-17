/*******************************************************************************
* djinterp [tools]                                                  commands.hpp
*
* The command line's subcommands: the options each one reads, and the
* function that does what it asks. The handlers of check, compile, match,
* run, replay and saved are commands.cpp's; those of bench, corpus and
* compare, which measure a grammar over many inputs, are measures.cpp's.
*   cli.cpp makes the command tree on the kit and fills these records with
* the options it makes; once a parse succeeds, the kit runs the work of the
* subcommand that was used, which hands the handler its record, and the
* handler reads what was given through it. A record holds the options and
* not their values, so the parser stays the one place a value lives, and a
* default is the one the option shows in help.
*   Every handler returns an exit status (cli.hpp) and writes its output only
* once that output is whole, so a run that fails part-way prints the failure
* and nothing else. Every failure - a file that cannot be read or written, a
* grammar refused, a want of memory - is said as the kit says one,
* `vparse: error: MESSAGE` on the error stream, and is trouble, 2, so that
* every way the command line can refuse to go on reads the same.
*
*
* path:      /src/djinterp/tools/vparse/cli/commands.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.12
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTION RECORDS
    --------------
    1.  DSourceOptions
    2.  DRunOptions
    3.  DOutputOptions
    4.  DSaveOptions
    5.  DCorpusOptions
2.  SUBCOMMANDS
    -----------
    1.  The records
         1.  DCheckCommand
         2.  DCompileCommand
         3.  DMatchCommand
         4.  DRunCommand
         5.  DReplayCommand
         6.  DSavedCommand
         7.  DBenchCommand
         8.  DCorpusCommand
         9.  DCompareCommand
    2.  The tree
         1.  DCommandLine
3.  HANDLERS
    --------
    1.  subcommand::check
    2.  subcommand::compile
    3.  subcommand::match
    4.  subcommand::run
    5.  subcommand::replay
    6.  subcommand::saved
    7.  subcommand::bench
    8.  subcommand::corpus
    9.  subcommand::compare
*/

#ifndef VPARSE_CLI_COMMANDS_HPP
#define VPARSE_CLI_COMMANDS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error, as
// the model it drives is.
#include "djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_command,
                                                         // dj_arg_option
// vparse
#include "./cli.hpp"  // DContext

namespace vparse
{
namespace cli
{


//==============================================================================
// 1.  OPTION RECORDS
//==============================================================================
//   Groups of options more than one subcommand takes. Each pointer is an
// option its subcommand owns, valid while the parser lives.

// 1.1    source_options
//------------------------------------------------------------------------------
// 1.1.1
// DSourceOptions
//   struct: the grammar a subcommand reads, and how: `DGrammar` is the
// operand GRAMMAR; `DFrontend` is -f/--frontend; `ebnf` is --ebnf, the same
// as --frontend ebnf.
struct DSourceOptions
{
    struct dj_arg_option* m_grammar  = nullptr;
    struct dj_arg_option* m_frontend = nullptr;
    struct dj_arg_option* m_ebnf     = nullptr;
};

// 1.2    run_options
//------------------------------------------------------------------------------
// 1.2.1
// DRunOptions
//   struct: how the machine runs: `step_limit` is --step-limit, `no_trace`
// is --no-trace, and `memoize` is --memoize, the rules the program calls
// through the memo, which collects its values (common.hpp's memo_of());
// each is made only for a subcommand it means something to.
struct DRunOptions
{
    struct dj_arg_option* m_step_limit = nullptr;
    struct dj_arg_option* m_no_trace   = nullptr;
    struct dj_arg_option* m_memoize    = nullptr;
};

// 1.3    output_options
//------------------------------------------------------------------------------
// 1.3.1
// DOutputOptions
//   struct: what is printed: `format` is --format, text or json. `-q` is the
// kit's, given anywhere on the command line (common.hpp's quiet()).
struct DOutputOptions
{
    struct dj_arg_option* m_format = nullptr;
};

// 1.4    save_options
//------------------------------------------------------------------------------
// 1.4.1
// DSaveOptions
//   struct: whether runs are saved, and where: `save` is --save, `root` is
// --root, the folder session folders are made in.
struct DSaveOptions
{
    struct dj_arg_option* m_save = nullptr;
    struct dj_arg_option* m_root = nullptr;
};

// 1.5    corpus_options
//------------------------------------------------------------------------------
// 1.5.1
// DCorpusOptions
//   struct: how a corpus is made from a grammar (corpus.hpp's settings):
// `walks` is --walks, `depth` --depth, `length` --length, `repeats`
// --repeats, `misses` --misses and `seed` --seed.
struct DCorpusOptions
{
    struct dj_arg_option* m_walks   = nullptr;
    struct dj_arg_option* m_depth   = nullptr;
    struct dj_arg_option* m_length  = nullptr;
    struct dj_arg_option* m_repeats = nullptr;
    struct dj_arg_option* m_misses  = nullptr;
    struct dj_arg_option* m_seed    = nullptr;
};


//==============================================================================
// 2.  SUBCOMMANDS
//==============================================================================

// 2.1    The records
//------------------------------------------------------------------------------
// 2.1.1
// DCheckCommand
//   struct: `vparse check GRAMMAR`. It takes --step-limit for its run over an
// empty input, which is how a grammar that loops gives itself away;
// `run.no_trace` is not made.
struct DCheckCommand
{
    struct dj_arg_command* m_command = nullptr;
    DSourceOptions        m_source;
    DRunOptions           m_run;
    DOutputOptions        m_output;
};

// 2.1.2
// DCompileCommand
//   struct: `vparse compile GRAMMAR [-o FILE]`; `output_file` is
// -o/--output. It runs nothing over an input, so it has no run options.
struct DCompileCommand
{
    struct dj_arg_command* m_command     = nullptr;
    DSourceOptions        m_source;
    struct dj_arg_option*  m_output_file = nullptr;
};

// 2.1.3
// DMatchCommand
//   struct: `vparse match GRAMMAR INPUT...`; `inputs` is the operand INPUT,
// and `DText` is -t/--text.
struct DMatchCommand
{
    struct dj_arg_command* m_command = nullptr;
    DSourceOptions        m_source;
    struct dj_arg_option*  m_inputs  = nullptr;
    struct dj_arg_option*  m_text    = nullptr;
    DRunOptions           m_run;
    DOutputOptions        m_output;
    DSaveOptions          m_save;
};

// 2.1.4
// DRunCommand
//   struct: `vparse run GRAMMAR [INPUT]`; `inputs` is the operand INPUT,
// which takes one at most - named as match's is, so that the two are read
// alike - `DText` is -t/--text, and `parts` is -p/--part.
struct DRunCommand
{
    struct dj_arg_command* m_command = nullptr;
    DSourceOptions        m_source;
    struct dj_arg_option*  m_inputs  = nullptr;
    struct dj_arg_option*  m_text    = nullptr;
    struct dj_arg_option*  m_parts   = nullptr;
    DRunOptions           m_run;
    DOutputOptions        m_output;
    DSaveOptions          m_save;
};

// 2.1.5
// DReplayCommand
//   struct: `vparse replay FOLDER`; `folder` is the operand FOLDER, and
// `parts` is -p/--part.
struct DReplayCommand
{
    struct dj_arg_command* m_command = nullptr;
    struct dj_arg_option*  m_folder  = nullptr;
    struct dj_arg_option*  m_parts   = nullptr;
    DOutputOptions        m_output;
};

// 2.1.6
// DSavedCommand
//   struct: `vparse saved [--root DIR]`.
struct DSavedCommand
{
    struct dj_arg_command* m_command = nullptr;
    struct dj_arg_option*  m_root    = nullptr;
    DOutputOptions        m_output;
};

// 2.1.7
// DBenchCommand
//   struct: `vparse bench GRAMMAR [INPUT...]`; `inputs` is the operand
// INPUT, `DText` is -t/--text, and `times` is --times, how many runs of each
// input are timed. With no input, or with --walks, the
// grammar's own corpus is run too.
struct DBenchCommand
{
    struct dj_arg_command* m_command = nullptr;
    DSourceOptions        m_source;
    struct dj_arg_option*  m_inputs  = nullptr;
    struct dj_arg_option*  m_text    = nullptr;
    DCorpusOptions        m_corpus;
    DRunOptions           m_run;
    struct dj_arg_option*  m_times   = nullptr;
    DOutputOptions        m_output;
};

// 2.1.8
// DCorpusCommand
//   struct: `vparse corpus GRAMMAR [-o DIR]`; `folder` is -o/--output, the
// folder each input is written to as a file of its own.
struct DCorpusCommand
{
    struct dj_arg_command* m_command = nullptr;
    DSourceOptions        m_source;
    DCorpusOptions        m_corpus;
    struct dj_arg_option*  m_folder  = nullptr;
    DOutputOptions        m_output;
};

// 2.1.9
// DCompareCommand
//   struct: `vparse compare FIRST SECOND [INPUT...]`; `source.grammar` is
// the operand FIRST, the program compared against, and `second` the
// operand SECOND; --frontend and --ebnf read both. `inputs` is the operand
// INPUT, and `DText` is -t/--text; with no input, or with --walks, FIRST's
// own corpus is run too. --memoize is the second program's.
struct DCompareCommand
{
    struct dj_arg_command* m_command = nullptr;
    DSourceOptions        m_source;
    struct dj_arg_option*  m_second  = nullptr;
    struct dj_arg_option*  m_inputs  = nullptr;
    struct dj_arg_option*  m_text    = nullptr;
    DCorpusOptions        m_corpus;
    DRunOptions           m_run;
    DOutputOptions        m_output;
};

// 2.2    The tree
//------------------------------------------------------------------------------
// 2.2.1
// DCommandLine
//   struct: a record for each of the program's subcommands. The records point
// into the kit's program and its parser (cli.cpp), so they live no longer
// than the program, and the whole is never copied.
struct DCommandLine
{
    DCheckCommand   m_check;
    DCompileCommand m_compile;
    DMatchCommand   m_match;
    DRunCommand     m_run;
    DReplayCommand  m_replay;
    DSavedCommand   m_saved;
    DBenchCommand   m_bench;
    DCorpusCommand  m_corpus;
    DCompareCommand m_compare;
};


//==============================================================================
// 3.  HANDLERS
//==============================================================================
//   Each runs its subcommand once the parse that chose it has succeeded, and
// returns the exit status, an exit_status value: REFUSED for a grammar
// refused, and for a file it names that cannot be read or written, the
// failure said through `_context.program` (common.hpp, section 3). None
// throws, but for std::bad_alloc, which the kit's guard says as `out of
// memory`. They are named for their subcommands, in a namespace of their
// own, so that `subcommand::run` is not taken for cli::run, the program.

namespace subcommand
{

// 3.1    subcommand::check
//------------------------------------------------------------------------------
// 3.1.1
// subcommand::check
//   handler: reads GRAMMAR and judges it, as the session does; prints, when
// the grammar was accepted, its rules and the size of its program, and says
// why, as an error, when it was not. PASSED when accepted, NOT_ACCEPTED -
// its answer, no - otherwise.
int check(
    const DCheckCommand& _command,
    const DContext&       _context
);

// 3.2    subcommand::compile
//------------------------------------------------------------------------------
// 3.2.1
// subcommand::compile
//   handler: builds GRAMMAR's program and writes the session's listing of it
// - one instruction a line, after its address - to standard output or to
// the file -o names, whole or not at all. PASSED when built, REFUSED
// otherwise.
int compile(
    const DCompileCommand& _command,
    const DContext&         _context
);

// 3.3    subcommand::match
//------------------------------------------------------------------------------
// 3.3.1
// subcommand::match
//   handler: runs GRAMMAR over each INPUT in turn and prints, for each, how
// it went, and how many matched. PASSED when every input matched, NO_MATCH
// when one did not, REFUSED when the grammar was not read or not built.
int match(
    const DMatchCommand& _command,
    const DContext&       _context
);

// 3.4    subcommand::run
//------------------------------------------------------------------------------
// 3.4.1
// subcommand::run
//   handler: runs GRAMMAR over INPUT, or over nothing, and prints the run's
// headline and the parts --part names. PASSED when the input matched,
// NO_MATCH when it did not, REFUSED when the grammar was not read or not
// built.
int run(
    const DRunCommand& _command,
    const DContext&     _context
);

// 3.5    subcommand::replay
//------------------------------------------------------------------------------
// 3.5.1
// subcommand::replay
//   handler: runs the run saved in FOLDER again, as the window's loading
// does, and prints it as subcommand::run prints a run; the same statuses,
// and REFUSED when FOLDER is not a saved run.
int replay(
    const DReplayCommand& _command,
    const DContext&        _context
);

// 3.6    subcommand::saved
//------------------------------------------------------------------------------
// 3.6.1
// subcommand::saved
//   handler: lists the runs saved under --root, newest first. PASSED, also
// when there are none.
int saved(
    const DSavedCommand& _command,
    const DContext&       _context
);

// 3.7    subcommand::bench
//------------------------------------------------------------------------------
// 3.7.1
// subcommand::bench
//   handler: runs GRAMMAR over each INPUT and over its corpus, counting each
// run and timing it apart, and prints the totals, the inputs and the rules.
// The steps repeat exactly; the time is the fastest of --times runs. PASSED
// when every run was made, matched or not; REFUSED when the grammar was not
// read or not built, or --memoize names a rule it does not have.
int bench(
    const DBenchCommand& _command,
    const DContext&       _context
);

// 3.8    subcommand::corpus
//------------------------------------------------------------------------------
// 3.8.1
// subcommand::corpus
//   handler: makes GRAMMAR's corpus and prints it, or writes each input to a
// file of its own in the folder -o names. PASSED, also for a grammar whose
// start rule no walk can end, which has no corpus; REFUSED when the grammar
// was not read or not built.
int corpus(
    const DCorpusCommand& _command,
    const DContext&        _context
);

// 3.9    subcommand::compare
//------------------------------------------------------------------------------
// 3.9.1
// subcommand::compare
//   handler: runs FIRST's program and SECOND's over the same inputs and
// names each input they say different things of. PASSED when they agree
// over every one, NO_MATCH when they differ, REFUSED when either grammar
// was not read or not built.
int compare(
    const DCompareCommand& _command,
    const DContext&         _context
);

}  // namespace subcommand

}  // namespace cli
}  // namespace vparse

#endif  // floor, for now

#endif  // VPARSE_CLI_COMMANDS_HPP
