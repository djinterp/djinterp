/*******************************************************************************
* djinterp [tools]                                                       run.cpp
*
* Executing a run and describing what it did.
*   Reading notation is done the way notation::parse_grammar does it -
* compile the meta-grammar, run it over the text under notation::read_limit,
* fold the captures - but on a traced machine, so the grammar's own reading
* can be inspected like any other run. A request's step limit is for the run
* over its input, as a match's is. Two hazards are caught before the program
* runs rather than left to the machine: a reference to an undefined rule (the
* generator would resolve it to address 0 and loop until the step limit) and
* an empty program (which the driver would index past its end).
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/vparse/run.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/vparse/run.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // the floor the header has
// std
#include <algorithm>   // std::sort, std::unique, std::reverse, std::min,
                       // std::max, std::upper_bound
#include <chrono>      // std::chrono::steady_clock
#include <cstddef>     // std::ptrdiff_t, std::size_t
#include <cstdio>      // std::snprintf
#include <cstdlib>     // std::atoi
#include <ctime>       // std::time, std::localtime, std::strftime
#include <functional>  // std::function
#include <map>         // std::map
#include <memory>      // std::make_shared
#include <set>         // std::set
#include <sstream>     // std::istringstream
#include <utility>     // std::make_pair, std::pair
// djinterp
#include "djinterp/modules/parsegen/cpp/vparse/ebnf.hpp"      // ebnf::parse,
                                                              // compile
#include "djinterp/modules/parsegen/cpp/vparse/machine.hpp"   // DMachine,
                                                              // DOpSet
#include "djinterp/modules/parsegen/cpp/vparse/notation.hpp"  // meta_grammar,
                                                              // reader,
                                                              // read_limit
#include "djinterp/modules/parsegen/cpp/vparse/session.hpp"   // DSession,
                                                              // DFrontend,
                                                              // DCompileResult
// vparse
#include "../../../../inc/djinterp/tools/vparse/heat.hpp"  // build_heat,
                                                           // heat_listing,
                                                           // heat_summary


namespace vparse
{
namespace workbench
{

namespace
{

namespace pr = ::djinterp::parse;

using DSteady = std::chrono::steady_clock;

// elapsed_ms
//   milliseconds since _from.
double elapsed_ms(
    DSteady::time_point _from
)
{
    return std::chrono::duration<double, std::milli>(DSteady::now() - _from)
        .count();
}

// now_text
//   the local time as "YYYY-MM-DD HH:MM:SS".
std::string now_text()
{
    const std::time_t now = std::time(nullptr);
    char              text[32] = {};

    std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S",
                  std::localtime(&now));

    return text;
}

// ms_text
//   a duration in milliseconds, to two decimals.
std::string ms_text(
    double _ms
)
{
    char text[32] = {};

    std::snprintf(text, sizeof(text), "%.2f ms", _ms);

    return text;
}

// plural
//   "1 step", "2 steps".
std::string plural(
    std::size_t        _count,
    const std::string& _noun
)
{
    return std::to_string(_count) + " " + _noun + ((_count == 1) ? "" : "s");
}

// ---------------------------------------------------------------- rendering

// compress_set
//   a character set written compactly: sorted, with runs of three or more
// consecutive characters as ranges, e.g. "0123456789" -> "0-9".
std::string compress_set(
    const std::string& _set
)
{
    std::string chars = _set;
    std::sort(chars.begin(), chars.end());
    chars.erase(std::unique(chars.begin(), chars.end()), chars.end());

    std::string out;

    for (std::size_t i = 0; i < chars.size(); )
    {
        std::size_t j = i;

        // extend the run while characters stay consecutive
        while ( ((j + 1) < chars.size()) &&
                (chars[j + 1] == static_cast<char>(chars[j] + 1)) )
        {
            ++j;
        }

        const std::string first = escape(std::string(1, chars[i]));

        if ((j - i) >= 2)
        {
            out += first + "-" + escape(std::string(1, chars[j]));
        }
        else
        {
            for (std::size_t k = i; k <= j; ++k)
            {
                out += escape(std::string(1, chars[k]));
            }
        }

        i = j + 1;
    }

    return out;
}

// render_term
//   one ruleset term in notation style: 'c', [0-9], Ref, . - with * for a
// starred term and #N for a capture tag.
std::string render_term(
    const vp::DTerm& _term
)
{
    std::string out;

    switch (_term.m_kind)
    {
        case vp::T_CHAR:
            out = "'" + escape(std::string(1, _term.m_ch)) + "'";
            break;
        case vp::T_SET:
            out = "[" + compress_set(_term.m_set) + "]";
            break;
        case vp::T_REF:
            out = _term.m_ref;
            break;
        default:
            out = ".";
            break;
    }

    if (_term.m_star)
    {
        out += "*";
    }

    if (_term.m_cap != 0)
    {
        out += "#" + std::to_string(_term.m_cap);
    }

    return out;
}

// render_ebnf
//   one EBNF node as an expression; _nested wraps a sequence or choice.
std::string render_ebnf(
    const vp::ebnf::DNodePtr& _node,
    bool                      _nested
)
{
    if (!_node)
    {
        return "?";
    }

    const auto join = [](const vp::ebnf::DNodePtr& _parent,
                         const std::string&        _separator)
    {
        std::string out;

        for (std::size_t i = 0; i < _parent->m_kids.size(); ++i)
        {
            if (i != 0)
            {
                out += _separator;
            }

            out += render_ebnf(_parent->m_kids[i], true);
        }

        return out;
    };

    const auto first = [&_node]()
    {
        return _node->m_kids.empty() ? std::string("?")
                                     : render_ebnf(_node->m_kids[0], true);
    };

    switch (_node->m_kind)
    {
        case vp::ebnf::N_LIT:  return "'" + escape(_node->m_text) + "'";
        case vp::ebnf::N_ANY:  return ".";
        case vp::ebnf::N_SET:  return "[" + compress_set(_node->m_text) + "]";
        case vp::ebnf::N_REF:  return _node->m_text;
        case vp::ebnf::N_OPT:  return first() + "?";
        case vp::ebnf::N_STAR: return first() + "*";
        case vp::ebnf::N_PLUS: return first() + "+";
        case vp::ebnf::N_NOT:  return "!" + first();
        case vp::ebnf::N_SEQ:
        {
            const std::string body = join(_node, " ");

            return ( (_nested) &&
                     (_node->m_kids.size() > 1) ) ? "(" + body + ")"
                                                  : body;
        }
        case vp::ebnf::N_CHOICE:
        {
            const std::string body = join(_node, " | ");

            return ( (_nested) &&
                     (_node->m_kids.size() > 1) ) ? "(" + body + ")"
                                                  : body;
        }
        default:
            return "?";
    }
}

// dump_ebnf
//   the EBNF syntax tree, one node per line, indented by depth.
void dump_ebnf(
    const vp::ebnf::DNodePtr& _node,
    int                       _depth,
    std::vector<std::string>& _out
)
{
    static const char* const kinds[] = { "literal", "any", "set", "ref",
                                         "sequence", "choice", "optional",
                                         "star", "plus", "not" };

    if (!_node)
    {
        return;
    }

    std::string line(static_cast<std::size_t>(_depth) * 2, ' ');
    const int   kind = _node->m_kind;

    line += ( (kind >= 0) &&
              (kind <= vp::ebnf::N_NOT) ) ? kinds[kind] : "node";

    if (!_node->m_text.empty())
    {
        line += "  " + escape(_node->m_text);
    }

    _out.push_back(line);

    for (const vp::ebnf::DNodePtr& kid : _node->m_kids)
    {
        dump_ebnf(kid, _depth + 1, _out);
    }

    return;
}

// ---------------------------------------------------------------- programs

// preamble_end
//   the first address after the end-of-input gate: one past the first MATCH.
std::size_t preamble_end(
    const vp::peg::DProgram& _program
)
{
    std::size_t at = 0;

    while ( (at < _program.size()) &&
            (_program[at].m_op != vp::peg::MATCH) )
    {
        ++at;
    }

    return at + 1;
}

// label_entries
//   the rule name at each rule's first address. Both front ends lay rules out
// after the gate in rule order, each ending in RETURN, which is how
// peg::layout_of reads a program; the labels are used only where every call
// lands on a rule's start and there is a start for every name, and calls'
// targets are named by address otherwise.
std::vector<std::string> label_entries(
    const vp::peg::DProgram&        _program,
    const std::vector<std::string>& _names
)
{
    std::vector<std::string> labels(_program.size());
    const vp::peg::DLayout    where = vp::peg::layout_of(_program);

    // the layout agrees with the rules: a name at each start
    if ( (where.m_regular) &&
         (where.m_starts.size() == _names.size()) )
    {
        // each rule's start, by its name
        for (std::size_t index = 0u; index < where.m_starts.size(); index++)
        {
            labels[static_cast<std::size_t>(where.m_starts[index])] =
                _names[index];
        }

        return labels;
    }

    // each call's target, by its address
    for (const vp::peg::DInstr& ins : _program)
    {
        const bool calls = ( (ins.m_op == vp::peg::CALL) ||
                             (ins.m_op == vp::peg::MEMO) );

        // a call into the program
        if ( (calls)           &&
             (ins.m_arg >= 0)  &&
             (static_cast<std::size_t>(ins.m_arg) < labels.size()) )
        {
            labels[static_cast<std::size_t>(ins.m_arg)] =
                "@" + std::to_string(ins.m_arg);
        }
    }

    return labels;
}

// entry_name
//   the rule name for a CALL target.
std::string entry_name(
    const std::vector<std::string>& _entry,
    int                             _target
)
{
    if ( (_target >= 0)                                       &&
         (static_cast<std::size_t>(_target) < _entry.size())  &&
         (!_entry[static_cast<std::size_t>(_target)].empty()) )
    {
        return _entry[static_cast<std::size_t>(_target)];
    }

    return "@" + std::to_string(_target);
}

// parse_trace_line
//   "ip=3 off=0 calls=1 back=0 marks=0 caps=0 | SET [...]" -> a trace_step.
DTraceStep parse_trace_line(
    const std::string& _line
)
{
    DTraceStep         step;
    std::istringstream fields(_line.substr(0, _line.find(" | ")));
    std::string        field;

    while (fields >> field)
    {
        const std::size_t eq = field.find('=');

        // a field without a value is not one of ours; skip it
        if (eq == std::string::npos)
        {
            continue;
        }

        const std::string key   = field.substr(0, eq);
        const int         value = std::atoi(field.c_str() + eq + 1);

        if      (key == "ip")
        {
            step.m_ip    = value;
        }
        else if (key == "off")
        {
            step.m_off   = value;
        }
        else if (key == "calls")
        {
            step.m_calls = value;
        }
        else if (key == "back")
        {
            step.m_back  = value;
        }
        else if (key == "marks")
        {
            step.m_marks = value;
        }
        else if (key == "caps")
        {
            step.m_caps  = value;
        }
    }

    return step;
}

// expectation
//   what a failing test was looking for.
std::string expectation(
    const vp::peg::DInstr& _ins,
    bool                   _in_gate
)
{
    switch (_ins.m_op)
    {
        case vp::peg::CHAR:
            // a quote reads better in double quotes than as three quotes
            return (_ins.m_ch == '\'')
                       ? std::string("\"'\"")
                       : "'" + escape(std::string(1, _ins.m_ch)) + "'";
        case vp::peg::SET:
        {
            const std::string members = compress_set(_ins.m_set);

            // the one set every grammar has reads better as a word
            return (members == "\\t\\n\\r ") ? std::string("whitespace")
                                             : "[" + members + "]";
        }
        case vp::peg::ANY:  return "any character";
        default:            break;
    }

    return _in_gate ? "the end of the input" : "something else";
}

// DReplayFrame
//   struct: a call a replay has open: the rule's address, where it began,
// how many spans had closed before it, and whether a MEMO entered it.
struct DReplayFrame
{
    int         m_target;
    int         m_start;
    std::size_t m_first;
    bool        m_memo;
};

// DReplay
//   struct: what a replay of a trace keeps: the calls open, the span counts
// each open CHOICE would restore, the spans closed, and the spans each
// MEMO's match closed, by rule and position, for the MEMOs answered later.
struct DReplay
{
    std::vector<DReplayFrame>                         m_frames;
    std::vector<std::size_t>                          m_checkpoints;
    std::vector<DSpan>                                m_closed;
    std::map<std::pair<int, int>, std::vector<DSpan>> m_remembered;
};

// DReplayStep
//   struct: how a replay reads one step: whether a MEMO entered its rule or
// the memo answered it, whether a test failed, whether the step is the
// trace's last, and whether it ran inside the end-of-input gate.
struct DReplayStep
{
    bool m_entered;
    bool m_answered;
    bool m_failed;
    bool m_last;
    bool m_in_gate;
};

// stack_names
//   function: the rules open in a replay, outermost first.
std::vector<std::string> stack_names(
    const DReplay&                  _replay,
    const std::vector<std::string>& _entry
)
{
    std::vector<std::string> names;

    // each open call
    for (const DReplayFrame& f : _replay.m_frames)
    {
        names.push_back(entry_name(_entry, f.m_target));
    }

    return names;
}

// expect
//   function: adds what was wanted at the frontier, once.
void expect(
    DParsePass&        _pass,
    const std::string& _want
)
{
    // a want not heard before
    if (std::find(_pass.m_far.m_expected.begin(),
                  _pass.m_far.m_expected.end(),
                  _want) == _pass.m_far.m_expected.end())
    {
        _pass.m_far.m_expected.push_back(_want);
    }

    return;
}

// read_step
//   function: how a replay reads step `_k`. A MEMO entered its rule when the
// next line is one call deeper; otherwise the memo answered it. A test
// failed when the next line has one backtrack point fewer, or when it is the
// last line of a run that did not match.
DReplayStep read_step(
    const DParsePass&      _pass,
    const vp::peg::DInstr& _ins,
    std::size_t            _k,
    std::size_t            _gate
)
{
    const DTraceStep& step  = _pass.m_trace[_k];
    DReplayStep       out;

    out.m_last     = ((_k + 1) == _pass.m_trace.size());
    out.m_entered  = ( (_ins.m_op == vp::peg::MEMO)  &&
                       (!out.m_last)                 &&
                       (_pass.m_trace[_k + 1].m_calls ==
                        (step.m_calls + 1)) );
    out.m_answered = ( (_ins.m_op == vp::peg::MEMO) &&
                       (!out.m_entered) );

    const bool test = ( (_ins.m_op == vp::peg::CHAR)  ||
                        (_ins.m_op == vp::peg::ANY)   ||
                        (_ins.m_op == vp::peg::SET)   ||
                        (_ins.m_op == vp::peg::FAIL)  ||
                        (out.m_answered) );

    out.m_failed  =
        ( (test) &&
          ( ( (!out.m_last) &&
              (_pass.m_trace[_k + 1].m_back == (step.m_back - 1)) ) ||
            ( (out.m_last) &&
              (!_pass.m_matched) ) ) );
    out.m_in_gate = (static_cast<std::size_t>(step.m_ip) < _gate);

    return out;
}

// note_frontier
//   function: moves the frontier forward to a step past it, and notes what
// was wanted there: a rule's failure at the frontier, and the gate's ANY
// succeeding, which means the end of the input was expected.
void note_frontier(
    DParsePass&                     _pass,
    const DReplay&                  _replay,
    const std::vector<std::string>& _entry,
    const vp::peg::DInstr&          _ins,
    std::size_t                     _k,
    const DReplayStep&              _read
)
{
    const DTraceStep& step      = _pass.m_trace[_k];
    // the gate's ANY consumes a character before its COMMIT and FAIL run,
    // so those two say nothing about where parsing stopped
    const bool        gate_tail = ( (_read.m_in_gate) &&
                                    ( (_ins.m_op == vp::peg::COMMIT) ||
                                      (_ins.m_op == vp::peg::FAIL) ) );

    // the frontier moves only forward
    if ( (!gate_tail) &&
         (step.m_off > _pass.m_far.m_offset) )
    {
        _pass.m_far.m_offset = step.m_off;
        _pass.m_far.m_stack  = stack_names(_replay,
                                           _entry);
        _pass.m_far.m_expected.clear();
    }

    // a rule's failure at the frontier says what it wanted there; the
    // memo's answer says it again, and was heard the first time
    if ( (_read.m_failed)     &&
         (!_read.m_in_gate)   &&
         (!_read.m_answered)  &&
         (step.m_off == _pass.m_far.m_offset) )
    {
        _pass.m_far.m_stack = stack_names(_replay,
                                          _entry);
        _pass.m_far.m_step  = static_cast<int>(_k);
        expect(_pass,
               expectation(_ins, false));
    }

    // the gate's ANY succeeding means input remained where the match
    // ended: the end of the input was expected there
    if ( (_read.m_in_gate)            &&
         (_ins.m_op == vp::peg::ANY)  &&
         (!_read.m_failed)            &&
         (step.m_off == _pass.m_far.m_offset) )
    {
        // the first want here: the stack is the match's, which has ended
        if (_pass.m_far.m_expected.empty())
        {
            _pass.m_far.m_stack.clear();
            _pass.m_far.m_step = static_cast<int>(_k);
        }

        expect(_pass,
               "the end of the input");
    }

    return;
}

// close_call
//   function: a RETURN: the innermost call closed into a span; a MEMO's
// spans, the rule's own last, kept for the MEMOs the memo answers later.
void close_call(
    DReplay&                        _replay,
    const std::vector<std::string>& _entry,
    int                             _off
)
{
    const DReplayFrame done = _replay.m_frames.back();

    _replay.m_frames.pop_back();
    _replay.m_closed.push_back(
        DSpan{ entry_name(_entry, done.m_target),
               done.m_start,
               _off,
               static_cast<int>(_replay.m_frames.size()) });

    // a CALL's spans are never asked for again
    if (done.m_memo)
    {
        const std::vector<DSpan>& closed = _replay.m_closed;

        _replay.m_remembered[std::make_pair(done.m_target,
                                            done.m_start)] =
            std::vector<DSpan>(closed.begin() +
                                   static_cast<std::ptrdiff_t>(
                                       std::min(done.m_first,
                                                closed.size())),
                               closed.end());
    }

    return;
}

// replay_answer
//   function: a MEMO the memo answered with a match: the spans the rule
// closed the first time it matched there, moved to this depth, since the
// rule did not run again to close them; one span for the rule, where none
// were kept.
void replay_answer(
    DReplay&                        _replay,
    const DParsePass&               _pass,
    const std::vector<std::string>& _entry,
    const vp::peg::DInstr&          _ins,
    std::size_t                     _k,
    bool                            _last
)
{
    const DTraceStep& step  = _pass.m_trace[_k];
    const auto        found =
        _replay.m_remembered.find(std::make_pair(_ins.m_arg,
                                                 step.m_off));
    const int         depth = static_cast<int>(_replay.m_frames.size());

    // the first match's spans, moved to this depth
    if ( (found != _replay.m_remembered.end()) &&
         (!found->second.empty()) )
    {
        const int shift = depth - found->second.back().m_depth;

        // each, in the order it closed
        for (DSpan each : found->second)
        {
            each.m_depth += shift;
            _replay.m_closed.push_back(each);
        }

        return;
    }

    _replay.m_closed.push_back(DSpan{ entry_name(_entry,
                                                 _ins.m_arg),
                                      step.m_off,
                                      _last ? step.m_off
                                            : _pass.m_trace[_k + 1].m_off,
                                      depth });

    return;
}

// replay_step
//   function: the analysis's own reading of one instruction - not a
// dispatch: CALL opens a frame and RETURN closes it into a span; CHOICE
// remembers how many spans existed, and COMMIT forgets it; a failed test
// that backtracks discards the spans closed since that CHOICE and the frames
// above the restored depth.
void replay_step(
    DReplay&                        _replay,
    const DParsePass&               _pass,
    const std::vector<std::string>& _entry,
    const vp::peg::DInstr&          _ins,
    std::size_t                     _k,
    const DReplayStep&              _read
)
{
    const DTraceStep& step = _pass.m_trace[_k];

    // a call opens; a return closes; a memo's match replays; a choice
    // remembers; a commit forgets
    if ( (_ins.m_op == vp::peg::CALL) ||
         (_read.m_entered) )
    {
        _replay.m_frames.push_back(DReplayFrame{ _ins.m_arg,
                                                 step.m_off,
                                                 _replay.m_closed.size(),
                                                 _read.m_entered });
    }
    else if ( (_ins.m_op == vp::peg::RETURN) &&
              (!_replay.m_frames.empty()) )
    {
        close_call(_replay,
                   _entry,
                   step.m_off);
    }
    else if ( (_read.m_answered) &&
              (!_read.m_failed) )
    {
        replay_answer(_replay,
                      _pass,
                      _entry,
                      _ins,
                      _k,
                      _read.m_last);
    }
    else if (_ins.m_op == vp::peg::CHOICE)
    {
        _replay.m_checkpoints.push_back(_replay.m_closed.size());
    }
    else if ( (_ins.m_op == vp::peg::COMMIT) &&
              (!_replay.m_checkpoints.empty()) )
    {
        _replay.m_checkpoints.pop_back();
    }

    // a backtrack unwinds spans and frames to the CHOICE it resumes
    if ( (_read.m_failed) &&
         (!_read.m_last) )
    {
        const std::size_t keep = _replay.m_checkpoints.empty()
                                 ? 0
                                 : _replay.m_checkpoints.back();

        // the CHOICE resumed is spent
        if (!_replay.m_checkpoints.empty())
        {
            _replay.m_checkpoints.pop_back();
        }

        _replay.m_closed.resize(std::min(_replay.m_closed.size(),
                                         keep));
        _replay.m_frames.resize(std::min(_replay.m_frames.size(),
                                         static_cast<std::size_t>(
                                             _pass.m_trace[_k + 1].m_calls)));
    }

    return;
}

// emit_matches
//   function: spans closed in post-order become a tree, emitted parents
// first. After a failure these are what had matched, and not been undone,
// when the machine stopped.
void emit_matches(
    DParsePass&               _pass,
    const std::vector<DSpan>& _closed
)
{
    struct node
    {
        std::size_t              m_at;
        std::vector<std::size_t> m_kids;
    };

    std::vector<node>        nodes;
    std::vector<std::size_t> pending;

    // each span, adopting the pending ones deeper than it as its children
    for (std::size_t i = 0; i < _closed.size(); ++i)
    {
        node      here{ i, {} };
        const int depth = _closed[i].m_depth;

        // every pending node deeper than this one is one of its children
        while ( (!pending.empty()) &&
                (_closed[nodes[pending.back()].m_at].m_depth > depth) )
        {
            here.m_kids.push_back(pending.back());
            pending.pop_back();
        }

        std::reverse(here.m_kids.begin(), here.m_kids.end());
        nodes.push_back(here);
        pending.push_back(nodes.size() - 1);
    }

    std::function<void(std::size_t)> walk = [&](std::size_t _node)
    {
        _pass.m_matches.push_back(_closed[nodes[_node].m_at]);

        // each child, in order
        for (std::size_t kid : nodes[_node].m_kids)
        {
            walk(kid);
        }

        return;
    };

    // each root, in order
    for (std::size_t root : pending)
    {
        walk(root);
    }

    return;
}

// analyse
//   replays a trace to recover the rules that matched and, for a failure, the
// frontier. CALL opens a frame and RETURN closes it into a span; CHOICE
// remembers how many spans existed; a failed test that backtracks discards the
// spans closed since that CHOICE and the frames above the restored depth.
// A test failed when the next line has one backtrack point fewer, or when it
// is the last line of a run that did not match.
//   A MEMO is a CALL where the next line is one call deeper. Where it is not,
// the memo answered it: a failure is a failed test like any other, and a
// success is the spans the rule closed the first time it matched there,
// replayed at this depth, since the rule did not run again to close them.
void analyse(
    DParsePass&                     _pass,
    const vp::peg::DProgram&        _program,
    const std::vector<std::string>& _entry
)
{
    DReplay           replay;
    const std::size_t gate = preamble_end(_program);

    // each step of the trace
    for (std::size_t k = 0; k < _pass.m_trace.size(); ++k)
    {
        const DTraceStep& step = _pass.m_trace[k];

        // a step outside the program cannot be interpreted
        if ( (step.m_ip < 0) ||
             (static_cast<std::size_t>(step.m_ip) >= _program.size()) )
        {
            break;
        }

        const vp::peg::DInstr& ins  =
            _program[static_cast<std::size_t>(step.m_ip)];
        const DReplayStep      read = read_step(_pass,
                                                ins,
                                                k,
                                                gate);

        note_frontier(_pass,
                      replay,
                      _entry,
                      ins,
                      k,
                      read);
        replay_step(replay,
                    _pass,
                    _entry,
                    ins,
                    k,
                    read);
    }

    emit_matches(_pass,
                 replay.m_closed);

    return;
}

// run_pass
//   one traced PEG run of _program over _text.
DParsePass run_pass(
    const vp::peg::DProgram&        _program,
    const std::vector<std::string>& _entry,
    const std::string&              _text,
    const DRunRequest&              _request
)
{
    DParsePass pass;

    // an empty program would be indexed past its end by the driver
    if (_program.empty())
    {
        pass.m_error = "the program is empty";

        return pass;
    }

    static const vp::DOpSet ops = vp::peg::make_ops();

    pr::DParseState<char>    state(_text.data(), _text.size(), 0);
    std::vector<std::string> lines;
    vp::DMachine             machine;

    machine.m_step_limit = _request.m_step_limit;

    if (_request.m_trace)
    {
        machine.m_trace = &lines;
    }

    const DSteady::time_point start = DSteady::now();

    vp::peg::DSinks sinks;

    sinks.m_captures = &pass.m_captures;
    sinks.m_counts   = &pass.m_counts;

    pass.m_matched  = vp::peg::run(machine,
                                   state,
                                   _program,
                                   ops,
                                   sinks);
    pass.m_ms       = elapsed_ms(start);
    pass.m_ran      = true;
    pass.m_steps    = machine.m_steps;
    pass.m_error    = machine.m_error;
    pass.m_consumed = pass.m_matched ? state.m_offset : 0;

    pass.m_trace.reserve(lines.size());

    for (const std::string& line : lines)
    {
        pass.m_trace.push_back(parse_trace_line(line));
    }

    analyse(pass, _program, _entry);

    return pass;
}

// frontier_place
//   "line 2, column 7 (character 18)": where a parse got furthest.
std::string frontier_place(
    const DFrontier&   _far,
    const std::string& _text
)
{
    const std::pair<int, int> at = line_col(_text, _far.m_offset);

    return "line " + std::to_string(at.first) + ", column " +
           std::to_string(at.second) + " (character " +
           std::to_string(_far.m_offset) + ")";
}

// frontier_rest
//   ", inside Rule > Alt, expecting ';' or '|'": what was being read there,
// and what would have let it go on; "" when neither is known.
std::string frontier_rest(
    const DFrontier& _far
)
{
    std::string out;

    if (!_far.m_stack.empty())
    {
        out += ", inside ";

        for (std::size_t i = 0; i < _far.m_stack.size(); ++i)
        {
            out += ((i == 0) ? "" : " > ") + _far.m_stack[i];
        }
    }

    if (!_far.m_expected.empty())
    {
        out += ", expecting ";

        for (std::size_t i = 0; i < _far.m_expected.size(); ++i)
        {
            if (i != 0)
            {
                out += ((i + 1) == _far.m_expected.size()) ? " or " : ", ";
            }

            out += _far.m_expected[i];
        }
    }

    return out;
}

// frontier_text
//   "line 2, column 7 (character 18), inside Rule > Alt, expecting ';' or '|'"
std::string frontier_text(
    const DFrontier&   _far,
    const std::string& _text
)
{
    if (_far.m_offset < 0)
    {
        return "before reading anything";
    }

    return frontier_place(_far, _text) + frontier_rest(_far);
}

// ---------------------------------------------------------------- stages

// read_notation
//   the notation front end, traced: meta-grammar program over the text, then
// the capture fold. Undefined references are reported here, before the
// generator can turn them into a CALL to address 0. A reading that stops is
// traced even when the request is not: where it stopped is known only from
// the trace, and the machine is deterministic, so a second reading, traced,
// is the first one watched.
void read_notation(
    DRunRecord& _run
)
{
    static const vp::DRuleset      meta   = vp::notation::meta_grammar();
    static const vp::peg::DProgram reader = vp::gen::compile(meta);

    std::vector<std::string> meta_names;

    for (const vp::DRule& r : meta.m_rules)
    {
        meta_names.push_back(r.m_name);
    }

    // the grammar is read under the reader's own limit, as parse_grammar
    // reads it: the request's limit is for the run over the input
    DRunRequest reading = _run.m_request;

    reading.m_step_limit =
        vp::notation::read_limit(_run.m_request.m_grammar.size());

    _run.m_reader       = reader;
    _run.m_reader_entry = label_entries(reader, meta_names);
    _run.m_reading      = run_pass(reader, _run.m_reader_entry,
                                   _run.m_request.m_grammar, reading);

    // a reading that stopped untraced is read again, traced, to say where
    if ( (!_run.m_reading.m_matched) &&
         (!reading.m_trace) )
    {
        reading.m_trace = true;
        _run.m_reading  = run_pass(reader, _run.m_reader_entry,
                                   _run.m_request.m_grammar, reading);
    }

    if (!_run.m_reading.m_matched)
    {
        _run.m_read_error =
            (_run.m_reading.m_error == "step limit")
                ? "the reader hit the step limit"
                : "the reader stopped at " +
                      frontier_text(_run.m_reading.m_far,
                                    _run.m_request.m_grammar);

        return;
    }

    _run.m_rules = vp::notation::read_ruleset(_run.m_reading.m_captures,
                                              _run.m_request.m_grammar);

    for (const vp::DRule& r : _run.m_rules.m_rules)
    {
        _run.m_rule_names.push_back(r.m_name);
    }

    _run.m_read_ok = true;

    return;
}

// build_notation
//   ruleset -> plan -> program.
void build_notation(
    DRunRecord& _run
)
{
    static const vp::DOpSet gen_ops = vp::gen::make_ops();

    _run.m_plan    = vp::gen::plan(_run.m_rules);
    _run.m_program = vp::gen::generate(_run.m_plan, gen_ops);
    _run.m_built   = true;

    return;
}

// read_ebnf
//   function: the EBNF front end: parse, check references, compile.
void read_ebnf(
    DRunRecord& _run
)
{
    bool        ok = false;
    std::string error;

    const std::pair<vp::ebnf::DRules, std::string> parsed =
        vp::ebnf::parse(_run.m_request.m_grammar, &ok, &error);

    if (!ok)
    {
        _run.m_read_error = error.empty() ? "the EBNF did not parse" : error;

        return;
    }

    for (const auto& r : parsed.first)
    {
        _run.m_rule_names.push_back(r.first);
        _run.m_ebnf_rules.push_back(r.first + " = " +
                                  render_ebnf(r.second, false) + " ;");
        _run.m_ebnf_tree.push_back(r.first);
        dump_ebnf(r.second, 1, _run.m_ebnf_tree);
    }

    _run.m_read_ok = true;

    return;
}

/*
build_ebnf
  The frontend parses the text again: ebnf::rules is not kept between the two
steps, and an EBNF grammar is small enough that keeping it would buy nothing.
*/
void build_ebnf(
    DRunRecord& _run
)
{
    bool        ok = false;
    std::string error;

    const std::pair<vp::ebnf::DRules, std::string> parsed =
        vp::ebnf::parse(_run.m_request.m_grammar, &ok, &error);

    _run.m_program = vp::ebnf::compile(parsed.first,
                                       parsed.second,
                                       &ok,
                                       &error);

    if (!ok)
    {
        _run.m_build_error = error.empty() ? "the EBNF did not compile" : error;
        _run.m_program.clear();

        return;
    }

    _run.m_built = true;

    return;
}

