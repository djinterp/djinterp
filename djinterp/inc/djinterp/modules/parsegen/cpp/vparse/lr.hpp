/*******************************************************************************
* djinterp [parsegen.vparse]                                              lr.hpp
*
*   The LR (shift/reduce) operator family: its opcodes, its table format, and
* its table-driven driver. It knows nothing about any particular grammar -
* token kinds and nonterminals are plain ints supplied by the table and by
* whatever lexes the input.
*   It is the second recognizer family under the same machine, which is what
* the operator-agnostic substrate exists for. A left-recursive grammar such as
* E -> E + T | T, which the PEG family cannot run, runs here unchanged.
*   WHAT IS NOT HERE: table construction. A table is supplied, not built from a
* grammar; generating one (LR(0), SLR, LALR) is the `gen`-targets-`lr::table`
* item on the roadmap.
*   Consolidated from the standalone prototype's lr module.
*
* HOW TO USE
* ----------
*   Give the driver an LR table and a stream of token kinds; it shifts and
* reduces, and hands back the result.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parsegen/cpp/vparse/lr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_PARSEGEN_VPARSE_LR_HPP
#define DJINTERP_PARSEGEN_VPARSE_LR_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <functional>  // std::function
#include <map>         // std::map
#include <string>      // std::string
#include <utility>     // std::pair
#include <vector>      // std::vector
// djinterp
#include "./machine.hpp"  // DMachine, DOpSet, NS_VPARSE


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

namespace lr
{

// opcodes
//   enum: this family's private opcode space, numbered from zero like every
// other family's - they never collide, because each family owns its op_set.
// REJECT is what a state with no action for its lookahead runs; it is not
// ERROR, which <windows.h> defines as a macro.
enum
{
    SHIFT = 0,
    REDUCE,
    ACCEPT,
    REJECT
};

// DAction
//   struct: what the table says to do in a state on a lookahead token. `arg` is
// the next state for SHIFT, or the production index for REDUCE.
struct DAction
{
    int  m_kind;
    long m_arg;
};

// DTable
//   struct: an LR parse table. GOTO has no opcode of its own: the driver folds
// it into REDUCE, which pops the right-hand side and then follows `gotos`.
// `semantic` computes a reduction's value; the two name functions exist only
// for traces, and both are optional.
struct DTable
{
    std::map<std::pair<int, int>, DAction>              m_actions;
    std::map<std::pair<int, int>, int>                 m_gotos;
    std::vector<std::pair<int, int>>                   m_productions;
    std::function<long(int, const std::vector<long>&)> m_semantic;
    std::function<std::string(int)>                    m_token_name;
    std::function<std::string(int)>                    m_production_name;
};

// DTokens
//   type: the input as (kind, value) pairs. Must end with the end-of-input
// token the table accepts on.
using DTokens = std::vector<std::pair<int, long>>;

// DResult
//   struct: the outcome of one run.
struct DResult
{
    bool        m_ok;
    long        m_value;
    std::string m_error;
    long        m_steps;
};

DOpSet make_ops();

DResult run(
    DMachine&      _machine,
    const DTable&  _table,
    const DTokens& _tokens,
    const DOpSet& _ops
);

}  // namespace lr

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSEGEN_VPARSE_LR_HPP
