/*******************************************************************************
* djinterp [tools]                                                     sheet.hpp
*
* The sheet: a tree of symbols, each row one symbol mapped to a value.
*   A sheet is the document bitwisedom edits and saves. It has a width - the
* bits a value may use: up to 64, an integer's, or wider, up to MAX_WIDTH,
* when its values are sets of bits that C holds as arrays of words - and a
* tree of rows. A row is a group or
* a symbol; groups hold rows and collapse like the nodes of a tree. A symbol
* is one C macro to be: a name, mapped to a value, and the definition the
* value comes from -
*
*     bit          one bit:                          (1u << 3)
*     range        a run of bits, as a mask:         (0x7u << 4)
*     field_value  a number placed in a range,       (0x2u << 4)
*                  in one of five encodings
*     literal      a number, positive or negative:   0x1234u, (-3)
*     expression   an expression over other symbols: (D_READ | D_WRITE)
*     macro        a macro, verbatim:                D_IS_SET(x) (...)
*                  function-like, or object-like and
*                  valued by evaluating it as C
*
*   NAMES are built from affixes: the sheet's prefix, then each enclosing
* group's prefix, outermost first, then the row's own; the suffixes close in
* the reverse order. A group may isolate itself from the groups around it.
* The same cascade carries the literal format - radix and integer suffix -
* down from the sheet to the row.
*   The sheet also carries how it is looked at and how it is written out:
* the grid's lines, cells and columns, its colours, and the C/C++ generator's
* settings, so a saved sheet opens looking as it was left. Its colours may
* each be left automatic, and most are: the window's theme - dark or light
* - and its colour scheme then choose them, and a sheet that sets one
* keeps it whichever theme it is opened in.
*   Rows have ids, unique within a sheet and never reused; everything that
* refers to a row (a field_value's range, the selection, a drag) holds an
* id, so rows can move without breaking references.
*
* HOW TO USE
* ----------
*   make_sheet makes an empty sheet and make_document a whole one; insert_row,
* move_row and remove_row change its tree, find_row and parent_of walk it; the
* sheet's settings structs are its grid, colours and generator, kept with it and
* saved with it (persist.hpp).
*
* OPTIONS
* -------
*   Every setting a sheet keeps, in sections 3.1 to 3.3, each with its default;
* the window's Options and the command line's `set` change them.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. MAX_WIDTH (bits.hpp) bounds the width.
* None of its own. Below C++17 the file is empty rather than an error
* (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/sheet.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Enumerations
         1.  DRowKind
         2.  DDefKind
         3.  DEF_KIND_COUNT
         4.  DRadix
         5.  DIntSuffix
         6.  DNumbering
         7.  DByteOrder
         8.  DLineStyle
         9.  DCollapsedStyle
         10. DGridFill
         11. DValueForm
         12. VALUE_FORM_COUNT
         13. DColourMode
         14. DDataModel
         15. DATA_MODEL_COUNT
         16. DSortKey
         17. SORT_KEY_COUNT
         18. DSpecialKind
         19. SPECIAL_KIND_COUNT
         20. DSpecialPlace
    2.  Colours
         1.  DRgba
2.  ROWS
    ----
    1.  row
         1.  DRow
3.  SETTINGS
    --------
    1.  Grid
         1.  DLineSpec
         2.  DColumnSegment
         3.  DDisplayRule
         4.  DSpecialRow
         5.  DGridSettings
    2.  Colours, themes and schemes
         1.  THEME_COUNT
             SCHEME_COUNT
         2.  DColourSettings
         3.  DSchemeColours
         4.  DLook
    3.  Generator
         1.  DLanguage
         2.  STANDARD_COUNT
         3.  DMacroTemplate
         4.  DGenSettings
4.  THE SHEET
    ---------
    1.  sheet
         1.  DSheet
    2.  Tree operations
    3.  What the grid shows
         1.  DShownPart
         2.  SHOWN_PART_COUNT
         3.  DCellShows
    4.  Special rows
         1.  special_name
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_SHEET_HPP
#define DJINTERP_TOOLS_BITWISEDOM_SHEET_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <functional>  // std::function
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./bits.hpp"  // DU64, DI64, DEncoding
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


namespace bitwisedom
{


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Enumerations
//------------------------------------------------------------------------------
// 1.1.1
// DRowKind
//   enum: whether a row holds rows or defines a symbol.
enum class DRowKind : int
{
    group = 0,
    symbol
};

// 1.1.2
// DDefKind
//   enum: where a symbol's value comes from.
enum class DDefKind : int
{
    bit = 0,
    range,
    field_value,
    literal,
    expression,
    macro
};

// 1.1.3
// DEF_KIND_COUNT
//   constant: how many definition kinds there are.
const int DEF_KIND_COUNT = 6;

// 1.1.4
// DRadix
//   enum: how a literal is written in the generated header. shift writes a
// bit as (1u << n) and a run as (mask << lsb).
enum class DRadix : int
{
    inherit = -1,
    hex     = 0,
    dec,
    oct,
    bin,
    shift
};

// 1.1.5
// DIntSuffix
//   enum: the integer suffix a generated literal carries.
enum class DIntSuffix : int
{
    inherit = -1,
    none    = 0,
    u,
    ul,
    ull
};

// 1.1.6
// DNumbering
//   enum: which bit is called bit 0 on screen. The generated header always
// counts from the least significant bit, as C does.
enum class DNumbering : int
{
    lsb0 = 0,
    msb0
};

// 1.1.7
// DByteOrder
//   enum: which byte is called byte 0, for byte ranges and labels.
enum class DByteOrder : int
{
    little = 0,
    big
};

// 1.1.8
// DLineStyle
//   enum: how a grid line is drawn.
enum class DLineStyle : int
{
    solid = 0,
    dashed,
    dotted
};

// 1.1.9
// DCollapsedStyle
//   enum: what a collapsed column segment shows of each row.
enum class DCollapsedStyle : int
{
    hex = 0,
    dots,
    count,
    blank
};

// 1.1.10
// DGridFill
//   enum: what takes the width the grid has beyond what it needs: the bits'
// cells, widened alike; the name column; or nothing, the grid ending where
// its columns do.
enum class DGridFill : int
{
    cells = 0,
    names,
    none
};

// 1.1.11
// DValueForm
//   enum: how the symbols column writes a row's value when it lists rows
// by value: as the header writes it, in the row's own radix; or every row
// alike - in hex, decimal or binary, as the run from its lowest set bit
// shifted there, or as the bits it sets.
enum class DValueForm : int
{
    written = 0,
    hex,
    dec,
    bin,
    shift,
    bits
};

// 1.1.12
// VALUE_FORM_COUNT
//   constant: how many value forms there are.
const int VALUE_FORM_COUNT = 6;

// 1.1.13
// DColourMode
//   enum: where a set bit's colour comes from.
enum class DColourMode : int
{
    row = 0,
    group,
    kind,
    accent
};

// 1.1.14
// DDataModel
//   enum: the widths C leaves to the target, as the evaluator of macros
// takes them. lp64 is Linux's and macOS's 64-bit model (a 64-bit long),
// llp64 Windows' (a 32-bit long), ilp32 any 32-bit target's.
enum class DDataModel : int
{
    lp64 = 0,
    llp64,
    ilp32
};

// 1.1.15
// DATA_MODEL_COUNT
//   constant: how many data models there are.
const int DATA_MODEL_COUNT = 3;

// 1.1.16
// DSortKey
//   enum: the order the grid and the tree show each group's rows in: the
// sheet's own, or sorted - by symbol name, the macro the header defines;
// by name, the row's own; by short name; by value; by lowest bit; by width
// in bits; by kind; or by note. Groups come first among their siblings,
// sorted by name where the key is a name, in the sheet's order where it is
// not. The sheet's order is what its header follows, sorted or not.
enum class DSortKey : int
{
    sheet = 0,
    symbol,
    name,
    short_name,
    value,
    lowest,
    width,
    kind,
    note
};

// 1.1.17
// SORT_KEY_COUNT
//   constant: how many sort keys there are.
const int SORT_KEY_COUNT = 9;

// 1.1.18
// DSpecialKind
//   enum: a row of the grid's own, not the sheet's: the probe, a scratch
// value; or the usage - how many symbols allocate each bit.
enum class DSpecialKind : int
{
    probe = 0,
    usage
};

// 1.1.19
// SPECIAL_KIND_COUNT
//   constant: how many kinds of special row there are.
const int SPECIAL_KIND_COUNT = 2;

// 1.1.20
// DSpecialPlace
//   enum: where a special row is shown: pinned below every row - at the
// grid's foot while the rows leave room - or above every row; or among the
// rows, in the tree, where a usage row counts only its group's rows.
enum class DSpecialPlace : int
{
    bottom = 0,
    top,
    tree
};

// 1.2    Colours
//------------------------------------------------------------------------------
// 1.2.1
// DRgba
//   type: a colour packed as 0xRRGGBBAA. Zero, transparent black, is never a
// useful colour for a row, a role or a line, so a zero means "choose one for
// me": the palette chooses a row's, the theme and scheme everything else's.
using DRgba = re_std::uint32_t;

/**
 * @brief Packs a colour from its channels.
 *
 * @param[in] _r  red, in [0, 1].
 * @param[in] _g  green, in [0, 1].
 * @param[in] _b  blue, in [0, 1].
 * @param[in] _a  alpha, in [0, 1].
 * @return the colour: each channel clamped and rounded to a byte, red in the
 *         top byte and alpha in the lowest.
 */
