/*******************************************************************************
* djinterp [tools]                                                   persist.cpp
*
* Saving and loading sheets.
*   Each enumeration has one table of words, used both ways, so a value
* written is always a value read. Two enumerations count from -1 (inherit);
* their tables carry an offset.
*   A file that cannot be read or written is said in the commands' words,
* `cannot read 'PATH': REASON`, so the window's status bar and standard
* error agree.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/persist.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/persist.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>         // std::max
#include <cerrno>            // errno
#include <cmath>             // std::fabs
#include <cstddef>           // std::size_t
#include <filesystem>        // std::filesystem::path
#include <fstream>           // std::ifstream, std::ofstream
#include <initializer_list>  // std::initializer_list
#include <iterator>          // std::istreambuf_iterator
#include <string>            // std::string
#include <string_view>       // std::string_view
#include <utility>           // std::move
#include <vector>            // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/json.hpp"  // DJsonValue,
                                                               // parse_json
// djinterp
#include "../../../../inc/djinterp/c/string_fn.h"  // d_strerror_r
#include "../../../../inc/djinterp/env/cpp/env_cpp_features.h"  // D_ENV_CPP_FEATURE_*


namespace bitwisedom
{

namespace
{


//==============================================================================
// 1.  VALUES
//==============================================================================

// DWords
//   struct: one enumeration's words, and the value its first word means.
struct DWords
{
    std::vector<const char*> names;
    int                      first = 0;
};

const DWords row_kinds     = { { "group", "symbol" }, 0 };
const DWords def_kinds     = { { "bit", "range", "field_value", "literal",
                                 "expression", "macro" }, 0 };
const DWords encodings     = { { "unsigned", "twos_complement",
                                 "ones_complement", "sign_magnitude",
                                 "offset_binary" }, 0 };
const DWords radixes       = { { "inherit", "hex", "dec", "oct", "bin",
                                 "shift" }, -1 };
const DWords suffixes      = { { "inherit", "none", "u", "ul", "ull" }, -1 };
const DWords numberings    = { { "lsb0", "msb0" }, 0 };
const DWords orders        = { { "little", "big" }, 0 };
const DWords styles        = { { "solid", "dashed", "dotted" }, 0 };
const DWords collapses     = { { "hex", "dots", "count", "blank" }, 0 };
const DWords modes         = { { "row", "group", "kind", "accent" }, 0 };
const DWords fills         = { { "cells", "names", "none" }, 0 };
const DWords value_forms   = { { "written", "hex", "dec", "bin", "shift",
                                 "bits" }, 0 };
const DWords sort_keys     = { { "sheet", "symbol", "name", "short_name",
                                 "value", "lowest", "width", "kind",
                                 "note" }, 0 };
const DWords languages     = { { "c", "cpp" }, 0 };
const DWords forms         = { { "macros", "constants" }, 0 };
const DWords gen_styles    = { { "djinterp", "plain" }, 0 };
const DWords standards     = { { "c99", "c11", "c17", "c23", "cpp98", "cpp11",
                                 "cpp14", "cpp17", "cpp20", "cpp23" }, 0 };
const DWords models        = { { "lp64", "llp64", "ilp32" }, 0 };
const DWords special_words = { { "probe", "usage" }, 0 };
const DWords places        = { { "bottom", "top", "tree" }, 0 };

/**
 * @brief Writes an enumeration's value as its word.
 *
 * @param[in] _table  the enumeration's words.
 * @param[in] _value  the value.
 * @return the word.
 */
template<typename Enum>
DJsonValue
word(
    const DWords& _table,
    Enum          _value
)
{
    const int index = static_cast<int>(_value) - _table.first;

    // no word for the value: the table's first
    if ( (index < 0) ||
         (static_cast<std::size_t>(index) >= _table.names.size()) )
    {
        return DJsonValue::string(_table.names.front());
    }

    return DJsonValue::string(_table.names[static_cast<std::size_t>(index)]);
}

/**
 * @brief Reads a word as an enumeration's value.
 *
 * @param[in] _value     the JSON; nullptr for none.
 * @param[in] _table     the enumeration's words.
 * @param[in] _fallback  what anything else reads as.
 * @return the value; the fallback for anything else.
 *
 * a word as an enumeration's value; the fallback for anything else.
 */
template<typename Enum>
Enum
read_word(
    const DJsonValue* _value,
    const DWords&     _table,
    Enum              _fallback
)
{
    // no member: the fallback
    if (_value == nullptr)
    {
        return _fallback;
    }

    const std::string text = _value->as_string("");

    // each word of the table
    for (std::size_t i = 0; i < _table.names.size(); ++i)
    {
        // the word
        if (text == _table.names[i])
        {
            return static_cast<Enum>(static_cast<int>(i) + _table.first);
        }
    }

    return _fallback;
}

/**
 * @brief Writes a value of any width as 0x-prefixed hexadecimal text, as long
 *        as its highest set bit needs.
 *
 * @param[in] _value  the value.
 * @return the text.
 */
DJsonValue
hex_value(
    const DWide& _value
)
{
    return DJsonValue::string("0x" + format_hex(_value,
                                                0,
                                                true));
}

/**
 * @brief Reads a value of any width, as 0x-prefixed text or any base parse_wide
 *        reads.
 *
 * @param[in] _value     the JSON; nullptr for none.
 * @param[in] _fallback  what anything else reads as.
 * @return the value; the fallback for anything else.
 *
 * A value of any width, as 0x-prefixed text - or any base parse_wide reads. A
 * negative number is its 64-bit two's complement, as a literal's bits were
 * always written.
 */
DWide
read_hex(
    const DJsonValue* _value,
    const DWide&      _fallback
)
{
    // no member: the fallback
    if (_value == nullptr)
    {
        return _fallback;
    }

    const DParsedWide parsed = parse_wide(_value->as_string(""));

    return parsed.ok ? parsed.value
                     : _fallback;
}

/**
 * @brief Writes a colour as #RRGGBBAA text.
 *
 * @param[in] _colour  the colour.
 * @return the text.
 */
DJsonValue
colour_value(
    DRgba _colour
)
{
    return DJsonValue::string(rgba_text(_colour));
}

/**
 * @brief Reads #RRGGBB or #RRGGBBAA text as a colour.
 *
 * @param[in] _value     the JSON; nullptr for none.
 * @param[in] _fallback  what anything else reads as.
 * @return the colour; the fallback for none, or for text that is neither.
 *
 * #RRGGBB or #RRGGBBAA text as a colour; the fallback for none, or for text
 * that is neither.
 */
DRgba
read_colour(
    const DJsonValue* _value,
    DRgba             _fallback
)
{
    DRgba colour = _fallback;

    // not a colour: the fallback
    if ( (_value != nullptr) &&
         (!parse_rgba(_value->as_string(""),
                      colour)) )
    {
        return _fallback;
    }

    return colour;
}

/**
 * @brief Reads an object's member as a boolean.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's key.
 * @param[in] _fallback  the value without the member, or with one of another
 *                       kind.
 * @return the member's flag, or the fallback.
 */
bool
get_bool(
    const DJsonValue&  _object,
    const std::string& _key,
    bool               _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return (found != nullptr) ? found->as_bool(_fallback)
                              : _fallback;
}

