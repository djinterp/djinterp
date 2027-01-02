/*******************************************************************************
* djinterp [parsegen.vparse]                                            ebnf.cpp
*
*   Definitions for ebnf.hpp: the tokenizer, the recursive-descent parser, and
* the compiler from syntax tree to PEG program.
*   Consolidated from the standalone prototype. The parser still reports errors
* by throwing internally - it is the natural shape for recursive descent - but
* both public functions catch at the boundary and report through `_ok`, so no
* exception escapes. Two latent faults were fixed on the way: a class range
* ending at the top of `char` looped forever, and a duplicated rule name was
* silently overwritten instead of reported.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/parsegen/cpp/vparse/ebnf.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "djinterp/modules/parsegen/cpp/vparse/ebnf.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has
// std
#include <cctype>     // std::isalpha, std::isalnum
#include <cstddef>    // std::size_t
#include <exception>  // std::exception
#include <map>        // std::map
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
#include <utility>    // std::move, std::pair
#include <vector>     // std::vector


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

namespace ebnf
{

namespace
{

// make
//   function: builds one syntax-tree node.
DNodePtr
make(
    int                   _kind,
    std::string           _text = {},
    std::vector<DNodePtr> _kids = {}
)
{
    DNodePtr built = std::make_shared<DNode>();

    built->m_kind = _kind;
    built->m_text = std::move(_text);
    built->m_kids = std::move(_kids);

    return built;
}

// lit
//   function: builds a literal: the text, matched as it is.
DNodePtr
lit(
    std::string _s
)
{
    return make(N_LIT,
                std::move(_s));
}

// any
//   function: builds any one character.
DNodePtr
any()
{
    return make(N_ANY);
}

// set
//   function: builds a character set: the text between its brackets.
DNodePtr
set(
    std::string _s
)
{
    return make(N_SET,
                std::move(_s));
}

// ref
//   function: builds a reference to the rule the text names.
DNodePtr
ref(
    std::string _s
)
{
    return make(N_REF,
                std::move(_s));
}

// seq
//   function: builds a sequence of the nodes, in order.
DNodePtr
seq(
    std::vector<DNodePtr> _k
)
{
    return make(N_SEQ,
                {},
                std::move(_k));
}

// choice
//   function: builds an ordered choice among the nodes.
DNodePtr
choice(
    std::vector<DNodePtr> _k
)
{
    return make(N_CHOICE,
                {},
                std::move(_k));
}

// opt
//   function: builds the node, optional.
DNodePtr
opt(
    DNodePtr _n
)
{
    return make(N_OPT,
                {},
                { std::move(_n) });
}

// star
//   function: builds the node, zero or more times.
DNodePtr
star(
    DNodePtr _n
)
{
    return make(N_STAR,
                {},
                { std::move(_n) });
}

// plus
//   function: builds the node, one or more times.
DNodePtr
plus(
    DNodePtr _n
)
{
    return make(N_PLUS,
                {},
                { std::move(_n) });
}

// negate
//   function: builds a negative lookahead: matches where the node does not.
DNodePtr
negate(
    DNodePtr _n
)
{
    return make(N_NOT,
                {},
                { std::move(_n) });
}

//------------------------------------------------------------------------------
// compiler: syntax tree -> PEG program
//------------------------------------------------------------------------------
// DItem
//   struct: one instruction or label in the pre-assembly stream. Branch targets
// are symbolic labels until assemble() resolves them to addresses.
struct DItem
{
    int         m_op;
    bool        m_is_label;
    int         m_label;
    char        m_ch;
    std::string m_members;

    // DItem
    //   constructor: every field named, as each emission site gives them.
    // (Default member initializers would make item a non-aggregate at C++11,
    // where brace-initializing it needs this constructor.)
    DItem(
        int         _op,
        bool        _is_label,
        int         _label,
        char        _ch,
        std::string _members
    )
        : m_op(_op),
          m_is_label(_is_label),
          m_label(_label),
          m_ch(_ch),
          m_members(std::move(_members))
    {}
};

// DLabels
//   struct: a label counter.
struct DLabels
{
    int m_n = 0;

    // next
    //   method: a label not yet given.
    int next()
    {
        return ++m_n;
    }
};

// emit_instr
//   function: appends one instruction, its target a label or -1.
void emit_instr(
    std::vector<DItem>& _out,
    int                 _op,
    int                 _label,
    char                _ch
)
{
    _out.push_back(DItem{ _op, false, _label, _ch, {} });

    return;
}

// emit_label
//   function: appends the place a label names, resolved by assemble.
void emit_label(
    std::vector<DItem>& _out,
    int                 _id
)
{
    _out.push_back(DItem{ peg::MATCH, true, _id, 0, {} });

    return;
}

// emit
//   function: appends the instructions for one subtree. The choice encodings
// are the standard PEG ones - CHOICE/COMMIT cascades, with `!p` as CHOICE past
// p, then a COMMIT into an unconditional FAIL.
void emit(
    const DNodePtr&                   _n,
    std::vector<DItem>&                _out,
    DLabels&                           _lab,
    const std::map<std::string, int>& _rule
);

// emit_choice
//   function: appends an ordered choice as a cascade: each alternative but
// the last tried under a CHOICE, committed to the end on a match.
void emit_choice(
    const DNodePtr&                   _n,
    std::vector<DItem>&                _out,
    DLabels&                           _lab,
    const std::map<std::string, int>& _rule
)
{
    const int end = _lab.next();

    // each alternative but the last, abandoned for the next on a failure
    for (std::size_t i = 0; (i + 1) < _n->m_kids.size(); ++i)
    {
        const int after = _lab.next();

        emit_instr(_out,
                   peg::CHOICE,
                   after,
                   0);
        emit(_n->m_kids[i],
             _out,
             _lab,
             _rule);
        emit_instr(_out,
                   peg::COMMIT,
                   end,
                   0);
        emit_label(_out,
                   after);
    }

    emit(_n->m_kids.back(),
         _out,
         _lab,
         _rule);
    emit_label(_out,
               end);

    return;
}

// emit_option
//   function: appends an optional subtree: a CHOICE past it, committed past
// it on a match.
void emit_option(
    const DNodePtr&                   _kid,
    std::vector<DItem>&                _out,
    DLabels&                           _lab,
    const std::map<std::string, int>& _rule
)
{
    const int after = _lab.next();

    emit_instr(_out,
               peg::CHOICE,
               after,
               0);
    emit(_kid,
         _out,
         _lab,
         _rule);
    emit_instr(_out,
               peg::COMMIT,
               after,
               0);
    emit_label(_out,
               after);

    return;
}

// emit_loop
//   function: appends zero or more of a subtree: a CHOICE around it, and a
// COMMIT back to the top after each match.
void emit_loop(
    const DNodePtr&                   _kid,
    std::vector<DItem>&                _out,
    DLabels&                           _lab,
    const std::map<std::string, int>& _rule
)
{
    const int top = _lab.next();
    const int end = _lab.next();

    emit_label(_out,
               top);
    emit_instr(_out,
               peg::CHOICE,
               end,
               0);
    emit(_kid,
         _out,
         _lab,
         _rule);
    emit_instr(_out,
               peg::COMMIT,
               top,
               0);
    emit_label(_out,
               end);

    return;
}

// emit_not
//   function: appends a negative lookahead: a CHOICE past the subtree, and a
// COMMIT into an unconditional FAIL when it matches.
void emit_not(
    const DNodePtr&                   _kid,
    std::vector<DItem>&                _out,
    DLabels&                           _lab,
    const std::map<std::string, int>& _rule
)
{
    const int matched = _lab.next();
    const int fail    = _lab.next();

    emit_instr(_out,
               peg::CHOICE,
               matched,
               0);
    emit(_kid,
         _out,
         _lab,
         _rule);
    emit_instr(_out,
               peg::COMMIT,
               fail,
               0);
    emit_label(_out,
               fail);
    emit_instr(_out,
               peg::FAIL,
               -1,
               0);
    emit_label(_out,
               matched);

    return;
}

// emit
//   function: appends the instructions that match _n, its alternatives and
// loops by labels of _lab's, and its references by _rule's.
void emit(
    const DNodePtr&                   _n,
    std::vector<DItem>&               _out,
    DLabels&                          _lab,
    const std::map<std::string, int>& _rule
)
{
    switch (_n->m_kind)
    {
        case N_LIT:
            // each character of the literal in turn
            for (const char c : _n->m_text)
            {
                emit_instr(_out,
                           peg::CHAR,
                           -1,
                           c);
            }
            break;

        case N_ANY:
            emit_instr(_out,
                       peg::ANY,
                       -1,
                       0);
            break;

        case N_SET:
            _out.push_back(DItem{ peg::SET, false, -1, 0, _n->m_text });
            break;

        case N_REF:
        {
            const auto found = _rule.find(_n->m_text);

            // a reference to a rule the grammar does not define
            if (found == _rule.end())
            {
                throw std::runtime_error("rule not defined: " + _n->m_text);
            }

            emit_instr(_out,
                       peg::CALL,
                       found->second,
                       0);
            break;
        }

        case N_SEQ:
            // each part in order
            for (const DNodePtr& kid : _n->m_kids)
            {
                emit(kid,
                     _out,
                     _lab,
                     _rule);
            }
            break;

        case N_CHOICE:
            emit_choice(_n,
                        _out,
                        _lab,
                        _rule);
            break;

        case N_OPT:
            emit_option(_n->m_kids[0],
                        _out,
                        _lab,
                        _rule);
            break;

        case N_STAR:
            emit_loop(_n->m_kids[0],
                      _out,
                      _lab,
                      _rule);
            break;

        case N_PLUS:
            // one, then the loop of zero or more
            emit(_n->m_kids[0],
                 _out,
                 _lab,
                 _rule);
            emit_loop(_n->m_kids[0],
                      _out,
                      _lab,
                      _rule);
            break;

        case N_NOT:
            emit_not(_n->m_kids[0],
                     _out,
                     _lab,
                     _rule);
            break;

        default:
            throw std::runtime_error("unknown syntax-tree node");
    }

    return;
}

// assemble
//   function: resolves labels to addresses and produces the program.
peg::DProgram assemble(
    const std::vector<DItem>& _items
)
{
    std::map<int, int> label_at;
    int                address = 0;

    for (const DItem& it : _items)
    {
        if (it.m_is_label)
        {
            label_at[it.m_label] = address;
        }
        else
        {
            ++address;
        }
    }

    peg::DProgram prog;

    for (const DItem& it : _items)
    {
        if (it.m_is_label)
        {
            continue;
        }

        peg::DInstr ins{};

        ins.m_op = it.m_op;

        const bool branches = ( (it.m_op == peg::CHOICE)  ||
                                (it.m_op == peg::JUMP)    ||
                                (it.m_op == peg::CALL)    ||
                                (it.m_op == peg::COMMIT) );

        if (branches)
        {
            ins.m_arg = label_at.at(it.m_label);
        }
        else if (it.m_op == peg::CHAR)
        {
            ins.m_ch = it.m_ch;
        }
        else if (it.m_op == peg::SET)
        {
            ins.m_set = it.m_members;
        }

        prog.push_back(ins);
    }

    return prog;
}

//------------------------------------------------------------------------------
// tokenizer and recursive-descent parser
//------------------------------------------------------------------------------
// token kinds
enum class DTk
{
    id,
    str,
    set,
    pun,
    end
};

// DToken
//   struct: one lexical token.
struct DToken
{
    DTk          m_kind;
    std::string m_text;
};

/**
 * @brief Gives the character that starts at a byte of a text, as a message
 *        shows it.
 *
 * @param[in] _src  the text.
 * @param[in] _at   where the character starts; must be inside `_src`.
 * @return the whole UTF-8 sequence that starts there; `\xHH` for a byte that
 *         starts none, or that is a control character.
 *
 * A message built from the one byte at `_at` printed a third of an em dash,
 * which a terminal shows as a replacement character. The sequence's length is
 * read from its first byte, and every byte after it must continue it.
 */
