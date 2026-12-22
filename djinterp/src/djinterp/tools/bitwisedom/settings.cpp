/*******************************************************************************
* djinterp [tools]                                                  settings.cpp
*
* A sheet's settings, by path.
*   Each entry is made by a small factory per kind, from a function that
* reaches the field in a sheet. One reach serves both directions: reading
* takes the field, writing assigns it, so the two cannot disagree on which
* field a path names. A setting whose value is not one field - the symbols
* column's, which is three; the array words, which are a power of two -
* has its own read and write.
*   As text, a number is read and written with the C library's
* locale-independent conversions, std::from_chars and std::to_chars, where
* the library has them for reals, and otherwise by strtod in the "C" locale
* a program starts in.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/settings.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/settings.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>     // std::clamp
#include <cctype>        // std::tolower
#include <charconv>      // std::from_chars, std::to_chars
#include <cmath>         // std::lround, std::isfinite
#include <cstddef>       // std::size_t
#include <cstdio>        // std::snprintf
#include <cstdlib>       // std::strtod
#include <string>        // std::string, std::to_string
#include <system_error>  // std::errc
#include <utility>       // std::move
#include <vector>        // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/bits.hpp"  // format_dec
#include "../../../../inc/djinterp/tools/bitwisedom/codegen.hpp"  // standard_name, is_cpp
#include "../../../../inc/djinterp/tools/bitwisedom/persist.hpp"  // sheet_object, sheet_from_object


namespace bitwisedom
{

namespace
{


//==============================================================================
// 1.  THE REGISTRY
//==============================================================================

// DWords
//   type: the words of a choice, one for each of its values, in order.
using DWords = std::vector<std::string>;

/**
 * @brief Makes a setting over a bool.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _label  its label, as a panel shows it.
 * @param[in] _reach  the field it reads and writes.
 * @param[in] _help   its help.
 * @return the setting.
 */
template<typename Reach>
DSheetSetting
flag(
    const char* _path,
    const char* _label,
    Reach       _reach,
    const char* _help = ""
)
{
    DSheetSetting made;
    made.path  = _path;
    made.label = _label;
    made.kind  = DSettingKind::flag;
    made.help  = _help;
    made.read  = [_reach](const DSheet& _sheet)
    {
        return _reach(const_cast<DSheet&>(_sheet)) ? 1.0 : 0.0;
    };
    made.write = [_reach](DSheet& _sheet, double _value)
    {
        _reach(_sheet) = (_value != 0.0);
    };

    return made;
}

/**
 * @brief Makes a setting over an int, held to its bounds.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _label  its label, as a panel shows it.
 * @param[in] _low    its lowest value.
 * @param[in] _high   its highest.
 * @param[in] _reach  the field it reads and writes.
 * @return the setting.
 */
template<typename Reach>
DSheetSetting
integer(
    const char* _path,
    const char* _label,
    int         _low,
    int         _high,
    Reach       _reach
)
{
    DSheetSetting made;
    made.path  = _path;
    made.label = _label;
    made.kind  = DSettingKind::integer;
    made.low   = _low;
    made.high  = _high;
    made.read  = [_reach](const DSheet& _sheet)
    {
        return static_cast<double>(_reach(const_cast<DSheet&>(_sheet)));
    };
    made.write = [_reach, _low, _high](DSheet& _sheet, double _value)
    {
        _reach(_sheet) = static_cast<int>(
            std::clamp<long>(std::lround(_value),
                             _low,
                             _high));
    };

    return made;
}

/**
 * @brief Makes a setting over a float, held to its bounds.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _label  its label, as a panel shows it.
 * @param[in] _low    its lowest value.
 * @param[in] _high   its highest.
 * @param[in] _reach  the field it reads and writes.
 * @param[in] _help   its help.
 * @return the setting.
 */
template<typename Reach>
DSheetSetting
real(
    const char* _path,
    const char* _label,
    double      _low,
    double      _high,
    Reach       _reach,
    const char* _help = ""
)
{
    DSheetSetting made;
    made.path  = _path;
    made.label = _label;
    made.help  = _help;
    made.kind  = DSettingKind::real;
    made.low   = _low;
    made.high  = _high;
    made.read  = [_reach](const DSheet& _sheet)
    {
        return static_cast<double>(_reach(const_cast<DSheet&>(_sheet)));
    };
    made.write = [_reach, _low, _high](DSheet& _sheet, double _value)
    {
        _reach(_sheet) = static_cast<float>(std::clamp(_value,
                                                       _low,
                                                       _high));
    };

    return made;
}

/**
 * @brief Makes a setting over a real the theme and scheme choose while it is
 *        negative: as real, but a value below its bounds is written as -1, the
 *        theme's again.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _label  its label, as a panel shows it.
 * @param[in] _low    its lowest value.
 * @param[in] _high   its highest.
 * @param[in] _reach  the field it reads and writes.
 * @return the setting.
 */
template<typename Reach>
DSheetSetting
theme_real(
    const char* _path,
    const char* _label,
    double      _low,
    double      _high,
    Reach       _reach
)
{
    DSheetSetting made = real(_path,
                              _label,
                              _low,
                              _high,
                              _reach);

    made.automatic = true;
    made.write     = [_reach, _low, _high](DSheet& _sheet, double _value)
    {
        _reach(_sheet) = (_value < _low)
                         ? -1.0f
                         : static_cast<float>(std::clamp(_value,
                                                         _low,
                                                         _high));
    };

    return made;
}

/**
 * @brief Makes a setting over a packed colour, the theme's and scheme's while
 *        it is 0.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _label  its label, as a panel shows it.
 * @param[in] _reach  the field it reads and writes.
 * @return the setting.
 */
template<typename Reach>
DSheetSetting
colour(
    const char* _path,
    const char* _label,
    Reach       _reach
)
{
    DSheetSetting made;
    made.path      = _path;
    made.label     = _label;
    made.kind      = DSettingKind::colour;
    made.automatic = true;
    made.read      = [_reach](const DSheet& _sheet)
    {
        return static_cast<double>(_reach(const_cast<DSheet&>(_sheet)));
    };
    made.write     = [_reach](DSheet& _sheet, double _value)
    {
        _reach(_sheet) = static_cast<DRgba>(
            std::clamp(_value,
                       0.0,
                       4294967295.0));
    };

    return made;
}

/**
 * @brief Makes a setting over an enumeration.
 *
 * @param[in] _path     the setting's path.
 * @param[in] _label    its label, as a panel shows it.
 * @param[in] _choices  the choices, as a panel shows them.
 * @param[in] _words    their words.
 * @param[in] _reach    the field it reads and writes.
 * @param[in] _first    the enumeration's first choice.
 * @return the setting.
 *
 * a setting over an enumeration whose first choice is _first.
 */
template<typename Enum,
         typename Reach>