// ---------------------------------------------------------------- listings

/**
 * @brief Says what the memo did, for the summary.
 *
 * @param[in] _run  the run.
 * @return "none" for a run without it; the setting, for a run whose program
 *         was not built; otherwise the rules it answered for, the results it
 *         kept and the calls it answered, and, where "auto" chose the
 *         rules, the steps the run without it took.
 */
std::string memo_text(
    const DRunRecord& _run
)
{
    const std::string&       setting = _run.m_request.m_memoize;
    const vp::peg::DProfile& counts  = _run.m_recognition.m_counts;
    const bool               chosen  = (setting == "auto");

    // no memo was asked for
    if ( (setting.empty()) ||
         (setting == "none") )
    {
        return "none";
    }

    // asked for, and the program never built to use it
    if (!_run.m_built)
    {
        return "asked for " + setting + ", and not used";
    }

    // asked for, and not used: no rule asked for, or none worth it
    if (_run.m_memoized.empty())
    {
        return chosen ? "auto: no rule repeats enough work to pay for it"
                      : "none";
    }

    std::string names;

    // the rules, in program order
    for (const std::string& name : _run.m_memoized)
    {
        names += (names.empty() ? "" : ", ") + name;
    }

    std::string out = (chosen ? "auto: " : "") + names;

    // what it did, where the program ran
    if (_run.m_recognition.m_ran)
    {
        const std::string kept     = plural(counts.m_memo_entries,
                                            "result");
        const std::string answered = plural(counts.m_memo_hits,
                                            "call");

        out += "; " + kept + " kept, " + answered + " answered";
    }

    // what it saved, where a run without it was counted
    if (_run.m_unmemoized_steps >= 0)
    {
        out += "; " + plural(static_cast<std::size_t>(_run.m_unmemoized_steps),
                             "step") +
               " without it";
    }

    return out;
}