std::string character_at(
    const std::string& _src,
    std::size_t        _at
)
{
    const unsigned char lead   = static_cast<unsigned char>(_src[_at]);
    const std::size_t   length = (lead < 0x80u)           ? 1u
                               : ((lead & 0xE0u) == 0xC0u) ? 2u
                               : ((lead & 0xF0u) == 0xE0u) ? 3u
                               : ((lead & 0xF8u) == 0xF0u) ? 4u
                                                           : 0u;
    bool                whole  = ( (length != 0u) &&
                                   ((_at + length) <= _src.size()) );

    // every byte after the first continues the sequence
    for (std::size_t index = 1u; ( (whole) && (index < length) ); index++)
    {
        whole = ((static_cast<unsigned char>(_src[_at + index]) & 0xC0u) ==
                 0x80u);
    }

    // a printable character, as itself
    if ( (whole) &&
         ( (lead >= 0x80u) ||
           ( (lead >= 0x20u) &&
             (lead != 0x7Fu) ) ) )
    {
        return _src.substr(_at,
                           length);
    }

    const char* const HEX_DIGITS = "0123456789ABCDEF";

    return std::string("\\x") + HEX_DIGITS[(lead >> 4u) & 0x0Fu] +
           HEX_DIGITS[lead & 0x0Fu];
}

