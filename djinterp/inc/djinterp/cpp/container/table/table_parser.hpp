/*******************************************************************************
* djinterp [container]                                          table_parser.hpp
*
* The text DSL: a table read from a grid whose alignment carries spans.
*   The text DSL - the front end that reads a table written as a grid, and the
* parse leg of the prism (ch-parsing.tex). Its opposite leg, render, lives on
* the model (table_model.hpp), and the two are inverse on the recognised
* language:
*       parse(render(m)) = m    (a model survives being written down)
*       render(parse(s)) = s    for every s the grammar accepts
*   That pair is the whole point. table_builder folds C++ types into a
* table_model; this folds text into the same table_model; so anything
* expressible in one front end is expressible in the other, not by parallel
* maintenance but because both name one carrier and the text leg is invertible.
*   Alignment carries the spans. A merged cell is not announced in the text - it
* is seen. Its span is read from where the delimiters fall:
*         |     |   something   |  something else |     <- 3 cells
*         | foo | bar  | alpha  | beta  | gamma   |     <- 5 cells
*         |---------------------------------------|     <- the header separator
*         | 1   | 2    | 3      | 4     | 5       |
*   "something" spans bar and alpha because it covers their columns. So the
* parse is: collect every line's delimiter offsets; take the finest line's
* offsets as the column boundaries; then a cell running from one delimiter to
* the next spans however many boundaries it covers. A cell that covers no
* interior boundary is atomic; one that covers k of them is a merge of k+1
* columns, registered in the model's cover Gamma at its anchor - the lex-least
* position it covers.
*   The separator names the header block: the rows above it are header levels
* (which stack, outermost first, and may group - an outer label spanning the
* finer ones beneath), the rows below are the body. With no separator the whole
* grid is body.
*   Strictness is the option surface's (table_options.hpp). A row whose cells do
* not cover the boundaries exactly is an error under `exact`, tolerated under
* truncate / pad / lenient, in the direction each names.
*   Portability. C++11 baseline. Built on parse.hpp's DParseState / DParseResult
* / DParseError vocabulary (which lives in djinterp::parse, hence the parse::
* qualification throughout), so a failure reports the offset and a message like
* any other parse in the framework.
*
* HOW TO USE
* ----------
*   Include it and call parse_table_text(text) (or parse_table with a parse
* state) for a model; a failure reports its offset and a message.
*
* OPTIONS
* -------
*   DParseGridOptions chooses the delimiter, the separator fill, the cell-count
* strictness, trimming, and whether blank lines are skipped; it is in a header
* of its own, table_parser_options.hpp, which this one includes.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_PARSER (cfg_table.h) compiles this layer, and its dialect
* characters and default grades come from there; below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/table/table_parser.hpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DGridLine
    ---------
2.  SCANNING
    --------
3.  BOUNDARIES
    ----------
4.  parse_table
    -----------
5.  round_trip
    ----------
*/

#ifndef DJINTERP_CONTAINER_TABLE_PARSER_HPP
#define DJINTERP_CONTAINER_TABLE_PARSER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
// config
#include "../../../config/cpp/container/table/cfg_table.h"  // D_INTERNAL_TABLE_PARSER
// and empty, too, when D_CFG_TABLE_PARSER compiles this layer out
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) &&                                     \
      (D_INTERNAL_TABLE_PARSER) )

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"                    // framework root
#include "../../../modules/parse/cpp/parse.hpp"  // DParseState, DParseResult,
                                                 // DParseError, DParseStatus +
                                                 // DParseStatus* codes
#include "./table_model.hpp"                     // DTableModelValue, render,
                                                 // DRenderOptions
#include "./table_options.hpp"                   // the strictness vocabulary
#include "./table_parser_options.hpp"            // DParseGridOptions


NS_DJINTERP


//==============================================================================
// 1.  DGridLine
//==============================================================================

// DGridLine
//   struct: one scanned line of the grid - where its delimiters fell and what
// lay between them. The delimiter OFFSETS are the load-bearing part: they are
// what the spans are read from.
struct DGridLine
{
    std::vector<std::size_t> m_delimiters;   // the delimiter column offsets
    std::vector<std::string> m_cells;        // the text between them
    std::size_t              m_line_offset;  // the line's start in the input
    bool                     m_is_separator; // a rule line, not a row

    DGridLine()
        : m_delimiters(),
          m_cells(),
          m_line_offset(0),
          m_is_separator(false)
    {}