/**
 * @brief Reads an object's member as an integer.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's key.
 * @param[in] _fallback  what anything else reads as.
 * @return the integer; the fallback without it, or with one of another kind.
 *
 * An object's member as an integer; the fallback without it, or with one of
 * another kind.
 */
DI64
get_int(
    const DJsonValue&  _object,
    const std::string& _key,
    DI64               _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return (found != nullptr) ? found->as_int(_fallback)
                              : _fallback;
}

/**
 * @brief Reads an object's member as a small integer, a count or a position.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's key.
 * @param[in] _fallback  what anything else reads as.
 * @return the integer; the fallback without it, or past a million either way.
 *
 * An object's member as a small integer, a count or a position: anything past a
 * million either way keeps the fallback.
 */
int
get_small(
    const DJsonValue&  _object,
    const std::string& _key,
    int                _fallback
)
{
    const DI64 value = get_int(_object,
                               _key,
                               _fallback);

    // a count or a position: anything wild keeps the default
    if ( (value < -1000000) ||
         (value > 1000000) )
    {
        return _fallback;
    }

    return static_cast<int>(value);
}

/**
 * @brief Reads an object's member as a float.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's key.
 * @param[in] _fallback  what anything else reads as.
 * @return the float; the fallback without it.
 *
 * An object's member as a float; the fallback without it.
 */
float
get_float(
    const DJsonValue&  _object,
    const std::string& _key,
    float              _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return (found != nullptr)
               ? static_cast<float>(found->as_real(_fallback))
               : _fallback;
}

/**
 * @brief Reads an object's member as text.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's key.
 * @param[in] _fallback  what anything else reads as.
 * @return the text; the fallback without it.
 *
 * An object's member as text; the fallback without it.
 */
std::string
get_text(
    const DJsonValue&  _object,
    const std::string& _key,
    const std::string& _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return (found != nullptr) ? found->as_string(_fallback)
                              : _fallback;
}


//==============================================================================
// 2.  ROWS
//==============================================================================

/**
 * @brief Writes a row as the sheet file writes it.
 *
 * @param[in] _row  the row.
 * @return the object.
 *
 * A row as the sheet file writes it: what every row has; for a row that holds
 * others, its switches and its rows; and, for a symbol, every definition field,
 * so that switching kinds loses nothing.
 */
DJsonValue
save_row(
    const DRow& _row
)
{
    DJsonValue out = DJsonValue::object();

    out.set("id",
            DJsonValue::number(_row.id));
    out.set("kind",
            word(row_kinds,
                 _row.kind));
    out.set("name",
            DJsonValue::string(_row.name));
    out.set("short",
            DJsonValue::string(_row.short_name));
    out.set("note",
            DJsonValue::string(_row.note));
    out.set("colour",
            colour_value(_row.colour));
    out.set("transparent",
            DJsonValue::boolean(_row.transparent));
    out.set("emit",
            DJsonValue::boolean(_row.emit));
    out.set("prefix",
            DJsonValue::string(_row.prefix));
    out.set("suffix",
            DJsonValue::string(_row.suffix));
    out.set("radix",
            word(radixes,
                 _row.fmt));
    out.set("int_suffix",
            word(suffixes,
                 _row.suf));

    // a row that holds others: its switches and its rows
    if (can_contain(_row))
    {
        out.set("collapsed",
                DJsonValue::boolean(_row.collapsed));
        out.set("isolate",
                DJsonValue::boolean(_row.isolate));
        out.set("name_children",
                DJsonValue::boolean(_row.name_children));
        out.set("exclusive",
                DJsonValue::boolean(_row.exclusive));

        DJsonValue children = DJsonValue::array();

        // each of its rows
        for (const DRow& child : _row.children)
        {
            children.push(save_row(child));
        }

        out.set("rows",
                std::move(children));

        // a group: nothing more
        if (_row.kind == DRowKind::group)
        {
            return out;
        }
    }

    // every definition field is kept, so switching kinds loses nothing
    out.set("def",
            word(def_kinds,
                 _row.def));
    out.set("bit",
            DJsonValue::number(_row.bit));
    out.set("lsb",
            DJsonValue::number(_row.lsb));
    out.set("width",
            DJsonValue::number(_row.width));
    out.set("field",
            DJsonValue::number(_row.field));
    out.set("encoding",
            word(encodings,
                 _row.enc));
    out.set("bias",
            DJsonValue::number(_row.bias));
    out.set("number",
            DJsonValue::number(_row.number));
    out.set("literal",
            hex_value(_row.literal));
    out.set("negative",
            DJsonValue::boolean(_row.negative));
    out.set("digits",
            DJsonValue::number(_row.digits));
    out.set("expr",
            DJsonValue::string(_row.expr));
    out.set("params",
            DJsonValue::string(_row.params));
    out.set("body",
            DJsonValue::string(_row.body));
    out.set("callable",
            DJsonValue::boolean(_row.callable));

    return out;
}

/**
 * @brief Reads a row as the sheet file has it, the members it leaves out at
 *        their defaults.
 *
 * @param[in]     _value  the row's object.
 * @param[in,out] _top    the highest id read, so that new rows take ids past
 *                        it.
 * @return the row.
 *
 * A row as the sheet file has it, the members it leaves out at their defaults;
 * the highest id read is kept in `_top`, so new rows take ids past it.
 *
 * Long on purpose: it is a field map, each member of a row as the file names
 * it.
 */
DRow
load_row(
    const DJsonValue& _value,
    int&              _top
)
{
    DRow made;

    made.id            = get_small(_value,
                                   "id",
                                   0);
    made.kind          = read_word(_value.find("kind"),
                                   row_kinds,
                                   DRowKind::symbol);
    made.name          = get_text(_value,
                                  "name",
                                  "");
    made.short_name    = get_text(_value,
                                  "short",
                                  "");
    made.note          = get_text(_value,
                                  "note",
                                  "");
    made.colour        = read_colour(_value.find("colour"),
                                     0);
    made.transparent   = get_bool(_value,
                                  "transparent",
                                  false);
    made.emit          = get_bool(_value,
                                  "emit",
                                  true);
    made.prefix        = get_text(_value,
                                  "prefix",
                                  "");
    made.suffix        = get_text(_value,
                                  "suffix",
                                  "");
    made.fmt           = read_word(_value.find("radix"),
                                   radixes,
                                   DRadix::inherit);
    made.suf           = read_word(_value.find("int_suffix"),
                                   suffixes,
                                   DIntSuffix::inherit);
    made.collapsed     = get_bool(_value,
                                  "collapsed",
                                  false);
    made.isolate       = get_bool(_value,
                                  "isolate",
                                  false);
    made.name_children = get_bool(_value,
                                  "name_children",
                                  false);
    made.exclusive     = get_bool(_value,
                                  "exclusive",
                                  true);
    made.def           = read_word(_value.find("def"),
                                   def_kinds,
                                   DDefKind::bit);
    made.bit           = get_small(_value,
                                   "bit",
                                   0);
    made.lsb           = get_small(_value,
                                   "lsb",
                                   0);
    made.width         = get_small(_value,
                                   "width",
                                   1);
    made.field         = get_small(_value,
                                   "field",
                                   0);
    made.enc           = read_word(_value.find("encoding"),
                                   encodings,
                                   DEncoding::unsigned_binary);
    made.bias          = get_int(_value,
                                 "bias",
                                 0);
    made.number        = get_int(_value,
                                 "number",
                                 0);
    made.literal       = read_hex(_value.find("literal"),
                                  DWide());
    made.negative      = get_bool(_value,
                                  "negative",
                                  false);
    made.digits        = get_small(_value,
                                   "digits",
                                   0);
    made.expr          = get_text(_value,
                                  "expr",
                                  "");
    made.params        = get_text(_value,
                                  "params",
                                  "");
    made.body          = get_text(_value,
                                  "body",
                                  "");
    made.callable      = get_bool(_value,
                                  "callable",
                                  false);

    _top = std::max(_top,
                    made.id);

    const DJsonValue* children = _value.find("rows");

    // rows, in a row that can hold them
    if ( (children != nullptr) &&
         (can_contain(made)) )
    {
        // each, read in turn
        for (const DJsonValue& child : children->items)
        {
            made.children.push_back(load_row(child,
                                             _top));
        }
    }

    return made;
}