// read_string
//   function: reads a string literal whose opening quote is at `*_at`,
// moving `*_at` past its closing quote; a backslash takes the next character
// as it is.
std::string read_string(
    const std::string& _src,
    std::size_t*       _at
)
{
    const std::size_t n     = _src.size();
    const char        quote = _src[*_at];
    std::string       body;
    std::size_t       i     = *_at + 1;

    // to the closing quote
    while ( (i < n) &&
            (_src[i] != quote) )
    {
        // an escaped character, as it is
        if ( (_src[i] == '\\') &&
             ((i + 1) < n) )
        {
            body += _src[i + 1];
            i    += 2;
        }
        else
        {
            body += _src[i];
            i++;
        }
    }

    // the text ended inside the literal
    if (i >= n)
    {
        throw std::runtime_error("unterminated string literal");
    }

    *_at = i + 1;

    return body;
}

// read_class
//   function: reads a character class whose `[` is at `*_at`, moving `*_at`
// past its `]`; a range is expanded to its members, so the class becomes the
// explicit membership string a SET instruction carries.
std::string read_class(
    const std::string& _src,
    std::size_t*       _at
)
{
    const std::size_t n = _src.size();
    std::string       members;
    std::size_t       i = *_at + 1;

    // to the closing bracket
    while ( (i < n) &&
            (_src[i] != ']') )
    {
        // a range, `a-z`, its ends included
        if ( ((i + 2) < n)         &&
             (_src[i + 1] == '-')  &&
             (_src[i + 2] != ']') )
        {
            // an int counter: a range ending at the top of char must
            // terminate, which a char counter cannot guarantee
            const int low  = static_cast<unsigned char>(_src[i]);
            const int high = static_cast<unsigned char>(_src[i + 2]);

            // each member of the range
            for (int x = low; x <= high; ++x)
            {
                members += static_cast<char>(x);
            }

            i += 3;
        }
        else
        {
            members += _src[i];
            i++;
        }
    }

    // the text ended inside the class
    if (i >= n)
    {
        throw std::runtime_error("unterminated character class");
    }

    *_at = i + 1;

    return members;
}

