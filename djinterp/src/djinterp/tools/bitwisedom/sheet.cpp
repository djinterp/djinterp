/*******************************************************************************
* djinterp [tools]                                                     sheet.cpp
*
* The sheet: colours, defaults, and the operations on its tree of rows.
*   The tree is a value - rows own their children by value - so lookups
* walk it rather than index it. A sheet holds tens or hundreds of rows, and
* every edit copies it whole for undo anyway; an index would be one more
* thing to keep in step.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/sheet.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/sheet.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::clamp, std::find, std::max, std::sort
#include <cmath>       // std::floor, std::fmod
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <string>      // std::string
#include <utility>     // std::move
#include <vector>      // std::vector
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


namespace bitwisedom
{

namespace
{


//==============================================================================
// 1.  HELPERS
//==============================================================================

// GOLDEN
//   constant: the golden ratio's fractional part, which spreads successive
// hues as far apart as they can be.
const float GOLDEN = 0.61803398875f;

/**
 * @brief Takes a channel in [0, 1] as a byte.
 *
 * @param[in] _channel  the channel.
 * @return the byte.
 */
re_std::uint32_t
to_byte(
    float _channel
)
{
    const float clamped = std::clamp(_channel,
                                     0.0f,
                                     1.0f);

    return static_cast<re_std::uint32_t>(clamped * 255.0f + 0.5f);
}

/**
 * @brief Says one hexadecimal digit's value.
 *
 * @param[in] _digit  the digit.
 * @return the value, or -1.
 *
 * one hexadecimal digit's value, or -1.
 */
int
hex_value(
    char _digit
)
{
    // a decimal digit
    if ( (_digit >= '0') &&
         (_digit <= '9') )
    {
        return _digit - '0';
    }

    // a lower-case hex digit
    if ( (_digit >= 'a') &&
         (_digit <= 'f') )
    {
        return _digit - 'a' + 10;
    }

    // an upper-case one
    if ( (_digit >= 'A') &&
         (_digit <= 'F') )
    {
        return _digit - 'A' + 10;
    }

    return -1;
}

/**
 * @brief Gives a row and all of its descendants fresh ids.
 *
 * @param[in,out] _sheet  the sheet, which counts the ids.
 * @param[in,out] _row    the row.
 */
void
assign_ids(
    DSheet& _sheet,
    DRow&   _row
)
{
    _row.id = _sheet.next_id++;

    // each child, and its own
    for (DRow& child : _row.children)
    {
        assign_ids(_sheet,
                   child);
    }

    return;
}

/**
 * @brief Finds the row with an id at or below a row.
 *
 * @param[in,out] _at      the row to search from, itself included.
 * @param[in]     _id      the id.
 * @param[out]    _parent  the found row's parent, when it is below `_at`; may
 *                         be `nullptr`.
 * @return the row, or `nullptr` if none below `_at` has the id.
 *
 * Depth first: each child is checked, then searched below, before the next.
 */
DRow*
find_in(
    DRow&  _at,
    int    _id,
    DRow** _parent
)
{
    // the row itself
    if (_at.id == _id)
    {
        return &_at;
    }

    // each child
    for (DRow& child : _at.children)
    {
        // a child: its parent is this row
        if (child.id == _id)
        {
            // the parent asked for
            if (_parent != nullptr)
            {
                *_parent = &_at;
            }

            return &child;
        }

        DRow* const found = find_in(child,
                                    _id,
                                    _parent);

        // below the child
        if (found != nullptr)
        {
            return found;
        }
    }

    return nullptr;
}

/**
 * @brief Walks depth first below one row.
 *
 * @param[in] _parent  the row.
 * @param[in] _depth   its children's depth.
 * @param[in] _visit   called with each row, its parent and its depth.
 *
 * the depth-first walk below one row.
 */
void
walk_from(
    const DRow&                                               _parent,
    int                                                       _depth,
    const std::function<void(const DRow&, const DRow&, int)>& _visit
)
{
    // each child, then its own children, one deeper
    for (const DRow& child : _parent.children)
    {
        _visit(child,
               _parent,
               _depth);
        walk_from(child,
                  _depth + 1,
                  _visit);
    }

    return;
}

/**
 * @brief Whether a row's subtree holds an id.
 *
 * @param[in] _row  the subtree's top.
 * @param[in] _id   the id.
 * @return `true` if the row, or one below it, has the id.
 */