    // cell_count - the cells the line carries (one fewer than its delimiters).
    D_NODISCARD
    std::size_t cell_count() const
    {
        return m_cells.size();
    }
};


//==============================================================================
// 2.  SCANNING
//==============================================================================

NS_INTERNAL

    // is_space
    //   function: the trimmable characters of the text surface.
    inline
    bool
    grid_is_space(
        char _c
    )
    {
        return ( (_c == ' ')   ||
                 (_c == '\t')  ||
                 (_c == '\r')  ||
                 (_c == '\n') );
    }

    // grid_trim
    //   function: _text without its leading and trailing whitespace.
    inline
    std::string
    grid_trim(
        const std::string& _text
    )
    {
        std::size_t _b = 0;
        std::size_t _e = _text.size();

        while ( (_b < _e) &&
                (grid_is_space(_text[_b])) )
        {
            ++_b;
        }

        while ( (_e > _b) &&
                (grid_is_space(_text[_e - 1])) )
        {
            --_e;
        }

        return _text.substr(_b,
                            _e - _b);
    }

    // looks_like_separator
    //   function: whether a line is a RULE - delimiters and fill only, with
    // at least one fill character. This is what marks the rows above it as
    // headers.
    inline
    bool
    looks_like_separator(
        const std::string&       _line,
        const DParseGridOptions& _opts
    )
    {
        bool _saw_fill = false;

        for (std::size_t _i = 0; _i < _line.size(); ++_i)
        {
            const char _c = _line[_i];

            if (_c == _opts.m_separator_fill)
            {
                _saw_fill = true;

                continue;
            }

            // anything that is not a delimiter or trimmable is real content
            if ( (_c != _opts.m_delimiter) &&
                 (!grid_is_space(_c)) )
            {
                return false;
            }
        }

        return _saw_fill;
    }

NS_END  // internal

// scan_line
//   function: one line of the grid - its delimiter offsets and the text
// between them. The offsets are recorded RELATIVE TO THE LINE, which is the
// coordinate the spans are read in.
D_NODISCARD inline
DGridLine
scan_line(
    const std::string&       _line,
    std::size_t              _line_offset,
    const DParseGridOptions& _opts = DParseGridOptions()
)
{
    DGridLine _g;

    _g.m_line_offset  = _line_offset;
    _g.m_is_separator = internal::looks_like_separator(_line,
                                                       _opts);

    // record every delimiter's column
    for (std::size_t _i = 0; _i < _line.size(); ++_i)
    {
        if (_line[_i] == _opts.m_delimiter)
        {
            _g.m_delimiters.push_back(_i);
        }
    }

    // the text between consecutive delimiters is a cell
    for (std::size_t _i = 0; (_i + 1) < _g.m_delimiters.size(); ++_i)
    {
        const std::size_t _b = _g.m_delimiters[_i] + 1;
        const std::size_t _e = _g.m_delimiters[_i + 1];

        std::string _text = _line.substr(_b,
                                         _e - _b);

        if (_opts.m_trim == DTrimPolicy::trim)
        {
            _text = internal::grid_trim(_text);
        }

        _g.m_cells.push_back(_text);
    }

    return _g;
}

// scan_grid
//   function: the input's lines, scanned. Blank lines are skipped when the
// dialect says so; every other line becomes a DGridLine, separator or not.
D_NODISCARD inline
std::vector<DGridLine>
scan_grid(
    parse::DParseState<char>& _state,
    const DParseGridOptions&  _opts = DParseGridOptions()
)
{
    std::vector<DGridLine> _lines;

    // walk the residual Σ*, a line at a time, advancing the state as we go
    while (!_state.at_end())
    {
        const std::size_t _begin = _state.m_offset;

        std::string _line;

        while ( (!_state.at_end()) &&
                (*_state.current() != '\n') )
        {
            _line.push_back(*_state.current());
            _state.advance(1);
        }

        // consume the newline itself
        if (!_state.at_end())
        {
            _state.advance(1);
        }

        const std::string _trimmed = internal::grid_trim(_line);

        // a blank line carries no row
        if (_trimmed.empty())
        {
            if (_opts.m_skip_blank)
            {
                continue;
            }
        }

        const DGridLine _g = scan_line(_line,
                                       _begin,
                                       _opts);

        // a line with no delimiters is not part of the grid
        if (_g.m_delimiters.size() < 2)
        {
            continue;
        }

        _lines.push_back(_g);
    }

    return _lines;
}