// tokenize
//   function: splits grammar text into tokens. Class ranges are expanded here
// to an explicit membership string, which is the form a SET instruction
// carries.
std::vector<DToken> tokenize(
    const std::string& _src
)
{
    std::vector<DToken> out;
    std::size_t        i = 0;
    const std::size_t  n = _src.size();

    auto id_start = [](char _c)
    {
        return (std::isalpha(static_cast<unsigned char>(_c)) || (_c == '_'));
    };
    auto id_cont = [](char _c)
    {
        return (std::isalnum(static_cast<unsigned char>(_c)) || (_c == '_'));
    };

    // each token, after the space and comments before it
    while (i < n)
    {
        const char c = _src[i];

        // white space, a comment, a literal, a class, a name or a mark
        if ( (c == ' ')   ||
             (c == '\t')  ||
             (c == '\r')  ||
             (c == '\n') )
        {
            i++;
        }
        else if (c == '#')
        {
            // a comment runs to the end of the line
            while ( (i < n) &&
                    (_src[i] != '\n') )
            {
                i++;
            }
        }
        else if ( (c == '"') ||
                  (c == '\'') )
        {
            out.push_back(DToken{ DTk::str, read_string(_src, &i) });
        }
        else if (c == '[')
        {
            out.push_back(DToken{ DTk::set, read_class(_src, &i) });
        }
        else if (id_start(c))
        {
            const std::size_t j = i;

            // the rest of the name
            while ( (i < n) &&
                    (id_cont(_src[i])) )
            {
                i++;
            }

            out.push_back(DToken{ DTk::id, _src.substr(j, i - j) });
        }
        else if (std::string("=|()?*+;.").find(c) != std::string::npos)
        {
            out.push_back(DToken{ DTk::pun, std::string(1, c) });
            i++;
        }
        else
        {
            throw std::runtime_error("unexpected character: " +
                                     character_at(_src,
                                                  i));
        }
    }

    out.push_back(DToken{ DTk::end, "" });

    return out;
}