/**
 * @brief Says how deep the recognition pass's stacks went, for the summary.
 *
 * @param[in] _pass  the pass.
 * @return the deepest each stack was; "-" for a pass that did not run.
 */
std::string stacks_text(
    const DParsePass& _pass
)
{
    // nothing ran
    if (!_pass.m_ran)
    {
        return "-";
    }

    const std::string calls = plural(_pass.m_counts.m_peak_calls,
                                     "call");
    const std::string back  = plural(_pass.m_counts.m_peak_back,
                                     "backtrack point");
    const std::string marks = plural(_pass.m_counts.m_peak_marks,
                                     "mark");
    const std::string caps  = plural(_pass.m_counts.m_peak_caps,
                                     "capture");

    return "at most " + calls + ", " + back + ", " + marks + ", " + caps;
}

// summary_listing
//   function: the run's figures, a figure a row.
DListing summary_listing(
    const DRunRecord& _run
)
{
    DListing out;
    out.m_columns = { "", "" };

    const DRunRequest& req   = _run.m_request;
    const bool         ebnf  = (req.m_frontend == "ebnf");
    const auto         lines = [](const std::string& _text)
    {
        return static_cast<std::size_t>(
                   std::count(_text.begin(), _text.end(), '\n')) +
               ((_text.empty() || (_text.back() == '\n')) ? 0 : 1);
    };

    std::vector<std::pair<std::string, std::string>> rows;

    rows.push_back({ "result", headline(_run) });
    rows.push_back({ "front end", ebnf ? "EBNF" : "notation" });
    rows.push_back({ "grammar", plural(lines(req.m_grammar), "line") + ", " +
                                plural(req.m_grammar.size(), "character") });
    rows.push_back({ "reading",
                     !_run.m_read_ok
                         ? "failed: " + _run.m_read_error
                         : (ebnf ? std::string("parsed")
                                 : "read in " +
                                       plural(static_cast<std::size_t>(
                                                  _run.m_reading.m_steps),
                                              "step")) });

    std::string names;

    for (std::size_t i = 0; i < _run.m_rule_names.size(); ++i)
    {
        names += ((i == 0) ? "" : ", ") + _run.m_rule_names[i];
    }

    rows.push_back({ "rules", std::to_string(_run.m_rule_names.size()) +
                              (names.empty() ? "" : ": " + names) });
    rows.push_back({ "plan", ebnf ? "none; EBNF compiles directly"
                                  : plural(_run.m_plan.size(), "directive") });
    rows.push_back({ "program",
                     _run.m_built ? plural(_run.m_program.size(), "instruction")
                                  : "not built: " + _run.m_build_error });
    rows.push_back({ "input", plural(lines(req.m_input), "line") + ", " +
                              plural(req.m_input.size(), "character") });

    const DParsePass& rec = _run.m_recognition;

    rows.push_back({ "steps", rec.m_ran ? std::to_string(rec.m_steps) : "-" });
    rows.push_back({ "rules matched",
                     std::to_string(rec.m_matches.size()) });
    rows.push_back({ "captures", std::to_string(rec.m_captures.size()) });
    rows.push_back({ "revisits", _run.m_heat ? heat_summary(*_run.m_heat)
                                             : std::string("-") });
    rows.push_back({ "memo", memo_text(_run) });
    rows.push_back({ "stacks", stacks_text(rec) });
    rows.push_back({ "trace", req.m_trace ? "recorded" : "not recorded" });
    rows.push_back({ "step limit", std::to_string(req.m_step_limit) });
    rows.push_back({ "time", "read " + ms_text(_run.m_read_ms) +
                             ", build " + ms_text(_run.m_build_ms) +
                             ", run " + ms_text(rec.m_ms) });
    rows.push_back({ "origin",
                     req.m_origin.empty() ? "typed in" : req.m_origin });
    rows.push_back({ "when", _run.m_when });

    for (const auto& row : rows)
    {
        out.m_rows.push_back({ row.first, row.second });
        out.m_keys.push_back(row.first + ": " + row.second);
        out.m_marks.push_back(0);
    }

    return out;
}

