/*******************************************************************************
* djinterp [parsegen.vparse]                                             gen.cpp
*
* Definitions for `gen.hpp`.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/parsegen/cpp/vparse/gen.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "djinterp/modules/parsegen/cpp/vparse/gen.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has

// std
#include <cstddef>        // std::size_t
#include <unordered_map>  // std::unordered_map


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

namespace gen
{

namespace
{

// DState
//   struct: the generator's per-run state.  Output program, rule-address
// labels, pending reference fixups, the open-star-loop stack, per-rule
// alternative bookkeeping (open CHOICEs + exit COMMITs), and start bookkeeping.
struct DState
{
    // DFixup
    //   struct: a CALL's address, and the rule it is to reach.
    struct DFixup
    {
        int         m_addr;
        std::string m_name;
    };

    peg::DProgram                        m_out;
    std::unordered_map<std::string, int> m_labels;
    std::vector<DFixup>                  m_fixups;
    std::vector<int>                     m_open;
    std::vector<int>                     m_alt_choice;
    std::vector<int>                     m_alt_exits;
    std::string                          m_start;
    int                                  m_start_call = -1;
    const DGenInstr*                     m_cur = nullptr;
};

// self
//   function: the generator's state behind a machine.
inline
DState& self(
    DMachine& _m
)
{
    return *static_cast<DState*>(_m.m_ext);
}

// emit
//   function: appends one instruction to the program, and gives its address.
inline
int emit(
    DState&            _s,
    const peg::DInstr& _ins
)
{
    const int addr = static_cast<int>(_s.m_out.size());

    _s.m_out.push_back(_ins);

    return addr;
}

// make_instr
//   function: an instruction of opcode _op and its operands.
inline
peg::DInstr make_instr(
    int                _op,
    int                _arg = -1,
    char               _ch  = 0,
    const std::string& _set = std::string()
)
{
    peg::DInstr ins;

    ins.m_op  = _op;
    ins.m_arg = _arg;
    ins.m_ch  = _ch;
    ins.m_set = _set;

    return ins;
}

// op_preamble
//   voperator: CALL(start, placeholder) + the !. end-of-input test + MATCH.
void op_preamble(
    DMachine& _m
)
{
    DState& s = self(_m);
    s.m_start      = s.m_cur->m_text;
    s.m_start_call = emit(s, make_instr(peg::CALL, -1));
    emit(s, make_instr(peg::CHOICE, 5));
    emit(s, make_instr(peg::ANY));
    emit(s, make_instr(peg::COMMIT, 4));
    emit(s, make_instr(peg::FAIL));
    emit(s, make_instr(peg::MATCH));

    return;
}

// op_rule_begin
//   voperator: record the rule start; reset the alternative-exit list.
void op_rule_begin(
    DMachine& _m
)
{
    DState& s = self(_m);
    s.m_labels[s.m_cur->m_text] = static_cast<int>(s.m_out.size());
    s.m_alt_exits.clear();

    return;
}

// op_rule_end
//   voperator: resolve alternative exits to here; emit RETURN.
void op_rule_end(
    DMachine& _m
)
{
    DState& s   = self(_m);
    int     end = static_cast<int>(s.m_out.size());
    for (int a : s.m_alt_exits)
    {
        s.m_out[a].m_arg = end;
    }

    s.m_alt_exits.clear();
    emit(s, make_instr(peg::RETURN));

    return;
}

// op_alt_choice
//   voperator: open an alternative - emit CHOICE(placeholder).
void op_alt_choice(
    DMachine& _m
)
{
    DState& s = self(_m);
    s.m_alt_choice.push_back(emit(s, make_instr(peg::CHOICE, -1)));

    return;
}

// op_alt_commit
//   voperator: close a non-last alternative - COMMIT to the rule exit
// (recorded), and patch the opening CHOICE to the next alternative.
void op_alt_commit(
    DMachine& _m
)
{
    DState& s      = self(_m);
    int     commit = emit(s, make_instr(peg::COMMIT, -1));
    s.m_alt_exits.push_back(commit);
    int choice = s.m_alt_choice.back(); s.m_alt_choice.pop_back();
    s.m_out[choice].m_arg = static_cast<int>(s.m_out.size());

    return;
}

// op_emit_char
//   voperator: match the one character the directive names.
void op_emit_char(
    DMachine& _m
)
{
    DState& s = self(_m);

    emit(s,
         make_instr(peg::CHAR,
                    -1,
                    s.m_cur->m_ch));

    return;
}

// op_emit_set
//   voperator: match any one character of the directive's set.
void op_emit_set(
    DMachine& _m
)
{
    DState& s = self(_m);

    emit(s,
         make_instr(peg::SET,
                    -1,
                    0,
                    s.m_cur->m_text));

    return;
}

// op_emit_ref
//   voperator: call a rule, whose address op_finish fills in.
void op_emit_ref(
    DMachine& _m
)
{
    DState&   s    = self(_m);
    const int addr = emit(s,
                          make_instr(peg::CALL,
                                     -1));

    s.m_fixups.push_back(DState::DFixup{ addr, s.m_cur->m_text });

    return;
}

// op_emit_any
//   voperator: match any one character.
void op_emit_any(
    DMachine& _m
)
{
    emit(self(_m),
         make_instr(peg::ANY));

    return;
}

// op_emit_mark
//   voperator: open a capture in the generated parser.
void op_emit_mark(
    DMachine& _m
)
{
    emit(self(_m),
         make_instr(peg::MARK));

    return;
}

// op_emit_cap
//   voperator: close the capture opened last, under the directive's tag.
void op_emit_cap(
    DMachine& _m
)
{
    DState& s = self(_m);

    emit(s,
         make_instr(peg::CAP,
                    s.m_cur->m_tag));

    return;
}

// op_star_begin
//   voperator: open a zero-or-more loop - emit CHOICE(placeholder).
void op_star_begin(
    DMachine& _m
)
{
    DState& s = self(_m);
    s.m_open.push_back(emit(s, make_instr(peg::CHOICE, -1)));

    return;
}

// op_star_end
//   voperator: close the loop - COMMIT back to its CHOICE, which is patched
// to leave here.
void op_star_end(
    DMachine& _m
)
{
    DState&   s      = self(_m);
    const int choice = s.m_open.back();

    s.m_open.pop_back();
    emit(s,
         make_instr(peg::COMMIT,
                    choice));
    s.m_out[choice].m_arg = static_cast<int>(s.m_out.size());

    return;
}

// op_finish
//   voperator: resolve the start CALL and every rule-reference fixup.
void op_finish(
    DMachine& _m
)
{
    DState& s = self(_m);

    // the start CALL, when the preamble made one
    if (s.m_start_call >= 0)
    {
        s.m_out[s.m_start_call].m_arg = s.m_labels[s.m_start];
    }

    // each rule reference, to its rule's label
    for (const DState::DFixup& f : s.m_fixups)
    {
        s.m_out[f.m_addr].m_arg = s.m_labels[f.m_name];
    }

    _m.m_halted = true;
    _m.m_ok     = true;

    return;
}

}  // anonymous namespace

// make_ops
//   function: build the generator's operator registry.
DOpSet make_ops()
{
    DOpSet ops;
    ops.def(G_PREAMBLE,   "PREAMBLE",   &op_preamble);
    ops.def(G_RULE_BEGIN, "RULE_BEGIN", &op_rule_begin);
    ops.def(G_RULE_END,   "RULE_END",   &op_rule_end);
    ops.def(G_ALT_CHOICE, "ALT_CHOICE", &op_alt_choice);
    ops.def(G_ALT_COMMIT, "ALT_COMMIT", &op_alt_commit);
    ops.def(G_EMIT_CHAR,  "EMIT_CHAR",  &op_emit_char);
    ops.def(G_EMIT_SET,   "EMIT_SET",   &op_emit_set);
    ops.def(G_EMIT_REF,   "EMIT_REF",   &op_emit_ref);
    ops.def(G_EMIT_ANY,   "EMIT_ANY",   &op_emit_any);
    ops.def(G_EMIT_MARK,  "EMIT_MARK",  &op_emit_mark);
    ops.def(G_EMIT_CAP,   "EMIT_CAP",   &op_emit_cap);
    ops.def(G_STAR_BEGIN, "STAR_BEGIN", &op_star_begin);
    ops.def(G_STAR_END,   "STAR_END",   &op_star_end);
    ops.def(G_FINISH,     "FINISH",     &op_finish);

    return ops;
}

// emit_term
//   helper (host): directives for one term - capture brackets outside an
// optional star loop around the recognizer.
static
void emit_term(
    DGenProgram& _p,
    const DTerm& _t
)
{
    // a capture opens outside the star
    if (_t.m_cap != 0)
    {
        DGenInstr m;

        m.m_op = G_EMIT_MARK;
        _p.push_back(m);
    }

    // a star loops around the recognizer
    if (_t.m_star)
    {
        DGenInstr sb;

        sb.m_op = G_STAR_BEGIN;
        _p.push_back(sb);
    }

    DGenInstr e;

    // the recognizer: a character, a set, any one, or a rule
    if (_t.m_kind == T_CHAR)
    {
        e.m_op = G_EMIT_CHAR;
        e.m_ch = _t.m_ch;
    }
    else if (_t.m_kind == T_SET)
    {
        e.m_op   = G_EMIT_SET;
        e.m_text = _t.m_set;
    }
    else if (_t.m_kind == T_ANY)
    {
        e.m_op = G_EMIT_ANY;
    }
    else
    {
        e.m_op   = G_EMIT_REF;
        e.m_text = _t.m_ref;
    }

    _p.push_back(e);

    // the star's loop closes
    if (_t.m_star)
    {
        DGenInstr se;

        se.m_op = G_STAR_END;
        _p.push_back(se);
    }

    // the capture closes outside it
    if (_t.m_cap != 0)
    {
        DGenInstr c;

        c.m_op  = G_EMIT_CAP;
        c.m_tag = _t.m_cap;
        _p.push_back(c);
    }

    return;
}

// plan
//   function: linearise a ruleset into a generation program.
DGenProgram plan(
    const DRuleset& _grammar
)
{
    DGenProgram p;

    // the preamble calls the first rule, the start
    if (!_grammar.m_rules.empty())
    {
        DGenInstr pre;

        pre.m_op   = G_PREAMBLE;
        pre.m_text = _grammar.m_rules.front().m_name;
        p.push_back(pre);
    }

    // each rule, its alternatives in order
    for (const DRule& r : _grammar.m_rules)
    {
        DGenInstr rb;

        rb.m_op   = G_RULE_BEGIN;
        rb.m_text = r.m_name;
        p.push_back(rb);

        // each alternative, all but the last a choice to commit
        for (std::size_t ai = 0; ai < r.m_alts.size(); ++ai)
        {
            const bool last = (ai + 1 == r.m_alts.size());

            // a choice opens before every alternative but the last
            if (!last)
            {
                DGenInstr ac;

                ac.m_op = G_ALT_CHOICE;
                p.push_back(ac);
            }

            // its terms
            for (const DTerm& t : r.m_alts[ai])
            {
                emit_term(p,
                          t);
            }

            // and commits after it
            if (!last)
            {
                DGenInstr acm;

                acm.m_op = G_ALT_COMMIT;
                p.push_back(acm);
            }
        }

        DGenInstr re;

        re.m_op = G_RULE_END;
        p.push_back(re);
    }

    DGenInstr fin;

    fin.m_op = G_FINISH;
    p.push_back(fin);

    return p;
}

// generate
//   function: run the generation program on the machine; return the parser.
peg::DProgram generate(
    const DGenProgram& _plan,
    const DOpSet&      _ops
)
{
    DMachine m; DState st;
    m.m_ext = &st;
    int pc = 0;

    while ((!m.m_halted) && (pc < static_cast<int>(_plan.size())))
    {
        const DGenInstr& d = _plan[pc];
        st.m_cur = &d;
        const DVoperator* h = _ops.find(d.m_op);
        if (!h)
        {
            m.m_halted = true;

            break;
        }

        (*h)(m);
        pc += 1;
    }

    return st.m_out;
}

// compile
//   function: the whole pipeline in one call.
peg::DProgram compile(
    const DRuleset& _grammar
)
{
    DOpSet ops = make_ops();

    return generate(plan(_grammar), ops);
}

}  // namespace gen

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp


#endif  // floor, for now