//==============================================================================
// 3.  BOUNDARIES
//==============================================================================

// column_boundaries
//   function: the grid's column boundaries - the delimiter offsets of its
// FINEST line, the one that resolves the most columns. Every other line's
// cells are read against these: a cell that covers interior boundaries is a
// merge of the columns they separate.
//
//   The finest line is the right reference because a merge can only ever be
// COARSER than the atomic grid; no line can resolve more columns than the
// atomic table has. Separator lines are ignored - a rule resolves nothing.
D_NODISCARD inline
std::vector<std::size_t>
column_boundaries(
    const std::vector<DGridLine>& _lines
)
{
    std::vector<std::size_t> _best;

    for (std::size_t _i = 0; _i < _lines.size(); ++_i)
    {
        if (_lines[_i].m_is_separator)
        {
            continue;
        }

        if (_lines[_i].m_delimiters.size() > _best.size())
        {
            _best = _lines[_i].m_delimiters;
        }
    }

    return _best;
}

// span_of
//   function: how many columns a cell running from delimiter offset _begin to
// _end covers - one, plus every INTERIOR boundary it swallows. This is the
// whole span inference: an atomic cell covers no interior boundary; a cell
// covering k of them merges k+1 columns.
D_NODISCARD inline
std::size_t
span_of(
    const std::vector<std::size_t>& _boundaries,
    std::size_t                     _begin,
    std::size_t                     _end
)
{
    std::size_t _covered = 0;

    for (std::size_t _i = 0; _i < _boundaries.size(); ++_i)
    {
        // strictly interior to the cell: a boundary the cell has swallowed
        if ( (_boundaries[_i] > _begin) &&
             (_boundaries[_i] < _end) )
        {
            ++_covered;
        }
    }

    return (_covered + 1);
}

// grid_width
//   function: the atomic column count the boundaries resolve.
D_NODISCARD inline
std::size_t
grid_width(
    const std::vector<std::size_t>& _boundaries
)
{
    return (_boundaries.size() > 0) ? (_boundaries.size() - 1) : 0;
}


//==============================================================================
// 4.  parse_table
//==============================================================================

NS_INTERNAL

    // row_span_ok
    //   function: whether a row covering _covered of _required columns is
    // admissible under _s - the runtime twin of table_builder's row_width_ok,
    // so the two front ends enforce one rule.
    inline
    bool
    row_span_ok(
        DTableStrictness _s,
        std::size_t      _covered,
        std::size_t      _required
    )
    {
        return ( (_s == DTableStrictness::exact)    ? (_covered == _required)
               : (_s == DTableStrictness::truncate) ? (_covered >= _required)
               : (_s == DTableStrictness::pad)      ? (_covered <= _required)
               :                                      true );
    }

    // fill_row
    //   function: lay one scanned line's cells onto row _r of the model,
    // reading each cell's span off the boundaries and registering a merge for
    // any cell that covers more than one column. Returns the columns the row
    // covered.
    template<typename Cell,
             typename Metadata>
    inline
    std::size_t
    fill_row(
        DTableModelValue<Cell, Metadata>& _model,
        const DGridLine&                  _line,
        const std::vector<std::size_t>&   _boundaries,
        std::size_t                       _r
    )
    {
        const std::size_t _width = grid_width(_boundaries);

        std::size_t _c = 0;

        for (std::size_t _i = 0; _i < _line.m_cells.size(); ++_i)
        {
            if (_c >= _width)
            {
                break;
            }

            const std::size_t _span = span_of(_boundaries,
                                              _line.m_delimiters[_i],
                                              _line.m_delimiters[_i + 1]);

            // never let a span run past the grid
            const std::size_t _fit =
                ((_c + _span) > _width) ? (_width - _c) : _span;

            // a cell covering more than one column IS a merge; it is written
            // once, at its anchor, and the covered positions defer to it
            if (_fit > 1)
            {
                _model.merge(_r,
                             _c,
                             1,
                             _fit,
                             _line.m_cells[_i]);
            }
            else
            {
                _model.set(_r,
                           _c,
                           _line.m_cells[_i]);
            }

            _c += _fit;
        }

        return _c;
    }

    // header_level_of
    //   function: one scanned line as a header LEVEL - each cell a labelled,
    // spannable header_cell, its span read off the boundaries exactly as a
    // body cell's is. This is what makes a grouped header ("coordinate" over
    // x, y, z) survive the round trip.
    inline
    DHeaderLevel<std::string>
    header_level_of(
        const DGridLine&                _line,
        const std::vector<std::size_t>& _boundaries
    )
    {
        DHeaderLevel<std::string> _level;

        const std::size_t _width = grid_width(_boundaries);

        std::size_t _c = 0;

        for (std::size_t _i = 0; _i < _line.m_cells.size(); ++_i)
        {
            if (_c >= _width)
            {
                break;
            }

            const std::size_t _span = span_of(_boundaries,
                                              _line.m_delimiters[_i],
                                              _line.m_delimiters[_i + 1]);

            const std::size_t _fit =
                ((_c + _span) > _width) ? (_width - _c) : _span;

            _level.push_back(DHeaderCell<std::string>(_line.m_cells[_i],
                                                      _fit));

            _c += _fit;
        }

        return _level;
    }

    // separator_row
    //   function: the first separator line's place, or the count of the lines
    // where a grid has none.
    inline
    std::size_t
    separator_row(
        const std::vector<DGridLine>& _lines
    )
    {
        std::size_t _at = 0;

        while ( (_at < _lines.size()) &&
                (!_lines[_at].m_is_separator) )
        {
            ++_at;
        }

        return _at;
    }