DSheetSetting
choice(
    const char*              _path,
    const char*              _label,
    std::vector<std::string> _choices,
    DWords                   _words,
    Reach                    _reach,
    int                      _first = 0
)
{
    DSheetSetting made;
    made.path    = _path;
    made.label   = _label;
    made.kind    = DSettingKind::choice;
    made.high    = static_cast<double>(_choices.size()) - 1.0;
    made.choices = std::move(_choices);
    made.words   = std::move(_words);
    made.read    = [_reach, _first](const DSheet& _sheet)
    {
        return static_cast<double>(
            static_cast<int>(_reach(const_cast<DSheet&>(_sheet))) - _first);
    };
    made.write   = [_reach, _first, count = made.choices.size()](
                     DSheet& _sheet,
                     double _value)
    {
        const long index = std::clamp<long>(std::lround(_value),
                                            0,
                                            static_cast<long>(count) - 1);

        _reach(_sheet) = static_cast<Enum>(static_cast<int>(index) + _first);
    };

    return made;
}

/**
 * @brief Makes a setting over a string.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _label  its label, as a panel shows it.
 * @param[in] _reach  the field it reads and writes.
 * @return the setting.
 */
template<typename Reach>
DSheetSetting
text(
    const char* _path,
    const char* _label,
    Reach       _reach
)
{
    DSheetSetting made;
    made.path       = _path;
    made.label      = _label;
    made.kind       = DSettingKind::text;
    made.read       = [](const DSheet&) { return 0.0; };
    made.read_text  = [_reach](const DSheet& _sheet)
    {
        return _reach(const_cast<DSheet&>(_sheet));
    };
    made.write      = [](DSheet&, double) {};
    made.write_text = [_reach](DSheet& _sheet, const std::string& _value)
    {
        _reach(_sheet) = _value;
    };

    return made;
}

/**
 * @brief Writes a label as a word: lower case, each run of anything but letters
 *        and digits one underscore.
 *
 * @param[in] _label  the label.
 * @return the word.
 *
 * a label as a word: lower case, each run of anything but letters and digits
 * one underscore - "Colour-blind safe" is colour_blind_safe.
 */
std::string
word_of(
    const std::string& _label
)
{
    std::string out;
    bool        gap = false;

    // each character of the label
    for (const char each : _label)
    {
        const unsigned char c = static_cast<unsigned char>(each);

        // a letter or a digit, after the gap before it
        if ( ( (c >= 'a') &&
               (c <= 'z') )  ||
             ( (c >= 'A') &&
               (c <= 'Z') )  ||
             ( (c >= '0') &&
               (c <= '9') ) )
        {
            // a gap before it, and something already written: an underscore
            if ( (gap) &&
                 (!out.empty()) )
            {
                out += '_';
            }

            out += static_cast<char>(std::tolower(c));
            gap = false;
        }
        else
        {
            gap = true;
        }
    }

    return out;
}

/**
 * @brief Adds the four settings of one kind of grid line.
 *
 * @param[in,out] _out     the table, added to.
 * @param[in]     _key     the line's key.
 * @param[in,out] _member  the grid's member for it.
 */
void
line(
    std::vector<DSheetSetting>& _out,
    const std::string&          _key,
    DLineSpec DGridSettings::*  _member
)
{
    static std::vector<std::string> paths;

    // the paths must outlive the settings that point at them
    paths.push_back("grid." + _key + ".show");
    paths.push_back("grid." + _key + ".thickness");
    paths.push_back("grid." + _key + ".colour");
    paths.push_back("grid." + _key + ".style");

    const std::size_t at = paths.size() - 4;

    _out.push_back(flag(paths[at].c_str(),
                        "show",
                        [_member](DSheet& _s) -> bool&
                        {
                            return (_s.grid.*_member).show;
                        }));
    _out.push_back(real(paths[at + 1].c_str(),
                        "thickness",
                        0.5,
                        6.0,
                        [_member](DSheet& _s) -> float&
                        {
                            return (_s.grid.*_member).thickness;
                        }));
    _out.push_back(colour(paths[at + 2].c_str(),
                          "colour",
                          [_member](DSheet& _s) -> DRgba&
                          {
                              return (_s.grid.*_member).colour;
                          }));
    _out.push_back(choice<DLineStyle>(
        paths[at + 3].c_str(), "style", { "solid", "dashed", "dotted" },
        { "solid", "dashed", "dotted" },
        [_member](DSheet& _s) -> DLineStyle&
        {
            return (_s.grid.*_member).style;
        }));

    return;
}

/**
 * @brief Adds the sheet's own settings: its names, its width and its numbering.
 *
 * @param[in,out] _out  the table, added to.
 */
void
sheet_part(
    std::vector<DSheetSetting>& _out
)
{
    _out.push_back(text("sheet.title",
                        "Title",
                        [](DSheet& _s) -> std::string& { return _s.title; }));
    _out.push_back(integer("sheet.width",
                           "Width (bits)",
                           1,
                           MAX_WIDTH,
                           [](DSheet& _s) -> int& { return _s.width; }));
    _out.push_back(choice<DNumbering>(
        "sheet.numbering", "Bit numbering", { "LSB 0", "MSB 0" },
        { "lsb0", "msb0" },
        [](DSheet& _s) -> DNumbering& { return _s.bits; }));
    _out.push_back(flag("sheet.msb_left",
                        "MSB on the left",
                        [](DSheet& _s) -> bool& { return _s.msb_left; }));
    _out.push_back(choice<DByteOrder>(
        "sheet.bytes", "Byte numbering", { "byte 0 lowest", "byte 0 highest" },
        { "little", "big" },
        [](DSheet& _s) -> DByteOrder& { return _s.bytes; }));
    _out.push_back(text("sheet.prefix",
                        "Name prefix",
                        [](DSheet& _s) -> std::string& { return _s.prefix; }));
    _out.push_back(text("sheet.suffix",
                        "Name suffix",
                        [](DSheet& _s) -> std::string& { return _s.suffix; }));
    _out.push_back(text("sheet.trim_both",
                        "Both ends",
                        [](DSheet& _s) -> std::string&
                        {
                            return _s.trim_both;
                        }));
    _out.push_back(text("sheet.trim_left",
                        "Left only",
                        [](DSheet& _s) -> std::string&
                        {
                            return _s.trim_left;
                        }));
    _out.push_back(text("sheet.trim_right",
                        "Right only",
                        [](DSheet& _s) -> std::string&
                        {
                            return _s.trim_right;
                        }));
    _out.push_back(text("sheet.environment",
                        "Environment",
                        [](DSheet& _s) -> std::string&
                        {
                            return _s.environment;
                        }));

    return;
}

/**
 * @brief Adds the grid's lines.
 *
 * @param[in,out] _out  the table, added to.
 */
void
lines_part(
    std::vector<DSheetSetting>& _out
)
{
    _out.push_back(flag("grid.lines",
                        "Grid lines",
                        [](DSheet& _s) -> bool& { return _s.grid.lines; },
                        "every grid line at once"));
    _out.push_back(flag("grid.lines_past_rows",
                        "Lines past the last row",
                        [](DSheet& _s) -> bool&
                        {
                            return _s.grid.lines_past_rows;
                        },
                        "the bits' lines run on below the last row, down "
                        "the room above the rows pinned at the bottom; off, "
                        "they stop where the rows do"));
    line(_out,
         "minor",
         &DGridSettings::minor);
    line(_out,
         "major",
         &DGridSettings::major);
    line(_out,
         "rows",
         &DGridSettings::rows);
    line(_out,
         "groups",
         &DGridSettings::groups);
    line(_out,
         "segments",
         &DGridSettings::segments);
    line(_out,
         "border",
         &DGridSettings::border);
    _out.push_back(integer("grid.major_every",
                           "Major line every",
                           2,
                           32,
                           [](DSheet& _s) -> int&
                           {
                               return _s.grid.major_every;
                           }));

    return;
}