// text_listing
//   function: a text by its lines, or _empty for a text of none.
DListing text_listing(
    const std::string& _text,
    const std::string& _empty
)
{
    DListing out;
    out.m_columns = { "line", "text" };
    out.m_note    = _empty;

    std::size_t start = 0;
    int         line  = 1;

    while (start < _text.size())
    {
        std::size_t end = _text.find('\n', start);

        if (end == std::string::npos)
        {
            end = _text.size();
        }

        const std::string body = escape(_text.substr(start, end - start));

        out.m_rows.push_back({ std::to_string(line), body });
        out.m_keys.push_back(body);
        out.m_marks.push_back(0);

        start = end + 1;
        ++line;
    }

    return out;
}

/**
 * @brief Finds where each line of a text starts.
 *
 * @param[in] _text  the text.
 * @return the offset of each line's first byte, in order: 0, and one past
 *         every newline.
 */
std::vector<int> line_starts(
    const std::string& _text
)
{
    std::vector<int> out(1u,
                         0);

    // every byte of the text, for its newlines
    for (std::size_t at = 0u; at < _text.size(); ++at)
    {
        // a line starts after every newline
        if (_text[at] == '\n')
        {
            out.push_back(static_cast<int>(at + 1u));
        }
    }

    return out;
}

/**
 * @brief Gives the line and column of an offset, as line_col() counts them,
 *        from its text's line starts.
 *
 * @param[in] _starts  the text's line starts, from line_starts().
 * @param[in] _offset  the offset, in bytes; at most the text's length.
 * @return the 1-based line and column; line 1, column 1 for an offset
 *         before the text.
 *
 * A binary search, where line_col() counts from the text's first byte: the
 * reading's listing places every capture of the grammar, and a long grammar
 * has tens of thousands, so counting from the start each time was quadratic
 * in the grammar.
 */
