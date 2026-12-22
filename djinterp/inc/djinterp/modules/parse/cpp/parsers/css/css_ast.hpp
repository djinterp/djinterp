/*******************************************************************************
* djinterp [parse]                                                   css_ast.hpp
*
* CSS abstract syntax tree:
*   This header defines the data-only AST nodes produced by the css parser
* and consumed by the css matching engine.  No methods, no logic — just
* structurally-typed records describing a parsed stylesheet.
*
*   The AST is host-agnostic.  Selectors carry no concept of "an HTML
* element"; they describe predicates that the matching engine evaluates
* against any opaque DStyleTargetView supplied by the host application.
*
*   Its records are in djinterp::css::ast, apart from the CSS template's
* facades (css_template.hpp), which share two of their names: a unit may
* include both, and names each through its namespace.
*
* Contents, all in djinterp::css::ast:
*   - DCssCombinator             selector combinators (>, +, ~, descendant)
*   - DCssAttributeOp            attribute selector operators
*   - DCssSimpleKind             tag for simple-selector variants
*   - DCssSimpleSelector         a single atomic selector predicate
*   - DCssCompoundSelector       simple selectors fused with no whitespace
*   - DCssComplexStep            combinator + compound (a step in a chain)
*   - DCssComplexSelector        full chain with packed specificity
*   - DCssSelectorList           comma-separated selectors
*   - DCssValueKind              tag for value-component variants
*   - DCssValue                  a single value token (recursive for fns)
*   - DCssDeclaration            property : value pair, optional !important
*   - DCssStyleRule              selectors + declarations
*   - DCssAtRule                 @name prelude { ... }
*   - DCssStylesheet             top-level container
*
* HOW TO USE
* ----------
*   Include it for the records a parsed stylesheet is made of, named through
* css::ast (css::ast::DCssStylesheet); css_parser.hpp produces them and
* css_engine.hpp matches them.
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
* path:      /inc/djinterp/modules/parse/cpp/parsers/css/css_ast.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_CSS_AST_HPP
#define DJINTERP_PARSE_PARSERS_CSS_AST_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <memory>  // std::shared_ptr
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"  // framework root
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_CSS

// ast
//   namespace: the parsed stylesheet's records, apart from the CSS template's
// facades, which share two of their names.
namespace ast
{
    // ================================================================
    //  combinators  /  operators  /  simple-selector tags
    // ================================================================

    // DCssCombinator
    //   enum: kinds of selector combinator joining two compounds.
    enum DCssCombinator
    {
        DCssCombinatorDescendant       = 0,    // ' '   (whitespace)
        DCssCombinatorChild            = 1,    // '>'
        DCssCombinatorAdjacentSibling  = 2,    // '+'
        DCssCombinatorGeneralSibling   = 3     // '~'
    };

    // DCssAttributeOp
    //   enum: kinds of attribute-selector matcher.
    enum DCssAttributeOp
    {
        DCssAttributeOpPresence    = 0,     // [attr]
        DCssAttributeOpExact       = 1,     // [attr="v"]
        DCssAttributeOpWord        = 2,     // [attr~="v"]
        DCssAttributeOpLang        = 3,     // [attr|="v"]
        DCssAttributeOpPrefix      = 4,     // [attr^="v"]
        DCssAttributeOpSuffix      = 5,     // [attr$="v"]
        DCssAttributeOpSubstring   = 6      // [attr*="v"]
    };

    // DCssSimpleKind
    //   enum: discriminator for css_simple_selector variants.
    enum DCssSimpleKind
    {
        DCssSimpleKindUniversal     = 0,    // *
        DCssSimpleKindType          = 1,    // foo
        DCssSimpleKindId            = 2,    // #foo
        DCssSimpleKindClass         = 3,    // .foo
        DCssSimpleKindAttribute     = 4,    // [...]
        DCssSimpleKindPseudoClass   = 5,    // :foo  /  :foo(...)
        DCssSimpleKindPseudoElement = 6,    // ::foo
        DCssSimpleKindNegation      = 7     // :not(compound)
    };

    // DCssValueKind
    //   enum: discriminator for css_value variants.
    enum DCssValueKind
    {
        DCssValueKindIdent       = 0,    // foo, auto, inherit
        DCssValueKindNumber      = 1,    // 42  /  42.5px  /  -3em
        DCssValueKindPercentage  = 2,    // 50%
        DCssValueKindString      = 3,    // "hello"
        DCssValueKindHash        = 4,    // #fff  /  #1a2b3c  (usually a colour)
        DCssValueKindFunction    = 5,    // ident( args )
        DCssValueKindDelim       = 6     // / , + - * : = < >  (see DCssValue)
    };

    // ================================================================
    //  forward declarations
    // ================================================================

    struct DCssCompoundSelector;
    struct DCssValue;

    // ================================================================
    //  DCssSimpleSelector
    // ================================================================

    // DCssSimpleSelector
    //   struct: a single atomic selector predicate (one of the variants
    // enumerated by DCssSimpleKind).  All fields are present in the
    // struct but only those relevant to `kind` are meaningful.
    struct DCssSimpleSelector
    {
        DCssSimpleKind  m_kind;

        // shared:
        //   - type:           name = element type (e.g. "button", "*" stored
        //                     as universal kind instead of "*" string)
        //   - id:             name = identifier
        //   - class_:         name = class identifier
        //   - attribute:      name = attribute name
        //   - pseudo_class:   name = pseudo-class identifier
        //   - pseudo_element: name = pseudo-element identifier
        std::string     m_name;

        // attribute-selector data:
        DCssAttributeOp m_attribute_op;
        std::string     m_attribute_value;
        bool            m_attribute_case_insensitive;

        // pseudo-class with arg, e.g. :nth-child(2n+1) -> "2n+1".
        // Empty string for argument-less pseudo-classes.
        std::string     m_pseudo_arg;

        // for negation (:not(...)). owned via shared_ptr to keep the
        // struct value-semantic and avoid hand-rolled deep-copy code.
        std::shared_ptr<DCssCompoundSelector>      m_negated;

        DCssSimpleSelector()
            : m_kind                        (DCssSimpleKindUniversal)
            , m_name                        ()
            , m_attribute_op                (DCssAttributeOpPresence)
            , m_attribute_value             ()
            , m_attribute_case_insensitive  (false)
            , m_pseudo_arg                  ()
            , m_negated                     ()
        {}
    };

    // ================================================================
    //  DCssCompoundSelector
    // ================================================================

    // DCssCompoundSelector
    //   struct: a sequence of simple selectors with no whitespace
    // between them, e.g. `button.primary[disabled]:hover`.  At most
    // one of the simples should be a type/universal selector (and
    // it must come first if present); the parser enforces this.
    struct DCssCompoundSelector
    {
        std::vector<DCssSimpleSelector>    m_simples;

        DCssCompoundSelector()
            : m_simples()
        {}
    };

    // ================================================================
    //  css_complex_step  /  css_complex_selector
    // ================================================================

    // DCssComplexStep
    //   struct: one step in a complex selector — a combinator paired
    // with the compound that follows it.
    struct DCssComplexStep
    {
        DCssCombinator          m_combinator;
        DCssCompoundSelector   m_compound;

        DCssComplexStep()
            : m_combinator (DCssCombinatorDescendant)
            , m_compound   ()
        {}
    };

    // DCssComplexSelector
    //   struct: a chain of compound selectors joined by combinators,
    // e.g. `nav > ul.main li:hover`.  The head compound has no
    // preceding combinator; subsequent compounds are stored in
    // `tail`, each carrying the combinator that introduced it.
    //
    //   `specificity` is computed once at parse time and packed into
    // a uint32_t as 0x00aabbcc, where:
    //   - aa: number of id selectors            (high byte)
    //   - bb: number of class/attr/pseudo-class (mid byte)
    //   - cc: number of type/pseudo-element     (low byte)
    struct DCssComplexSelector
    {
        DCssCompoundSelector           m_head;
        std::vector<DCssComplexStep>   m_tail;
        re_std::uint32_t                   m_specificity;

        DCssComplexSelector()
            : m_head        ()
            , m_tail        ()
            , m_specificity (0u)
        {}
    };

    // ================================================================
    //  DCssSelectorList
    // ================================================================

    // DCssSelectorList
    //   struct: a comma-separated list of complex selectors.  Each
    // selector is matched independently; a target matches the list
    // if it matches any one of them.  Specificity is per-selector.
    struct DCssSelectorList
    {
        std::vector<DCssComplexSelector>   m_selectors;

        DCssSelectorList()
            : m_selectors()
        {}
    };

    // ================================================================
    //  DCssValue
    // ================================================================

    // DCssValue
    //   struct: a single value-list component.  Recursive: function
    // calls hold their argument tokens as a vector of css_value.
    //
    //   Field meaning by `kind`:
    //   - ident:       text holds the identifier
    //   - number:      number holds the numeric value, unit holds the
    //                  optional dimension (e.g. "px", "em", "")
    //   - percentage:  number holds the percentage value
    //   - string:      text holds the unquoted, unescaped contents
    //   - hash:        text holds the hash body (e.g. "fff", "1a2b3c")
    //   - function:    text holds the function name; args holds the
    //                  argument value list.  A parenthesised group, such
    //                  as a media query's `(min-width: 600px)`, is a
    //                  function with an empty name, and an unquoted
    //                  url(...) holds its URL as one string argument,
    //                  as a quoted one does
    //   - delim:       text holds the delimiter character as a string
    //                  of length 1: "/" or ",", which separate; "+",
    //                  "-" or "*", which calc() computes with; or ":",
    //                  "=", "<" or ">", which conditions hold
    struct DCssValue
    {
        DCssValueKind           m_kind;
        std::string             m_text;
        double                  m_number;
        std::string             m_unit;
        std::vector<DCssValue>  m_args;

        DCssValue()
            : m_kind   (DCssValueKindIdent)
            , m_text   ()
            , m_number (0.0)
            , m_unit   ()
            , m_args   ()
        {}
    };

    // DCssValueList
    //   type: alias for a sequence of value components forming the
    // right-hand side of a declaration.
    typedef std::vector<DCssValue>      DCssValueList;

    // ================================================================
    //  DCssDeclaration
    // ================================================================

    // DCssDeclaration
    //   struct: a single property: value pair, with the !important
    // flag captured separately rather than left in the value list.
    struct DCssDeclaration
    {
        std::string         m_property;
        DCssValueList      m_value;
        bool                m_important;

        DCssDeclaration()
            : m_property  ()
            , m_value     ()
            , m_important (false)
        {}
    };

    // ================================================================
    //  DCssStyleRule
    // ================================================================

    // DCssStyleRule
    //   struct: a top-level qualified rule — one or more selectors
    // followed by a declaration block.  The vast majority of a real
    // stylesheet consists of these.
    struct DCssStyleRule
    {
        DCssSelectorList               m_selectors;
        std::vector<DCssDeclaration>    m_declarations;

        DCssStyleRule()
            : m_selectors    ()
            , m_declarations ()
        {}
    };

    // ================================================================
    //  DCssAtRule
    // ================================================================

    // DCssAtRule
    //   struct: an at-rule, e.g. `@media (min-width: 600px) { ... }`
    // or `@import "x.css";`.  The body is captured structurally so
    // that hosts can interpret each at-rule type as they see fit:
    //
    //   - has_block == false:        a statement-style at-rule with no
    //                                body (e.g. @import, @charset).
    //   - rules        non-empty:    a rule-list block (e.g. @media).
    //   - declarations non-empty:    a declaration block (e.g.
    //                                @font-face, @page).
    //
    //   The two body vectors are mutually exclusive in well-formed
    // CSS, but the parser does not enforce a particular shape — it
    // fills whichever one corresponds to the parsed content.
    struct DCssAtRule
    {
        std::string                     m_name;
        DCssValueList                  m_prelude;
        bool                            m_has_block;
        std::vector<DCssStyleRule>     m_rules;
        std::vector<DCssDeclaration>    m_declarations;

        DCssAtRule()
            : m_name         ()
            , m_prelude      ()
            , m_has_block    (false)
            , m_rules        ()
            , m_declarations ()
        {}
    };

    // ================================================================
    //  DCssStylesheet
    // ================================================================

    // DCssStylesheet
    //   struct: the top-level result of parsing a .css source.  Holds
    // both bare style rules and at-rules in the order they appeared.
    //
    //   Each vector keeps its rules in the order they appeared; the
    // engine ranks the declarations of m_rules by it, the cascade's
    // final tie-breaker after specificity.
    struct DCssStylesheet
    {
        std::vector<DCssStyleRule>     m_rules;
        std::vector<DCssAtRule>        m_at_rules;

        DCssStylesheet()
            : m_rules    ()
            , m_at_rules ()
        {}
    };
}  // namespace ast

NS_END  // css
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSERS_CSS_AST_HPP
