/*******************************************************************************
* djinterp [tools]                                                      flow.cpp
*
* The flow view: where an operation sends the sheet's bits.
*   Two strips, one bit to a cell: the distribution before the operation -
* how many allocations claim each bit - above, and after it below. For an
* operation that only moves bits, a curve joins each bit of the targets to
* the bit it lands on, in the colour of the symbol it belongs to - or the
* text's, faded, for a symbol with no fill; a bit that falls off the end is
* crossed out, and a bit filled with zero is marked. An operation that
* computes rather than moves outlines the bits it changes.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/flow.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/elements.hpp"  // corresponding header

// std
#include <algorithm>  // std::max, std::min
#include <cmath>      // std::floor
#include <string>     // std::string
#include <vector>     // std::vector
// imgui
#include <imgui.h>  // ImGui, ImDrawList
// bitwisedom
#include "../../../inc/ui/bitwisedom/theme.hpp"              // to_u32
#include "../../../inc/djinterp/tools/bitwisedom/sheet.hpp"  // find_row


namespace bitwisedom
{
namespace gui
{

namespace
{

/**
 * @brief The colour the flow view draws a bit's line in: the first target whose
 *        value, before the operation, holds the bit.
 *
 * @param[in]  _model  the document, its preview worked out.
 * @param[in]  _bit    the bit.
 * @param[out] _owned  whether a target, or the probe, holds the bit.
 * @return the target's colour - 0, none, for a transparent row, and the accent
 *         for a target the resolution lacks - else the probe's colour, where
 *         the probe holds the bit, else a middle grey.
 */
DRgba
owner_colour(
    const DModel& _model,
    int           _bit,
    bool&         _owned
)
{
    for (const DOpRow& each : _model.preview.rows)
    {
        if (each.before.test(_bit))
        {
            const DResolvedRow* found = _model.res.find(each.id);

            _owned = true;

            if (found != nullptr)
            {
                const DRow* source = find_row(_model.doc,
                                              found->id);

                if ( (source != nullptr) &&
                     (source->transparent) )
                {
                    return 0;
                }

                return found->colour;
            }

            return _model.shown.colours.accent;
        }
    }

    if ( (_model.preview.probe) &&
         (_model.preview.probe_before.test(_bit)) )
    {
        _owned = true;

        return _model.shown.colours.probe;
    }

    _owned = false;

    return 0x80808080u;
}

// DFlowPlace
//   struct: where the panel draws a sheet's bits: the list drawn into; the
// first cell's left edge and each cell's width; the before and after strips'
// tops and height; the part of the panel shown; and the sheet's width and
// whether its high bit is drawn at the left.
struct DFlowPlace
{
    ImDrawList* list       = nullptr;
    float       left       = 0.0f;
    float       cell       = 0.0f;
    float       strip      = 0.0f;
    float       top        = 0.0f;
    float       bottom     = 0.0f;
    float       clip_left  = 0.0f;
    float       clip_right = 0.0f;
    int         width      = 0;
    bool        msb_left   = false;
};

/**
 * @brief Where the panel draws a sheet's bits: each cell as wide as the room
 *        allows, between 6 and 22 pixels; the strips no taller than 18; the
 *        before strip at the top, the after strip at the foot.
 *
 * @param[in] _list    the list drawn into, clipped to what is shown.
 * @param[in] _corner  the first cell's left edge, and the panel's top.
 * @param[in] _height  the panel's height.
 * @param[in] _even    the room for each cell.
 * @param[in] _doc     the sheet.
 * @return where.
 */