D_NODISCARD
DRgba
make_rgba(
    float _r,
    float _g,
    float _b,
    float _a
);

/**
 * @brief Reads a colour's channel.
 *
 * @param[in] _colour  the colour.
 * @param[in] _index   the channel, red at 0; held to 0 to 3.
 * @return the channel, in [0, 1].
 */
D_NODISCARD
float
channel(
    DRgba _colour,
    int   _index
);

/**
 * @brief Gives a colour another alpha.
 *
 * @param[in] _colour  the colour.
 * @param[in] _alpha   the alpha, in [0, 1].
 * @return the colour, its lowest byte replaced.
 */
D_NODISCARD
DRgba
with_alpha(
    DRgba _colour,
    float _alpha
);

/**
 * @brief Makes a colour from hue, saturation and value.
 *
 * @param[in] _h  the hue, in turns; it wraps, so any real is one.
 * @param[in] _s  the saturation, in [0, 1].
 * @param[in] _v  the value, in [0, 1].
 * @param[in] _a  alpha, in [0, 1].
 * @return the colour.
 */
D_NODISCARD
DRgba
from_hsv(
    float _h,
    float _s,
    float _v,
    float _a
);

/**
 * @brief Picks a palette's colour for an index.
 *
 * @note Successive indices step round the hue circle by the golden ratio, so
 *       any run of neighbours is well spread; each palette then bends the hue,
 *       saturation and value. The colour-blind-safe palette is Okabe and Ito's
 *       seven, round again darker, then lighter.
 *
 * @param[in] _palette     the palette.
 * @param[in] _index       the index.
 * @param[in] _saturation  the saturation, in [0, 1].
 * @param[in] _value       the brightness, in [0, 1].
 * @return the colour.
 */
