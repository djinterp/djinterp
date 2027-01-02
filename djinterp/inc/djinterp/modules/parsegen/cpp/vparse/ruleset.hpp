/*******************************************************************************
* djinterp [parsegen.vparse]                                         ruleset.hpp
*
*   The runtime grammar value - the mutable twin of grammar<N, Σ, P, S>.  An
* ordered list of named rules; each rule a choice of alternatives; each
* alternative a sequence of terms (literal, class, or rule reference), any term
* optionally starred and/or capture-tagged.  The first rule is the start
* symbol.  A value, so it can be built or assembled from parsed grammar text.
*
* HOW TO USE
* ----------
*   Build a DRuleset from rules of alternatives of terms - lit, cls, ref and
* any_ch - the first rule the start.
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
* path:      /inc/djinterp/modules/parsegen/cpp/vparse/ruleset.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.19
*                                                            revised: 2027.01.01
*******************************************************************************/

#ifndef DJINTERP_PARSEGEN_VPARSE_RULESET_HPP
#define DJINTERP_PARSEGEN_VPARSE_RULESET_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "./machine.hpp"  // NS_VPARSE


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

// term_kinds
//   enum: which recognizer a term denotes.
enum
{
    T_CHAR = 0,
    T_SET,
    T_REF,
    T_ANY
};

// DTerm
//   struct: one grammar term, with optional star and capture tag (0 = none).
struct DTerm
{
    int         m_kind = T_CHAR;
    char        m_ch   = 0;
    std::string m_set;
    std::string m_ref;
    bool        m_star = false;
    int         m_cap  = 0;
};

// DRule
//   struct: a named production - a choice of one or more alternatives, each a
// sequence of terms.
struct DRule
{
    std::string                     m_name;
    std::vector<std::vector<DTerm>> m_alts;
};

// DRuleset
//   struct: the runtime grammar; first rule is the start symbol.
struct DRuleset
{
    std::vector<DRule> m_rules;
};

// lit
//   function: a literal-character term, optionally captured.
inline
DTerm lit(
    char _c,
    int  _cap = 0
)
{
    DTerm t;

    t.m_kind = T_CHAR;
    t.m_ch   = _c;
    t.m_cap  = _cap;

    return t;
}

// cls
//   function: a character-class term, optionally starred and/or captured.
inline
DTerm cls(
    const std::string& _set,
    bool               _star = false,
    int                _cap  = 0
)
{
    DTerm t;

    t.m_kind = T_SET;
    t.m_set  = _set;
    t.m_star = _star;
    t.m_cap  = _cap;

    return t;
}

// ref
//   function: a rule-reference term, optionally starred and/or captured.
inline
DTerm ref(
    const std::string& _name,
    bool               _star = false,
    int                _cap  = 0
)
{
    DTerm t;

    t.m_kind = T_REF;
    t.m_ref  = _name;
    t.m_star = _star;
    t.m_cap  = _cap;

    return t;
}

// any_ch
//   function: an "any one character" term, optionally captured.
inline
DTerm any_ch(
    int _cap = 0
)
{
    DTerm t;

    t.m_kind = T_ANY;
    t.m_cap  = _cap;

    return t;
}

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSEGEN_VPARSE_RULESET_HPP
