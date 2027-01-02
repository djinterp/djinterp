/*******************************************************************************
* djinterp [tools]                                           ui_tests_export.cpp
*
* Unit tests for SVG export.
*
*
* requires:  C++17 <--> C++23
* path:      /tests/djinterp/tools/ui/ui_tests_export.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "ui_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string


namespace djinterp
{
namespace testing
{

namespace
{

/**
 * @brief Counts a needle's occurrences in a text, none overlapping.
 *
 * @param[in] _text    the text.
 * @param[in] _needle  the needle.
 * @return how many.
 *
 * Each find starts past the last match, so matches do not overlap.
 */
std::size_t
occurrences(
    const std::string& _text,
    const std::string& _needle
)
{
    std::size_t n  = 0;
    std::size_t at = _text.find(_needle);

    // each match
    while (at != std::string::npos)
    {
        ++n;
        at = _text.find(_needle,
                        at + _needle.size());
    }

    return n;
}

}  // anonymous namespace

/*
tests_svg_export
  draw lists and field panels as SVG documents
  Tests the following:
  - every primitive is written, in paint order, with tidy numbers
  - translucent colours carry an opacity; opaque ones do not
  - text is escaped, and what XML cannot hold is written U+FFFD
  - text is measured by its characters, not its bytes
  - the background is a rect, or absent when transparent
  - field_svg writes the grid's cells and its labels
*/
bool
tests_svg_export()
{
    ui::DDrawList list;

    ui::DDrawRect r;
    r.min   = ui::DVec<2, double>(0.0,
                                  0.0);
    r.max   = ui::DVec<2, double>(12.5,
                                  10.0);
    r.color = ui::DRgba(1.0f,
                        0.0f,
                        0.0f,
                        1.0f);
    list.rects.push_back(r);

    ui::DDrawQuad q;
    q.a     = ui::DVec<2, double>(1.0,
                                  1.0);
    q.b     = ui::DVec<2, double>(5.0,
                                  1.0);
    q.c     = ui::DVec<2, double>(5.0,
                                  5.0);
    q.d     = ui::DVec<2, double>(1.0,
                                  5.0);
    q.color = ui::DRgba(0.0f,
                        0.0f,
                        1.0f,
                        0.5f);
    list.quads.push_back(q);

    ui::DDrawSegment seg;
    seg.a         = ui::DVec<2, double>(0.0,
                                        0.0);
    seg.b         = ui::DVec<2, double>(30.0,
                                        20.0);
    seg.color     = ui::DRgba(0.0f,
                              1.0f,
                              0.0f,
                              1.0f);
    seg.thickness = 0.0;
    list.segments.push_back(seg);

    ui::DDrawLabel label;
    label.position = ui::DVec<2, double>(2.0,
                                         3.0);
    label.text     = "<a & b>";
    label.color    = ui::DRgba(0.0f,
                               0.0f,
                               0.0f,
                               1.0f);
    list.labels.push_back(label);

    ui::DSvgOptions clear;
    clear.background = ui::DRgba(0.0f,
                                 0.0f,
                                 0.0f,
                                 0.0f);

    const std::string svg   = ui::to_svg(list,
                                         ui::DVec<2, double>(100.0,
                                                             50.0));
    const std::string clean = ui::to_svg(list,
                                         ui::DVec<2, double>(100.0,
                                                             50.0),
                                         clear);
    bool              held  = true;

    // the document whole: its frame and background, then each primitive in
    // paint order, with tidy numbers, an opacity only where it is less than
    // one, and the label's text escaped
    held = ( (djinterp::test::check_text(
                  "svg: a draw list",
                  svg,
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"100\" "
                  "height=\"50\" viewBox=\"0 0 100 50\">\n"
                  "<rect x=\"0\" y=\"0\" width=\"100\" height=\"50\" "
                  "fill=\"#ffffff\"/>\n"
                  "<rect x=\"0\" y=\"0\" width=\"12.5\" height=\"10\" "
                  "fill=\"#ff0000\"/>\n"
                  "<polygon points=\"1,1 5,1 5,5 1,5\" fill=\"#0000ff\" "
                  "fill-opacity=\"0.5\"/>\n"
                  "<line x1=\"0\" y1=\"0\" x2=\"30\" y2=\"20\" "
                  "stroke-width=\"1\" stroke-linecap=\"round\" "
                  "stroke=\"#00ff00\"/>\n"
                  "<text x=\"2\" y=\"13.8\" xml:space=\"preserve\" "
                  "font-family=\"monospace\" font-size=\"12\" "
                  "fill=\"#000000\">&lt;a &amp; b&gt;</text>\n"
                  "</svg>\n")) &&
             (held) );

    // a title, a font and a label of characters XML has a meaning for, or
    // cannot hold: a control character, a byte that is not UTF-8, U+FFFF; a
    // tab keeps its place in the attribute by its number
    ui::DDrawList odd_list;
    label.text = "\x1B[1m\xC3\xA9\xFF\xEF\xBF\xBF";
    odd_list.labels.push_back(label);

    ui::DSvgOptions odd = clear;
    odd.title       = "a \"b\" & \x01";
    odd.font_family = "\"My\tSans\", 'Mono'\x02";

    held = ( (djinterp::test::check_text(
                  "svg: text XML cannot hold",
                  ui::to_svg(odd_list,
                             ui::DVec<2, double>(100.0,
                                                 50.0),
                             odd),
                  "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"100\" "
                  "height=\"50\" viewBox=\"0 0 100 50\">\n"
                  "<title>a \"b\" &amp; \xEF\xBF\xBD</title>\n"
                  "<text x=\"2\" y=\"13.8\" xml:space=\"preserve\" "
                  "font-family=\"&quot;My&#9;Sans&quot;, "
                  "'Mono'\xEF\xBF\xBD\" font-size=\"12\" "
                  "fill=\"#000000\">\xEF\xBF\xBD[1m\xC3\xA9\xEF\xBF\xBD"
                  "\xEF\xBF\xBD</text>\n"
                  "</svg>\n")) &&
             (held) );

    // a letter of two bytes and a byte that is none are a character each
    const ui::DTextMetrics metrics = ui::svg_text_metrics(clear);

    held = ( (D_UI_CHECK(metrics.width("\xC3\xA9\xFFx") ==
                             metrics.width("abc"),
                         "text is measured by its characters")) &&
             (held) );

    // a transparent background writes no rectangle of its own
    held = ( (D_UI_CHECK(( (occurrences(svg,
                                        "<rect") == 2) &&
                           (occurrences(clean,
                                        "<rect") == 1) ),
                         "a transparent background, no rectangle")) &&
             (held) );

    // a field panel: background, backdrop, and one rect per visited cell
    ui::DVisitSource src({ discrete_axis("x",
                                         numbered(3)),
                           discrete_axis("y",
                                         numbered(2)) },
                         1);
    src.visit({ 0, 0 },
              0);
    src.visit({ 2, 1 },
              0);

    const ui::DScene  s     =
        ui::DHeatmapLens().build(src,
                                 heatmap_config(),
                                 0).value();
    const std::string panel =
        ui::field_svg(s,
                      ui::DVec<2, double>(300.0,
                                          200.0),
                      ui::scale_of(s.field.value()));

    held = ( (D_UI_CHECK(occurrences(panel,
                                     "<rect") == 4,
                         "a field panel: background, backdrop, two cells")) &&
             (held) );
    held = ( (D_UI_CHECK(occurrences(panel,
                                     "<text") >= 5,
                         "a field panel: its captions and labels")) &&
             (held) );

    return held;
}

}  // namespace testing
}  // namespace djinterp