D_NODISCARD
DRgba
palette_colour(
    int   _palette,
    int   _index,
    float _saturation,
    float _value
);

/**
 * @brief Takes the automatic colour, 0, as another.
 *
 * @param[in] _colour     the colour.
 * @param[in] _automatic  the colour 0 stands for.
 * @return `_colour`, or `_automatic` for 0.
 */
D_NODISCARD
DRgba
or_else(
    DRgba _colour,
    DRgba _automatic
);

/**
 * @brief Writes a colour as a sheet file does: eight hex digits after #, alpha
 *        last.
 *
 * @param[in] _colour  the colour.
 * @return the text.
 */
D_NODISCARD
std::string
rgba_text(
    DRgba _colour
);

/**
 * @brief Reads a colour: six or eight hex digits, with or without #; six are
 *        opaque.
 *
 * @param[in]  _text    the text.
 * @param[out] _colour  receives the colour, only when every digit is one.
 * @return whether it was read.
 */
D_NODISCARD
bool
parse_rgba(
    const std::string& _text,
    DRgba&             _colour
);


//==============================================================================
// 2.  ROWS
//==============================================================================

// 2.1    row
//------------------------------------------------------------------------------
// 2.1.1
// DRow
//   struct: one row of the sheet - a group, or a symbol and its definition.
// Every field is meaningful for the kinds its comment names; the others keep
// their values, so switching a symbol's kind back and forth loses nothing.
struct DRow
{
    // every row
    int         id          = 0;
    DRowKind    kind        = DRowKind::symbol;
    std::string name;
    std::string short_name;           // the abbreviation the grid may show
    std::string note;                 // the brief comment in the generated
                                      // header
    DRgba       colour      = 0;
    bool        transparent = false;  // no fill (distinct from automatic)
    bool        emit        = true;
    std::string prefix;
    std::string suffix;

    // groups
    bool collapsed     = false;
    bool isolate       = false;  // ignore enclosing groups' affixes
    bool name_children = false;  // use this container's name as a prefix
    bool exclusive     = true;   // warn when its allocations overlap

    // symbols
    DDefKind    def      = DDefKind::bit;
    int         bit      = 0;      // bit
    int         lsb      = 0;      // range; field_value without a field
    int         width    = 1;      // range; field_value without a field
    int         field    = 0;      // field_value: the range row's id
    DEncoding   enc      = DEncoding::unsigned_binary;
    DI64        bias     = 0;      // field_value, offset binary
    DI64        number   = 0;      // field_value: the number placed
    DWide       literal;           // literal: the bits
    bool        negative = false;  // literal: written as negative
    int         digits   = 0;      // literal: at least this many digits
    std::string expr;              // expression
    std::string params;            // macro: "x, v", or "x, ..."
    std::string body;              // macro: C, with {name} for symbols;
                                   // its lines keep their indentation
    bool        callable = false;  // macro: function-like, even with no
                                   // parameters - NAME()
    DRadix      fmt      = DRadix::inherit;
    DIntSuffix  suf      = DIntSuffix::inherit;

    std::vector<DRow> children;
};

/**
 * @brief Says whether a row can contain nested rows: a group or a range can;
 *        every other symbol is a leaf.
 *
 * @param[in] _row  the row.
 * @return whether it can.
 */
inline
bool
can_contain(
    const DRow& _row
)
{
    return ( (_row.kind == DRowKind::group) ||
             ( (_row.kind == DRowKind::symbol) &&
               (_row.def == DDefKind::range) ) );
}


//==============================================================================
// 3.  SETTINGS
//==============================================================================

// 3.1    Grid
//------------------------------------------------------------------------------
// 3.1.1
// DLineSpec
//   struct: one kind of grid line - whether it shows, and how. Its colour is
// automatic while it is zero.
struct DLineSpec
{
    bool       show      = true;
    float      thickness = 1.0f;
    DRgba      colour    = 0;
    DLineStyle style     = DLineStyle::solid;
};

// 3.1.2
// DColumnSegment
//   struct: a named run of columns, collapsible to one narrow column.
struct DColumnSegment
{
    std::string name;
    int         lsb       = 0;
    int         msb       = 7;
    DRgba       colour    = 0;
    bool        collapsed = false;
};

// 3.1.3
// DDisplayRule
//   struct: how a region of the grid shows its cells, against the sheet's
// own settings: its digits, a range's name across its cells, and its
// colour. The region is rows - those named, by id, and every row within
// them; none for every row - by bits, from lsb to msb; an msb below the
// lsb for every bit. Each of the three is -1 as the sheet says, 0 not
// shown - the colour, its bits drawn plain - or 1 shown. Rules apply in
// order; a later one over a cell wins. A rule that names rows no longer in
// the sheet covers nothing - never every row.
struct DDisplayRule
{
    std::vector<int> rows;
    int              lsb    = 0;
    int              msb    = -1;
    int              digits = -1;
    int              names  = -1;
    int              colour = -1;
};