DFlowPlace
flow_place_of(
    ImDrawList*   _list,
    const ImVec2& _corner,
    float         _height,
    float         _even,
    const DSheet& _doc
)
{
    DFlowPlace place;

    place.list       = _list;
    place.left       = _corner.x;
    place.cell       = std::min(22.0f,
                                std::max(6.0f,
                                         _even));
    place.strip      = std::min(place.cell,
                                18.0f);
    place.top        = _corner.y + 2.0f;
    place.bottom     = _corner.y + _height - place.strip - 2.0f;
    place.clip_left  = _list->GetClipRectMin().x;
    place.clip_right = _list->GetClipRectMax().x;
    place.width      = _doc.width;
    place.msb_left   = _doc.msb_left;

    return place;
}

/**
 * @brief The bits an operation moves, and the bits they land on: the probe's,
 *        and each row's.
 *
 * @param[in]  _preview  the operation, previewed.
 * @param[out] _before   receives the bits moved.
 * @param[out] _after    receives the bits they land on.
 */
void
moved_bits(
    const DOpPreview& _preview,
    DWide&            _before,
    DWide&            _after
)
{
    _before = _preview.probe ? _preview.probe_before : DWide();
    _after  = _preview.probe ? _preview.probe_after : DWide();

    for (const DOpRow& each : _preview.rows)
    {
        _before |= each.before;
        _after  |= each.after;
    }

    return;
}

/**
 * @brief The left edge of a bit's cell.
 *
 * @param[in] _place  where the panel draws the bits.
 * @param[in] _bit    the bit.
 * @return the edge.
 */
float
cell_x(
    const DFlowPlace& _place,
    int               _bit
)
{
    const int slot = _place.msb_left ? (_place.width - 1 - _bit) : _bit;

    return _place.left + static_cast<float>(slot) * _place.cell;
}

/**
 * @brief Whether a bit's cell is where the panel shows anything: a wide
 *        sheet's are mostly not.
 *
 * @param[in] _place  where the panel draws the bits.
 * @param[in] _bit    the bit.
 * @return `true` if it is.
 */
bool
cell_shown(
    const DFlowPlace& _place,
    int               _bit
)
{
    const float x = cell_x(_place,
                           _bit);

    return ( (x + _place.cell >= _place.clip_left) &&
             (x <= _place.clip_right) );
}

/**
 * @brief A cell's ink in the before strip: a collision's; for a bit the
 *        operation moves, its owner's colour; else the accent, faint, for a
 *        claimed bit; else the empty cell's.
 *
 * @param[in] _colours  the colours.
 * @param[in] _claims   the bit's claims.
 * @param[in] _clash    whether it collides.
 * @param[in] _moved    whether the operation moves it.
 * @param[in] _owner    its owner's colour; 0, none.
 * @return the ink.
 */
ImU32
before_ink(
    const DColourSettings& _colours,
    int                    _claims,
    bool                   _clash,
    bool                   _moved,
    DRgba                  _owner
)
{
    const ImU32 empty = to_u32(_colours.empty_cell);

    if (_clash)
    {
        return to_u32(_colours.collision);
    }

    // a bit moved
    if (_moved)
    {
        return (_owner != 0) ? to_u32(with_alpha(_owner,
                                                 0.85f))
                             : empty;
    }

    return (_claims >= 1) ? to_u32(with_alpha(_colours.accent,
                                              0.30f))
                          : empty;
}

/**
 * @brief A cell's ink in the after strip: a collision's; for a bit that lands,
 *        the colour of the bit it came from - none for a transparent row's,
 *        the accent where no row owns that one; else the accent, faint, for a
 *        claimed bit; else the empty cell's.
 *
 * @param[in] _colours  the colours.
 * @param[in] _claims   the bit's claims, after.
 * @param[in] _clash    whether it collides, after.
 * @param[in] _lands    whether a moved bit lands on it.
 * @param[in] _owned    whether a row owns the bit it came from.
 * @param[in] _from     that row's colour; 0, none.
 * @return the ink.
 */