/**
 * @brief Adds the grid's cells and columns.
 *
 * @param[in,out] _out  the table, added to.
 */
void
cells_part(
    std::vector<DSheetSetting>& _out
)
{
    _out.push_back(flag("grid.square_cells",
                        "Proportional cells",
                        [](DSheet& _s) -> bool&
                        {
                            return _s.grid.square_cells;
                        },
                        "every row as tall as a bit's cell is wide, times "
                        "the share below - 100% for square cells: the "
                        "rows follow the cells' width, and the cell height "
                        "is not used"));
    _out.push_back(real("grid.cell_ratio",
                        "Row height, of cell width",
                        0.4,
                        1.5,
                        [](DSheet& _s) -> float&
                        {
                            return _s.grid.cell_ratio;
                        },
                        "with proportional cells, how tall a row is for a "
                        "bit's cell's width: 1.0 is square, 0.8 a fifth "
                        "shorter"));
    _out.push_back(real("grid.cell_width",
                        "Cell width",
                        8.0,
                        56.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.grid.cell_width;
                        },
                        "a bit's cell's width; set by hand, it is the width "
                        "the cells take, and the room to spare goes to "
                        "nothing"));
    _out.push_back(real("grid.cell_height",
                        "Cell height",
                        12.0,
                        56.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.grid.cell_height;
                        }));
    _out.push_back(real("grid.cell_gap",
                        "Cell gap",
                        0.0,
                        8.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.grid.cell_gap;
                        }));
    _out.push_back(real("grid.rounding",
                        "Rounding",
                        0.0,
                        12.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.grid.rounding;
                        }));
    _out.push_back(real("grid.name_width",
                        "Name column",
                        80.0,
                        1000.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.grid.name_width;
                        }));
    _out.push_back(real("grid.value_width",
                        "Value column",
                        0.0,
                        600.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.grid.value_width;
                        }));
    _out.push_back(real("grid.indent",
                        "Indent",
                        0.0,
                        40.0,
                        [](DSheet& _s) -> float& { return _s.grid.indent; }));

    return;
}

/**
 * @brief Makes the automatic segments' setting: a choice of 0, 4, 8 and 16
 *        bits.
 *
 * @return the setting.
 *
 * the automatic segments: a choice whose values are 0, 4, 8 and 16 bits.
 */
DSheetSetting
segments_setting()
{
    DSheetSetting made;

    made.path    = "grid.auto_segments";
    made.label   = "Automatic segments";
    made.kind    = DSettingKind::choice;
    made.choices = { "none", "nibbles", "bytes", "half-words" };
    made.words   = { "none", "nibbles", "bytes", "half_words" };
    made.high    = 3.0;
    made.read    = [](const DSheet& _s)
    {
        return (_s.grid.auto_segments == 4)  ? 1.0
             : (_s.grid.auto_segments == 8)  ? 2.0
             : (_s.grid.auto_segments == 16) ? 3.0
                                             : 0.0;
    };
    made.write   = [](DSheet& _s, double _value)
    {
        const long index = std::lround(_value);

        _s.grid.auto_segments = (index == 1) ? 4
                              : (index == 2) ? 8
                              : (index == 3) ? 16
                                             : 0;
    };

    return made;
}

/**
 * @brief Makes the setting of what the symbols column writes for each row.
 *
 * @return the setting.
 *
 * what the symbols column writes for each row - the buttons over it, and their
 * menu: its symbol name, its own name, or its value, written as the header
 * writes it or, lined up, every row alike. Values leave the macro names alone,
 * which still say how a range's name is written across its cells; one choice is
 * one setting, and one step to undo.
 */
DSheetSetting
names_by_setting()
{
    DSheetSetting made;

    made.path    = "grid.names_by";
    made.label   = "Symbols by";
    made.kind    = DSettingKind::choice;
    made.choices = { "symbol name", "name", "value, as written",
                     "value in hex", "value in decimal",
                     "value in binary", "value as a shifted run",
                     "value as the bits it sets" };
    made.words   = { "symbol", "name", "value", "hex", "dec", "bin",
                     "shift", "bits" };
    made.high    = static_cast<double>(NAMES_BY_VALUE +
                                       VALUE_FORM_COUNT - 1);
    made.help    = "what the symbols column writes for each row: its "
                   "symbol name, its own name, or its value - as the "
                   "header writes it, or every row alike, lined up";
    made.read    = [](const DSheet& _s)
    {
        return (_s.grid.names_by_value)
                   ? static_cast<double>(NAMES_BY_VALUE +
                                         static_cast<int>(
                                             _s.grid.names_value_form))
             : (_s.grid.full_names) ? 0.0
                                    : 1.0;
    };
    made.write   = [](DSheet& _s, double _value)
    {
        const long index = std::clamp<long>(
            std::lround(_value),
            0,
            NAMES_BY_VALUE + VALUE_FORM_COUNT - 1);

        _s.grid.names_by_value = (index >= NAMES_BY_VALUE);

        // by value, the form it is written in; else the macro names, which
        // values leave as they were
        if (index >= NAMES_BY_VALUE)
        {
            _s.grid.names_value_form =
                static_cast<DValueForm>(index - NAMES_BY_VALUE);
        }
        else
        {
            _s.grid.full_names = (index == 0);
        }
    };

    return made;
}

// DGridFlag
//   struct: a grid's flag as a setting: the member it reads and writes, its
// path, its label and its help.
struct DGridFlag
{
    const char*           path;
    const char*           label;
    bool DGridSettings::* member;
    const char*           help;
};

// DColourRole
//   struct: a colour's role as a setting: the member it reads and writes, its
// path and its label.
struct DColourRole
{
    const char*              path;
    const char*              label;
    DRgba DColourSettings::* member;
};

// DGenFlag
//   struct: the generator's flag as a setting: the member it reads and writes,
// its path and its label.
struct DGenFlag
{
    const char*          path;
    const char*          label;
    bool DGenSettings::* member;
};

// DGenText
//   struct: the generator's text as a setting: the member it reads and writes,
// its path and its label.
struct DGenText
{
    const char*                 path;
    const char*                 label;
    std::string DGenSettings::* member;
};

// grid_flags
//   constant: the grid's flags, as its Columns panel lists them.
const DGridFlag grid_flags[] = {
    { "grid.show_indices", "Bit indices", &DGridSettings::show_indices, "" },
    { "grid.show_digits", "Digits in cells", &DGridSettings::show_digits,
      "" },
    { "grid.show_names", "Symbols column", &DGridSettings::show_names, "" },
    { "grid.show_values", "Value column", &DGridSettings::show_values, "" },
    { "grid.show_bits", "Bit/byte visualizer", &DGridSettings::show_bits,
      "" },
    { "grid.values_first", "Value before Symbols",
      &DGridSettings::values_first, "" },
    { "grid.show_labels", "Names across ranges", &DGridSettings::show_labels,
      "" },
    { "grid.show_colours", "Colours in cells", &DGridSettings::show_colours,
      "the rows' colours in their cells: off, their bits are drawn plain - "
      "the grid's display rules may show them in places" },
    { "grid.show_cell_boxes", "Cell boxes", &DGridSettings::show_cell_boxes,
      "draw each cell as its own rounded box" },
    { "grid.show_probe", "Probe row", &DGridSettings::show_probe, "" },
    { "grid.show_usage", "Usage row", &DGridSettings::show_usage, "" },
    { "grid.full_names", "Macro names in the grid",
      &DGridSettings::full_names, "" } };