// 3.1.4
// DSpecialRow
//   struct: one of the grid's special rows, and where it is shown. Among
// the rows, it comes just before the row `before`; with none - or that row
// gone - at the end of the rows of `parent`, a group or range, or of the
// sheet's, 0. Rows of a kind are as many as the sheet places, every one
// showing the same thing: the sheet's one probe, or its usage - a usage
// row in a group counting the group's rows, a subtotal. The grid's
// show_probe and show_usage show or hide every row of their kind at once.
// `id` is the row's own among the specials, from 1.
struct DSpecialRow
{
    int           id     = 0;
    DSpecialKind  kind   = DSpecialKind::probe;
    DSpecialPlace place  = DSpecialPlace::bottom;
    int           parent = 0;
    int           before = 0;
};

// 3.1.5
// DGridSettings
//   struct: how the grid is drawn: its lines, cells, columns and labels,
// the order its rows are shown in, the regions that show their cells
// otherwise, and where its special rows are.
struct DGridSettings
{
    bool       lines             = true;   // every grid line at once
    DLineSpec  minor;                      // between bits
    DLineSpec  major;                      // every major_every bits
    DLineSpec  rows;                       // between rows
    DLineSpec  groups;                     // above each group
    DLineSpec  segments;                   // between column segments
    DLineSpec  border;                     // around the grid
    int        major_every       = 8;
    float      cell_width        = 20.0f;
    float      cell_height       = 22.0f;
    float      cell_gap          = 2.0f;
    float      rounding          = 3.0f;
    float      name_width        = 190.0f;
    float      value_width       = 104.0f;
    float      indent            = 14.0f;
    int        index_every       = 1;
    int        auto_segments     = 8;      // 0, 4, 8 or 16 bits
    bool       show_indices      = true;
    bool       show_digits       = false;
    bool       show_probe        = false;  // every probe row
    bool       show_usage        = false;  // every usage row
    bool       lines_past_rows   = false;  // lines down the room below
    bool       show_labels       = true;   // a range's name across its cells
    bool       show_colours      = true;   // its rows' colours in its cells
    bool       show_names        = true;
    bool       show_values       = false;  // opt in to the value column
    bool       show_bits         = true;
    bool       values_first      = false;  // swap the two text columns
    bool       show_cell_boxes   = false;  // draw each cell as its own box
    bool       square_cells      = true;   // rows follow the cells' width
    float      cell_ratio        = 0.8f;   // ... as this share of it
    bool       full_names        = false;  // macro names, not local ones
    bool       names_by_value    = false;  // the symbols column: values
    DValueForm names_value_form  = DValueForm::written;  // ... as
    bool       abbreviate_unused = false;
    int        unused_run        = 4;
    DCollapsedStyle collapsed         = DCollapsedStyle::hex;
    DGridFill  fill              = DGridFill::cells;
    DSortKey   sort_by           = DSortKey::sheet;
    bool       sort_descending   = false;
    std::vector<DDisplayRule> rules;
    std::vector<DSpecialRow> specials;     // settle_specials keeps one of
                                           // each kind at least
};

// 3.2    Colours, themes and schemes
//------------------------------------------------------------------------------
// 3.2.1
// THEME_COUNT / SCHEME_COUNT
//   constants: the window's themes - 0 dark, 1 light - and its colour
// schemes - 0 vivid, 1 pastel, 2 earth, 3 neon, 4 colour-blind safe. A
// scheme's palette, for automatic row colours, has the scheme's number.
const int THEME_COUNT  = 2;
const int SCHEME_COUNT = 5;

/**
 * @brief Names a theme, as a menu shows it.
 *
 * @param[in] _theme  the theme: 1 light; anything else dark, the default.
 * @return the name.
 */
D_NODISCARD
const char*
theme_name(
    int _theme
);

/**
 * @brief Names a colour scheme, as a menu shows it.
 *
 * @param[in] _scheme  the scheme, held to the schemes there are.
 * @return the name.
 */
D_NODISCARD
const char*
scheme_name(
    int _scheme
);

// 3.2.2
// DColourSettings
//   struct: how a sheet is coloured. A zero colour, and a negative palette,
// saturation or brightness, is automatic: the theme and scheme the sheet is
// shown with choose it. `theme` is the theme a look was made for - it is
// the window's, and is not saved with the sheet.
struct DColourSettings
{
    int         theme       = 0;
    int         palette     = -1;
    float       saturation  = -1.0f;
    float       value       = -1.0f;
    DColourMode mode        = DColourMode::row;
    float       set_alpha   = 0.92f;
    float       range_alpha = 0.30f;
    DRgba       accent      = 0;
    DRgba       empty_cell  = 0;
    DRgba       collision   = 0;
    DRgba       probe       = 0;
    DRgba       selection   = 0;
    DRgba       hover       = 0;
    DRgba       ghost       = 0;
};

// 3.2.3
// DSchemeColours
//   struct: what a colour scheme gives one theme: the window's surfaces -
// behind everything, behind the panels, behind fields, and the text - and
// a value for everything a sheet may leave automatic.
struct DSchemeColours
{
    DRgba           window   = 0;
    DRgba           panel    = 0;
    DRgba           frame    = 0;
    DRgba           text     = 0;
    DColourSettings colours;
    DRgba           minor    = 0;
    DRgba           major    = 0;
    DRgba           rows     = 0;
    DRgba           groups   = 0;
    DRgba           segments = 0;
    DRgba           border   = 0;
};

