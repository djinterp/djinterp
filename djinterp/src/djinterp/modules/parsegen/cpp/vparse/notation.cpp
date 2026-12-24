/*******************************************************************************
* djinterp [parsegen.vparse]                                        notation.cpp
*
* Definitions for `notation.hpp`.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/parsegen/cpp/vparse/notation.cpp
* link(s):   TBA
* author(s): vparse                                          created: 2026.06.19
*                                                            revised: 2026.12.22
*******************************************************************************/
// djinterp
#include "djinterp/modules/parsegen/cpp/vparse/notation.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has
#include "djinterp/modules/parsegen/cpp/vparse/gen.hpp"      // gen::compile
#include "djinterp/modules/parsegen/cpp/vparse/machine.hpp"  // DMachine,
                                                             // step limits

// std
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

namespace notation {

namespace {

const std::string WS      = " \t\n\r";
const std::string IDSTART = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                            "abcdefghijklmnopqrstuvwxyz_";
const std::string IDREST  = IDSTART + "0123456789";
const std::string CLASSCH = "0123456789"
                            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                            "abcdefghijklmnopqrstuvwxyz-";

// expand_class
//   expand a notation class body into explicit membership: `0-9` -> the ten
// digits, ranges concatenate, a stray `-` is literal.
std::string expand_class(
    const std::string& _body
)
{
    std::string out;
    std::size_t i = 0;

    // each range or character of the body
    while (i < _body.size())
    {
        // a range, `a-z`, its ends included
        if ( ((i + 2) < _body.size()) &&
             (_body[i + 1] == '-') )
        {
            // each character of the range
            for (char c = _body[i]; c <= _body[i + 2]; ++c)
            {
                out.push_back(c);
            }

            i += 3;
        }
        else
        {
            out.push_back(_body[i]);
            i += 1;
        }
    }

    return out;
}

// READ_STEPS_PER_BYTE
//   constant: the steps the reader is given for each byte of the text it
// reads, on top of a machine's default limit.
const long READ_STEPS_PER_BYTE = 128;

D_STATIC_ASSERT(READ_STEPS_PER_BYTE > 0,
                "read_limit() divides by READ_STEPS_PER_BYTE");

}  // anonymous namespace

// meta_grammar
//   function: the grammar of grammars - the notation's syntax as a ruleset,
// so the generator compiles the parser that reads grammar text.  The captured
// spans (NAME / SETBODY / REF / STAR / PLUS / LITCH / BAR) drive the reader.
DRuleset meta_grammar()
{
    DRuleset g;

    // Grammar := WS* Rule*
    g.m_rules.push_back(DRule{ "Grammar",
        { { cls(WS, true), ref("Rule", true) } } });

    // Rule := Ident{NAME} WS* '=' Alt ('|'{BAR} Alt)* WS* ';' WS*
    g.m_rules.push_back(DRule{ "Rule",
        { { ref("Ident", false, NAME), cls(WS, true), lit('='),
            ref("Alt"), ref("BarAlt", true),
            cls(WS, true), lit(';'), cls(WS, true) } } });

    // BarAlt := WS* '|'{BAR} Alt
    g.m_rules.push_back(DRule{ "BarAlt",
        { { cls(WS, true), lit('|', BAR), ref("Alt") } } });

    // Alt := TermWs*
    g.m_rules.push_back(DRule{ "Alt",
        { { ref("TermWs", true) } } });

    // TermWs := WS* Term
    g.m_rules.push_back(DRule{ "TermWs",
        { { cls(WS, true), ref("Term") } } });

    // Term := StarTerm | PlusTerm | PlainTerm
    g.m_rules.push_back(DRule{ "Term",
        { { ref("StarTerm") }, { ref("PlusTerm") }, { ref("PlainTerm") } } });

    // StarTerm := Atom '*'{STAR}
    g.m_rules.push_back(DRule{ "StarTerm",
        { { ref("Atom"), lit('*', STAR) } } });

    // PlusTerm := Atom '+'{PLUS}
    g.m_rules.push_back(DRule{ "PlusTerm",
        { { ref("Atom"), lit('+', PLUS) } } });

    // PlainTerm := Atom
    g.m_rules.push_back(DRule{ "PlainTerm",
        { { ref("Atom") } } });

    // Atom := SetTerm | LitTerm | RefTerm
    g.m_rules.push_back(DRule{ "Atom",
        { { ref("SetTerm") }, { ref("LitTerm") }, { ref("RefTerm") } } });

    // SetTerm := '[' ClassBody{SETBODY} ']'
    g.m_rules.push_back(DRule{ "SetTerm",
        { { lit('['), ref("ClassBody", false, SETBODY), lit(']') } } });

    // LitTerm := '\'' any{LITCH} '\''
    g.m_rules.push_back(DRule{ "LitTerm",
        { { lit('\''), any_ch(LITCH), lit('\'') } } });

    // RefTerm := Ident{REF}
    g.m_rules.push_back(DRule{ "RefTerm",
        { { ref("Ident", false, REF) } } });

    // Ident := [A-Za-z_] [A-Za-z0-9_]*
    g.m_rules.push_back(DRule{ "Ident",
        { { cls(IDSTART), cls(IDREST, true) } } });

    // ClassBody := [0-9A-Za-z-] [0-9A-Za-z-]*
    g.m_rules.push_back(DRule{ "ClassBody",
        { { cls(CLASSCH), cls(CLASSCH, true) } } });

    return g;
}

// read_ruleset
//   function: fold the ordered capture spans into a target ruleset.  NAME
// starts a rule (and resets to its first alternative); BAR opens a new
// alternative; REF / SETBODY / LITCH append a term; STAR marks the last term;
// PLUS expands `x+` into `x x*`.
DRuleset read_ruleset(
    const std::vector<peg::DCapture>& _caps,
    const std::string&               _text
)
{
    DRuleset out;
    int     curi   = -1;
    int     curalt = 0;

    for (const peg::DCapture& c : _caps)
    {
        const std::string txt = _text.substr(c.m_start, c.m_end - c.m_start);

        if (c.m_tag == NAME)
        {
            DRule r; r.m_name = txt; r.m_alts.push_back({});
            out.m_rules.push_back(r);
            curi   = static_cast<int>(out.m_rules.size()) - 1;
            curalt = 0;
        }
        else if (c.m_tag == BAR)
        {
            out.m_rules[curi].m_alts.push_back({});
            curalt = static_cast<int>(out.m_rules[curi].m_alts.size()) - 1;
        }
        else if (c.m_tag == REF)
        {
            out.m_rules[curi].m_alts[curalt].push_back(ref(txt));
        }
        else if (c.m_tag == SETBODY)
        {
            out.m_rules[curi].m_alts[curalt].push_back(cls(expand_class(txt)));
        }
        else if (c.m_tag == LITCH)
        {
            out.m_rules[curi].m_alts[curalt].push_back(
                lit(txt.empty() ? '\0' : txt[0]));
        }
        else if (c.m_tag == STAR)
        {
            out.m_rules[curi].m_alts[curalt].back().m_star = true;
        }
        else if (c.m_tag == PLUS)
        {
            DTerm dup = out.m_rules[curi].m_alts[curalt].back();
            dup.m_star = true;
            out.m_rules[curi].m_alts[curalt].push_back(dup);
        }
    }

    return out;
}

/*
read_limit
  Reading is linear in the text: the grammar of grammars backtracks over one
term at most, so no byte is read more than a few times over. The most it was
measured to take is 61.5 steps a byte, for alternatives of one reference
(`S=a|a|a...;`), the worst of every unit of up to six characters repeated;
READ_STEPS_PER_BYTE is about twice that. A limit is kept at all so that a
fault in meta_grammar() that made the reader loop still ends in a refusal.
Where a `long` is 32 bits, the budget stops growing at about 16 MB of text.
*/
long read_limit(
    std::size_t _length
)
{
    const long base = DMachine().m_step_limit;
    const long most = (std::numeric_limits<long>::max)();

    // a budget that would not fit in a long is the most a long holds
    if (_length > static_cast<std::size_t>((most - base) /
                                           READ_STEPS_PER_BYTE))
    {
        return most;
    }

    return base + (static_cast<long>(_length) * READ_STEPS_PER_BYTE);
}

/*
parse_grammar
  The whole text -> ruleset front-end: compile the grammar of grammars to a
parser, run it over the text, and fold the captures. The reader runs on a
machine of its own. A machine's default limit is set for a match over a
typed input, and a grammar of a few hundred rules takes the reader more steps
than that, so the reader is given steps in proportion to the text instead
(read_limit).
*/
DRuleset parse_grammar(
    const std::string& _text,
    bool*              _ok
)
{
    const peg::DProgram grammar_parser = gen::compile(meta_grammar());
    const DOpSet       ops            = peg::make_ops();

    DMachine                   reader;
    DParseState<char>         state(_text.data(),
                                    _text.size(),
                                    0);
    std::vector<peg::DCapture> caps;

    reader.m_step_limit = read_limit(_text.size());

    const bool good = peg::run(reader,
                               state,
                               grammar_parser,
                               ops,
                               &caps);

    // a caller that asked is told whether the text was read
    if (_ok != nullptr)
    {
        *_ok = good;
    }

    // a text that is not a grammar defines no rules
    if (!good)
    {
        return DRuleset{};
    }

    return read_ruleset(caps,
                        _text);
}

}  // namespace notation

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp


#endif  // floor, for now