//==============================================================================
// 3.  SETTINGS
//==============================================================================

/**
 * @brief Writes a line's spec: shown, its colour and its thickness.
 *
 * @param[in] _line  the spec.
 * @return the object.
 */
DJsonValue
save_line(
    const DLineSpec& _line
)
{
    DJsonValue out = DJsonValue::object();

    out.set("show",
            DJsonValue::boolean(_line.show));
    out.set("thickness",
            DJsonValue::real(_line.thickness));

    // an automatic colour is left out, and stays automatic when read
    if (_line.colour != 0)
    {
        out.set("colour",
                colour_value(_line.colour));
    }

    out.set("style",
            word(styles,
                 _line.style));

    return out;
}

/**
 * @brief Reads a line's spec, each member it leaves out from the fallback.
 *
 * @param[in] _value     the JSON; nullptr for none.
 * @param[in] _fallback  the spec it falls back on.
 * @return the spec.
 */
DLineSpec
load_line(
    const DJsonValue* _value,
    const DLineSpec&  _fallback
)
{
    // no member: the fallback
    if (_value == nullptr)
    {
        return _fallback;
    }

    DLineSpec made;
    made.show      = get_bool(*_value,
                              "show",
                              _fallback.show);
    made.thickness = get_float(*_value,
                               "thickness",
                               _fallback.thickness);
    made.colour    = read_colour(_value->find("colour"),
                                 _fallback.colour);
    made.style     = read_word(_value->find("style"),
                               styles,
                               _fallback.style);

    return made;
}

/**
 * @brief Writes every grid setting, by its name.
 *
 * @param[in] _grid  the grid's settings.
 * @return the object.
 *
 * Every grid setting, by its name; its display rules and its special rows as
 * arrays.
 *
 * Long on purpose: it is a field map, each grid setting as the file names it.
 */
DJsonValue
save_grid(
    const DGridSettings& _grid
)
{
    DJsonValue out = DJsonValue::object();

    out.set("lines",
            DJsonValue::boolean(_grid.lines));
    out.set("minor",
            save_line(_grid.minor));
    out.set("major",
            save_line(_grid.major));
    out.set("rows",
            save_line(_grid.rows));
    out.set("groups",
            save_line(_grid.groups));
    out.set("segments",
            save_line(_grid.segments));
    out.set("border",
            save_line(_grid.border));
    out.set("major_every",
            DJsonValue::number(_grid.major_every));
    out.set("cell_width",
            DJsonValue::real(_grid.cell_width));
    out.set("cell_height",
            DJsonValue::real(_grid.cell_height));
    out.set("cell_gap",
            DJsonValue::real(_grid.cell_gap));
    out.set("rounding",
            DJsonValue::real(_grid.rounding));
    out.set("name_width",
            DJsonValue::real(_grid.name_width));
    out.set("value_width",
            DJsonValue::real(_grid.value_width));
    out.set("indent",
            DJsonValue::real(_grid.indent));
    out.set("index_every",
            DJsonValue::number(_grid.index_every));
    out.set("auto_segments",
            DJsonValue::number(_grid.auto_segments));
    out.set("show_indices",
            DJsonValue::boolean(_grid.show_indices));
    out.set("show_digits",
            DJsonValue::boolean(_grid.show_digits));
    out.set("show_probe",
            DJsonValue::boolean(_grid.show_probe));
    out.set("show_usage",
            DJsonValue::boolean(_grid.show_usage));
    out.set("lines_past_rows",
            DJsonValue::boolean(_grid.lines_past_rows));
    out.set("show_labels",
            DJsonValue::boolean(_grid.show_labels));
    out.set("show_colours",
            DJsonValue::boolean(_grid.show_colours));
    out.set("show_names",
            DJsonValue::boolean(_grid.show_names));
    out.set("show_values",
            DJsonValue::boolean(_grid.show_values));
    out.set("show_bits",
            DJsonValue::boolean(_grid.show_bits));
    out.set("values_first",
            DJsonValue::boolean(_grid.values_first));
    out.set("show_cell_boxes",
            DJsonValue::boolean(_grid.show_cell_boxes));
    out.set("square_cells",
            DJsonValue::boolean(_grid.square_cells));
    out.set("cell_ratio",
            DJsonValue::real(_grid.cell_ratio));
    out.set("full_names",
            DJsonValue::boolean(_grid.full_names));
    out.set("names_by_value",
            DJsonValue::boolean(_grid.names_by_value));
    out.set("names_value_form",
            word(value_forms,
                 _grid.names_value_form));
    out.set("abbreviate_unused",
            DJsonValue::boolean(_grid.abbreviate_unused));
    out.set("unused_run",
            DJsonValue::number(_grid.unused_run));
    out.set("collapsed",
            word(collapses,
                 _grid.collapsed));
    out.set("fill",
            word(fills,
                 _grid.fill));
    out.set("sort_by",
            word(sort_keys,
                 _grid.sort_by));
    out.set("sort_descending",
            DJsonValue::boolean(_grid.sort_descending));

    // the regions that show their cells otherwise, each with only what it
    // changes
    if (!_grid.rules.empty())
    {
        DJsonValue rules = DJsonValue::array();

        // each display rule
        for (const DDisplayRule& each : _grid.rules)
        {
            DJsonValue rule = DJsonValue::object();
            DJsonValue ids  = DJsonValue::array();

            // the rows it covers
            for (int id : each.rows)
            {
                ids.push(DJsonValue::number(id));
            }

            rule.set("rows",
                     std::move(ids));
            rule.set("lsb",
                     DJsonValue::number(each.lsb));
            rule.set("msb",
                     DJsonValue::number(each.msb));

            // each of its switches
            for (const auto& part : { std::make_pair("digits",
                                                     each.digits),
                                      std::make_pair("names",
                                                     each.names),
                                      std::make_pair("colour",
                                                     each.colour) })
            {
                // set either way: written
                if (part.second >= 0)
                {
                    rule.set(part.first,
                             DJsonValue::boolean(part.second != 0));
                }
            }

            rules.push(std::move(rule));
        }

        out.set("rules",
                std::move(rules));
    }

    // the special rows, in their order: where each is shown, and among the
    // rows, the row it comes before or the group it ends
    DJsonValue specials = DJsonValue::array();

    // each special row
    for (const DSpecialRow& each : _grid.specials)
    {
        DJsonValue one = DJsonValue::object();

        one.set("kind",
                word(special_words,
                     each.kind));
        one.set("place",
                word(places,
                     each.place));

        // in the tree: under its parent
        if (each.place == DSpecialPlace::tree)
        {
            one.set("parent",
                    DJsonValue::number(each.parent));
            one.set("before",
                    DJsonValue::number(each.before));
        }

        specials.push(std::move(one));
    }

    out.set("specials",
            std::move(specials));

    return out;
}

