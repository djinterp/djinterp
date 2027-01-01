/*******************************************************************************
* djinterp [container]                                        table_template.hpp
*
* Table templates: cell interpolation and multi-cell placeholders.
*   The templating layer over a table model - what turns a table written once
* into a table that can be filled many times. Two independent features, both
* model -> model, so they compose with the parse and compose legs rather than
* complicating either:
*     1. Cell interpolation. A cell's text may carry {key} placeholders; a
*        resolver says what each becomes. This is not re-implemented here - it
*        is interpolate.hpp (DBraceScanner / resolver / sink), applied per cell.
*        A miss leaves the placeholder untouched, which is what makes partial
*        interpolation well-defined there and here alike: a table may be filled
*        in passes, each resolver supplying what it knows.
*     2. Multi-cell placeholders. A cell whose text is `name...` stands for a
*        whole run of cells, not one:
*            | headers... |||||        <- one placeholder, five cells
*        Expanding it replaces the spanning cell with the cells its binding
*        names. The interesting case is the one the sketch asks about: what if
*        the binding does not fit the span one-to-one?  That is not a new
*        question - it is the placeholder_fit policy (table_options.hpp),
*        already graded:
*            exact     a mismatch is an error       (5 cells need 5 values)
*            truncate  a surplus is dropped         (7 values fill 5 cells)
*            pad       a shortfall is filled    (4 values fill 5, last empty)
*            lenient   either is accepted
*   Both are model -> model. Neither knows whether the model came from
* table_builder or table_parser, which is the point of having one carrier: a
* template declared in types and a template read from text expand identically.
*   Iteration. The sketch's `#` sigil marks a cell as iterated. Its detection is
* here (iteration_of / is_iterated); what an iterated cell expands to is a
* binding question, so it routes through the same multi-cell expansion - an
* iterated cell is a run whose values a resolver names.
*   Portability. C++17 (interpolate.hpp is C++17 - std::string_view backs its
* piece views).
*
* HOW TO USE
* ----------
*   Include it and expand a model's {key} placeholders with an interpolate.hpp
* resolver, and its `name...` run placeholders with DMultiBindings; the
* placeholder_fit grade decides a mismatch.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_TEMPLATE (cfg_table.h) compiles this layer, and its ellipsis and
* iteration sigil come from there; below C++17 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/table/table_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DTemplateSyntax
    ---------------
2.  PLACEHOLDER DETECTION
    ---------------------
3.  DMultiBindings
    --------------
4.  expand_multi_placeholders
    -------------------------
5.  interpolate_cells
    -----------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_TEMPLATE_HPP
#define DJINTERP_CONTAINER_TABLE_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
// config
#include "../../../config/cpp/container/table/cfg_table.h"  // D_INTERNAL_TABLE_TEMPLATE
// and empty, too, when D_CFG_TABLE_TEMPLATE compiles this layer out
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) &&                                     \
      (D_INTERNAL_TABLE_TEMPLATE) )

// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::false_type, std::true_type
#include <utility>      // std::pair
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"   // framework root
#include "./table_model.hpp"    // DTableModelValue
#include "./table_options.hpp"  // DTableStrictness (placeholder_fit)

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string_view>  // std::string_view
// djinterp
#include "../../../modules/parse/cpp/parse.hpp"  // DParseResult / DParseError
#include "../../functional/interpolate.hpp"      // DBraceScanner,
                                                 // DInterpStringSink,
                                                 // djinterp::interpolate_into


NS_DJINTERP


//==============================================================================
// 1.  DTemplateSyntax
//==============================================================================

// DTemplateSyntax
//   struct: the markers the text surface spells a template with. Kept as data
// rather than baked in, so a dialect that collides with the defaults (a table
// of C++ ellipses, say) can move them.
struct DTemplateSyntax
{
    std::string m_ellipsis;         // marks a MULTI-cell placeholder:
                                    // "headers..."
    char        m_iteration_sigil;  // marks an ITERATED cell: "bar#"

    //   Read from cfg_table.h so a dialect that collides with the defaults
    // moves them in ONE place rather than in each module that spells them.
    DTemplateSyntax()
        : m_ellipsis(D_INTERNAL_TABLE_ELLIPSIS),
          m_iteration_sigil(D_INTERNAL_TABLE_ITERATION_SIGIL)
    {}
};


//==============================================================================
// 2.  PLACEHOLDER DETECTION
//==============================================================================

// is_multi_placeholder
//   function: whether _text names a RUN of cells rather than one - it ends
// with the ellipsis. `headers...` is the run; `headers` is an ordinary cell.
D_NODISCARD inline
bool
is_multi_placeholder(
    const std::string&     _text,
    const DTemplateSyntax& _syntax = DTemplateSyntax()
)
{
    const std::size_t _n = _syntax.m_ellipsis.size();

    // a bare ellipsis names no key, so the text must be strictly longer
    if (_text.size() <= _n)
    {
        return false;
    }

    return (_text.compare(_text.size() - _n,
                          _n,
                          _syntax.m_ellipsis) == 0);
}

// multi_placeholder_key
//   function: the key a run placeholder names - its text without the ellipsis.
D_NODISCARD inline
std::string
multi_placeholder_key(
    const std::string&     _text,
    const DTemplateSyntax& _syntax = DTemplateSyntax()
)
{
    if (!is_multi_placeholder(_text,
                              _syntax))
    {
        return _text;
    }

    return _text.substr(0,
                        _text.size() - _syntax.m_ellipsis.size());
}

// is_iterated
//   function: whether _text carries the iteration sigil, at either end - the
// sketch writes both `bar#` and `#gamma`, so neither position is privileged.
D_NODISCARD inline
bool
is_iterated(
    const std::string&     _text,
    const DTemplateSyntax& _syntax = DTemplateSyntax()
)
{
    if (_text.size() < 2)
    {
        return false;
    }

    return ( (_text[_text.size() - 1] == _syntax.m_iteration_sigil) ||
             (_text[0] == _syntax.m_iteration_sigil) );
}

// iteration_of
//   function: the base name an iterated cell carries - its text without the
// sigil. `bar#` and `#bar` both name bar.
D_NODISCARD inline
std::string
iteration_of(
    const std::string&     _text,
    const DTemplateSyntax& _syntax = DTemplateSyntax()
)
{
    if (!is_iterated(_text,
                     _syntax))
    {
        return _text;
    }

    // strip whichever end carries the sigil
    if (_text[_text.size() - 1] == _syntax.m_iteration_sigil)
    {
        return _text.substr(0,
                            _text.size() - 1);
    }

    return _text.substr(1);
}


//==============================================================================
// 3.  DMultiBindings
//==============================================================================

// DMultiBindings
//   class: what a run placeholder resolves to - a key bound to a RUN of
// values (as opposed to interpolate.hpp's resolvers, which bind a key to ONE
// value). The distinction is the whole reason this layer exists: `{name}`
// fills a cell, `name...` fills a span.
class DMultiBindings
{
public:
    using run_type   = std::vector<std::string>;
    using entry_type = std::pair<std::string, run_type>;
    using store_type = std::vector<entry_type>;

    DMultiBindings()
        : m_entries()
    {}

    // set - bind _key to _run, overwriting any existing binding.
    void set(
        const std::string& _key,
        run_type           _run
    )
    {
        for (entry_type& _e : m_entries)
        {
            if (_e.first == _key)
            {
                _e.second = static_cast<run_type&&>(_run);

                return;
            }
        }

        m_entries.push_back(entry_type(_key,
                                       static_cast<run_type&&>(_run)));

        return;
    }

    // find - the run bound to _key, or null when unbound. A miss is not an
    // error: an unresolved placeholder is left standing, exactly as
    // interpolate's resolvers leave an unresolved {key}, so a table may be
    // filled in passes.
    D_NODISCARD
    const run_type* find(
        const std::string& _key
    ) const
    {
        for (const entry_type& _e : m_entries)
        {
            if (_e.first == _key)
            {
                return &_e.second;
            }
        }

        return nullptr;
    }

    D_NODISCARD
    bool contains(
        const std::string& _key
    ) const
    {
        return (find(_key) != nullptr);
    }

    D_NODISCARD
    std::size_t size() const
    {
        return m_entries.size();
    }

private:
    store_type m_entries;
};


//==============================================================================
// 4.  expand_multi_placeholders
//==============================================================================

NS_INTERNAL

    // run_fits
    //   function: whether a run of _have values may fill a span of _want cells
    // under _s. The same grading, in the same direction, as every other count
    // check in the DSL (table_builder's row_width_ok, table_parser's
    // row_span_ok) - one rule, three call sites.
    inline
    bool
    run_fits(
        DTableStrictness _s,
        std::size_t      _have,
        std::size_t      _want
    )
    {
        return ( (_s == DTableStrictness::exact)    ? (_have == _want)
               : (_s == DTableStrictness::truncate) ? (_have >= _want)
               : (_s == DTableStrictness::pad)      ? (_have <= _want)
               :                                      true );
    }

    // expand_header_stack (a readable stack)
    //   function: expand the run placeholders in a header stack.  This is the
    // sketch's PRIMARY case - `| headers... |||||` is a HEADER row, not a body
    // row - so a run in a header level must resolve exactly as one in the body
    // does. A spanning cell becomes the span's worth of unit cells, which
    // leaves the level's EXTENT unchanged and so keeps table_metadata's own
    // conformance check (header_extent == the column count) true across the
    // expansion.
    template<typename Stack>
    inline
    bool
    expand_header_stack(
        Stack&                 _stack,
        const DMultiBindings&  _bindings,
        DTableStrictness       _fit,
        const DTemplateSyntax& _syntax,
        std::string&           _key_out,
        std::true_type         /*_tag*/
    )
    {
        for (std::size_t _l = 0; _l < _stack.size(); ++_l)
        {
            typename Stack::value_type _level;

            for (std::size_t _i = 0; _i < _stack[_l].size(); ++_i)
            {
                const std::string& _label = _stack[_l][_i].m_label;

                const std::size_t _span =
                    (_stack[_l][_i].m_span > 0) ? _stack[_l][_i].m_span : 1;

                const bool _is_run = is_multi_placeholder(_label,
                                                          _syntax);

                const DMultiBindings::run_type* _run =
                    _is_run
                        ? _bindings.find(multi_placeholder_key(_label,
                                                               _syntax))
                        : nullptr;

                // a miss (or a plain label) is carried across untouched
                if (_run == nullptr)
                {
                    _level.push_back(_stack[_l][_i]);

                    continue;
                }

                if (!run_fits(_fit,
                              _run->size(),
                              _span))
                {
                    _key_out = multi_placeholder_key(_label,
                                                     _syntax);

                    return false;
                }

                // the run resolves into the level: one unit cell per column of
                // the span, padded with empties where the run runs out
                for (std::size_t _j = 0; _j < _span; ++_j)
                {
                    const std::string _value =
                        (_j < _run->size()) ? (*_run)[_j] : std::string();

                    _level.push_back(DHeaderCell<std::string>(_value,
                                                              1));
                }
            }

            _stack[_l] = _level;
        }

        return true;
    }

    // expand_header_stack (an opaque stack)
    //   function: a header representation this layer cannot read is left alone
    // - the same stance table_metadata takes with header_extent, and render
    // with is_header_stack.
    template<typename Stack>
    inline bool
    expand_header_stack(
        Stack&                 /*_stack*/,
        const DMultiBindings&  /*_bindings*/,
        DTableStrictness       /*_fit*/,
        const DTemplateSyntax& /*_syntax*/,
        std::string&           /*_key_out*/,
        std::false_type        /*_tag*/
    )
    {
        return true;
    }

    // expand_run_row
    //   function: expand the run placeholders of row _r of _model into _out.
    // An unbound (or non-) placeholder is carried across verbatim, span and
    // all. Returns false, the key in _key_out, where a bound run does not fit
    // the cells it must fill under _fit.
    template<typename Cell,
             typename Metadata>
    inline
    bool
    expand_run_row(
        const DTableModelValue<Cell, Metadata>& _model,
        DTableModelValue<Cell, Metadata>&       _out,
        const DMultiBindings&                   _bindings,
        DTableStrictness                        _fit,
        const DTemplateSyntax&                  _syntax,
        std::size_t                             _r,
        std::string&                            _key_out
    )
    {
        std::size_t _c = 0;

        while (_c < _model.cols())
        {
            const DRegionValue _owner = _model.layout().owner_of(_r,
                                                                 _c);

            const std::size_t _span = _owner.m_cols;

            // a cell whose anchor lies in an earlier row is covered from
            // above; it is not this row's to write
            if (_owner.anchor_row() != _r)
            {
                _c += _span;

                continue;
            }

            const Cell& _text = _model.raw_at(_owner.anchor_row(),
                                              _owner.anchor_col());

            const bool _is_run = is_multi_placeholder(_text,
                                                      _syntax);

            const std::string _key =
                _is_run ? multi_placeholder_key(_text,
                                                _syntax) : std::string();

            const DMultiBindings::run_type* _run =
                _is_run ? _bindings.find(_key) : nullptr;

            // an unbound (or non-) placeholder is carried across verbatim,
            // span and all - a miss leaves the cell untouched
            if (_run == nullptr)
            {
                if (_span > 1)
                {
                    _out.merge(_r,
                               _c,
                               _owner.m_rows,
                               _span,
                               _text);
                }
                else
                {
                    _out.set(_r,
                             _c,
                             _text);
                }

                _c += _span;

                continue;
            }

            // the fit, graded
            if (!run_fits(_fit,
                          _run->size(),
                          _span))
            {
                _key_out = _key;

                return false;
            }

            // the run resolves INTO the grid: one atomic cell per column of
            // the span, padded with empties where the run runs out
            for (std::size_t _i = 0; _i < _span; ++_i)
            {
                const Cell _value =
                    (_i < _run->size()) ? (*_run)[_i] : Cell();

                _out.set(_r,
                         _c + _i,
                         _value);
            }

            _c += _span;
        }

        return true;
    }