// colour_roles
//   constant: the colours a role takes, the theme's while they are 0.
const DColourRole colour_roles[] = {
    { "colours.accent", "Accent", &DColourSettings::accent },
    { "colours.empty_cell", "Empty cell", &DColourSettings::empty_cell },
    { "colours.collision", "Collision", &DColourSettings::collision },
    { "colours.probe", "Probe", &DColourSettings::probe },
    { "colours.selection", "Selection", &DColourSettings::selection },
    { "colours.hover", "Hover", &DColourSettings::hover },
    { "colours.ghost", "Preview outline", &DColourSettings::ghost } };

// gen_flags / gen_texts
//   constants: the generator's flags and texts, as its panel lists them.
const DGenFlag gen_flags[] = {
    { "gen.upper_hex", "Upper-case hex", &DGenSettings::upper_hex },
    { "gen.upper_suffix", "Upper-case suffix", &DGenSettings::upper_suffix },
    { "gen.pad", "Pad to the width", &DGenSettings::pad },
    { "gen.banner", "Banner", &DGenSettings::banner },
    { "gen.guard", "Include guard", &DGenSettings::guard },
    { "gen.pragma_once", "#pragma once instead", &DGenSettings::pragma_once },
    { "gen.comments", "Briefs", &DGenSettings::comments },
    { "gen.sections", "Numbered sections", &DGenSettings::sections },
    { "gen.align", "Align values", &DGenSettings::align } };

const DGenText gen_texts[] = {
    { "gen.file_name", "File name", &DGenSettings::file_name },
    { "gen.guard_name", "Guard (empty: derived)", &DGenSettings::guard_name },
    { "gen.name_space", "C++ namespace", &DGenSettings::name_space },
    { "gen.author", "Author", &DGenSettings::author } };

/**
 * @brief Adds the grid's columns, labels and order.
 *
 * @param[in,out] _out  the table, added to.
 */
void
columns_part(
    std::vector<DSheetSetting>& _out
)
{
    _out.push_back(segments_setting());
    _out.push_back(integer("grid.index_every",
                           "Label every n bits",
                           1,
                           16,
                           [](DSheet& _s) -> int&
                           {
                               return _s.grid.index_every;
                           }));

    // each of the grid's flags
    for (const DGridFlag& each : grid_flags)
    {
        bool DGridSettings::* const member = each.member;

        _out.push_back(flag(each.path,
                            each.label,
                            [member](DSheet& _s) -> bool&
                            {
                                return _s.grid.*member;
                            },
                            each.help));
    }

    _out.push_back(names_by_setting());

    return;
}

/**
 * @brief Adds the order the rows are shown in, and what is drawn of what is
 *        unused.
 *
 * @param[in,out] _out  the table, added to.
 *
 * the order the rows are shown in, and what is drawn of what is unused: the
 * sheet's own order, or each group's sorted - the grid and the tree alike, the
 * header never.
 */
void
order_part(
    std::vector<DSheetSetting>& _out
)
{
    DSheetSetting sort_by = choice<DSortKey>(
        "grid.sort_by", "Sort the rows by",
        { "the sheet's own order", "symbol name", "name", "short name",
          "value", "lowest bit", "width", "kind", "note" },
        { "sheet", "symbol", "name", "short_name", "value", "lowest",
          "width", "kind", "note" },
        [](DSheet& _s) -> DSortKey& { return _s.grid.sort_by; });

    sort_by.help = "the order the grid and the tree show each group's rows "
                   "in: the sheet's own, or sorted - groups first, a row "
                   "the key says nothing of last. The header keeps the "
                   "sheet's order";
    _out.push_back(std::move(sort_by));
    _out.push_back(flag("grid.sort_descending",
                        "Sort descending",
                        [](DSheet& _s) -> bool&
                        {
                            return _s.grid.sort_descending;
                        },
                        "sorted from the last to the first: Z to A, the "
                        "largest value first"));
    _out.push_back(flag("grid.abbreviate_unused",
                        "Abbreviate unused runs",
                        [](DSheet& _s) -> bool&
                        {
                            return _s.grid.abbreviate_unused;
                        },
                        "runs of bits no visible row uses shrink to one "
                        "narrow column"));
    _out.push_back(integer("grid.unused_run",
                           "Shortest run abbreviated",
                           2,
                           32,
                           [](DSheet& _s) -> int&
                           {
                               return _s.grid.unused_run;
                           }));
    _out.push_back(choice<DCollapsedStyle>(
        "grid.collapsed", "A collapsed segment shows",
        { "its bits in hex", "a dot where set", "how many are set",
          "nothing" },
        { "hex", "dots", "count", "blank" },
        [](DSheet& _s) -> DCollapsedStyle& { return _s.grid.collapsed; }));

    DSheetSetting fill = choice<DGridFill>(
        "grid.fill", "Room to spare goes to",
        { "the bits' cells", "the name column", "nothing" },
        { "cells", "names", "none" },
        [](DSheet& _s) -> DGridFill& { return _s.grid.fill; });

    fill.help = "when the grid is wider than its columns need: the cells "
                "widen alike, or the name column takes it all, or the grid "
                "ends where its columns do";
    _out.push_back(std::move(fill));

    return;
}

/**
 * @brief Adds the sheet's colours.
 *
 * @param[in,out] _out  the table, added to.
 *
 * the sheet's colours: the theme is the window's (the Theme menu); the palette,
 * the scheme's unless the sheet chooses one.
 */
void
colours_part(
    std::vector<DSheetSetting>& _out
)
{
    std::vector<std::string> palettes = { "the scheme's" };
    DWords                   named    = { "scheme" };

    // each colour scheme, by its name and its word
    for (int i = 0; i < SCHEME_COUNT; ++i)
    {
        palettes.emplace_back(scheme_name(i));
        named.push_back(word_of(scheme_name(i)));
    }

    DSheetSetting palette = choice<int>(
        "colours.palette", "Palette", palettes, named,
        [](DSheet& _s) -> int& { return _s.colours.palette; },
        -1);

    palette.help = "the colours rows are given when they have none of "
                   "their own; the scheme's follows the Theme menu";
    _out.push_back(std::move(palette));
    _out.push_back(theme_real("colours.saturation",
                              "Saturation",
                              0.0,
                              1.0,
                              [](DSheet& _s) -> float&
                              {
                                  return _s.colours.saturation;
                              }));
    _out.push_back(theme_real("colours.value",
                              "Brightness",
                              0.1,
                              1.0,
                              [](DSheet& _s) -> float&
                              {
                                  return _s.colours.value;
                              }));
    _out.push_back(choice<DColourMode>(
        "colours.mode", "Colour set bits by",
        { "their row", "their group", "their kind", "the accent" },
        { "row", "group", "kind", "accent" },
        [](DSheet& _s) -> DColourMode& { return _s.colours.mode; }));
    _out.push_back(real("colours.set_alpha",
                        "Set-bit opacity",
                        0.1,
                        1.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.colours.set_alpha;
                        }));
    _out.push_back(real("colours.range_alpha",
                        "Range tint",
                        0.0,
                        1.0,
                        [](DSheet& _s) -> float&
                        {
                            return _s.colours.range_alpha;
                        }));
    // each colour's role
    for (const DColourRole& each : colour_roles)
    {
        DRgba DColourSettings::* const member = each.member;

        _out.push_back(colour(each.path,
                              each.label,
                              [member](DSheet& _s) -> DRgba&
                              {
                                  return _s.colours.*member;
                              }));
    }

    return;
}

