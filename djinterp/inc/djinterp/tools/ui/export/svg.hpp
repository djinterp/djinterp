/*******************************************************************************
* djinterp [tools]                                                       svg.hpp
*
* SVG export.
*   Writes a DDrawList as a standalone SVG document - rectangles, then faces,
* segments and labels, in the order a live frontend paints them - so any view
* the draw layer produces can be saved to a file without a window. field_svg
* lays a field panel out with layout_field and writes it in one step, measuring
* text as the monospace font the document asks for.
*   Colours become #rrggbb with a separate opacity when not opaque. Labels are
* positioned by their top-left corner, as in the draw layer; the baseline is
* placed from the font size, so no renderer-specific alignment is relied on.
* Text keeps its spaces, as the layout measured them. A character XML cannot
* hold - most control characters, a byte that is not UTF-8 - is written U+FFFD
* (cpp/text/xml/xml_escape.hpp), so that any label leaves a document a parser
* reads.
*
* HOW TO USE
* ----------
*   to_svg(list, size, options) writes any DDrawList as a standalone SVG
* document of size pixels; field_svg(scene, size, scale, style, overlay,
* options) lays out a field panel and writes it in one call. Each returns the
* document as a string, for the caller to save.
*
* OPTIONS
* -------
*   DSvgOptions, in svg_options.hpp: the background (left out at zero alpha),
* the font family (monospace) and size (12), and a title.
* svg_text_metrics(options) is the DTextMetrics that font implies, for a layout
* made elsewhere and written here.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of
* djinterp::ui's is, though the module's own floor is C++11: the FLOOR note
* below says why.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/ui/export/svg.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_EXPORT_SVG_HPP
#define DJINTERP_TOOLS_UI_EXPORT_SVG_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <string>   // std::string
// djinterp
#include "../../../cpp/text/xml/xml_escape.hpp"  // XML's rule for a text
// djinterp [ui]
#include "../draw.hpp"        // DDrawList, layout_field, DFieldScale,
                              // DFieldStyle
#include "../scene.hpp"       // DScene
#include "../types.hpp"       // DScalar, DVec, DRgba
#include "./svg_options.hpp"  // DSvgOptions


NS_DJINTERP
NS_UI

NS_INTERNAL

    /**
     * @brief Writes a coordinate with at most two decimals, trailing zeros cut.
     *
     * @param[in] _v  the coordinate.
     * @return the text.
     */
    D_NODISCARD inline
    std::string
    svg_number(
        DScalar _v
    )
    {
        char text[32];  // filled before it is read
        std::snprintf(text,
                      sizeof(text),
                      "%.2f",
                      static_cast<double>(_v));

        std::string out = text;

        // "12.50" -> "12.5", "3.00" -> "3"
        while ( (out.find('.') != std::string::npos) &&
                ( (out.back() == '0') ||
                  (out.back() == '.') ) )
        {
            const bool point = (out.back() == '.');
            out.pop_back();

            // the point went with the last zero: no more to cut
            if (point)
            {
                break;
            }
        }

        return (out == "-0") ? std::string("0") : out;
    }

    /**
     * @brief Scales a colour channel to 0 to 255.
     *
     * @param[in] _c  the channel.
     * @return the channel, as 0 to 255.
     */
    D_NODISCARD inline
    int
    svg_channel(
        channel_t _c
    )
    {
        const channel_t c = (_c < 0.0f) ? 0.0f : ((_c > 1.0f) ? 1.0f : _c);

        return static_cast<int>((c * 255.0f) + 0.5f);
    }

    /**
     * @brief Writes a paint attribute: ` <attribute>="#rrggbb"`, with
     *        `<attribute>-opacity` when the colour is not opaque.
     *
     * @param[in] _attribute  the attribute's name.
     * @param[in] _c          the colour.
     * @return the text.
     */
    D_NODISCARD inline
    std::string
    svg_paint(
        const char*  _attribute,
        const DRgba& _c
    )
    {
        char text[64];  // filled before it is read
        std::snprintf(text,
                      sizeof(text),
                      " %s=\"#%02x%02x%02x\"",
                      _attribute,
                      svg_channel(_c.r),
                      svg_channel(_c.g),
                      svg_channel(_c.b));

        std::string out = text;

        // a colour that is not opaque: its opacity too
        if (_c.a < 1.0f)
        {
            out += std::string(" ") + _attribute + "-opacity=\"" +
                   svg_number(static_cast<DScalar>(_c.a)) + "\"";
        }

        return out;
    }

    /**
     * @brief Writes text so that an SVG element or attribute holds it, by
     *        XML's rule (xml_escape_append).
     *
     * @param[in] _text  the text.
     * @param[in] _how   the flags of its place: xml_escape_text in an element,
     *                   xml_escape_value in an attribute.
     * @return the text, escaped.
     */
    D_NODISCARD inline
    std::string
    svg_escape(
        const std::string& _text,
        unsigned           _how
    )
    {
        std::string out;
        out.reserve(_text.size());
        xml::internal::xml_escape_append(out,
                                         _text,
                                         _how);

        return out;
    }

    /**
     * @brief Counts the characters svg_escape's text is drawn as.
     *
     * @param[in] _text  the text.
     * @return how many: one for each character of UTF-8, and one for each run
     *         of bytes that U+FFFD stands for.
     */
    D_NODISCARD inline
    std::size_t
    svg_characters(
        const std::string& _text
    )
    {
        std::size_t count = 0;
        std::size_t at    = 0;

        // each character, by the bytes it takes
        while (at < _text.size())
        {
            const bool ascii = (static_cast<unsigned char>(_text[at]) < 0x80u);
            bool       held  = true;

            at += (ascii) ? 1u
                          : xml::internal::xml_letter(_text.data() + at,
                                                      _text.size() - at,
                                                      held);
            ++count;
        }

        return count;
    }