// DParser
//   struct: the recursive-descent parser over a token stream.
//     grammar := rule*
//     rule    := ID '=' expr ';'
//     expr    := seq ('|' seq)*
//     seq     := postfix*
//     postfix := primary ('?' | '*' | '+')*
//     primary := STR | SET | '.' | ID | '(' expr ')'
struct DParser
{
    std::vector<DToken> m_t;
    std::size_t        m_i;

    // DParser
    //   constructor: a parser at the start of _tokens.
    explicit DParser(
        std::vector<DToken> _tokens
    )
        : m_t(std::move(_tokens)),
          m_i(0)
    {}

    // peek
    //   method: the token at the cursor.
    const DToken& peek() const
    {
        return m_t[m_i];
    }

    // next
    //   method: takes the token at the cursor.
    DToken next()
    {
        return m_t[m_i++];
    }

    // is_pun
    //   method: whether the token at the cursor is the punctuation _p.
    bool is_pun(
        const char* _p
    ) const
    {
        return ( (peek().m_kind == DTk::pun) && (peek().m_text == _p) );
    }

    // expect_pun
    //   method: takes the punctuation _p, or throws.
    void expect_pun(
        const char* _p
    )
    {
        // anything else is an error
        if (!is_pun(_p))
        {
            throw std::runtime_error(std::string("expected '") + _p + "'");
        }

        next();

        return;
    }

    // grammar
    //   method: every rule, and the name of the first.
    std::pair<DRules, std::string> grammar()
    {
        DRules      parsed;
        std::string start;

        // a rule at a time, to the end
        while (peek().m_kind != DTk::end)
        {
            std::pair<std::string, DNodePtr> r = rule();

            // the first rule declared is the start symbol
            if (start.empty())
            {
                start = r.first;
            }

            parsed.push_back(std::move(r));
        }

        return { parsed, start };
    }

    // rule
    //   method: one rule, its name and its body.
    std::pair<std::string, DNodePtr> rule()
    {
        // a rule opens with its name
        if (peek().m_kind != DTk::id)
        {
            throw std::runtime_error("expected a rule name");
        }

        const std::string name = next().m_text;

        expect_pun("=");

        const DNodePtr body = expr();

        expect_pun(";");

        return { name, body };
    }

    // expr
    //   method: one alternative, or a choice of several.
    DNodePtr expr()
    {
        std::vector<DNodePtr> alts{ sequence() };

        // each further alternative
        while (is_pun("|"))
        {
            next();
            alts.push_back(sequence());
        }

        return (alts.size() == 1) ? alts[0] : choice(alts);
    }

    // sequence
    //   method: what is matched in turn, up to the alternative's end.
    DNodePtr sequence()
    {
        std::vector<DNodePtr> items;

        // each item of the alternative
        while (!( (peek().m_kind == DTk::end)  ||
                  is_pun("|")                  ||
                  is_pun(";")                  ||
                  is_pun(")")                  ))
        {
            items.push_back(postfix());
        }

        // an empty alternative matches nothing, which the empty literal is
        if (items.empty())
        {
            return lit("");
        }

        return (items.size() == 1) ? items[0] : seq(items);
    }