/**
 * @brief Makes the language level's setting, which decides the language as
 *        well.
 *
 * @return the setting.
 */
DSheetSetting
level_setting()
{
    std::vector<std::string> levels;
    DWords                   named;

    // each language level's word
    for (int i = 0; i < STANDARD_COUNT; ++i)
    {
        const char* const name = standard_name(static_cast<DStandard>(i));
        std::string       word;

        // "C++17" is cpp17, "C99" c99, as the sheet file writes them
        for (const char* at = name; *at != '\0'; ++at)
        {
            word += (*at == '+')
                    ? 'p'
                    : static_cast<char>(std::tolower(
                          static_cast<unsigned char>(*at)));
        }

        levels.emplace_back(name);
        named.push_back(word);
    }

    DSheetSetting made = choice<DStandard>(
        "gen.level", "Language level", levels, named,
        [](DSheet& _s) -> DStandard& { return _s.gen.level; });

    made.write = [](DSheet& _s, double _value)
    {
        const long index = std::clamp<long>(std::lround(_value),
                                            0,
                                            STANDARD_COUNT - 1);

        // the level decides the language
        _s.gen.level = static_cast<DStandard>(index);
        _s.gen.lang  = is_cpp(_s.gen.level) ? DLanguage::cpp : DLanguage::c;
    };

    return made;
}

/**
 * @brief Makes the setting of a wide sheet's words: 8, 16, 32 or 64 bits.
 *
 * @return the setting.
 *
 * a wide sheet's arrays: words of 8, 16, 32 or 64 bits.
 */
DSheetSetting
word_setting()
{
    DSheetSetting made;

    made.path    = "gen.word";
    made.label   = "Array words";
    made.kind    = DSettingKind::choice;
    made.choices = { "8 bits", "16 bits", "32 bits", "64 bits" };
    made.words   = { "8", "16", "32", "64" };
    made.high    = 3.0;
    made.help    = "a sheet wider than an integer is written as an array "
                   "of words this wide";
    made.read    = [](const DSheet& _s)
    {
        // each word width
        switch (word_bits(_s))
        {
            case 8:  return 0.0;
            case 16: return 1.0;
            case 64: return 3.0;
            default: return 2.0;
        }
    };
    made.write   = [](DSheet& _s, double _value)
    {
        const long index = std::clamp<long>(std::lround(_value),
                                            0,
                                            3);

        _s.gen.word = 8 << index;
    };

    return made;
}

/**
 * @brief Adds how the header is written.
 *
 * @param[in,out] _out  the table, added to.
 */
void
generator_part(
    std::vector<DSheetSetting>& _out
)
{
    _out.push_back(level_setting());
    _out.push_back(choice<DGenForm>(
        "gen.form", "Form", { "macros", "C++ constants" },
        { "macros", "constants" },
        [](DSheet& _s) -> DGenForm& { return _s.gen.form; }));
    _out.push_back(choice<DGenStyle>(
        "gen.style", "Style", { "djinterp", "plain" },
        { "djinterp", "plain" },
        [](DSheet& _s) -> DGenStyle& { return _s.gen.style; }));
    _out.push_back(choice<DRadix>(
        "gen.base", "Literals in", { "hex", "decimal", "octal", "binary",
                                     "shifts" },
        { "hex", "dec", "oct", "bin", "shift" },
        [](DSheet& _s) -> DRadix& { return _s.gen.base; }));
    _out.push_back(choice<DIntSuffix>(
        "gen.suffix", "Integer suffix", { "none", "u", "ul", "ull" },
        { "none", "u", "ul", "ull" },
        [](DSheet& _s) -> DIntSuffix& { return _s.gen.suffix; }));
    // each of the generator's flags
    for (const DGenFlag& each : gen_flags)
    {
        bool DGenSettings::* const member = each.member;

        _out.push_back(flag(each.path,
                            each.label,
                            [member](DSheet& _s) -> bool&
                            {
                                return _s.gen.*member;
                            }));
    }

    // each of its texts
    for (const DGenText& each : gen_texts)
    {
        std::string DGenSettings::* const member = each.member;

        _out.push_back(text(each.path,
                            each.label,
                            [member](DSheet& _s) -> std::string&
                            {
                                return _s.gen.*member;
                            }));
    }

    _out.push_back(word_setting());

    DSheetSetting model = choice<DDataModel>(
        "gen.model", "Data model",
        { "LP64 (Linux, macOS)", "LLP64 (Windows)", "ILP32 (32-bit)" },
        { "lp64", "llp64", "ilp32" },
        [](DSheet& _s) -> DDataModel& { return _s.gen.model; });

    model.help = "the widths C leaves to the target - long's, a "
                 "pointer's - as macros are evaluated";
    _out.push_back(std::move(model));

    return;
}

/**
 * @brief Makes the table, in the order the window's panels list it.
 *
 * @return the table.
 */
std::vector<DSheetSetting>
make_settings()
{
    std::vector<DSheetSetting> out;

    sheet_part(out);
    lines_part(out);
    cells_part(out);
    columns_part(out);
    order_part(out);
    colours_part(out);
    generator_part(out);

    return out;
}


//==============================================================================
// 2.  AS TEXT
//==============================================================================

// AUTOMATIC
//   constant: the word for the theme's and scheme's choice.
const char* const AUTOMATIC = "auto";

/**
 * @brief Lowers ASCII text's case.
 *
 * @param[in] _text  the text.
 * @return the text.
 *
 * ASCII text in lower case.
 */
std::string
lowered(
    const std::string& _text
)
{
    std::string out = _text;

    // each character, lower-cased
    for (char& each : out)
    {
        each = static_cast<char>(std::tolower(static_cast<unsigned char>(
                   each)));
    }

    return out;
}

/**
 * @brief Takes the `_`s out of a run of digits.
 *
 * @param[in]  _text    the text.
 * @param[in]  _at      where the digits begin.
 * @param[out] _digits  the characters from `_at`, without their `_`s.
 * @return `true` if each `_` stood between two other characters.
 */