NS_END  // internal

// parse_table
//   function: text -> the model. The PARSE leg: scan the grid, take the finest
// line's delimiters as the column boundaries, read every other line's spans
// against them, and fill a DTableModelValue - the same carrier table_builder
// folds a type declaration into.
//
//   The rows above a separator become the column-header stack (outermost
// first); the rows below become the body. A cell spanning several columns
// becomes a merge in the model's cover, anchored where it starts.
//
// Example:
//   parse::DParseState<char> st(text.data(), text.size());
//   parse::DParseResult<DTableModelValue<>> r = parse_table(st);
//   if (r.ok()) { const auto& m = r.value(); ... }
template<typename Cell     = std::string,
         typename Metadata = DTableMetadata<>>
D_NODISCARD
parse::DParseResult<DTableModelValue<Cell, Metadata>>
parse_table(
    parse::DParseState<char>& _state,
    const DParseGridOptions&  _opts = DParseGridOptions()
)
{
    using model_type  = DTableModelValue<Cell, Metadata>;
    using result_type = parse::DParseResult<model_type>;

    const std::size_t _origin = _state.m_offset;

    const std::vector<DGridLine> _lines = scan_grid(_state,
                                                    _opts);

    // a grid needs at least one delimited line
    if (_lines.empty())
    {
        return result_type::make_error(
            parse::DParseStatusMalformed,
            _origin,
            "parse_table: no delimited line found - a table is a grid of rows "
            "bounded by the cell delimiter.");
    }

    const std::vector<std::size_t> _bounds = column_boundaries(_lines);
    const std::size_t              _width  = grid_width(_bounds);

    if (_width == 0)
    {
        return result_type::make_error(
            parse::DParseStatusMalformed,
            _origin,
            "parse_table: the grid resolves no columns - a row needs at least "
            "two delimiters to bound one cell.");
    }

    // the separator splits the header block from the body
    const std::size_t _sep         = internal::separator_row(_lines);
    const bool        _has_headers = (_sep < _lines.size());

    // the body is everything after the separator, or the whole grid without one
    std::vector<const DGridLine*> _body;

    for (std::size_t _i = (_has_headers ? (_sep + 1) : 0);
         _i < _lines.size();
         ++_i)
    {
        // a later rule line is not a row
        if (_lines[_i].m_is_separator)
        {
            continue;
        }

        _body.push_back(&_lines[_i]);
    }

    model_type _model(_body.size(),
                      _width);

    // 1. the body: every row's spans read off the boundaries
    for (std::size_t _r = 0; _r < _body.size(); ++_r)
    {
        const std::size_t _covered = internal::fill_row(_model,
                                                        *_body[_r],
                                                        _bounds,
                                                        _r);

        // the cell_count policy, applied
        if (!internal::row_span_ok(_opts.m_cell_count,
                                   _covered,
                                   _width))
        {
            return result_type::make_error(
                parse::DParseStatusMalformed,
                _body[_r]->m_line_offset,
                "parse_table: a row does not cover the table's columns.  Its "
                "cells' spans must total the grid's width; relax this with a "
                "cell_count policy (truncate / pad / lenient).");
        }
    }

    // 2. the header block: each line above the separator is a level, outermost
    //    first, its groupings read the same way the body's merges are
    if ( (_has_headers) &&
         (_sep > 0) )
    {
        DHeaderStack<std::string> _stack;

        for (std::size_t _i = 0; _i < _sep; ++_i)
        {
            _stack.push_back(internal::header_level_of(*(&_lines[_i]),
                                                       _bounds));
        }

        _model.metadata().set_column_headers(_stack);
    }

    return result_type::make_ok(_model);
}

