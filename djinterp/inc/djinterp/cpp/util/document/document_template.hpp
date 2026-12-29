/*******************************************************************************
* djinterp [utility]                                       document_template.hpp
*
* The foundational templating module: a declarative document skeleton with named
* slots, bound to data at render time and emitted through any DDocumentRenderer.
*
*   Why it is not a PDF module. The old DPdfTemplate conflated four jobs: flow
* layout, token substitution, a named style registry, and an element list.
* Layout now belongs to DPdfCanvas, which measures with real font metrics and
* owns the cursor - so what remained in DPdfTemplate was never PDF-specific at
* all. Substitution, styles-by-name and an element list are document concerns.
* Lifting them here makes one template render as monospace, Markdown, XML, HTML
* and PDF, and leaves exactly one layout engine in the PDF layer instead of two.
*
*   What a template is. A sequence of elements. Every text field is a
* DTextTemplate, so `{title}` and `{run.total}` interpolate from a binding
* environment at render time. An element carries a style name, which becomes a
* `style` hint - so a dialect that has a style registry (PDF's DCanvasStyle,
* HTML's class) resolves it and one that does not simply drops it. That is the
* whole of how one skeleton serves five dialects.
*
*   What makes it a template rather than a form: the repeat element. It binds a
* sequence by name and emits its children once per item, with each item's fields
* scoped under the loop variable - so a table of N rows, a section per module,
* or a card per test are all one declaration rather than a hand-written loop.
* Without repetition a "template" is only a document with holes.
*
*   What it does not do. It does not lay out: no cursor, no pagination, no
* measurement. It emits semantic calls and the renderer decides realisation. It
* does not own a style registry either - it names styles; the renderer binds
* them. Both were DPdfTemplate's, and both were the reason it could serve only
* one back end.
*
*   Portability. C++11 baseline (DDocumentRenderer's floor). The binding
* environment is a std::function, matching the rest of the document stack.
*
* HOW TO USE
* ----------
*   Declare the elements, bind values in a context, and render through any
* renderer:
*
*     DDocumentTemplate t;
*
*     t.add(tmpl_heading(1, "{report.title}"))
*      .add(tmpl_paragraph("{report.summary}"));
*     DTemplateContext ctx;
*
*     ctx.values = map_bindings({ { "report.title", "Nightly" },
*                                 { "report.summary", "ok" } });
*     DPlainDocumentRenderer out;
*     render_template(t, ctx, out);
*
* OPTIONS
* -------
*   The bindings, sequences and slots of the context, at each render; the
* renderer, which chooses the dialect.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/document/document_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BINDINGS
    --------
2.  ELEMENTS (DTemplateElement)
    ---------------------------
3.  THE TEMPLATE (DDocumentTemplate)
    --------------------------------
    1.  Builders - the declarative face
4.  RENDERING (render_template)
    ---------------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATE_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <map>         // std::map
#include <string>      // std::string
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp
#include "../../djinterp.hpp"                   // framework root
#include "../../text/text_template.hpp"  // DTextTemplate (the token layer)
#include "./templates/document_attributes.hpp"  // DDocAttributes, doc_attr_*
#include "./templates/document_renderer.hpp"    // DDocumentRenderer


NS_DJINTERP


//==============================================================================
// 1.  BINDINGS
//==============================================================================

// DBindingEnv
//   type: name -> value.  A callable rather than a container so a caller may
// project straight out of a live model (a report, an option set, a row) without
// first flattening it into a map.  An unbound name yields the empty string,
// which is what DTextTemplate's own lookup contract expects, so a partially
// bound template renders rather than failing.
using DBindingEnv = std::function<std::string(const std::string&)>;

/**
 * @brief Makes a binding environment over a flat map: the simple case, for data
 *        already assembled.
 *
 * @param[in] _values  the names and their values, taken over.
 * @return the environment.
 */