bool
separated_digits(
    const std::string& _text,
    std::size_t        _at,
    std::string&       _digits
)
{
    bool last_digit = false;

    // each character from `_at`
    for (std::size_t at = _at; at < _text.size(); ++at)
    {
        const char each  = _text[at];
        const bool apart = ( (each == '_')             &&
                             (last_digit)              &&
                             (at + 1u < _text.size())  &&
                             (_text[at + 1u] != '_') );

        // a `_` not between two others
        if ( (each == '_') &&
             (!apart) )
        {
            return false;
        }

        _digits    += (each == '_') ? std::string() : std::string(1u,
                                                                  each);
        last_digit = (each != '_');
    }

    return true;
}

/**
 * @brief Reads an integer as the command line writes one.
 *
 * @param[in]  _text   the text: a sign, then decimal digits, or 0x, 0o or 0b
 *                     and the base's digits, `_` between digits; a leading zero
 *                     is not octal.
 * @param[out] _value  the value.
 * @return `true` if the text is such an integer, within what a long holds.
 */
bool
read_whole(
    const std::string& _text,
    long&              _value
)
{
    std::size_t at       = 0;
    const bool  negative = ( (!_text.empty()) &&
                             (_text[0] == '-') );

    at += ( (!_text.empty()) &&
            ( (_text[0] == '-') ||
              (_text[0] == '+') ) ) ? 1u : 0u;

    int base = 10;

    // a base's prefix
    if ( (_text.size() > at + 1u) &&
         (_text[at] == '0') )
    {
        const char mark = static_cast<char>(std::tolower(
                              static_cast<unsigned char>(_text[at + 1u])));

        base = (mark == 'x') ? 16 : (mark == 'o') ? 8 : (mark == 'b') ? 2
                                                                      : 10;
        at   += (base != 10) ? 2u : 0u;
    }

    std::string digits;

    // digits that are not the base's, or a stray `_`
    if (!separated_digits(_text,
                          at,
                          digits))
    {
        return false;
    }

    long              magnitude = 0;
    const char* const first     = digits.data();
    const char* const end       = digits.data() + digits.size();
    const auto        result    = std::from_chars(first,
                                                  end,
                                                  magnitude,
                                                  base);

    // every digit read, none of another base
    if ( (digits.empty())            ||
         (result.ec != std::errc())  ||
         (result.ptr != end) )
    {
        return false;
    }

    _value = (negative) ? -magnitude : magnitude;

    return true;
}

// __cpp_lib_to_chars comes from <charconv>, included above: the library's
// own macro, which the environment layer cannot read, as it reads the
// library's macros before any library header is included.
#if defined(__cpp_lib_to_chars)

/**
 * @brief Reads a real in the C locale's form, the whole text of it.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  the value.
 * @return `true` if the whole text is a finite real.
 *
 * The library's from_chars, which no locale moves.
 */
bool
read_real(
    const std::string& _text,
    double&            _value
)
{
    // nothing, or a sign alone
    if ( (_text.empty())  ||
         (_text == "+")   ||
         (_text == "-") )
    {
        return false;
    }

    const char* const first = _text.data() +
                              ((_text[0] == '+') ? 1 : 0);
    const char* const end   = _text.data() + _text.size();
    const auto        found = std::from_chars(first,
                                              end,
                                              _value);

    return ( (found.ec == std::errc())  &&
             (found.ptr == end)         &&
             (std::isfinite(_value)) );
}

#else

/**
 * @brief Reads a real in the C locale's form, the whole text of it.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  the value.
 * @return `true` if the whole text is a finite real.
 *
 * strtod, for a library without from_chars for doubles: it reads in the C
 * library's current locale, the C locale's unless the program sets another.
 */
bool
read_real(
    const std::string& _text,
    double&            _value
)
{
    // nothing, or a sign alone
    if ( (_text.empty())  ||
         (_text == "+")   ||
         (_text == "-") )
    {
        return false;
    }

    char*        end   = nullptr;
    const double value = std::strtod(_text.c_str(),
                                     &end);

    // not all of it read, or not finite
    if ( (end == nullptr)  ||
         (*end != '\0')    ||
         (!std::isfinite(value)) )
    {
        return false;
    }

    _value = value;

    return true;
}

#endif  // __cpp_lib_to_chars

/**
 * @brief Writes a float's value as text: the shortest that reads back as it,
 *        where the library has to_chars for floats.
 *
 * @param[in] _value  the value.
 * @return the text.
 *
 * A library without to_chars gets %g's six significant digits, which a float
 * with more does not read back from.
 */
std::string
real_text(
    double _value
)
{
    // filled before it is read
    char        buffer[64];
    const float held = static_cast<float>(_value);

#if defined(__cpp_lib_to_chars)
    const auto written = std::to_chars(buffer,
                                       buffer + sizeof(buffer),
                                       held);

    return std::string(buffer,
                       written.ptr);
#else
    (void)std::snprintf(buffer,
                        sizeof(buffer),
                        "%g",
                        static_cast<double>(held));

    return std::string(buffer);
#endif  // __cpp_lib_to_chars
}

/**
 * @brief Reads a flag: true, yes, on or 1, or their opposites, in any case.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  1 or 0, as `write` takes it.
 * @return `true` if the text is one of the words.
 */
bool
read_flag(
    const std::string& _text,
    double&            _value
)
{
    static const char* const yes[] = { "true", "yes", "on", "1" };
    static const char* const no[]  = { "false", "no", "off", "0" };
    const std::string        said  = lowered(_text);

    // each pair of words
    for (std::size_t i = 0; i < 4u; ++i)
    {
        // the word, or its opposite
        if ( (said == yes[i]) ||
             (said == no[i]) )
        {
            _value = (said == yes[i]) ? 1.0 : 0.0;

            return true;
        }
    }

    return false;
}

/**
 * @brief Reads an integer within a setting's bounds.
 *
 * @param[in]  _setting  the setting, whose bounds hold.
 * @param[in]  _text     the text.
 * @param[out] _value    the integer, as `write` takes it.
 * @return `true` if the text is an integer within the bounds.
 */
bool
read_integer(
    const DSheetSetting& _setting,
    const std::string&   _text,
    double&              _value
)
{
    long value = 0;

    _value = 0.0;

    // not an integer
    if (!read_whole(_text,
                    value))
    {
        return false;
    }

    _value = static_cast<double>(value);

    return ( (_value >= _setting.low) &&
             (_value <= _setting.high) );
}

/**
 * @brief Reads a colour, #RRGGBB or #RRGGBBAA.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  its packed bits, as `write` takes them.
 * @return `true` if the text is such a colour.
 */
bool
read_colour(
    const std::string& _text,
    double&            _value
)
{
    DRgba value = 0;

    // not a colour
    if ( (_text.empty())    ||
         (_text[0] != '#')  ||
         (!parse_rgba(_text,
                      value)) )
    {
        return false;
    }

    _value = static_cast<double>(value);

    return true;
}

/**
 * @brief Reads one of a choice's words.
 *
 * @param[in]  _setting  the setting, whose words are the choice.
 * @param[in]  _text     the text.
 * @param[out] _value    the word's index, as `write` takes it.
 * @return `true` if the text is one of the words.
 */
bool
read_choice(
    const DSheetSetting& _setting,
    const std::string&   _text,
    double&              _value
)
{
    // each word of the choice
    for (std::size_t i = 0; i < _setting.words.size(); ++i)
    {
        // the word given
        if (_setting.words[i] == _text)
        {
            _value = static_cast<double>(i);

            return true;
        }
    }

    return false;
}