// parse_table_text
//   function: parse_table over a std::string - the convenience face, for when
// there is no residual to thread.
template<typename Cell     = std::string,
         typename Metadata = DTableMetadata<>>
D_NODISCARD
parse::DParseResult<DTableModelValue<Cell, Metadata>>
parse_table_text(
    const std::string&       _text,
    const DParseGridOptions& _opts = DParseGridOptions()
)
{
    parse::DParseState<char> _state(_text.data(),
                                    _text.size());

    return parse_table<Cell, Metadata>(_state,
                                       _opts);
}


//==============================================================================
// 5.  round_trip
//==============================================================================
//   The prism laws, as things a caller (or a test) can actually check. They are
// the reason the two front ends are one DSL rather than two that happen to
// agree.

// renders_to_same_text
//   function: render . parse = id, at _text - the law that says the text
// surface loses nothing. True when _text is canonical (as render writes it); a
// grid that is merely EQUIVALENT (differently padded) parses to the same model
// but renders to the canonical spelling, which is the point of a canonical
// form.
D_NODISCARD inline
bool
renders_to_same_text(
    const std::string&       _text,
    const DParseGridOptions& _opts = DParseGridOptions()
)
{
    parse::DParseResult<DTableModelValue<>> _r = parse_table_text<>(_text,
                                                                    _opts);

    if (!_r.ok())
    {
        return false;
    }

    return (render(_r.value()) == _text);
}

// models_equal
//   function: whether two runtime models agree - same domain, same cover, and
// the same value at every position READ THROUGH the overlay (so two models that
// differ only in the dead storage under a merge still agree, as they should: a
// covered position has no value of its own).
template<typename Cell,
         typename Metadata>
D_NODISCARD
bool
models_equal(
    const DTableModelValue<Cell, Metadata>& _a,
    const DTableModelValue<Cell, Metadata>& _b
)
{
    if ( (_a.rows() != _b.rows()) ||
         (_a.cols() != _b.cols()) )
    {
        return false;
    }

    if (_a.layout().merge_count() != _b.layout().merge_count())
    {
        return false;
    }

    for (std::size_t _r = 0; _r < _a.rows(); ++_r)
    {
        for (std::size_t _c = 0; _c < _a.cols(); ++_c)
        {
            // the cover must agree position by position ...
            const DRegionValue _oa = _a.layout().owner_of(_r,
                                                          _c);
            const DRegionValue _ob = _b.layout().owner_of(_r,
                                                          _c);

            if ( (_oa.m_row0 != _ob.m_row0)  ||
                 (_oa.m_col0 != _ob.m_col0)  ||
                 (_oa.m_rows != _ob.m_rows)  ||
                 (_oa.m_cols != _ob.m_cols) )
            {
                return false;
            }

            // ... and so must the value each position reports
            if (!(_a.at(_r,
                        _c) == _b.at(_r,
                                     _c)))
            {
                return false;
            }
        }
    }

    return true;
}

// survives_round_trip
//   function: parse . render = id, at _model - the law that says a model can
// be written down and read back unchanged. The direction that matters for the
// two front ends: a model table_builder folds from types renders to text that
// parses back to the same model.
template<typename Cell,
         typename Metadata>
D_NODISCARD
bool
survives_round_trip(
    const DTableModelValue<Cell, Metadata>& _model,
    const DParseGridOptions&                _opts = DParseGridOptions()
)
{
    const std::string _text = render(_model);

    parse::DParseState<char> _state(_text.data(),
                                    _text.size());

    parse::DParseResult<DTableModelValue<Cell, Metadata>> _r =
        parse_table<Cell, Metadata>(_state,
                                    _opts);

    if (!_r.ok())
    {
        return false;
    }

    return models_equal(_model,
                        _r.value());
}

NS_END  // djinterp

#endif  // floor, for now; D_CFG_TABLE_PARSER


#endif  // DJINTERP_CONTAINER_TABLE_PARSER_HPP
