/*******************************************************************************
* djinterp [parsegen.vparse]                                              lr.cpp
*
*   Definitions for lr.hpp: the LR family's operators and its table-driven
* driver.
*   Consolidated from the standalone prototype. Behaviour on a well-formed table
* is unchanged; what changed is what a malformed one does. The prototype would
* dereference a missing handler, throw from a missing goto, and index past the
* stacks on a reduce deeper than they are. Each of those now halts the run with
* an error, which is how the rest of the system treats an opcode or a state it
* cannot act on.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/parsegen/cpp/vparse/lr.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "djinterp/modules/parsegen/cpp/vparse/lr.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string, std::to_string
#include <utility>  // std::move
#include <vector>   // std::vector


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

namespace lr
{

namespace
{

// DState
//   struct: this family's private run state, reached through machine::ext for
// the duration of one run. The value stack runs one shorter than the state
// stack, since the initial state has no value beneath it.
struct DState
{
    const DTable*     m_tab      = nullptr;
    const DTokens*    m_toks     = nullptr;
    std::vector<int>  m_states;
    std::vector<long> m_values;
    std::size_t       m_pos      = 0;
    int               m_act_kind = 0;
    long              m_act_arg  = 0;
    long              m_value    = 0;
};

// self
//   function: this family's state, as the driver installed it.
DState& self(
    DMachine& _machine
)
{
    return *static_cast<DState*>(_machine.m_ext);
}

// halt_error
//   function: stops the run as failed, recording why.
void halt_error(
    DMachine&   _machine,
    std::string _why
)
{
    _machine.m_ok     = false;
    _machine.m_error  = std::move(_why);
    _machine.m_halted = true;

    return;
}

// op_shift
//   operator: pushes the action's state and the lookahead's value, and
// advances past the lookahead.
void op_shift(
    DMachine& _machine
)
{
    DState& s = self(_machine);

    // shifting the end-of-input token would advance past the input
    if (s.m_pos >= s.m_toks->size())
    {
        halt_error(_machine, "shift past the end of the input");

        return;
    }

    s.m_states.push_back(static_cast<int>(s.m_act_arg));
    s.m_values.push_back((*s.m_toks)[s.m_pos].second);
    s.m_pos++;

    return;
}

// op_reduce
//   operator: pops a production's right-hand side, pushes the value its
// semantic action computes, and follows the goto for its left-hand side.
void op_reduce(
    DMachine& _machine
)
{
    DState& s = self(_machine);

    const std::size_t productions = s.m_tab->m_productions.size();

    // the action must name a production the table has
    if ( (s.m_act_arg < 0) ||
         (static_cast<std::size_t>(s.m_act_arg) >= productions) )
    {
        halt_error(_machine, "reduce by a production the table does not have");

        return;
    }

    const std::pair<int, int> production =
        s.m_tab->m_productions[static_cast<std::size_t>(s.m_act_arg)];
    const std::size_t length = static_cast<std::size_t>(production.second);

    // the stacks must hold the right-hand side, plus the state beneath it
    if ( (length >= s.m_states.size()) ||
         (length > s.m_values.size())  )
    {
        halt_error(_machine, "reduce deeper than the stack");

        return;
    }

    const std::vector<long> popped(s.m_values.end() - static_cast<long>(length),
                                   s.m_values.end());

    s.m_values.resize(s.m_values.size() - length);
    s.m_states.resize(s.m_states.size() - length);

    // a table with no semantic actions is a recognizer; its value is 0
    s.m_values.push_back(s.m_tab->m_semantic
                         ? s.m_tab->m_semantic(static_cast<int>(s.m_act_arg),
                                               popped)
                         : 0L);

    const auto next = s.m_tab->m_gotos.find({ s.m_states.back(),
                                              production.first });

    if (next == s.m_tab->m_gotos.end())
    {
        halt_error(_machine, "no goto for the reduced nonterminal");

        return;
    }

    s.m_states.push_back(next->second);

    return;
}

// op_accept
//   operator: halts the run as successful, with the value on top of the stack.
void op_accept(
    DMachine& _machine
)
{
    DState& s = self(_machine);

    _machine.m_ok     = true;
    s.m_value         = s.m_values.empty() ? 0L : s.m_values.back();
    _machine.m_halted = true;

    return;
}

// op_reject
//   operator: halts the run as failed. The table routes every (state, token)
// pair it has no action for here.
void op_reject(
    DMachine& _machine
)
{
    halt_error(_machine, "parse error");

    return;
}

// describe
//   function: one trace line for an action about to run.
std::string describe(
    const DTable&  _table,
    const DOpSet&  _ops,
    int            _state,
    int            _look,
    const DAction& _action
)
{
    const std::string look = _table.m_token_name
                             ? _table.m_token_name(_look)
                             : std::to_string(_look);

    std::string line = "  state " + std::to_string(_state) +
                       "  look=" + look + "  -> " + _ops.name(_action.m_kind);

    if (_action.m_kind == SHIFT)
    {
        line += " s" + std::to_string(_action.m_arg);
    }
    else if (_action.m_kind == REDUCE)
    {
        const std::string name =
            _table.m_production_name
            ? _table.m_production_name(static_cast<int>(_action.m_arg))
            : std::to_string(_action.m_arg);

        line += " (" + name + ")";
    }

    return line;
}

}  // namespace

/*
make_ops
  Builds this family's operator registry.

Return:
  The registry, with SHIFT, REDUCE, ACCEPT and REJECT defined.
*/
DOpSet make_ops()
{
    DOpSet ops;

    ops.def(SHIFT,  "SHIFT",  &op_shift);
    ops.def(REDUCE, "REDUCE", &op_reduce);
    ops.def(ACCEPT, "ACCEPT", &op_accept);
    ops.def(REJECT, "REJECT", &op_reject);

    return ops;
}