D_NODISCARD inline
DBindingEnv
map_bindings(
    std::map<std::string, std::string> _values
)
{
    const std::map<std::string, std::string> _owned = std::move(_values);

    return DBindingEnv(
        [_owned](const std::string& _key) -> std::string
        {
            std::map<std::string, std::string>::const_iterator _it =
                _owned.find(_key);

            // an unbound name interpolates as empty, never as an error
            if (_it == _owned.end())
            {
                return std::string();
            }

            return _it->second;
        });
}

/**
 * @brief Makes an environment in which an inner one shadows an outer one under
 *        a prefix: how a repeat block exposes an item's fields.
 *
 * @note A lookup of "<scope>.<field>" is answered by `_inner` with "<field>";
 *       everything else falls through to `_outer`. Nested repeats nest their
 *       scopes.
 *
 * @param[in] _scope  the prefix.
 * @param[in] _inner  the item's environment.
 * @param[in] _outer  the environment around it.
 * @return the environment.
 */
D_NODISCARD inline
DBindingEnv
scoped_bindings(
    const std::string& _scope,
    DBindingEnv        _inner,
    DBindingEnv        _outer
)
{
    const std::string _prefix = _scope + ".";

    return DBindingEnv(
        [_prefix, _inner, _outer](const std::string& _key) -> std::string
        {
            // inside the scope: strip the prefix and ask the inner env
            if ( (_key.size() > _prefix.size()) &&
                 (_key.compare(0,
                               _prefix.size(),
                               _prefix) == 0) )
            {
                return _inner ? _inner(_key.substr(_prefix.size()))
                              : std::string();
            }

            return _outer ? _outer(_key) : std::string();
        });
}

// DSequenceEnv
//   type: a bound sequence - how many items, and a DBindingEnv for the _i-th.
// This is the shape a repeat element consumes.  A caller supplies it directly
// from its own model; nothing is copied into the template.
struct DSequenceEnv
{
    // count
    //   how many items the sequence yields.
    std::function<std::size_t()> count;

    // at
    //   the bindings for item _i.  Called count() times, in order.
    std::function<DBindingEnv(std::size_t)> at;

    /**
     * @brief Constructs an empty sequence: no count, no items.
     */
    DSequenceEnv()
        : count(),
          at()
    {}

    /**
     * @brief Constructs a sequence from its count and its items.
     *
     * @param[in] _count  how many items there are.
     * @param[in] _at     each item's environment, by index.
     */
    DSequenceEnv(
        std::function<std::size_t()>            _count,
        std::function<DBindingEnv(std::size_t)> _at
    )
        : count(std::move(_count)),
          at(std::move(_at))
    {}
};

// DSequenceLookup
//   type: sequence NAME -> the bound sequence.  A template names the sequences
// it repeats over; the caller resolves them, exactly as DBindingEnv resolves
// scalars.
using DSequenceLookup = std::function<DSequenceEnv(const std::string&)>;


//==============================================================================
// 2.  ELEMENTS (DTemplateElement)
//==============================================================================

// DElementKind
//   enum: what an element emits.  Deliberately the DDocumentRenderer verb set
// plus `repeat` and `slot` - a template can say anything a renderer can hear,
// and nothing it cannot.
enum class DElementKind
{
    heading,
    paragraph,
    key_value,
    rule,
    space,
    page_break,
    list,          // children are its items
    table,         // children supply the columns; `sequence` supplies the rows
    repeat,        // children, once per item of `sequence`
    slot           // a named hole, filled by a caller-supplied emitter
};

// DTemplateElement
//   struct: one element of a skeleton.  `text` / `secondary` are token-bearing
// sources (interpolated at render time); `style` names a style the renderer may
// resolve; `children` nest; `sequence` names the sequence a repeat or table
// iterates.  Fields not meaningful for a kind are simply unused - which keeps
// one flat type rather than a variant hierarchy over ten shapes.
struct DTemplateElement
{
    DElementKind             kind;