    // postfix
    //   method: a primary, and the repetitions written after it.
    DNodePtr postfix()
    {
        DNodePtr n = primary();

        // each repetition wraps what comes before it
        while ( (is_pun("?"))  ||
                (is_pun("*"))  ||
                (is_pun("+")) )
        {
            const std::string p = next().m_text;

            n = (p == "?") ? opt(n)
              : (p == "*") ? star(n)
              :              plus(n);
        }

        return n;
    }

    // primary
    //   method: a string, a set, any character, a rule's name, or an
    // expression in parentheses.
    DNodePtr primary()
    {
        const DToken tok = peek();

        // a string
        if (tok.m_kind == DTk::str)
        {
            next();

            return lit(tok.m_text);
        }

        // a set
        if (tok.m_kind == DTk::set)
        {
            next();

            return set(tok.m_text);
        }

        // any character
        if (is_pun("."))
        {
            next();

            return any();
        }

        // a rule's name
        if (tok.m_kind == DTk::id)
        {
            next();

            return ref(tok.m_text);
        }

        // an expression in parentheses
        if (is_pun("("))
        {
            next();

            const DNodePtr inner = expr();

            expect_pun(")");

            return inner;
        }

        throw std::runtime_error("unexpected token where an expression "
                                 "was expected");
    }
};

// report
//   function: records a failure through the optional out-parameters.
void report(
    bool*              _ok,
    std::string*       _error,
    const std::string& _why
)
{
    if (_ok)
    {
        *_ok = false;
    }

    if (_error)
    {
        *_error = _why;
    }

    return;
}

}  // namespace

/*
parse
  Reads EBNF grammar text into rules.

Parameter(s):
  _source: the grammar text.
  _ok:     receives whether it parsed; optional.
  _error:  receives the reason it did not; optional.
Return:
  The rules in declaration order and the start symbol (the first rule), or an
empty pair on failure. Never throws.
*/
std::pair<DRules, std::string> parse(
    const std::string& _source,
    bool*              _ok,
    std::string*       _error
)
{
    if (_ok)
    {
        *_ok = true;
    }

    // recursive descent reports by throwing; nothing escapes this boundary
    try
    {
        DParser p(tokenize(_source));

        return p.grammar();
    }
    catch (const std::exception& e)
    {
        report(_ok, _error, e.what());
    }

    return {};
}

/*
compile
  Compiles rules to a whole-input PEG program: CALL start, then `!.`, then
MATCH, followed by each rule's body and a RETURN - the same shape
gen::compile produces, so the result runs under the same driver.

Parameter(s):
  _rules:  the rules, as parse() returns them.
  _start:  the rule to begin at.
  _ok:     receives whether it compiled; optional.
  _error:  receives the reason it did not; optional.
Return:
  The program, or an empty one on failure. Never throws.
*/
peg::DProgram compile(
    const DRules&       _rules,
    const std::string& _start,
    bool*              _ok,
    std::string*       _error
)
{
    if (_ok)
    {
        *_ok = true;
    }

    try
    {
        DLabels                     lab;
        std::map<std::string, int> rule;

        // a repeated name would make every reference to it ambiguous
        for (const auto& r : _rules)
        {
            if (!rule.emplace(r.first, lab.next()).second)
            {
                throw std::runtime_error("rule defined twice: " + r.first);
            }
        }

        if (rule.find(_start) == rule.end())
        {
            throw std::runtime_error("start rule not defined: " + _start);
        }

        std::vector<DItem> items;

        items.push_back(DItem{ peg::CALL, false, rule.at(_start), 0, {} });
        emit(negate(any()), items, lab, rule);
        items.push_back(DItem{ peg::MATCH, false, -1, 0, {} });

        for (const auto& r : _rules)
        {
            items.push_back(DItem{ peg::MATCH, true, rule.at(r.first), 0, {} });
            emit(r.second, items, lab, rule);
            items.push_back(DItem{ peg::RETURN, false, -1, 0, {} });
        }

        return assemble(items);
    }
    catch (const std::exception& e)
    {
        report(_ok, _error, e.what());
    }

    return {};
}

}  // namespace ebnf

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp


#endif  // floor, for now