NS_END  // internal

/**
 * @brief Writes a draw list as a complete SVG document.
 *
 * @param[in] _list     the draw list.
 * @param[in] _size     the document's size, in pixels.
 * @param[in] _options  the background, the font and the title.
 * @return the document.
 */
D_NODISCARD inline
std::string
to_svg(
    const DDrawList&        _list,
    const DVec<2, DScalar>& _size,
    const DSvgOptions&      _options = DSvgOptions()
)
{
    using internal::svg_number;
    using internal::svg_paint;

    std::string out;

    out += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" +
           svg_number(_size[0]) + "\" height=\"" + svg_number(_size[1]) +
           "\" viewBox=\"0 0 " + svg_number(_size[0]) + " " +
           svg_number(_size[1]) + "\">\n";

    // a title, when there is one
    if (!_options.title.empty())
    {
        out += "<title>" +
               internal::svg_escape(_options.title,
                                    xml::internal::xml_escape_text) +
               "</title>\n";
    }

    // the page, unless it is to stay transparent
    if (_options.background.a > 0.0f)
    {
        out += "<rect x=\"0\" y=\"0\" width=\"" + svg_number(_size[0]) +
               "\" height=\"" + svg_number(_size[1]) + "\"" +
               svg_paint("fill",
                         _options.background) + "/>\n";
    }

    // each rectangle
    for (const DDrawRect& r : _list.rects)
    {
        const DScalar w = r.max[0] - r.min[0];
        const DScalar h = r.max[1] - r.min[1];

        // a rectangle with no area draws nothing
        if ( (w <= 0.0) ||
             (h <= 0.0) )
        {
            continue;
        }

        out += "<rect x=\"" + svg_number(r.min[0]) + "\" y=\"" +
               svg_number(r.min[1]) + "\" width=\"" + svg_number(w) +
               "\" height=\"" + svg_number(h) + "\"" +
               svg_paint("fill",
                         r.color) + "/>\n";
    }

    // each quad, as a polygon
    for (const DDrawQuad& q : _list.quads)
    {
        out += "<polygon points=\"" +
               svg_number(q.a[0]) + "," + svg_number(q.a[1]) + " " +
               svg_number(q.b[0]) + "," + svg_number(q.b[1]) + " " +
               svg_number(q.c[0]) + "," + svg_number(q.c[1]) + " " +
               svg_number(q.d[0]) + "," + svg_number(q.d[1]) + "\"" +
               svg_paint("fill",
                         q.color) + "/>\n";
    }

    // each segment, as a line
    for (const DDrawSegment& s : _list.segments)
    {
        const DScalar width = (s.thickness > 0.0) ? s.thickness : 1.0;

        out += "<line x1=\"" + svg_number(s.a[0]) + "\" y1=\"" +
               svg_number(s.a[1]) + "\" x2=\"" + svg_number(s.b[0]) +
               "\" y2=\"" + svg_number(s.b[1]) + "\" stroke-width=\"" +
               svg_number(width) + "\" stroke-linecap=\"round\"" +
               svg_paint("stroke",
                         s.color) + "/>\n";
    }

    // labels hang from their top-left corner: the baseline sits most of a
    // font size below it
    const DScalar baseline = _options.font_size * 0.9;

    // each label, as text
    for (const DDrawLabel& l : _list.labels)
    {
        out += "<text x=\"" + svg_number(l.position[0]) + "\" y=\"" +
               svg_number(l.position[1] + baseline) +
               "\" xml:space=\"preserve\" font-family=\"" +
               internal::svg_escape(_options.font_family,
                                    xml::internal::xml_escape_value) +
               "\" font-size=\"" + svg_number(_options.font_size) + "\"" +
               svg_paint("fill",
                         l.color) + ">" +
               internal::svg_escape(l.text,
                                    xml::internal::xml_escape_text) +
               "</text>\n";
    }

    out += "</svg>\n";

    return out;
}

/**
 * @brief Makes the text metrics to_svg's font implies: a line is 1.25 font
 *        sizes, and a monospace character 0.6 of one.
 *
 * @param[in] _options  the options, which give the font size.
 * @return the metrics.
 */
D_NODISCARD inline
DTextMetrics
svg_text_metrics(
    const DSvgOptions& _options
)
{
    const DScalar size = _options.font_size;

    DTextMetrics out;
    out.line_height = size * 1.25;
    out.width       = [size](const std::string& _text)
    {
        return size * 0.6 *
               static_cast<DScalar>(internal::svg_characters(_text));
    };

    return out;
}

/**
 * @brief Writes a scene's field panel, as layout_field lays it out, as a
 *        complete SVG document.
 *
 * @param[in] _scene    the scene.
 * @param[in] _size     the document's size, in pixels.
 * @param[in] _scale    the colours, and the range of values they span.
 * @param[in] _style    the panel's look.
 * @param[in] _overlay  the marks and the trail drawn over the cells.
 * @param[in] _options  the background, the font and the title.
 * @return the document.
 */
D_NODISCARD inline
std::string
field_svg(
    const DScene&           _scene,
    const DVec<2, DScalar>& _size,
    const DFieldScale&      _scale,
    const DFieldStyle&      _style = DFieldStyle(),
    const DFieldOverlay&    _overlay = DFieldOverlay(),
    const DSvgOptions&      _options = DSvgOptions()
)
{
    const DFieldLayout layout = layout_field(_scene,
                                             _size,
                                             _scale,
                                             _style,
                                             svg_text_metrics(_options),
                                             _overlay);

    return to_svg(layout.list,
                  _size,
                  _options);
}

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_EXPORT_SVG_HPP