NS_END  // internal

// expand_multi_placeholders
//   function: replace every run placeholder with the cells its binding names.
// A cell reading `headers...` and spanning five columns becomes those five
// cells, filled from the run bound to `headers`; the merge that carried it is
// gone, because the run resolves INTO the atomic grid.
//
//   The fit is the placeholder_fit policy, applied: a run longer than the span
// is truncated, a shorter one padded, an exact match demanded - or any of it
// tolerated - exactly as the option grades name.  A placeholder whose key is
// unbound is LEFT STANDING (and keeps its span), so a template may be expanded
// in passes, each binding set supplying what it knows.
//
// Example (the sketch's own question):
//   | headers... |||||          five cells, one placeholder
//   bindings: headers -> [a, b, c, d]     (four values, five cells)
//     exact     -> error
//     pad       -> | a | b | c | d |   |
//     truncate  -> error (a shortfall is not a surplus)
//     lenient   -> | a | b | c | d |   |
template<typename Cell,
         typename Metadata>
D_NODISCARD
parse::DParseResult<DTableModelValue<Cell, Metadata>>
expand_multi_placeholders(
    const DTableModelValue<Cell, Metadata>& _model,
    const DMultiBindings&                   _bindings,
    DTableStrictness                        _fit    = default_placeholder_fit,
    const DTemplateSyntax&                  _syntax = DTemplateSyntax()
)
{
    using model_type  = DTableModelValue<Cell, Metadata>;
    using result_type = parse::DParseResult<model_type>;

    model_type _out(_model.rows(),
                    _model.cols());

    // the metadata rides across, and its HEADERS are expanded too: the sketch's
    // `| headers... |||||` is a header row, so a run must resolve there exactly
    // as it does in the body.  The open key-value entries are untouched.
    _out.metadata() = _model.metadata();

    if (_out.metadata().has_column_headers())
    {
        using headers_t = typename Metadata::column_headers_type;

        std::string _bad_key;

        const bool _ok =
            internal::expand_header_stack(_out.metadata().column_headers(),
                                          _bindings,
                                          _fit,
                                          _syntax,
                                          _bad_key,
                                          is_header_stack<headers_t>{});

        if (!_ok)
        {
            return result_type::make_error(
                parse::DParseStatusMalformed,
                0,
                "expand_multi_placeholders: the run bound to '" + _bad_key +
                "' does not fit the header cells it must fill.  Relax this "
                "with a placeholder_fit policy - truncate (drop a surplus), "
                "pad (fill a shortfall), or lenient (either).");
        }
    }

    for (std::size_t _r = 0; _r < _model.rows(); ++_r)
    {
        std::string _bad_key;

        if (!internal::expand_run_row(_model,
                                      _out,
                                      _bindings,
                                      _fit,
                                      _syntax,
                                      _r,
                                      _bad_key))
        {
            return result_type::make_error(
                parse::DParseStatusMalformed,
                0,
                "expand_multi_placeholders: the run bound to '" + _bad_key +
                "' does not fit the cells it must fill.  Relax this with a "
                "placeholder_fit policy - truncate (drop a surplus), pad "
                "(fill a shortfall), or lenient (either).");
        }
    }

    return result_type::make_ok(_out);
}