/**
 * @brief A colour scheme's colours for a theme.
 *
 * @param[in] _theme   the theme: 0 dark, 1 light; out of range, held to the
 *                     nearest.
 * @param[in] _scheme  the scheme, from 0 to SCHEME_COUNT - 1; out of range,
 *                     held to the nearest.
 * @return the scheme's colours, for that theme.
 */
D_NODISCARD
DSchemeColours
scheme_for(
    int _theme,
    int _scheme
);

// 3.2.4
// DLook
//   struct: a sheet's colours and grid as the window draws them, every
// automatic colour filled in.
struct DLook
{
    DColourSettings colours;
    DGridSettings   grid;
};

/**
 * @brief Colours and a grid, with what they leave automatic filled in.
 *
 * @param[in] _colours  the sheet's colours: a zero colour, and a negative
 *                      palette, saturation or brightness, is automatic.
 * @param[in] _grid     the sheet's grid settings.
 * @param[in] _theme    the theme the automatic values come from.
 * @param[in] _scheme   the colour scheme the automatic values come from.
 * @return the look, with every automatic value resolved.
 */
D_NODISCARD
DLook
make_look(
    const DColourSettings& _colours,
    const DGridSettings&   _grid,
    int                    _theme,
    int                    _scheme
);

// 3.3    Generator
//------------------------------------------------------------------------------
// 3.3.1
// DLanguage
//   enum: the language the generator writes, C or C++.
enum class DLanguage : int
{
    c = 0,
    cpp
};

// DGenForm
//   enum: what the generator writes a symbol as: a macro, or a constant.
enum class DGenForm : int
{
    macros = 0,
    constants
};

// DGenStyle
//   enum: the generated header's style: djinterp's, or plain.
enum class DGenStyle : int
{
    djinterp = 0,
    plain
};

// DStandard
//   enum: the language level the generator writes for.
enum class DStandard : int
{
    c99 = 0,
    c11,
    c17,
    c23,
    cpp98,
    cpp11,
    cpp14,
    cpp17,
    cpp20,
    cpp23
};

// 3.3.2
// STANDARD_COUNT
//   constant: how many language levels the generator knows.
const int STANDARD_COUNT = 10;

/**
 * @brief The data model of the machine bitwisedom was built for.
 *
 * @return the data model, which a new sheet takes.
 */
D_NODISCARD
DDataModel
host_data_model();

// 3.3.3
// DMacroTemplate
//   struct: a macro written beside every symbol of the kinds it applies to.
// name, params and body take placeholders: {NAME} the symbol's macro name,
// {LOCAL} its local name, {VALUE} its value as a literal, {MASK} its mask,
// {SHIFT} its lowest bit, {WIDTH} its width, {BIT} its bit, {PREFIX} and
// {SUFFIX} its affixes. An empty params writes an object-like macro.
//   A template is for one kind of sheet: a `wide` one is written for a sheet
// wider than an integer, the rest for the others. A wide sheet's take more
// placeholders: {FIELD} a value's range's macro name; {WORD} the word a
// range or a bit begins in, {WORD_SHIFT} where in it, {WORD_MASK} its bits
// there, {WORD_BITS} a word's width; {BITSET} the prefix of the sheet's
// array macros; and {GET} and {PUT}, the expressions that read a range of
// an array and write one, across words.
struct DMacroTemplate
{
    bool        enabled = true;
    int         applies = 0;  // a bit per DDefKind
    std::string name;
    std::string params;
    std::string body;
    std::string note;
    bool        wide    = false;
};

// 3.3.4
// DGenSettings
//   struct: everything the C/C++ generator is told.
struct DGenSettings
{
    DLanguage   lang         = DLanguage::c;
    DGenForm    form         = DGenForm::macros;
    DGenStyle   style        = DGenStyle::djinterp;
    DStandard   level        = DStandard::c99;
    DRadix      base         = DRadix::hex;
    DIntSuffix  suffix       = DIntSuffix::u;
    bool        upper_hex    = true;
    bool        upper_suffix = false;
    bool        pad          = true;
    bool        banner       = true;
    bool        guard        = true;
    bool        pragma_once  = false;
    bool        comments     = true;
    bool        sections     = true;
    bool        align        = true;
    std::string file_name    = "bitfields.h";
    std::string guard_name;  // empty: derived from the file name
    std::string name_space;  // C++ constants: the namespace
    std::string author       = "bitwisedom";
    DDataModel  model        = host_data_model();

    int                         word = 32;  // a wide sheet's array words, in
                                            // bits
    std::vector<DMacroTemplate> templates;
};


//==============================================================================
// 4.  THE SHEET
//==============================================================================

// 4.1    sheet
//------------------------------------------------------------------------------
// DDefinitionSource
//   struct: an imported preprocessor file. Its text is kept in the sheet's
// JSON document, so the sheet still reads the same if the file moves.
struct DDefinitionSource
{
    std::string path;
    std::string text;
    bool        show_other = false;
};