    // text / secondary
    //   token-bearing sources.  `secondary` is the value half of a key_value,
    // and unused elsewhere.
    std::string              text;
    std::string              secondary;

    // style
    //   the style NAME emitted as a `style` hint.  Empty means unstyled.
    std::string              style;

    // level
    //   heading depth; ignored by other kinds.
    std::size_t              level;

    // amount
    //   vertical space in points; ignored by other kinds.
    double                   amount;

    // ordered
    //   whether a list is ordered.
    bool                     ordered;

    // sequence
    //   the sequence a repeat iterates, or a table draws its rows from.
    std::string              sequence;

    // scope
    //   the loop variable a repeat binds its items under.  Empty defaults to
    // the sequence name.
    std::string              scope;

    // attrs
    //   literal hints merged into every emission of this element - alignment,
    // colour, width.  Not token-bearing: hints are structure, not content.
    DDocAttributes           attrs;

    std::vector<DTemplateElement> children;

    /**
     * @brief Constructs a level-1 paragraph element with nothing in it.
     */
    DTemplateElement()
        : kind(DElementKind::paragraph),
          text(),
          secondary(),
          style(),
          level(std::size_t(1)),
          amount(6.0),
          ordered(false),
          sequence(),
          scope(),
          attrs(),
          children()
    {}
};


//==============================================================================
// 3.  THE TEMPLATE (DDocumentTemplate)
//==============================================================================

// DDocumentTemplate
//   class: the skeleton - an element sequence plus the document's own frame
// hints.  Built once and rendered many times against different bindings, which
// is the whole point of holding it as data rather than as code.
class DDocumentTemplate
{
public:
    using element_list = std::vector<DTemplateElement>;

    /**
     * @brief Constructs an empty template, with no elements and no frame hints.
     */
    DDocumentTemplate()
        : m_elements(),
          m_frame()
    {}

    /**
     * @brief Appends one element.
     *
     * @param[in] _element  the element.
     * @return this template, for chaining.
     */
    DDocumentTemplate& add(
        const DTemplateElement& _element
    )
    {
        m_elements.push_back(_element);

        return (*this);
    }

    /**
     * @brief Gives the hints handed to begin_document: a title, a class, a page
     *        size's name.
     *
     * @note A token in a frame value is not interpolated: the frame is
     *       structure.
     *
     * @return the hints.
     */
    D_NODISCARD
    DDocAttributes& frame() D_NOEXCEPT
    {
        return m_frame;
    }

    /**
     * @brief Gives the hints handed to begin_document, read-only.
     *
     * @return the hints.
     */
    D_NODISCARD
    const DDocAttributes& frame() const D_NOEXCEPT
    {
        return m_frame;
    }

    /**
     * @brief Gives the template's elements, read-only.
     *
     * @return the elements, in order.
     */
    D_NODISCARD
    const element_list& elements() const D_NOEXCEPT
    {
        return m_elements;
    }

    /**
     * @brief Gives the template's elements.
     *
     * @return the elements, in order.
     */
    D_NODISCARD
    element_list& elements() D_NOEXCEPT
    {
        return m_elements;
    }

private:
    element_list   m_elements;
    DDocAttributes m_frame;
};

// 3.1    Builders - the declarative face
//------------------------------------------------------------------------------
// tmpl_heading / tmpl_paragraph / tmpl_key_value / ...
//   functions: one per element kind, so a skeleton reads as a declaration
// rather than as struct assignment.  Every `_text` argument is token-bearing.