std::pair<int, int> line_col_at(
    const std::vector<int>& _starts,
    int                     _offset
)
{
    const int  offset = std::max(_offset,
                                 0);
    const auto after  = std::upper_bound(_starts.begin(),
                                         _starts.end(),
                                         offset);
    const int  line   = static_cast<int>(after - _starts.begin());

    return { line,
             (offset - _starts[static_cast<std::size_t>(line - 1)]) + 1 };
}

// reading_listing
//   function: what reading the grammar captured, a capture a row.
DListing reading_listing(
    const DRunRecord& _run
)
{
    DListing out;

    if (_run.m_request.m_frontend == "ebnf")
    {
        out.m_columns = { "syntax tree" };
        out.m_note    = _run.m_read_ok ? "" : "The EBNF did not parse: " +
                                          _run.m_read_error + ".";

        for (const std::string& line : _run.m_ebnf_tree)
        {
            out.m_rows.push_back({ line });
            out.m_keys.push_back(line);
            out.m_marks.push_back((line.find(' ') == 0) ? 0 : 3);
        }

        return out;
    }

    static const char* const tags[] = { "", "NAME", "SETBODY", "REF", "STAR",
                                        "PLUS", "LITCH", "BAR" };

    out.m_columns = { "#", "tag", "at", "text" };
    out.m_note    =
        _run.m_read_ok ? "The grammar is empty."
                       : "Nothing was read: " + _run.m_read_error + ".";

    const std::string&     text   = _run.m_request.m_grammar;
    const std::vector<int> starts = line_starts(text);

    for (std::size_t i = 0; i < _run.m_reading.m_captures.size(); ++i)
    {
        const vp::peg::DCapture& c   = _run.m_reading.m_captures[i];
        const std::string       tag = ( (c.m_tag >= 1) &&
                                        (c.m_tag <= 7) )
                                      ? tags[c.m_tag]
                                      : std::to_string(c.m_tag);
        const std::pair<int, int> at = line_col_at(starts,
                                                   c.m_start);
        const std::string body = escape(text.substr(
            static_cast<std::size_t>(c.m_start),
            static_cast<std::size_t>(c.m_end - c.m_start)));

        out.m_rows.push_back({ std::to_string(i), tag,
                               std::to_string(at.first) + ":" +
                                   std::to_string(at.second),
                               body });
        out.m_keys.push_back(tag + " " + body);
        out.m_marks.push_back((c.m_tag == 1) ? 3 : 0);
    }

    return out;
}