ImU32
after_ink(
    const DColourSettings& _colours,
    int                    _claims,
    bool                   _clash,
    bool                   _lands,
    bool                   _owned,
    DRgba                  _from
)
{
    const ImU32 empty = to_u32(_colours.empty_cell);

    if (_clash)
    {
        return to_u32(_colours.collision);
    }

    // a bit that lands: owned by no row, or by one
    if ( (_lands) &&
         (!_owned) )
    {
        return to_u32(with_alpha(_colours.accent,
                                 0.85f));
    }

    if (_lands)
    {
        return (_from != 0) ? to_u32(with_alpha(_from,
                                                0.85f))
                            : empty;
    }

    return (_claims >= 1) ? to_u32(with_alpha(_colours.accent,
                                              0.30f))
                          : empty;
}

/**
 * @brief A bit's cells: before, by its claims and its owner; after, by where
 *        it came from; and, for a computed operation, an outline where it
 *        changed.
 *
 * @param[in] _model   the document, previewed.
 * @param[in] _place   where the panel draws the bits.
 * @param[in] _bit     the bit.
 * @param[in] _before  the bits the operation moves.
 * @param[in] _after   the bits they land on.
 *
 * A collision is two claims in an exclusive group, as the usage row counts
 * it: a register's range over its own flags, in groups of their own, is not
 * one.
 */
void
draw_bit_cells(
    const DModel&     _model,
    const DFlowPlace& _place,
    int               _bit,
    const DWide&      _before,
    const DWide&      _after
)
{
    const DOpPreview& preview    = _model.preview;
    const float       x          = cell_x(_place,
                                          _bit);
    const auto        slot       = static_cast<std::size_t>(_bit);
    const int         was        = (slot < preview.usage_before.size())
                                       ? preview.usage_before[slot] : 0;
    const int         is         = (slot < preview.usage_after.size())
                                       ? preview.usage_after[slot] : 0;
    const bool        moved      = _before.test(_bit);
    const bool        lands      = _after.test(_bit);
    bool              owned      = false;
    const DRgba       colour     = owner_colour(_model,
                                                _bit,
                                                owned);
    bool              from_owned = false;
    const int         source     =
        (_bit < static_cast<int>(preview.flow.size()))
            ? preview.flow[slot]
            : _bit;
    const DRgba       from       = (source >= 0)
                                       ? owner_colour(_model,
                                                      source,
                                                      from_owned)
                                       : DRgba(0);

    _place.list->AddRectFilled(ImVec2(x + 1.0f,
                                      _place.top),
                               ImVec2(x + _place.cell - 1.0f,
                                      _place.top + _place.strip),
                               before_ink(_model.shown.colours,
                                          was,
                                          preview.collisions_before.test(
                                              _bit),
                                          moved,
                                          colour),
                               2.0f);

    // the after strip takes its colour from where the bit came from
    _place.list->AddRectFilled(ImVec2(x + 1.0f,
                                      _place.bottom),
                               ImVec2(x + _place.cell - 1.0f,
                                      _place.bottom + _place.strip),
                               after_ink(_model.shown.colours,
                                         is,
                                         preview.collisions_after.test(_bit),
                                         lands,
                                         from_owned,
                                         from),
                               2.0f);

    // a computed operation outlines what it changed
    if ( (preview.flow.empty()) &&
         (moved != lands) )
    {
        _place.list->AddRect(ImVec2(x + 1.0f,
                                    _place.bottom),
                             ImVec2(x + _place.cell - 1.0f,
                                    _place.bottom + _place.strip),
                             to_u32(_model.shown.colours.ghost),
                             2.0f,
                             0,
                             1.5f);
    }

    return;
}

/**
 * @brief The bit numbers between the strips: every fourth, or, where the
 *        cells are wide, each.
 *
 * @param[in] _doc    the sheet, for how its bits are numbered.
 * @param[in] _place  where the panel draws the bits.
 * @param[in] _muted  the numbers' ink.
 */