/**
 * @brief Builds a heading element.
 *
 * @param[in] _level  the level, 1 for the outermost.
 * @param[in] _text   the title; may carry tokens.
 * @param[in] _style  the style's name; empty for none.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_heading(
    std::size_t        _level,
    const std::string& _text,
    const std::string& _style = std::string()
)
{
    DTemplateElement _e;

    _e.kind  = DElementKind::heading;
    _e.level = _level;
    _e.text  = _text;
    _e.style = _style;

    return _e;
}

/**
 * @brief Builds a paragraph element.
 *
 * @param[in] _text   the text; may carry tokens.
 * @param[in] _style  the style's name; empty for none.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_paragraph(
    const std::string& _text,
    const std::string& _style = std::string()
)
{
    DTemplateElement _e;

    _e.kind  = DElementKind::paragraph;
    _e.text  = _text;
    _e.style = _style;

    return _e;
}

/**
 * @brief Builds a key-value element.
 *
 * @param[in] _key    the label; may carry tokens.
 * @param[in] _value  the value; may carry tokens.
 * @param[in] _style  the style's name; empty for none.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_key_value(
    const std::string& _key,
    const std::string& _value,
    const std::string& _style = std::string()
)
{
    DTemplateElement _e;

    _e.kind      = DElementKind::key_value;
    _e.text      = _key;
    _e.secondary = _value;
    _e.style     = _style;

    return _e;
}

/**
 * @brief Builds a rule element.
 *
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_rule()
{
    DTemplateElement _e;

    _e.kind = DElementKind::rule;

    return _e;
}

/**
 * @brief Builds a vertical space element.
 *
 * @param[in] _amount  how much, in points or the dialect's own unit.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_space(
    double _amount = 6.0
)
{
    DTemplateElement _e;

    _e.kind   = DElementKind::space;
    _e.amount = _amount;

    return _e;
}

/**
 * @brief Builds a page break element.
 *
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_page_break()
{
    DTemplateElement _e;

    _e.kind = DElementKind::page_break;

    return _e;
}

/**
 * @brief Builds a list element.
 *
 * @param[in] _ordered  true for a numbered list.
 * @param[in] _items    the items, each an element whose text may carry tokens.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_list(
    bool                                 _ordered,
    const std::vector<DTemplateElement>& _items
)
{
    DTemplateElement _e;

    _e.kind     = DElementKind::list;
    _e.ordered  = _ordered;
    _e.children = _items;

    return _e;
}

/**
 * @brief Builds an element that emits its children once for each item of a
 *        sequence, each item's fields reachable as `<scope>.<field>`.
 *
 * @param[in] _sequence  the sequence's name.
 * @param[in] _children  the children.
 * @param[in] _scope     the scope's name; the sequence's name where empty, so
 *                       repeat("modules", ...) exposes {modules.name}.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_repeat(
    const std::string&                   _sequence,
    const std::vector<DTemplateElement>& _children,
    const std::string&                   _scope = std::string()
)
{
    DTemplateElement _e;

    _e.kind     = DElementKind::repeat;
    _e.sequence = _sequence;
    _e.scope    = _scope.empty() ? _sequence : _scope;
    _e.children = _children;

    return _e;
}

/**
 * @brief Builds a table whose columns are declared once and whose rows come
 *        from a sequence, each cell its column's source interpolated in its
 *        row's scope.
 *
 * @param[in] _sequence  the sequence's name.
 * @param[in] _columns   the columns, from tmpl_column.
 * @param[in] _scope     the scope's name; the sequence's name where empty.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_table(
    const std::string&                   _sequence,
    const std::vector<DTemplateElement>& _columns,
    const std::string&                   _scope = std::string()
)
{
    DTemplateElement _e;

    _e.kind     = DElementKind::table;
    _e.sequence = _sequence;
    _e.scope    = _scope.empty() ? _sequence : _scope;
    _e.children = _columns;

    return _e;
}

/**
 * @brief Builds one column of a tmpl_table.
 *
 * @param[in] _header  the header's text; may carry tokens.
 * @param[in] _cell    the cell's source, evaluated for each row.
 * @param[in] _align   the column's alignment.
 * @param[in] _style   the style's name; empty for none.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_column(
    const std::string& _header,
    const std::string& _cell,
    DTextAlignment     _align = DTextAlignment::left,
    const std::string& _style = std::string()
)
{
    DTemplateElement _e;

    _e.kind      = DElementKind::paragraph;   // a column is not itself emitted
    _e.text      = _header;
    _e.secondary = _cell;
    _e.style     = _style;

    _e.attrs.set(doc_attr_align,
                 align_to_string(_align));

    return _e;
}

/**
 * @brief Builds a named hole the caller fills, for content a template cannot
 *        express: a chart, a bespoke table, a nested document.
 *
 * @note The renderer sees whatever the slot's emitter emits, so a template
 *       stays declarative without a case for every irregular block.
 *
 * @param[in] _name  the slot's name.
 * @return the element.
 */