/**
 * @brief Reads every grid setting the object has, the rest left as they are.
 *
 * @param[in]     _value  the JSON; nullptr for none.
 * @param[in,out] _grid   the grid's settings.
 *
 * Every grid setting the object has, the rest left as they are; the display
 * rules and the special rows replace the grid's where the file has them.
 *
 * Long on purpose: it is a field map, each grid setting as the file names it.
 */
void
load_grid(
    const DJsonValue* _value,
    DGridSettings&    _grid
)
{
    // no grid: nothing to read
    if (_value == nullptr)
    {
        return;
    }

    const DJsonValue& in = *_value;

    _grid.lines             = get_bool(in,
                                       "lines",
                                       _grid.lines);
    _grid.minor             = load_line(in.find("minor"),
                                        _grid.minor);
    _grid.major             = load_line(in.find("major"),
                                        _grid.major);
    _grid.rows              = load_line(in.find("rows"),
                                        _grid.rows);
    _grid.groups            = load_line(in.find("groups"),
                                        _grid.groups);
    _grid.segments          = load_line(in.find("segments"),
                                        _grid.segments);
    _grid.border            = load_line(in.find("border"),
                                        _grid.border);
    _grid.major_every       = get_small(in,
                                        "major_every",
                                        _grid.major_every);
    _grid.cell_width        = get_float(in,
                                        "cell_width",
                                        _grid.cell_width);
    _grid.cell_height       = get_float(in,
                                        "cell_height",
                                        _grid.cell_height);
    _grid.cell_gap          = get_float(in,
                                        "cell_gap",
                                        _grid.cell_gap);
    _grid.rounding          = get_float(in,
                                        "rounding",
                                        _grid.rounding);
    _grid.name_width        = get_float(in,
                                        "name_width",
                                        _grid.name_width);
    _grid.value_width       = get_float(in,
                                        "value_width",
                                        _grid.value_width);
    _grid.indent            = get_float(in,
                                        "indent",
                                        _grid.indent);
    _grid.index_every       = get_small(in,
                                        "index_every",
                                        _grid.index_every);
    _grid.auto_segments     = get_small(in,
                                        "auto_segments",
                                        _grid.auto_segments);
    _grid.show_indices      = get_bool(in,
                                       "show_indices",
                                       _grid.show_indices);
    _grid.show_digits       = get_bool(in,
                                       "show_digits",
                                       _grid.show_digits);
    _grid.show_probe        = get_bool(in,
                                       "show_probe",
                                       _grid.show_probe);
    _grid.show_usage        = get_bool(in,
                                       "show_usage",
                                       _grid.show_usage);
    _grid.lines_past_rows   = get_bool(in,
                                       "lines_past_rows",
                                       _grid.lines_past_rows);
    _grid.show_labels       = get_bool(in,
                                       "show_labels",
                                       _grid.show_labels);
    _grid.show_colours      = get_bool(in,
                                       "show_colours",
                                       _grid.show_colours);
    _grid.show_names        = get_bool(in,
                                       "show_names",
                                       _grid.show_names);
    _grid.show_values       = get_bool(in,
                                       "show_values",
                                       _grid.show_values);
    _grid.show_bits         = get_bool(in,
                                       "show_bits",
                                       _grid.show_bits);
    _grid.values_first      = get_bool(in,
                                       "values_first",
                                       _grid.values_first);
    _grid.show_cell_boxes   = get_bool(in,
                                       "show_cell_boxes",
                                       get_bool(in,
                                                "show_range_boxes",
                                                _grid.show_cell_boxes));
    _grid.square_cells      = get_bool(in,
                                       "square_cells",
                                       _grid.square_cells);
    _grid.cell_ratio        = get_float(in,
                                        "cell_ratio",
                                        _grid.cell_ratio);
    _grid.full_names        = get_bool(in,
                                       "full_names",
                                       _grid.full_names);
    _grid.names_by_value    = get_bool(in,
                                       "names_by_value",
                                       _grid.names_by_value);
    _grid.names_value_form  = read_word(in.find("names_value_form"),
                                        value_forms,
                                        _grid.names_value_form);
    _grid.abbreviate_unused = get_bool(in,
                                       "abbreviate_unused",
                                       _grid.abbreviate_unused);
    _grid.unused_run        = get_small(in,
                                        "unused_run",
                                        _grid.unused_run);
    _grid.collapsed         = read_word(in.find("collapsed"),
                                        collapses,
                                        _grid.collapsed);
    _grid.fill              = read_word(in.find("fill"),
                                        fills,
                                        _grid.fill);
    _grid.sort_by           = read_word(in.find("sort_by"),
                                        sort_keys,
                                        _grid.sort_by);
    _grid.sort_descending   = get_bool(in,
                                       "sort_descending",
                                       _grid.sort_descending);

    const DJsonValue* rules = in.find("rules");

    // display rules, where the file has them
    if ( (rules != nullptr) &&
         (rules->type == DJsonType::array) )
    {
        _grid.rules.clear();

        // each rule
        for (const DJsonValue& each : rules->items)
        {
            DDisplayRule      made;
            const DJsonValue* ids = each.find("rows");

            // the rows it covers
            if ( (ids != nullptr) &&
                 (ids->type == DJsonType::array) )
            {
                // each row's id
                for (const DJsonValue& id : ids->items)
                {
                    made.rows.push_back(static_cast<int>(id.as_int(0)));
                }
            }

            made.lsb = static_cast<int>(get_int(each,
                                                "lsb",
                                                0));
            made.msb = static_cast<int>(get_int(each,
                                                "msb",
                                                -1));

            // tri: a part the rule sets, or -1 for one it leaves the sheet's
            auto tri = [&each](const char* _key)
            {
                const DJsonValue* found = each.find(_key);

                return (found == nullptr) ? -1
                                          : (found->as_bool(false) ? 1 : 0);
            };

            made.digits = tri("digits");
            made.names  = tri("names");
            made.colour = tri("colour");
            _grid.rules.push_back(std::move(made));
        }
    }

    // the special rows; a file from before them has the probe and the
    // usage pinned at the bottom, as the sheet it is read into has
    const DJsonValue* specials = in.find("specials");

    // special rows, where the file has them
    if ( (specials != nullptr) &&
         (specials->type == DJsonType::array) )
    {
        _grid.specials.clear();

        // each special row, numbered as it comes
        for (const DJsonValue& each : specials->items)
        {
            DSpecialRow made;

            made.id     = static_cast<int>(_grid.specials.size()) + 1;
            made.kind   = read_word(each.find("kind"),
                                    special_words,
                                    made.kind);
            made.place  = read_word(each.find("place"),
                                    places,
                                    made.place);
            made.parent = static_cast<int>(get_int(each,
                                                   "parent",
                                                   0));
            made.before = static_cast<int>(get_int(each,
                                                   "before",
                                                   0));
            _grid.specials.push_back(made);
        }
    }

    return;
}