// 4.1.1
// DSheet
//   struct: the document.
struct DSheet
{
    std::string                    title    = "untitled";
    int                            width    = 32;
    DNumbering                     bits     = DNumbering::lsb0;
    bool                           msb_left = true;
    DByteOrder                     bytes    = DByteOrder::little;
    std::string                    prefix;
    std::string                    suffix;
    std::string                    trim_both;    // comma-separated tokens at
                                                 // either end
    std::string                    trim_left;    // tokens at the start of each
                                                 // local name
    std::string                    trim_right;   // tokens at the end of each
                                                 // local name
    DRow                           root;
    DWide                          probe;
    std::vector<DColumnSegment>    segments;
    DGridSettings                  grid;
    DColourSettings                colours;
    DGenSettings                   gen;
    std::vector<DDefinitionSource> definitions;  // imported preprocessor files
    std::string                    environment;  // #defines its macros are
                                                 // evaluated in, which the
                                                 // header does not write
    int                            next_id  = 1;
};

// 4.2    Tree operations
//------------------------------------------------------------------------------
/**
 * @brief Makes a sheet with its root group, default lines and templates, and no
 *        rows.
 *
 * @param[in] _title  its title.
 * @param[in] _width  its width, in bits.
 * @return the sheet, for the importers, the examples and the other callers that
 *         fill a sheet themselves.
 */
D_NODISCARD
DSheet
make_sheet(
    const std::string& _title,
    int                _width
);

/**
 * @brief Makes File > New's document: a sheet holding an editable full-width
 *        range named root, with no fill, and in it one bit, FLAG, at bit 0.
 *
 * @param[in] _title  its title.
 * @param[in] _width  its width, in bits.
 * @return the sheet.
 */
D_NODISCARD
DSheet
make_document(
    const std::string& _title,
    int                _width
);

/**
 * @brief Sets the grid's lines and the colours back as a new sheet has them:
 *        every colour automatic, so the theme and scheme it is shown with
 *        choose them.
 *
 * @param[in,out] _sheet  the sheet.
 */
void
reset_view(
    DSheet& _sheet
);

/**
 * @brief Gives every colour the sheet sets back to the theme and scheme: the
 *        roles, the palette and its saturation and brightness, and the lines'
 *        colours.
 *
 * @note The rows' own colours, and everything that is not a colour, are left
 *       alone.
 *
 * @param[in,out] _sheet  the sheet.
 */
void
automatic_colours(
    DSheet& _sheet
);

/**
 * @brief Makes the look a sheet is drawn with, under a theme and a scheme.
 *
 * @param[in] _sheet   the sheet.
 * @param[in] _theme   the theme.
 * @param[in] _scheme  the colour scheme.
 * @return the look.
 */
D_NODISCARD
DLook
make_look(
    const DSheet& _sheet,
    int           _theme,
    int           _scheme
);

/**
 * @brief Makes the narrow templates a new sheet starts with: a range's shift,
 *        width, getter and setter; a bit's place and test; a value's test; and
 *        a bit's width.
 *
 * @return the templates.
 */
D_NODISCARD
std::vector<DMacroTemplate>
default_templates();

/**
 * @brief Makes the templates a sheet wider than an integer writes beside its
 *        symbols, where a symbol is a place in an array of words.
 *
 * @return the templates: a range's width, where it begins, and its value read
 *         from and written into an array; a bit's word and mask, and a test of
 *         it; a value compared with its field. Only the ranges' are on to begin
 *         with.
 */
D_NODISCARD
std::vector<DMacroTemplate>
default_wide_templates();

/**
 * @brief A wide sheet's array words, in bits.
 *
 * @param[in] _sheet  the sheet.
 * @return 8, 16, 32 or 64.
 */
D_NODISCARD
int
word_bits(
    const DSheet& _sheet
);

/**
 * @brief Says a kind's bit, by its place in DDefKind, so the kinds a template
 *        applies to are one int.
 *
 * @param[in] _kind  the kind.
 * @return the bit.
 */
D_NODISCARD
int
applies_bit(
    DDefKind _kind
);

/**
 * @brief Finds a row by its id.
 *
 * @param[in,out] _sheet  the sheet.
 * @param[in]     _id     the id; the root has 0.
 * @return the row; nullptr when no row has it.
 */
D_NODISCARD
DRow*
find_row(
    DSheet& _sheet,
    int     _id
);

/**
 * @brief Finds a row by its id.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _id     the id; the root has 0.
 * @return the row; nullptr when no row has it.
 */
D_NODISCARD
const DRow*
find_row(
    const DSheet& _sheet,
    int           _id
);

/**
 * @brief Finds the parent of a row.
 *
 * @param[in,out] _sheet  the sheet.
 * @param[in]     _id     the row's id.
 * @return the parent; nullptr when no row has the id, or for the root.
 */
D_NODISCARD
DRow*
parent_of(
    DSheet& _sheet,
    int     _id
);

// DRowIndex
//   class: every row of a sheet by its id, found at once. find_row walks
// the tree, which is quick for one row and slow for each of a thousand; an
// index walks it once. It is as good as the rows it points at: anything
// that invalidates pointers into the sheet's rows invalidates it.
class DRowIndex
{
public:
    /**
     * @brief Indexes every row of a sheet by its id.
     *
     * @param[in] _sheet  the sheet, whose rows the index points at; anything
     *                    that invalidates a pointer into them invalidates the
     *                    index.
     */
    explicit
    DRowIndex(
        const DSheet& _sheet
    );

    /**
     * @brief Finds the row with an id.
     *
     * @param[in] _id  the id.
     * @return the row; nullptr when no row has it.
     */
    D_NODISCARD
    const DRow* find(
        int _id
    ) const;

private:
    std::vector<const DRow*> m_rows;  // by id
};