D_NODISCARD inline
DTemplateElement
tmpl_slot(
    const std::string& _name
)
{
    DTemplateElement _e;

    _e.kind = DElementKind::slot;
    _e.text = _name;

    return _e;
}


//==============================================================================
// 4.  RENDERING (render_template)
//==============================================================================

// DSlotFiller
//   type: slot NAME -> what it emits.  Returns false when the name is unknown,
// which leaves a graceful hole rather than a failure.
using DSlotFiller =
    std::function<bool(const std::string&, DDocumentRenderer&)>;

// DTemplateContext
//   struct: everything a render needs beyond the skeleton itself - the
// scalars, the sequences, and the slot fillers.  Held together so a nested
// render (a repeat body) can rebind only the scalars and inherit the rest.
struct DTemplateContext
{
    DBindingEnv     values;
    DSequenceLookup sequences;
    DSlotFiller     slots;

    /**
     * @brief Constructs an empty context: no values, no sequences, no slot
     *        filler.
     */
    DTemplateContext()
        : values(),
          sequences(),
          slots()
    {}
};

NS_INTERNAL

    /**
     * @brief Resolves a source's `{tokens}` against an environment.
     *
     * @note A source with no tokens still goes through DTextTemplate, which is
     *       cheap and keeps one code path; with no environment, the source
     *       stands as literal text.
     *
     * @param[in] _source  the source.
     * @param[in] _env     the environment.
     * @return the text.
     */
    D_NODISCARD inline
    std::string
    interpolate_helper(
        const std::string& _source,
        const DBindingEnv& _env
    )
    {
        // nothing to bind against: the source stands as literal text
        if (!_env)
        {
            return _source;
        }

        using template_type = DTextTemplate<char>;
        using view_type     = typename template_type::view_type;

        const template_type _tmpl(_source);

        // DTextTemplate hands the lookup a view, not a string: build the key
        // once per token rather than making the environment view-aware
        return _tmpl.render(
            [&_env](const view_type& _key) -> std::string
            {
                return _env(std::string(_key.data(),
                                        _key.size()));
            });
    }

    /**
     * @brief Gives an element's literal hints with its style's name added.
     *
     * @param[in] _element  the element.
     * @return the hints.
     */
    D_NODISCARD inline
    DDocAttributes
    element_attrs_helper(
        const DTemplateElement& _element
    )
    {
        DDocAttributes _attrs = _element.attrs;

        // an unstyled element carries no style hint at all, rather than an
        // empty one a renderer would then try to resolve
        if (!_element.style.empty())
        {
            _attrs.set(doc_attr_style,
                       _element.style);
        }

        return _attrs;
    }

NS_END  // internal

/**
 * @brief Emits elements through a renderer against a context; declared ahead of
 *        itself, as repeat and list bodies recurse.
 *
 * @param[in]     _elements  the elements.
 * @param[in]     _context   the context.
 * @param[in,out] _renderer  the renderer.
 */
inline
void
render_elements(
    const std::vector<DTemplateElement>& _elements,
    const DTemplateContext&              _context,
    DDocumentRenderer&                   _renderer
);

