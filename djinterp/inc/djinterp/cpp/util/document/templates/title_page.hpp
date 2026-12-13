/*******************************************************************************
* djinterp [utility]                                              title_page.hpp
*
* A dialect-agnostic cover page for documents.
*   DTitlePage is a pure content model - a title, an optional subtitle, an
* optional prominent banner (e.g. a "passed" / "failed" verdict), and a list of
* labelled fields (author, date, summary figures) - with a single render() that
* streams the page through a DDocumentRenderer. Like every template here it
* knows no format: it emits a heading, some paragraphs, some key-values,
* spacing, and a trailing page break, and lets the renderer decide realisation.
* In PDF the title is large and centred and the banner is coloured; in plain
* text it is a left-aligned block; the model is the same either way.
*
*   Centring and colour are hints. Every emitted block carries an `align`
* (centre) hint and a style-name hint (title_page_style_*); a renderer that can
* centre and colour does, one that cannot ignores them. The banner's style is
* caller-supplied (set_banner's second argument), so the producer chooses the
* palette entry - a test report passes "verdict.pass" or "verdict.fail", a
* release note might pass nothing.
*
*   The style names it emits are exposed as constants so a producer can register
* matching styles on its renderer (see pdf_document_renderer::register_style)
* and have them resolved; leave them unregistered and the renderer falls back to
* its built-in heading / body styling.
*
*   Portability. C++11 baseline (matches DDocumentRenderer).
*
* HOW TO USE
* ----------
*   Set the parts and render it:
*
*     DTitlePage p;
*
*     p.set_title("Nightly report");
*     p.set_banner("passed", "verdict.pass");
*     p.add_field("Date", "2026-12-06");
*     p.render(renderer);
*
* OPTIONS
* -------
*   Every part of the page, the banner's style, the top gap and the trailing
* page break, set at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/document/templates/title_page.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.12
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EMITTED STYLE NAMES
    -------------------
2.  THE TITLE PAGE (DTitlePage)
    ---------------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_TITLE_PAGE_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_TITLE_PAGE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"      // framework root
#include "./document_attributes.hpp"  // DDocAttributes, doc_attr_*,
                                      // DTextAlignment
#include "./document_renderer.hpp"    // DDocumentRenderer,
                                      // DPlainDocumentRenderer


NS_DJINTERP


//==============================================================================
// 1.  EMITTED STYLE NAMES
//==============================================================================
//   The style-name hints DTitlePage attaches to its blocks.  A producer may
// register a renderer style under each of these names to theme the cover; any
// left unregistered fall back to the renderer's own heading / body styling.

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES

    // title_page_style_title / _subtitle / _field
    //   the style names carried by the title heading, the subtitle paragraph,
    // and each labelled field respectively.
    inline constexpr const char* title_page_style_title    = "title_page.title";
    inline constexpr const char* title_page_style_subtitle = "title_page.subtitle";
    inline constexpr const char* title_page_style_field    = "title_page.field";

#else

    static constexpr const char* title_page_style_title    = "title_page.title";
    static constexpr const char* title_page_style_subtitle = "title_page.subtitle";
    static constexpr const char* title_page_style_field    = "title_page.field";

#endif  // D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES


//==============================================================================
// 2.  THE TITLE PAGE (DTitlePage)
//==============================================================================

// DTitlePage
//   class: a cover page as a content model - title, subtitle, banner, and an
// ordered list of labelled fields, plus a few layout knobs.  render() streams
// it through a DDocumentRenderer; to_string() renders it through the plain
// renderer for text / debugging.
//
// Usage:
//   DTitlePage _p;
//   _p.set_title("djinterp Test Suite")
//     .set_subtitle("nightly build")
//     .set_author("teer")
//     .set_date("2026-07-11")
//     .set_banner("PASSED", "verdict.pass")
//     .add_field("Assertions", "412/412")
//     .add_field("Pass rate",  "100.00%");
//   _p.render(_renderer);
class DTitlePage
{
public:
    // public type aliases

    using size_type  = std::size_t;
    using field_type = std::pair<std::string, std::string>;

    // construction / fields

    /**
     * @brief Constructs an empty cover: no title, the default top gap, and a
     *        page break after it.
     */
    DTitlePage()
        : m_title(),
          m_subtitle(),
          m_author(),
          m_date(),
          m_banner(),
          m_banner_style(),
          m_fields(),
          m_top_gap(k_default_top_gap),
          m_page_break(true)
    {}

    /**
     * @brief Sets the title.
     *
     * @param[in] _title  the title.
     * @return this cover, for chaining.
     */
    DTitlePage& set_title(
        std::string _title
    )
    {
        m_title = static_cast<std::string&&>(_title);

        return *this;
    }

    /**
     * @brief Sets the subtitle.
     *
     * @param[in] _subtitle  the subtitle.
     * @return this cover, for chaining.
     */
    DTitlePage& set_subtitle(
        std::string _subtitle
    )
    {
        m_subtitle = static_cast<std::string&&>(_subtitle);

        return *this;
    }

    /**
     * @brief Sets the author, rendered as a field where set.
     *
     * @param[in] _author  the author.
     * @return this cover, for chaining.
     */
    DTitlePage& set_author(
        std::string _author
    )
    {
        m_author = static_cast<std::string&&>(_author);

        return *this;
    }

    /**
     * @brief Sets the date, rendered as a field where set.
     *
     * @param[in] _date  the date.
     * @return this cover, for chaining.
     */
    DTitlePage& set_date(
        std::string _date
    )
    {
        m_date = static_cast<std::string&&>(_date);

        return *this;
    }

    /**
     * @brief Sets a prominent line beneath the title, such as a verdict; an
     *        empty banner emits nothing.
     *
     * @param[in] _banner      the line.
     * @param[in] _style_name  the style to render it in, if the renderer knows
     *                         it; empty for none.
     * @return this cover, for chaining.
     */
    DTitlePage& set_banner(
        std::string _banner,
        std::string _style_name = std::string()
    )
    {
        m_banner       = static_cast<std::string&&>(_banner);
        m_banner_style = static_cast<std::string&&>(_style_name);

        return *this;
    }

    /**
     * @brief Appends a labelled field, such as "Assertions" and "412/412",
     *        rendered beneath the banner.
     *
     * @param[in] _label  the label.
     * @param[in] _value  the value.
     * @return this cover, for chaining.
     */
    DTitlePage& add_field(
        std::string _label,
        std::string _value
    )
    {
        m_fields.push_back(
            field_type(static_cast<std::string&&>(_label),
                       static_cast<std::string&&>(_value)));

        return *this;
    }

    // layout knobs

    /**
     * @brief Sets the blank space above the title; a renderer with no notion of
     *        vertical space ignores it.
     *
     * @param[in] _amount  the space, in points or the renderer's own unit; 96
     *                     by default.
     * @return this cover, for chaining.
     */
    DTitlePage& set_top_gap(
        double _amount
    ) D_NOEXCEPT
    {
        m_top_gap = _amount;

        return *this;
    }

    /**
     * @brief Sets whether a page break follows the cover, so the body starts on
     *        a fresh page.
     *
     * @param[in] _on  true for the break, the default.
     * @return this cover, for chaining.
     */
    DTitlePage& set_page_break(
        bool _on
    ) D_NOEXCEPT
    {
        m_page_break = _on;

        return *this;
    }

    // render / to_string

    /**
     * @brief Streams the cover through a renderer: the top gap, the title as a
     *        centred heading, the subtitle centred, the banner, the author and
     *        date then the added fields, and a page break if set; whatever is
     *        missing is skipped.
     *
     * @param[in,out] _renderer  the renderer.
     */
    void render(
        DDocumentRenderer& _renderer
    ) const
    {
        // a title page is not much use without a title, but render whatever is
        // present rather than assuming
        if (m_top_gap > 0.0)
        {
            _renderer.vertical_space(m_top_gap,
                                     DDocAttributes());
        }

        if (!m_title.empty())
        {
            _renderer.heading(size_type(1),
                              m_title,
                              centred(title_page_style_title));
        }

        if (!m_subtitle.empty())
        {
            _renderer.paragraph(m_subtitle,
                                centred(title_page_style_subtitle));
        }

        // the banner sits in its own vertical band
        if (!m_banner.empty())
        {
            _renderer.vertical_space(k_banner_gap,
                                     DDocAttributes());
            _renderer.paragraph(m_banner,
                                centred(m_banner_style));
            _renderer.vertical_space(k_banner_gap,
                                     DDocAttributes());
        }

        // author and date lead the field block when present
        if (!m_author.empty())
        {
            _renderer.key_value("Author",
                                m_author,
                                centred(title_page_style_field));
        }

        if (!m_date.empty())
        {
            _renderer.key_value("Date",
                                m_date,
                                centred(title_page_style_field));
        }

        size_type _i = 0;

        for (_i = 0; _i < m_fields.size(); ++_i)
        {
            _renderer.key_value(m_fields[_i].first,
                                m_fields[_i].second,
                                centred(title_page_style_field));
        }

        if (m_page_break)
        {
            _renderer.page_break();
        }

        return;
    }

    /**
     * @brief Renders the cover through the plain, monospace renderer.
     *
     * @return the text.
     */
    D_NODISCARD
    std::string to_string() const
    {
        DPlainDocumentRenderer _r;

        render(_r);

        return _r.str();
    }

private:
    /**
     * @brief Makes a hint bag with centre alignment and, where given, a style's
     *        name: the builder every block here shares.
     *
     * @param[in] _style  the style's name; empty for none.
     * @return the hints.
     */
    D_NODISCARD
    static
    DDocAttributes centred(
        const std::string& _style
    )
    {
        DDocAttributes _a;

        _a.set(doc_attr_align,
               std::string("center"));

        // an empty style name is left unset, so the renderer picks its own
        if (!_style.empty())
        {
            _a.set(doc_attr_style,
                   _style);
        }

        return _a;
    }

    // k_default_top_gap
    //   the blank space above the title when none is set (points).
    static constexpr double k_default_top_gap = 96.0;

    // k_banner_gap
    //   the blank space bracketing the banner (points).
    static constexpr double k_banner_gap = 18.0;

    // storage

    std::string             m_title;
    std::string             m_subtitle;
    std::string             m_author;
    std::string             m_date;
    std::string             m_banner;
    std::string             m_banner_style;
    std::vector<field_type> m_fields;
    double                  m_top_gap;
    bool                    m_page_break;
};

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_TITLE_PAGE_HPP