/**
 * @brief Writes only the colours the sheet sets.
 *
 * @param[in] _colours  the colour settings.
 * @return the object.
 *
 * Only what the sheet sets: an automatic colour, palette, saturation or
 * brightness is left out, and is automatic again when read. The theme is the
 * window's, and is never written.
 */
DJsonValue
save_colours(
    const DColourSettings& _colours
)
{
    DJsonValue out = DJsonValue::object();

    // set: one role's colour, if the sheet sets it
    auto set = [&out](const char* _key,
                      DRgba       _colour)
    {
        // a colour set: written
        if (_colour != 0)
        {
            out.set(_key,
                    colour_value(_colour));
        }

        return;
    };

    // a palette chosen: written
    if (_colours.palette >= 0)
    {
        out.set("palette",
                DJsonValue::number(_colours.palette));
    }

    // a saturation chosen: written
    if (_colours.saturation >= 0.0f)
    {
        out.set("saturation",
                DJsonValue::real(_colours.saturation));
    }

    // a value chosen: written
    if (_colours.value >= 0.0f)
    {
        out.set("value",
                DJsonValue::real(_colours.value));
    }

    out.set("mode",
            word(modes,
                 _colours.mode));
    out.set("set_alpha",
            DJsonValue::real(_colours.set_alpha));
    out.set("range_alpha",
            DJsonValue::real(_colours.range_alpha));
    set("accent",
        _colours.accent);
    set("empty_cell",
        _colours.empty_cell);
    set("collision",
        _colours.collision);
    set("probe",
        _colours.probe);
    set("selection",
        _colours.selection);
    set("hover",
        _colours.hover);
    set("ghost",
        _colours.ghost);

    return out;
}

/**
 * @brief Forgets the defaults a sheet saved before themes and schemes were the
 *        window's wrote out.
 *
 * @param[in,out] _sheet  the sheet.
 *
 * A sheet saved before themes and schemes were the window's - one whose colours
 * name a "theme" - wrote every colour out, the defaults with the rest. A colour
 * that is one of those defaults, any old theme's, was never chosen: it becomes
 * automatic, so the sheet follows the window's theme and scheme. So do the
 * palette, saturation and brightness the old themes gave.
 */
void
forget_old_defaults(
    DSheet& _sheet
)
{
    DColourSettings& c = _sheet.colours;
    DGridSettings&   g = _sheet.grid;

    // forget: a colour, if it is one of the defaults listed
    auto forget = [](DRgba&                       _colour,
                     std::initializer_list<DRgba> _defaults)
    {
        // each default
        for (DRgba each : _defaults)
        {
            // the colour is one: forgotten
            if (_colour == each)
            {
                _colour = 0;
            }
        }

        return;
    };

    // dark, light and paper, midnight
    forget(c.accent,
           { 0x4C8DFFFFu, 0x2F6FE0FFu, 0x7AA2F7FFu });
    forget(c.empty_cell,
           { 0x2A2E36FFu, 0xEEF0F4FFu, 0x161A24FFu });
    forget(c.collision,
           { 0xFF4D4DFFu });
    forget(c.probe,
           { 0xFFC247FFu });
    forget(c.selection,
           { 0x4C8DFF40u, 0x2F6FE030u });
    forget(c.hover,
           { 0xFFFFFF1Cu, 0x0000001Au });
    forget(c.ghost,
           { 0xFFFFFFC0u, 0x202020C0u });
    forget(g.minor.colour,
           { 0x3B4252FFu, 0xC9CED8FFu, 0x262C3AFFu });
    forget(g.major.colour,
           { 0x7B8499FFu, 0x7A8294FFu });
    forget(g.rows.colour,
           { 0x2E333DFFu, 0xDDE1E8FFu, 0x1F2430FFu });
    forget(g.groups.colour,
           { 0x5A6275FFu, 0x9AA1B0FFu });
    forget(g.segments.colour,
           { 0x4C8DFFA0u, 0x2F6FE0B0u });
    forget(g.border.colour,
           { 0x5A6275FFu, 0x9AA1B0FFu });

    // the old default palette: automatic
    if (c.palette == 0)
    {
        c.palette = -1;
    }

    // near: whether a saved real is the default it was written from
    auto near = [](float _value,
                   float _default)
    {
        return (std::fabs(_value - _default) < 0.0005f);
    };

    // the old default saturation and value: automatic
    if ( ( (near(c.saturation,
                 0.62f)) &&
           (near(c.value,
                 0.92f)) ) ||
         ( (near(c.saturation,
                 0.70f)) &&
           (near(c.value,
                 0.82f)) ) )
    {
        c.saturation = -1.0f;
        c.value      = -1.0f;
    }

    return;
}

/**
 * @brief Reads every colour setting the object has, the rest left as they are.
 *
 * @param[in]     _value    the JSON; nullptr for none.
 * @param[in,out] _colours  the colour settings.
 */
void
load_colours(
    const DJsonValue* _value,
    DColourSettings&  _colours
)
{
    // no colours: nothing to read
    if (_value == nullptr)
    {
        return;
    }

    const DJsonValue& in = *_value;

    _colours.palette     = get_small(in,
                                     "palette",
                                     _colours.palette);
    _colours.saturation  = get_float(in,
                                     "saturation",
                                     _colours.saturation);
    _colours.value       = get_float(in,
                                     "value",
                                     _colours.value);
    _colours.mode        = read_word(in.find("mode"),
                                     modes,
                                     _colours.mode);
    _colours.set_alpha   = get_float(in,
                                     "set_alpha",
                                     _colours.set_alpha);
    _colours.range_alpha = get_float(in,
                                     "range_alpha",
                                     _colours.range_alpha);
    _colours.accent      = read_colour(in.find("accent"),
                                       _colours.accent);
    _colours.empty_cell  = read_colour(in.find("empty_cell"),
                                       _colours.empty_cell);
    _colours.collision   = read_colour(in.find("collision"),
                                       _colours.collision);
    _colours.probe       = read_colour(in.find("probe"),
                                       _colours.probe);
    _colours.selection   = read_colour(in.find("selection"),
                                       _colours.selection);
    _colours.hover       = read_colour(in.find("hover"),
                                       _colours.hover);
    _colours.ghost       = read_colour(in.find("ghost"),
                                       _colours.ghost);

    return;
}

/**
 * @brief Writes every generator setting, by its name, its templates as an
 *        array.
 *
 * @param[in] _gen  the settings.
 * @return the object.
 */