NS_INTERNAL

    /**
     * @brief Emits a repeat's children once for each item, each in a scoped
     *        environment; a sequence that does not resolve, or is empty, emits
     *        nothing, the right rendering of no items.
     *
     * @param[in]     _element   the repeat.
     * @param[in]     _context   the context.
     * @param[in,out] _renderer  the renderer.
     */
    inline
    void
    render_repeat_helper(
        const DTemplateElement& _element,
        const DTemplateContext& _context,
        DDocumentRenderer&      _renderer
    )
    {
        if (!_context.sequences)
        {
            return;
        }

        const DSequenceEnv _sequence = _context.sequences(_element.sequence);

        if ( (!_sequence.count) ||
             (!_sequence.at) )
        {
            return;
        }

        const std::size_t _n = _sequence.count();

        for (std::size_t _i = 0; _i < _n; ++_i)
        {
            DTemplateContext _inner = _context;

            _inner.values = scoped_bindings(_element.scope,
                                            _sequence.at(_i),
                                            _context.values);

            render_elements(_element.children,
                            _inner,
                            _renderer);
        }

        return;
    }

    /**
     * @brief Emits a table: the columns as headers, then a row for each item of
     *        the sequence, each cell its column's source interpolated in the
     *        row's scope.
     *
     * @param[in]     _element   the table.
     * @param[in]     _context   the context.
     * @param[in,out] _renderer  the renderer.
     */
    inline
    void
    render_table_helper(
        const DTemplateElement& _element,
        const DTemplateContext& _context,
        DDocumentRenderer&      _renderer
    )
    {
        _renderer.begin_table(_element.attrs);

        for (std::size_t _c = 0; _c < _element.children.size(); ++_c)
        {
            const DTemplateElement& _col = _element.children[_c];

            _renderer.table_column(
                          internal::interpolate_helper(_col.text,
                                                       _context.values),
                          internal::element_attrs_helper(_col));
        }

        // rows come from the sequence; a template with no sequence is a
        // header-only table, which is a legitimate (if empty) document
        if ( (_context.sequences) &&
             (!_element.sequence.empty()) )
        {
            const DSequenceEnv _sequence =
                _context.sequences(_element.sequence);

            if ( (_sequence.count) &&
                 (_sequence.at) )
            {
                const std::size_t _n = _sequence.count();

                for (std::size_t _i = 0; _i < _n; ++_i)
                {
                    const DBindingEnv _row = scoped_bindings(_element.scope,
                                                             _sequence.at(_i),
                                                             _context.values);

                    _renderer.begin_row(DDocAttributes());

                    for (std::size_t _c = 0;
                         _c < _element.children.size();
                         ++_c)
                    {
                        const DTemplateElement& _col = _element.children[_c];

                        _renderer.cell(internal::interpolate_helper(
                                                     _col.secondary,
                                                     _row),
                                       internal::element_attrs_helper(_col));
                    }

                    _renderer.end_row();
                }
            }
        }

        _renderer.end_table();

        return;
    }

    /**
     * @brief Emits a key-value pair, the key from the element's text and the
     *        value from its secondary source, both interpolated against the
     *        context's values.
     *
     * @param[in]     _element   the pair.
     * @param[in]     _context   the context.
     * @param[in,out] _renderer  the renderer.
     */
    inline
    void
    render_key_value_helper(
        const DTemplateElement& _element,
        const DTemplateContext& _context,
        DDocumentRenderer&      _renderer
    )
    {
        _renderer.key_value(internal::interpolate_helper(_element.text,
                                                         _context.values),
                            internal::interpolate_helper(_element.secondary,
                                                         _context.values),
                            internal::element_attrs_helper(_element));

        return;
    }

    /**
     * @brief Emits a list, an item for each child, its text interpolated
     *        against the context's values.
     *
     * @param[in]     _element   the list.
     * @param[in]     _context   the context.
     * @param[in,out] _renderer  the renderer.
     */
    inline
    void
    render_list_helper(
        const DTemplateElement& _element,
        const DTemplateContext& _context,
        DDocumentRenderer&      _renderer
    )
    {
        _renderer.begin_list(_element.ordered,
                             internal::element_attrs_helper(_element));

        for (std::size_t _k = 0; _k < _element.children.size(); ++_k)
        {
            const DTemplateElement& _item = _element.children[_k];

            _renderer.list_item(internal::interpolate_helper(_item.text,
                                                             _context.values),
                                internal::element_attrs_helper(_item));
        }

        _renderer.end_list();

        return;
    }

    /**
     * @brief Hands a slot to the context's filler; an unfilled slot is a hole,
     *        not a failure, so a context with no filler emits nothing.
     *
     * @param[in]     _element   the slot.
     * @param[in]     _context   the context.
     * @param[in,out] _renderer  the renderer.
     */
    inline
    void
    render_slot_helper(
        const DTemplateElement& _element,
        const DTemplateContext& _context,
        DDocumentRenderer&      _renderer
    )
    {
        if (_context.slots)
        {
            (void)_context.slots(_element.text,
                                 _renderer);
        }

        return;
    }