// rules_listing
//   function: the grammar's rules, an alternative a row.
DListing rules_listing(
    const DRunRecord& _run
)
{
    DListing out;
    out.m_columns = { "rule", "definition" };
    out.m_note    = _run.m_read_ok ? "The grammar has no rules."
                                   : "No rules: the grammar was not read.";

    if (_run.m_request.m_frontend == "ebnf")
    {
        for (std::size_t i = 0; i < _run.m_ebnf_rules.size(); ++i)
        {
            const std::string& line = _run.m_ebnf_rules[i];
            const std::size_t  eq   = line.find(" = ");

            out.m_rows.push_back({ line.substr(0, eq), line.substr(eq + 3) });
            out.m_keys.push_back(line);
            out.m_marks.push_back(0);
        }

        return out;
    }

    for (const vp::DRule& r : _run.m_rules.m_rules)
    {
        for (std::size_t a = 0; a < r.m_alts.size(); ++a)
        {
            std::string body;

            for (const vp::DTerm& t : r.m_alts[a])
            {
                body += (body.empty() ? "" : " ") + render_term(t);
            }

            if (a + 1 == r.m_alts.size())
            {
                body += " ;";
            }

            const std::string head = (a == 0) ? r.m_name + " =" : "    |";

            out.m_rows.push_back({ head, body.empty() ? "(empty)" : body });
            out.m_keys.push_back(r.m_name + " " + std::to_string(a) + " " +
                                 body);
            out.m_marks.push_back((a == 0) ? 3 : 0);
        }
    }

    return out;
}

// plan_listing
//   function: the generator's plan, a directive a row.
DListing plan_listing(
    const DRunRecord& _run
)
{
    DListing out;
    out.m_columns = { "#", "directive", "operand" };
    out.m_note    = (_run.m_request.m_frontend == "ebnf")
                      ? "EBNF compiles straight to a program, without a plan."
                      : "No plan: the grammar was not read.";

    static const vp::DOpSet gen_ops = vp::gen::make_ops();

    for (std::size_t i = 0; i < _run.m_plan.size(); ++i)
    {
        const vp::gen::DGenInstr& g = _run.m_plan[i];
        std::string               operand;

        if (!g.m_text.empty())
        {
            operand = escape(g.m_text);
        }
        else if (g.m_ch != 0)
        {
            operand = "'" + escape(std::string(1, g.m_ch)) + "'";
        }

        if (g.m_tag != 0)
        {
            operand += (operand.empty() ? "" : " ") + std::string("#") +
                       std::to_string(g.m_tag);
        }

        const std::string name = gen_ops.name(g.m_op);

        out.m_rows.push_back({ std::to_string(i), name, operand });
        out.m_keys.push_back(name + " " + operand);
        out.m_marks.push_back((g.m_op == vp::gen::G_RULE_BEGIN) ? 3 : 0);
    }

    return out;
}

// program_listing
//   function: a program, an instruction a row, under the rules' names of
// _entry; _empty for a program of none.
DListing program_listing(
    const vp::peg::DProgram&        _program,
    const std::vector<std::string>& _entry,
    const std::string&              _empty
)
{
    DListing out;
    out.m_columns = { "addr", "instruction", "rule" };
    out.m_note    = _empty;

    // the rule each address belongs to, for keys that survive a shift
    std::vector<std::string> owner(_program.size(), "gate");
    std::vector<int>         base(_program.size(), 0);
    std::string              current = "gate";
    int                      start   = 0;

    for (std::size_t i = 0; i < _program.size(); ++i)
    {
        if ( (i < _entry.size()) &&
             (!_entry[i].empty()) )
        {
            current = _entry[i];
            start   = static_cast<int>(i);
        }

        owner[i] = current;
        base[i]  = start;
    }

    const auto where = [&](int _target)
    {
        if ( (_target < 0) ||
             (static_cast<std::size_t>(_target) >= _program.size()) )
        {
            return std::to_string(_target);
        }

        const std::size_t at = static_cast<std::size_t>(_target);

        return owner[at] + "+" + std::to_string(_target - base[at]);
    };

    for (std::size_t i = 0; i < _program.size(); ++i)
    {
        const vp::peg::DInstr& ins   = _program[i];
        const std::string      text  = disassemble(ins);
        const std::string      label = (i < _entry.size()) ? _entry[i] : "";

        // a comparison should see a new alternative, not every address after
        // it: calls are keyed by rule, branches by rule and offset
        std::string key = label + " " + text;

        // a call, by the rule it calls
        if ( (ins.m_op == vp::peg::CALL) ||
             (ins.m_op == vp::peg::MEMO) )
        {
            key = label + " " + text.substr(0,
                                            text.find(' ')) + " " +
                  entry_name(_entry,
                             ins.m_arg);
        }
        else if ( (ins.m_op == vp::peg::CHOICE)  ||
                  (ins.m_op == vp::peg::COMMIT)  ||
                  (ins.m_op == vp::peg::JUMP) )
        {
            key = label + " " + text.substr(0, text.find(' ')) + " " +
                  where(ins.m_arg);
        }

        out.m_rows.push_back({ std::to_string(i), text, label });
        out.m_keys.push_back(key);
        out.m_marks.push_back(label.empty() ? 0 : 3);
    }

    return out;
}

// matches_listing
//   function: where each rule matched in the input, a match a row.
DListing matches_listing(
    const DRunRecord& _run
)
{
    DListing out;
    out.m_columns = { "rule", "at", "text" };

    const DParsePass&  rec  = _run.m_recognition;
    const std::string& text = _run.m_request.m_input;

    // without a trace there is nothing to say about matches either way
    if (!rec.m_ran)
    {
        out.m_note = "The program did not run.";
    }
    else if (!_run.m_request.m_trace)
    {
        out.m_note = "Matches come from the trace, which was not recorded "
                   "for this run.";
    }
    else if (!rec.m_matched)
    {
        out.m_note = "Nothing matched. The parser got as far as " +
                   frontier_text(rec.m_far, text) + ".";

        // what did match is shown, marked as not the whole story
        if (!rec.m_matches.empty())
        {
            out.m_columns = { "matched before the parser stopped", "at",
                              "text" };
        }
    }

    for (const DSpan& s : rec.m_matches)
    {
        const std::string rule =
            std::string(static_cast<std::size_t>(s.m_depth) * 2,
                        ' ') + s.m_rule;
        const std::string body = escape(text.substr(
            static_cast<std::size_t>(s.m_start),
            static_cast<std::size_t>(s.m_end - s.m_start)));

        out.m_rows.push_back({ rule,
                               std::to_string(s.m_start) + "-" +
                                   std::to_string(s.m_end),
                               body });
        out.m_keys.push_back(rule + " " + body);
        out.m_marks.push_back(0);
    }

    for (std::size_t i = 0; i < rec.m_captures.size(); ++i)
    {
        const vp::peg::DCapture& c    = rec.m_captures[i];
        const std::string        body = escape(text.substr(
            static_cast<std::size_t>(c.m_start),
            static_cast<std::size_t>(c.m_end - c.m_start)));

        out.m_rows.push_back({ "capture #" + std::to_string(c.m_tag),
                               std::to_string(c.m_start) + "-" +
                                   std::to_string(c.m_end),
                               body });
        out.m_keys.push_back("capture " + std::to_string(c.m_tag) + " " + body);
        out.m_marks.push_back(1);
    }

    return out;
}

/**
 * @brief Trims the spaces and tabs from both ends of a text.
 *
 * @param[in] _text  the text.
 * @return what lies between them; empty for a text of nothing else.
 */
std::string trimmed(
    const std::string& _text
)
{
    const std::size_t first = _text.find_first_not_of(" \t");

    // nothing but spaces
    if (first == std::string::npos)
    {
        return std::string();
    }

    return _text.substr(first,
                        _text.find_last_not_of(" \t") - first + 1u);
}

/**
 * @brief Lays out what the recognition pass counted, rule by rule.
 *
 * @param[in] _run  the run.
 * @return a row a rule, in program order - its calls, the calls that
 *         repeated one at the same position, the steps those ran, the calls
 *         the memo answered, and its steps, arrivals and revisits - then a
 *         row for the gate and one for the whole run; a rule with a repeat
 *         is marked, since a repeat is work a memo would not do again.
 */