/*
run
  Drives the LR family over a token stream: looks up the action for the current
state and lookahead, and dispatches it through the registry until an operator
halts the run.
NOTE:
  The driver never branches on an opcode. It resolves an action from the table
and hands it to whatever the registry holds, so a registry missing an operator
is reported rather than dereferenced.

Parameter(s):
  _machine: the run state; its step_limit and trace are honoured.
  _table:   the parse table.
  _tokens:  the input, ending with the end-of-input token.
  _ops:     this family's registry, normally from make_ops().
Return:
  Whether the input was accepted, the value it reduced to, the reason for a
failure, and the number of steps taken.
*/
DResult run(
    DMachine&      _machine,
    const DTable&  _table,
    const DTokens& _tokens,
    const DOpSet&  _ops
)
{
    DState s;

    s.m_tab  = &_table;
    s.m_toks = &_tokens;
    s.m_states.assign(1, 0);

    _machine.m_ext    = &s;
    _machine.m_steps  = 0;
    _machine.m_halted = false;
    _machine.m_ok     = false;
    _machine.m_error.clear();

    while (!_machine.m_halted)
    {
        // a runaway table is stopped, not left to spin
        if (_machine.m_steps >= _machine.m_step_limit)
        {
            halt_error(_machine, "step limit");

            break;
        }

        // an input that does not end with the accepted end token runs out here
        if (s.m_pos >= _tokens.size())
        {
            halt_error(_machine, "ran past the end of the input");

            break;
        }

        const int  current = s.m_states.back();
        const int  look    = _tokens[s.m_pos].first;
        const auto found   = _table.m_actions.find({ current, look });

        const DAction act = (found == _table.m_actions.end())
                           ? DAction{ REJECT, 0 }
                           : found->second;

        if (_machine.m_trace)
        {
            _machine.m_trace->push_back(describe(_table,
                                                 _ops,
                                                 current,
                                                 look,
                                                 act));
        }

        s.m_act_kind = act.m_kind;
        s.m_act_arg  = act.m_arg;

        const DVoperator* handler = _ops.find(act.m_kind);

        // an action with no registered operator is a hard error, not a no-op
        if (!handler)
        {
            halt_error(_machine,
                       "no operator registered for action " +
                       std::to_string(act.m_kind));

            break;
        }

        (*handler)(_machine);

        if (_machine.m_halted)
        {
            break;
        }

        _machine.m_steps++;
    }

    _machine.m_ext = nullptr;

    return DResult{ _machine.m_ok,
                    s.m_value,
                    _machine.m_error,
                    _machine.m_steps };
}

}  // namespace lr

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp


#endif  // floor, for now