void
draw_bit_numbers(
    const DSheet&     _doc,
    const DFlowPlace& _place,
    ImU32             _muted
)
{
    ImGui::PushFont(nullptr,
                    font_base() * 0.75f);

    for (int bit = 0; bit < _doc.width; ++bit)
    {
        const bool shown = cell_shown(_place,
                                      bit);

        // a bit not shown, or not numbered
        if ( (!shown)              ||
             ( ((bit % 4) != 0) &&
               (_place.cell < 18.0f) ) )
        {
            continue;
        }

        const std::string label = format_dec(static_cast<DU64>(
            (_doc.bits == DNumbering::lsb0) ? bit : _doc.width - 1 - bit));
        const ImVec2      size  = ImGui::CalcTextSize(label.c_str());

        _place.list->AddText(ImVec2(cell_x(_place,
                                           bit) +
                                        (_place.cell - size.x) * 0.5f,
                                    _place.top + _place.strip + 1.0f),
                             _muted,
                             label.c_str());
    }

    ImGui::PopFont();

    return;
}

/**
 * @brief The curves: each target bit to where it lands, in its owner's
 *        colour - a row with no fill has none, so its curves are the text's,
 *        faded, as the bits around them are; a zero filled in, a small ring.
 *
 * @param[in] _model   the document, previewed by a move.
 * @param[in] _place   where the panel draws the bits.
 * @param[in] _before  the bits the operation moves.
 * @param[in] _muted   the faded ink.
 */
void
draw_curves(
    const DModel&     _model,
    const DFlowPlace& _place,
    const DWide&      _before,
    ImU32             _muted
)
{
    const std::vector<int>& flow   = _model.preview.flow;
    const float             from_y = _place.top + _place.strip +
                                     ImGui::GetTextLineHeight() * 0.8f;
    const float             to_y   = _place.bottom - 2.0f;
    const float             mid    = (from_y + to_y) * 0.5f;

    for (int bit = 0; bit < _place.width; ++bit)
    {
        const int  source = flow[static_cast<std::size_t>(bit)];
        const bool lands  = cell_shown(_place,
                                       bit);
        const bool leaves = ( (source >= 0) &&
                              (cell_shown(_place,
                                          source)) );

        // a curve with neither end in view is not drawn
        if ( (!lands) &&
             (!leaves) )
        {
            continue;
        }

        // a zero filled in
        if (source < 0)
        {
            _place.list->AddCircle(ImVec2(cell_x(_place,
                                                 bit) +
                                              _place.cell * 0.5f,
                                          _place.bottom - 6.0f),
                                   2.5f,
                                   _muted,
                                   8,
                                   1.0f);

            continue;
        }

        if (!_before.test(source))
        {
            continue;
        }

        bool        owned  = false;
        const DRgba colour = owner_colour(_model,
                                          source,
                                          owned);
        const float sx     = cell_x(_place,
                                    source) + _place.cell * 0.5f;
        const float dx     = cell_x(_place,
                                    bit) + _place.cell * 0.5f;
        const ImU32 curve  = (colour == 0) ? _muted
                                           : to_u32(with_alpha(colour,
                                                               0.75f));

        _place.list->AddBezierCubic(ImVec2(sx,
                                           from_y),
                                    ImVec2(sx,
                                           mid),
                                    ImVec2(dx,
                                           mid),
                                    ImVec2(dx,
                                           to_y),
                                    curve,
                                    1.6f);
    }

    return;
}

/**
 * @brief The bits that fell off the end: each moved bit that lands nowhere,
 *        crossed out in the before strip.
 *
 * @param[in] _model   the document, previewed by a move.
 * @param[in] _place   where the panel draws the bits.
 * @param[in] _before  the bits the operation moves.
 */
