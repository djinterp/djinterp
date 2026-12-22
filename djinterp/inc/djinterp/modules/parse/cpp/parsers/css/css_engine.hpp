/*******************************************************************************
* djinterp [parse]                                                css_engine.hpp
*
* CSS engine - top-level facade:
*   This header bundles parsing, rule indexing, and cascade resolution
* into a single class that hosts can drive without knowing the internal
* layout of the AST.
*
*   The engine compiles a parsed `DCssStylesheet` into an indexed form:
* every (rule, selector) pair is filed into a bucket keyed on the most
* discriminating component of its rightmost compound.  At resolution
* time the engine evaluates only the buckets relevant to the target -
* its id bucket, its class buckets, its type bucket, and the universal
* bucket - avoiding a linear scan of every rule per target.
*
*   The cascade is resolved by sorting matched declarations by:
*     1. !important flag (important wins),
*     2. specificity      (higher wins),
*     3. source order     (later wins),
* which corresponds to the standard CSS cascade for a single origin.
* Hosts that need the full multi-origin cascade (user-agent + user +
* author) can call `matched_rules` directly and run their own resolver.
*
* Contents:
*   - DMatchedDeclaration           one applied declaration with metadata
*   - DResolvedPropertyMap          property name -> winning value list
*   - DCssEngine                    the compiled-and-indexed stylesheet
*   - parse_stylesheet              free function: text -> DCssStylesheet
*
* HOW TO USE
* ----------
*   Give a DCssEngine a stylesheet, then ask it, for a target the host describes
* through a DStyleTargetView, which declarations apply.
*
* OPTIONS
* -------
*   DStyleMatchOptions (css_match.hpp): the pseudo-class names a target's state
* bits stand for, given with each resolution.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/css/css_engine.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_CSS_ENGINE_HPP
#define DJINTERP_PARSE_PARSERS_CSS_ENGINE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <algorithm>  // std::sort
#include <cstddef>    // std::size_t
#include <map>        // std::map
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"  // framework root
#include "../../parse.hpp"                  // DParseResult, DTextParseState
#include "./css_ast.hpp"                    // NS_CSS, DCssCompoundSelector
#include "./css_match.hpp"                  // DStyleTargetView,
                                            // DStyleMatchOptions
#include "./css_parser.hpp"                 // DCssStylesheetParser
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_CSS

// ================================================================
//  DMatchedDeclaration
// ================================================================

// DMatchedDeclaration
//   struct: an entry in a cascade-resolution candidate set -
// one declaration that was found to apply to a target, paired
// with the specificity of the matching selector and the
// declaration's global source-order rank.
//
//   `declaration` is borrowed from the engine's owned stylesheet
// and is valid for the lifetime of the engine.
struct DMatchedDeclaration
{
    const ast::DCssDeclaration* m_declaration;
    re_std::uint32_t            m_specificity;
    re_std::uint32_t            m_source_order;

    DMatchedDeclaration()
        : m_declaration  (nullptr)
        , m_specificity  (0u)
        , m_source_order (0u)
    {}
};

// ================================================================
//  DResolvedPropertyMap
// ================================================================

// DResolvedPropertyMap
//   type: a property-name -> winning-value-list mapping.  The
// std::map is chosen for stable iteration order; hosts can
// substitute their own container by using the `matched_rules`
// API directly.
typedef std::map<std::string, ast::DCssValueList>      DResolvedPropertyMap;

// ================================================================
//  DCssEngine
// ================================================================

// DCssEngine
//   class: a compiled stylesheet ready for fast per-target style
// resolution.  Construction is cheap; the work happens in
// `compile`.  After compilation, `resolve` and `matched_rules`
// answer queries against host-supplied targets in time
// proportional to the size of the relevant rule buckets, not
// the full stylesheet.
class DCssEngine
{
private:
    // DRuleRecord
    //   struct: indexes one (rule, selector) pair into the
    // engine's bucket maps.  Both indices reference the engine's
    // owned `m_sheet` instance.  m_source_order is the rank of the
    // rule's first declaration; its others follow it one by one,
    // so that every declaration of the sheet has a rank of its own,
    // which its rule's selectors share.
    struct DRuleRecord
    {
        std::size_t     m_rule_index;
        std::size_t     m_selector_index;
        re_std::uint32_t   m_source_order;

        DRuleRecord()
            : m_rule_index     (0u)
            , m_selector_index (0u)
            , m_source_order   (0u)
        {}
    };

    typedef std::vector<DRuleRecord>                       record_vector;
    typedef std::map<std::string, record_vector>           bucket_map;

public:
    DCssEngine();
    ~DCssEngine();

    // compile
    //   member: replaces the engine's compiled state with an
    // indexed view of _sheet.  _sheet is copied; the engine owns
    // the copy and all pointers handed out by `matched_rules`
    // and `resolve` reference the copy.
    void compile(
        const ast::DCssStylesheet& _sheet
    );

    // matched_rules
    //   member: appends one DMatchedDeclaration to _out for each
    // (rule, selector, declaration) triple that applies to the
    // target.  No cascade resolution is performed - the caller
    // sees raw matches.
    void matched_rules(
        const DStyleTargetView&          _target,
        const DStyleMatchOptions&        _opt,
        std::vector<DMatchedDeclaration>& _out
    ) const;

    // resolve
    //   member: runs the standard CSS cascade over the matched
    // rules and writes the winning property/value bindings into
    // _out.  _out is cleared first.
    void resolve(
        const DStyleTargetView&   _target,
        const DStyleMatchOptions& _opt,
        DResolvedPropertyMap&     _out
    ) const;

    // sheet
    //   member: returns the engine's owned stylesheet (e.g. for
    // walking @media at-rules, dumping for diagnostics, etc.).
    const ast::DCssStylesheet& sheet() const;

    // rule_count
    //   member: total number of style rules indexed.
    std::size_t rule_count() const;

private:
    // m_classify_and_index
    //   member: walks _cx's rightmost compound and adds a
    // rule_record to the most appropriate bucket.
    void m_classify_and_index(
        const ast::DCssComplexSelector& _cx,
        std::size_t                     _rule_index,
        std::size_t                     _sel_index,
        re_std::uint32_t                _order
    );

    // m_collect_from_bucket
    //   member: for one bucket, evaluates each rule_record
    // against the target and appends matches to _out.
    void m_collect_from_bucket(
        const record_vector&              _bucket,
        const DStyleTargetView&          _target,
        const DStyleMatchOptions&        _opt,
        std::vector<DMatchedDeclaration>& _out
    ) const;

    // m_collect_from_records
    //   member: iterates over a single record_vector found via
    // a bucket lookup; defers to m_collect_from_bucket.
    void m_evaluate_records(
        const record_vector&              _records,
        const DStyleTargetView&          _target,
        const DStyleMatchOptions&        _opt,
        std::vector<DMatchedDeclaration>& _out
    ) const;

    ast::DCssStylesheet m_sheet;
    bucket_map          m_id_bucket;
    bucket_map          m_class_bucket;
    bucket_map          m_type_bucket;
    record_vector       m_universal_bucket;
};

// ================================================================
//  css_engine - inline definitions
// ================================================================

inline
DCssEngine::DCssEngine()
    : m_sheet            ()
    , m_id_bucket        ()
    , m_class_bucket     ()
    , m_type_bucket      ()
    , m_universal_bucket ()
{}

inline
DCssEngine::~DCssEngine()
{}

inline
const ast::DCssStylesheet& DCssEngine::sheet() const
{
    return m_sheet;
}

inline
std::size_t DCssEngine::rule_count() const
{
    return m_sheet.m_rules.size();
}

inline
void DCssEngine::m_classify_and_index(
    const ast::DCssComplexSelector& _cx,
    std::size_t                     _rule_index,
    std::size_t                     _sel_index,
    re_std::uint32_t                _order
)
{
    DRuleRecord                      rec;
    const ast::DCssCompoundSelector* rightmost;

    rec.m_rule_index     = _rule_index;
    rec.m_selector_index = _sel_index;
    rec.m_source_order   = _order;

    rightmost = (_cx.m_tail.empty())
                    ? &_cx.m_head
                    : &_cx.m_tail.back().m_compound;

    // priority: id > class > type > universal
    std::size_t i;

    for (i = 0u; i < rightmost->m_simples.size(); ++i)
    {
        if (rightmost->m_simples[i].m_kind == ast::DCssSimpleKindId)
        {
            m_id_bucket[rightmost->m_simples[i].m_name].push_back(rec);

            return;
        }
    }

    for (i = 0u; i < rightmost->m_simples.size(); ++i)
    {
        if (rightmost->m_simples[i].m_kind == ast::DCssSimpleKindClass)
        {
            m_class_bucket[rightmost->m_simples[i].m_name].push_back(rec);

            return;
        }
    }

    for (i = 0u; i < rightmost->m_simples.size(); ++i)
    {
        if (rightmost->m_simples[i].m_kind == ast::DCssSimpleKindType)
        {
            m_type_bucket[rightmost->m_simples[i].m_name].push_back(rec);

            return;
        }
    }

    // no discriminating component (universal-only, or attribute-
    // / pseudo-class-only) - catch-all bucket.
    m_universal_bucket.push_back(rec);

    return;
}

inline
void DCssEngine::compile(
    const ast::DCssStylesheet& _sheet
)
{
    std::size_t   r;
    re_std::uint32_t order;

    m_sheet            = _sheet;
    m_id_bucket        .clear();
    m_class_bucket     .clear();
    m_type_bucket      .clear();
    m_universal_bucket .clear();

    order = 0u;

    for (r = 0u; r < m_sheet.m_rules.size(); ++r)
    {
        const ast::DCssStyleRule& rule = m_sheet.m_rules[r];
        std::size_t               s;

        for (s = 0u; s < rule.m_selectors.m_selectors.size(); ++s)
        {
            m_classify_and_index(rule.m_selectors.m_selectors[s],
                                 r,
                                 s,
                                 order);
        }

        // the next rule's declarations rank after this one's
        order += static_cast<re_std::uint32_t>(rule.m_declarations.size());
    }

    return;
}

inline
void DCssEngine::m_evaluate_records(
    const record_vector&              _records,
    const DStyleTargetView&          _target,
    const DStyleMatchOptions&        _opt,
    std::vector<DMatchedDeclaration>& _out
) const
{
    std::size_t i;

    for (i = 0u; i < _records.size(); ++i)
    {
        const DRuleRecord&        rec = _records[i];
        const ast::DCssStyleRule& rule =
            m_sheet.m_rules[rec.m_rule_index];
        const ast::DCssComplexSelector& sel  =
            rule.m_selectors.m_selectors[rec.m_selector_index];

        if (!match_complex(sel, _target, _opt))
        {
            continue;
        }

        // selector matched - emit one DMatchedDeclaration per
        // declaration in the rule.
        std::size_t d;

        for (d = 0u; d < rule.m_declarations.size(); ++d)
        {
            DMatchedDeclaration md;

            md.m_declaration  = &rule.m_declarations[d];
            md.m_specificity  = sel.m_specificity;
            md.m_source_order = rec.m_source_order +
                                static_cast<re_std::uint32_t>(d);

            _out.push_back(md);
        }
    }

    return;
}

inline
void DCssEngine::matched_rules(
    const DStyleTargetView&          _target,
    const DStyleMatchOptions&        _opt,
    std::vector<DMatchedDeclaration>& _out
) const
{
    // id bucket
    if (_target.m_id != nullptr)
    {
        bucket_map::const_iterator it = m_id_bucket.find(_target.m_id);

        if (it != m_id_bucket.end())
        {
            m_evaluate_records(it->second, _target, _opt, _out);
        }
    }

    // class buckets
    {
        std::size_t i;

        for (i = 0u; i < _target.m_classes_count; ++i)
        {
            if (_target.m_classes[i] == nullptr)
            {
                continue;
            }

            bucket_map::const_iterator it =
                m_class_bucket.find(_target.m_classes[i]);

            if (it != m_class_bucket.end())
            {
                m_evaluate_records(it->second, _target, _opt, _out);
            }
        }
    }

    // type bucket
    if (_target.m_type_name != nullptr)
    {
        bucket_map::const_iterator it = m_type_bucket.find(_target.m_type_name);

        if (it != m_type_bucket.end())
        {
            m_evaluate_records(it->second, _target, _opt, _out);
        }
    }

    // universal bucket
    m_evaluate_records(m_universal_bucket, _target, _opt, _out);

    return;
}

// ================================================================
//  cascade resolution
// ================================================================

NS_INTERNAL

    // DCascadeLess
    //   trait: comparator placing lower-priority declarations
    // first.  After std::sort with this comparator, walking the
    // sorted vector and writing each declaration's value into a
    // map yields a last-write-wins resolution that matches the
    // CSS cascade.
    struct DCascadeLess
    {
        bool operator()(
            const DMatchedDeclaration& _a,
            const DMatchedDeclaration& _b
        ) const
        {
            // !important beats not-important
            bool ai = (_a.m_declaration != nullptr)  &&
                      (_a.m_declaration->m_important);
            bool bi = (_b.m_declaration != nullptr)  &&
                      (_b.m_declaration->m_important);

            if (ai != bi)
            {
                // not-important goes first -> lower priority
                return (!ai && bi);
            }

            // higher specificity = higher priority -> placed later
            if (_a.m_specificity != _b.m_specificity)
            {
                return (_a.m_specificity < _b.m_specificity);
            }

            // later source order = higher priority -> placed later
            return (_a.m_source_order < _b.m_source_order);
        }
    };

NS_END  // internal

inline
void DCssEngine::resolve(
    const DStyleTargetView&   _target,
    const DStyleMatchOptions& _opt,
    DResolvedPropertyMap&     _out
) const
{
    std::vector<DMatchedDeclaration> matches;

    _out.clear();

    matched_rules(_target, _opt, matches);

    if (matches.empty())
    {
        return;
    }

    // sort lowest priority first
    std::sort(matches.begin(),
              matches.end(),
              internal::DCascadeLess());

    // walk in priority order; later writes overwrite earlier
    std::size_t i;

    for (i = 0u; i < matches.size(); ++i)
    {
        const DMatchedDeclaration& md = matches[i];

        if (md.m_declaration == nullptr)
        {
            continue;
        }

        _out[md.m_declaration->m_property] = md.m_declaration->m_value;
    }

    return;
}

// ================================================================
//  parse_stylesheet  -  free-function convenience
// ================================================================

// parse_stylesheet
//   function: convenience wrapper that constructs a parser,
// hands it the source, and returns the resulting stylesheet.
// The returned DParseResult is `ok` whenever the parser ran to
// completion, even if individual rules were recovered from -
// the parser is forgiving by design, matching real CSS.
inline
parse::DParseResult<ast::DCssStylesheet> parse_stylesheet(
    const char* _source,
    std::size_t _length
)
{
    DCssStylesheetParser   p;
    parse::DTextParseState s(_source, _length);

    return p.do_parse(s);
}

// parse_stylesheet
//   function: overload taking a std::string.
inline
parse::DParseResult<ast::DCssStylesheet> parse_stylesheet(
    const std::string& _source
)
{
    return parse_stylesheet(_source.data(), _source.size());
}

NS_END  // css
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSERS_CSS_ENGINE_HPP