DListing profile_listing(
    const DRunRecord& _run
)
{
    DListing                 out;
    const DParsePass&        rec    = _run.m_recognition;
    const vp::peg::DProfile& counts = rec.m_counts;

    out.m_columns = { "rule", "calls", "repeats", "repeat steps", "memo hits",
                      "steps", "arrivals", "revisits" };
    out.m_note    = "The program did not run, so it counted nothing.";

    // nothing ran to count
    if (!rec.m_ran)
    {
        return out;
    }

    std::size_t calls    = 0u;
    std::size_t repeats  = 0u;
    std::size_t repeated = 0u;
    std::size_t hits     = 0u;
    std::size_t arrivals = 0u;

    const auto add = [&out](const std::vector<std::string>& _row,
                            int                             _mark)
    {
        std::string key;

        // the row's text, cell by cell, for comparing two runs
        for (const std::string& cell : _row)
        {
            key += (key.empty() ? "" : " ") + cell;
        }

        out.m_rows.push_back(_row);
        out.m_keys.push_back(key);
        out.m_marks.push_back(_mark);

        return;
    };

    // a row a rule, in program order
    for (const vp::peg::DProfile::DRuleCounts& each : counts.m_rules)
    {
        calls    += each.m_calls;
        repeats  += each.m_repeats;
        repeated += each.m_repeat_steps;
        hits     += each.m_hits;
        arrivals += each.m_arrivals;

        add({ entry_name(_run.m_entry,
                         each.m_start),
              std::to_string(each.m_calls),
              std::to_string(each.m_repeats),
              std::to_string(each.m_repeat_steps),
              std::to_string(each.m_hits),
              std::to_string(each.m_steps),
              std::to_string(each.m_arrivals),
              std::to_string(each.m_revisits) },
            (each.m_repeats > 0u) ? 2 : 0);
    }

    add({ "gate", "-", "-", "-", "-", std::to_string(counts.m_gate_steps), "-",
          "-" },
        1);
    add({ "all", std::to_string(calls), std::to_string(repeats),
          std::to_string(repeated), std::to_string(hits),
          std::to_string(counts.m_steps), std::to_string(arrivals),
          std::to_string(counts.m_revisits) },
        1);

    return out;
}

/**
 * @brief Makes the program call the rules the request names through the
 *        memo.
 *
 * @param[in,out] _run  the run, its program built and its entries labelled;
 *                      its program memoized and the rules named, or, for a
 *                      name no rule has, not built and the reason said.
 *
 * For "auto", the program runs over the input once without the memo,
 * counted and untraced, under the request's step limit, and the rules its
 * profile says a memo pays for are the ones chosen (peg::worth_memoizing).
 * The machine is deterministic, so the run the request asked for is the
 * same run, with the memo.
 */
void memoize(
    DRunRecord& _run
)
{
    const std::string& setting = _run.m_request.m_memoize;
    std::vector<int>   starts;

    // a counted run without the memo chooses
    if (setting == "auto")
    {
        static const vp::DOpSet ops = vp::peg::make_ops();

        pr::DParseState<char> state(_run.m_request.m_input.data(),
                                    _run.m_request.m_input.size(),
                                    0);
        vp::DMachine           machine;
        vp::peg::DProfile      counts;
        vp::peg::DSinks        sinks;

        machine.m_step_limit = _run.m_request.m_step_limit;
        sinks.m_counts       = &counts;

        (void)vp::peg::run(machine,
                           state,
                           _run.m_program,
                           ops,
                           sinks);

        starts                = vp::peg::worth_memoizing(counts);
        _run.m_unmemoized_steps = machine.m_steps;
    }
    else
    {
        std::string unknown;

        starts = memo_rules(_run,
                            setting,
                            &unknown);

        // a name no rule has is the request's fault, said as one
        if (!unknown.empty())
        {
            _run.m_build_error = "no rule is named " + unknown +
                               ", to be called through the memo";
            _run.m_built       = false;

            return;
        }
    }

    _run.m_program = vp::peg::memoized(_run.m_program,
                                       starts);

    // the rules, by name
    for (const int start : starts)
    {
        _run.m_memoized.push_back(entry_name(_run.m_entry,
                                             start));
    }

    return;
}

/**
 * @brief Builds every listing of a run, whatever happened, so a failed run
 *        is as inspectable as a good one.
 *
 * @param[in,out] _run  the run, whose parts are filled.
 */
void fill_parts(
    DRunRecord& _run
)
{
    _run.m_parts["summary"]  = summary_listing(_run);
    _run.m_parts["grammar"]  = text_listing(_run.m_request.m_grammar,
                                            "The grammar is empty.");
    _run.m_parts["reading"]  = reading_listing(_run);
    _run.m_parts["rules"]    = rules_listing(_run);
    _run.m_parts["plan"]     = plan_listing(_run);
    _run.m_parts["program"]  = program_listing(
        _run.m_program,
        _run.m_entry,
        _run.m_build_error.empty() ? "No program: the grammar was not read."
                                   : "No program: " + _run.m_build_error +
                                         ".");
    _run.m_parts["matches"]  = matches_listing(_run);
    _run.m_parts["heat"]     = _run.m_heat
                                   ? heat_listing(*_run.m_heat, _run)
                                   : heat_listing(build_heat(_run), _run);
    _run.m_parts["profile"]  = profile_listing(_run);

    return;
}

}  // anonymous namespace

/*
execute
  Runs the stages in order, stopping at the first that cannot continue, and
builds every listing whatever happened, so a failed run is as inspectable as
a good one.
*/
DRunRecord execute(
    int                _id,
    const DRunRequest& _request
)
{
    DRunRecord run;
    run.m_id      = _id;
    run.m_when    = now_text();
    run.m_request = _request;

    const bool                ebnf       = (_request.m_frontend == "ebnf");
    const DSteady::time_point read_start = DSteady::now();

    if (ebnf)
    {
        read_ebnf(run);
    }
    else
    {
        read_notation(run);
    }

    run.m_read_ms = elapsed_ms(read_start);

    // the library's session judges a grammar that was read, so the workbench
    // refuses what any client of the library is refused, in the same words
    const vp::DCompileResult verdict =
        run.m_read_ok ? vp::DSession().load(_request.m_grammar,
                                            ebnf ? vp::DFrontend::ebnf
                                                 : vp::DFrontend::metacircular)
                    : vp::DCompileResult();

    if ( (run.m_read_ok) &&
         (!verdict.m_ok) )
    {
        run.m_build_error = verdict.m_error;
    }

    if ( (run.m_read_ok) &&
         (verdict.m_ok) )
    {
        const DSteady::time_point build_start = DSteady::now();

        if (ebnf)
        {
            build_ebnf(run);
        }
        else
        {
            build_notation(run);
        }

        run.m_build_ms = elapsed_ms(build_start);

        // the program shown is to be the session's; a difference in length
        // is a fault, said aloud rather than shown as if it were not there
        if ( (run.m_built) &&
             (run.m_program.size() != verdict.m_instructions) )
        {
            run.m_build_error = "the workbench built " +
                              plural(run.m_program.size(), "instruction") +
                              " where the session built " +
                              std::to_string(verdict.m_instructions);
            run.m_built       = false;
        }
    }

    // the entries labelled, then the memo, which may yet refuse the request
    if (run.m_built)
    {
        run.m_entry = label_entries(run.m_program,
                                    run.m_rule_names);
        memoize(run);
    }

    // a program, memoized or not, to run
    if (run.m_built)
    {
        run.m_recognition = run_pass(run.m_program,
                                     run.m_entry,
                                     _request.m_input,
                                     _request);
    }

    // where the work went: only a traced pass can say
    if (!run.m_recognition.m_trace.empty())
    {
        run.m_heat = std::make_shared<const DHeatSpace>(build_heat(run));
    }

    fill_parts(run);

    return run;
}

/*
memo_rules
  A name is matched to the rules' labels, so in a program the labels do not
fit - its calls named by address - no name names a rule, and "all" alone
reaches them. A name given twice is one rule, and an empty name between two
commas is no name.
*/
std::vector<int> memo_rules(
    const DRunRecord&  _run,
    const std::string& _setting,
    std::string*       _unknown
)
{
    const vp::peg::DLayout where = vp::peg::layout_of(_run.m_program);
    std::vector<int>       out;

    // nothing named, or "auto", which names nothing
    if ( (_setting.empty())    ||
         (_setting == "none")  ||
         (_setting == "auto") )
    {
        return out;
    }

    // every rule
    if (_setting == "all")
    {
        return where.m_starts;
    }

    std::set<int> named;
    std::size_t   from = 0u;

    // each name, between commas
    while (from <= _setting.size())
    {
        const std::size_t comma = std::min(_setting.find(',',
                                                         from),
                                           _setting.size());
        const std::string name  = trimmed(_setting.substr(from,
                                                          comma - from));
        bool              found = false;

        // the rule that has the name
        for (const int start : where.m_starts)
        {
            // named so
            if (entry_name(_run.m_entry,
                           start) == name)
            {
                named.insert(start);
                found = true;
            }
        }

        // a name no rule has
        if ( (!found) &&
             (!name.empty()) )
        {
            // said, where the caller asked to hear it
            if (_unknown != nullptr)
            {
                *_unknown = name;
            }

            return std::vector<int>();
        }

        from = comma + 1u;
    }

    // in program order
    for (const int start : where.m_starts)
    {
        // a rule named
        if (named.count(start) != 0u)
        {
            out.push_back(start);
        }
    }

    return out;
}