bool
contains(
    const DRow& _row,
    int         _id
)
{
    // the row itself
    if (_row.id == _id)
    {
        return true;
    }

    // each child
    for (const DRow& child : _row.children)
    {
        // below the child
        if (contains(child,
                     _id))
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Opens or closes a row, unless it is the root, and every group within
 *        it.
 *
 * @param[in,out] _row   the row.
 * @param[in]     _open  whether they are opened.
 * @param[in]     _root  whether it is the root.
 * @return how many of them changed.
 *
 * _row, unless it is the root, and every group within it, opened or closed; how
 * many of them changed.
 */
int
open_within(
    DRow& _row,
    bool  _open,
    bool  _root
)
{
    int changed = 0;

    // a group not yet as asked; the root is shown open, whatever it says
    if ( (!_root)                      &&
         (can_contain(_row))           &&
         ( (_row.kind == DRowKind::group) ||
           (!_row.children.empty()) )  &&
         (_row.collapsed == _open) )
    {
        _row.collapsed = !_open;
        ++changed;
    }

    // each child that can hold rows
    for (DRow& child : _row.children)
    {
        // one that can
        if (can_contain(child))
        {
            changed += open_within(child,
                                   _open,
                                   false);
        }
    }

    return changed;
}

/**
 * @brief Makes a DLineSpec, for the defaults below.
 *
 * @param[in] _show       whether the line is shown.
 * @param[in] _thickness  its thickness.
 * @param[in] _colour     its colour.
 * @param[in] _style      its style.
 * @return the spec.
 */
DLineSpec
line(
    bool       _show,
    float      _thickness,
    DRgba      _colour,
    DLineStyle _style
)
{
    DLineSpec spec;
    spec.show      = _show;
    spec.thickness = _thickness;
    spec.colour    = _colour;
    spec.style     = _style;

    return spec;
}

/**
 * @brief Makes one macro template, for the defaults below.
 *
 * @param[in] _enabled  whether it is on.
 * @param[in] _applies  the kinds it applies to, as applies_bit's bits.
 * @param[in] _name     its name.
 * @param[in] _params   its parameters.
 * @param[in] _body     its body.
 * @param[in] _note     its note.
 * @return the template.
 */
DMacroTemplate
make_template(
    bool               _enabled,
    int                _applies,
    const std::string& _name,
    const std::string& _params,
    const std::string& _body,
    const std::string& _note
)
{
    DMacroTemplate made;
    made.enabled = _enabled;
    made.applies = _applies;
    made.name    = _name;
    made.params  = _params;
    made.body    = _body;
    made.note    = _note;

    return made;
}

}  // anonymous namespace


//==============================================================================
// 2.  COLOURS
//==============================================================================

/*
make_rgba
  to_byte on each channel, each shifted into its place.
*/
DRgba
make_rgba(
    float _r,
    float _g,
    float _b,
    float _a
)
{
    return (to_byte(_r) << 24) |
           (to_byte(_g) << 16) |
           (to_byte(_b) << 8)  |
           to_byte(_a);
}

/*
channel
  A byte by its place from the top, red at 0; an index outside 0 to 3 is held to
the nearer end.
*/
float
channel(
    DRgba _colour,
    int   _index
)
{
    const int shift = 24 - 8 * std::clamp(_index,
                                          0,
                                          3);

    return static_cast<float>((_colour >> shift) & 0xFFu) / 255.0f;
}

/*
with_alpha
  The lowest byte replaced, the colour kept.
*/
DRgba
with_alpha(
    DRgba _colour,
    float _alpha
)
{
    return (_colour & 0xFFFFFF00u) | to_byte(_alpha);
}

/*
from_hsv
  The usual six sectors of the hue circle; the hue wraps, so any real is one.
*/
DRgba
from_hsv(
    float _h,
    float _s,
    float _v,
    float _a
)
{
    const float h      = _h - std::floor(_h);
    const float sector = h * 6.0f;
    const int   index  = static_cast<int>(sector) % 6;
    const float f      = sector - std::floor(sector);
    const float p      = _v * (1.0f - _s);
    const float q      = _v * (1.0f - _s * f);
    const float t      = _v * (1.0f - _s * (1.0f - f));

    // the hue's sector
    switch (index)
    {
        case 0:  return make_rgba(_v,
                                  t,
                                  p,
                                  _a);
        case 1:  return make_rgba(q,
                                  _v,
                                  p,
                                  _a);
        case 2:  return make_rgba(p,
                                  _v,
                                  t,
                                  _a);
        case 3:  return make_rgba(p,
                                  q,
                                  _v,
                                  _a);
        case 4:  return make_rgba(t,
                                  p,
                                  _v,
                                  _a);
        default: return make_rgba(_v,
                                  p,
                                  q,
                                  _a);
    }
}

/*
palette_colour
  Successive indices step round the hue circle by the golden ratio, so any
run of neighbours is well spread. Each palette then bends the hue, saturation
and value: pastel washes the colour out, earth folds the hues into the warm
half, neon pins the saturation to full. The colour-blind-safe palette is
Okabe and Ito's seven, which stay distinct to the common colour-vision
deficiencies; past the seventh it goes round again darker, then lighter.
*/
DRgba
palette_colour(
    int   _palette,
    int   _index,
    float _saturation,
    float _value
)
{
    const float hue = std::fmod(0.08f + static_cast<float>(_index) * GOLDEN,
                                1.0f);

    // the palette's way of bending the hue
    switch (_palette)
    {
        case 1:  // pastel

            return from_hsv(hue,
                            _saturation * 0.45f,
                            _value,
                            1.0f);

        case 2:  // earth

            return from_hsv(0.02f + hue * 0.36f,
                            _saturation * 0.75f,
                            _value * 0.78f,
                            1.0f);

        case 3:  // neon

            return from_hsv(hue,
                            1.0f,
                            _value,
                            1.0f);

        case 4:  // colour-blind safe
        {
            static const DRgba okabe_ito[7] = {
                0xE69F00FFu, 0x56B4E9FFu, 0x009E73FFu, 0xF0E442FFu,
                0x0072B2FFu, 0xD55E00FFu, 0xCC79A7FFu };

            const int   index = (_index < 0) ? -_index : _index;
            const DRgba base  = okabe_ito[index % 7];
            const int   round = (index / 7) % 3;

            // round 0 as it is, 1 toward black, 2 toward white; and the
            // whole held to the scheme's brightness
            // filled before it is read
            float channels[3];

            // each of red, green and blue
            for (int i = 0; i < 3; ++i)
            {
                const float c = channel(base,
                                        i);

                channels[i] = ( (round == 1) ? c * 0.70f
                              : (round == 2) ? c + (1.0f - c) * 0.35f
                                             : c ) * _value;
            }

            return make_rgba(channels[0],
                             channels[1],
                             channels[2],
                             1.0f);
        }

        default: // vivid

            return from_hsv(hue,
                            _saturation,
                            _value,
                            1.0f);
    }
}

/*
or_else
  0 is the automatic colour, so it is the one replaced.
*/
DRgba
or_else(
    DRgba _colour,
    DRgba _automatic
)
{
    return (_colour != 0) ? _colour
                          : _automatic;
}


//==============================================================================
// 3.  THEMES AND SCHEMES
//==============================================================================

/*
theme_name
  One comparison with 1.
*/
const char*
theme_name(
    int _theme
)
{
    return (_theme == 1) ? "Light"
                         : "Dark";
}

/*
scheme_name
  A table of the names, the index held to it by std::clamp.
*/
const char*
scheme_name(
    int _scheme
)
{
    static const char* const names[SCHEME_COUNT] = {
        "Vivid", "Pastel", "Earth", "Neon", "Colour-blind safe" };

    return names[std::clamp(_scheme,
                            0,
                            SCHEME_COUNT - 1)];
}

/*
scheme_for
  Every scheme starts from its theme's neutral surfaces and roles, and
changes what makes it itself: its palette and accent always; earth warms
the surfaces and the lines, neon cools and deepens them, and the
colour-blind-safe scheme takes its collision and probe colours from its
own palette. A light theme's palettes are darker and more saturated than a
dark one's, to stand out against white.
  Long on purpose: it is a table of each scheme's colours, role by role.
*/
DSchemeColours
scheme_for(
    int _theme,
    int _scheme
)
{
    const bool     light  = (_theme == 1);
    const int      scheme = std::clamp(_scheme,
                                       0,
                                       SCHEME_COUNT - 1);
    DSchemeColours out;

    // the neutral base: the window's surfaces, the roles, the lines
    if (light)
    {
        out.window             = 0xF2F5F7FFu;
        out.panel              = 0xFCFCFFFFu;
        out.frame              = 0xE6E8F0FFu;
        out.text               = 0x1A1C21FFu;
        out.colours.accent     = 0x2F6FE0FFu;
        out.colours.empty_cell = 0xEEF0F4FFu;
        out.colours.collision  = 0xE03131FFu;
        out.colours.probe      = 0xE8A317FFu;
        out.colours.hover      = 0x0000001Au;
        out.colours.ghost      = 0x202020C0u;
        out.colours.saturation = 0.70f;
        out.colours.value      = 0.82f;
        out.minor              = 0xC9CED8FFu;
        out.major              = 0x7A8294FFu;
        out.rows               = 0xDDE1E8FFu;
        out.groups             = 0x9AA1B0FFu;
        out.border             = 0x9AA1B0FFu;
    }
    else
    {
        out.window             = 0x1C1F24FFu;
        out.panel              = 0x171A1FFFu;
        out.frame              = 0x2B2E36FFu;
        out.text               = 0xE3E6EBFFu;
        out.colours.accent     = 0x4C8DFFFFu;
        out.colours.empty_cell = 0x2A2E36FFu;
        out.colours.collision  = 0xFF4D4DFFu;
        out.colours.probe      = 0xFFC247FFu;
        out.colours.hover      = 0xFFFFFF1Cu;
        out.colours.ghost      = 0xFFFFFFC0u;
        out.colours.saturation = 0.62f;
        out.colours.value      = 0.92f;
        out.minor              = 0x3B4252FFu;
        out.major              = 0x7B8499FFu;
        out.rows               = 0x2E333DFFu;
        out.groups             = 0x5A6275FFu;
        out.border             = 0x5A6275FFu;
    }

    // what makes each scheme itself
    switch (scheme)
    {
        case 1:  // pastel
            out.colours.accent     = light ? 0x7C5CD6FFu : 0xB39DFFFFu;
            out.colours.saturation = light ? 0.85f : 0.62f;
            out.colours.value      = light ? 0.86f : 0.96f;
            break;

        case 2:  // earth
            out.colours.accent = light ? 0xB5651DFFu : 0xE0A050FFu;

            // a light theme's warm surfaces
            if (light)
            {
                out.window             = 0xF2EDE0FFu;
                out.panel              = 0xFAF7EDFFu;
                out.frame              = 0xE6DECCFFu;
                out.text               = 0x29241CFFu;
                out.colours.empty_cell = 0xEDE6D6FFu;
                out.minor              = 0xD9CFBCFFu;
                out.major              = 0x8C7B6BFFu;
                out.rows               = 0xE6DECFFFu;
                out.groups             = 0xB3A68FFFu;
                out.border             = 0xB3A68FFFu;
            }
            else
            {
                out.window             = 0x221D19FFu;
                out.panel              = 0x1B1714FFu;
                out.frame              = 0x3A322BFFu;
                out.text               = 0xEDE4D8FFu;
                out.colours.empty_cell = 0x2E2823FFu;
                out.minor              = 0x4A4038FFu;
                out.major              = 0x8C7B6BFFu;
                out.rows               = 0x362F29FFu;
                out.groups             = 0x6B5D50FFu;
                out.border             = 0x6B5D50FFu;
            }

            break;

        case 3:  // neon
            out.colours.accent = light ? 0x3B5BDBFFu : 0x7AA2F7FFu;
            out.colours.value  = light ? 0.85f : 1.0f;

            // a light theme's cool surfaces
            if (light)
            {
                out.window             = 0xEEF1F8FFu;
                out.panel              = 0xF8FAFFFFu;
                out.frame              = 0xDFE5F2FFu;
                out.text               = 0x151A2BFFu;
                out.colours.empty_cell = 0xE4E9F5FFu;
                out.minor              = 0xCBD3E6FFu;
                out.major              = 0x7480A0FFu;
                out.rows               = 0xDCE2F0FFu;
                out.groups             = 0xA3AEC9FFu;
                out.border             = 0xA3AEC9FFu;
            }
            else
            {
                out.window             = 0x0F121AFFu;
                out.panel              = 0x0A0D14FFu;
                out.frame              = 0x1C212EFFu;
                out.text               = 0xCCD6F2FFu;
                out.colours.empty_cell = 0x161A24FFu;
                out.minor              = 0x262C3AFFu;
                out.major              = 0x6B7899FFu;
                out.rows               = 0x1F2430FFu;
                out.groups             = 0x3D4660FFu;
                out.border             = 0x3D4660FFu;
            }

            break;

        case 4:  // colour-blind safe
            out.colours.accent    = light ? 0x0072B2FFu : 0x56B4E9FFu;
            out.colours.collision = 0xD55E00FFu;
            out.colours.probe     = light ? 0xE69F00FFu : 0xF0E442FFu;
            out.colours.value     = light ? 0.92f : 1.0f;
            break;

        default: // vivid
            break;
    }

    out.colours.theme     = light ? 1 : 0;
    out.colours.palette   = scheme;
    out.colours.selection = with_alpha(out.colours.accent,
                                       light ? 0.19f : 0.25f);
    out.segments          = with_alpha(out.colours.accent,
                                       light ? 0.69f : 0.63f);

    return out;
}

/*
make_look
  The scheme's colours, under what the sheet sets: a palette, saturation or
brightness below 0, or a colour of 0, is automatic. The selection and the
segment lines are the accent at the theme's alpha, unless the sheet sets them
too.
*/
DLook
make_look(
    const DColourSettings& _colours,
    const DGridSettings&   _grid,
    int                    _theme,
    int                    _scheme
)
{
    const DSchemeColours base = scheme_for(_theme,
                                           _scheme);
    DLook                out;

    out.colours       = _colours;
    out.colours.theme = base.colours.theme;
    out.grid          = _grid;

    DColourSettings& c = out.colours;

    c.palette    = (c.palette >= 0) ? std::min(c.palette,
                                               SCHEME_COUNT - 1)
                                    : base.colours.palette;
    c.saturation = (c.saturation >= 0.0f) ? c.saturation
                                          : base.colours.saturation;
    c.value      = (c.value >= 0.0f) ? c.value
                                     : base.colours.value;
    c.accent     = or_else(c.accent,
                           base.colours.accent);
    c.empty_cell = or_else(c.empty_cell,
                           base.colours.empty_cell);
    c.collision  = or_else(c.collision,
                           base.colours.collision);
    c.probe      = or_else(c.probe,
                           base.colours.probe);
    c.hover      = or_else(c.hover,
                           base.colours.hover);
    c.ghost      = or_else(c.ghost,
                           base.colours.ghost);

    // a sheet's own accent tints its selection and segment edges, unless
    // it sets those too
    const bool light = (base.colours.theme == 1);
    c.selection = or_else(c.selection,
                          with_alpha(c.accent,
                                     light ? 0.19f : 0.25f));

    DGridSettings& g = out.grid;

    g.minor.colour    = or_else(g.minor.colour,
                                base.minor);
    g.major.colour    = or_else(g.major.colour,
                                base.major);
    g.rows.colour     = or_else(g.rows.colour,
                                base.rows);
    g.groups.colour   = or_else(g.groups.colour,
                                base.groups);
    g.segments.colour = or_else(g.segments.colour,
                                with_alpha(c.accent,
                                           light ? 0.69f : 0.63f));
    g.border.colour   = or_else(g.border.colour,
                                base.border);

    return out;
}

/*
make_look
  The sheet's colours and grid, to the overload that takes them.
*/
DLook
make_look(
    const DSheet& _sheet,
    int           _theme,
    int           _scheme
)
{
    return make_look(_sheet.colours,
                     _sheet.grid,
                     _theme,
                     _scheme);
}

/*
rgba_text
  Eight hex digits after #, alpha last, as a sheet file writes a colour.
*/
std::string
rgba_text(
    DRgba _colour
)
{
    return "#" + format_hex(_colour,
                            8,
                            true);
}

/*
parse_rgba
  Six or eight hex digits, with or without #: six are opaque. _colour is set
only when every digit is one.
*/
bool
parse_rgba(
    const std::string& _text,
    DRgba&             _colour
)
{
    const std::string digits = ( (!_text.empty()) &&
                                 (_text[0] == '#') ) ? _text.substr(1)
                                                     : _text;

    // six digits are opaque; eight carry alpha
    if ( (digits.size() != 6) &&
         (digits.size() != 8) )
    {
        return false;
    }

    DRgba value = 0;

    // each digit
    for (char each : digits)
    {
        const int digit = hex_value(each);

        // not a hex digit
        if (digit < 0)
        {
            return false;
        }

        value = (value << 4) | static_cast<DRgba>(digit);
    }

    _colour = (digits.size() == 6) ? ((value << 8) | 0xFFu)
                                   : value;

    return true;
}


//==============================================================================
// 4.  CONSTRUCTION
//==============================================================================

/*
applies_bit
  1 shifted by the kind's place in DDefKind.
*/
int
applies_bit(
    DDefKind _kind
)
{
    return 1 << static_cast<int>(_kind);
}

/*
default_templates
  A list of make_template's rows, the kinds each applies to as applies_bit's
bits.
*/
std::vector<DMacroTemplate>
default_templates()
{
    const int range = applies_bit(DDefKind::range);
    const int bit   = applies_bit(DDefKind::bit);
    const int value = applies_bit(DDefKind::field_value);

    return {
        make_template(true,
                      range,
                      "{NAME}_SHIFT",
                      "",
                      "{SHIFT}",
                      "the lowest bit of {LOCAL}"),
        make_template(true,
                      range,
                      "{NAME}_WIDTH",
                      "",
                      "{WIDTH}",
                      "how many bits {LOCAL} spans"),
        make_template(true,
                      range,
                      "{NAME}_GET",
                      "x",
                      "(((x) & {NAME}) >> {SHIFT})",
                      "the value of {LOCAL} in x"),
        make_template(true,
                      range,
                      "{NAME}_SET",
                      "x, v",
                      "(((x) & ~{NAME}) | (((v) << {SHIFT}) & {NAME}))",
                      "x with {LOCAL} replaced by v"),
        make_template(false,
                      bit,
                      "{NAME}_BIT",
                      "",
                      "{BIT}",
                      "the bit {LOCAL} occupies"),
        make_template(false,
                      bit,
                      "{NAME}_IS_SET",
                      "x",
                      "(((x) & {NAME}) != 0)",
                      "whether {LOCAL} is set in x"),
        make_template(false,
                      value,
                      "{NAME}_IS",
                      "x",
                      "(((x) & {MASK}) == {NAME})",
                      "whether x holds {LOCAL}")
    };
}

/*
default_wide_templates
  What a sheet wider than an integer writes beside its symbols, where a
symbol is a place in an array of words: a range's width, where it begins,
and its value read from and written into an array; a bit's word and mask,
and a test of it; a value compared with its field. Only the ranges' are
on to begin with, as the narrow sheet's are.
*/
std::vector<DMacroTemplate>
default_wide_templates()
{
    const int range = applies_bit(DDefKind::range);
    const int bit   = applies_bit(DDefKind::bit);
    const int value = applies_bit(DDefKind::field_value);

    std::vector<DMacroTemplate> out = {
        make_template(true,
                      range,
                      "{NAME}_WIDTH",
                      "",
                      "{WIDTH}",
                      "how many bits {LOCAL} spans"),
        make_template(true,
                      range,
                      "{NAME}_WORD",
                      "",
                      "{WORD}",
                      "the word {LOCAL} begins in"),
        make_template(true,
                      range,
                      "{NAME}_SHIFT",
                      "",
                      "{WORD_SHIFT}",
                      "where in that word {LOCAL} begins"),
        make_template(true,
                      range,
                      "{NAME}_MASK",
                      "",
                      "{WORD_MASK}",
                      "{LOCAL}'s bits in that word"),
        make_template(true,
                      range,
                      "{NAME}_GET",
                      "a",
                      "{GET}",
                      "the value of {LOCAL} in the array a"),
        make_template(true,
                      range,
                      "{NAME}_SET",
                      "a, v",
                      "{PUT}",
                      "sets {LOCAL} in the array a to v"),
        make_template(false,
                      bit,
                      "{NAME}_WORD",
                      "",
                      "{WORD}",
                      "the word {LOCAL} is in"),
        make_template(false,
                      bit,
                      "{NAME}_MASK",
                      "",
                      "{WORD_MASK}",
                      "{LOCAL}'s bit in that word"),
        make_template(false,
                      bit,
                      "{NAME}_IS_SET",
                      "a",
                      "{BITSET}TEST(a, {NAME})",
                      "whether {LOCAL} is set in the array a"),
        make_template(false,
                      value,
                      "{NAME}_IS",
                      "a",
                      "({FIELD}_GET(a) == {NAME})",
                      "whether the array a holds {LOCAL}")
    };

    // each, marked wide
    for (DMacroTemplate& each : out)
    {
        each.wide = true;
    }

    return out;
}

/*
word_bits
  8, 16, 32 or 64; any other setting, 32.
*/
int
word_bits(
    const DSheet& _sheet
)
{
    const int word = _sheet.gen.word;

    return ( (word == 8)   ||
             (word == 16)  ||
             (word == 64) ) ? word
                            : 32;
}

/*
reset_view
  A default DGridSettings's lines set one by one, the colours a default
DColourSettings, and the special rows settled again.
*/
void
reset_view(
    DSheet& _sheet
)
{
    DGridSettings grid;

    grid.minor    = line(true,
                         1.0f,
                         0,
                         DLineStyle::solid);
    grid.major    = line(true,
                         2.0f,
                         0,
                         DLineStyle::solid);
    grid.rows     = line(true,
                         1.0f,
                         0,
                         DLineStyle::solid);
    grid.groups   = line(true,
                         1.5f,
                         0,
                         DLineStyle::solid);
    grid.segments = line(true,
                         2.0f,
                         0,
                         DLineStyle::dashed);
    grid.border   = line(true,
                         1.0f,
                         0,
                         DLineStyle::solid);

    _sheet.grid    = grid;
    _sheet.colours = DColourSettings();

    // the probe and the usage, hidden, pinned at the bottom
    (void)settle_specials(_sheet);

    return;
}

/*
automatic_colours
  Each colour setting the sheet keeps set to the value that means automatic: -1
for the palette, its saturation and its brightness, 0 for every other colour.
The rows' own colours, and everything that is not a colour, are left alone.
*/
void
automatic_colours(
    DSheet& _sheet
)
{
    DColourSettings& c = _sheet.colours;
    DGridSettings&   g = _sheet.grid;

    c.palette    = -1;
    c.saturation = -1.0f;
    c.value      = -1.0f;
    c.accent     = 0;
    c.empty_cell = 0;
    c.collision  = 0;
    c.probe      = 0;
    c.selection  = 0;
    c.hover      = 0;
    c.ghost      = 0;

    g.minor.colour    = 0;
    g.major.colour    = 0;
    g.rows.colour     = 0;
    g.groups.colour   = 0;
    g.segments.colour = 0;
    g.border.colour   = 0;

    return;
}

/*
make_sheet
  A sheet of its title and its width, held to MAX_WIDTH, with an empty root and
the default templates.
*/
DSheet
make_sheet(
    const std::string& _title,
    int                _width
)
{
    DSheet made;

    made.title         = _title;
    made.width         = std::clamp(_width,
                                    1,
                                    MAX_WIDTH);
    made.root.id       = 0;
    made.root.kind     = DRowKind::group;
    made.gen.templates = default_templates();

    // each wide template, after the narrow ones
    for (DMacroTemplate& each : default_wide_templates())
    {
        made.gen.templates.push_back(std::move(each));
    }

    made.gen.file_name = _title + ".h";

    reset_view(made);

    return made;
}

/*
make_document
  A new document starts with one full-width, nestable range, with no fill -
it spans every bit, and a fill across all of them would say nothing -
holding one bit, bit 0, the 0x...01 a sheet's first flag usually is.
make_sheet stays empty, for the importers, the examples and the other
callers that fill a sheet themselves.
*/
DSheet
make_document(
    const std::string& _title,
    int                _width
)
{
    DSheet made = make_sheet(_title,
                             _width);
    DRow   root;
    DRow   first;

    root.kind          = DRowKind::symbol;
    root.def           = DDefKind::range;
    root.name          = "root";
    root.lsb           = 0;
    root.width         = made.width;
    root.name_children = false;
    root.transparent   = true;

    first.kind = DRowKind::symbol;
    first.def  = DDefKind::bit;
    first.name = "FLAG";
    first.bit  = 0;
    root.children.push_back(first);

    (void)insert_row(made,
                     made.root.id,
                     -1,
                     root);

    return made;
}


//==============================================================================
// 5.  LOOKUP
//==============================================================================

/*
find_row
  find_in from the root, with no parent asked for.
*/
DRow*
find_row(
    DSheet& _sheet,
    int     _id
)
{
    return find_in(_sheet.root,
                   _id,
                   nullptr);
}

/*
find_row
  The other overload's walk; the row is handed back const, so casting the
sheet's constness away to search it changes nothing.
*/
const DRow*
find_row(
    const DSheet& _sheet,
    int           _id
)
{
    return find_in(const_cast<DRow&>(_sheet.root),
                   _id,
                   nullptr);
}

/*
DRowIndex::DRowIndex
  One slot for every id the sheet has given out, filled in one walk. An id at or
past next_id grows the index rather than being lost.
*/
DRowIndex::DRowIndex(
    const DSheet& _sheet
)
    : m_rows(static_cast<std::size_t>(std::max(_sheet.next_id,
                                               1)),
             nullptr)
{
    // put: one row, in the place its id gives it
    auto put = [this](const DRow& _row)
    {
        // a negative id is no row's to be found by
        if (_row.id < 0)
        {
            return;
        }

        const std::size_t at = static_cast<std::size_t>(_row.id);

        // an id at or past next_id is the sheet's mistake, and is indexed
        // all the same
        if (at >= m_rows.size())
        {
            m_rows.resize(at + 1,
                          nullptr);
        }

        m_rows[at] = &_row;

        return;
    };

    put(_sheet.root);
    walk(_sheet,
         [&put](const DRow& _row, const DRow&, int)
         {
             put(_row);

             return;
         });
}

/*
DRowIndex::find
  A slot by id: no bounds to pass, and no search.
*/
const DRow* DRowIndex::find(
    int _id
) const
{
    // a negative id, or one past the index
    if ( (_id < 0) ||
         (static_cast<std::size_t>(_id) >= m_rows.size()) )
    {
        return nullptr;
    }

    return m_rows[static_cast<std::size_t>(_id)];
}

/*
parent_of
  find_in from the root, keeping the parent it passes.
*/
DRow*
parent_of(
    DSheet& _sheet,
    int     _id
)
{
    DRow* parent = nullptr;

    // the root has no parent
    if (_id == _sheet.root.id)
    {
        return nullptr;
    }

    (void)find_in(_sheet.root,
                  _id,
                  &parent);

    return parent;
}

/*
walk
  walk_from from the root, at depth 0; the root itself is not visited.
*/
void
walk(
    const DSheet&                                             _sheet,
    const std::function<void(const DRow&, const DRow&, int)>& _visit
)
{
    walk_from(_sheet.root,
              0,
              _visit);

    return;
}


//==============================================================================
// 6.  MUTATION
//==============================================================================

/*
insert_row
  The row and its children take fresh ids in the order they are written. A
symbol cannot hold rows, so one asked to is replaced by its own parent, the new
row going just after it. An index outside the rows, -1 among them, appends.
*/
int
insert_row(
    DSheet&     _sheet,
    int         _parent,
    int         _index,
    const DRow& _row
)
{
    DRow* target = find_row(_sheet,
                            _parent);

    // no row with that id
    if (target == nullptr)
    {
        return 0;
    }

    int index = _index;

    // a symbol cannot hold rows: the new one goes beside it
    if (!can_contain(*target))
    {
        DRow* parent = parent_of(_sheet,
                                 target->id);

        // a symbol with no parent: the root's, which cannot be
        if (parent == nullptr)
        {
            return 0;
        }

        // the symbol's place among its parent's rows
        for (std::size_t i = 0; i < parent->children.size(); ++i)
        {
            // the symbol: the new row goes after it
            if (parent->children[i].id == target->id)
            {
                index = static_cast<int>(i) + 1;
            }
        }

        target = parent;
    }

    DRow added = _row;
    assign_ids(_sheet,
               added);

    const int id = added.id;

    // an index outside the rows: last
    if ( (index < 0) ||
         (static_cast<std::size_t>(index) > target->children.size()) )
    {
        target->children.push_back(std::move(added));
    }
    else
    {
        target->children.insert(target->children.begin() + index,
                                std::move(added));
    }

    return id;
}

/*
remove_row
  From its parent's rows, with all of its own; the root, with no parent, is not
removed.
*/
bool
remove_row(
    DSheet& _sheet,
    int     _id
)
{
    DRow* parent = parent_of(_sheet,
                             _id);

    // the root, or no row with that id
    if (parent == nullptr)
    {
        return false;
    }

    // the row's place among its parent's
    for (std::size_t i = 0; i < parent->children.size(); ++i)
    {
        // the row
        if (parent->children[i].id == _id)
        {
            parent->children.erase(parent->children.begin() +
                                   static_cast<std::ptrdiff_t>(i));

            return true;
        }
    }

    return false;
}

/*
open_groups
  open_within from the row; the root is skipped, as it is always shown open. A
symbol with no rows is nothing to open.
*/
int
open_groups(
    DSheet& _sheet,
    int     _id,
    bool    _open
)
{
    DRow* top = find_row(_sheet,
                         _id);

    // a group, or a range with rows, opens and closes; a symbol with none
    // does not
    if ( (top == nullptr)      ||
         (!can_contain(*top))  ||
         ( (top->kind != DRowKind::group) &&
           (top->children.empty()) ) )
    {
        return 0;
    }

    return open_within(*top,
                       _open,
                       (top == &_sheet.root));
}

/*
move_row
  The row is copied out, removed, and inserted again with its ids kept. A
move later within the same group counts its position before the removal, so
the index the caller sees is the one the row ends up at.
*/
bool
move_row(
    DSheet& _sheet,
    int     _id,
    int     _parent,
    int     _index
)
{
    const DRow* const moving = find_row(_sheet,
                                        _id);
    const DRow* const target = find_row(_sheet,
                                        _parent);

    // nothing moves into itself, nor into its own subtree
    if ( (moving == nullptr)      ||
         (target == nullptr)      ||
         (_id == _sheet.root.id)  ||
         (!can_contain(*target))  ||
         (contains(*moving,
                   _parent)) )
    {
        return false;
    }

    DRow* old_parent = parent_of(_sheet,
                                 _id);
    int   old_index  = -1;

    // the row's place in its old parent
    for (std::size_t i = 0; i < old_parent->children.size(); ++i)
    {
        // the row
        if (old_parent->children[i].id == _id)
        {
            old_index = static_cast<int>(i);
        }
    }

    DRow copy  = *moving;
    int  index = _index;

    // later in its own group: the index, before the row is taken out
    if ( (old_parent->id == _parent) &&
         (index > old_index) )
    {
        --index;
    }

    (void)remove_row(_sheet,
                     _id);

    DRow* destination = find_row(_sheet,
                                 _parent);

    // an index outside the rows: last
    if ( (index < 0) ||
         (static_cast<std::size_t>(index) > destination->children.size()) )
    {
        destination->children.push_back(std::move(copy));
    }
    else
    {
        destination->children.insert(destination->children.begin() + index,
                                     std::move(copy));
    }

    return true;
}


//==============================================================================
// 7.  ALLOCATION
//==============================================================================

/*
next_free_bit
  A symbol stands for its group. The bits held by the symbols directly in the
group, not by those in groups below it; then the lowest bit not among them,
within the tightest range the group is in, however far up.
*/
int
next_free_bit(
    const DSheet& _sheet,
    int           _group
)
{
    const DRow* group = find_row(_sheet,
                                 _group);
    DWide       used;

    // a symbol stands for the group it is in
    if ( (group != nullptr) &&
         (!can_contain(*group)) )
    {
        group = parent_of(const_cast<DSheet&>(_sheet),
                          group->id);
    }

    // no row with that id
    if (group == nullptr)
    {
        return 0;
    }

    // each of the group's own rows
    for (const DRow& child : group->children)
    {
        // not a symbol: holds no bit
        if (child.kind != DRowKind::symbol)
        {
            continue;
        }

        // a bit, or a range
        if (child.def == DDefKind::bit)
        {
            used |= DWide::bit(child.bit);
        }
        else if (child.def == DDefKind::range)
        {
            used |= DWide::run(child.lsb,
                               child.width);
        }
    }

    int         low      = 0;
    int         end      = _sheet.width;
    const DRow* ancestor = group;

    // the tightest range around the group bounds it, even with ordinary
    // groups between them
    while (ancestor != nullptr)
    {
        // a range: its bits bound the group's
        if ( (ancestor->kind == DRowKind::symbol) &&
             (ancestor->def == DDefKind::range) )
        {
            low = std::max(low,
                           ancestor->lsb);
            end = std::min(end,
                           ancestor->lsb + ancestor->width);
        }

        ancestor = parent_of(const_cast<DSheet&>(_sheet),
                             ancestor->id);
    }

    // the lowest bit within those bounds that no symbol holds
    for (int i = low; i < end; ++i)
    {
        // a bit no symbol holds
        if (!used.test(i))
        {
            return i;
        }
    }

    return -1;
}

/*
function_like
  Callable, or with parameters: either makes a function-like macro.
*/
bool
function_like(
    const DRow& _row
)
{
    return ( (_row.callable) ||
             (!_row.params.empty()) );
}

/*
host_data_model
  Read from the compiler that built bitwisedom: a 64-bit long is LP64, a
64-bit pointer beside a 32-bit long is LLP64, and anything else is taken
for a 32-bit target.
*/
DDataModel
host_data_model()
{
    // a 64-bit long
    if constexpr (sizeof(long) == 8)
    {
        return DDataModel::lp64;
    }
    else if constexpr (sizeof(void*) == 8)
    {
        return DDataModel::llp64;
    }
    else
    {
        return DDataModel::ilp32;
    }
}


//==============================================================================
// 8.  WHAT THE GRID SHOWS
//==============================================================================

/*
rule_part
  A switch over the parts, for the rule's own field; -1 for a part there is not.
*/
int
rule_part(
    const DDisplayRule& _rule,
    DShownPart          _part
)
{
    // each part's field
    switch (_part)
    {
        case DShownPart::digits: return _rule.digits;
        case DShownPart::names:  return _rule.names;
        case DShownPart::colour: return _rule.colour;
    }

    return -1;
}

/*
rule_part
  The field to set; colour also stands for a part there is not, so the function
always has one to give.
*/
int&
rule_part(
    DDisplayRule& _rule,
    DShownPart    _part
)
{
    // each part's field
    switch (_part)
    {
        case DShownPart::digits: return _rule.digits;
        case DShownPart::names:  return _rule.names;
        case DShownPart::colour: break;
    }

    return _rule.colour;
}

/*
grid_shows
  A switch over the parts, for the grid's own flag; true for a part there is
not.
*/
bool
grid_shows(
    const DGridSettings& _grid,
    DShownPart           _part
)
{
    // each part's flag
    switch (_part)
    {
        case DShownPart::digits: return _grid.show_digits;
        case DShownPart::names:  return _grid.show_labels;
        case DShownPart::colour: return _grid.show_colours;
    }

    return true;
}

/*
grid_shows
  The flag to set; colour also stands for a part there is not, so the function
always has one to give.
*/
bool&
grid_shows(
    DGridSettings& _grid,
    DShownPart     _part
)
{
    // each part's flag
    switch (_part)
    {
        case DShownPart::digits: return _grid.show_digits;
        case DShownPart::names:  return _grid.show_labels;
        case DShownPart::colour: break;
    }

    return _grid.show_colours;
}

/*
shows
  A switch over the parts; true for a part there is not.
*/
bool
shows(
    const DCellShows& _cell,
    DShownPart        _part
)
{
    // each part's flag
    switch (_part)
    {
        case DShownPart::digits: return _cell.digits;
        case DShownPart::names:  return _cell.names;
        case DShownPart::colour: return _cell.colour;
    }

    return true;
}

/*
lineage
  Up through the parents, the row first; the root is not in it.
*/
std::vector<int>
lineage(
    const DSheet& _sheet,
    int           _id
)
{
    std::vector<int> out;
    const DRow*      at = find_row(_sheet,
                                   _id);

    // up to the root, which is not in it
    while ( (at != nullptr) &&
            (at->id != _sheet.root.id) )
    {
        out.push_back(at->id);
        at = parent_of(const_cast<DSheet&>(_sheet),
                       at->id);
    }

    return out;
}

namespace
{

/**
 * @brief Whether a rule's rows hold a row.
 *
 * @param[in] _rule     the rule.
 * @param[in] _lineage  the row and the groups and ranges it is in, from
 *                      lineage.
 * @return `true` for a rule that names no rows, which covers every row; else
 *         `true` if it names the row or one of those it is in.
 */
bool
covers_row(
    const DDisplayRule&     _rule,
    const std::vector<int>& _lineage
)
{
    // a rule that names no rows: every row
    if (_rule.rows.empty())
    {
        return true;
    }

    // the row, then each group or range it is in
    for (int each : _lineage)
    {
        // one the rule names
        if (std::find(_rule.rows.begin(),
                      _rule.rows.end(),
                      each) !=
            _rule.rows.end())
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether a rule sets no part, and leaves every one as the grid says.
 *
 * @param[in] _rule  the rule.
 * @return `true` if its digits, names and colour are all below 0.
 */
bool
sets_nothing(
    const DDisplayRule& _rule
)
{
    return ( (_rule.digits < 0)  &&
             (_rule.names < 0)   &&
             (_rule.colour < 0) );
}

/**
 * @brief Whether a rule is over just these rows and bits.
 *
 * @param[in] _rule  the rule.
 * @param[in] _rows  the rows, sorted.
 * @param[in] _lsb   the lowest bit; with `_msb` below it, every bit.
 * @param[in] _msb   the highest bit.
 * @return `true` if the rule names those rows, and those bits however every bit
 *         is written.
 */
bool
same_region(
    const DDisplayRule&     _rule,
    const std::vector<int>& _rows,
    int                     _lsb,
    int                     _msb
)
{
    std::vector<int> held = _rule.rows;

    std::sort(held.begin(),
              held.end());

    const bool every_a = (_rule.msb < _rule.lsb);
    const bool every_b = (_msb < _lsb);

    // every bit against a run of bits
    if (every_a != every_b)
    {
        return false;
    }

    return ( (held == _rows) &&
             ( (every_a) ||
               ( (_rule.lsb == _lsb) &&
                 (_rule.msb == _msb) ) ) );
}

}  // anonymous namespace

/*
rules_over
  The rules in the grid's order, the order they apply in.
*/
std::vector<const DDisplayRule*>
rules_over(
    const DGridSettings&    _grid,
    const std::vector<int>& _lineage
)
{
    std::vector<const DDisplayRule*> out;

    // each rule, in order
    for (const DDisplayRule& each : _grid.rules)
    {
        // one over the row
        if (covers_row(each,
                       _lineage))
        {
            out.push_back(&each);
        }
    }

    return out;
}

/*
shown_at
  The grid's three flags, then each rule over the cell's bits in turn, so the
last to set a part wins; -1 sets nothing.
*/
DCellShows
shown_at(
    const DGridSettings&                    _grid,
    const std::vector<const DDisplayRule*>& _over,
    int                                     _lsb,
    int                                     _msb
)
{
    DCellShows out;

    out.digits = _grid.show_digits;
    out.names  = _grid.show_labels;
    out.colour = _grid.show_colours;

    // each rule over the row, in order
    for (const DDisplayRule* each : _over)
    {
        // a rule over every bit, or over any of the cell's
        if ( (each->msb >= each->lsb) &&
             ( (each->msb < _lsb) ||
               (each->lsb > _msb) ) )
        {
            continue;
        }

        // the rule sets the digits
        if (each->digits >= 0)
        {
            out.digits = (each->digits != 0);
        }

        // the rule sets the names
        if (each->names >= 0)
        {
            out.names = (each->names != 0);
        }

        // the rule sets the colour
        if (each->colour >= 0)
        {
            out.colour = (each->colour != 0);
        }
    }

    return out;
}

/*
set_shown
  One rule per region holds a part: a rule over just these rows and bits gives
it up, and the last rule, if it is one of those, takes the value. Otherwise a
new rule is added. With _only, the part is first turned off everywhere else.
Rules left setting nothing are removed.
*/
void
set_shown(
    DGridSettings&          _grid,
    const std::vector<int>& _rows,
    int                     _lsb,
    int                     _msb,
    DShownPart              _part,
    int                     _value,
    bool                    _only
)
{
    std::vector<int> rows = _rows;

    std::sort(rows.begin(),
              rows.end());
    rows.erase(std::unique(rows.begin(),
                           rows.end()),
               rows.end());

    // every bit is written one way
    const bool every = (_msb < _lsb);
    const int  lsb   = every ? 0 : _lsb;
    const int  msb   = every ? -1 : _msb;
    int        value = std::clamp(_value,
                                  -1,
                                  1);

    // only there: nowhere else first
    if (_only)
    {
        grid_shows(_grid,
                   _part) = false;

        // each rule: it sets the part nowhere
        for (DDisplayRule& each : _grid.rules)
        {
            rule_part(each,
                      _part) = -1;
        }

        value = 1;
    }

    // the part taken from every rule over just the region: the last one
    // keeps it, if it is the last rule there is
    for (std::size_t i = 0; i < _grid.rules.size(); ++i)
    {
        DDisplayRule& each = _grid.rules[i];
        const bool    last = (i + 1 == _grid.rules.size());

        // not over just the region
        if (!same_region(each,
                         rows,
                         lsb,
                         msb))
        {
            continue;
        }

        rule_part(each,
                  _part) = (last) ? value : -1;

        // the last rule: given the value
        if (last)
        {
            value = -2;   // given
        }
    }

    // not given yet: a rule of its own
    if (value >= 0)
    {
        DDisplayRule made;

        made.rows = rows;
        made.lsb  = lsb;
        made.msb  = msb;

        rule_part(made,
                  _part) = value;
        _grid.rules.push_back(std::move(made));
    }

    _grid.rules.erase(std::remove_if(_grid.rules.begin(),
                                     _grid.rules.end(),
                                     sets_nothing),
                      _grid.rules.end());

    return;
}

/*
prune_rules
  Each rule's rows that are gone, or the root, are taken out; a rule left with
none is removed, not kept naming none, which would cover every row.
*/
int
prune_rules(
    DSheet& _sheet
)
{
    std::vector<DDisplayRule>& rules   = _sheet.grid.rules;
    std::vector<DDisplayRule>  kept;
    int                        changed = 0;

    kept.reserve(rules.size());

    // each rule
    for (DDisplayRule& each : rules)
    {
        // a rule over every row names none, and keeps naming none
        if (each.rows.empty())
        {
            kept.push_back(std::move(each));

            continue;
        }

        const std::size_t had = each.rows.size();

        each.rows.erase(std::remove_if(each.rows.begin(),
                                       each.rows.end(),
                                       [&_sheet](int _id)
                                       {
                                           return ( (_id == _sheet.root.id) ||
                                                    (find_row(_sheet,
                                                              _id) ==
                                                     nullptr) );
                                       }),
                        each.rows.end());

        // a row taken out
        if (each.rows.size() != had)
        {
            ++changed;
        }

        // one whose rows have all gone covers nothing: it goes too, or it
        // would cover every row
        if (!each.rows.empty())
        {
            kept.push_back(std::move(each));
        }
    }

    rules = std::move(kept);

    return changed;
}


//==============================================================================
// 9.  SPECIAL ROWS
//==============================================================================

/*
special_name
  The word a sheet file writes a kind as.
*/
const char*
special_name(
    DSpecialKind _kind
)
{
    return (_kind == DSpecialKind::usage) ? "usage" : "probe";
}

/*
place_name
  The word a sheet file writes a place as; any other is bottom.
*/
const char*
place_name(
    DSpecialPlace _place
)
{
    // each place's word
    switch (_place)
    {
        case DSpecialPlace::top:
            return "top";

        case DSpecialPlace::tree:
            return "tree";

        case DSpecialPlace::bottom:
            break;
    }

    return "bottom";
}

/*
settle_specials
  One of each kind at least, ids of their own, and anchors only to rows the
sheet has. A row of the tree that is gone is let go of: the row it came
before, for the end of its parent; its parent, for the sheet's own rows.
*/
bool
settle_specials(
    DSheet& _sheet
)
{
    std::vector<DSpecialRow>& specials = _sheet.grid.specials;
    bool                      changed  = false;

    // a kind with none: one, at the bottom, the probe above the usage
    for (int kind = 0; kind < SPECIAL_KIND_COUNT; ++kind)
    {
        const DSpecialKind each  = static_cast<DSpecialKind>(kind);
        bool               found = false;

        // each special row
        for (const DSpecialRow& one : specials)
        {
            found = ( (found) ||
                      (one.kind == each) );
        }

        // none of this kind
        if (!found)
        {
            DSpecialRow made;

            made.kind = each;
            specials.push_back(made);
            changed = true;
        }
    }

    // ids: every one its own, from 1
    int most = 0;

    // each, for the highest id
    for (const DSpecialRow& one : specials)
    {
        most = std::max(most,
                        one.id);
    }

    // each special row
    for (std::size_t i = 0; i < specials.size(); ++i)
    {
        bool taken = (specials[i].id <= 0);

        // each before it, until one has its id
        for (std::size_t j = 0;
             ( (!taken) &&
               (j < i) );
             ++j)
        {
            taken = (specials[j].id == specials[i].id);
        }

        // an id of 0 or below, or one taken: a new one
        if (taken)
        {
            specials[i].id = ++most;
            changed        = true;
        }
    }

    // the anchors: only rows the sheet has, and only a group or range to be
    // in
    for (DSpecialRow& one : specials)
    {
        // a row before it that is gone
        if ( (one.before != 0) &&
             (find_row(_sheet,
                       one.before) == nullptr) )
        {
            one.before = 0;
            changed    = true;
        }

        // a group or range it is in
        if (one.parent != 0)
        {
            const DRow* const holder = find_row(_sheet,
                                                one.parent);

            // gone, or no longer one that holds rows
            if ( (holder == nullptr) ||
                 (!can_contain(*holder)) )
            {
                one.parent = 0;
                changed    = true;
            }
        }
    }

    return changed;
}

/*
find_special
  A walk along the special rows: they are few.
*/
DSpecialRow*
find_special(
    DGridSettings& _grid,
    int            _id
)
{
    // each special row
    for (DSpecialRow& each : _grid.specials)
    {
        // the one asked for
        if (each.id == _id)
        {
            return &each;
        }
    }

    return nullptr;
}

/*
find_special
  The other overload's walk, const.
*/
const DSpecialRow*
find_special(
    const DGridSettings& _grid,
    int                  _id
)
{
    // each special row
    for (const DSpecialRow& each : _grid.specials)
    {
        // the one asked for
        if (each.id == _id)
        {
            return &each;
        }
    }

    return nullptr;
}

/*
add_special
  A copy of where another is, just after it; or pinned at the bottom, last.
Its id is one past the highest.
*/
int
add_special(
    DGridSettings& _grid,
    DSpecialKind   _kind,
    int            _like
)
{
    DSpecialRow made;
    int         most = 0;

    // each, for the highest id
    for (const DSpecialRow& each : _grid.specials)
    {
        most = std::max(most,
                        each.id);
    }

    made.id   = most + 1;
    made.kind = _kind;

    std::size_t at = _grid.specials.size();

    // each special row, for the one to copy
    for (std::size_t i = 0; i < _grid.specials.size(); ++i)
    {
        // the one to copy
        if (_grid.specials[i].id == _like)
        {
            made.place  = _grid.specials[i].place;
            made.parent = _grid.specials[i].parent;
            made.before = _grid.specials[i].before;
            at          = i + 1;

            break;
        }
    }

    _grid.specials.insert(_grid.specials.begin() +
                              static_cast<std::ptrdiff_t>(at),
                          made);

    return made.id;
}

/*
remove_special
  Gone - unless it is the last of its kind, which stays where it was and is
hidden with its kind.
*/
bool
remove_special(
    DGridSettings& _grid,
    int            _id
)
{
    const DSpecialRow* found = find_special(_grid,
                                            _id);

    // no special row with that id
    if (found == nullptr)
    {
        return false;
    }

    const DSpecialKind kind   = found->kind;
    int                others = 0;

    // each, for the others of its kind
    for (const DSpecialRow& each : _grid.specials)
    {
        others += ( (each.kind == kind) &&
                    (each.id != _id) ) ? 1 : 0;
    }

    // the last of its kind: hidden, not removed
    if (others == 0)
    {
        bool&      shown = (kind == DSpecialKind::probe) ? _grid.show_probe
                                                         : _grid.show_usage;
        const bool was   = shown;

        shown = false;

        return was;
    }

    _grid.specials.erase(std::remove_if(_grid.specials.begin(),
                                        _grid.specials.end(),
                                        [_id](const DSpecialRow& _each)
                                        {
                                            return (_each.id == _id);
                                        }),
                         _grid.specials.end());

    return true;
}

/*
place_special
  Where it is shown, and where it stands in the specials' order: just
before another, or last. Pinned, it is anchored to no row.
*/
bool
place_special(
    DGridSettings& _grid,
    int            _id,
    DSpecialPlace  _place,
    int            _parent,
    int            _before,
    int            _ahead
)
{
    std::vector<DSpecialRow>& specials = _grid.specials;
    std::size_t               at       = specials.size();

    // each special row, for the one to move
    for (std::size_t i = 0; i < specials.size(); ++i)
    {
        // the one to move
        if (specials[i].id == _id)
        {
            at = i;

            break;
        }
    }

    // no special row with that id
    if (at == specials.size())
    {
        return false;
    }

    DSpecialRow       moved = specials[at];
    const DSpecialRow was   = moved;

    moved.place  = _place;
    moved.parent = (_place == DSpecialPlace::tree) ? _parent : 0;
    moved.before = (_place == DSpecialPlace::tree) ? _before : 0;

    specials.erase(specials.begin() + static_cast<std::ptrdiff_t>(at));

    std::size_t to = specials.size();

    // each, for the one to go before
    for (std::size_t i = 0; i < specials.size(); ++i)
    {
        // the one to go before
        if ( (_ahead != 0) &&
             (specials[i].id == _ahead) )
        {
            to = i;

            break;
        }
    }

    specials.insert(specials.begin() + static_cast<std::ptrdiff_t>(to),
                    moved);

    return ( (to != at)                    ||
             (was.place  != moved.place)   ||
             (was.parent != moved.parent)  ||
             (was.before != moved.before) );
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