/**
 * @brief Walks a sheet's rows depth first, parents before children; the root
 *        itself is not visited.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _visit  called with each row, its parent and its depth, from 0.
 */
void
walk(
    const DSheet&                                             _sheet,
    const std::function<void(const DRow&, const DRow&, int)>& _visit
);

/**
 * @brief Inserts a row into a group.
 *
 * @param[in,out] _sheet   the sheet; its next id is consumed.
 * @param[in]     _parent  the group's id; a symbol's id inserts beside it.
 * @param[in]     _index   the position among the group's children; -1 or
 *                         past the end appends.
 * @param[in]     _row     the row; its id, and its children's, are replaced.
 * @post   Pointers and references into _sheet's rows are invalid.
 * @return the new row's id, or 0 if _parent names no row.
 */
int
insert_row(
    DSheet&     _sheet,
    int         _parent,
    int         _index,
    const DRow& _row
);

/**
 * @brief Removes a row, and everything in it, from the sheet.
 *
 * @param[in,out] _sheet  the sheet.
 * @param[in]     _id     the row; the root cannot be removed.
 * @post   Pointers and references into _sheet's rows are invalid.
 * @return `true` if a row was removed.
 */
bool
remove_row(
    DSheet& _sheet,
    int     _id
);

/**
 * @brief Moves a row to a new place in the tree.
 *
 * @param[in,out] _sheet   the sheet.
 * @param[in]     _id      the row to move.
 * @param[in]     _parent  the group to move it into.
 * @param[in]     _index   its position there; -1 appends.
 * @post   Pointers and references into _sheet's rows are invalid.
 * @return `true` if it moved: not into itself, nor into its own subtree.
 */
bool
move_row(
    DSheet& _sheet,
    int     _id,
    int     _parent,
    int     _index
);

/**
 * @brief Opens or closes a group and every group within it, as the tree
 *        and the grid show them.
 *
 * @param[in,out] _sheet  the sheet.
 * @param[in]     _id     the group; the root's id is every group the sheet
 *                        has. A symbol's id, or an id no row has, changes
 *                        nothing.
 * @param[in]     _open   true to open them, false to close them.
 * @return how many groups were changed: 0 when each already was so.
 */
int
open_groups(
    DSheet& _sheet,
    int     _id,
    bool    _open
);

/**
 * @brief Finds the lowest bit a group's bit and range rows leave free.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _group  the group's id; a symbol stands for its group.
 * @return the bit, within the tightest range the group is in, however far up.
 */
D_NODISCARD
int
next_free_bit(
    const DSheet& _sheet,
    int           _group
);

/**
 * @brief Says whether a macro row takes arguments: it has parameters, or is
 *        marked callable.
 *
 * @param[in] _row  the row.
 * @return whether it does.
 */
D_NODISCARD
bool
function_like(
    const DRow& _row
);

// 4.3    What the grid shows
//------------------------------------------------------------------------------
// 4.3.1
// DShownPart
//   enum: a part of what a cell shows, which a display rule sets: its
// digit; the name of a range, or a value's number, written across it; and
// its row's colour.
enum class DShownPart : int
{
    digits = 0,
    names,
    colour
};

// 4.3.2
// SHOWN_PART_COUNT
//   constant: how many parts a display rule sets.
const int SHOWN_PART_COUNT = 3;

// 4.3.3
// DCellShows
//   struct: what one cell of the grid shows.
struct DCellShows
{
    bool digits = false;
    bool names  = true;
    bool colour = true;
};

/**
 * @brief Reads a rule's setting of one part.
 *
 * @param[in] _rule  the rule.
 * @param[in] _part  the part.
 * @return -1 as the sheet says, 0 hidden, 1 shown; -1 for a part there is not.
 */
D_NODISCARD
int
rule_part(
    const DDisplayRule& _rule,
    DShownPart          _part
);

/**
 * @brief The rule's setting of one part, to set.
 *
 * @param[in,out] _rule  the rule.
 * @param[in]     _part  the part.
 * @return the setting; colour's for a part there is not.
 */
int&
rule_part(
    DDisplayRule& _rule,
    DShownPart    _part
);

/**
 * @brief Reads whether the grid shows a part.
 *
 * @param[in] _grid  the grid's settings.
 * @param[in] _part  the part.
 * @return whether it does; true for a part there is not.
 */
D_NODISCARD
bool
grid_shows(
    const DGridSettings& _grid,
    DShownPart           _part
);

/**
 * @brief The grid's flag for a part, to set.
 *
 * @param[in,out] _grid  the grid's settings.
 * @param[in]     _part  the part.
 * @return the flag; colour's for a part there is not.
 */
bool&
grid_shows(
    DGridSettings& _grid,
    DShownPart     _part
);

/**
 * @brief Reads what a cell shows of a part.
 *
 * @param[in] _cell  the cell's parts.
 * @param[in] _part  the part.
 * @return whether it shows it; true for a part there is not.
 */
D_NODISCARD
bool
shows(
    const DCellShows& _cell,
    DShownPart        _part
);

/**
 * @brief A row's id, then the ids of the groups and ranges it is in, innermost
 *        first, the root's left out.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _id     the row's id.
 * @return the ids, the row's own first: what a rule over rows is matched
 *         against, so a rule over a group covers every row in it.
 */
D_NODISCARD
std::vector<int>
lineage(
    const DSheet& _sheet,
    int           _id
);