DJsonValue
save_gen(
    const DGenSettings& _gen
)
{
    DJsonValue out = DJsonValue::object();

    out.set("language",
            word(languages,
                 _gen.lang));
    out.set("form",
            word(forms,
                 _gen.form));
    out.set("style",
            word(gen_styles,
                 _gen.style));
    out.set("level",
            word(standards,
                 _gen.level));
    out.set("radix",
            word(radixes,
                 _gen.base));
    out.set("int_suffix",
            word(suffixes,
                 _gen.suffix));
    out.set("upper_hex",
            DJsonValue::boolean(_gen.upper_hex));
    out.set("upper_suffix",
            DJsonValue::boolean(_gen.upper_suffix));
    out.set("pad",
            DJsonValue::boolean(_gen.pad));
    out.set("banner",
            DJsonValue::boolean(_gen.banner));
    out.set("guard",
            DJsonValue::boolean(_gen.guard));
    out.set("pragma_once",
            DJsonValue::boolean(_gen.pragma_once));
    out.set("comments",
            DJsonValue::boolean(_gen.comments));
    out.set("sections",
            DJsonValue::boolean(_gen.sections));
    out.set("align",
            DJsonValue::boolean(_gen.align));
    out.set("file_name",
            DJsonValue::string(_gen.file_name));
    out.set("guard_name",
            DJsonValue::string(_gen.guard_name));
    out.set("namespace",
            DJsonValue::string(_gen.name_space));
    out.set("author",
            DJsonValue::string(_gen.author));
    out.set("data_model",
            word(models,
                 _gen.model));
    out.set("word",
            DJsonValue::number(_gen.word));

    DJsonValue templates = DJsonValue::array();

    // each template
    for (const DMacroTemplate& each : _gen.templates)
    {
        DJsonValue made = DJsonValue::object();

        made.set("enabled",
                 DJsonValue::boolean(each.enabled));
        made.set("applies",
                 DJsonValue::number(each.applies));
        made.set("name",
                 DJsonValue::string(each.name));
        made.set("params",
                 DJsonValue::string(each.params));
        made.set("body",
                 DJsonValue::string(each.body));
        made.set("note",
                 DJsonValue::string(each.note));

        // a wide one: said
        if (each.wide)
        {
            made.set("wide",
                     DJsonValue::boolean(true));
        }

        templates.push(std::move(made));
    }

    out.set("templates",
            std::move(templates));

    return out;
}

/**
 * @brief Reads every generator setting the object has.
 *
 * @param[in]     _value  the JSON; nullptr for none.
 * @param[in,out] _gen    the settings.
 *
 * Every generator setting the object has; a file with templates but none wide,
 * from before wide templates were, gets the default wide ones.
 *
 * Long on purpose: it is a field map, each generator setting as the file names
 * it.
 */
void
load_gen(
    const DJsonValue* _value,
    DGenSettings&     _gen
)
{
    // no generator: nothing to read
    if (_value == nullptr)
    {
        return;
    }

    const DJsonValue& in = *_value;

    _gen.lang         = read_word(in.find("language"),
                                  languages,
                                  _gen.lang);
    _gen.form         = read_word(in.find("form"),
                                  forms,
                                  _gen.form);
    _gen.style        = read_word(in.find("style"),
                                  gen_styles,
                                  _gen.style);
    _gen.level        = read_word(in.find("level"),
                                  standards,
                                  _gen.level);
    _gen.base         = read_word(in.find("radix"),
                                  radixes,
                                  _gen.base);
    _gen.suffix       = read_word(in.find("int_suffix"),
                                  suffixes,
                                  _gen.suffix);
    _gen.upper_hex    = get_bool(in,
                                 "upper_hex",
                                 _gen.upper_hex);
    _gen.upper_suffix = get_bool(in,
                                 "upper_suffix",
                                 _gen.upper_suffix);
    _gen.pad          = get_bool(in,
                                 "pad",
                                 _gen.pad);
    _gen.banner       = get_bool(in,
                                 "banner",
                                 _gen.banner);
    _gen.guard        = get_bool(in,
                                 "guard",
                                 _gen.guard);
    _gen.pragma_once  = get_bool(in,
                                 "pragma_once",
                                 _gen.pragma_once);
    _gen.comments     = get_bool(in,
                                 "comments",
                                 _gen.comments);
    _gen.sections     = get_bool(in,
                                 "sections",
                                 _gen.sections);
    _gen.align        = get_bool(in,
                                 "align",
                                 _gen.align);
    _gen.file_name    = get_text(in,
                                 "file_name",
                                 _gen.file_name);
    _gen.guard_name   = get_text(in,
                                 "guard_name",
                                 _gen.guard_name);
    _gen.name_space   = get_text(in,
                                 "namespace",
                                 _gen.name_space);
    _gen.author       = get_text(in,
                                 "author",
                                 _gen.author);
    _gen.model        = read_word(in.find("data_model"),
                                  models,
                                  _gen.model);
    _gen.word         = get_small(in,
                                  "word",
                                  _gen.word);

    const DJsonValue* templates = in.find("templates");

    // templates, where the file has them
    if (templates != nullptr)
    {
        bool wide_ones = false;

        _gen.templates.clear();

        // each template
        for (const DJsonValue& each : templates->items)
        {
            DMacroTemplate made;
            made.enabled = get_bool(each,
                                    "enabled",
                                    true);
            made.applies = get_small(each,
                                     "applies",
                                     0);
            made.name    = get_text(each,
                                    "name",
                                    "");
            made.params  = get_text(each,
                                    "params",
                                    "");
            made.body    = get_text(each,
                                    "body",
                                    "");
            made.note    = get_text(each,
                                    "note",
                                    "");
            made.wide    = get_bool(each,
                                    "wide",
                                    false);
            wide_ones    = ( (wide_ones) ||
                             (made.wide) );
            _gen.templates.push_back(std::move(made));
        }

        // a file from before wide sheets has none of theirs: the defaults
        if (!wide_ones)
        {
            // the default wide ones, for a file from before they were
            for (DMacroTemplate& each : default_wide_templates())
            {
                _gen.templates.push_back(std::move(each));
            }
        }
    }

    return;
}

/**
 * @brief Takes a file's name, in UTF-8, as the system means it.
 *
 * @param[in] _utf8  the name.
 * @return the path.
 *
 * A file's name as the system means it. Names travel through the program as
 * UTF-8 - typed into ImGui, or dropped on the window - and a stream opened by a
 * narrow string would read one in the system's code page on Windows; a path
 * made from UTF-8 says which.
 */
std::filesystem::path
file_path(
    const std::string& _utf8
)
{
#if D_ENV_CPP_FEATURE_LANG_CHAR8_T
    return std::filesystem::path(std::u8string(_utf8.begin(),
                                               _utf8.end()));
#else
    return std::filesystem::u8path(_utf8);
#endif  // D_ENV_CPP_FEATURE_LANG_CHAR8_T
}

/**
 * @brief Says what could not be done with a file, in the commands' words:
 *        `cannot DOING 'PATH': REASON`.
 *
 * @param[in] _doing   what was being done.
 * @param[in] _path    the file.
 * @param[in] _errnum  the errno value.
 * @return the text.
 *
 * What could not be done with a file, in the commands' words (the kit's
 * d_cli_file_error): `cannot DOING 'PATH': REASON`, REASON the system's words
 * for `_errnum` through string_fn's d_strerror_r, as the kit has them, left out
 * when the system gave none.
 */