//==============================================================================
// 5.  interpolate_cells
//==============================================================================

// interpolate_cells
//   function: resolve the {key} placeholders in every cell. Not a
// re-implementation: each cell's text is handed to interpolate.hpp's engine
// (DBraceScanner over the cell, the caller's resolver, a string sink), so the
// table surface inherits that module's whole vocabulary - inline bindings, a
// callable lookup, chained frames, predicate-gated frames, recursive expansion
// - for free, and behaves identically to every other interpolated text in the
// framework. In particular a MISS LEAVES THE PLACEHOLDER STANDING, so a table
// may be filled in passes.
//
//   The cover is preserved: a merged cell's one value is interpolated once, at
// its anchor, which is the only place it lives.
//
// Example:
//   auto r = interpolate_cells(m, bindings<char>({{"who", "world"}}));
//   // a cell reading "hello {who}" now reads "hello world"
template<typename Cell,
         typename Metadata,
         typename Resolver>
D_NODISCARD
DTableModelValue<Cell, Metadata>
interpolate_cells(
    const DTableModelValue<Cell, Metadata>& _model,
    const Resolver&                         _resolver
)
{
    DTableModelValue<Cell, Metadata> _out(_model.rows(),
                                          _model.cols());

    _out.metadata() = _model.metadata();

    // carry the cover across: interpolation rewrites text, never structure
    const DRuntimeLayout::merge_store& _merges = _model.layout().merges();

    for (std::size_t _i = 0; _i < _merges.size(); ++_i)
    {
        const DRegionValue& _m = _merges[_i];

        _out.layout().add_merge(_m.m_row0,
                                _m.m_col0,
                                _m.m_rows,
                                _m.m_cols);
    }

    // every atomic cell's text through the engine
    for (std::size_t _r = 0; _r < _model.rows(); ++_r)
    {
        for (std::size_t _c = 0; _c < _model.cols(); ++_c)
        {
            const Cell& _text = _model.raw_at(_r,
                                              _c);

            std::string _rendered;

            DInterpStringSink<char> _sink(_rendered);

            interpolate_into(_sink,
                             DBraceScanner<char>(std::string_view(_text)),
                             _resolver);

            _out.set(_r,
                     _c,
                     _rendered);
        }
    }

    return _out;
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // floor, for now; D_CFG_TABLE_TEMPLATE


#endif  // DJINTERP_CONTAINER_TABLE_TEMPLATE_HPP