/**
 * @brief The rules over any of a row's cells, in order: for shown_at, which
 *        a row's cells are each asked of.
 *
 * @param[in] _grid     the grid's settings.
 * @param[in] _lineage  the row's lineage.
 * @return the rules, pointing into _grid.
 */
D_NODISCARD
std::vector<const DDisplayRule*>
rules_over(
    const DGridSettings&    _grid,
    const std::vector<int>& _lineage
);

/**
 * @brief What a cell of a row shows - one bit's, or a column's of several:
 *        the grid's own settings, as the rules over the row change them
 *        where they cover any of the cell's bits; the last to set a part
 *        wins.
 *
 * @param[in] _grid  the grid's settings.
 * @param[in] _over  the rules over the row, from rules_over.
 * @param[in] _lsb   the cell's lowest bit.
 * @param[in] _msb   its highest.
 * @return what it shows.
 */
D_NODISCARD
DCellShows
shown_at(
    const DGridSettings&                    _grid,
    const std::vector<const DDisplayRule*>& _over,
    int                                     _lsb,
    int                                     _msb
);

/**
 * @brief Sets whether a region of the grid shows a part: the last rule, if
 *        it is over just that region, takes it, else a new rule does -
 *        so it wins over every rule before it - and the part is taken from
 *        any earlier rule over just that region. Rules left setting nothing
 *        are dropped.
 *
 * @param[in,out] _grid   the grid's settings.
 * @param[in]     _rows   the region's rows, by id; none for every row.
 * @param[in]     _lsb    its lowest bit.
 * @param[in]     _msb    its highest; below _lsb for every bit.
 * @param[in]     _part   what is set.
 * @param[in]     _value  -1 as the rest of the grid shows it - no rule over
 *                        just the region sets it; 0 hidden; 1 shown.
 * @param[in]     _only   shown there and nowhere else: the grid's own
 *                        setting and every other rule's taken back first,
 *                        and _value taken as 1.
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
);

/**
 * @brief Drops from the grid's rules the rows a sheet no longer has, and a
 *        rule left with none - which would otherwise cover every row.
 *
 * @param[in,out] _sheet  the sheet.
 * @return how many rules were changed or dropped.
 */
int
prune_rules(
    DSheet& _sheet
);

// 4.4    Special rows
//------------------------------------------------------------------------------
// 4.4.1
// special_name
/**
 * @brief Names a kind of special row, as a sheet file writes it: "probe",
 *        "usage".
 *
 * @param[in] _kind  the kind.
 * @return the name.
 */
D_NODISCARD
const char*
special_name(
    DSpecialKind _kind
);

/**
 * @brief Names a special row's place, as a sheet file writes it.
 *
 * @param[in] _place  the place; any other is bottom.
 * @return the name.
 */
D_NODISCARD
const char*
place_name(
    DSpecialPlace _place
);

/**
 * @brief Keeps the grid's special rows whole: one of each kind at least -
 *        a kind with none gets one, pinned at the bottom, probe first -
 *        every one with an id of its own, and every one among the rows
 *        anchored only to rows the sheet has: a row gone is let go of, its
 *        parent then, and the sheet's own rows last.
 *
 * @param[in,out] _sheet  the sheet.
 * @return whether anything was changed.
 */
bool
settle_specials(
    DSheet& _sheet
);

/**
 * @brief Finds a special row by its id.
 *
 * @param[in,out] _grid  the grid's settings.
 * @param[in]     _id    the id.
 * @return the row; nullptr when no special row has it.
 */
D_NODISCARD
DSpecialRow*
find_special(
    DGridSettings& _grid,
    int            _id
);

/**
 * @brief Finds a special row by its id.
 *
 * @param[in] _grid  the grid's settings.
 * @param[in] _id    the id.
 * @return the row; nullptr when no special row has it.
 */
D_NODISCARD
const DSpecialRow*
find_special(
    const DGridSettings& _grid,
    int                  _id
);

/**
 * @brief Adds a special row of a kind's, just after another, or at the
 *        bottom: a copy of where the other is.
 *
 * @param[in,out] _grid  the grid's settings.
 * @param[in]     _kind  its kind.
 * @param[in]     _like  the special row it is placed as, and after; 0 for
 *                       pinned at the bottom, last.
 * @return its id.
 */
int
add_special(
    DGridSettings& _grid,
    DSpecialKind   _kind,
    int            _like
);

/**
 * @brief Removes a special row. The last of its kind stays, hidden with its
 *        kind - it keeps where it was for when its kind is shown again.
 *
 * @param[in,out] _grid  the grid's settings.
 * @param[in]     _id    the special row.
 * @return whether it went, or its kind was hidden.
 */
bool
remove_special(
    DGridSettings& _grid,
    int            _id
);

/**
 * @brief Moves a special row: pinned at the top or the bottom, or among the
 *        rows; and in the specials' order, just before another - which
 *        orders rows pinned alike, or anchored alike - or last.
 *
 * @param[in,out] _grid    the grid's settings.
 * @param[in]     _id      the special row.
 * @param[in]     _place   where it goes.
 * @param[in]     _parent  among the rows: the group or range it is in.
 * @param[in]     _before  among the rows: the row it comes before; 0, its
 *                         parent's end.
 * @param[in]     _ahead   the special row it is put before in their order;
 *                         0 for last.
 * @return whether it moved.
 */
bool
place_special(
    DGridSettings& _grid,
    int            _id,
    DSpecialPlace  _place,
    int            _parent,
    int            _before,
    int            _ahead
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_SHEET_HPP