/*
frontend_for_file
  The suffix is compared without regard to ASCII case, as Windows names files;
anything not EBNF is the notation, the workbench's own default.
*/
std::string frontend_for_file(
    const std::string& _name
)
{
    const std::string suffix = ".ebnf";

    // too short to end in the suffix
    if (_name.size() < suffix.size())
    {
        return "notation";
    }

    // the name's end, letter by letter, in any case
    for (std::size_t index = 0u; index < suffix.size(); index++)
    {
        const char each  = _name[_name.size() - suffix.size() + index];
        const char lower = ( (each >= 'A') &&
                             (each <= 'Z') )
                               ? static_cast<char>(each - 'A' + 'a')
                               : each;

        // one character off is not the suffix
        if (lower != suffix[index])
        {
            return "notation";
        }
    }

    return "ebnf";
}

/*
headline
  The first failing stage decides the sentence; a run that got to the end is
described by its match or its frontier.
*/
std::string headline(
    const DRunRecord& _run
)
{
    if (!_run.m_read_ok)
    {
        return "The grammar could not be read: " + _run.m_read_error + ".";
    }

    if (!_run.m_built)
    {
        return "The program could not be built: " + _run.m_build_error + ".";
    }

    const DParsePass& rec = _run.m_recognition;

    if (!rec.m_ran)
    {
        return "The program did not run: " + rec.m_error + ".";
    }

    if (rec.m_error == "step limit")
    {
        return "The run stopped at the step limit of " +
               std::to_string(_run.m_request.m_step_limit) +
               " steps. Left recursion loops like this.";
    }

    if (rec.m_matched)
    {
        return "Matched all " + plural(rec.m_consumed, "character") + " in " +
               plural(static_cast<std::size_t>(rec.m_steps), "step") + ".";
    }

    if (!_run.m_request.m_trace)
    {
        return "No match. Record the trace to see how far the parser got.";
    }

    return "No match. The parser got as far as " +
           frontier_text(rec.m_far, _run.m_request.m_input) + ".";
}

/*
part_names
  Display order; also the saved file names.
*/
const std::vector<std::string>& part_names()
{
    static const std::vector<std::string> names = {
        "summary", "grammar", "reading", "reading_trace", "rules", "plan",
        "program", "matches", "heat", "profile", "trace" };

    return names;
}

/*
part_title
  A part's title as shown on its tab.
*/
std::string part_title(
    const std::string& _part
)
{
    if (_part == "summary")       { return "Summary";       }
    if (_part == "grammar")       { return "Grammar";       }
    if (_part == "reading")       { return "Reading";       }
    if (_part == "reading_trace") { return "Reading trace"; }
    if (_part == "rules")         { return "Rules";         }
    if (_part == "plan")          { return "Plan";          }
    if (_part == "program")       { return "Program";       }
    if (_part == "matches")       { return "Matches";       }
    if (_part == "heat")          { return "Heat";          }
    if (_part == "profile")       { return "Profile";       }
    if (_part == "trace")         { return "Trace";         }

    return _part;
}

/*
trace_rows
  A trace part's length without materializing it.
*/
std::size_t trace_rows(
    const DRunRecord&  _run,
    const std::string& _part
)
{
    return (_part == "reading_trace") ? _run.m_reading.m_trace.size()
                                      : _run.m_recognition.m_trace.size();
}

/*
trace_row
  One row, formatted from the compact step and the program it indexes.
*/
std::vector<std::string> trace_row(
    const DRunRecord&  _run,
    const std::string& _part,
    std::size_t        _row
)
{
    const bool               reading = (_part == "reading_trace");
    const DParsePass&        pass    = reading ? _run.m_reading
                                               : _run.m_recognition;
    const vp::peg::DProgram& program = reading ? _run.m_reader
                                               : _run.m_program;
    const std::string&       text    = reading ? _run.m_request.m_grammar
                                               : _run.m_request.m_input;

    if (_row >= pass.m_trace.size())
    {
        return {};
    }

    const DTraceStep& step = pass.m_trace[_row];
    const std::string instruction =
        ( (step.m_ip >= 0) &&
          (static_cast<std::size_t>(step.m_ip) < program.size()) )
            ? disassemble(program[static_cast<std::size_t>(step.m_ip)])
            : "?";
    const std::string next =
        (static_cast<std::size_t>(step.m_off) < text.size())
            ? escape(std::string(1, text[static_cast<std::size_t>(step.m_off)]))
            : "end";

    return { std::to_string(_row), std::to_string(step.m_ip), instruction,
             std::to_string(step.m_off), next, std::to_string(step.m_calls),
             std::to_string(step.m_back), std::to_string(step.m_caps) };
}

/*
part_listing
  The trace parts are the only ones not stored; asking for one here
materializes it (used when saving).
*/
DListing part_listing(
    const DRunRecord&  _run,
    const std::string& _part
)
{
    if ( (_part == "trace") ||
         (_part == "reading_trace") )
    {
        DListing out;
        out.m_columns = { "step", "ip", "instruction", "at", "next", "calls",
                          "back", "caps" };

        const std::size_t count = trace_rows(_run, _part);

        for (std::size_t i = 0; i < count; ++i)
        {
            out.m_rows.push_back(trace_row(_run, _part, i));
            out.m_marks.push_back(0);
        }

        const bool reading = (_part == "reading_trace");

        if (count == 0)
        {
            out.m_note = !_run.m_request.m_trace
                           ? "The trace was not recorded for this run."
                           : ( (reading) &&
                               (_run.m_request.m_frontend == "ebnf") )
                                 ? "EBNF is read by a hand-written parser, "
                                   "not the machine, so there is no trace."
                                 : "The program did not run.";
        }

        return out;
    }

    const auto found = _run.m_parts.find(_part);

    return (found == _run.m_parts.end()) ? DListing{} : found->second;
}

/*
escape
  Control characters and backslashes become visible escapes, so every listing
cell is one line of printable text.
*/
std::string escape(
    const std::string& _text
)
{
    std::string out;
    out.reserve(_text.size());

    for (const char c : _text)
    {
        switch (c)
        {
            case '\n': out += "\\n";  break;
            case '\t': out += "\\t";  break;
            case '\r': out += "\\r";  break;
            case '\0': out += "\\0";  break;
            case '\\': out += "\\\\"; break;
            default:
            {
                const unsigned char u = static_cast<unsigned char>(c);

                if ( (u < 0x20) ||
                     (u == 0x7F) )
                {
                    char hex[8] = {};

                    std::snprintf(hex, sizeof(hex), "\\x%02X", u);
                    out += hex;
                }
                else
                {
                    out += c;
                }

                break;
            }
        }
    }

    return out;
}

/*
disassemble
  fmt is vparse's own disassembly; only SET is rewritten, because its operand
is every member spelled out.
*/
std::string disassemble(
    const vp::peg::DInstr& _instr
)
{
    if (_instr.m_op == vp::peg::SET)
    {
        return "SET [" + compress_set(_instr.m_set) + "]";
    }

    return escape(vp::peg::fmt(_instr));
}

/*
line_col
  Counted in bytes; a column is one past the characters before it on its line.
*/
std::pair<int, int> line_col(
    const std::string& _text,
    int                _offset
)
{
    int       line   = 1;
    int       column = 1;
    const int end    = std::min(_offset, static_cast<int>(_text.size()));

    for (int i = 0; i < end; ++i)
    {
        if (_text[static_cast<std::size_t>(i)] == '\n')
        {
            ++line;
            column = 1;
        }
        else
        {
            ++column;
        }
    }

    return { line, column };
}

/*
refusal_of
  Only the notation reader stops at a place: the EBNF reader says what it
expected and not where, a step limit is nowhere in particular, and a program
that was not built was refused by the whole grammar. The sentence is the
headline's with the place taken out, so that the two say the same.
*/
DRefusal refusal_of(
    const DRunRecord& _run
)
{
    DRefusal out;

    out.m_sentence = headline(_run);

    // a reading of the notation that stopped at a place in the grammar
    if ( (!_run.m_read_ok)                         &&
         (_run.m_request.m_frontend != "ebnf")     &&
         (!_run.m_reading.m_matched)               &&
         (_run.m_reading.m_error != "step limit")  &&
         (_run.m_reading.m_far.m_offset >= 0) )
    {
        const std::pair<int, int> at = line_col(_run.m_request.m_grammar,
                                                _run.m_reading.m_far.m_offset);

        out.m_line     = at.first;
        out.m_column   = at.second;
        out.m_sentence = "The grammar could not be read: the reader stopped" +
                       frontier_rest(_run.m_reading.m_far) + ".";
    }

    return out;
}

}  // namespace workbench
}  // namespace vparse


#endif  // floor, for now