/**
 * @brief Writes a bound as help writes it: an integer's as one, a real's
 *        shortest.
 *
 * @param[in] _setting  the setting.
 * @param[in] _bound    the bound.
 * @return the text.
 */
std::string
bound_text(
    const DSheetSetting& _setting,
    double               _bound
)
{
    return (_setting.kind == DSettingKind::integer)
           ? std::to_string(std::lround(_bound))
           : real_text(_bound);
}

}  // anonymous namespace


//==============================================================================
// 3.  LOOKUP AND TEXT
//==============================================================================

/*
sheet_settings
  The table, made once, the first time it is asked for.
*/
const std::vector<DSheetSetting>&
sheet_settings()
{
    static const std::vector<DSheetSetting> table = make_settings();

    return table;
}

/*
find_sheet_setting
  A walk along the table: at a hundred entries it is quicker than anything that
must be built first, and it is asked of rarely.
*/
const DSheetSetting*
find_sheet_setting(
    const std::string& _path
)
{
    // each setting
    for (const DSheetSetting& each : sheet_settings())
    {
        // the path asked for
        if (each.path == _path)
        {
            return &each;
        }
    }

    return nullptr;
}

/*
is_preference
  Everything but the sheet's content, which is listed.
*/
bool
is_preference(
    const std::string& _path
)
{
    // content
    //   constant: the sheet's settings that are its content, not how it is
    // drawn or written: they stay with the sheet.
    static const char* const content[] = {
        "sheet.title", "sheet.width", "sheet.prefix", "sheet.suffix",
        "sheet.trim_both", "sheet.trim_left", "sheet.trim_right",
        "sheet.environment", "gen.file_name", "gen.guard_name",
        "gen.name_space" };

    // each content path
    for (const char* each : content)
    {
        // content, not a preference
        if (_path == each)
        {
            return false;
        }
    }

    return true;
}

/*
setting_text
  The value read, written as its kind writes it.
*/
std::string
setting_text(
    const DSheetSetting& _setting,
    const DSheet&        _sheet
)
{
    // each kind, as text
    switch (_setting.kind)
    {
        case DSettingKind::flag:
            return (_setting.read(_sheet) != 0.0) ? "true" : "false";

        case DSettingKind::integer:
            return std::to_string(std::lround(_setting.read(_sheet)));

        case DSettingKind::real:
            return ( (_setting.automatic) &&
                     (_setting.read(_sheet) < _setting.low) )
                   ? std::string(AUTOMATIC)
                   : real_text(_setting.read(_sheet));

        case DSettingKind::colour:
            return ( (_setting.automatic) &&
                     (_setting.read(_sheet) == 0.0) )
                   ? std::string(AUTOMATIC)
                   : rgba_text(static_cast<DRgba>(_setting.read(_sheet)));

        case DSettingKind::choice:
        {
            const long index = std::lround(_setting.read(_sheet));

            return ( (index >= 0) &&
                     (static_cast<std::size_t>(index) <
                      _setting.words.size()) )
                   ? _setting.words[static_cast<std::size_t>(index)]
                   : std::string();
        }

        case DSettingKind::text:
            break;
    }

    return _setting.read_text(_sheet);
}

/*
set_setting
  `auto` where the theme may choose; otherwise the text read as its kind
reads it, checked against the bounds - the write would hold a value to
them, which a script should hear of - and only then written.
*/
bool
set_setting(
    DSheet&              _sheet,
    const DSheetSetting& _setting,
    const std::string&   _value,
    std::string&         _error
)
{
    double value = 0.0;
    bool   read  = false;

    // the theme's and scheme's again: a colour's 0, a real's -1
    if ( (_setting.automatic) &&
         (lowered(_value) == AUTOMATIC) )
    {
        _setting.write(_sheet,
                       (_setting.kind == DSettingKind::colour) ? 0.0 : -1.0);

        return true;
    }

    // each kind, read
    switch (_setting.kind)
    {
        case DSettingKind::flag:
            read = read_flag(_value,
                             value);
            break;

        case DSettingKind::integer:
            read = read_integer(_setting,
                                _value,
                                value);
            break;

        case DSettingKind::real:
            read = ( (read_real(_value,
                                value))       &&
                     (value >= _setting.low)  &&
                     (value <= _setting.high) );
            break;

        case DSettingKind::colour:
            read = read_colour(_value,
                               value);
            break;

        case DSettingKind::choice:
            read = read_choice(_setting,
                               _value,
                               value);
            break;

        case DSettingKind::text:
            _setting.write_text(_sheet,
                                _value);

            return true;
    }

    // read: written
    if (read)
    {
        _setting.write(_sheet,
                       value);

        return true;
    }

    _error = "'" + _value + "' is not " + setting_values(_setting);

    return false;
}

/*
setting_values
  A switch over the kind: fixed words for a flag and a colour, bound_text's
bounds for a number, and a choice's own words, each joined by place.
*/
std::string
setting_values(
    const DSheetSetting& _setting
)
{
    // each kind's values
    switch (_setting.kind)
    {
        case DSettingKind::flag:
            return "true or false";

        case DSettingKind::integer:
            return "an integer from " + bound_text(_setting,
                                                   _setting.low) +
                   " to " + bound_text(_setting,
                                       _setting.high);

        case DSettingKind::real:
            return "a number from " + bound_text(_setting,
                                                 _setting.low) +
                   " to " + bound_text(_setting,
                                       _setting.high) +
                   (_setting.automatic ? ", or auto" : "");

        case DSettingKind::colour:
            return std::string("a colour, #RRGGBB or #RRGGBBAA") +
                   (_setting.automatic ? ", or auto" : "");

        case DSettingKind::choice:
        {
            std::string out;

            // the words, joined
            for (std::size_t i = 0; i < _setting.words.size(); ++i)
            {
                out += (i == 0u)                            ? ""
                     : (i + 1u == _setting.words.size())   ? " or "
                                                            : ", ";
                out += _setting.words[i];
            }

            return out;
        }

        case DSettingKind::text:
            break;
    }

    return "text";
}


//==============================================================================
// 4.  BY THE FILE'S PATHS
//==============================================================================