std::string
file_problem(
    const char*        _doing,
    const std::string& _path,
    int                _errnum
)
{
    std::string problem = std::string("cannot ") + _doing + " '" + _path +
                          "'";

    // a reason the system gave
    if (_errnum != 0)
    {
        // left as it is where the system's words do not fit
        char reason[256] = "unknown error";

        (void)d_strerror_r(_errnum,
                           reason,
                           sizeof(reason));

        problem += ": ";
        problem += reason;
    }

    return problem;
}

/**
 * @brief Checks that an object is a sheet this build reads.
 *
 * @param[in]  _in     the file's top object.
 * @param[out] _error  why not, when it is not.
 * @return `true` if it is a bitwisedom sheet of a version this build reads;
 *         `false` with the error set if it has no bitwisedom format, or its
 *         version is past this build's.
 */
bool
readable_sheet(
    const DJsonValue& _in,
    std::string&      _error
)
{
    // no bitwisedom format
    if ( (_in.type != DJsonType::object) ||
         (get_text(_in,
                   "format",
                   "") != SHEET_FORMAT) )
    {
        _error = std::string("not a bitwisedom sheet: it has no \"format\": "
                             "\"") + SHEET_FORMAT + "\"";

        return false;
    }

    const DI64 version = get_int(_in,
                                 "version",
                                 0);

    // a version past this build's
    if (version > SHEET_VERSION)
    {
        _error = "the sheet is version " + format_signed(version) +
                 "; this build reads up to version " +
                 format_signed(SHEET_VERSION);

        return false;
    }

    return true;
}

/**
 * @brief Reads the definitions' sources, where the file has them as an array.
 *
 * @param[in]  _files  the array; nullptr for none.
 * @param[out] _out    receives the sources.
 *
 * The definitions' sources, where the file has them as an array: each object's
 * path, text and whether it shows the other side's names. An entry that is no
 * object is left out.
 */
void
load_definitions(
    const DJsonValue*               _files,
    std::vector<DDefinitionSource>& _out
)
{
    // none, or not as an array
    if ( (_files == nullptr) ||
         (_files->type != DJsonType::array) )
    {
        return;
    }

    // each
    for (const DJsonValue& entry : _files->items)
    {
        // not an object: left out
        if (entry.type != DJsonType::object)
        {
            continue;
        }

        DDefinitionSource source;
        source.path       = get_text(entry,
                                     "path",
                                     "");
        source.text       = get_text(entry,
                                     "text",
                                     "");
        source.show_other = get_bool(entry,
                                     "show_other",
                                     false);
        _out.push_back(std::move(source));
    }

    return;
}

/**
 * @brief Reads the column segments, where the file has them.
 *
 * @param[in]  _segments  the array; nullptr for none.
 * @param[out] _out       receives the segments.
 *
 * The column segments, where the file has them: each one's name, bits, colour
 * and whether it is collapsed.
 */
void
load_segments(
    const DJsonValue*            _segments,
    std::vector<DColumnSegment>& _out
)
{
    // none
    if (_segments == nullptr)
    {
        return;
    }

    // each segment
    for (const DJsonValue& each : _segments->items)
    {
        DColumnSegment segment;
        segment.name      = get_text(each,
                                     "name",
                                     "");
        segment.lsb       = get_small(each,
                                      "lsb",
                                      0);
        segment.msb       = get_small(each,
                                      "msb",
                                      0);
        segment.colour    = read_colour(each.find("colour"),
                                        0);
        segment.collapsed = get_bool(each,
                                     "collapsed",
                                     false);
        _out.push_back(std::move(segment));
    }

    return;
}

}  // anonymous namespace


//==============================================================================
// 4.  SHEETS
//==============================================================================

/*
sheet_object
  Built member by member with DJsonValue::set, which keeps the order they are
put in.
*/
DJsonValue
sheet_object(
    const DSheet& _sheet
)
{
    DJsonValue out = DJsonValue::object();

    out.set("format",
            DJsonValue::string(SHEET_FORMAT));
    out.set("version",
            DJsonValue::number(SHEET_VERSION));
    out.set("title",
            DJsonValue::string(_sheet.title));
    out.set("width",
            DJsonValue::number(_sheet.width));
    out.set("numbering",
            word(numberings,
                 _sheet.bits));
    out.set("msb_left",
            DJsonValue::boolean(_sheet.msb_left));
    out.set("byte_order",
            word(orders,
                 _sheet.bytes));
    out.set("prefix",
            DJsonValue::string(_sheet.prefix));
    out.set("suffix",
            DJsonValue::string(_sheet.suffix));
    out.set("trim_both",
            DJsonValue::string(_sheet.trim_both));
    out.set("trim_left",
            DJsonValue::string(_sheet.trim_left));
    out.set("trim_right",
            DJsonValue::string(_sheet.trim_right));
    out.set("probe",
            hex_value(_sheet.probe));
    out.set("environment",
            DJsonValue::string(_sheet.environment));
    DJsonValue definitions = DJsonValue::array();
    // each definition's source
    for (const DDefinitionSource& source : _sheet.definitions)
    {
        DJsonValue entry = DJsonValue::object();
        entry.set("path",
                  DJsonValue::string(source.path));
        entry.set("text",
                  DJsonValue::string(source.text));
        entry.set("show_other",
                  DJsonValue::boolean(source.show_other));
        definitions.items.push_back(std::move(entry));
    }
    out.set("definitions",
            std::move(definitions));

    DJsonValue rows = DJsonValue::array();

    // each top-level row
    for (const DRow& child : _sheet.root.children)
    {
        rows.push(save_row(child));
    }

    out.set("rows",
            std::move(rows));

    DJsonValue segments = DJsonValue::array();

    // each column segment
    for (const DColumnSegment& each : _sheet.segments)
    {
        DJsonValue made = DJsonValue::object();

        made.set("name",
                 DJsonValue::string(each.name));
        made.set("lsb",
                 DJsonValue::number(each.lsb));
        made.set("msb",
                 DJsonValue::number(each.msb));
        made.set("colour",
                 colour_value(each.colour));
        made.set("collapsed",
                 DJsonValue::boolean(each.collapsed));
        segments.push(std::move(made));
    }

    out.set("segments",
            std::move(segments));
    out.set("grid",
            save_grid(_sheet.grid));
    out.set("colours",
            save_colours(_sheet.colours));
    out.set("generator",
            save_gen(_sheet.gen));

    return out;
}

/*
save_sheet
  sheet_object, written by write_json.
*/
std::string
save_sheet(
    const DSheet& _sheet
)
{
    return write_json(sheet_object(_sheet));
}

/*
load_sheet
  parse_json, then sheet_from_object.
*/
bool
load_sheet(
    std::string_view _text,
    DSheet&          _sheet,
    std::string&     _error
)
{
    DJsonValue in;

    // not JSON
    if (!parse_json(_text,
                    in,
                    _error))
    {
        return false;
    }

    return sheet_from_object(in,
                             _sheet,
                             _error);
}