NS_END  // internal

/**
 * @brief Walks elements: each interpolates its text against the context's
 *        values and emits the matching renderer call; repeat, list and table
 *        recurse.
 *
 * @param[in]     _elements  the elements.
 * @param[in]     _context   the context.
 * @param[in,out] _renderer  the renderer.
 */
inline
void
render_elements(
    const std::vector<DTemplateElement>& _elements,
    const DTemplateContext&              _context,
    DDocumentRenderer&                   _renderer
)
{
    // a dispatch, one call a kind of element: past 100 lines by its kinds alone
    for (std::size_t _i = 0; _i < _elements.size(); ++_i)
    {
        const DTemplateElement& _e     = _elements[_i];
        const DDocAttributes    _attrs =
            internal::element_attrs_helper(_e);

        switch (_e.kind)
        {
            case DElementKind::heading:
            {
                _renderer.heading(_e.level,
                                  internal::interpolate_helper(_e.text,
                                                               _context.values),
                                  _attrs);

                break;
            }

            case DElementKind::paragraph:
            {
                _renderer.paragraph(internal::interpolate_helper(
                                                  _e.text,
                                                  _context.values),
                                    _attrs);

                break;
            }

            case DElementKind::key_value:
            {
                internal::render_key_value_helper(_e,
                                                  _context,
                                                  _renderer);

                break;
            }

            case DElementKind::rule:
            {
                _renderer.rule(_attrs);

                break;
            }

            case DElementKind::space:
            {
                _renderer.vertical_space(_e.amount,
                                         _attrs);

                break;
            }

            case DElementKind::page_break:
            {
                _renderer.page_break();

                break;
            }

            case DElementKind::list:
            {
                internal::render_list_helper(_e,
                                             _context,
                                             _renderer);

                break;
            }

            case DElementKind::table:
            {
                internal::render_table_helper(_e,
                                              _context,
                                              _renderer);

                break;
            }

            case DElementKind::repeat:
            {
                internal::render_repeat_helper(_e,
                                               _context,
                                               _renderer);

                break;
            }

            case DElementKind::slot:
            {
                internal::render_slot_helper(_e,
                                             _context,
                                             _renderer);

                break;
            }
        }
    }

    return;
}

/**
 * @brief Renders a whole template as a document that stands alone, the frame
 *        opened and closed around it.
 *
 * @note For example: DHtmlDocumentRenderer _r; DTemplateContext _ctx;
 *       _ctx.values = map_bindings({{"title", "Nightly"}});
 *       render_template(_skeleton, _ctx, _r);
 *
 * @param[in]     _template  the template.
 * @param[in]     _context   the context.
 * @param[in,out] _renderer  the renderer.
 */
inline
void
render_template(
    const DDocumentTemplate& _template,
    const DTemplateContext&  _context,
    DDocumentRenderer&       _renderer
)
{
    _renderer.begin_document(_template.frame());

    render_elements(_template.elements(),
                    _context,
                    _renderer);

    _renderer.end_document();

    return;
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATE_HPP