void
draw_fallen(
    const DModel&     _model,
    const DFlowPlace& _place,
    const DWide&      _before
)
{
    const ImU32 ink = to_u32(_model.shown.colours.collision);
    DWide       carried;

    for (int source : _model.preview.flow)
    {
        if (source >= 0)
        {
            carried.set(source,
                        true);
        }
    }

    for (int bit = 0; bit < _place.width; ++bit)
    {
        const bool shown = cell_shown(_place,
                                      bit);

        // a bit not shown, not moved, or carried
        if ( (!shown)              ||
             (!_before.test(bit))  ||
             (carried.test(bit)) )
        {
            continue;
        }

        const float x    = cell_x(_place,
                                  bit);
        const float low  = _place.top + 3.0f;
        const float high = _place.top + _place.strip - 3.0f;

        _place.list->AddLine(ImVec2(x + 3.0f,
                                    low),
                             ImVec2(x + _place.cell - 3.0f,
                                    high),
                             ink,
                             2.0f);
        _place.list->AddLine(ImVec2(x + _place.cell - 3.0f,
                                    low),
                             ImVec2(x + 3.0f,
                                    high),
                             ink,
                             2.0f);
    }

    return;
}

}  // anonymous namespace

/*
draw_flow
  The cells are as wide as the room allows, between 6 and 22 pixels, so a sheet
of any width fits. Each bit an operation moves is drawn from where it came to
where it goes, coloured by the row that owns it; a collision, before or after,
is marked where it falls.
*/
void
draw_flow(
    DModel&                        _model,
    uxoxo::platform::imgui_frame& /*_frame*/,
    float                         _height
)
{
    const DSheet&     doc     = _model.doc;
    const DOpPreview& preview = _model.preview;
    ImDrawList*       list    = ImGui::GetWindowDrawList();
    const ImVec2      origin  = ImGui::GetCursorScreenPos();
    const float       avail   = ImGui::GetContentRegionAvail().x;
    const float       height  = std::max(80.0f,
                                         _height);
    const float       label_w = 64.0f;
    const float       even    = (avail - label_w - 8.0f) /
                                static_cast<float>(doc.width);
    const ImU32       muted   = ImGui::GetColorU32(ImGuiCol_TextDisabled);

    ImGui::Dummy(ImVec2(std::max(1.0f,
                                 avail),
                        height));

    // nothing to show until something is previewed
    if ( (!_model.preview_valid) ||
         ( (preview.rows.empty()) &&
           (!preview.probe) ) )
    {
        list->AddText(ImVec2(origin.x + 4.0f,
                             origin.y + height * 0.4f),
                      muted,
                      "Select rows, pick an operation, and its effect on "
                      "the sheet's bits is drawn here.");

        return;
    }

    const DFlowPlace place = flow_place_of(list,
                                           ImVec2(origin.x + label_w,
                                                  origin.y),
                                           height,
                                           even,
                                           doc);

    list->AddText(ImVec2(origin.x + 4.0f,
                         place.top + 1.0f),
                  muted,
                  "before");
    list->AddText(ImVec2(origin.x + 4.0f,
                         place.bottom + 1.0f),
                  muted,
                  "after");

    // the bits moved, and the bits they land on
    DWide before_bits;
    DWide after_bits;

    moved_bits(preview,
               before_bits,
               after_bits);

    for (int bit = 0; bit < doc.width; ++bit)
    {
        if (cell_shown(place,
                       bit))
        {
            draw_bit_cells(_model,
                           place,
                           bit,
                           before_bits,
                           after_bits);
        }
    }

    // the bit numbers between the strips, where there is room
    if (place.cell >= 12.0f)
    {
        draw_bit_numbers(doc,
                         place,
                         muted);
    }

    // computed, not moved: no curves
    if (preview.flow.empty())
    {
        list->AddText(ImVec2(place.left,
                             (place.top + place.bottom + place.strip) *
                                     0.5f -
                                 ImGui::GetTextLineHeight() * 0.5f),
                      muted,
                      "computed, not moved: the outlined bits change");

        return;
    }

    draw_curves(_model,
                place,
                before_bits,
                muted);
    draw_fallen(_model,
                place,
                before_bits);

    return;
}

}  // namespace gui
}  // namespace bitwisedom