/*
sheet_from_object
  readable_sheet checks the format and the version first. Then each part the
object has, its defaults where it has none, and the colours of a file from
before themes forgotten, so they follow the theme.
*/
bool
sheet_from_object(
    const DJsonValue& _object,
    DSheet&           _sheet,
    std::string&      _error
)
{
    const DJsonValue& in = _object;

    // not a sheet, or not one this build reads
    if (!readable_sheet(in,
                        _error))
    {
        return false;
    }

    DSheet made = make_sheet(get_text(in,
                                      "title",
                                      "untitled"),
                             get_small(in,
                                       "width",
                                       32));

    made.bits        = read_word(in.find("numbering"),
                                 numberings,
                                 made.bits);
    made.msb_left    = get_bool(in,
                                "msb_left",
                                made.msb_left);
    made.bytes       = read_word(in.find("byte_order"),
                                 orders,
                                 made.bytes);
    made.prefix      = get_text(in,
                                "prefix",
                                "");
    made.suffix      = get_text(in,
                                "suffix",
                                "");
    made.trim_both   = get_text(in,
                                "trim_both",
                                "");
    made.trim_left   = get_text(in,
                                "trim_left",
                                "");
    made.trim_right  = get_text(in,
                                "trim_right",
                                "");
    made.probe       = read_hex(in.find("probe"),
                                DWide());
    made.environment = get_text(in,
                                "environment",
                                "");

    load_definitions(in.find("definitions"),
                     made.definitions);
    load_colours(in.find("colours"),
                 made.colours);
    load_grid(in.find("grid"),
              made.grid);
    load_gen(in.find("generator"),
             made.gen);

    const DJsonValue* colours = in.find("colours");

    // a file from before themes: its colours forgotten
    if ( (colours != nullptr) &&
         (colours->find("theme") != nullptr) )
    {
        forget_old_defaults(made);
    }

    int               top  = 0;
    const DJsonValue* rows = in.find("rows");

    // rows, where the file has them
    if (rows != nullptr)
    {
        // each top-level row
        for (const DJsonValue& each : rows->items)
        {
            made.root.children.push_back(load_row(each,
                                                  top));
        }
    }

    load_segments(in.find("segments"),
                  made.segments);

    made.next_id = top + 1;

    // the special rows anchored only to rows the sheet has
    (void)settle_specials(made);

    _sheet = std::move(made);

    return true;
}

/*
generator_object
  save_gen.
*/
DJsonValue
generator_object(
    const DGenSettings& _gen
)
{
    return save_gen(_gen);
}

/*
read_generator
  load_gen.
*/
void
read_generator(
    const DJsonValue* _object,
    DGenSettings&     _gen
)
{
    load_gen(_object,
             _gen);

    return;
}


//==============================================================================
// 5.  WORDS AND FILES
//==============================================================================

/*
enum_word
  each enumeration a file names, as the word it writes.
*/
std::string
enum_word(
    DEncoding _value
)
{
    return word(encodings,
                _value).text;
}

/*
enum_word
  The word from DRadix's table.
*/
std::string
enum_word(
    DRadix _value
)
{
    return word(radixes,
                _value).text;
}

/*
enum_word
  The word from DIntSuffix's table.
*/
std::string
enum_word(
    DIntSuffix _value
)
{
    return word(suffixes,
                _value).text;
}

/*
enum_word
  The word from DNumbering's table.
*/
std::string
enum_word(
    DNumbering _value
)
{
    return word(numberings,
                _value).text;
}

/*
enum_word
  The word from DByteOrder's table.
*/
std::string
enum_word(
    DByteOrder _value
)
{
    return word(orders,
                _value).text;
}

/*
enum_word
  The word from DDefKind's table.
*/
std::string
enum_word(
    DDefKind _value
)
{
    return word(def_kinds,
                _value).text;
}

namespace
{

/**
 * @brief Reads a word as one enumeration's value, by its table.
 *
 * @param[in]  _word   the word.
 * @param[in]  _table  the enumeration's words, from its first value.
 * @param[out] _value  the value.
 * @return `true` if the table has the word.
 */
template<typename Enum>
bool
read_any(
    const std::string& _word,
    const DWords&      _table,
    Enum&              _value
)
{
    // each word of the table
    for (std::size_t i = 0; i < _table.names.size(); ++i)
    {
        // the word
        if (_word == _table.names[i])
        {
            _value = static_cast<Enum>(static_cast<int>(i) + _table.first);

            return true;
        }
    }

    return false;
}

}  // anonymous namespace

/*
read_enum
  a word as each enumeration a file names; false, leaving the value, for
a word the enumeration has not.
*/
bool
read_enum(
    const std::string& _word,
    DEncoding&         _value
)
{
    return read_any(_word,
                    encodings,
                    _value);
}

/*
read_enum
  read_any, over DRadix's table.
*/
bool
read_enum(
    const std::string& _word,
    DRadix&            _value
)
{
    return read_any(_word,
                    radixes,
                    _value);
}

/*
read_enum
  read_any, over DIntSuffix's table.
*/
bool
read_enum(
    const std::string& _word,
    DIntSuffix&        _value
)
{
    return read_any(_word,
                    suffixes,
                    _value);
}

/*
read_enum
  read_any, over DNumbering's table.
*/
bool
read_enum(
    const std::string& _word,
    DNumbering&        _value
)
{
    return read_any(_word,
                    numberings,
                    _value);
}

/*
read_enum
  read_any, over DByteOrder's table.
*/
bool
read_enum(
    const std::string& _word,
    DByteOrder&        _value
)
{
    return read_any(_word,
                    orders,
                    _value);
}

/*
read_enum
  read_any, over DDefKind's table.
*/
bool
read_enum(
    const std::string& _word,
    DDefKind&          _value
)
{
    return read_any(_word,
                    def_kinds,
                    _value);
}

/*
read_file
  The whole file, as bytes, through file_path, so a UTF-8 path opens on Windows;
errno, cleared first, gives the reason it could not be opened.
*/
bool
read_file(
    const std::string& _path,
    std::string&       _text,
    std::string&       _error
)
{
    errno = 0;

    std::ifstream in(file_path(_path),
                     std::ios::binary);

    // the file could not be opened
    if (!in)
    {
        _error = file_problem("read",
                              _path,
                              errno);

        return false;
    }

    _text.assign(std::istreambuf_iterator<char>(in),
                 std::istreambuf_iterator<char>());

    return true;
}

/*
write_file
  The file replaced, as bytes, through file_path; errno, cleared before the open
and again before the write, gives the reason either failed.
*/
bool
write_file(
    const std::string& _path,
    const std::string& _text,
    std::string&       _error
)
{
    errno = 0;

    std::ofstream out(file_path(_path),
                      std::ios::binary | std::ios::trunc);

    // the file could not be opened
    if (!out)
    {
        _error = file_problem("write",
                              _path,
                              errno);

        return false;
    }

    errno = 0;
    out << _text;
    out.flush();

    // the write failed
    if (!out)
    {
        _error = file_problem("write",
                              _path,
                              errno);

        return false;
    }

    return true;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