namespace
{

/**
 * @brief The value one step of a path names.
 *
 * @param[in,out] _value  the value the step is taken in.
 * @param[in]     _step   the step: an object's member by its name, or an
 *                        array's element by its index, in decimal digits.
 * @return the value, or `nullptr` when there is none.
 */
DJsonValue*
member_of(
    DJsonValue&        _value,
    const std::string& _step
)
{
    // an object: a member by its name
    if (_value.type == DJsonType::object)
    {
        // each member
        for (DJsonMember& each : _value.members)
        {
            // the step's
            if (each.key == _step)
            {
                return &each.value;
            }
        }

        return nullptr;
    }

    std::size_t       index = 0;
    const char* const begin = _step.data();
    const char* const end   = begin + _step.size();
    const auto        read  = std::from_chars(begin,
                                              end,
                                              index);

    return ( (_value.type == DJsonType::array)  &&
             (!_step.empty())                   &&
             (read.ec == std::errc())           &&
             (read.ptr == end)                  &&
             (index < _value.items.size()) )
           ? &_value.items[index]
           : nullptr;
}

/**
 * @brief The value a whole path names.
 *
 * @param[in,out] _root  the value the path starts in.
 * @param[in]     _path  the path, its steps joined by `.`.
 * @return the value, or `nullptr` when there is none, or a step is empty.
 */
DJsonValue*
value_at(
    DJsonValue&        _root,
    const std::string& _path
)
{
    DJsonValue* at    = &_root;
    std::size_t start = 0;

    // each step of the path
    while ( (at != nullptr) &&
            (start <= _path.size()) )
    {
        const std::size_t dot  = _path.find('.',
                                            start);
        const std::size_t stop = (dot == std::string::npos) ? _path.size()
                                                            : dot;
        const std::string step = _path.substr(start,
                                              stop - start);

        at    = step.empty() ? nullptr : member_of(*at,
                                                   step);
        start = stop + 1u;
    }

    return at;
}

/**
 * @brief Lists each member and element below a value, in order, by its path.
 *
 * @param[in]     _value  the value.
 * @param[in]     _above  its own path.
 * @param[in,out] _paths  the paths, added to.
 */
void
collect_paths(
    const DJsonValue&         _value,
    const std::string&        _above,
    std::vector<std::string>& _paths
)
{
    const std::string lead = _above.empty() ? std::string() : (_above + ".");

    // each member's path, and the paths under it
    for (const DJsonMember& each : _value.members)
    {
        _paths.push_back(lead + each.key);
        collect_paths(each.value,
                      lead + each.key,
                      _paths);
    }

    // each element's path, and the paths under it
    for (std::size_t i = 0; i < _value.items.size(); ++i)
    {
        _paths.push_back(lead + std::to_string(i));
        collect_paths(_value.items[i],
                      lead + std::to_string(i),
                      _paths);
    }

    return;
}

/**
 * @brief A value, given as text, read as the kind of the one it is to replace.
 *
 * @param[in]  _was    the value it replaces, whose kind decides.
 * @param[in]  _text   the text.
 * @param[out] _value  the value.
 * @param[out] _error  why the text is not a value of that kind.
 * @return `true` if it was read: a text as it is; true or false; a number; or
 *         null, an array or an object as JSON of the same kind.
 */
bool
value_of_text(
    const DJsonValue&  _was,
    const std::string& _text,
    DJsonValue&        _value,
    std::string&       _error
)
{
    std::string why;

    // a text: as it is
    if (_was.type == DJsonType::string)
    {
        _value = DJsonValue::string(_text);

        return true;
    }

    // true or false
    if (_was.type == DJsonType::boolean)
    {
        const bool known = ( (_text == "true") ||
                             (_text == "false") );

        _value = DJsonValue::boolean(_text == "true");
        _error = known ? std::string()
                       : ("'" + _text + "' is not true or false");

        return known;
    }

    const bool parsed = parse_json(_text,
                                   _value,
                                   why);
    const bool same   = ( (parsed) &&
                          ( (_value.type == _was.type) ||
                            (_was.type == DJsonType::null) ) );

    _error = same ? std::string()
           : (_was.type == DJsonType::number) ? ("'" + _text +
                                                 "' is not a number")
           : (_was.type == DJsonType::array)  ? ("'" + _text +
                                                 "' is not a JSON array")
                                              : ("'" + _text +
                                                 "' is not a JSON object");

    return same;
}

/**
 * @brief Whether a sheet kept a value it was given.
 *
 * @param[in] _kept   the value the sheet holds.
 * @param[in] _given  the value given.
 * @return `true` if they are the same: numbers by what they are, whatever their
 *         spelling, and the rest by their JSON.
 */
bool
same_value(
    const DJsonValue& _kept,
    const DJsonValue& _given
)
{
    // two numbers: by what they are
    if ( (_kept.type == DJsonType::number) &&
         (_given.type == DJsonType::number) )
    {
        return (_kept.as_real(0.0) == _given.as_real(1.0));
    }

    return (write_json(_kept) == write_json(_given));
}

}  // anonymous namespace

/*
sheet_file_paths
  The file's object, walked.
*/
std::vector<std::string>
sheet_file_paths(
    const DSheet& _sheet
)
{
    std::vector<std::string> paths;

    collect_paths(sheet_object(_sheet),
                  std::string(),
                  paths);

    return paths;
}

/*
sheet_file_value
  The file's object, and the path in it.
*/
bool
sheet_file_value(
    const DSheet&      _sheet,
    const std::string& _path,
    DJsonValue&        _value
)
{
    DJsonValue              file  = sheet_object(_sheet);
    const DJsonValue* const found = value_at(file,
                                             _path);

    // the path names a value
    if (found != nullptr)
    {
        _value = *found;
    }

    return (found != nullptr);
}

/*
set_sheet_file_value
  The value written into the file's object, the sheet read back from it,
and the value read back from the sheet: kept, or nothing changes.
*/
bool
set_sheet_file_value(
    DSheet&            _sheet,
    const std::string& _path,
    const std::string& _value,
    std::string&       _error
)
{
    DJsonValue        file = sheet_object(_sheet);
    DJsonValue* const at   = value_at(file,
                                      _path);
    DJsonValue        given;

    // no such path
    if (at == nullptr)
    {
        _error = "a sheet file holds no such path";

        return false;
    }

    // not a value of the kind there
    if (!value_of_text(*at,
                       _value,
                       given,
                       _error))
    {
        return false;
    }

    *at = given;

    DSheet      made;
    std::string why;

    // the file, changed, is not a sheet
    if (!sheet_from_object(file,
                           made,
                           why))
    {
        _error = why;

        return false;
    }

    DJsonValue              back = sheet_object(made);
    const DJsonValue* const kept = value_at(back,
                                            _path);

    // the sheet did not keep it
    if ( (kept == nullptr) ||
         (!same_value(*kept,
                      given)) )
    {
        _error = "a sheet does not keep '" + _value + "' there";

        return false;
    }

    _sheet = std::move(made);

    return true;
}

/*
compact_json
  A scalar through write_json, its line's end trimmed; an array or an object
part by part, recursively, a key through DJsonValue::string so that it is quoted
as JSON quotes it.
*/
std::string
compact_json(
    const DJsonValue& _value
)
{
    // a scalar: as write_json writes it, on one line
    if ( (_value.type != DJsonType::array) &&
         (_value.type != DJsonType::object) )
    {
        std::string one = write_json(_value);

        // its line ending, cut
        while ( (!one.empty()) &&
                ( (one.back() == '\n') ||
                  (one.back() == '\r') ) )
        {
            one.pop_back();
        }

        return one;
    }

    std::string out = (_value.type == DJsonType::array) ? "[" : "{";

    // each element
    for (std::size_t i = 0; i < _value.items.size(); ++i)
    {
        out += ((i == 0u) ? "" : ",") + compact_json(_value.items[i]);
    }

    // each member
    for (std::size_t i = 0; i < _value.members.size(); ++i)
    {
        out += ((i == 0u) ? "" : ",") +
               compact_json(DJsonValue::string(_value.members[i].key)) +
               ":" + compact_json(_value.members[i].value);
    }

    return out + ((_value.type == DJsonType::array) ? "]" : "}");
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
