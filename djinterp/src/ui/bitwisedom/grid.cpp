/*******************************************************************************
* djinterp [tools]                                                      grid.cpp
*
* The bit grid: one row per symbol, one column per bit.
*   The grid scrolls both ways inside its own child window, with the column
* headings pinned to the top and the name and value columns pinned to the
* left, as a spreadsheet's are. Everything is drawn with the window's draw
* list from one layout, computed each frame: the columns - a bit each, or
* one for a collapsed segment or an abbreviated run of unused bits - and
* the rows - the probe and usage rows pinned at the top, every visible row
* of the tree in the order the sheet's sort shows them, with those placed
* among them, then the add row and those pinned at the bottom, at the
* grid's foot while the rows leave room.
*   GRID LINES are drawn over the cells, each kind under its own switch,
* thickness, colour and style: between bits, every n bits, between rows,
* above groups, at segment edges, and around the whole - stopping where the
* rows do, unless the sheet runs them down the room below.
*   INTERACTION posts events and changes nothing itself. A click on a name
* selects its row; on a group's arrow, opens or closes it; on a segment's
* heading, collapses or expands it; on a cell, edits the row's bit. A drag
* across a row's cells defines a range, or paints a literal's bits. A
* double-click on a name, or on a segment's heading, renames it where it is
* shown, in a field over it; a right-click opens the menu for the row, the
* segment, the symbols column's heading or the sheet under the mouse. While
* the tree's own window is closed, the symbols column is the tree: a row
* dragged by its name moves in the sheet, and a row selected has an "Add
* child..." field under its group's rows, with a + that opens the Add node
* window. A probe or usage row dragged by its name moves among the rows,
* or is pinned; a usage row in a group counts the group's rows.
*   THE KEYBOARD moves the grid's cursor, Excel's way, while the sheet's
* window is in front: the arrows, with Shift extending the range and Ctrl
* going to an edge; Home, End and End mode, Page Up and Page Down, Enter and
* Tab round a range, the selections of Shift+Space, Ctrl+Space and Ctrl+A,
* F8's Extend mode - the name and value columns standing for the frozen
* panes. ImGui's own navigation is kept off those keys. Each key is one
* event: the cell the cursor goes to, the range from corner to corner, and
* the rows and bits it covers; the cell is scrolled into view once the
* event has been applied.
*   COLUMNS are resized by their edges, which light up under the mouse: the
* name and value columns' by a drag of the edge after them, which a
* double-click fits to their text; the bits' cells, all at once, by a drag of
* any boundary in the ruler, which a double-click puts back to the default.
* The grid fills its panel: the room it has beyond what its columns need
* goes to the bits' cells, widened alike, or to the name column, as the
* sheet says - or to nothing, and then the rows end where the columns do.
* PROPORTIONAL CELLS, the default, make every row as tall as the sheet's
* share of a bit's cell's width - four fifths, or 1 for square: the cells
* still widen to fill the room, until they are as wide as the cell settings
* allow; and a cell width set by hand is the width they take. What a column
* or a heading cannot show for want of room - a name or a value cut short, a
* run of bits shown as one column, a band's name - the mouse shows in full.
*   WHAT A CELL SHOWS - its digit, a range's name across it, its row's
* colour - is the grid's settings, as the display rules over its row and
* its bits change them. A row with no fill, or a cell whose colour is
* hidden, draws its set bits plain: the theme's text, faintly.
*   TEXT is drawn in the ink that reads on what lies beneath it - a cell's
* fill, a range's label chip, a selected row, a band - whatever colour the
* sheet gave it; a row with no fill puts its name on its own ground.
*   The ADD ROW after the symbols is a "+", and a faded "Add new..." beside
* it; a press on either opens the menu of what to add.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/grid.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/elements.hpp"  // corresponding header

// std
#include <algorithm>  // std::max, std::min
#include <cmath>      // std::fabs, std::floor, std::sqrt
#include <cstddef>    // std::size_t
#include <cstdlib>    // std::atoi
#include <map>        // std::map
#include <string>     // std::string
#include <utility>    // std::pair
#include <vector>     // std::vector
// imgui
#include <imgui.h>                  // ImGui, ImDrawList
#include <imgui_internal.h>         // the window's inner rectangle
#include <misc/cpp/imgui_stdlib.h>  // InputText over std::string
// bitwisedom
#include "../../../inc/djinterp/tools/bitwisedom/resolve.hpp"  // macro_body
#include "../../../inc/ui/bitwisedom/settings.hpp"  // NAMES_BY_VALUE
#include "../../../inc/ui/bitwisedom/theme.hpp"  // to_u32, mono_font,


                                                 // ink_on, legible,
                                                 // composite

namespace bitwisedom
{
namespace gui
{

namespace
{

using uxoxo::option_set;
using uxoxo::platform::imgui_frame;

// DColumn
//   struct: one displayed column - a bit, or a run of bits shown as one.
struct DColumn
{
    int   lsb       = 0;
    int   msb       = 0;
    bool  collapsed = false;  // a collapsed segment
    bool  unused    = false;  // an abbreviated run nothing uses
    int   segment   = -1;     // index into the layout's segments
    float x         = 0.0f;   // from the cells' left edge
    float w         = 0.0f;
};

// DBand
//   struct: one segment as the heading shows it.
struct DBand
{
    int         lsb       = 0;
    int         msb       = 0;
    int         user      = -1;  // the sheet's segment, or -1: automatic
    bool        collapsed = false;
    std::string name;
    DRgba       colour    = 0;
};

// row_kind_shown
//   enum: what a grid row is: the probe, a row of the sheet's, the usage
// row, the add row - and the "Add child..." field under the rows of the
// group or range a name typed there goes into.
enum class DShown
{
    probe,
    sheet,
    usage,
    add,
    child
};

// DGridRow
//   struct: one displayed row. A probe or usage row has the special row it
// shows; among the rows, how deep it is indented, and - a usage row - the
// group or range whose rows it counts, 0 for the sheet's.
struct DGridRow
{
    DShown              kind     = DShown::sheet;
    const DResolvedRow* resolved = nullptr;
    const DRow*         source   = nullptr;
    const DSpecialRow*  special  = nullptr;
    int                 depth    = 0;
    int                 scope    = 0;
};

// DStroke
//   struct: a press-and-drag across one row's cells, from press to release.
struct DStroke
{
    bool active    = false;
    int  row       = 0;
    int  row_to    = 0;
    bool rectangle = false;
    int  from      = -1;
    int  to        = -1;
    bool set       = true;
};

// DResize
//   struct: a drag of the name or value column's right edge.
struct DResize
{
    bool        active = false;
    std::string column;
};

// DHeaderDrag
//   struct: a drag of the pinned symbols or value column's heading, which
// swaps the two columns where it is let go over the other's.
struct DHeaderDrag
{
    bool  active  = false;
    bool  names   = false;
    float start_x = 0.0f;
};

/**
 * @brief The drag of a pinned column's heading of the document whose grid is
 *        being drawn: each document's grid has its own, so one never reaches
 *        another drawn after it in the same frame.
 *
 * @return the state, kept in its grid's.
 */
DHeaderDrag&
the_header_drag();

// DWidening
//   struct: a drag of a boundary in the ruler, which sizes every bit's cell
// at once: the boundary, the cells' width when the drag began, where the
// mouse was then, and how many cells lie left of the boundary - the ones
// the mouse's movement is shared between.
struct DWidening
{
    bool  active   = false;
    int   boundary = -1;
    float width    = 0.0f;  // the sheet's, unscaled
    float from     = 0.0f;
    int   cells    = 1;
    float last     = 0.0f;  // the width last asked for
};

// DBandClick
//   struct: the band the last press in the heading collapsed or expanded,
// so a double-click can put it back as it was before renaming it. An
// automatic band the press collapsed became the sheet's segment `created`.
struct DBandClick
{
    bool   valid   = false;
    double time    = 0.0;
    long   user    = -1;
    long   created = -1;
    int    lsb     = 0;
    int    msb     = 0;
};

// DDraft
//   struct: a rename being typed in the grid: whose, and the text so far.
struct DDraft
{
    int         row     = 0;
    int         segment = -1;
    std::string text;
    bool        focus   = false;  // the field is to take the keyboard
    bool        live    = false;  // the field has had the keyboard
};

// DSpot
//   struct: what lies under a point of the grid.
struct DSpot
{
    bool header   = false;  // in the heading
    bool band     = false;  // in the heading's band strip
    bool ruler    = false;  // in the heading's ruler
    bool names    = false;  // in the pinned name and value columns
    bool name     = false;  // in the name column itself
    int  row      = -1;     // the row, or -1
    int  column   = -1;     // the column, or -1
    int  edge     = 0;      // 1: the name column's edge; 2: the value's
    int  boundary = -1;     // a ruler boundary: the column left of it
    int  by       = -1;     // a button over the name column: 0 symbol
                            // name, 1 name, 2 value
};

// DNameButton
//   struct: one of the buttons over the name column, as a frame lays it
// out: where it lies, and what it says.
struct DNameButton
{
    ImVec2      min;
    ImVec2      max;
    const char* label = "";
};

// EDGE_REACH
//   constant: how near an edge or a boundary the mouse must be to drag it,
// at a scale of one.
const float EDGE_REACH = 4.0f;

// SQUARE_MOST
//   constant: the widest a square cell grows to fill the grid's room, at a
// scale of one: the most the cell settings allow. Past it a row would be
// taller than any cell height a sheet can ask for, and the room is left.
const float SQUARE_MOST = 56.0f;

// LABEL_CHIP
//   constant: how opaque the chip under a range's name is, over its cells.
const float LABEL_CHIP = 0.85f;

// PLAIN_SET
//   constant: how opaque a set bit is drawn with no colour - a row with no
// fill, or a cell whose colour the display rules hide: the theme's text,
// faintly, so a set bit always shows.
const float PLAIN_SET = 0.30f;

// NAMES_BY / NAMES_BY_TIPS
//   constants: the labels of the buttons over the symbols column, which
// choose what it lists each row by - its symbol name, its own name, or its
// value - longest first, a column too narrow for one set taking the next;
// and what the first two buttons' tooltips say. The value button says, in
// the two longer sets, how values are written while the column lists them.
const char* const NAMES_BY[3][3] = {
    { "symbol name", "name", "value" },
    { "symbol",      "name", "value" },
    { "S",           "N",    "V" } };
const char* const NAMES_BY_TIPS[2] = {
    "list each row by its symbol name: the macro the header defines",
    "list each row by its own name, as the symbols panel does" };

// FORM_LABELS / FORM_WAYS
//   constants: what the value button says while the symbols column writes
// SORT_WORDS
//   constant: each sort key, as the heading and its tooltip write it.
const char* const SORT_WORDS[SORT_KEY_COUNT] = {
    "the sheet", "symbol name", "name", "short name", "value", "lowest bit",
    "width", "kind", "note" };

// values in each form, as DValueForm numbers them - "value" for the way
// the header writes them - and how its tooltip names each form.
const char* const FORM_LABELS[VALUE_FORM_COUNT] = {
    "value", "hex", "dec", "bin", "shift", "bits" };
const char* const FORM_WAYS[VALUE_FORM_COUNT] = {
    "as the header writes them",
    "in hex",
    "in decimal",
    "in binary",
    "as a run shifted into place, 0x3 << 4",
    "as the bits they set, 5:4" };

// RUNS_MOST
//   constant: how many runs of bits the symbols column names, by value as
// bits, before it says how many more there are.
const int RUNS_MOST = 4;

// BUTTON_TEXT / BUTTON_PAD / BUTTON_RISE / BUTTON_FADE
//   constants: the size the symbols column's buttons write at, against the
// interface's font - the ruler's size; the room either side of a label,
// and above and below it, at a scale of one; and how opaque the words of a
// button not chosen are until the mouse is on it.
const float BUTTON_TEXT = 0.82f;
const float BUTTON_PAD  = 5.0f;
const float BUTTON_RISE = 2.0f;
const float BUTTON_FADE = 0.70f;

// ROW_DRAG
//   constant: what a row dragged by its name carries, as the tree's rows
// do: its id, as a long.
const char* const ROW_DRAG = "bitwisedom.row";

// SPECIAL_DRAG
//   constant: what a probe or usage row dragged by its name carries: its
// id among the special rows, as a long.
const char* const SPECIAL_DRAG = "bitwisedom.special";

// GRID_KEYS
//   constant: the keys the grid takes from ImGui's navigation while it has
// the keyboard: the cursor's, as a spreadsheet's are. Tab is taken too,
// without Ctrl.
const ImGuiKey GRID_KEYS[] = {
    ImGuiKey_UpArrow,  ImGuiKey_DownArrow, ImGuiKey_LeftArrow,
    ImGuiKey_RightArrow, ImGuiKey_PageUp,  ImGuiKey_PageDown,
    ImGuiKey_Home,     ImGuiKey_End,       ImGuiKey_Enter,
    ImGuiKey_KeypadEnter, ImGuiKey_Space };

// DTally
//   struct: what a usage row counts: how many symbols allocate each bit,
// and how many bits are allocated at all.
struct DTally
{
    std::vector<int> usage;
    int              allocated = 0;
};

// DLayout
//   struct: the grid's geometry for one frame.
struct DLayout
{
    std::vector<DColumn>  columns;
    std::vector<DBand>    bands;
    std::vector<DGridRow> rows;
    float                 name_w       = 0.0f;
    float                 value_w      = 0.0f;
    bool                  values_first = false;
    float                 cells_w      = 0.0f;
    float                 cell_w       = 0.0f;  // a bit's cell, as drawn
    float                 room         = 0.0f;  // the width it fills
    float                 band_h       = 0.0f;
    float                 ruler_h      = 0.0f;
    float                 header_h     = 0.0f;
    float                 row_h        = 0.0f;

    // the special rows pinned above every row, and below: the first are the
    // rows' first, the last their last; and the add row's index, where the
    // rows of the tree end
    std::size_t pinned_top    = 0;
    std::size_t pinned_bottom = 0;
    std::size_t tree_end      = 0;

    // what the usage rows among the rows count, by the group or range whose
    // rows they count
    std::map<int, DTally> subtotals;
};

/**
 * @brief The stroke across a row's cells of the document whose grid is being
 *        drawn: each document's grid has its own, so one never reaches another
 *        drawn after it in the same frame.
 *
 * @return the state, kept in its grid's.
 */
DStroke&
the_stroke();

/**
 * @brief The drag of a pinned column's edge of the document whose grid is being
 *        drawn: each document's grid has its own, so one never reaches another
 *        drawn after it in the same frame.
 *
 * @return the state, kept in its grid's.
 */
DResize&
the_resize();

/**
 * @brief The drag of a ruler boundary of the document whose grid is being
 *        drawn: each document's grid has its own, so one never reaches another
 *        drawn after it in the same frame.
 *
 * @return the state, kept in its grid's.
 */
DWidening&
the_widening();

/**
 * @brief The band the last press in the heading collapsed or expanded of the
 *        document whose grid is being drawn: each document's grid has its own,
 *        so one never reaches another drawn after it in the same frame.
 *
 * @return the state, kept in its grid's.
 */
DBandClick&
the_band_click();

/**
 * @brief The rename being typed of the document whose grid is being drawn: each
 *        document's grid has its own, so one never reaches another drawn after
 *        it in the same frame.
 *
 * @return the state, kept in its grid's.
 */
DDraft&
the_draft();

// DRest
//   struct: what the mouse rests on in the grid's pinned columns or its
// heading, and since when: their tooltips wait for a rest, as ImGui's own
// do, where a cell's shows at once.
struct DRest
{
    long   key   = -1;
    double since = 0.0;
};

/**
 * @brief The rest of the mouse, for the tooltips that wait for one of the
 *        document whose grid is being drawn: each document's grid has its own,
 *        so one never reaches another drawn after it in the same frame.
 *
 * @return the state, kept in its grid's.
 */
DRest&
the_rest();

/**
 * @brief Whether the mouse has rested on something long enough for its tooltip.
 *
 * @param[in] _key  what it rests on; -1 is nothing, and starts the wait again.
 * @return `true` once it has rested on the same _key for ImGui's tooltip delay.
 */
bool
rested(
    long _key
)
{
    DRest&       held = the_rest();
    const double now  = ImGui::GetTime();

    if (held.key != _key)
    {
        held.key   = _key;
        held.since = now;
    }

    return ( (_key >= 0) &&
             (now - held.since >= static_cast<double>(
                                      ImGui::GetStyle().HoverDelayNormal)) );
}

// DCellsDrawn
//   struct: how a row's cells in view were drawn: how many wrote a digit,
// how many were filled in the row's colour, and how many set ones were
// drawn plain.
struct DCellsDrawn
{
    int digits   = 0;
    int coloured = 0;
    int plain    = 0;
};

// DSighting
//   struct: where the last frame drew the grid's parts, for grid_spot.
struct DSighting
{
    bool                     drawn        = false;
    ImVec2                   origin;
    ImVec2                   view_min;
    float                    name_w       = 0.0f;
    float                    value_w      = 0.0f;
    bool                     values_first = false;
    float                    band_h       = 0.0f;
    float                    ruler_h      = 0.0f;
    float                    header_h     = 0.0f;
    float                    row_h        = 0.0f;
    float                    end          = 0.0f;  // where the columns end
    float                    room         = 0.0f;  // the width they were laid
                                                   // out to
    std::vector<DColumn>     columns;
    std::vector<int>         ids;                  // each row's; 0 for the
                                                   // probe and usage
    std::vector<int>         specials;             // each special row's id; 0
                                                   // for others
    std::vector<float>       tops;                 // where each row's top was
    std::vector<float>       names;                // where each row's name
                                                   // begins
    int                      add          = -1;    // the add row's index
    int                      child        = -1;    // the "Add child..." row's
    float                    add_x        = 0.0f;  // the middle of its label
    std::vector<ImVec2>      buttons;              // the middle of each name
                                                   // column button
    std::vector<std::string> labels;               // what the name column wrote
                                                   // for each row it drew,
                                                   // before fitting
    std::vector<float>       ends;                 // ... and where it ended
    std::vector<std::string> notes;                // what a row with no bits
                                                   // wrote over its cells
    std::vector<DCellsDrawn> painted;              // how each row's cells were
                                                   // drawn
};

// DReveal
//   struct: a cell the keyboard moved the cursor to, to be scrolled into
// view once the event that moves it there has been applied: its row and
// column, as the cursor names them, and how many more frames to wait.
struct DReveal
{
    int row    = 0;
    int column = CURSOR_NAME;
    int frames = 0;
};

// DGridState
//   struct: one document's grid between frames.
struct DGridState
{
    int         named   = 0;  // the row a press on a name began on: what a
                              // drag from it carries
    int         special = 0;  // ... or the special row's
    DHeaderDrag headings;
    DStroke     drag;
    DResize     sizing;
    DWidening   widen;
    DBandClick  band;
    DDraft      typed;
    DRest       resting;
    DSighting   seen;
    DReveal     shown;
};

/**
 * @brief Every document's grid state, by the document's id.
 *
 * @return the states, a function-local static.
 */
std::map<int, DGridState>&
states()
{
    static std::map<int, DGridState> held;

    return held;
}

/**
 * @brief The document whose grid is being drawn.
 *
 * @return its id, a function-local static.
 */
int&
drawing()
{
    static int id = 0;

    return id;
}

/**
 * @brief The document whose grid was drawn last, which the grid_spot without a
 *        document reads.
 *
 * @return its id, a function-local static.
 */
int&
drawn_last()
{
    static int id = 0;

    return id;
}

/*
the_header_drag
  From the grid state of the document being drawn.
*/
DHeaderDrag&
the_header_drag()
{
    return states()[drawing()].headings;
}

/*
the_stroke
  From the grid state of the document being drawn.
*/
DStroke&
the_stroke()
{
    return states()[drawing()].drag;
}

/*
the_resize
  From the grid state of the document being drawn.
*/
DResize&
the_resize()
{
    return states()[drawing()].sizing;
}

/*
the_widening
  From the grid state of the document being drawn.
*/
DWidening&
the_widening()
{
    return states()[drawing()].widen;
}

/*
the_band_click
  From the grid state of the document being drawn.
*/
DBandClick&
the_band_click()
{
    return states()[drawing()].band;
}

/*
the_draft
  From the grid state of the document being drawn.
*/
DDraft&
the_draft()
{
    return states()[drawing()].typed;
}

/*
the_rest
  From the grid state of the document being drawn.
*/
DRest&
the_rest()
{
    return states()[drawing()].resting;
}

/**
 * @brief Where the last frame drew the grid of the document being drawn, for
 *        grid_spot.
 *
 * @return the sighting, kept in its grid's state.
 */
DSighting&
the_sighting()
{
    return states()[drawing()].seen;
}

/**
 * @brief The row a press on a name began on, in the grid of the document being
 *        drawn: what a drag from it carries.
 *
 * @return the row's id; 0 for none.
 */
int&
the_named()
{
    return states()[drawing()].named;
}

/**
 * @brief The special row a press on a name began on, in the grid of the
 *        document being drawn.
 *
 * @return its id among the special rows, from 1; 0 for none.
 */
int&
the_special()
{
    return states()[drawing()].special;
}

/**
 * @brief A cell the keyboard moved the cursor to, in the grid of the document
 *        being drawn, to be scrolled into view once the event that moves it
 *        there has been applied.
 *
 * @return the cell, kept in its grid's state.
 */
DReveal&
the_reveal()
{
    return states()[drawing()].shown;
}

/**
 * @brief The last frame a grid had the keyboard: the window's own shortcuts
 *        leave it the keys it takes.
 *
 * @return the frame's number, a function-local static.
 */
int&
keyboard_frame()
{
    static int frame = -1;

    return frame;
}

// DNavColumn
//   struct: a column the cursor stops in, as the grid shows them left to
// right: the name column, the value column, or a column of bits - a bit's,
// a collapsed segment's or a run nothing uses - by its lowest bit, with
// its place among the layout's columns.
struct DNavColumn
{
    int id    = CURSOR_NAME;  // CURSOR_NAME, CURSOR_VALUE or a bit
    int index = -1;           // into the layout's columns; -1 for the
                              // name and value columns
};

// DNavCell
//   struct: a cell, by its place among the rows the cursor stops on and
// among the columns.
struct DNavCell
{
    int row    = 0;
    int column = 0;

    /**
     * @brief Whether two cells are the same.
     *
     * @param[in] _other  the other cell.
     * @return `true` if their rows and columns are.
     */
    bool operator==(
        const DNavCell& _other
    ) const
    {
        return ( (row == _other.row) &&
                 (column == _other.column) );
    }

    /**
     * @brief Whether two cells differ.
     *
     * @param[in] _other  the other cell.
     * @return `true` if their rows or columns do.
     */
    bool operator!=(
        const DNavCell& _other
    ) const
    {
        return !(*this == _other);
    }
};

/**
 * @brief Where Ctrl and an arrow stop along a line of cells, as Excel's do.
 *
 * @param[in] _from    the cell the cursor is on, by its place in the line.
 * @param[in] _step    1 or -1: which way.
 * @param[in] _count   how many cells the line has.
 * @param[in] _filled  a callable that says whether a cell, by its place, has
 *                     something in it.
 * @return the cell it stops on; _from where it is at the line's end already.
 *
 * From a cell with something in it whose neighbour has something too, the last
 * of that run; otherwise the next cell with something in it; and with none, the
 * line's end.
 */
template <typename FILLED>
int
edge_along(
    int    _from,
    int    _step,
    int    _count,
    FILLED _filled
)
{
    const auto inside = [_count](int _at)
    {
        return ( (_at >= 0) &&
                 (_at < _count) );
    };

    int next = _from + _step;

    if (!inside(next))
    {
        return _from;
    }

    if ( (_filled(_from)) &&
         (_filled(next)) )
    {
        while ( (inside(next + _step)) &&
                (_filled(next + _step)) )
        {
            next += _step;
        }

        return next;
    }

    for (; inside(next); next += _step)
    {
        if (_filled(next))
        {
            return next;
        }
    }

    return (_step > 0) ? (_count - 1) : 0;
}

/**
 * @brief What a usage row in a group counts.
 *
 * @param[in] _res    the resolution.
 * @param[in] _scope  the group's or range's id.
 * @param[in] _width  the sheet's width.
 * @return how many symbols allocate each bit, and how many bits are allocated.
 *
 * The bit and range symbols with a value among the group's rows, at any depth:
 * the rows after it in the resolution's depth-first order, until one no deeper
 * than it.
 */
DTally
count_within(
    const DResolution& _res,
    int                _scope,
    int                _width
)
{
    DTally out;

    out.usage.assign(static_cast<std::size_t>(std::max(_width,
                                                       0)),
                     0);

    const auto found = _res.index.find(_scope);

    if (found == _res.index.end())
    {
        return out;
    }

    const std::size_t from  = found->second;
    const int         depth = _res.rows[from].depth;
    DWide             any;

    for (std::size_t i = from + 1;
         ( (i < _res.rows.size()) &&
           (_res.rows[i].depth > depth) );
         ++i)
    {
        const DResolvedRow& each = _res.rows[i];

        if ( (each.kind != DRowKind::symbol)  ||
             (!each.has_value)                ||
             ( (each.def != DDefKind::bit) &&
               (each.def != DDefKind::range) ) )
        {
            continue;
        }

        any |= each.bits;

        for (int b = each.bits.next(0);
             ( (b >= 0) &&
               (b < _width) );
             b = each.bits.next(b + 1))
        {
            ++out.usage[static_cast<std::size_t>(b)];
        }
    }

    any.trim(_width);
    out.allocated = static_cast<int>(any.count());

    return out;
}

/**
 * @brief Whether a value has a bit set in a span: what a column shows of a row,
 *        in a sheet of any width.
 *
 * @param[in] _value  the value.
 * @param[in] _lsb    the span's lowest bit.
 * @param[in] _msb    its highest.
 * @return `true` if a bit there is set.
 */
bool
any_in(
    const DWide& _value,
    int          _lsb,
    int          _msb
)
{
    const int first = _value.next(_lsb);

    return ( (first >= 0) &&
             (first <= _msb) );
}

/**
 * @brief How many of a value's bits are set in a span.
 *
 * @param[in] _value  the value.
 * @param[in] _lsb    the span's lowest bit.
 * @param[in] _msb    its highest.
 * @return the count.
 */
int
count_in(
    const DWide& _value,
    int          _lsb,
    int          _msb
)
{
    int count = 0;

    for (int b = _value.next(_lsb);
         ( (b >= 0) &&
           (b <= _msb) );
         b = _value.next(b + 1))
    {
        ++count;
    }

    return count;
}

/**
 * @brief A bit's number as the sheet's numbering names it.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _bit    the bit, from the lowest.
 * @return the number.
 */
int
bit_label(
    const DSheet& _sheet,
    int           _bit
)
{
    return (_sheet.bits == DNumbering::lsb0) ? _bit
                                             : (_sheet.width - 1 - _bit);
}

/**
 * @brief The byte a bit is in, as the sheet's byte numbering names it.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _bit    the bit, from the lowest.
 * @return the byte's number.
 */
int
byte_label(
    const DSheet& _sheet,
    int           _bit
)
{
    return (_sheet.bytes == DByteOrder::little)
               ? (_bit / 8)
               : ((_sheet.width - 1 - _bit) / 8);
}

/**
 * @brief The colour a definition kind is drawn in, in the "kind" colour mode.
 *
 * @param[in] _kind  the kind.
 * @return the colour.
 */
DRgba
kind_colour(
    DDefKind _kind
)
{
    switch (_kind)
    {
        case DDefKind::bit:         return 0x4C8DFFFFu;
        case DDefKind::range:       return 0x2EC4B6FFu;
        case DDefKind::field_value: return 0xF2A541FFu;
        case DDefKind::literal:     return 0xB388EBFFu;
        case DDefKind::expression:  return 0xF25F5CFFu;
        case DDefKind::macro:       return 0x8D99AEFFu;
    }

    return 0x808080FFu;
}

/**
 * @brief The colour a row's set bits are drawn in.
 *
 * @param[in] _model  the document, for its colour mode.
 * @param[in] _row    the row, resolved.
 * @return the colour.
 */
DRgba
set_colour(
    const DModel&       _model,
    const DResolvedRow& _row
)
{
    const DColourSettings& colours = _model.shown.colours;
    const DRow*            source  = find_row(_model.doc,
                                              _row.id);
    if ( (source != nullptr) &&
         (source->transparent) )
    {
        return 0;
    }

    switch (colours.mode)
    {
        case DColourMode::group:
        {
            const DResolvedRow* parent = _model.res.find(_row.parent);

            return (parent != nullptr) ? parent->colour : _row.colour;
        }

        case DColourMode::kind:
            return kind_colour(_row.def);

        case DColourMode::accent:
            return colours.accent;

        case DColourMode::row:
            break;
    }

    return _row.colour;
}

/**
 * @brief The first letter of each underscore-separated part of a name: PE for
 *        PARITY_EVEN.
 *
 * @param[in] _name  the name.
 * @return the initials.
 */
std::string
initials(
    const std::string& _name
)
{
    std::string out;
    bool        start = true;

    for (char each : _name)
    {
        if (each == '_')
        {
            start = true;

            continue;
        }

        if (start)
        {
            out += each;
            start = false;
        }
    }

    return out;
}

/**
 * @brief The longest of a name's forms that fits a width.
 *
 * @param[in] _name   the name.
 * @param[in] _short  its short form; empty for none.
 * @param[in] _width  the width, in pixels.
 * @return the name, its short form, its initials, or as much of it as fits with
 *         ".." after.
 *
 * A wide sheet's values run to thousands of digits, so the cut is found by
 * halving: a longer start is never the narrower.
 */
std::string
fit(
    const std::string& _name,
    const std::string& _short,
    float              _width
)
{
    if (ImGui::CalcTextSize(_name.c_str()).x <= _width)
    {
        return _name;
    }

    if ( (!_short.empty()) &&
         (ImGui::CalcTextSize(_short.c_str()).x <= _width) )
    {
        return _short;
    }

    const std::string first = initials(_name);

    if ( (first.size() > 1)                                &&
         (first.size() < _name.size())                     &&
         (ImGui::CalcTextSize(first.c_str()).x <= _width)  &&
         (_width < ImGui::CalcTextSize("MMMMMM").x) )
    {
        return first;
    }

    // cut
    //   the name's first _length characters, and "..".
    auto cut = [&_name](std::size_t _length)
    {
        return _name.substr(0,
                            _length) + "..";
    };

    if (ImGui::CalcTextSize("..").x > _width)
    {
        return std::string();
    }

    // the longest start that fits lies in [fits, too_long)
    std::size_t fits     = 0;
    std::size_t too_long = _name.size();

    while (too_long - fits > 1)
    {
        const std::size_t middle = fits + (too_long - fits) / 2;

        if (ImGui::CalcTextSize(cut(middle).c_str()).x <= _width)
        {
            fits = middle;
        }
        else
        {
            too_long = middle;
        }
    }

    return cut(fits);
}

/**
 * @brief As much of a value's end as fits a width, with ".." before it: a value
 *        lined up at the right keeps its low digits, where values differ most.
 *
 * @param[in] _value  the value, as written.
 * @param[in] _width  the width, in pixels.
 * @return the value, or its end.
 */
std::string
fit_tail(
    const std::string& _value,
    float              _width
)
{
    if (ImGui::CalcTextSize(_value.c_str()).x <= _width)
    {
        return _value;
    }

    if (ImGui::CalcTextSize("..").x > _width)
    {
        return std::string();
    }

    // cut
    //   the value's last _length characters, after "..".
    auto cut = [&_value](std::size_t _length)
    {
        return ".." + _value.substr(_value.size() - _length);
    };

    // the longest end that fits lies in [fits, too_long)
    std::size_t fits     = 0;
    std::size_t too_long = _value.size();

    while (too_long - fits > 1)
    {
        const std::size_t middle = fits + (too_long - fits) / 2;

        if (ImGui::CalcTextSize(cut(middle).c_str()).x <= _width)
        {
            fits = middle;
        }
        else
        {
            too_long = middle;
        }
    }

    return cut(fits);
}

/**
 * @brief A value as the value column writes it: in its row's radix, with the
 *        radix's C prefix.
 *
 * @param[in] _value  the value.
 * @param[in] _radix  the row's radix.
 * @param[in] _width  the sheet's width, which sets the digits written.
 * @return the text.
 */
std::string
shown_value(
    DU64   _value,
    DRadix _radix,
    int    _width
)
{
    switch (_radix)
    {
        case DRadix::dec:
            return format_dec(_value);

        case DRadix::oct:
            return (_value == 0) ? "0"
                                 : "0" + group_digits(format_oct(_value),
                                                      3);

        case DRadix::bin:
            return "0b" + format_bin(_value,
                                     _width,
                                     8,
                                     ' ');

        default:
            break;
    }

    return "0x" + group_digits(format_hex(_value,
                                          (_width + 3) / 4,
                                          true),
                               2);
}

/**
 * @brief A value as the value column writes it, in a sheet of any width.
 *
 * @param[in] _value  the value.
 * @param[in] _radix  the row's radix.
 * @param[in] _width  the sheet's width.
 * @return as shown_value writes it where an integer holds the width; else as
 *         its runs - a wide sheet's hex is mostly zeros, and says less than
 *         where its bits are.
 */
std::string
shown_wide(
    const DWide& _value,
    DRadix       _radix,
    int          _width
)
{
    if (!is_wide(_width))
    {
        return shown_value(_value.low(),
                           _radix,
                           _width);
    }

    return runs_text(_value,
                     2);
}

/**
 * @brief Whether a sheet writes values in a form: decimal and binary only
 *        within an integer's width - a wider sheet writes them in hex.
 *
 * @param[in] _form   the form.
 * @param[in] _width  the sheet's width.
 * @return `true` if it does.
 */
bool
form_fits(
    DValueForm _form,
    int        _width
)
{
    return ( (!is_wide(_width))              ||
             ( (_form != DValueForm::dec) &&
               (_form != DValueForm::bin) ) );
}

/**
 * @brief The form a press on the value button takes after another: the next
 *        one, round again after the last, past any the sheet does not write.
 *
 * @param[in] _form   the form now.
 * @param[in] _width  the sheet's width.
 * @return the next form.
 */
DValueForm
next_form(
    DValueForm _form,
    int        _width
)
{
    int at = static_cast<int>(_form);

    for (int i = 0; i < VALUE_FORM_COUNT; ++i)
    {
        at = (at + 1) % VALUE_FORM_COUNT;

        if (form_fits(static_cast<DValueForm>(at),
                      _width))
        {
            return static_cast<DValueForm>(at);
        }
    }

    return DValueForm::written;
}

/**
 * @brief A stretch of a line, as distances along it, narrowed to where one of
 *        its coordinates is within a span.
 *
 * @param[in]     _start  the coordinate where the line begins.
 * @param[in]     _step   how far it moves along the line's unit.
 * @param[in]     _min    the span's low end.
 * @param[in]     _max    its high end.
 * @param[in,out] _first  the stretch's first distance.
 * @param[in,out] _last   its last.
 * @return `false` when nothing of the line is left; a line that does not move
 *         in the coordinate is in or out whole.
 */
bool
narrow_stretch(
    float  _start,
    float  _step,
    float  _min,
    float  _max,
    float& _first,
    float& _last
)
{
    // in or out whole
    if (std::fabs(_step) < 1e-6f)
    {
        return ( (_start >= _min) &&
                 (_start <= _max) );
    }

    const float enter = (_min - _start) / _step;
    const float leave = (_max - _start) / _step;

    _first = std::max(_first,
                      std::min(enter,
                               leave));
    _last  = std::min(_last,
                      std::max(enter,
                               leave));

    return (_first < _last);
}

/**
 * @brief Draws one grid line, solid, dashed or dotted, cut to the stretch of it
 *        the clip rectangle shows.
 *
 * @param[in,out] _list  the draw list.
 * @param[in]     _a     where it begins.
 * @param[in]     _b     where it ends.
 * @param[in]     _spec  its style, thickness and colour.
 *
 * A line across a sheet of thousands of bits runs a million pixels past the
 * window, and a GPU given such a line may draw stray pixels where it should
 * draw none.
 */
void
draw_line(
    ImDrawList*      _list,
    ImVec2           _a,
    ImVec2           _b,
    const DLineSpec& _spec
)
{
    const ImU32 colour = to_u32(_spec.colour);
    const float dx     = _b.x - _a.x;
    const float dy     = _b.y - _a.y;
    const float length = std::sqrt(dx * dx + dy * dy);

    if (length <= 0.0f)
    {
        return;
    }

    const float ux = dx / length;
    const float uy = dy / length;

    // the stretch of the line the clip rectangle shows, as distances along
    // it: a line down a sheet of a thousand rows is thousands of dashes, of
    // which a window shows a few dozen
    const float margin = _spec.thickness + 1.0f;
    const ImVec2 low(_list->GetClipRectMin().x - margin,
                     _list->GetClipRectMin().y - margin);
    const ImVec2 high(_list->GetClipRectMax().x + margin,
                      _list->GetClipRectMax().y + margin);
    float first = 0.0f;
    float last  = length;

    if ( (!narrow_stretch(_a.x,
                          ux,
                          low.x,
                          high.x,
                          first,
                          last)) ||
         (!narrow_stretch(_a.y,
                          uy,
                          low.y,
                          high.y,
                          first,
                          last)) )
    {
        return;
    }

    if (_spec.style == DLineStyle::solid)
    {
        _list->AddLine(ImVec2(_a.x + ux * first,
                              _a.y + uy * first),
                       ImVec2(_a.x + ux * last,
                              _a.y + uy * last),
                       colour,
                       _spec.thickness);

        return;
    }

    const float on     = (_spec.style == DLineStyle::dashed)
                             ? 5.0f
                             : std::max(1.0f,
                                        _spec.thickness);
    const float gap    = (_spec.style == DLineStyle::dashed) ? 4.0f : 3.0f;
    const float period = on + gap;

    // a dash or dot at a time along the line, from the first one shown;
    // the dashes keep their places, counted from the line's start, so they
    // do not crawl as it scrolls
    for (float t = std::floor(first / period) * period;
         t < last;
         t += period)
    {
        const float end = std::min(length,
                                   t + on);

        _list->AddLine(ImVec2(_a.x + ux * t,
                              _a.y + uy * t),
                       ImVec2(_a.x + ux * end,
                              _a.y + uy * end),
                       colour,
                       _spec.thickness);
    }

    return;
}

// DBandIndex
//   struct: the bands made so far, by the sheet's segment and by automatic
// block, so that each of thousands of bits finds its band at once.
struct DBandIndex
{
    std::vector<int> user;   // the band of each of the sheet's segments
    std::vector<int> block;  // the band of each automatic block
};

/**
 * @brief The band a bit lies in: the first of the sheet's segments that holds
 *        it, else the automatic one.
 *
 * @param[in]     _sheet  the sheet.
 * @param[in,out] _bands  the bands found so far, which a new automatic band
 *                        joins.
 * @param[in,out] _index  the bands' index, by segment and by automatic group.
 * @param[in]     _bit    the bit.
 * @return the band's place among _bands, or -1 for none.
 */
int
band_for(
    const DSheet&       _sheet,
    std::vector<DBand>& _bands,
    DBandIndex&         _index,
    int                 _bit
)
{
    for (std::size_t i = 0; i < _sheet.segments.size(); ++i)
    {
        const DColumnSegment& each = _sheet.segments[i];
        const int             low  = std::min(each.lsb,
                                              each.msb);
        const int             high = std::max(each.lsb,
                                              each.msb);

        if ( (_bit < low) ||
             (_bit > high) )
        {
            continue;
        }

        if (_index.user.size() < _sheet.segments.size())
        {
            _index.user.assign(_sheet.segments.size(),
                               -1);
        }

        if (_index.user[i] >= 0)
        {
            return _index.user[i];
        }

        DBand made;
        made.lsb       = std::max(0,
                                  low);
        made.msb       = std::min(_sheet.width - 1,
                                  high);
        made.user      = static_cast<int>(i);
        made.collapsed = each.collapsed;
        made.name      = each.name;
        made.colour    = each.colour;
        _bands.push_back(made);
        _index.user[i] = static_cast<int>(_bands.size()) - 1;

        return _index.user[i];
    }

    const int every = _sheet.grid.auto_segments;

    if (every <= 0)
    {
        return -1;
    }

    const int         low   = (_bit / every) * every;
    const int         high  = std::min(_sheet.width - 1,
                                       low + every - 1);
    const std::size_t block = static_cast<std::size_t>(_bit / every);

    if (_index.block.size() <= block)
    {
        _index.block.resize(block + 1,
                            -1);
    }

    if (_index.block[block] >= 0)
    {
        return _index.block[block];
    }

    _index.block[block] = static_cast<int>(_bands.size());

    DBand made;
    made.lsb  = low;
    made.msb  = high;
    made.name = (every == 8)
                    ? "byte " + format_dec(static_cast<DU64>(
                                    byte_label(_sheet,
                                               low)))
                    : format_dec(static_cast<DU64>(bit_label(_sheet,
                                                             high))) +
                          ":" +
                          format_dec(static_cast<DU64>(bit_label(_sheet,
                                                                 low)));
    _bands.push_back(made);

    return static_cast<int>(_bands.size()) - 1;
}

/**
 * @brief The group or range a name typed into the grid's "Add child..." field
 *        goes into.
 *
 * @param[in] _model  the document.
 * @return the row selected first, when it holds rows and is open; else the
 *         group or range it is in - not the sheet's root, whose rows the add
 *         row adds to; 0 when nothing is selected.
 */
int
adding_into(
    const DModel& _model
)
{
    if (_model.ui.selection.empty())
    {
        return 0;
    }

    const int           first  = _model.ui.selection.front();
    const DRow*         chosen = find_row(_model.doc,
                                          first);
    const DResolvedRow* shown  = _model.res.find(first);

    if ( (chosen == nullptr) ||
         (shown == nullptr) )
    {
        return 0;
    }

    if (can_contain(*chosen))
    {
        return chosen->collapsed ? 0 : chosen->id;
    }

    return (shown->parent == _model.doc.root.id) ? 0 : shown->parent;
}

// DSpecialPlaces
//   struct: the special rows shown, of the kinds shown, in their order: those
// pinned at the top and at the bottom, and those among the rows by where they
// go - before a row, or at the end of a group's or range's rows, or of the
// sheet's, 0.
struct DSpecialPlaces
{
    std::vector<const DSpecialRow*>        top;
    std::vector<const DSpecialRow*>        bottom;
    std::multimap<int, const DSpecialRow*> before_row;
    std::multimap<int, const DSpecialRow*> ending;
};

// DListing
//   struct: a row whose rows are being listed: its id and depth, and whether
// it is an open group or range, whose special rows at the end follow them.
struct DListing
{
    int  id    = 0;
    int  depth = 0;
    bool open  = false;
};

/**
 * @brief The special rows shown, sorted by where they go.
 *
 * @param[in] _model  the document.
 * @param[in] _rows   its rows, by id.
 * @return the special rows' places.
 */
DSpecialPlaces
place_specials(
    const DModel&    _model,
    const DRowIndex& _rows
)
{
    const DGridSettings& grid = _model.doc.grid;
    DSpecialPlaces       out;

    for (const DSpecialRow& each : grid.specials)
    {
        const bool on = (each.kind == DSpecialKind::probe) ? grid.show_probe
                                                           : grid.show_usage;

        // of a kind not shown
        if (!on)
        {
            continue;
        }

        if (each.place == DSpecialPlace::top)
        {
            out.top.push_back(&each);
        }
        else if (each.place == DSpecialPlace::bottom)
        {
            out.bottom.push_back(&each);
        }
        else if ( (each.before != 0) &&
                  (_model.res.find(each.before) != nullptr) )
        {
            out.before_row.emplace(each.before,
                                   &each);
        }
        else
        {
            const DRow* const container = (each.parent != 0)
                                              ? _rows.find(each.parent)
                                              : nullptr;

            out.ending.emplace(( (container != nullptr) &&
                                 (can_contain(*container)) ) ? each.parent
                                                             : 0,
                               &each);
        }
    }

    return out;
}

/**
 * @brief A special row's grid row, added: indented to the rows it is among,
 *        and a usage row counting its scope's.
 *
 * @param[in,out] _out    the layout.
 * @param[in]     _model  the document.
 * @param[in]     _each   the special row.
 * @param[in]     _depth  its depth.
 * @param[in]     _scope  the group or range whose rows it counts; 0, the
 *                        sheet's.
 */
void
add_special(
    DLayout&           _out,
    const DModel&      _model,
    const DSpecialRow* _each,
    int                _depth,
    int                _scope
)
{
    DGridRow made;

    made.kind    = (_each->kind == DSpecialKind::probe) ? DShown::probe
                                                        : DShown::usage;
    made.special = _each;
    made.depth   = _depth;
    made.scope   = _scope;
    _out.rows.push_back(made);

    // a usage row's count of its scope, worked out once
    if ( (_scope != 0)                         &&
         (_each->kind == DSpecialKind::usage)  &&
         (_out.subtotals.find(_scope) == _out.subtotals.end()) )
    {
        _out.subtotals[_scope] = count_within(_model.res,
                                              _scope,
                                              _model.doc.width);
    }

    return;
}

/**
 * @brief The special rows pinned at the top, or the bottom, added in their
 *        order.
 *
 * @param[in,out] _out     the layout.
 * @param[in]     _model   the document.
 * @param[in]     _pinned  the rows.
 */
void
add_pinned(
    DLayout&                               _out,
    const DModel&                          _model,
    const std::vector<const DSpecialRow*>& _pinned
)
{
    for (const DSpecialRow* each : _pinned)
    {
        add_special(_out,
                    _model,
                    each,
                    0,
                    0);
    }

    return;
}

/**
 * @brief The special rows that go at one place among the rows, added in their
 *        order.
 *
 * @param[in,out] _out    the layout.
 * @param[in]     _model  the document.
 * @param[in]     _by     the special rows, by where they go.
 * @param[in]     _where  where: the row they come before, or the group or
 *                        range they end; 0, the sheet's rows' end.
 * @param[in]     _depth  their depth.
 * @param[in]     _scope  the group or range whose rows they count.
 */
void
add_among(
    DLayout&                                      _out,
    const DModel&                                 _model,
    const std::multimap<int, const DSpecialRow*>& _by,
    int                                           _where,
    int                                           _depth,
    int                                           _scope
)
{
    const auto range = _by.equal_range(_where);

    for (auto it = range.first; it != range.second; ++it)
    {
        add_special(_out,
                    _model,
                    it->second,
                    _depth,
                    _scope);
    }

    return;
}

/**
 * @brief The bits a row shown uses: its value's, and a value's whole field.
 *
 * @param[in]     _each  the row.
 * @param[in,out] _used  given them.
 */
void
use_bits(
    const DResolvedRow& _each,
    DWide&              _used
)
{
    if (_each.has_value)
    {
        _used |= _each.bits;
    }

    // a value's whole field
    if (_each.span_width > 0)
    {
        _used |= DWide::run(_each.span_lsb,
                            _each.span_width);
    }

    return;
}

/**
 * @brief The rows being listed, ended down to a depth: a group's or a
 *        range's rows end at the next row no deeper than it, and the special
 *        rows at their end - in an open one - follow them.
 *
 * @param[in,out] _listed  the rows being listed, innermost last.
 * @param[in]     _places  the special rows' places.
 * @param[in,out] _out     the layout.
 * @param[in]     _model   the document.
 * @param[in]     _depth   the depth: each listed as deep, or deeper, ends.
 */
void
close_to(
    std::vector<DListing>& _listed,
    const DSpecialPlaces&  _places,
    DLayout&               _out,
    const DModel&          _model,
    int                    _depth
)
{
    while ( (!_listed.empty()) &&
            (_listed.back().depth >= _depth) )
    {
        const DListing closing = _listed.back();

        _listed.pop_back();

        // a closed one's rows are not shown
        if (!closing.open)
        {
            continue;
        }

        add_among(_out,
                  _model,
                  _places.ending,
                  closing.id,
                  closing.depth + 1,
                  closing.id);
    }

    return;
}

/**
 * @brief The group or range a name typed into the grid goes into, and the
 *        row its field follows: the last of its rows in view, or itself.
 *
 * @param[in]  _all      the rows in the order they are shown.
 * @param[in]  _holder   the group's or range's id; 0 for none.
 * @param[out] _holding  receives it, where it is in view; else `nullptr`.
 * @param[out] _after    receives the row the field follows; else 0.
 */
void
adding_place(
    const std::vector<const DResolvedRow*>& _all,
    int                                     _holder,
    const DResolvedRow*&                    _holding,
    int&                                    _after
)
{
    _holding = nullptr;
    _after   = 0;

    if (_holder == 0)
    {
        return;
    }

    for (std::size_t i = 0; i < _all.size(); ++i)
    {
        if (_all[i]->id != _holder)
        {
            continue;
        }

        // in view: the last of its rows in view
        if (_all[i]->visible)
        {
            _holding = _all[i];
            _after   = _all[i]->id;

            for (std::size_t j = i + 1;
                 ( (j < _all.size()) &&
                   (_all[j]->depth > _all[i]->depth) );
                 ++j)
            {
                if (_all[j]->visible)
                {
                    _after = _all[j]->id;
                }
            }
        }

        break;
    }

    return;
}

/**
 * @brief The rows, in the order they are shown: those pinned at the top; the
 *        rows of the tree in view, each preceded by the special rows that go
 *        before it, a group's or range's ending with the special rows at its
 *        end, and the "Add child..." row after the rows a name typed into the
 *        grid goes among; then the add row, and those pinned at the bottom.
 *
 * @param[in]     _model  the document.
 * @param[in,out] _out    the layout, given its rows.
 * @return the bits the rows shown use - worked out only when unused runs are
 *         abbreviated, which is all it is for: the probe's, where it is
 *         shown, each value's, and each value's whole field.
 */
DWide
list_rows(
    const DModel& _model,
    DLayout&      _out
)
{
    const DSheet&                          doc     = _model.doc;
    const DGridSettings&                   grid    = doc.grid;
    const DRowIndex                        rows(doc);
    const std::vector<const DResolvedRow*> all     = shown_rows(_model);
    const DSpecialPlaces                   places  = place_specials(_model,
                                                                    rows);
    DWide                                  used    = grid.show_probe
                                                         ? doc.probe
                                                         : DWide();
    std::vector<DListing>                  listed;
    const DResolvedRow*                    holding = nullptr;
    int                                    after   = 0;

    adding_place(all,
                 adding_into(_model),
                 holding,
                 after);

    add_pinned(_out,
               _model,
               places.top);
    _out.pinned_top = _out.rows.size();

    for (const DResolvedRow* shown_row : all)
    {
        const DResolvedRow& each = *shown_row;

        if (!each.visible)
        {
            continue;
        }

        close_to(listed,
                 places,
                 _out,
                 _model,
                 each.depth);

        // the special rows that come before it, among its siblings
        add_among(_out,
                  _model,
                  places.before_row,
                  each.id,
                  each.depth,
                  each.parent);

        const DRow* source = rows.find(each.id);

        _out.rows.push_back(DGridRow{ DShown::sheet,
                                      &each,
                                      source });
        listed.push_back(DListing{ each.id,
                                   each.depth,
                                   ( (source != nullptr)     &&
                                     (can_contain(*source))  &&
                                     (!source->collapsed) ) });

        // the "Add child..." row
        if ( (holding != nullptr) &&
             (each.id == after) )
        {
            _out.rows.push_back(DGridRow{ DShown::child,
                                          holding,
                                          rows.find(holding->id) });
        }

        // the bits it uses, where unused runs are abbreviated
        if (grid.abbreviate_unused)
        {
            use_bits(each,
                     used);
        }
    }

    // the groups still open end, and the sheet's own rows
    close_to(listed,
             places,
             _out,
             _model,
             -1);

    add_among(_out,
              _model,
              places.ending,
              0,
              0,
              0);
    _out.tree_end = _out.rows.size();
    _out.rows.push_back(DGridRow{ DShown::add, nullptr, nullptr });
    add_pinned(_out,
               _model,
               places.bottom);

    _out.pinned_bottom = _out.rows.size() - _out.tree_end - 1;

    return used;
}

/**
 * @brief The sheet's columns, in display order, a bit each, but a collapsed
 *        band's: one column, met at its first bit.
 *
 * @param[in]     _doc    the sheet.
 * @param[in,out] _bands  its bands, each found as its bits are.
 * @return the columns.
 */
std::vector<DColumn>
raw_columns(
    const DSheet&       _doc,
    std::vector<DBand>& _bands
)
{
    std::vector<DColumn> raw;
    std::vector<int>    owner(static_cast<std::size_t>(_doc.width),
                              -1);
    DBandIndex index;

    for (int i = 0; i < _doc.width; ++i)
    {
        const int bit = _doc.msb_left ? (_doc.width - 1 - i) : i;

        owner[static_cast<std::size_t>(bit)] = band_for(_doc,
                                                        _bands,
                                                        index,
                                                        bit);
    }

    for (int i = 0; i < _doc.width; ++i)
    {
        const int bit   = _doc.msb_left ? (_doc.width - 1 - i) : i;
        const int which = owner[static_cast<std::size_t>(bit)];
        DColumn   made;

        made.lsb     = bit;
        made.msb     = bit;
        made.segment = which;

        // a collapsed band's bits: one column
        if ( (which >= 0) &&
             (_bands[static_cast<std::size_t>(which)].collapsed) )
        {
            if ( (!raw.empty()) &&
                 (raw.back().segment == which) )
            {
                raw.back().lsb = std::min(raw.back().lsb,
                                          bit);
                raw.back().msb = std::max(raw.back().msb,
                                          bit);

                continue;
            }

            made.collapsed = true;
        }

        raw.push_back(made);
    }

    return raw;
}

/**
 * @brief The columns, with each run nothing uses, outside the sheet's own
 *        segments and as long as the sheet says, made one column.
 *
 * @param[in] _raw    the columns, a bit each but a collapsed band's.
 * @param[in] _used   the bits the rows shown use.
 * @param[in] _grid   the grid's settings.
 * @param[in] _bands  the bands.
 * @return the columns.
 */
std::vector<DColumn>
abbreviated(
    const std::vector<DColumn>& _raw,
    const DWide&                _used,
    const DGridSettings&        _grid,
    const std::vector<DBand>&   _bands
)
{
    std::vector<DColumn> columns;

    for (std::size_t i = 0; i < _raw.size(); )
    {
        const DColumn& first = _raw[i];
        const bool     open  =
            ( (_grid.abbreviate_unused)  &&
              (!first.collapsed)         &&
              ( (first.segment < 0) ||
                (_bands[static_cast<std::size_t>(first.segment)].user <
                 0) )                    &&
              (!_used.test(first.lsb)) );

        // a column in use, or one that may not be abbreviated
        if (!open)
        {
            columns.push_back(first);
            ++i;

            continue;
        }

        std::size_t end = i;

        while ( (end < _raw.size())                   &&
                (!_raw[end].collapsed)                &&
                (_raw[end].segment == first.segment)  &&
                (!_used.test(_raw[end].lsb)) )
        {
            ++end;
        }

        // a run long enough: one column
        if (static_cast<int>(end - i) >= _grid.unused_run)
        {
            DColumn made = first;

            made.unused = true;

            for (std::size_t k = i; k < end; ++k)
            {
                made.lsb = std::min(made.lsb,
                                    _raw[k].lsb);
                made.msb = std::max(made.msb,
                                    _raw[k].msb);
            }

            columns.push_back(made);
        }
        else
        {
            columns.insert(columns.end(),
                           _raw.begin() + static_cast<std::ptrdiff_t>(i),
                           _raw.begin() + static_cast<std::ptrdiff_t>(end));
        }

        i = end;
    }

    return columns;
}

/**
 * @brief The columns' widths: a bit is a cell; a run is wide enough for the
 *        ruler's "31:28" and for its digest.
 *
 * @param[in,out] _columns  the columns.
 * @param[in]     _grid     the grid's settings.
 * @param[in]     _scale    the interface's scale.
 */
void
column_widths(
    std::vector<DColumn>& _columns,
    const DGridSettings&  _grid,
    float                 _scale
)
{
    for (DColumn& each : _columns)
    {
        // a bit
        if ( (!each.collapsed) &&
             (!each.unused) )
        {
            each.w = _grid.cell_width * _scale;

            continue;
        }

        const int digits = (each.msb - each.lsb + 4) / 4;
        const std::string widest(static_cast<std::size_t>(digits),
                                 'F');
        const std::string span  =
            format_dec(static_cast<DU64>(each.msb)) + ":" +
            format_dec(static_cast<DU64>(each.lsb));
        const float       ruler =
            ImGui::CalcTextSize(span.c_str()).x * 0.82f + 10.0f;

        each.w = std::max({ _grid.cell_width * _scale * 1.6f,
                            ImGui::CalcTextSize(widest.c_str()).x + 10.0f,
                            ruler });
    }

    return;
}

/**
 * @brief The room to spare shared: the cells take it in proportion, to whole
 *        pixels, the last ending at the grid's edge - square cells, until
 *        they are as wide as one may be; or the name column takes it all.
 *        Then each column's place.
 *
 * @param[in,out] _out     the layout, its columns' widths natural.
 * @param[in]     _grid    the grid's settings.
 * @param[in]     _room    the width there is.
 * @param[in]     _square  whether the cells are square.
 * @param[in]     _scale   the interface's scale.
 */
void
share_room(
    DLayout&             _out,
    const DGridSettings& _grid,
    float                _room,
    bool                 _square,
    float                _scale
)
{
    std::vector<DColumn>& columns = _out.columns;
    const float           plain   = _grid.cell_width * _scale;
    float                 natural = 0.0f;
    float                 x       = 0.0f;

    for (const DColumn& each : columns)
    {
        natural += each.w;
    }

    const float spare = std::floor(_room - _out.name_w - _out.value_w) -
                        natural;

    _out.cell_w = plain;

    // the cells take it
    if ( (spare >= 1.0f)   &&
         (natural > 0.0f)  &&
         (_grid.fill == DGridFill::cells) )
    {
        const float most   = std::max(plain,
                                      SQUARE_MOST * _scale);
        const float widest = std::max(natural,
                                      std::floor(natural * most / plain));
        const float target = _square ? std::min(natural + spare,
                                                widest)
                                     : natural + spare;
        float       sum    = 0.0f;
        float       left   = 0.0f;

        for (std::size_t i = 0; i < columns.size(); ++i)
        {
            sum += columns[i].w;

            const float right = (i + 1 == columns.size())
                                    ? target
                                    : std::floor(sum * target / natural);

            columns[i].w = right - left;
            left         = right;
        }

        _out.cell_w = std::floor(_out.cell_w * target / natural);
    }
    // the name column takes it
    else if ( (spare >= 1.0f)   &&
              (natural > 0.0f)  &&
              (_grid.fill == DGridFill::names) )
    {
        _out.name_w += spare;
    }

    for (DColumn& each : columns)
    {
        each.x = x;
        x      += each.w;
    }

    _out.cells_w = x;

    return;
}

/**
 * @brief The frame's columns and rows, filling the room as the sheet says.
 *
 * @param[in] _model  the document.
 * @param[in] _room   the width there is, in pixels.
 * @return the layout.
 */
DLayout
lay_out(
    const DModel& _model,
    float         _room
)
{
    const DSheet&        doc    = _model.doc;
    const DGridSettings& grid   = doc.grid;
    DLayout              out;
    const float          line   = ImGui::GetTextLineHeight();
    const float          scale  = ui_scale();
    const float          lowest = line + 4.0f;   // a line, and room
    const bool           square = ( (grid.square_cells) &&
                                    (grid.show_bits) );

    // a bit's cell before the room to spare is shared: as wide as the sheet
    // says, whatever the rows - proportional rows stop at the shortest a
    // line of digits fits in, and no narrower cell makes them shorter
    const float ratio = std::clamp(grid.cell_ratio,
                                   0.4f,
                                   1.5f);

    out.row_h        = std::max(grid.cell_height * scale,
                                lowest);
    out.name_w       = grid.show_names ? grid.name_width * scale : 0.0f;
    out.value_w      = grid.show_values ? grid.value_width * scale : 0.0f;
    out.values_first = ( (grid.values_first)  &&
                         (grid.show_values)   &&
                         (grid.show_names) );
    out.room         = _room;

    // the rows: the symbol tree, then an add row, then the optional
    // utilities, kept at the grid's bottom rather than above the symbols;
    // then the columns, in display order, runs nothing uses abbreviated
    const DWide used = list_rows(_model,
                                 out);

    out.columns = abbreviated(raw_columns(doc,
                                          out.bands),
                              used,
                              grid,
                              out.bands);

    if (!grid.show_bits)
    {
        out.columns.clear();
    }

    column_widths(out.columns,
                  grid,
                  scale);
    share_room(out,
               grid,
               _room,
               square,
               scale);

    // proportional cells: every row as tall as a bit's cell is wide, times
    // the sheet's share - 1 for square - the cell height aside
    if ( (square) &&
         (!out.columns.empty()) )
    {
        out.row_h = std::max(std::floor(out.cell_w * ratio),
                             lowest);
    }

    // no bits: the pinned columns fill the room
    if ( (!grid.show_bits) &&
         (_room > out.name_w + out.value_w) )
    {
        if (out.name_w > 0.0f)
        {
            out.name_w = _room - out.value_w;
        }
        else if (out.value_w > 0.0f)
        {
            out.value_w = _room;
        }
    }

    // the heading: the band strip - kept with no bands while the name
    // column is shown, for the buttons over it - the ruler, and the
    // columns' labels on their own line, below the buttons, ruler or none
    const bool has_buttons = (out.name_w > 0.0f);

    out.band_h   = ( (out.bands.empty()) &&
                     (!has_buttons) ) ? 0.0f
                                      : (line + 6.0f);
    out.ruler_h  = grid.show_indices ? (line + 4.0f) : 0.0f;
    out.header_h = std::max(out.band_h + out.ruler_h,
                            has_buttons ? (out.band_h + line + 4.0f)
                                        : (line + 6.0f));

    return out;
}

/**
 * @brief The column under a point across the cells.
 *
 * @param[in] _layout  the frame's layout.
 * @param[in] _x       the point, from the cells' left edge.
 * @return the column's place, or -1.
 */
int
column_at(
    const DLayout& _layout,
    float          _x
)
{
    // the columns lie left to right: the first whose right edge is past _x
    const auto found = std::upper_bound(_layout.columns.begin(),
                                        _layout.columns.end(),
                                        _x,
                                        [](float _at, const DColumn& _each)
                                        {
                                            return (_at < _each.x + _each.w);
                                        });

    if (found != _layout.columns.end())
    {
        const DColumn& each = *found;

        if ( (_x >= each.x) &&
             (_x < each.x + each.w) )
        {
            return static_cast<int>(found - _layout.columns.begin());
        }
    }

    return -1;
}

/**
 * @brief What a collapsed column shows of a value.
 *
 * @param[in] _model   the document.
 * @param[in] _column  the column.
 * @param[in] _value   the value.
 * @return the text.
 */
std::string
cell_text(
    const DModel&  _model,
    const DColumn& _column,
    const DWide&   _value
)
{
    if (_column.unused)
    {
        return "..";
    }

    const int span = _column.msb - _column.lsb + 1;

    switch (_model.doc.grid.collapsed)
    {
        case DCollapsedStyle::hex:
            return format_hex(_value.slice(_column.lsb,
                                           span),
                              (span + 3) / 4,
                              true);

        case DCollapsedStyle::dots:
            return any_in(_value,
                          _column.lsb,
                          _column.msb) ? "*" : "";

        case DCollapsedStyle::count:
        {
            const int set = count_in(_value,
                                     _column.lsb,
                                     _column.msb);

            return (set > 0) ? format_dec(static_cast<DU64>(set))
                             : "";
        }

        case DCollapsedStyle::blank:
            break;
    }

    return std::string();
}

/**
 * @brief A row's value after the previewed operation.
 *
 * @param[in]  _model  the document, its preview worked out.
 * @param[in]  _id     the row's id.
 * @param[out] _after  the value, where the row is a target.
 * @return `true` if the row is one of the operation's targets.
 */
bool
preview_after(
    const DModel& _model,
    int           _id,
    DWide&        _after
)
{
    // the preview shows while the operations window is in view
    if ( (!_model.ui.op_preview)  ||
         (!_model.preview_valid)  ||
         (!_model.ui.preview_shown) )
    {
        return false;
    }

    for (const DOpRow& each : _model.preview.rows)
    {
        if (each.id == _id)
        {
            _after = each.after;

            return true;
        }
    }

    return false;
}

// DCellLook
//   struct: what a row's cells are drawn from, worked out once a row: its
// value and the field it is tinted in, the bits it shares and its result
// previewed, its colour and fills, what its cells show, its ground, and the
// ink last worked out for a ground.
struct DCellLook
{
    DWide                            value;
    int                              tint_low   = 0;
    int                              tint_high  = -1;
    const DWide*                     overlap    = nullptr;
    DRgba                            colour     = 0;
    bool                             has        = false;
    bool                             union_of   = false;
    DWide                            after;
    bool                             ghost      = false;
    std::vector<const DDisplayRule*> ruled;
    DCellShows                       plain;
    ImU32                            fill       = 0;
    ImU32                            plain_set  = 0;
    bool                             a_range    = false;
    bool                             blank      = false;
    bool                             labelled   = false;
    bool                             plain_chip = false;
    ImU32                            under      = 0;
    ImU32                            ground     = 0;
    ImU32                            boxed      = 0;
    ImU32                            inked_on   = 0;
    ImU32                            inked      = 0;
    bool                             inked_any  = false;
};

// DSpecialDrop
//   struct: where a special row dropped goes - pinned at the top or bottom,
// or among the rows, in a group, before a row, ahead of another special row
// in their order - and where it is lit: a line, or a box at that height.
struct DSpecialDrop
{
    DSpecialPlace place  = DSpecialPlace::bottom;
    int           parent = 0;
    int           before = 0;
    int           ahead  = 0;
    float         line   = -1.0f;
    bool          box    = false;
};

// DPainter
//   class: the drawing of one frame, with what every part of it needs.
class DPainter
{
public:
    /**
     * @brief A frame's drawing of the grid.
     *
     * @param[in,out] _model   the document.
     * @param[in,out] _frame   the frame, to post events to.
     * @param[in]     _layout  the frame's layout, which must outlive the
     *                         painter.
     */
    DPainter(
        DModel&        _model,
        imgui_frame&   _frame,
        const DLayout& _layout
    )
        : m_model(_model),
          m_frame(_frame),
          m_layout(_layout),
          m_doc(_model.doc),
          m_grid(_model.shown.grid),
          m_colours(_model.shown.colours),
          m_list(ImGui::GetWindowDrawList())
    {}

    /**
     * @brief Draws the grid and takes its input, for one frame.
     */
    void run();

private:
    /**
     * @brief Where the name column begins, on the screen.
     *
     * @return its left edge.
     */
    float m_name_x() const
    {
        return m_view_min.x + (m_layout.values_first ? m_layout.value_w : 0.0f);
    }

    /**
     * @brief Where the value column begins, on the screen.
     *
     * @return its left edge.
     */
    float m_value_x() const
    {
        return m_view_min.x + (m_layout.values_first ? 0.0f : m_layout.name_w);
    }

    /**
     * @brief Scrolls a cell the keyboard moved the cursor to into view, once
     *        the cursor is there.
     */
    void m_follow_reveal();

    /**
     * @brief Finds the columns in view, and the first plain column.
     */
    void m_columns_in_view();

    /**
     * @brief Finds what the mouse is over, for what lights before it is
     *        drawn.
     */
    void m_find_hot();

    /**
     * @brief Draws the rows' cells in view, and the column under the mouse.
     */
    void m_draw_cells();

    /**
     * @brief Draws the pinned columns' ground and the rows' labels in view.
     */
    void m_draw_pinned();

    /**
     * @brief Draws what the rows with no bits write over their cells.
     */
    void m_draw_notes();

    /**
     * @brief Draws the heading, and the band edges above its fill.
     */
    void m_draw_heading();

    /**
     * @brief A point across the cells, on the screen.
     *
     * @param[in] _x  the point, from the cells' left edge.
     * @return the point on the screen, scrolled.
     */
    float m_cells_x(
        float _x
    ) const
    {
        return m_origin.x + m_layout.name_w + m_layout.value_w + _x;
    }

    /**
     * @brief The layout's row at an index a spot or a cursor gives.
     *
     * @param[in] _index  the index, among the layout's rows.
     * @return the row.
     */
    const DGridRow& m_row_at(
        int _index
    ) const
    {
        return m_layout.rows[static_cast<std::size_t>(_index)];
    }

    /**
     * @brief The layout's column at an index a spot or a cursor gives.
     *
     * @param[in] _index  the index, among the layout's columns.
     * @return the column.
     */
    const DColumn& m_column_at(
        int _index
    ) const
    {
        return m_layout.columns[static_cast<std::size_t>(_index)];
    }

    /**
     * @brief The layout's band at an index a column gives.
     *
     * @param[in] _index  the index, among the layout's bands.
     * @return the band.
     */
    const DBand& m_band_at(
        int _index
    ) const
    {
        return m_layout.bands[static_cast<std::size_t>(_index)];
    }

    /**
     * @brief A row's top, on the screen.
     *
     * @param[in] _index  the row's place among the layout's rows.
     * @return its top.
     *
     * The special rows pinned at the bottom are at the grid's foot while the
     * rows above leave room, and after them when not.
     */
    float m_row_y(
        std::size_t _index
    ) const
    {
        float y = m_origin.y + m_layout.header_h +
                  static_cast<float>(_index) * m_layout.row_h;

        if ( (m_layout.pinned_bottom > 0) &&
             (_index >= m_layout.rows.size() - m_layout.pinned_bottom) )
        {
            const std::size_t below = m_layout.rows.size() - _index;
            const float       foot  = m_view_max.y -
                                      static_cast<float>(below) *
                                          m_layout.row_h;

            y = std::max(y,
                         foot);
        }

        return y;
    }

    /**
     * @brief What a usage row counts: its scope's, or the sheet's.
     *
     * @param[in] _row  the row, as the layout has it.
     * @return how many symbols allocate each bit.
     */
    const std::vector<int>& m_usage_of(
        const DGridRow& _row
    ) const
    {
        const auto found = m_layout.subtotals.find(_row.scope);

        return ( (_row.scope != 0) &&
                 (found != m_layout.subtotals.end()) ) ? found->second.usage
                                                       : m_model.res.usage;
    }

    /**
     * @brief How many bits a usage row counts as allocated: its scope's, or the
     *        sheet's.
     *
     * @param[in] _row  the row, as the layout has it.
     * @return the count.
     */
    int m_allocated_of(
        const DGridRow& _row
    ) const
    {
        const auto found = m_layout.subtotals.find(_row.scope);

        return ( (_row.scope != 0) &&
                 (found != m_layout.subtotals.end()) )
                   ? found->second.allocated
                   : static_cast<int>(m_model.res.allocated.count());
    }

    /**
     * @brief What a special row's name column says.
     *
     * @param[in] _row  the row, as the layout has it.
     * @return "probe", "allocated", or for a usage row in a group, "allocated
     *         in" the group.
     */
    std::string m_special_label(
        const DGridRow& _row
    ) const
    {
        if (_row.kind == DShown::probe)
        {
            return "probe";
        }

        const DResolvedRow* scope = (_row.scope != 0)
                                        ? m_model.res.find(_row.scope)
                                        : nullptr;

        return (scope == nullptr) ? std::string("allocated")
                                  : "allocated in " + (scope->local.empty()
                                                           ? scope->full
                                                           : scope->local);
    }

    /**
     * @brief Where a special row's name begins: as deep as the rows it is
     *        among.
     *
     * @param[in] _row  the row, as the layout has it.
     * @return its left edge.
     */
    float m_special_left(
        const DGridRow& _row
    ) const
    {
        return m_name_x() + 6.0f +
               static_cast<float>(_row.depth) * ui_scale() * m_grid.indent;
    }

    /**
     * @brief The theme's text colour.
     *
     * @return the colour.
     */
    ImU32 m_text_colour() const
    {
        return ImGui::GetColorU32(ImGuiCol_Text);
    }

    /**
     * @brief The theme's muted text colour.
     *
     * @return the colour.
     */
    ImU32 m_muted_colour() const
    {
        return ImGui::GetColorU32(ImGuiCol_TextDisabled);
    }

    /**
     * @brief How faded muted text is: the theme's, as its disabled text has it.
     *
     * @return the alpha, from 0 to 1.
     */
    float m_muted_alpha() const
    {
        return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled).w;
    }

    /**
     * @brief The grid's own ground: its panel, opaque.
     *
     * @return the colour.
     */
    ImU32 m_panel_colour() const
    {
        return (ImGui::GetColorU32(ImGuiCol_ChildBg) | IM_COL32_A_MASK);
    }

    /**
     * @brief Draws a text centred in a rectangle, on whole pixels.
     *
     * @param[in] _min     the rectangle's top left.
     * @param[in] _max     its bottom right.
     * @param[in] _text    the text.
     * @param[in] _colour  its colour.
     */
    void m_centred_text(
        ImVec2             _min,
        ImVec2             _max,
        const std::string& _text,
        ImU32              _colour
    )
    {
        const ImVec2 size = ImGui::CalcTextSize(_text.c_str());

        m_list->AddText(ImVec2(std::floor((_min.x + _max.x - size.x) * 0.5f),
                               std::floor((_min.y + _max.y - size.y) * 0.5f)),
                        _colour,
                        _text.c_str());

        return;
    }

    /**
     * @brief What lies under a point of the grid.
     *
     * @param[in] _point  the point, on the screen.
     * @return the spot.
     */
    DSpot m_at(
        ImVec2 _point
    ) const;

    /**
     * @brief Where a row's name begins: past its indent, a group's arrow, and
     *        its colour chip.
     *
     * @param[in] _row  the row, resolved.
     * @return its left edge.
     */
    float m_name_left(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief Where the "Add child..." field under a group's or a range's rows
     *        begins: where a symbol's name one level deeper does.
     *
     * @param[in] _holder  the group or range, resolved.
     * @return its left edge.
     */
    float m_child_left(
        const DResolvedRow& _holder
    ) const;

    /**
     * @brief A row's name as the name column writes it, before it is fitted.
     *
     * @param[in] _row  the row, resolved.
     * @return the name.
     */
    std::string m_shown_name(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief A row's value as the value column writes it, before it is fitted.
     *
     * @param[in] _row  the row, resolved.
     * @return the value.
     */
    std::string m_value_text(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief What the name column lists each row by, as its buttons number it.
     *
     * @return 0 its symbol name, 1 its own name, 2 its value.
     */
    int m_names_by() const;

    /**
     * @brief Whether the name column writes a row's value where its name would
     *        be: by value, a symbol's that has one.
     *
     * @param[in] _row  the row, resolved.
     * @return `true` if it does; a group keeps its name.
     */
    bool m_by_value(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief The form the name column writes values in: the sheet's, or hex for
     *        a form a sheet as wide as this one does not write.
     *
     * @return the form.
     */
    DValueForm m_shown_form() const;

    /**
     * @brief A row's value as the name column writes it, by value.
     *
     * @param[in] _row  the row, resolved.
     * @return the text.
     */
    std::string m_listed_value(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief The bits a value sets, as runs, highest first, each named by the
     *        sheet's numbering.
     *
     * @param[in] _bits  the value.
     * @return the runs: "bit 4", "bits 5:4", "bits 31:28, 7"; "no bits" for
     *         none.
     */
    std::string m_set_bits(
        const DWide& _bits
    ) const;

    /**
     * @brief What the name column writes for a row of the sheet's, before it is
     *        fitted: its value, by value, else its name.
     *
     * @param[in] _row  the row, resolved.
     * @return the text.
     */
    std::string m_listed(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief How wide the name column writes a row, past where its name begins.
     *
     * @param[in] _row  the row, resolved.
     * @return the width: of its value in the monospace font, by value, else of
     *         its name.
     */
    float m_label_width(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief The value button's tooltip.
     *
     * @return what a press does, and how the next press writes the values.
     */
    std::string m_value_tip() const;

    /**
     * @brief The probe's value as the value column writes it.
     *
     * @return the text.
     */
    std::string m_probe_text() const;

    /**
     * @brief The name column's width for its longest name, as the rows are now
     *        - or, by value, for its longest value.
     *
     * @return the width.
     */
    float m_fit_names() const;

    /**
     * @brief The value column's width for its longest value.
     *
     * @return the width.
     */
    float m_fit_values() const;

    /**
     * @brief How many cells - whole bits, not runs - lie left of a boundary.
     *
     * @param[in] _boundary  the boundary, by the column after it.
     * @return the count.
     */
    int m_cells_before(
        int _boundary
    ) const;

    /**
     * @brief Whether a rename is being typed in the grid, rather than the tree.
     *
     * @return `true` if it is.
     */
    bool m_renaming_here() const;

    /**
     * @brief Whether a row writes text across its cells instead of bits: a
     *        macro that takes arguments, one with no value, or a row with an
     *        error.
     *
     * @param[in] _row  the row, as the layout has it.
     * @return `true` if it does.
     */
    bool m_text_row(
        const DGridRow& _row
    ) const;

    /**
     * @brief What a row's text and cells are drawn on before the cells' own
     *        fills.
     *
     * @param[in] _row  the row, as the layout has it.
     * @return the colour.
     */
    ImU32 m_row_ground(
        const DGridRow& _row
    ) const;

    /**
     * @brief The display rules over a row of the sheet's, in order - those over
     *        its groups too.
     *
     * @param[in] _row  the row, as the layout has it.
     * @return the rules; none for any other row.
     */
    std::vector<const DDisplayRule*> m_rules_for(
        const DGridRow& _row
    ) const;

    /**
     * @brief How wide the add row's "+ Add new..." is, from the name column's
     *        left edge.
     *
     * @return the width.
     */
    float m_add_width() const;

    /**
     * @brief Where the add row's "+ Add new..." ends in the name column, as the
     *        column cuts it: as far as a press there adds.
     *
     * @return its right edge.
     */
    float m_add_end() const;

    /**
     * @brief Draws the grounds of the rows in view: the selection, the hover
     *        and the groups' tints.
     */
    void m_rows_background();

    /**
     * @brief Draws a row's cells.
     *
     * @param[in] _index  the row's place among the layout's rows.
     * @param[in] _row    the row, as the layout has it.
     */
    void m_row_cells(
        std::size_t     _index,
        const DGridRow& _row
    );

    /**
     * @brief Works out a row's look from its kind: its value, colour, field,
     *        shared bits and preview.
     *
     * @param[in]  _row   the row.
     * @param[out] _look  given what the kind decides.
     * @return `false` for a row with no cells.
     */
    bool m_look_kind(
        const DGridRow& _row,
        DCellLook&      _look
    );

    /**
     * @brief Works out whether a range's or a value's span is named across,
     *        and on a chip of its colour.
     *
     * @param[in]     _row   the row, a range or a value over several bits.
     * @param[in,out] _look  given whether.
     */
    void m_span_shown(
        const DGridRow& _row,
        DCellLook&      _look
    );

    /**
     * @brief Works out what a row's cells are drawn from.
     *
     * @param[in]  _row   the row.
     * @param[out] _look  receives it.
     * @return `false` for a row with no cells: the add row, a child row.
     */
    bool m_look_of(
        const DGridRow& _row,
        DCellLook&      _look
    );

    /**
     * @brief Draws one of the usage row's cells.
     *
     * @param[in] _row     the usage row.
     * @param[in] _each    the column.
     * @param[in] _min     the cell's top left.
     * @param[in] _max     its bottom right.
     * @param[in] _ground  the row's ground.
     */
    void m_usage_cell(
        const DGridRow& _row,
        const DColumn&  _each,
        ImVec2          _min,
        ImVec2          _max,
        ImU32           _ground
    );

    /**
     * @brief Draws a cell's fills.
     *
     * @param[in] _index   the row's place in the layout.
     * @param[in] _row     the row.
     * @param[in] _look    what its cells are drawn from.
     * @param[in] _each    the column.
     * @param[in] _min     the cell's top left.
     * @param[in] _max     its bottom right.
     * @param[in] _tinted  whether the row's colour shows in the cell.
     * @param[in] _set     whether a bit of the column is set.
     * @return what the cell's text will lie on.
     */
    ImU32 m_cell_fills(
        std::size_t      _index,
        const DGridRow&  _row,
        const DCellLook& _look,
        const DColumn&   _each,
        ImVec2           _min,
        ImVec2           _max,
        bool             _tinted,
        bool             _set
    );

    /**
     * @brief Draws one of a row's cells of bits: the sheet's, or the
     *        probe's.
     *
     * @param[in]     _index  the row's place in the layout.
     * @param[in]     _row    the row.
     * @param[in,out] _look   what its cells are drawn from; its ink kept.
     * @param[in]     _each   the column.
     * @param[in]     _min    the cell's top left.
     * @param[in]     _max    its bottom right.
     */
    void m_bit_cell(
        std::size_t     _index,
        const DGridRow& _row,
        DCellLook&      _look,
        const DColumn&  _each,
        ImVec2          _min,
        ImVec2          _max
    );

    /**
     * @brief Writes a range's name, or a value's number, across its span.
     *
     * @param[in] _row   the row, named across.
     * @param[in] _look  what its cells are drawn from.
     * @param[in] _top   the row's top.
     */
    void m_span_label(
        const DGridRow&  _row,
        const DCellLook& _look,
        float            _top
    );

    /**
     * @brief Draws what a row with no bits writes over its empty cells.
     *
     * @param[in] _index  the row's place among the layout's rows.
     * @param[in] _row    the row, as the layout has it.
     */
    void m_row_note(
        std::size_t     _index,
        const DGridRow& _row
    );

    /**
     * @brief Draws a row's name and value columns.
     *
     * @param[in] _index  the row's place among the layout's rows.
     * @param[in] _row    the row, as the layout has it.
     */
    void m_row_label(
        std::size_t     _index,
        const DGridRow& _row
    );

    /**
     * @brief Draws the add row's label.
     *
     * @param[in] _text  the top of the row's text.
     */
    void m_add_label(
        float _text
    );

    /**
     * @brief Draws the probe's or the usage row's name and value.
     *
     * @param[in] _row   the row.
     * @param[in] _text  the top of the row's text.
     */
    void m_special_labels(
        const DGridRow& _row,
        float           _text
    );

    /**
     * @brief Draws a row of the sheet's name, or its value by value.
     *
     * @param[in] _index  the row's place in the layout.
     * @param[in] _row    the row.
     * @param[in] _x      where the name begins.
     * @param[in] _text   the top of the row's text.
     * @param[in] _ink    the ink that reads on the row.
     */
    void m_row_name(
        std::size_t     _index,
        const DGridRow& _row,
        float           _x,
        float           _text,
        ImU32           _ink
    );

    /**
     * @brief Draws a row of the sheet's value in the value column.
     *
     * @param[in] _r     the row, with a value.
     * @param[in] _text  the top of the row's text.
     * @param[in] _ink   the ink that reads on the row.
     */
    void m_row_value(
        const DResolvedRow& _r,
        float               _text,
        ImU32               _ink
    );

    /**
     * @brief Draws the grid's lines, as the sheet asks for them.
     */
    void m_lines();

    /**
     * @brief Draws the lines between columns: a segment's, a major one's or
     *        a minor one's, each from its kind's top down the runs of rows.
     *
     * @param[in] _runs  the runs of rows the lines run down, top and bottom.
     * @param[in] _top   the ruler's top.
     */
    void m_vertical_lines(
        const std::vector<std::pair<float, float>>& _runs,
        float                                       _top
    );

    /**
     * @brief Draws the lines between rows, heavier above groups.
     *
     * @param[in] _right  where the cells end.
     */
    void m_horizontal_lines(
        float _right
    );

    /**
     * @brief Lays out the buttons over the name column for this frame.
     */
    void m_place_buttons();

    /**
     * @brief Draws the buttons over the name column.
     */
    void m_name_buttons();

    /**
     * @brief Draws the grid's heading: the band strip, the ruler and the
     *        columns' labels.
     */
    void m_header();

    /**
     * @brief Draws the heading's bands: each run of columns with one segment,
     *        tinted, and its name.
     *
     * @param[in] _top  the heading's top.
     */
    void m_header_bands(
        float _top
    );

    /**
     * @brief Draws the ruler: each column's bit number, or a run's span, and
     *        the boundary a drag sizes the cells by.
     *
     * @param[in] _top  the ruler's top.
     */
    void m_header_ruler(
        float _top
    );

    /**
     * @brief Draws the corner over both pinned parts: its ground, "symbol"
     *        and the sort's arrow and key over the name column, and "value"
     *        over the value column.
     *
     * @param[in] _top  the heading's top.
     */
    void m_header_corner(
        float _top
    );

    /**
     * @brief Draws one of the pinned columns' right edges, lit while the
     *        mouse is on it or drags it.
     *
     * @param[in] _which  1, the name column's; 2, the value column's.
     * @param[in] _x      where it is.
     */
    void m_pinned_edge(
        int   _which,
        float _x
    );

    /**
     * @brief Covers the grid with one invisible button and reads what it
     *        reports, before anything else is drawn.
     */
    void m_interact();

    /**
     * @brief Does what a press, a release or a double-click on the grid asks.
     */
    void m_respond();

    /**
     * @brief Fits the name and value columns of a sheet just arrived.
     */
    void m_fit_on_arrival();

    /**
     * @brief Chooses what the name column lists the rows by, from a press on
     *        a button over it.
     *
     * @param[in] _under  the button pressed, as at() found it.
     */
    void m_press_names_by(
        const DSpot& _under
    );

    /**
     * @brief Takes a drag of the heading, which swaps Symbols and Value.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     * @param[in] _mouse  where it is.
     * @return `true` while the drag takes the mouse, and on its release.
     */
    bool m_heading_swap(
        const DSpot& _under,
        ImVec2       _mouse
    );

    /**
     * @brief Sets the mouse's cursor for what a press would do.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     */
    void m_resize_cursor(
        const DSpot& _under
    );

    /**
     * @brief Starts a resize from a press on an edge or a ruler boundary, and
     *        fits or resets on a double-click.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     * @param[in] _mouse  where it is.
     */
    void m_press_resize(
        const DSpot& _under,
        ImVec2       _mouse
    );

    /**
     * @brief Follows a resize under way, and ends it on release.
     *
     * @param[in] _mouse  where the mouse is.
     * @return `true` while a resize takes the mouse.
     */
    bool m_follow_resize(
        ImVec2 _mouse
    );

    /**
     * @brief Notes the row and bit under the mouse, and shows the tooltip of
     *        what it rests on.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     * @param[in] _mouse  where it is.
     */
    void m_hover(
        const DSpot& _under,
        ImVec2       _mouse
    );

    /**
     * @brief Takes a press, or a double-click, on a band.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     * @return `true` if a band took the press.
     */
    bool m_band_press(
        const DSpot& _under
    );

    /**
     * @brief Puts the cursor on a probe or usage row's cell, as a press does.
     *
     * @param[in] _each    the row.
     * @param[in] _column  the cursor's column: a bit, or the name's or the
     *                     value's.
     */
    void m_special_cursor_on(
        const DGridRow& _each,
        int             _column
    );

    /**
     * @brief Takes a press on a row's name or value.
     *
     * @param[in] _each   the row.
     * @param[in] _under  what the mouse is over, as at() found it.
     * @param[in] _mouse  where it is.
     */
    void m_name_press(
        const DGridRow& _each,
        const DSpot&    _under,
        ImVec2          _mouse
    );

    /**
     * @brief Takes a press on a row's cell.
     *
     * @param[in] _each   the row.
     * @param[in] _under  what the mouse is over, as at() found it.
     */
    void m_cell_press(
        const DGridRow& _each,
        const DSpot&    _under
    );

    /**
     * @brief Takes a press on a row.
     *
     * @param[in] _under  what the mouse is over, as at() found it: a row.
     * @param[in] _mouse  where it is.
     */
    void m_row_press(
        const DSpot& _under,
        ImVec2       _mouse
    );

    /**
     * @brief Outlines the cells a stroke covers, while it lasts.
     */
    void m_stroke_extent();

    /**
     * @brief Posts a stroke released, as one event.
     */
    void m_end_stroke();

    /**
     * @brief Follows a stroke under way, draws it, and ends it on release.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     */
    void m_follow_stroke(
        const DSpot& _under
    );

    /**
     * @brief Opens the menu for what a right-click is on.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     */
    void m_open_menu(
        const DSpot& _under
    );

    /**
     * @brief Where a rename's field goes: over the row's name, or over the
     *        segment's band.
     *
     * @param[in]  _typed  the rename.
     * @param[out] _min    the field's top left.
     * @param[out] _max    its bottom right.
     * @return `true` once the field can be drawn; `false` while it waits for a
     *         row or band scrolled to, or when it is no longer there and the
     *         rename is given up.
     */
    bool m_field_place(
        const DDraft& _typed,
        ImVec2&       _min,
        ImVec2&       _max
    );

    /**
     * @brief Where a row's rename field goes: over its name.
     *
     * @param[in]  _typed  the rename, of a row.
     * @param[out] _min    the field's top left.
     * @param[out] _max    its bottom right.
     * @return as m_field_place's.
     */
    bool m_row_field_place(
        const DDraft& _typed,
        ImVec2&       _min,
        ImVec2&       _max
    );

    /**
     * @brief Where a segment's rename field goes: over its band, as wide as
     *        typing needs and inside the view.
     *
     * @param[in]  _typed  the rename, of a segment.
     * @param[out] _min    the field's top left.
     * @param[out] _max    its bottom right.
     * @return as m_field_place's.
     */
    bool m_band_field_place(
        const DDraft& _typed,
        ImVec2&       _min,
        ImVec2&       _max
    );

    /**
     * @brief Draws a rename asked for in the grid, typed where the name is
     *        shown.
     */
    void m_rename_field();

    /**
     * @brief Draws the "Add child..." row's field.
     */
    void m_child_field();

    /**
     * @brief Takes a row dragged by its name, and a drop on the pinned columns.
     */
    void m_row_drag();

    /**
     * @brief Starts a drag of a row of the sheet's, or of a special row, by
     *        its name, and carries it while the mouse is held.
     *
     * @param[in] _mouse  where the mouse is.
     */
    void m_drag_sources(
        ImVec2 _mouse
    );

    /**
     * @brief Lights where a row of the sheet's dragged over the pinned
     *        columns would go, and, dropped, puts it there.
     *
     * @param[in] _payload  the drag, a row's id.
     * @param[in] _under    what the mouse is over, as at() found it.
     */
    void m_drop_row(
        const ImGuiPayload* _payload,
        const DSpot&        _under
    );

    /**
     * @brief Lights where a special row dragged over the pinned columns would
     *        go, and, dropped, puts it there.
     *
     * @param[in] _id         the special row's id.
     * @param[in] _under      what the mouse is over, as at() found it.
     * @param[in] _delivered  whether it was dropped this frame.
     */
    void m_drop_special(
        long         _id,
        const DSpot& _under,
        bool         _delivered
    );

    /**
     * @brief Where a special row dragged over the pinned columns would go:
     *        a row's name for into it, above a row for before it, the foot of
     *        the rows for their end.
     *
     * @param[in]  _id     the special row's id.
     * @param[in]  _under  what the mouse is over, as at() found it.
     * @param[out] _drop   receives where.
     * @return `false` over the row itself, which goes nowhere.
     */
    bool m_special_target(
        long          _id,
        const DSpot&  _under,
        DSpecialDrop& _drop
    );

    /**
     * @brief Draws a cell's tooltip.
     *
     * @param[in] _row     the row, as the layout has it.
     * @param[in] _column  the column the cell is in.
     */
    void m_tooltip(
        const DGridRow& _row,
        const DColumn&  _column
    );

    /**
     * @brief Draws the tooltip of the name or value column, once the mouse
     *        rests on it.
     *
     * @param[in] _row    the row, as the layout has it.
     * @param[in] _under  what the mouse is over, as at() found it.
     */
    void m_pinned_tooltip(
        const DGridRow& _row,
        const DSpot&    _under
    );

    /**
     * @brief Draws the tooltip of a band, a place in the ruler, or a button
     *        over the name column.
     *
     * @param[in] _under  what the mouse is over, as at() found it.
     * @param[in] _mouse  the mouse, on the screen.
     */
    void m_heading_tooltip(
        const DSpot& _under,
        ImVec2       _mouse
    );

    /**
     * @brief What a row is, in a line.
     *
     * @param[in] _row  the row, resolved.
     * @return a bit's number, a range's bits, a value's number and field, a
     *         literal, an expression or a macro.
     */
    std::string m_definition(
        const DResolvedRow& _row
    ) const;

    /**
     * @brief Keeps where this frame drew the grid's parts, for grid_spot.
     */
    void m_remember() const;

    /**
     * @brief The rows the cursor stops on, in the order the grid shows them.
     *
     * @return their places among the layout's rows.
     */
    std::vector<std::size_t> m_nav_rows() const;

    /**
     * @brief The columns the cursor stops on, left to right: the name and value
     *        columns, as they are shown, then the bits'.
     *
     * @return the columns.
     */
    std::vector<DNavColumn> m_nav_columns() const;

    /**
     * @brief A row as the cursor names it.
     *
     * @param[in] _index  the row's place among the layout's rows.
     * @return a row of the sheet's by its id, a probe or usage row by
     *         special_cursor; 0 for any other.
     */
    int m_row_key(
        std::size_t _index
    ) const;

    /**
     * @brief A row's place among the layout's rows, as the cursor names it.
     *
     * @param[in] _key  the row, as the cursor names it.
     * @return its place; -1 for none.
     */
    int m_row_index(
        int _key
    ) const;

    /**
     * @brief The layout's column a bit is shown in.
     *
     * @param[in] _id  the bit; or CURSOR_NAME or CURSOR_VALUE.
     * @return the column's place; -1 for none, or for the name and value
     *         columns.
     */
    int m_column_index(
        int _id
    ) const;

    /**
     * @brief Whether a cell has something in it, as Ctrl and an arrow look for.
     *
     * @param[in] _row     the row, as the layout has it.
     * @param[in] _column  the column.
     * @return `true` if it has.
     */
    bool m_filled(
        const DGridRow&   _row,
        const DNavColumn& _column
    ) const;

    /**
     * @brief Whether the grid takes the keys.
     *
     * @return `true` if it does.
     */
    bool m_has_keyboard() const;

    /**
     * @brief Takes the keys a spreadsheet takes, as Excel takes them, while the
     *        grid has the keyboard.
     */
    void m_keys();

    /**
     * @brief Puts the cursor on a cell, with the range selected from one corner
     *        to another, as one event.
     *
     * @param[in] _rows      the rows the cursor stops on.
     * @param[in] _columns   the columns it stops on.
     * @param[in] _cursor    the cursor's cell.
     * @param[in] _from      the range's first corner.
     * @param[in] _to        its other corner.
     * @param[in] _shown_to  whether the corner the key moved is _to, rather
     *                       than the cursor's cell, to be scrolled into view.
     * @param[in] _tab       the column a run of Tabs began in; -1 for none.
     */
    void m_go(
        const std::vector<std::size_t>& _rows,
        const std::vector<DNavColumn>&  _columns,
        const DNavCell&                 _cursor,
        const DNavCell&                 _from,
        const DNavCell&                 _to,
        bool                            _shown_to,
        int                             _tab
    );

    /**
     * @brief Brings the sheet after this one, or before, to the front.
     *
     * @param[in] _step  1 for after, -1 for before.
     */
    void m_next_sheet(
        int _step
    );

    /**
     * @brief Scrolls a cell into view, as little as it takes.
     *
     * @param[in] _row     the cell's row, as the cursor names it.
     * @param[in] _column  its column, as the cursor names it.
     */
    void m_scroll_to(
        int _row,
        int _column
    );

    /**
     * @brief Draws the cursor's cell, outlined as Excel outlines its active
     *        cell.
     */
    void m_cursor_mark();

    DModel&                m_model;
    imgui_frame&           m_frame;
    const DLayout&         m_layout;
    const DSheet&          m_doc;
    const DGridSettings&   m_grid;
    const DColourSettings& m_colours;
    ImDrawList*            m_list;
    ImVec2                 m_origin;             // the content's top-left,
                                                 // scrolled
    ImVec2                 m_view_min;           // the visible area
    ImVec2                 m_view_max;
    float                  m_cells_left = 0.0f;  // pinned edge of the cells
    float                  m_rows_top   = 0.0f;  // pinned edge of the rows

    // the columns in view, [first, last); and the first that is one bit's
    // cell, which the ruler's boundaries size
    std::size_t m_first_column = 0;
    std::size_t m_last_column  = 0;
    std::size_t m_first_plain  = 0;

    // the buttons over the name column, as this frame lays them out: none
    // when the column is too narrow, or hidden; and, for grid_written, what
    // the column wrote for each row it drew - before fitting - and where
    // that ended, and what a row with no bits wrote over its cells
    std::vector<DNameButton> m_buttons;
    std::vector<std::string> m_written;
    std::vector<float>       m_written_end;
    std::vector<std::string> m_noted;
    std::vector<DCellsDrawn> m_painted;

    // what the mouse is over before the drawing, so the edges can light, the
    // add row's "+ Add new..." brighten, and a button over the name column
    int  m_edge_hot     = 0;
    int  m_boundary_hot = -1;
    bool m_add_hot      = false;
    int  m_button_hot   = -1;

    // whether the grid has the keyboard this frame: its document's window
    // is in front, and no field, popup or rename has it
    bool m_keyboard = false;

    // the grid's button, as this frame left it
    bool m_over    = false;  // the mouse is over it
    bool m_pressed = false;  // a press began on it
    bool m_twice   = false;  // ... and made a double-click
    bool m_held    = false;  // it is being pressed
};

/*
DPainter::m_at
  What lies under a point. The pinned columns' edges are found anywhere
down the grid, the nearer one when the two are close; a ruler boundary
only in the ruler, at a column's right edge with a cell left of it.
*/
DSpot DPainter::m_at(
    ImVec2 _point
) const
{
    DSpot       out;
    const float top = m_view_min.y;

    out.header = (_point.y < top + m_layout.header_h);
    out.band   = ( (out.header) &&
                   (_point.y < top + m_layout.band_h) );
    out.ruler  = ( (out.header)                         &&
                   (m_layout.ruler_h > 0.0f)            &&
                   (_point.y >= top + m_layout.band_h)  &&
                   (_point.y < top + m_layout.band_h + m_layout.ruler_h) );
    out.names  = (_point.x < m_cells_left);
    out.name   = ( (m_layout.name_w > 0.0f)  &&
                   (_point.x >= m_name_x())  &&
                   (_point.x < m_name_x() + m_layout.name_w) );

    if (!out.header)
    {
        for (std::size_t index = 0; index < m_layout.rows.size(); ++index)
        {
            if ( (_point.y >= m_row_y(index)) &&
                 (_point.y < m_row_y(index) + m_layout.row_h) )
            {
                out.row = static_cast<int>(index);
                break;
            }
        }
    }

    if (!out.names)
    {
        out.column = column_at(m_layout,
                               _point.x - m_cells_x(0.0f));
    }

    // the pinned columns' edges
    const float reach      = EDGE_REACH * ui_scale();
    const float name_edge  = m_name_x() + m_layout.name_w;
    const float value_edge = m_value_x() + m_layout.value_w;
    const float to_name    = std::fabs(_point.x - name_edge);
    const float to_value   = std::fabs(_point.x - value_edge);

    if ( (m_layout.value_w > 0.0f)  &&
         (to_value < reach)         &&
         (to_value <= to_name) )
    {
        out.edge = 2;
    }
    else if ( (m_layout.name_w > 0.0f) &&
              (to_name < reach) )
    {
        out.edge = 1;
    }

    // a boundary of the ruler's
    if ( (out.ruler) &&
         (out.edge == 0) )
    {
        for (std::size_t i = m_first_column; i < m_last_column; ++i)
        {
            const DColumn& cell = m_layout.columns[i];
            const float    x    = m_cells_x(cell.x + cell.w);

            if ( (x >= m_cells_left)                &&
                 (std::fabs(_point.x - x) < reach)  &&
                 (i >= m_first_plain) )
            {
                out.boundary = static_cast<int>(i);

                break;
            }
        }
    }

    // a button over the name column, unless an edge is as near
    if ( (out.header) &&
         (out.edge == 0) )
    {
        for (std::size_t i = 0; i < m_buttons.size(); ++i)
        {
            const DNameButton& each = m_buttons[i];

            if ( (_point.x >= each.min.x)  &&
                 (_point.x <  each.max.x)  &&
                 (_point.y >= each.min.y)  &&
                 (_point.y <  each.max.y) )
            {
                out.by = static_cast<int>(i);

                break;
            }
        }
    }

    return out;
}

/*
DPainter::m_name_left
  Its indent is its depth times the grid's indent, scaled as the window is; then
a group's arrow, and its colour chip.
*/
float DPainter::m_name_left(
    const DResolvedRow& _row
) const
{
    const float line = ImGui::GetTextLineHeight();
    float       x    = m_name_x() + 6.0f +
                       static_cast<float>(_row.depth) * ui_scale() *
                           m_grid.indent;

    const DRow* const source = find_row(m_doc,
                                        _row.id);
    if ( (source != nullptr) &&
         (can_contain(*source)) )
    {
        x += line * 0.32f * 2.0f + 6.0f;
    }

    return x + line * 0.55f + 6.0f;
}

/*
DPainter::m_child_left
  Where a symbol's name one level deeper begins, without the arrow a group has.
*/
float DPainter::m_child_left(
    const DResolvedRow& _holder
) const
{
    const float line = ImGui::GetTextLineHeight();

    return m_name_x() + 6.0f +
           static_cast<float>(_holder.depth + 1) * ui_scale() * m_grid.indent +
           line * 0.55f + 6.0f;
}

/*
DPainter::m_shown_name
  A group's local name, or "group" for none; a symbol's full name or its local
one, as the grid's full_names says; "(unnamed)" for none.
*/
std::string DPainter::m_shown_name(
    const DResolvedRow& _row
) const
{
    const std::string name =
        (_row.kind == DRowKind::group)
            ? (_row.local.empty() ? std::string("group") : _row.local)
            : (m_grid.full_names ? _row.full : _row.local);

    return name.empty() ? std::string("(unnamed)") : name;
}

/*
DPainter::m_value_text
  A value in a field as "= " and its number; a negative literal, in an integer's
width, as its signed number; a wide sheet's macro as C's integer, in hex; every
other row as shown_wide writes its bits, in its own radix.
*/
std::string DPainter::m_value_text(
    const DResolvedRow& _row
) const
{
    if ( (_row.def == DDefKind::field_value) &&
         (_row.kind == DRowKind::symbol) )
    {
        return "= " + format_signed(_row.number);
    }

    if ( (_row.def == DDefKind::literal)  &&
         (_row.negative)                  &&
         (!is_wide(m_doc.width)) )
    {
        return format_signed(sign_extend(_row.value,
                                         m_doc.width));
    }

    // a wide sheet's macro is C's integer
    if ( (_row.def == DDefKind::macro)    &&
         (_row.kind == DRowKind::symbol)  &&
         (is_wide(m_doc.width)) )
    {
        return "0x" + group_digits(format_hex(_row.value,
                                              0,
                                              true),
                                   2);
    }

    return shown_wide(_row.bits,
                      _row.fmt,
                      m_doc.width);
}

/*
DPainter::m_names_by
  The sheet's grid.names_by, held to the three the buttons offer.
*/
int DPainter::m_names_by() const
{
    if (m_grid.names_by_value)
    {
        return 2;
    }

    return m_grid.full_names ? 0 : 1;
}

/*
DPainter::m_by_value
  By value, a symbol's that has one. A group is no symbol, and keeps its name,
as it does by symbol name.
*/
bool DPainter::m_by_value(
    const DResolvedRow& _row
) const
{
    return ( (m_grid.names_by_value)         &&
             (_row.kind != DRowKind::group)  &&
             (_row.has_value) );
}

/*
DPainter::m_shown_form
  The sheet's form, or hex where a sheet as wide as this one does not write it.
*/
DValueForm DPainter::m_shown_form() const
{
    return form_fits(m_grid.names_value_form,
                     m_doc.width)
               ? m_grid.names_value_form
               : DValueForm::hex;
}

/*
DPainter::m_listed_value
  A row's value as the name column writes it, by value. As the header
writes it, it is the value column's own text; otherwise every row alike -
in hex, to the sheet's width; in decimal; in binary, from the nibble that
holds its highest set bit; as a run shifted into place, from its lowest
set bit - or, for a value in a field, the number the field holds shifted
to the field's lowest bit - the way the header writes masks; or as the
bits it sets.
*/
std::string DPainter::m_listed_value(
    const DResolvedRow& _row
) const
{
    const DWide& bits   = _row.bits;
    const bool   narrow = !is_wide(m_doc.width);

    switch (m_shown_form())
    {
        case DValueForm::written:
            break;

        case DValueForm::hex:
            return narrow ? shown_value(bits.low(),
                                        DRadix::hex,
                                        m_doc.width)
                          : "0x" + group_digits(format_hex(bits,
                                                           0,
                                                           true),
                                                2);

        case DValueForm::dec:
            return format_dec(bits.low());

        case DValueForm::bin:
        {
            const int highest = bits.highest();

            return (highest < 0)
                       ? std::string("0b0")
                       : "0b" + format_bin(bits.low(),
                                           (highest / 4 + 1) * 4,
                                           4,
                                           ' ');
        }

        case DValueForm::shift:
        {
            const bool field = ( (_row.def == DDefKind::field_value) &&
                                 (_row.kind == DRowKind::symbol) );
            const int  lsb   = field ? _row.span_lsb : bits.lowest();

            if (lsb < 0)
            {
                return "0";
            }

            const DWide       run  = shift_right(bits,
                                                 lsb);
            const std::string what =
                (run == DWide(1u)) ? std::string("1")
              : run.fits(64)       ? "0x" + format_hex(run.low(),
                                                       1,
                                                       true)
                                   : "0x" + format_hex(run,
                                                       0,
                                                       true);

            return what + " << " + format_dec(static_cast<DU64>(lsb));
        }

        case DValueForm::bits:
            return m_set_bits(bits);
    }

    return m_value_text(_row);
}

/*
DPainter::m_set_bits
  The bits a value sets, as runs, highest first, each named by the sheet's
numbering as the ruler names a run: "bit 4", "bits 5:4", "bits 31:28, 7";
past RUNS_MOST runs, how many more there are; "no bits" for none.
*/
std::string DPainter::m_set_bits(
    const DWide& _bits
) const
{
    // the runs, lowest first: each one's lowest and highest bit
    std::vector<std::pair<int, int>> runs;

    for (int low = _bits.next(0); low >= 0; )
    {
        int high = low;

        while ( (high + 1 < m_doc.width) &&
                (_bits.test(high + 1)) )
        {
            ++high;
        }

        runs.emplace_back(low,
                          high);
        low = _bits.next(high + 1);
    }

    if (runs.empty())
    {
        return "no bits";
    }

    const bool  single = ( (runs.size() == 1) &&
                           (runs.front().first == runs.front().second) );
    std::string out    = single ? "bit " : "bits ";
    std::size_t named  = 0;

    for (auto at = runs.rbegin(); at != runs.rend(); ++at)
    {
        if (named == static_cast<std::size_t>(RUNS_MOST))
        {
            out += ", +" + format_dec(static_cast<DU64>(runs.size() - named)) +
                   " more";

            break;
        }

        out += (named > 0) ? ", " : "";
        out += format_dec(static_cast<DU64>(bit_label(m_doc,
                                                      at->second)));

        if (at->second != at->first)
        {
            out += ":" + format_dec(static_cast<DU64>(bit_label(m_doc,
                                                                at->first)));
        }

        ++named;
    }

    return out;
}

/*
DPainter::m_listed
  By value, m_listed_value; else the name as m_shown_name writes it.
*/
std::string DPainter::m_listed(
    const DResolvedRow& _row
) const
{
    return m_by_value(_row) ? m_listed_value(_row)
                            : m_shown_name(_row);
}

/*
DPainter::m_label_width
  Measured in the font it is written in: the monospace font for a value, by
value.
*/
float DPainter::m_label_width(
    const DResolvedRow& _row
) const
{
    if (!m_by_value(_row))
    {
        return ImGui::CalcTextSize(m_shown_name(_row).c_str()).x;
    }

    ImGui::PushFont(mono_font(),
                    0.0f);

    const float width = ImGui::CalcTextSize(m_listed_value(_row).c_str()).x;

    ImGui::PopFont();

    return width;
}

/*
DPainter::m_value_tip
  Before the column lists rows by value, what a press does, and that a press
again writes the values another way; after, how they are written, and how the
next press writes them.
*/
std::string DPainter::m_value_tip() const
{
    const DValueForm  form = m_shown_form();
    const std::string way  =
        FORM_WAYS[static_cast<std::size_t>(form)];

    if (m_names_by() != 2)
    {
        return "list each row by its value, " + way + "; a row without one "
               "keeps its name, faded, and a group its own\nonce it does, "
               "each press writes the values another way";
    }

    return "values " + way + "\na press writes them " +
           FORM_WAYS[static_cast<std::size_t>(next_form(form,
                                                        m_doc.width))];
}

/*
DPainter::m_probe_text
  As m_value_text writes a row's, in the sheet's own radix.
*/
std::string DPainter::m_probe_text() const
{
    DWide probe = m_doc.probe;

    probe.trim(m_doc.width);

    return shown_wide(probe,
                      (m_doc.gen.base == DRadix::inherit) ? DRadix::hex
                                                          : m_doc.gen.base,
                      m_doc.width);
}

/*
DPainter::m_fit_names
  The name column's width for its longest name, as the rows are now: indent,
arrow and chip included - or, by value, for its longest value.
*/
float DPainter::m_fit_names() const
{
    float widest = ImGui::CalcTextSize("symbol").x + 12.0f;

    for (const DGridRow& each : m_layout.rows)
    {
        float width = 0.0f;

        switch (each.kind)
        {
            case DShown::probe:
            case DShown::usage:
                width = m_special_left(each) - m_name_x() +
                        ImGui::CalcTextSize(m_special_label(each).c_str()).x;
                break;

            case DShown::add:
                width = m_add_width();
                break;

            case DShown::child:
                width = m_child_left(*each.resolved) - m_name_x() +
                        ImGui::CalcTextSize(ADD_CHILD_HINT).x +
                        ImGui::GetStyle().FramePadding.x * 2.0f;
                break;

            case DShown::sheet:
                width = m_name_left(*each.resolved) - m_name_x() +
                        m_label_width(*each.resolved);
                break;
        }

        widest = std::max(widest,
                          width + 12.0f);
    }

    return widest;
}

/*
DPainter::m_fit_values
  Measured over every row the layout has, in the monospace font.
*/
float DPainter::m_fit_values() const
{
    float widest = ImGui::CalcTextSize("value").x + 12.0f;

    ImGui::PushFont(mono_font(),
                    0.0f);

    for (const DGridRow& each : m_layout.rows)
    {
        std::string text;

        if (each.kind == DShown::probe)
        {
            text = m_probe_text();
        }
        else if ( (each.kind == DShown::sheet) &&
                  (each.resolved->has_value) )
        {
            text = m_value_text(*each.resolved);
        }

        if (!text.empty())
        {
            widest = std::max(widest,
                              ImGui::CalcTextSize(text.c_str()).x + 12.0f);
        }
    }

    ImGui::PopFont();

    // the usage row's summary, in the interface's font
    const std::string summary = format_dec(static_cast<DU64>(m_doc.width)) +
                                " of " +
                                format_dec(static_cast<DU64>(m_doc.width));

    return std::max(widest,
                    ImGui::CalcTextSize(summary.c_str()).x + 12.0f);
}

/*
DPainter::m_cells_before
  Counted over the columns left of the boundary, a run counting as its bits.
*/
int DPainter::m_cells_before(
    int _boundary
) const
{
    int count = 0;

    for (int i = 0;
         ( (i <= _boundary) &&
           (i < static_cast<int>(m_layout.columns.size())) );
         ++i)
    {
        const DColumn& each = m_column_at(i);

        if ( (!each.collapsed) &&
             (!each.unused) )
        {
            ++count;
        }
    }

    return count;
}

/*
DPainter::m_renaming_here
  The draft names a row, and the rename was asked for in the grid.
*/
bool DPainter::m_renaming_here() const
{
    return ( (m_model.ui.rename_where == "grid") &&
             ( (m_model.ui.renaming != 0) ||
               (m_model.ui.renaming_segment >= 0) ) );
}

/*
DPainter::m_text_row
  A macro that takes arguments, one with no value, or a row with an error: none
has bits to show.
*/
bool DPainter::m_text_row(
    const DGridRow& _row
) const
{
    if (_row.kind != DShown::sheet)
    {
        return false;
    }

    const DResolvedRow& r = *_row.resolved;

    if ( (r.kind == DRowKind::symbol)  &&
         (r.def == DDefKind::macro)    &&
         ( (function_like(*_row.source)) ||
           (!r.has_value) ) )
    {
        return true;
    }

    return !r.error.empty();
}

/*
DPainter::m_row_ground
  What a row's text and cells are drawn on before the cells' own fills: the
grid's panel, under the selection, the hover or a group's tint, as
m_rows_background lays them. Text over a row reads by it, so a selected row,
or a sheet's own selection colour, never hides its name.
*/
ImU32 DPainter::m_row_ground(
    const DGridRow& _row
) const
{
    const ImU32 panel = m_panel_colour();

    // the probe, the usage and the add row lie on the panel itself
    if (_row.kind != DShown::sheet)
    {
        return panel;
    }

    const DResolvedRow& r = *_row.resolved;

    if (is_selected(m_model,
                    r.id))
    {
        return composite(to_u32(m_colours.selection),
                         panel);
    }

    if (m_model.ui.hover_row == r.id)
    {
        return composite(to_u32(m_colours.hover),
                         panel);
    }

    if (r.kind == DRowKind::group)
    {
        return composite(to_u32(with_alpha(m_colours.hover,
                                           channel(m_colours.hover,
                                                   3) *
                                               0.6f)),
                         panel);
    }

    return panel;
}

/*
DPainter::m_add_width
  The text's width and its padding, from the name column's left edge.
*/
float DPainter::m_add_width() const
{
    return ( 6.0f + ImGui::CalcTextSize("+").x +
             ADD_NEW_GAP * ui_scale() +
             ImGui::CalcTextSize(ADD_NEW_LABEL).x + 4.0f );
}

/*
DPainter::m_add_end
  m_add_width's end, cut at the name column's edge.
*/
float DPainter::m_add_end() const
{
    return std::min(m_name_x() + m_layout.name_w,
                    m_name_x() + m_add_width());
}

/*
DPainter::m_rows_background
  Each row in view, on the selection's colour, the hover's, or - for a group - a
faint tint of the hover's; the rows end where the columns do.
*/
void DPainter::m_rows_background()
{
    // the rows end where the columns do
    const float right = std::min(m_view_max.x,
                                 std::max(m_cells_left,
                                          m_cells_x(m_layout.cells_w)));

    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        const DGridRow& each = m_layout.rows[i];
        const float     top  = m_row_y(i);

        // only the rows in view
        if ( (top + m_layout.row_h < m_rows_top) ||
             (top > m_view_max.y) )
        {
            continue;
        }

        if ( (each.kind == DShown::sheet) &&
             (is_selected(m_model,
                          each.resolved->id)) )
        {
            m_list->AddRectFilled(ImVec2(m_view_min.x,
                                         top),
                                  ImVec2(right,
                                         top + m_layout.row_h),
                                  to_u32(m_colours.selection));
        }
        else if ( (each.kind == DShown::sheet) &&
                  (m_model.ui.hover_row == each.resolved->id) )
        {
            m_list->AddRectFilled(ImVec2(m_view_min.x,
                                         top),
                                  ImVec2(right,
                                         top + m_layout.row_h),
                                  to_u32(m_colours.hover));
        }
        else if ( (each.kind == DShown::sheet) &&
                  (each.resolved->kind == DRowKind::group) )
        {
            m_list->AddRectFilled(ImVec2(m_view_min.x,
                                         top),
                                  ImVec2(right,
                                         top + m_layout.row_h),
                                  to_u32(with_alpha(m_colours.hover,
                                                    channel(m_colours.hover,
                                                            3) *
                                                        0.6f)));
        }
    }

    return;
}

/*
DPainter::m_rules_for
  The display rules over a row of the sheet's, in order - those over its
groups too: what its cells are each asked of. None for any other row.
*/
std::vector<const DDisplayRule*> DPainter::m_rules_for(
    const DGridRow& _row
) const
{
    if ( (_row.kind != DShown::sheet) ||
         (m_grid.rules.empty()) )
    {
        return {};
    }

    std::vector<int>    lineage;
    const DResolvedRow* at = _row.resolved;

    while (at != nullptr)
    {
        lineage.push_back(at->id);
        at = m_model.res.find(at->parent);
    }

    return rules_over(m_grid,
                      lineage);
}

/*
DPainter::m_look_kind
  A probe row: the probe's value, in its colour, and its result previewed
where the operation acts on it. A usage row: nothing of its own. A row of
the sheet's: its bits and its colour, the bits it shares, a group's as a
union, the field a range or a value lives in, and its result previewed. A
row with no bits - a macro that takes arguments, one with no value, a row in
error - has its cells drawn empty, and what it is written over them once the
lines are drawn.
*/
bool DPainter::m_look_kind(
    const DGridRow& _row,
    DCellLook&      _look
)
{
    _look.colour = m_colours.accent;

    switch (_row.kind)
    {
        case DShown::add:
        case DShown::child:
            return false;

        case DShown::probe:
            _look.value = m_doc.probe;
            _look.value.trim(m_doc.width);
            _look.colour = m_colours.probe;
            _look.has    = true;

            if ( (m_model.ui.op_preview)     &&
                 (m_model.preview_valid)     &&
                 (m_model.ui.preview_shown)  &&
                 (m_model.preview.probe) )
            {
                _look.after = m_model.preview.probe_after;
                _look.ghost = true;
            }

            break;

        case DShown::usage:
            break;

        case DShown::sheet:
        {
            const DResolvedRow& r = *_row.resolved;

            _look.value     = r.bits;
            _look.has       = r.has_value;
            _look.colour    = set_colour(m_model,
                                         r);
            _look.overlap   = &r.overlap;
            _look.union_of  = (r.kind == DRowKind::group);
            _look.tint_low  = r.span_lsb;
            _look.tint_high = (r.span_width > 0)
                                  ? (r.span_lsb + r.span_width - 1)
                                  : -1;
            _look.ghost     = preview_after(m_model,
                                            r.id,
                                            _look.after);

            break;
        }
    }

    return true;
}

/*
DPainter::m_span_shown
  Whether a range's name, or a value's number, is written across its span -
where the display rules show names over at least half of it - and on a chip
of its colour, where they show that over at least half; a range so named
draws no plain fill, which would say nothing more.
*/
void DPainter::m_span_shown(
    const DGridRow& _row,
    DCellLook&      _look
)
{
    const DResolvedRow& r             = *_row.resolved;
    const int           high          = r.span_lsb + r.span_width - 1;
    int                 named_bits    = _look.plain.names ? r.span_width : 0;
    int                 coloured_bits = _look.plain.colour ? r.span_width : 0;

    // the rules over it, bit by bit
    if (!_look.ruled.empty())
    {
        named_bits    = 0;
        coloured_bits = 0;

        for (int bit = r.span_lsb; bit <= high; ++bit)
        {
            const DCellShows here = shown_at(m_grid,
                                             _look.ruled,
                                             bit,
                                             bit);

            named_bits    += here.names ? 1 : 0;
            coloured_bits += here.colour ? 1 : 0;
        }
    }

    _look.labelled   = (named_bits * 2 >= r.span_width);
    _look.plain_chip = ( (_look.colour == 0) ||
                         (coloured_bits * 2 < r.span_width) );

    return;
}

/*
DPainter::m_look_of
  What its cells show: the grid's own settings - a utility row keeps its
colour - and, in a row of the sheet's, the rules over it. A set cell is
filled in the row's colour - a group's fainter - or, for a row with no fill,
in the theme's text, faintly. A row with no bits writes no digits in its
cells: it has no zeros. The cells lie on the row's ground, and the empty
cells' boxes.
*/
bool DPainter::m_look_of(
    const DGridRow& _row,
    DCellLook&      _look
)
{
    if (!m_look_kind(_row,
                     _look))
    {
        return false;
    }

    _look.ruled        = m_rules_for(_row);
    _look.plain.digits = m_grid.show_digits;
    _look.plain.names  = m_grid.show_labels;
    _look.plain.colour = ( (_row.kind != DShown::sheet) ||
                           (m_grid.show_colours) );
    _look.fill         = to_u32(with_alpha(_look.colour,
                                           _look.union_of
                                               ? m_colours.set_alpha * 0.45f
                                               : m_colours.set_alpha));
    _look.plain_set    = faint(m_text_colour(),
                               _look.union_of ? PLAIN_SET * 0.6f
                                              : PLAIN_SET);
    _look.a_range      = ( (_row.kind == DShown::sheet)               &&
                           (_row.resolved->kind == DRowKind::symbol)  &&
                           (_row.resolved->def == DDefKind::range) );
    _look.blank        = m_text_row(_row);
    _look.plain_chip   = (_look.colour == 0);
    _look.under        = to_u32(with_alpha(_look.colour,
                                           m_colours.range_alpha));
    _look.ground       = m_row_ground(_row);
    _look.boxed        = m_grid.show_cell_boxes
                             ? composite(to_u32(m_colours.empty_cell),
                                         _look.ground)
                             : _look.ground;
    _look.inked        = m_text_colour();

    // a range or a value over more than one bit
    if ( (!_look.blank)                   &&
         (_row.kind == DShown::sheet)     &&
         (_row.resolved->span_width > 1)  &&
         ( (_row.resolved->def == DDefKind::range) ||
           (_row.resolved->def == DDefKind::field_value) ) )
    {
        m_span_shown(_row,
                     _look);
    }

    return true;
}

/*
DPainter::m_usage_cell
  The most claims on any of the column's bits: none empty, one in the
accent, more in the collision's colour, and the count written over it.
*/
void DPainter::m_usage_cell(
    const DGridRow& _row,
    const DColumn&  _each,
    ImVec2          _min,
    ImVec2          _max,
    ImU32           _ground
)
{
    const std::vector<int>& counted = m_usage_of(_row);
    const ImU32             empty   = to_u32(m_colours.empty_cell);
    int                     most    = 0;

    for (int b = _each.lsb; b <= _each.msb; ++b)
    {
        most = std::max(most,
                        (static_cast<std::size_t>(b) < counted.size())
                            ? counted[static_cast<std::size_t>(b)]
                            : 0);
    }

    const ImU32 heat =
        (most == 0) ? empty
      : (most == 1) ? to_u32(with_alpha(m_colours.accent,
                                        0.45f))
                    : to_u32(m_colours.collision);

    m_list->AddRectFilled(_min,
                          _max,
                          heat,
                          m_grid.show_cell_boxes ? m_grid.rounding : 0.0f);

    // claimed: how many times
    if (most > 0)
    {
        m_centred_text(_min,
                       _max,
                       format_dec(static_cast<DU64>(most)),
                       ink_on(composite(heat,
                                        _ground),
                              m_text_colour()));
    }

    return;
}

/*
DPainter::m_cell_fills
  The empty cell's box; the field's tint where the row's colour shows; the
fill of a set bit, in the row's colour, or plain - but for a range named
across its span; and a rectangle of cells picked out, highlighted even when
its cells are empty or the row has no fill - but for the cursor's cell,
left plain inside it, as Excel leaves its active cell. Each fill is counted
for grid_cells.
*/
ImU32 DPainter::m_cell_fills(
    std::size_t      _index,
    const DGridRow&  _row,
    const DCellLook& _look,
    const DColumn&   _each,
    ImVec2           _min,
    ImVec2           _max,
    bool             _tinted,
    bool             _set
)
{
    const float round   = m_grid.show_cell_boxes ? m_grid.rounding : 0.0f;
    const ImU32 picked  = to_u32(with_alpha(m_colours.selection,
                                            0.25f));
    ImU32       beneath = _look.boxed;

    if (m_grid.show_cell_boxes)
    {
        m_list->AddRectFilled(_min,
                              _max,
                              to_u32(m_colours.empty_cell),
                              round);
    }

    // the field's tint
    if ( (_tinted)                       &&
         (_each.lsb <= _look.tint_high)  &&
         (_each.msb >= _look.tint_low) )
    {
        m_list->AddRectFilled(_min,
                              _max,
                              _look.under,
                              round);
        beneath = composite(_look.under,
                            beneath);
    }

    // a set bit's fill
    if ( (_set) &&
         (_tinted) )
    {
        m_list->AddRectFilled(_min,
                              _max,
                              _look.fill,
                              round);
        beneath = composite(_look.fill,
                            beneath);
        ++m_painted[_index].coloured;
    }
    else if ( (_set) &&
              ( (!_look.a_range) ||
                (!_look.labelled) ) )
    {
        m_list->AddRectFilled(_min,
                              _max,
                              _look.plain_set,
                              round);
        beneath = composite(_look.plain_set,
                            beneath);
        ++m_painted[_index].plain;
    }

    const DUiState& ui          = m_model.ui;
    const bool      cursor_here = ( (_row.kind == DShown::sheet)            &&
                                    (ui.cursor_row == _row.resolved->id)    &&
                                    (active_row(m_model) == ui.cursor_row)  &&
                                    (ui.cursor_column >= _each.lsb)         &&
                                    (ui.cursor_column <= _each.msb) );

    // a rectangle of cells picked out
    if ( (_each.lsb <= m_model.ui.grid_rect_high)  &&
         (_each.msb >= m_model.ui.grid_rect_low)   &&
         (_row.kind == DShown::sheet)              &&
         (!cursor_here)                            &&
         (std::find(m_model.ui.grid_rect_rows.begin(),
                    m_model.ui.grid_rect_rows.end(),
                    _row.resolved->id) != m_model.ui.grid_rect_rows.end()) )
    {
        m_list->AddRectFilled(_min,
                              _max,
                              picked,
                              round);
        m_list->AddRect(_min,
                        _max,
                        to_u32(m_colours.accent),
                        round,
                        0,
                        1.2f);
        beneath = composite(picked,
                            beneath);
    }

    return beneath;
}

/*
DPainter::m_bit_cell
  Its fills first; then a collapsed or abbreviated column's digest of its
bits, or a cell's digit, in the ink that reads on the cell - a set bit's
full, a clear one's faded - the ink worked out again only for a ground it
was not last worked out for; then a shared bit outlined in the collision's
colour, and the previewed result outlined over the present value.
*/
void DPainter::m_bit_cell(
    std::size_t     _index,
    const DGridRow& _row,
    DCellLook&      _look,
    const DColumn&  _each,
    ImVec2          _min,
    ImVec2          _max
)
{
    const float      round   = m_grid.show_cell_boxes ? m_grid.rounding : 0.0f;
    const DWide      none;
    const DCellShows here    = _look.ruled.empty()
                                   ? _look.plain
                                   : shown_at(m_grid,
                                              _look.ruled,
                                              _each.lsb,
                                              _each.msb);
    const bool       set     = ( (_look.has) &&
                                 (any_in(_look.value,
                                         _each.lsb,
                                         _each.msb)) );
    const ImU32      beneath = m_cell_fills(_index,
                                            _row,
                                            _look,
                                            _each,
                                            _min,
                                            _max,
                                            ( (_look.colour != 0) &&
                                              (here.colour) ),
                                            set);

    // a digest, or a digit
    if ( (!_look.blank) &&
         ( (_each.collapsed)  ||
           (_each.unused)     ||
           (here.digits) ) )
    {
        if ( (!_look.inked_any) ||
             (_look.inked_on != beneath) )
        {
            _look.inked     = ink_on(beneath,
                                     m_text_colour());
            _look.inked_on  = beneath;
            _look.inked_any = true;
        }

        m_centred_text(_min,
                       _max,
                       ( (_each.collapsed) ||
                         (_each.unused) )
                           ? cell_text(m_model,
                                       _each,
                                       _look.has ? _look.value : none)
                           : std::string(set ? "1" : "0"),
                       set ? _look.inked : faint(_look.inked,
                                                 m_muted_alpha()));
        ++m_painted[_index].digits;
    }

    // a shared bit
    if ( (_look.overlap != nullptr) &&
         (any_in(*_look.overlap,
                 _each.lsb,
                 _each.msb)) )
    {
        m_list->AddRect(_min,
                        _max,
                        to_u32(m_colours.collision),
                        round,
                        0,
                        2.0f);
    }

    // the previewed result
    if ( (_look.ghost) &&
         (any_in(_look.after,
                 _each.lsb,
                 _each.msb)) )
    {
        m_list->AddRect(ImVec2(_min.x + 2.0f,
                               _min.y + 2.0f),
                        ImVec2(_max.x - 2.0f,
                               _max.y - 2.0f),
                        to_u32(m_colours.ghost),
                        round,
                        0,
                        2.0f);
    }

    return;
}

/*
DPainter::m_span_label
  Centred over the columns of its span in view: a range's name, as the grid
names rows, or a value's number, each cut to fit. The chip under it is the
row's colour over its cells - or, with no fill, the row's own ground, which
hides the cells' digits beneath the name without giving the row a colour it
does not have.
*/
void DPainter::m_span_label(
    const DGridRow&  _row,
    const DCellLook& _look,
    float            _top
)
{
    const DResolvedRow& r     = *_row.resolved;
    float               left  = 1.0e9f;
    float               right = -1.0e9f;
    const int           high  = r.span_lsb + r.span_width - 1;

    for (std::size_t i = m_first_column; i < m_last_column; ++i)
    {
        const DColumn& each = m_layout.columns[i];

        // a column of its span
        if ( (each.lsb <= high) &&
             (each.msb >= r.span_lsb) )
        {
            left  = std::min(left,
                             m_cells_x(each.x));
            right = std::max(right,
                             m_cells_x(each.x + each.w));
        }
    }

    const std::string named =
        (r.def == DDefKind::range)
            ? fit(m_grid.full_names ? r.full : r.local,
                  _row.source->short_name,
                  right - left - 8.0f)
            : fit(format_signed(r.number),
                  "",
                  right - left - 8.0f);

    // nothing to write, or nowhere
    if ( (named.empty()) ||
         (right <= left) )
    {
        return;
    }

    const ImVec2 size = ImGui::CalcTextSize(named.c_str());
    const ImVec2 at(std::floor((left + right - size.x) * 0.5f),
                    std::floor(_top + (m_layout.row_h - size.y) * 0.5f));
    const ImU32 cells = composite(_look.fill,
                                  composite(_look.under,
                                            _look.boxed));
    const ImU32 chip  = _look.plain_chip
                            ? _look.ground
                            : to_u32(with_alpha(_look.colour,
                                                LABEL_CHIP));
    const ImU32 seen  = _look.plain_chip ? _look.ground
                                         : composite(chip,
                                                     cells);

    m_list->AddRectFilled(ImVec2(at.x - 3.0f,
                                 at.y),
                          ImVec2(at.x + size.x + 3.0f,
                                 at.y + size.y),
                          chip,
                          3.0f);
    m_list->AddText(at,
                    ink_on(seen,
                           m_text_colour()),
                    named.c_str());

    return;
}

/*
DPainter::m_row_cells
  A cell's fill says whether its bit is set; a range's or a value's field is
tinted underneath, so a value's zeros still show where it lives. A row with
no fill draws its set bits plain - in the theme's text, faintly - but for
a range, whose bits are all set and say nothing its name does not. Each
cell of a sheet's row shows its digit and its colour as the grid's display
rules over it say: a cell with its colour hidden is drawn as a row with no
fill is. A shared
bit in an exclusive group is outlined in the collision colour, and a
previewed operation's result is outlined over the present value. A row
with no bits has its cells drawn empty and writes no digits; m_row_note
writes what it is over them.
*/
void DPainter::m_row_cells(
    std::size_t     _index,
    const DGridRow& _row
)
{
    const float top    = m_row_y(_index);
    const float bottom = top + m_layout.row_h;
    const float gap    = m_grid.show_cell_boxes ? (m_grid.cell_gap * 0.5f)
                                                : 0.0f;
    DCellLook   look;

    // the add row and a group's child row have no cells
    if (!m_look_of(_row,
                   look))
    {
        return;
    }

    for (std::size_t i = m_first_column; i < m_last_column; ++i)
    {
        const DColumn& each = m_layout.columns[i];
        const ImVec2  min(m_cells_x(each.x) + gap,
                          top + gap);
        const ImVec2  max(m_cells_x(each.x + each.w) - gap,
                          bottom - gap);

        // the usage row's counts, or a row's bits
        if (_row.kind == DShown::usage)
        {
            m_usage_cell(_row,
                         each,
                         min,
                         max,
                         look.ground);
        }
        else
        {
            m_bit_cell(_index,
                       _row,
                       look,
                       each,
                       min,
                       max);
        }
    }

    // a range's name, or a value's number, across its span
    if (look.labelled)
    {
        m_span_label(_row,
                     look,
                     top);
    }

    return;
}

/*
DPainter::m_row_note
  What a row with no bits writes over its empty cells: a macro, its
definition as the header writes it - name, parameters and body, each
placeholder a macro name - in the monospace font; a row in error, why.
It is centred in the cells in view, on a chip of the row's own ground that
covers the lines beneath it, in the ink that reads there.
*/
void DPainter::m_row_note(
    std::size_t     _index,
    const DGridRow& _row
)
{
    const DResolvedRow& r      = *_row.resolved;
    const bool          broken = !r.error.empty();
    std::string         note;

    if (broken)
    {
        note = "! " + r.error;
    }
    else
    {
        const bool        callable = function_like(*_row.source);
        const std::string body     = callable ? macro_body(m_model.res,
                                                           *_row.source,
                                                           nullptr)
                                   : r.expansion.empty()
                                       ? macro_body(m_model.res,
                                                    *_row.source,
                                                    nullptr)
                                       : r.expansion;
        const std::size_t first    = body.find('\n');

        note = r.full +
               (callable ? "(" + _row.source->params + ")" : std::string()) +
               " " + body.substr(0,
                                 first) +
               ((first != std::string::npos) ? " ..." : "");
    }

    m_noted[_index] = note;

    const float left  = std::max(m_cells_left,
                                 m_cells_x(0.0f));
    const float right = std::min(m_view_max.x,
                                 m_cells_x(m_layout.cells_w));
    const float top   = m_row_y(_index);

    if (right - left < 24.0f)
    {
        return;
    }

    if (!broken)
    {
        ImGui::PushFont(mono_font(),
                        0.0f);
    }

    const std::string shown = fit(note,
                                  "",
                                  right - left - 16.0f);
    const ImVec2      size  = ImGui::CalcTextSize(shown.c_str());
    const ImVec2      at(std::floor((left + right - size.x) * 0.5f),
                         std::floor(top + (m_layout.row_h - size.y) * 0.5f));
    const ImU32 chip = m_row_ground(_row);

    m_list->AddRectFilled(ImVec2(at.x - 5.0f,
                                 at.y - 1.0f),
                          ImVec2(at.x + size.x + 5.0f,
                                 at.y + size.y + 1.0f),
                          chip,
                          3.0f);
    m_list->AddText(at,
                    broken ? legible(m_colours.collision,
                                     chip,
                                     m_text_colour())
                           : ink_on(chip,
                                    m_text_colour()),
                    shown.c_str());

    if (!broken)
    {
        ImGui::PopFont();
    }

    return;
}

/**
 * @brief A group's arrow: down while it is open, right while it is closed.
 *
 * @param[in] _list    the draw list.
 * @param[in] _centre  where it is.
 * @param[in] _size    its half height.
 * @param[in] _open    whether the group is open.
 * @param[in] _ink     its ink.
 */
void
draw_arrow(
    ImDrawList* _list,
    ImVec2      _centre,
    float       _size,
    bool        _open,
    ImU32       _ink
)
{
    const float lean = _size * 0.6f;
    const float tip  = _size * 0.8f;

    if (_open)
    {
        _list->AddTriangleFilled(ImVec2(_centre.x - _size,
                                        _centre.y - lean),
                                 ImVec2(_centre.x + _size,
                                        _centre.y - lean),
                                 ImVec2(_centre.x,
                                        _centre.y + tip),
                                 _ink);
    }
    else
    {
        _list->AddTriangleFilled(ImVec2(_centre.x - lean,
                                        _centre.y - _size),
                                 ImVec2(_centre.x - lean,
                                        _centre.y + _size),
                                 ImVec2(_centre.x + tip,
                                        _centre.y),
                                 _ink);
    }

    return;
}

/*
DPainter::m_add_label
  The add row's "+", and beside it, faded until the mouse is on it, what a
press there does.
*/
void DPainter::m_add_label(
    float _text
)
{
    const float left = m_name_x() + 6.0f;

    const float       after = left + ImGui::CalcTextSize("+").x +
                              ADD_NEW_GAP * ui_scale();
    const std::string label = fit(ADD_NEW_LABEL,
                                  "",
                                  m_name_x() + m_layout.name_w - after - 6.0f);

    m_list->AddText(ImVec2(left,
                           _text),
                    m_text_colour(),
                    "+");
    m_list->AddText(ImVec2(after,
                           _text),
                    m_add_hot ? m_text_colour()
                              : faint(m_text_colour(),
                                      ADD_NEW_FADE),
                    label.c_str());

    return;
}

/*
DPainter::m_special_labels
  The probe's name in its colour, as it reads on the panel, and its value in
the monospace font; the usage row's label and how many bits are allocated,
faded.
*/
void DPainter::m_special_labels(
    const DGridRow& _row,
    float           _text
)
{
    if (_row.kind == DShown::probe)
    {
        if (m_layout.name_w > 0.0f)
        {
            const float at   = m_special_left(_row);
            const float room = m_name_x() + m_layout.name_w - at - 6.0f;

            m_list->AddText(ImVec2(at,
                                   _text),
                            legible(m_colours.probe,
                                    m_panel_colour(),
                                    m_text_colour()),
                            fit("probe",
                                "",
                                room).c_str());
        }

        if (m_layout.value_w > 0.0f)
        {
            ImGui::PushFont(mono_font(),
                            0.0f);
            m_list->AddText(ImVec2(m_value_x() + 4.0f,
                                   _text),
                            m_text_colour(),
                            fit(m_probe_text(),
                                "",
                                m_layout.value_w - 8.0f).c_str());
            ImGui::PopFont();
        }

        return;
    }

    if (m_layout.name_w > 0.0f)
    {
        const float at = m_special_left(_row);

        m_list->AddText(ImVec2(at,
                               _text),
                        m_muted_colour(),
                        fit(m_special_label(_row),
                            "",
                            m_name_x() + m_layout.name_w - at - 6.0f).c_str());
    }

    if (m_layout.value_w > 0.0f)
    {
        const std::string summary =
            format_dec(static_cast<DU64>(m_allocated_of(_row))) +
            " of " + format_dec(static_cast<DU64>(m_doc.width));

        m_list->AddText(ImVec2(m_value_x() + 4.0f,
                               _text),
                        m_muted_colour(),
                        summary.c_str());
    }

    return;
}

/*
DPainter::m_row_name
  The name - or, by value, the row's value, in the monospace font and the
ink the value column writes it in: as the header writes it, where the name
would be; every row's alike, lined up at the column's right, its low digits
kept. A symbol without a value keeps its name, faded; a row in error is
written in the collision's colour. What was written, and where it ended,
are kept for grid_written.
*/
void DPainter::m_row_name(
    std::size_t     _index,
    const DGridRow& _row,
    float           _x,
    float           _text,
    ImU32           _ink
)
{
    const DResolvedRow& r      = *_row.resolved;
    const float         room   = m_name_x() + m_layout.name_w - _x - 6.0f;
    const bool          valued = m_by_value(r);
    const bool          lined  = ( (valued) &&
                                   (m_shown_form() != DValueForm::written) );
    const bool          faded  = ( (!valued)                &&
                                   (m_grid.names_by_value)  &&
                                   (r.kind != DRowKind::group) );

    m_written[_index] = m_listed(r);

    if (valued)
    {
        ImGui::PushFont(mono_font(),
                        0.0f);
    }

    const std::string shown   =
        lined  ? fit_tail(m_written[_index],
                          room)
      : valued ? fit(m_written[_index],
                     "",
                     room)
               : fit(m_written[_index],
                     _row.source->short_name,
                     room);
    const float       wide_as = ImGui::CalcTextSize(shown.c_str()).x;
    const float       start   = lined ? (m_name_x() + m_layout.name_w - 6.0f -
                                         wide_as)
                                      : _x;

    m_list->AddText(ImVec2(start,
                           _text),
                    (!r.error.empty()) ? to_u32(m_colours.collision)
                    : faded            ? faint(_ink,
                                               m_muted_alpha())
                                       : _ink,
                    shown.c_str());
    m_written_end[_index] = start + wide_as;

    if (valued)
    {
        ImGui::PopFont();
    }

    return;
}

/*
DPainter::m_row_value
  In the monospace font, cut to the column, at its right; a group's faded.
*/
void DPainter::m_row_value(
    const DResolvedRow& _r,
    float               _text,
    ImU32               _ink
)
{
    ImGui::PushFont(mono_font(),
                    0.0f);

    const std::string fitted = fit(m_value_text(_r),
                                   "",
                                   m_layout.value_w - 8.0f);
    const ImVec2      size   = ImGui::CalcTextSize(fitted.c_str());

    m_list->AddText(ImVec2(m_value_x() + m_layout.value_w - size.x - 6.0f,
                           _text),
                    (_r.kind == DRowKind::group) ? faint(_ink,
                                                         m_muted_alpha())
                                                 : _ink,
                    fitted.c_str());
    ImGui::PopFont();

    return;
}

/*
DPainter::m_row_label
  The ink is the one that reads on the row: on a selected row, the sheet's own
selection colour may be dark in a light theme, or light in a dark one. Then a
group's arrow, the row's colour as a chip before the name, and the name, unless
a rename is being typed over it - or, by value, the row's value, in the
monospace font and the ink the value column writes it in, lined up at the
column's right, its low digits kept. A symbol without a value keeps its name,
faded.
*/
void DPainter::m_row_label(
    std::size_t     _index,
    const DGridRow& _row
)
{
    const float top  = m_row_y(_index);
    const float text = top + (m_layout.row_h -
                              ImGui::GetTextLineHeight()) * 0.5f;
    const float left = m_name_x() + 6.0f;

    // the "Add child..." field is an item of its own, drawn over the grid
    if (_row.kind == DShown::child)
    {
        return;
    }

    // the add row, the probe's and the usage row's
    if (_row.kind == DShown::add)
    {
        if (m_layout.name_w > 0.0f)
        {
            m_add_label(text);
        }

        return;
    }

    if ( (_row.kind == DShown::probe) ||
         (_row.kind == DShown::usage) )
    {
        m_special_labels(_row,
                         text);

        return;
    }

    const DResolvedRow& r      = *_row.resolved;
    const float         indent = left + static_cast<float>(r.depth) *
                                            ui_scale() * m_grid.indent;
    const float         x      = m_name_left(r);
    const float         chip   = ImGui::GetTextLineHeight() * 0.55f;

    // the ink that reads on the row: on a selected row, the sheet's own
    // selection colour may be dark in a light theme, or light in a dark one
    const ImU32 ink = ink_on(m_row_ground(_row),
                             m_text_colour());

    if (m_layout.name_w > 0.0f)
    {
        // a group's arrow
        if (can_contain(*_row.source))
        {
            const float size = ImGui::GetTextLineHeight() * 0.32f;

            draw_arrow(m_list,
                       ImVec2(indent + size,
                              top + m_layout.row_h * 0.5f),
                       size,
                       !_row.source->collapsed,
                       ink);
        }

        // the row's colour, as a chip before the name
        if ( (_row.source == nullptr) ||
             (!_row.source->transparent) )
        {
            m_list->AddRectFilled(ImVec2(x - chip - 6.0f,
                                         top + (m_layout.row_h - chip) * 0.5f),
                                  ImVec2(x - 6.0f,
                                         top + (m_layout.row_h + chip) * 0.5f),
                                  to_u32(r.colour),
                                  2.0f);
        }

        // the name, unless a rename is being typed over it
        if ( (m_model.ui.renaming != r.id) ||
             (!m_renaming_here()) )
        {
            m_row_name(_index,
                       _row,
                       x,
                       text,
                       ink);
        }
    }

    // the value, at the value column's right
    if ( (m_layout.value_w > 0.0f) &&
         (r.has_value) )
    {
        m_row_value(r,
                    text,
                    ink);
    }

    return;
}

/**
 * @brief One boundary's line between columns, from its kind's top down
 *        through each run of rows. A row with no bits has its cells, and what
 *        it writes over them is drawn after the lines, over them.
 *
 * @param[in] _list  the draw list.
 * @param[in] _runs  the runs of rows, top and bottom; the first from _from.
 * @param[in] _x     the boundary.
 * @param[in] _from  its kind's top.
 * @param[in] _spec  its line.
 */
void
run_line(
    ImDrawList*                                 _list,
    const std::vector<std::pair<float, float>>& _runs,
    float                                       _x,
    float                                       _from,
    const DLineSpec&                            _spec
)
{
    for (std::size_t i = 0; i < _runs.size(); ++i)
    {
        const float from = (i == 0) ? std::min(_from,
                                               _runs[i].second)
                                    : _runs[i].first;
        const float to   = _runs[i].second;

        // a run with room
        if (to > from)
        {
            draw_line(_list,
                      ImVec2(_x,
                             from),
                      ImVec2(_x,
                             to),
                      _spec);
        }
    }

    return;
}

/**
 * @brief The border around each run of rows, cut to the view's foot; the
 *        first run's from the rows' top.
 *
 * @param[in] _list  the draw list.
 * @param[in] _runs  the runs of rows, top and bottom.
 * @param[in] _low   the cells' left, and the rows' top.
 * @param[in] _high  where the cells end, and the view's foot.
 * @param[in] _spec  the border's line.
 */
void
border_lines(
    ImDrawList*                                 _list,
    const std::vector<std::pair<float, float>>& _runs,
    const ImVec2&                               _low,
    const ImVec2&                               _high,
    const DLineSpec&                            _spec
)
{
    for (std::size_t i = 0; i < _runs.size(); ++i)
    {
        const float from = (i == 0) ? _low.y : _runs[i].first;
        const ImVec2 min(_low.x,
                         from);
        const ImVec2 max(_high.x,
                         std::min(_runs[i].second,
                                  _high.y));

        // a run out of view
        if (max.y <= min.y)
        {
            continue;
        }

        draw_line(_list,
                  min,
                  ImVec2(max.x,
                         min.y),
                  _spec);
        draw_line(_list,
                  ImVec2(max.x,
                         min.y),
                  max,
                  _spec);
        draw_line(_list,
                  ImVec2(min.x,
                         max.y),
                  max,
                  _spec);
        draw_line(_list,
                  min,
                  ImVec2(min.x,
                         max.y),
                  _spec);
    }

    return;
}

/*
DPainter::m_lines
  Vertical lines first, at each boundary between two columns: a segment
edge, else a major line, else a minor one - one line per boundary, the most
important kind that is switched on. They run through every row: a row with
no bits has its cells like any other, and what it writes over them is
drawn after. They stop where the rows of the tree do, above the add row,
and start again at the first of the rows pinned at the bottom, wherever
those stand - unless the sheet has its lines run down the room between,
the add row's and the room's below. Then the horizontal lines between
rows, heavier above groups, and the border last, around each run of rows.
*/
void DPainter::m_lines()
{
    if (!m_grid.lines)
    {
        return;
    }

    const float top    = m_rows_top - m_layout.ruler_h;
    const float bottom = m_row_y(m_layout.rows.size());

    // the runs of rows the lines run down: every row, and the room between
    // them; or the rows of the tree, ending where the add row begins, and
    // the rows pinned at the bottom, wherever they stand
    std::vector<std::pair<float, float>> runs;

    if (m_grid.lines_past_rows)
    {
        runs.emplace_back(top,
                          bottom);
    }
    else
    {
        runs.emplace_back(top,
                          m_row_y(m_layout.tree_end));

        if (m_layout.pinned_bottom > 0)
        {
            runs.emplace_back(m_row_y(m_layout.rows.size() -
                                      m_layout.pinned_bottom),
                              bottom);
        }
    }

    const float right = std::max(m_cells_left,
                                 m_cells_x(m_layout.cells_w));

    m_vertical_lines(runs,
                     top);
    m_horizontal_lines(right);

    // the border, around each run of rows
    if (m_grid.border.show)
    {
        border_lines(m_list,
                     runs,
                     ImVec2(m_cells_x(0.0f),
                            m_rows_top),
                     ImVec2(right,
                            m_view_max.y),
                     m_grid.border);
    }

    return;
}

/*
DPainter::m_vertical_lines
  Each boundary between the columns shown: a segment's line from above the
band, a major one's from the ruler's top, a minor one's from the rows' -
each the heaviest its place has that the sheet shows.
*/
void DPainter::m_vertical_lines(
    const std::vector<std::pair<float, float>>& _runs,
    float                                       _top
)
{
    for (std::size_t i = std::max<std::size_t>(1, m_first_column);
         i < m_last_column;
         ++i)
    {
        const DColumn& left  = m_layout.columns[i - 1];
        const DColumn& right = m_layout.columns[i];
        const float    x     = m_cells_x(right.x);

        if ( (x < m_cells_left) ||
             (x > m_view_max.x) )
        {
            continue;
        }

        // the bits above the boundary start at its higher side's lowest
        const int  edge    = std::max(left.lsb,
                                      right.lsb);
        const bool segment = (left.segment != right.segment);
        const bool major   = ( (m_grid.major_every > 0) &&
                               ((edge % m_grid.major_every) == 0) );

        if ( (segment) &&
             (m_grid.segments.show) )
        {
            run_line(m_list,
                     _runs,
                     x,
                     _top - m_layout.band_h,
                     m_grid.segments);
        }
        else if ( (major) &&
                  (m_grid.major.show) )
        {
            run_line(m_list,
                     _runs,
                     x,
                     _top,
                     m_grid.major);
        }
        else if (m_grid.minor.show)
        {
            run_line(m_list,
                     _runs,
                     x,
                     m_rows_top,
                     m_grid.minor);
        }
    }

    return;
}

/*
DPainter::m_horizontal_lines
  Each line between two rows in view: a group's, above it, else a row's,
from the view's left to where the cells end.
*/
void DPainter::m_horizontal_lines(
    float _right
)
{
    for (std::size_t i = 1; i < m_layout.rows.size(); ++i)
    {
        const float y = m_row_y(i);

        if ( (y < m_rows_top) ||
             (y > m_view_max.y) )
        {
            continue;
        }

        const DGridRow& each  = m_layout.rows[i];
        const bool      group = ( (each.kind == DShown::sheet) &&
                                  (each.resolved->kind == DRowKind::group) );

        if ( (group) &&
             (m_grid.groups.show) )
        {
            draw_line(m_list,
                      ImVec2(m_view_min.x,
                             y),
                      ImVec2(_right,
                             y),
                      m_grid.groups);
        }
        else if (m_grid.rows.show)
        {
            draw_line(m_list,
                      ImVec2(m_view_min.x,
                             y),
                      ImVec2(_right,
                             y),
                      m_grid.rows);
        }
    }

    return;
}

/*
DPainter::m_place_buttons
  The buttons over the name column, in the band strip above its label: side
by side from where the label begins, each as wide as its words, and
centred in the strip. A narrower column takes shorter words, and one too
narrow for the shortest has no buttons. They stop short of the column's
edge by more than its reach, so a drag of the edge is never a press on
one. In the two longer sets the value button names the form values are
written in while the column lists them, and is as wide as the widest
form's name, so it stays under the mouse from one press to the next.
*/
void DPainter::m_place_buttons()
{
    m_buttons.clear();

    if ( (m_layout.name_w <= 0.0f) ||
         (m_layout.band_h <= 0.0f) )
    {
        return;
    }

    const float       scale = ui_scale();
    const float       pad   = BUTTON_PAD * scale;
    const float       gap   = std::max(1.0f,
                                       std::floor(scale));
    const float       left  = m_name_x() + 6.0f;
    const float       right = m_name_x() + m_layout.name_w -
                              std::max(6.0f,
                                       EDGE_REACH * scale + 2.0f);
    const char* const form  = (m_names_by() == 2)
                            ? FORM_LABELS[static_cast<std::size_t>(
                                  m_shown_form())]
                            : NAMES_BY[0][2];

    ImGui::PushFont(nullptr,
                    font_base() * BUTTON_TEXT);

    const float tall = std::floor(ImGui::GetTextLineHeight() +
                                  BUTTON_RISE * scale * 2.0f);
    const float top  = m_view_min.y +
                       std::floor((m_layout.band_h - tall) * 0.5f);

    // across
    //   how wide a button is for words.
    auto across = [pad](const char* _words)
    {
        return std::floor(ImGui::CalcTextSize(_words).x + pad * 2.0f);
    };

    for (std::size_t set = 0; set < 3; ++set)
    {
        const bool forms      = (set < 2);
        float      wide_as[3] = {};
        float      total      = gap * 2.0f;

        for (std::size_t i = 0; i < 3; ++i)
        {
            wide_as[i] = across(NAMES_BY[set][i]);
        }

        for (const char* each : FORM_LABELS)
        {
            wide_as[2] = forms ? std::max(wide_as[2],
                                          across(each))
                               : wide_as[2];
        }

        total += wide_as[0] + wide_as[1] + wide_as[2];

        if (left + total > right)
        {
            continue;
        }

        float x = left;

        for (std::size_t i = 0; i < 3; ++i)
        {
            m_buttons.push_back(DNameButton{
                ImVec2(x,
                       top),
                ImVec2(x + wide_as[i],
                       top + tall),
                ( (i == 2) &&
                  (forms) ) ? form : NAMES_BY[set][i] });
            x += wide_as[i] + gap;
        }

        break;
    }

    ImGui::PopFont();

    return;
}

/*
DPainter::m_name_buttons
  The buttons over the name column: one bar of three, rounded at its ends.
The one chosen is filled with the accent and written in the ink that reads
on it; the others are fields, their words faded until the mouse is on one.
*/
void DPainter::m_name_buttons()
{
    if (m_buttons.empty())
    {
        return;
    }

    const int   chosen = m_names_by();
    const float round  = std::min(ImGui::GetStyle().FrameRounding,
                                  (m_buttons.front().max.y -
                                   m_buttons.front().min.y) * 0.5f);

    ImGui::PushFont(nullptr,
                    font_base() * BUTTON_TEXT);

    for (std::size_t i = 0; i < m_buttons.size(); ++i)
    {
        const DNameButton& each     = m_buttons[i];
        const bool         on       = (static_cast<int>(i) == chosen);
        const bool         hot      = (static_cast<int>(i) == m_button_hot);
        const ImU32        fill     = ImGui::GetColorU32(
                                          on  ? ImGuiCol_ButtonActive
                                        : hot ? ImGuiCol_FrameBgHovered
                                              : ImGuiCol_FrameBg);
        const ImU32        ink      = ink_on(composite(fill,
                                                       m_panel_colour()),
                                             m_text_colour());
        const ImDrawFlags  round_at =
            (i == 0)                  ? ImDrawFlags_RoundCornersLeft
          : (i + 1 == m_buttons.size()) ? ImDrawFlags_RoundCornersRight
                                        : ImDrawFlags_RoundCornersNone;

        m_list->AddRectFilled(each.min,
                              each.max,
                              fill,
                              round,
                              round_at);
        m_centred_text(each.min,
                       each.max,
                       each.label,
                       ( (on) ||
                         (hot) ) ? ink : faint(ink,
                                               BUTTON_FADE));
    }

    ImGui::PopFont();

    return;
}

/*
DPainter::m_header_bands
  From the start of the first band in view: each run of columns with one
segment, tinted in its colour - fainter for a segment the sheet does not
name - and its name, unless a rename is being typed over it, in the ink that
reads on the band: a segment's colour is the sheet's.
*/
void DPainter::m_header_bands(
    float _top
)
{
    std::size_t start = m_first_column;

    while ( (start > 0)                             &&
            (start < m_layout.columns.size())       &&
            (m_layout.columns[start].segment >= 0)  &&
            (m_layout.columns[start - 1].segment ==
             m_layout.columns[start].segment) )
    {
        --start;
    }

    for (std::size_t i = start; i < m_last_column; )
    {
        const int   which = m_layout.columns[i].segment;
        std::size_t end   = i;

        while ( (end < m_layout.columns.size()) &&
                (m_layout.columns[end].segment == which) )
        {
            ++end;
        }

        if (which >= 0)
        {
            const DBand& each = m_band_at(which);
            const DRgba  tone = (each.colour != 0) ? each.colour
                                                   : m_colours.accent;
            const ImVec2 min(m_cells_x(m_layout.columns[i].x) + 1.0f,
                             _top + 2.0f);
            const ImVec2 max(m_cells_x(m_layout.columns[end - 1].x +
                                       m_layout.columns[end - 1].w) - 1.0f,
                             _top + m_layout.band_h - 2.0f);

            const ImU32 tint = to_u32(with_alpha(tone,
                                                 each.user >= 0 ? 0.40f
                                                                : 0.16f));

            m_list->AddRectFilled(min,
                                  max,
                                  tint,
                                  4.0f);

            // its name, unless a rename is being typed over it, in the ink
            // that reads on the band: a segment's colour is the sheet's
            if ( (!m_renaming_here())  ||
                 (each.user < 0)       ||
                 (each.user != m_model.ui.renaming_segment) )
            {
                const std::string label =
                    (each.collapsed ? "+ " : "") +
                    fit(each.name,
                        "",
                        max.x - min.x - 16.0f);
                const ImU32       under = composite(tint,
                                                    m_panel_colour());

                m_centred_text(min,
                               max,
                               label,
                               ink_on(under,
                                      m_text_colour()));
            }
        }

        i = end;
    }

    return;
}

/*
DPainter::m_header_ruler
  Numbers wider than a cell - a wide sheet's - are thinned to every second,
fourth, ... bit, so they never run together; a collapsed or unused column
gives its run's span, cut to its width. The column under the mouse is lit,
and so is the boundary a drag sizes the cells by.
*/
void DPainter::m_header_ruler(
    float _top
)
{
    const float rtop  = _top;
    int         every = std::max(1,
                                 m_grid.index_every);

    // numbers wider than a cell - a wide sheet's - are thinned to
    // every second, fourth, ... bit, so they never run together
    ImGui::PushFont(nullptr,
                    font_base() * 0.82f);

    const float widest =
        ImGui::CalcTextSize(format_dec(static_cast<DU64>(
                                std::max(bit_label(m_doc,
                                                   0),
                                         bit_label(m_doc,
                                                   m_doc.width - 1))))
                                .c_str()).x + 6.0f;

    ImGui::PopFont();

    while ( (m_layout.cell_w > 0.0f)                                &&
            (widest > m_layout.cell_w * static_cast<float>(every))  &&
            (every < 4096) )
    {
        every *= 2;
    }

    for (std::size_t i = m_first_column; i < m_last_column; ++i)
    {
        const DColumn& each = m_layout.columns[i];
        const ImVec2  min(m_cells_x(each.x),
                          rtop);
        const ImVec2  max(m_cells_x(each.x + each.w),
                          rtop + m_layout.ruler_h);

        const bool hovered = ( (m_model.ui.hover_bit >= each.lsb) &&
                               (m_model.ui.hover_bit <= each.msb) );

        if (hovered)
        {
            m_list->AddRectFilled(min,
                                  max,
                                  to_u32(m_colours.hover),
                                  3.0f);
        }

        std::string label;

        if ( (each.collapsed) ||
             (each.unused) )
        {
            label = format_dec(static_cast<DU64>(
                        bit_label(m_doc,
                                  m_doc.msb_left ? each.msb
                                                 : each.lsb))) +
                    ":" +
                    format_dec(static_cast<DU64>(
                        bit_label(m_doc,
                                  m_doc.msb_left ? each.lsb
                                                 : each.msb)));
            label = fit(label,
                        "",
                        each.w - 2.0f);
        }
        else if ((bit_label(m_doc,
                            each.lsb) % every) == 0)
        {
            label = format_dec(static_cast<DU64>(bit_label(m_doc,
                                                           each.lsb)));
        }

        ImGui::PushFont(nullptr,
                        font_base() * 0.82f);
        m_centred_text(min,
                       max,
                       label,
                       hovered ? m_text_colour() : m_muted_colour());
        ImGui::PopFont();
    }

    // the boundary a drag sizes the cells by, lit
    const DWidening& widen = the_widening();
    const int        lit   = widen.active ? widen.boundary : m_boundary_hot;

    if ( (lit >= 0) &&
         (static_cast<std::size_t>(lit) < m_layout.columns.size()) )
    {
        const DColumn& each = m_column_at(lit);
        const float    x    = m_cells_x(each.x + each.w);

        m_list->AddLine(ImVec2(x,
                               rtop),
                        ImVec2(x,
                               rtop + m_layout.ruler_h),
                        ImGui::GetColorU32(widen.active
                                               ? ImGuiCol_SeparatorActive
                                               : ImGuiCol_SeparatorHovered),
                        2.0f);
    }

    return;
}

/*
DPainter::m_header_corner
  Over the name column, "symbol" at the foot of the heading and, sorted, an
arrow at the column's right end - up for first to last, down for the last
first - with the key where there is room; over the value column, "value".
*/
void DPainter::m_header_corner(
    float _top
)
{
    const float pinned = m_layout.name_w + m_layout.value_w;

    m_list->AddRectFilled(m_view_min,
                          ImVec2(m_view_min.x + pinned,
                                 _top + m_layout.header_h),
                          ImGui::GetColorU32(ImGuiCol_ChildBg));

    if (m_layout.name_w > 0.0f)
    {
        const float line = ImGui::GetTextLineHeight();
        const float base = _top + m_layout.header_h - line - 3.0f;

        m_list->AddText(ImVec2(m_name_x() + 6.0f,
                               base),
                        m_muted_colour(),
                        "symbol");

        // sorted: an arrow at the column's right end, up for first to last
        // and down for the last first, and the key, where there is room
        if (m_grid.sort_by != DSortKey::sheet)
        {
            const char* const key   = SORT_WORDS[static_cast<std::size_t>(
                                          m_grid.sort_by)];
            const float       word  = ImGui::CalcTextSize(key).x;
            const float       arrow = line * 0.55f;
            const float       right = m_name_x() + m_layout.name_w - 8.0f;
            const float       room  = m_layout.name_w -
                                      ImGui::CalcTextSize("symbol").x -
                                      arrow - 24.0f;
            const bool        wrote = (word <= room);
            const float       x     = wrote ? (right - word - arrow - 4.0f)
                                            : (right - arrow);
            const float       mid   = base + line * 0.5f;
            const ImU32       ink   = m_text_colour();

            if (m_grid.sort_descending)
            {
                m_list->AddTriangleFilled(ImVec2(x,
                                                 mid - arrow * 0.4f),
                                          ImVec2(x + arrow,
                                                 mid - arrow * 0.4f),
                                          ImVec2(x + arrow * 0.5f,
                                                 mid + arrow * 0.45f),
                                          ink);
            }
            else
            {
                m_list->AddTriangleFilled(ImVec2(x,
                                                 mid + arrow * 0.4f),
                                          ImVec2(x + arrow,
                                                 mid + arrow * 0.4f),
                                          ImVec2(x + arrow * 0.5f,
                                                 mid - arrow * 0.45f),
                                          ink);
            }

            if (wrote)
            {
                m_list->AddText(ImVec2(x + arrow + 4.0f,
                                       base),
                                m_muted_colour(),
                                key);
            }
        }
    }

    if (m_layout.value_w > 0.0f)
    {
        m_list->AddText(ImVec2(m_value_x() + 4.0f,
                               _top + m_layout.header_h -
                                   ImGui::GetTextLineHeight() - 3.0f),
                        m_muted_colour(),
                        "value");
    }

    return;
}

/*
DPainter::m_pinned_edge
  Lit while it is dragged, or while the mouse is on it and nothing is being
sized.
*/
void DPainter::m_pinned_edge(
    int   _which,
    float _x
)
{
    const DResize&   sizing  = the_resize();
    const DWidening& widen   = the_widening();
    const bool       dragged = ( (sizing.active) &&
                                 (sizing.column == ((_which == 2) ? "value"
                                                                  : "name")) );
    const bool       lit     = ( (dragged) ||
                                 ( (m_edge_hot == _which)  &&
                                   (!sizing.active)        &&
                                   (!widen.active) ) );

    m_list->AddLine(ImVec2(_x,
                           m_view_min.y),
                    ImVec2(_x,
                           m_view_max.y),
                    ImGui::GetColorU32(dragged ? ImGuiCol_SeparatorActive
                                   : lit     ? ImGuiCol_SeparatorHovered
                                             : ImGuiCol_Separator),
                    lit ? 2.0f : 1.0f);

    return;
}

/*
DPainter::m_header
  The heading is pinned: it covers the rows scrolled beneath it. The bands come
first, each run of columns with one segment, from the first in view; then the
ruler, its numbers thinned to every second, fourth, ... bit where they are wider
than a cell, so they never run together; then the corner over both pinned parts,
with the sort's arrow and key where there is room, the buttons above it, and the
pinned columns' edges, lit while the mouse is on one or drags it.
*/
void DPainter::m_header()
{
    const float top = m_view_min.y;

    // the heading is pinned: it covers the rows scrolled beneath it
    m_list->AddRectFilled(ImVec2(m_view_min.x,
                                 top),
                          ImVec2(m_view_max.x,
                                 top + m_layout.header_h),
                          ImGui::GetColorU32(ImGuiCol_ChildBg));
    m_header_bands(top);

    // the ruler: bit numbers, or a run's span
    if (m_grid.show_indices)
    {
        m_header_ruler(top + m_layout.band_h);
    }

    // the corner, over both pinned parts; above it, the buttons that choose
    // what the column lists rows by
    m_header_corner(top);
    m_name_buttons();

    // the edges a drag resizes
    if (m_layout.name_w > 0.0f)
    {
        m_pinned_edge(1,
                      m_name_x() + m_layout.name_w);
    }

    if (m_layout.value_w > 0.0f)
    {
        m_pinned_edge(2,
                      m_value_x() + m_layout.value_w);
    }

    return;
}

/*
DPainter::m_tooltip
  Who claims the bit under the mouse, and what it holds; a macro's value its C
type and its expansion.
*/
void DPainter::m_tooltip(
    const DGridRow& _row,
    const DColumn&  _column
)
{
    std::string text;

    if ( (_column.collapsed) ||
         (_column.unused) )
    {
        text = "bits " +
               format_dec(static_cast<DU64>(bit_label(m_doc,
                                                      _column.lsb))) +
               ".." +
               format_dec(static_cast<DU64>(bit_label(m_doc,
                                                      _column.msb))) +
               (_column.unused ? " -- unused, abbreviated"
                               : " -- a collapsed segment");
    }
    else
    {
        const int bit = _column.lsb;

        text = "bit " + format_dec(static_cast<DU64>(bit_label(m_doc,
                                                               bit))) +
               "  (byte " +
               format_dec(static_cast<DU64>(byte_label(m_doc,
                                                       bit))) + ")";

        // who claims this bit
        std::string claims;

        for (const DResolvedRow& each : m_model.res.rows)
        {
            if ( (each.kind == DRowKind::symbol)    &&
                 (each.has_value)                   &&
                 ( (each.def == DDefKind::bit) ||
                   (each.def == DDefKind::range) )  &&
                 (each.bits.test(bit)) )
            {
                claims += (claims.empty() ? "" : ", ") + each.full;
            }
        }

        if (!claims.empty())
        {
            text += "\nallocated to " + claims;
        }
    }

    if ( (_row.kind == DShown::sheet) &&
         (_row.resolved->has_value) )
    {
        const DResolvedRow& r = *_row.resolved;

        text += "\n" + r.full + " = " +
                (is_wide(m_doc.width)
                     ? runs_text(r.bits,
                                 6)
                     : "0x" + group_digits(format_hex(r.value,
                                                      (m_doc.width + 3) / 4,
                                                      true),
                                           2));

        // a macro's value has a C type, and an expansion
        if (!r.ctype.empty())
        {
            text += "  (" + r.ctype + ")";
        }

        if (!r.expansion.empty())
        {
            text += "\nexpands to " +
                    ( (r.expansion.size() > 96)
                          ? r.expansion.substr(0,
                                               94) + ".."
                          : r.expansion );
        }
    }

    ImGui::SetTooltip("%s",
                      text.c_str());

    return;
}

/*
DPainter::m_definition
  What a row is, in a line: a bit's number, a range's bits, a value's number
and field, a literal, an expression or a macro.
*/
std::string DPainter::m_definition(
    const DResolvedRow& _row
) const
{
    if (_row.kind == DRowKind::group)
    {
        return "a group of " + format_dec(static_cast<DU64>(_row.children)) +
               ((_row.children == 1) ? " row" : " rows");
    }

    const DRow* source = find_row(m_doc,
                                  _row.id);
    const int   low    = _row.span_lsb;
    const int   high   = _row.span_lsb + _row.span_width - 1;

    // bits
    //   a span by the sheet's numbering, high first.
    auto bits = [this, low, high]()
    {
        return (low == high)
                   ? "bit " + format_dec(static_cast<DU64>(
                                  bit_label(m_doc,
                                            low)))
                   : "bits " + format_dec(static_cast<DU64>(
                                   bit_label(m_doc,
                                             high))) + ".." +
                         format_dec(static_cast<DU64>(bit_label(m_doc,
                                                                low))) +
                         " (" + format_dec(static_cast<DU64>(high - low + 1)) +
                         " bits)";
    };

    switch (_row.def)
    {
        case DDefKind::bit:
            return (low >= 0) ? "a bit: " + bits() : "a bit";

        case DDefKind::range:
            return (low >= 0) ? "a range: " + bits() : "a range";

        case DDefKind::field_value:
        {
            const DResolvedRow* field = m_model.res.find(_row.field);

            return "the value " + format_signed(_row.number) + " in " +
                   ((field != nullptr) ? field->full : bits());
        }

        case DDefKind::literal:
            return _row.negative ? "a literal, negative" : "a literal";

        case DDefKind::expression:
            return "an expression: " +
                   ((source != nullptr) ? source->expr : std::string());

        case DDefKind::macro:
            return "a macro" +
                   ( ( (source != nullptr) &&
                       ( (source->callable) ||
                         (!source->params.empty()) ) )
                         ? "(" + source->params + ")"
                         : std::string() ) +
                   ( _row.ctype.empty() ? std::string()
                                        : ", " + _row.ctype );
    }

    return std::string();
}

/**
 * @brief The value column's tooltip, in the monospace font: a wide sheet's set
 *        of bits - how many, where, and in hex, 128 bits a line - or a value
 *        in every base; then what its macro expands to.
 *
 * @param[in] _row    the row, with a value.
 * @param[in] _width  the sheet's width.
 */
void
value_tooltip(
    const DResolvedRow& _row,
    int                 _width
)
{
    ImGui::BeginTooltip();
    ImGui::PushFont(mono_font(),
                    0.0f);

    if (is_wide(_width))
    {
        // a set of bits: how many, where, and in hex, 128 bits a line
        const std::string hex  = format_hex(_row.bits,
                                            0,
                                            true);
        const std::size_t line = 32;

        ImGui::Text("%d of %d bits set",
                    _row.bits.count(),
                    _width);
        ImGui::TextUnformatted(runs_text(_row.bits,
                                         8).c_str());

        for (std::size_t at = 0; at < hex.size(); at += line)
        {
            ImGui::TextUnformatted(
                group_digits(hex.substr(at,
                                        line),
                             2).c_str());

            if (at >= line * 15)
            {
                ImGui::TextUnformatted("...");

                break;
            }
        }
    }
    else
    {
        // the value in every base
        const DU64 value = _row.value & width_mask(_width);

        ImGui::Text("hex      0x%s",
                    group_digits(format_hex(value,
                                            (_width + 3) / 4,
                                            true),
                                 2).c_str());
        ImGui::Text("unsigned %s",
                    format_dec(value).c_str());

        if ((value >> (_width - 1)) & 1u)
        {
            ImGui::Text("signed   %s",
                        format_signed(sign_extend(value,
                                                  _width)).c_str());
        }

        ImGui::Text("binary   %s",
                    format_bin(value,
                               _width,
                               8,
                               ' ').c_str());
    }

    ImGui::PopFont();

    if (!_row.expansion.empty())
    {
        ImGui::TextUnformatted(("expands to " +
                                ( (_row.expansion.size() > 96)
                                      ? _row.expansion.substr(0,
                                                              94) + ".."
                                      : _row.expansion )).c_str());
    }

    ImGui::EndTooltip();

    return;
}

/*
DPainter::m_pinned_tooltip
  The name column's tooltip, once the mouse rests on a name: the macro name
in full, what the row is, and its brief; the value column's, the value in
every base, in the monospace font. The probe and the usage rows say what
they are.
*/
void DPainter::m_pinned_tooltip(
    const DGridRow& _row,
    const DSpot&    _under
)
{
    const int  index = _under.row;
    const long key   = 1000000L + static_cast<long>(index) * 2L +
                       (_under.name ? 0L : 1L);

    if (!rested(key))
    {
        return;
    }

    if (_row.kind == DShown::probe)
    {
        ImGui::SetTooltip("the probe: a scratch value, %s\n"
                          "click its cells to flip bits; the operations "
                          "act on it when asked\n"
                          "drag it by its name among the rows; right-click "
                          "to pin it or add another",
                          m_probe_text().c_str());

        return;
    }

    if (_row.kind == DShown::add)
    {
        ImGui::SetTooltip("Add a new symbol or show the utility rows");

        return;
    }

    if (_row.kind == DShown::child)
    {
        ImGui::SetTooltip("type a name and press Enter: a bit of that name "
                          "in %s, at the next bit free there",
                          _row.resolved->full.c_str());

        return;
    }

    if (_row.kind == DShown::usage)
    {
        const DResolvedRow* scope = (_row.scope != 0)
                                        ? m_model.res.find(_row.scope)
                                        : nullptr;

        ImGui::SetTooltip("usage: how many symbols %s allocate each bit -- "
                          "more than one in an exclusive group collides\n"
                          "drag it by its name among the rows -- in a group, "
                          "it counts the group's; right-click to pin it or "
                          "add another",
                          (scope != nullptr) ? ("in " + scope->full).c_str()
                                             : "in the sheet");

        return;
    }

    const DResolvedRow& r = *_row.resolved;

    if (_under.name)
    {
        std::string text = r.full.empty() ? m_shown_name(r) : r.full;

        text += "\n" + m_definition(r);

        if ( (_row.source != nullptr) &&
             (!_row.source->note.empty()) )
        {
            text += "\n\"" + _row.source->note + "\"";
        }

        if (!r.error.empty())
        {
            text += "\n" + r.error;
        }

        ImGui::SetTooltip("%s",
                          text.c_str());

        return;
    }

    if (r.has_value)
    {
        value_tooltip(r,
                      m_doc.width);
    }

    return;
}

/**
 * @brief A run of bits, by a sheet's numbering, high first, and how many.
 *
 * @param[in] _doc   the sheet.
 * @param[in] _low   the run's lowest bit.
 * @param[in] _high  its highest.
 * @return the words.
 */
std::string
bits_span(
    const DSheet& _doc,
    int           _low,
    int           _high
)
{
    return "bits " +
           format_dec(static_cast<DU64>(bit_label(_doc,
                                                  _high))) + ".." +
           format_dec(static_cast<DU64>(bit_label(_doc,
                                                  _low))) + " (" +
           format_dec(static_cast<DU64>(_high - _low + 1)) + " bits)";
}

/**
 * @brief A place in the ruler's tooltip: the bit below it and its byte - or
 *        the run of bits a collapsed or unused column holds - and how the
 *        cells are sized.
 *
 * @param[in] _doc   the sheet.
 * @param[in] _each  the column.
 * @return the words.
 */
std::string
ruler_tip(
    const DSheet&  _doc,
    const DColumn& _each
)
{
    std::string text;

    // a run of bits in one column
    if ( (_each.collapsed) ||
         (_each.unused) )
    {
        text = bits_span(_doc,
                         _each.lsb,
                         _each.msb) +
               (_each.unused ? "\nunused, and abbreviated to one column"
                             : "\na collapsed segment");
    }
    else
    {
        text = "bit " + format_dec(static_cast<DU64>(bit_label(_doc,
                                                               _each.lsb))) +
               ", in byte " +
               format_dec(static_cast<DU64>(byte_label(_doc,
                                                       _each.lsb)));
    }

    text += "\ndrag a boundary to size every cell; double-click one to "
            "put them back";

    return text;
}

/*
DPainter::m_heading_tooltip
  A band's tooltip says which bits it holds and what a click does to it; a
place in the ruler, the bit or the run of bits below it - whose number
the ruler may have had no room to write - and how the cells are sized; a
button over the name column, what it lists the rows by.
*/
void DPainter::m_heading_tooltip(
    const DSpot& _under,
    ImVec2       _mouse
)
{
    const int at = (_under.names) ? -1
                                  : column_at(m_layout,
                                              _mouse.x - m_cells_x(0.0f));

    // a button over the name column: what it lists the rows by - and, the
    // value button, how it writes values
    if (_under.by >= 0)
    {
        if (rested(2000001L + static_cast<long>(_under.by)))
        {
            const std::string tip =
                (_under.by < 2) ? std::string(NAMES_BY_TIPS[
                                      static_cast<std::size_t>(_under.by)])
                                : m_value_tip();

            ImGui::SetTooltip("%s",
                              tip.c_str());
        }

        return;
    }

    if ( (_under.names) &&
         ( (_under.ruler)  ||
           (_under.band)   ||
           (_under.header) ) )
    {
        if (rested(2000000L))
        {
            const std::string order =
                (m_grid.sort_by == DSortKey::sheet)
                    ? std::string("the rows in the sheet's own order")
                    : std::string("each group's rows sorted by ") +
                          SORT_WORDS[static_cast<std::size_t>(m_grid.sort_by)] +
                          (m_grid.sort_descending ? ", the last first"
                                                  : "");

            ImGui::SetTooltip("%s.\nright-click to sort them otherwise, "
                              "or to choose the columns; drag a column's "
                              "right edge to size it, and double-click the "
                              "edge to fit it to its text",
                              order.c_str());
        }

        return;
    }

    if (at < 0)
    {
        (void)rested(-1);

        return;
    }

    const DColumn& each = m_column_at(at);
    const long     key  = 3000000L + static_cast<long>(at) * 2L +
                          (_under.band ? 0L : 1L);

    if (!rested(key))
    {
        return;
    }

    // a band
    if ( (_under.band) &&
         (each.segment >= 0) )
    {
        const DBand& owner = m_band_at(each.segment);
        std::string  text  = (owner.name.empty() ? std::string("a segment")
                                                 : owner.name) +
                             ": " + bits_span(m_doc,
                                              owner.lsb,
                                              owner.msb);

        text += owner.collapsed
                    ? "\ncollapsed to one column: click to expand it"
                    : "\nclick to collapse it to one column";
        text += (owner.user >= 0)
                    ? "; double-click to rename it; right-click for more"
                    : "; double-click to name it as a segment of its own";

        ImGui::SetTooltip("%s",
                          text.c_str());

        return;
    }

    ImGui::SetTooltip("%s",
                      ruler_tip(m_doc,
                                each).c_str());

    return;
}

/*
DPainter::m_interact
  One invisible button covers the content, and the view where the content
is smaller, so ImGui's own idea of hovered, pressed and dragged applies to
the grid as to any widget - and a press beside the content, after a band
collapsed from under the mouse, still lands on the grid. What the button
reports is read once, before anything else is drawn. While a rename is
typed in the grid, the button lets the field drawn after it lie over it.
*/
void DPainter::m_interact()
{
    ImGui::SetCursorScreenPos(m_origin);

    const ImVec2 room = ImGui::GetContentRegionAvail();

    // a field drawn after the button - a rename's, or the "Add child..."
    // row's - lies over it
    const bool child = std::any_of(m_layout.rows.begin(),
                                   m_layout.rows.end(),
                                   [](const DGridRow& _row)
                                   {
                                       return (_row.kind == DShown::child);
                                   });

    if ( (m_renaming_here()) ||
         (child) )
    {
        ImGui::SetNextItemAllowOverlap();
    }

    // as wide as the columns, and a margin when they overflow the view;
    // columns laid out to fill it fit it exactly, and scroll no way
    const float wide = m_layout.name_w + m_layout.value_w + m_layout.cells_w;

    ImGui::InvisibleButton("##grid",
                           ImVec2(std::max({ 1.0f,
                                             room.x,
                                             (wide <= m_layout.room + 0.5f)
                                                 ? wide
                                                 : wide + 8.0f }),
                                  std::max({ 1.0f,
                                             room.y,
                                             m_layout.header_h +
                                                 static_cast<float>(
                                                     m_layout.rows.size()) *
                                                     m_layout.row_h + 8.0f })));

    m_over    = ImGui::IsItemHovered();
    m_pressed = ImGui::IsItemActivated();
    m_held    = ImGui::IsItemActive();
    m_twice   = ( (m_pressed) &&
                  (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) );

    m_row_drag();
    m_respond();
    m_keys();
    m_rename_field();
    m_child_field();

    return;
}

/*
DPainter::m_drag_sources
  A press on a row's name - past the arrow, on the chip or the name, for a
row of the sheet's - takes the row up; a release lets it go. While it is
held it carries its id, as the tree's rows do, or a special row's id among
the special rows.
*/
void DPainter::m_drag_sources(
    ImVec2 _mouse
)
{
    int& named   = the_named();
    int& carried = the_special();

    if (m_pressed)
    {
        const DSpot under = m_at(_mouse);

        named   = 0;
        carried = 0;

        if ( (under.row >= 0)   &&
             (under.name)       &&
             (under.edge == 0)  &&
             (under.by < 0) )
        {
            const DGridRow& each =
                m_row_at(under.row);

            // past the arrow, on the chip or the name
            if ( (each.kind == DShown::sheet) &&
                 (_mouse.x >= m_name_left(*each.resolved) -
                                 ImGui::GetTextLineHeight() * 0.55f - 6.0f) )
            {
                named = each.resolved->id;
            }
            else if ( ( (each.kind == DShown::probe) ||
                        (each.kind == DShown::usage) ) &&
                      (each.special != nullptr) )
            {
                carried = each.special->id;
            }
        }
    }

    if (!m_held)
    {
        named   = 0;
        carried = 0;
    }

    if ( (carried != 0) &&
         (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) )
    {
        const long         value = carried;
        const DSpecialRow* one   = find_special(m_grid,
                                                carried);

        ImGui::SetDragDropPayload(SPECIAL_DRAG,
                                  &value,
                                  sizeof(value));
        ImGui::TextUnformatted( ( (one != nullptr) &&
                                  (one->kind == DSpecialKind::usage) )
                                    ? "allocated"
                                    : "probe");
        ImGui::EndDragDropSource();
    }

    if ( (named != 0) &&
         (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) )
    {
        const long          value = named;
        const DResolvedRow* shown = m_model.res.find(named);

        ImGui::SetDragDropPayload(ROW_DRAG,
                                  &value,
                                  sizeof(value));
        ImGui::TextUnformatted((shown != nullptr) ? shown->full.c_str()
                                                  : "?");
        ImGui::EndDragDropSource();
    }

    return;
}

/*
DPainter::m_drop_row
  Dropped on a group's or a range's name, a row goes into it, at the end -
the name outlined; on a symbol's, just before it, in its group - a line
above it, across the grid. A row is not dropped on itself.
*/
void DPainter::m_drop_row(
    const ImGuiPayload* _payload,
    const DSpot&        _under
)
{
    const DGridRow& each = m_row_at(_under.row);

    if (each.kind == DShown::sheet)
    {
        const long  dragged = *static_cast<const long*>(_payload->Data);
        const float top     = m_row_y(static_cast<std::size_t>(_under.row));
        const ImU32 lit     = ImGui::GetColorU32(ImGuiCol_DragDropTarget);
        const bool  into    = ( (each.source != nullptr) &&
                                (can_contain(*each.source)) );

        // into a group or range: its name lit; before a symbol: a line
        // above it, across the grid
        if (into)
        {
            m_list->AddRect(ImVec2(m_view_min.x + 1.0f,
                                   top + 1.0f),
                            ImVec2(m_cells_left - 1.0f,
                                   top + m_layout.row_h - 1.0f),
                            lit,
                            3.0f,
                            ImDrawFlags_None,
                            2.0f);
        }
        else
        {
            m_list->AddLine(ImVec2(m_view_min.x,
                                   top),
                            ImVec2(m_view_max.x,
                                   top),
                            lit,
                            2.0f);
        }

        if ( (_payload->IsDelivery()) &&
             (dragged != each.resolved->id) )
        {
            option_set dropped;

            dropped.set("value",
                        dragged);
            dropped.set("target",
                        static_cast<long>(each.resolved->id));
            m_frame.post("drop",
                         std::move(dropped));
        }
    }

    return;
}

/*
DPainter::m_row_drag
  A row dragged by its name - not by its arrow - carries its id, as the
tree's rows do, so it drops here or in the tree. Dropped on a group's or a
range's name it goes into it, at the end; on a symbol's, just before it,
in its group: the row the drop would land on is lit as the mouse moves
over it. Only the sheet in front takes a drop: a row is no other sheet's.
The drag is the grid's button's, read straight after it; the drop, the
pinned columns'.
  A probe or usage row dragged by its name carries its id among the
special rows, and drops among the rows as a row does - into a group or
range, or before a row; on another special row, just before it, placed as
it is; on the add row, after the sheet's rows; on the "Add child..." row,
at the end of its group's; and in the room below the rows, pinned at the
bottom.
*/
void DPainter::m_row_drag()
{
    const ImVec2 mouse = ImGui::GetMousePos();

    m_drag_sources(mouse);

    // the target is the pinned columns below the heading: an item of its
    // own, as a drag may not land on the item it began on
    const ImRect names(ImVec2(m_view_min.x,
                              m_rows_top),
                       ImVec2(m_cells_left,
                              m_view_max.y));

    if ( (!m_model.ui.in_front)      ||
         (names.GetWidth() <= 0.0f)  ||
         (!ImGui::BeginDragDropTargetCustom(names,
                                            ImGui::GetID("##rows.drop"))) )
    {
        return;
    }

    const ImGuiDragDropFlags accepting =
        ImGuiDragDropFlags_AcceptBeforeDelivery |
        ImGuiDragDropFlags_AcceptNoDrawDefaultRect;
    const ImGuiPayload*      payload = ImGui::AcceptDragDropPayload(ROW_DRAG,
                                                                    accepting);
    const ImGuiPayload*      moving =
        (payload != nullptr) ? nullptr
                             : ImGui::AcceptDragDropPayload(SPECIAL_DRAG,
                                                            accepting);
    const DSpot              under = m_at(mouse);

    if ( (moving != nullptr)                 &&
         (moving->DataSize == sizeof(long))  &&
         (under.names)                       &&
         (!under.header) )
    {
        m_drop_special(*static_cast<const long*>(moving->Data),
                       under,
                       moving->IsDelivery());
    }

    if ( (payload != nullptr)                 &&
         (payload->DataSize == sizeof(long))  &&
         (under.row >= 0)                     &&
         (under.names)                        &&
         (!under.header) )
    {
        m_drop_row(payload,
                   under);
    }

    ImGui::EndDragDropTarget();

    return;
}

/*
DPainter::m_special_target
  The room below the rows: pinned at the bottom, ahead of the first there.
A row of the sheet's: into a group or range - but its top quarter is before
it - else before it. A probe or usage row: where it is, ahead of it. The add
row: among the rows, at their end; a group's child row, at the group's end.
*/
bool DPainter::m_special_target(
    long          _id,
    const DSpot&  _under,
    DSpecialDrop& _drop
)
{
    if (_under.row < 0)
    {
        // the room below the rows: pinned at the bottom, above those there
        for (std::size_t i = m_layout.rows.size() - m_layout.pinned_bottom;
             i < m_layout.rows.size();
             ++i)
        {
            if ( (m_layout.rows[i].special != nullptr) &&
                 (m_layout.rows[i].special->id != _id) )
            {
                _drop.ahead = m_layout.rows[i].special->id;
                _drop.line  = m_row_y(i);

                break;
            }
        }

        if (_drop.line < 0.0f)
        {
            _drop.line = m_row_y(m_layout.tree_end) + m_layout.row_h;
        }
    }
    else
    {
        const std::size_t index = static_cast<std::size_t>(_under.row);
        const DGridRow&   each  = m_layout.rows[index];
        const float       top   = m_row_y(index);

        switch (each.kind)
        {
            case DShown::sheet:
            {
                // into a group or range - but its top quarter is before it
                const bool into = ( (each.source != nullptr)     &&
                                    (can_contain(*each.source))  &&
                                    (ImGui::GetMousePos().y >=
                                     top + m_layout.row_h * 0.25f) );

                _drop.place  = DSpecialPlace::tree;
                _drop.parent = into ? each.resolved->id : each.resolved->parent;
                _drop.before = into ? 0 : each.resolved->id;
                _drop.line   = top;
                _drop.box    = into;

                break;
            }

            case DShown::probe:
            case DShown::usage:
                if ( (each.special == nullptr) ||
                     (each.special->id == _id) )
                {
                    return false;
                }

                _drop.place  = each.special->place;
                _drop.parent = each.special->parent;
                _drop.before = each.special->before;
                _drop.ahead  = each.special->id;
                _drop.line   = top;

                break;

            case DShown::add:
                _drop.place = DSpecialPlace::tree;
                _drop.line  = top;

                break;

            case DShown::child:
                _drop.place  = DSpecialPlace::tree;
                _drop.parent = each.resolved->id;
                _drop.line   = top + m_layout.row_h;

                break;
        }
    }

    return true;
}

/*
DPainter::m_drop_special
  Where a special row dragged over the pinned columns would go, lit - a
row's name outlined for into it, a line above a row for before it, a line
at the foot of the rows for at their end - and, dropped, put there: one
"special.place", with where - "top", "bottom" or "tree" - the group it is
in and the row it comes before, and the special row it is put ahead of in
their order.
*/
void DPainter::m_drop_special(
    long         _id,
    const DSpot& _under,
    bool         _delivered
)
{
    const ImU32  lit = ImGui::GetColorU32(ImGuiCol_DragDropTarget);
    DSpecialDrop drop;

    // over the row itself: nowhere
    if (!m_special_target(_id,
                          _under,
                          drop))
    {
        return;
    }

    if (drop.box)
    {
        m_list->AddRect(ImVec2(m_view_min.x + 1.0f,
                               drop.line + 1.0f),
                        ImVec2(m_cells_left - 1.0f,
                               drop.line + m_layout.row_h - 1.0f),
                        lit,
                        3.0f,
                        ImDrawFlags_None,
                        2.0f);
    }
    else
    {
        m_list->AddLine(ImVec2(m_view_min.x,
                               drop.line),
                        ImVec2(m_view_max.x,
                               drop.line),
                        lit,
                        2.0f);
    }

    if (_delivered)
    {
        option_set placed;

        placed.set("value",
                   _id);
        placed.set("place",
                   std::string(place_name(drop.place)));
        placed.set("parent",
                   static_cast<long>(drop.parent));
        placed.set("before",
                   static_cast<long>(drop.before));
        placed.set("ahead",
                   static_cast<long>(drop.ahead));
        m_frame.post("special.place",
                     std::move(placed));
    }

    return;
}

/*
DPainter::m_child_field
  The "Add child..." row's field, where the names of the rows one level
deeper begin, to the name column's edge - drawn only while the whole row
is in view. Enter adds a bit of the name typed to the group or range; the
window gives the field the keyboard back, for the next.
*/
void DPainter::m_child_field()
{
    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        if (m_layout.rows[i].kind != DShown::child)
        {
            continue;
        }

        const DResolvedRow& holder = *m_layout.rows[i].resolved;
        const float         top    = m_row_y(i);
        const float         left   = m_child_left(holder) -
                                     ImGui::GetStyle().FramePadding.x;
        const float         right  = m_name_x() + m_layout.name_w - 4.0f;
        const float         tall   = ImGui::GetTextLineHeight() +
                                     2.0f * std::max(0.0f,
                                                     ui_scale());

        if ( (m_layout.name_w <= 0.0f)              ||
             (top < m_rows_top)                     ||
             (top + m_layout.row_h > m_view_max.y)  ||
             (right - left < 24.0f) )
        {
            return;
        }

        option_set attrs;

        attrs.set("value",
                  static_cast<long>(holder.id));
        attrs.set("indent",
                  false);
        attrs.set("width",
                  static_cast<double>(right - left));
        attrs.set("where",
                  std::string("grid"));
        attrs.set("plus",
                  m_model.ui.child_offer != 1);
        attrs.set("field",
                  m_model.ui.child_offer != 2);
        attrs.set("fill",
                  m_model.ui.child_fill);

        // the keyboard back, after a name added or refused here
        if ( (m_model.ui.adding_focus)            &&
             (m_model.ui.adding_to == holder.id)  &&
             (m_model.ui.adding_where == "grid") )
        {
            attrs.set("focus",
                      true);
            attrs.set("text",
                      m_model.ui.adding_text);
        }

        ImGui::SetCursorScreenPos(
            ImVec2(left,
                   top + std::max(0.0f,
                                  (m_layout.row_h - tall) * 0.5f)));
        ImGui::PushID("child");
        ImGui::PushID(holder.id);
        draw_add_child(attrs,
                       m_frame);
        ImGui::PopID();
        ImGui::PopID();

        return;
    }

    return;
}

/*
DPainter::m_fit_on_arrival
  A sheet just imported, or taken from the examples, has its name and value
columns fitted to its names and values.
*/
void DPainter::m_fit_on_arrival()
{
    option_set names;
    option_set values;

    names.set("target",
              std::string("name"));
    names.set("value",
              static_cast<double>(m_fit_names() / ui_scale()));
    names.set("arriving",
              true);
    m_frame.post("grid.width",
                 std::move(names));

    values.set("target",
               std::string("value"));
    values.set("value",
               static_cast<double>(m_fit_values() / ui_scale()));
    values.set("arriving",
               true);
    m_frame.post("grid.width",
                 std::move(values));

    return;
}

/*
DPainter::m_press_names_by
  A press on a button over the name column chooses what the column lists
the rows by, and starts no drag of the heading; presses one after another
are one step to undo. A press on the one chosen changes nothing, but the
value button's: listing rows by value, each press writes them the next way,
from the form they were last written in.
*/
void DPainter::m_press_names_by(
    const DSpot& _under
)
{
    // the value button lists rows by value in the form they were last
    // written in, and, once it does, in the next
    const int  form   = static_cast<int>(
                            (_under.by == m_names_by())
                                ? next_form(m_shown_form(),
                                            m_doc.width)
                                : m_grid.names_value_form);
    const long choice = (_under.by == 2)
                            ? static_cast<long>(NAMES_BY_VALUE + form)
                            : static_cast<long>(_under.by);
    option_set payload;

    if ( (_under.by != m_names_by()) ||
         (_under.by == 2) )
    {
        payload.set("target",
                    std::string("grid.names_by"));
        payload.set("value",
                    choice);
        m_frame.post("set",
                     std::move(payload));
    }

    return;

    return;
}

/*
DPainter::m_heading_swap
  A drag of the heading over the pinned columns, from one to the other,
swaps Symbols and Value; an edge's drag sizes its column instead. The bits
stay to the right.
*/
bool DPainter::m_heading_swap(
    const DSpot& _under,
    ImVec2       _mouse
)
{
    DHeaderDrag& headings = the_header_drag();

    if ( (m_pressed)               &&
         (_under.header)           &&
         (_under.names)            &&
         (_under.edge == 0)        &&
         (m_layout.name_w > 0.0f)  &&
         (m_layout.value_w > 0.0f) )
    {
        headings.active  = true;
        headings.names   = _under.name;
        headings.start_x = _mouse.x;
    }

    if ( (headings.active) &&
         (!m_held) )
    {
        if ( (_under.header)                  &&
             (_under.names)                   &&
             (_under.edge == 0)               &&
             (headings.names != _under.name)  &&
             (std::fabs(_mouse.x - headings.start_x) > 5.0f) )
        {
            m_frame.post("grid.swap_text",
                         option_set{});
        }

        headings.active = false;

        return true;
    }

    return headings.active;
}

/*
DPainter::m_resize_cursor
  The cursor says when a press would resize, and when it would add or choose
what the name column lists.
*/
void DPainter::m_resize_cursor(
    const DSpot& _under
)
{
    const DResize&   sizing = the_resize();
    const DWidening& widen  = the_widening();

    if ( (sizing.active)  ||
         (widen.active)   ||
         ( (m_over) &&
           ( (_under.edge != 0) ||
             (_under.boundary >= 0) ) ) )
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    }
    // ... and when it would add, or choose what the name column lists
    else if ( (m_over) &&
              ( (m_add_hot) ||
                (m_button_hot >= 0) ) )
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }

    return;
}

/*
DPainter::m_press_resize
  A press on an edge resizes its column, and a double-click fits it; a press
on a ruler boundary sizes the cells, and a double-click puts them back.
*/
void DPainter::m_press_resize(
    const DSpot& _under,
    ImVec2       _mouse
)
{
    DResize&   sizing = the_resize();
    DWidening& widen  = the_widening();

    if ( (m_pressed) &&
         (_under.edge != 0) )
    {
        sizing.active = true;
        sizing.column = (_under.edge == 2) ? "value" : "name";

        if (m_twice)
        {
            const float fitted = (_under.edge == 2) ? m_fit_values()
                                                    : m_fit_names();
            option_set  payload;

            payload.set("target",
                        sizing.column);
            payload.set("value",
                        static_cast<double>(fitted / ui_scale()));
            m_frame.post("grid.width",
                         std::move(payload));
        }
    }
    // a press on a ruler boundary sizes the cells; a double-click resets
    else if ( (m_pressed) &&
              (_under.boundary >= 0) )
    {
        widen.active   = true;
        widen.boundary = _under.boundary;
        widen.width    = std::max(m_grid.cell_width,
                                  m_layout.cell_w / ui_scale());
        widen.from     = _mouse.x;
        widen.cells    = std::max(1,
                                  m_cells_before(_under.boundary));
        widen.last     = widen.width;

        if (m_twice)
        {
            option_set payload;

            widen.width = DGridSettings{}.cell_width;
            widen.last  = widen.width;
            payload.set("target",
                        std::string("cells"));
            payload.set("value",
                        static_cast<double>(widen.width));
            payload.set("reset",
                        true);
            m_frame.post("grid.width",
                         std::move(payload));
        }
    }

    return;
}

/*
DPainter::m_follow_resize
  A column's edge dragged: its width by the mouse's movement, unscaled. A
ruler boundary dragged: the cells' width follows the mouse, its movement
shared by the cells left of the boundary. Each ends on release.
*/
bool DPainter::m_follow_resize(
    ImVec2 _mouse
)
{
    DResize&   sizing = the_resize();
    DWidening& widen  = the_widening();

    if (sizing.active)
    {
        const float delta = ImGui::GetIO().MouseDelta.x;

        // the sheet's widths are unscaled
        if (delta != 0.0f)
        {
            option_set payload;

            payload.set("value",
                        static_cast<double>(delta / ui_scale()));
            payload.set("target",
                        sizing.column);
            m_frame.post("grid.resize",
                         std::move(payload));
        }

        if (!m_held)
        {
            sizing.active = false;
        }

        return true;
    }

    if (widen.active)
    {
        // the boundary follows the mouse: its movement, shared by the cells
        // left of it, and unscaled
        const float width = widen.width +
                            (_mouse.x - widen.from) /
                                (static_cast<float>(widen.cells) *
                                 ui_scale());

        if (std::fabs(width - widen.last) >= 0.05f)
        {
            option_set payload;

            payload.set("target",
                        std::string("cells"));
            payload.set("value",
                        static_cast<double>(width));
            m_frame.post("grid.width",
                         std::move(payload));
            widen.last = width;
        }

        if (!m_held)
        {
            widen.active = false;
        }

        return true;
    }

    return false;
}

/*
DPainter::m_hover
  The row and the bit under the mouse, and the tooltip of what it rests on:
a cell's, a pinned column's, or the heading's.
*/
void DPainter::m_hover(
    const DSpot& _under,
    ImVec2       _mouse
)
{
    if ( (m_over) &&
         (_under.row >= 0) )
    {
        const DGridRow& each = m_row_at(_under.row);

        if (each.kind == DShown::sheet)
        {
            m_model.ui.hover_row = each.resolved->id;
        }

        if ( (!_under.names)             &&
             (_under.column >= 0)        &&
             (_under.edge == 0)          &&
             (each.kind != DShown::add)  &&
             (each.kind != DShown::child) )
        {
            const DColumn& below = m_column_at(_under.column);

            m_model.ui.hover_bit = below.lsb;
            m_tooltip(each,
                      below);
        }
        else if ( (_under.names) &&
                  (_under.edge == 0) )
        {
            m_pinned_tooltip(each,
                             _under);
        }
    }
    else if ( (m_over)         &&
              (_under.header)  &&
              (_under.edge == 0) )
    {
        m_heading_tooltip(_under,
                          _mouse);
    }
    else
    {
        (void)rested(-1);
    }

    return;
}

/*
DPainter::m_band_press
  The second press of a double-click on a band puts back what the first did,
and renames the band - found by the first press, since the band it collapsed
or expanded has moved the columns under the mouse since. A press on a band
collapses or expands it.
*/
bool DPainter::m_band_press(
    const DSpot& _under
)
{
    // the second press of a double-click on a band puts back what the
    // first did, and renames the band - found by the first press, since
    // the band it collapsed or expanded has moved the columns under the
    // mouse since
    DBandClick& last = the_band_click();

    if ( (m_pressed)      &&
         (m_twice)        &&
         (last.valid)     &&
         (_under.header)  &&
         (!_under.names)  &&
         (ImGui::GetTime() - last.time <=
          static_cast<double>(ImGui::GetIO().MouseDoubleClickTime) + 0.05) )
    {
        option_set payload;

        payload.set("value",
                    (last.user >= 0) ? last.user : last.created);
        payload.set("lsb",
                    static_cast<long>(last.lsb));
        payload.set("msb",
                    static_cast<long>(last.msb));
        m_frame.post("grid.segment",
                     payload);
        m_frame.post("rename.segment",
                     std::move(payload));
        last.valid = false;

        return true;
    }

    // a press on a band collapses or expands it
    if ( (m_pressed)      &&
         (_under.band)    &&
         (!_under.names)  &&
         (_under.column >= 0) )
    {
        const DColumn& below = m_column_at(_under.column);

        if (below.segment >= 0)
        {
            const DBand& each = m_band_at(below.segment);
            option_set   payload;

            payload.set("value",
                        static_cast<long>(each.user));
            payload.set("lsb",
                        static_cast<long>(each.lsb));
            payload.set("msb",
                        static_cast<long>(each.msb));
            m_frame.post("grid.segment",
                         std::move(payload));

            last.valid   = true;
            last.time    = ImGui::GetTime();
            last.user    = each.user;
            last.created = (each.user < 0)
                               ? static_cast<long>(m_doc.segments.size())
                               : -1L;
            last.lsb     = each.lsb;
            last.msb     = each.msb;
        }

        return true;
    }

    return false;
}

/*
DPainter::m_special_cursor_on
  As a press puts the cursor on a probe or usage row's cell: the row by the
cursor's name for it.
*/
void DPainter::m_special_cursor_on(
    const DGridRow& _each,
    int             _column
)
{
    option_set payload;

    payload.set("target",
                std::string("cursor"));
    payload.set("row",
                static_cast<long>(
                    special_cursor(_each.special->id)));
    payload.set("column",
                static_cast<long>(_column));
    m_frame.post("grid.cursor",
                 std::move(payload));

    return;
}

/*
DPainter::m_name_press
  A probe or usage row's name or value puts the cursor on it. A row of the
sheet's: its arrow opens or closes its group, a double-click on its name
renames it, and the rest selects it.
*/
void DPainter::m_name_press(
    const DGridRow& _each,
    const DSpot&    _under,
    ImVec2          _mouse
)
{
    if (_each.kind != DShown::sheet)
    {
        if (_each.special != nullptr)
        {
            m_special_cursor_on(_each,
                                _under.name ? CURSOR_NAME : CURSOR_VALUE);
        }

        return;
    }

    const DResolvedRow& r     = *_each.resolved;
    const float         arrow = m_name_x() + 6.0f +
                                static_cast<float>(r.depth) *
                                    ui_scale() * m_grid.indent +
                                ImGui::GetTextLineHeight() * 0.8f;
    option_set          payload;

    payload.set("value",
                static_cast<long>(r.id));

    if ( (_under.name)                 &&
         (can_contain(*_each.source))  &&
         (_mouse.x < arrow + 4.0f) )
    {
        payload.set("open",
                    _each.source->collapsed);
        m_frame.post("toggle_open",
                     std::move(payload));
    }
    else if ( (m_twice) &&
              (_under.name) )
    {
        m_frame.post("rename.grid",
                     std::move(payload));
    }
    else
    {
        payload.set("column",
                    static_cast<long>(
                        _under.name ? CURSOR_NAME
                                    : CURSOR_VALUE));
        m_frame.post("select",
                     std::move(payload));
    }

    return;

    return;
}

/*
DPainter::m_cell_press
  A cell of a collapsed or unused column does nothing. A probe row's cell
flips its bit; another special row's puts the cursor on it. A row of the
sheet's starts a stroke - a rectangle, with Shift - which sets the bits it
crosses if the first was clear, else clears them; the row is selected
first, unless a rectangle is begun or it is already.
*/
void DPainter::m_cell_press(
    const DGridRow& _each,
    const DSpot&    _under
)
{
    if (_under.column < 0)
    {
        return;
    }

    const DColumn& below = m_column_at(_under.column);

    if ( (below.collapsed) ||
         (below.unused) )
    {
        return;
    }

    if (_each.kind == DShown::probe)
    {
        option_set payload;

        payload.set("value",
                    static_cast<long>(below.lsb));
        payload.set("row",
                    static_cast<long>(
                        special_cursor(_each.special->id)));
        m_frame.post("grid.probe",
                     std::move(payload));

        return;
    }

    if (_each.kind != DShown::sheet)
    {
        if (_each.special != nullptr)
        {
            m_special_cursor_on(_each,
                                below.lsb);
        }

        return;
    }

    const DResolvedRow& r    = *_each.resolved;
    DStroke&            drag = the_stroke();

    drag.active    = true;
    drag.row       = r.id;
    drag.row_to    = r.id;
    drag.rectangle = ImGui::GetIO().KeyShift;
    drag.from      = below.lsb;
    drag.to        = below.lsb;
    drag.set       = !( (r.has_value) &&
                        (r.bits.test(below.lsb)) );

    if ( (!drag.rectangle) &&
         (!is_selected(m_model,
                       r.id)) )
    {
        option_set payload;

        payload.set("value",
                    static_cast<long>(r.id));
        payload.set("column",
                    static_cast<long>(below.lsb));
        m_frame.post("select",
                     std::move(payload));
    }

    return;
}

/*
DPainter::m_row_press
  The add row's "+ Add new...", the plus or its label, opens the menu of
what to add; a press on any other row is the name column's, or a cell's.
*/
void DPainter::m_row_press(
    const DSpot& _under,
    ImVec2       _mouse
)
{
    const DGridRow& each = m_row_at(_under.row);

    // the add row's "+ Add new...", the plus or its label, opens the
    // menu of what to add
    if (each.kind == DShown::add)
    {
        if ( (_under.name) &&
             (_mouse.x < m_add_end()) )
        {
            m_frame.post("context.add",
                         option_set{});
        }

        return;
    }

    // the name column, or a cell
    if (_under.names)
    {
        m_name_press(each,
                     _under,
                     _mouse);
    }
    else
    {
        m_cell_press(each,
                     _under);
    }

    return;
}

/*
DPainter::m_stroke_extent
  The stroke's cells, outlined while it lasts: along its row, from where it
began to where the mouse is; a rectangle's, on each row from its first to
its last.
*/
void DPainter::m_stroke_extent()
{
    const DStroke& drag       = the_stroke();
    int            from_index = -1;
    int            to_index   = -1;

    // a rectangle's rows, by their indexes
    for (std::size_t k = 0; k < m_layout.rows.size(); ++k)
    {
        if (m_layout.rows[k].kind != DShown::sheet)
        {
            continue;
        }

        if (m_layout.rows[k].resolved->id == drag.row)
        {
            from_index = static_cast<int>(k);
        }

        if (m_layout.rows[k].resolved->id == drag.row_to)
        {
            to_index = static_cast<int>(k);
        }
    }

    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        if (m_layout.rows[i].kind != DShown::sheet)
        {
            continue;
        }

        if (drag.rectangle)
        {
            if ( (from_index < 0)                            ||
                 (to_index < 0)                              ||
                 (static_cast<int>(i) < std::min(from_index,
                                                 to_index))  ||
                 (static_cast<int>(i) > std::max(from_index,
                                                 to_index)) )
            {
                continue;
            }
        }
        else if (m_layout.rows[i].resolved->id != drag.row)
        {
            continue;
        }

        const int low  = std::min(drag.from,
                                  drag.to);
        const int high = std::max(drag.from,
                                  drag.to);

        for (const DColumn& each : m_layout.columns)
        {
            if ( (each.lsb >= low)   &&
                 (each.lsb <= high)  &&
                 (!each.collapsed)   &&
                 (!each.unused) )
            {
                m_list->AddRect(ImVec2(m_cells_x(each.x) + 1.0f,
                                       m_row_y(i) + 1.0f),
                                ImVec2(m_cells_x(each.x + each.w) - 1.0f,
                                       m_row_y(i) + m_layout.row_h - 1.0f),
                                to_u32(m_colours.accent),
                                m_grid.rounding,
                                0,
                                2.0f);
            }
        }
    }

    return;
}

/*
DPainter::m_end_stroke
  A stroke released, as one event: a rectangle's corners and bits; one
cell, a toggle; a run of cells along the row, its bits set or cleared.
*/
void DPainter::m_end_stroke()
{
    DStroke& drag = the_stroke();

    option_set payload;

    payload.set("target",
                static_cast<long>(drag.row));

    if (drag.rectangle)
    {
        payload.set("last",
                    static_cast<long>(drag.row_to));
        payload.set("column",
                    static_cast<long>(drag.from));
        payload.set("to_column",
                    static_cast<long>(drag.to));
        payload.set("low",
                    static_cast<long>(std::min(drag.from,
                                               drag.to)));
        payload.set("high",
                    static_cast<long>(std::max(drag.from,
                                               drag.to)));
        m_frame.post("grid.rectangle",
                     std::move(payload));
    }
    else if (drag.from == drag.to)
    {
        payload.set("value",
                    static_cast<long>(drag.from));
        m_frame.post("grid.toggle",
                     std::move(payload));
    }
    else
    {
        payload.set("low",
                    static_cast<long>(std::min(drag.from,
                                               drag.to)));
        payload.set("high",
                    static_cast<long>(std::max(drag.from,
                                               drag.to)));
        payload.set("set",
                    drag.set);
        payload.set("column",
                    static_cast<long>(drag.to));
        m_frame.post("grid.span",
                     std::move(payload));
    }

    drag.active = false;

    return;
}

/*
DPainter::m_follow_stroke
  A rectangle follows the mouse's row as well as its column; a stroke, its
column along its row. It is drawn while it lasts, and ends on release.
*/
void DPainter::m_follow_stroke(
    const DSpot& _under
)
{
    DStroke& drag = the_stroke();

    // A rectangle follows the cursor's row as well as its column.
    if ( (drag.rectangle)   &&
         (_under.row >= 0)  &&
         (m_row_at(_under.row).kind == DShown::sheet) )
    {
        drag.row_to = m_row_at(_under.row).resolved->id;
    }

    // a stroke follows the mouse along its row, and ends on release
    if ( (_under.column >= 0)                     &&
         (!m_column_at(_under.column).collapsed)  &&
         (!m_column_at(_under.column).unused) )
    {
        drag.to = m_column_at(_under.column).lsb;
    }

    m_stroke_extent();

    if (!m_held)
    {
        m_end_stroke();
    }

    return;
}

/*
DPainter::m_respond
  Where a press lands decides what it does. A button over the name column
chooses what the column lists the rows by. An edge or a ruler boundary
starts a resize, and a double-click on one fits its column or puts the
cells back; a band collapses or expands, and a double-click renames it; a
name selects its row, an arrow opens or closes its group, and a
double-click on a name renames it; a cell starts a stroke, which a release
turns into one event. A right-click anywhere opens the menu for what it is
on.
*/
void DPainter::m_respond()
{
    const ImVec2 mouse = ImGui::GetMousePos();
    const DSpot  under = m_at(mouse);

    if (m_model.ui.fit_columns)
    {
        m_fit_on_arrival();
    }

    // a button over the name column
    if ( (m_pressed) &&
         (under.by >= 0) )
    {
        m_press_names_by(under);

        return;
    }

    if (m_heading_swap(under,
                       mouse))
    {
        return;
    }

    // a right-click opens the menu for what it is on
    if ( (m_over) &&
         (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) )
    {
        m_open_menu(under);

        return;
    }

    m_resize_cursor(under);
    m_press_resize(under,
                   mouse);

    if (m_follow_resize(mouse))
    {
        return;
    }

    m_hover(under,
            mouse);

    if (m_band_press(under))
    {
        return;
    }

    // a row pressed, or a stroke that goes on
    if ( (m_pressed) &&
         (under.row >= 0) )
    {
        m_row_press(under,
                    mouse);
    }
    else if (the_stroke().active)
    {
        m_follow_stroke(under);
    }

    return;
}

/*
DPainter::m_open_menu
  A right-click on a button over the name column is about what the column
lists rows by; elsewhere on the pinned columns' heading, about the order
they show the rows in and what they show; on a band, about its segment; on
a probe or usage row, about where it is and how many there are; on a row
of the sheet's, about the row; anywhere else - the add row, the empty
space below - about the sheet.
*/
void DPainter::m_open_menu(
    const DSpot& _under
)
{
    option_set payload;

    if (_under.by >= 0)
    {
        payload.set("value",
                    static_cast<long>(_under.by));
        m_frame.post("context.names_by",
                     std::move(payload));

        return;
    }

    if ( (_under.header) &&
         (_under.names) )
    {
        payload.set("value",
                    0L);
        m_frame.post("context.columns",
                     std::move(payload));

        return;
    }

    if ( (_under.band)         &&
         (!_under.names)       &&
         (_under.column >= 0)  &&
         (m_column_at(_under.column).segment >= 0) )
    {
        const DBand& each = m_layout.bands[static_cast<std::size_t>(
            m_column_at(_under.column).segment)];

        payload.set("value",
                    static_cast<long>(each.user));
        payload.set("lsb",
                    static_cast<long>(each.lsb));
        payload.set("msb",
                    static_cast<long>(each.msb));
        m_frame.post("context.segment",
                     std::move(payload));

        return;
    }

    if ( (_under.row >= 0) &&
         (m_row_at(_under.row).special != nullptr) )
    {
        payload.set("value",
                    static_cast<long>(
                        m_row_at(_under.row)
                            .special->id));
        m_frame.post("context.special",
                     std::move(payload));

        return;
    }

    if ( (_under.row >= 0) &&
         (m_row_at(_under.row).kind == DShown::sheet) )
    {
        payload.set("value",
                    static_cast<long>(
                        m_row_at(_under.row)
                            .resolved->id));
        m_frame.post("context.grid",
                     std::move(payload));

        return;
    }

    payload.set("value",
                0L);
    m_frame.post("context.sheet",
                 std::move(payload));

    return;
}

/*
DPainter::m_row_field_place
  A row the sheet no longer has gives the rename up; one out of view is
scrolled to, and the field waits for the frame it shows in; one hidden in
a closed group waits while it opens.
*/
bool DPainter::m_row_field_place(
    const DDraft& _typed,
    ImVec2&       _min,
    ImVec2&       _max
)
{
    const float scale = ui_scale();

    if (m_model.res.find(_typed.row) == nullptr)
    {
        m_frame.post("rename.cancel",
                     option_set{});

        return false;
    }

    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        if ( (m_layout.rows[i].kind != DShown::sheet) ||
             (m_layout.rows[i].resolved->id != _typed.row) )
        {
            continue;
        }

        const float top    = m_row_y(i);
        const float bottom = top + m_layout.row_h;

        // out of view: scrolled to, and shown the next frame
        if ( (top < m_rows_top) ||
             (bottom > m_view_max.y) )
        {
            ImGui::SetScrollY(ImGui::GetScrollY() +
                              ( (top < m_rows_top)
                                    ? (top - m_rows_top)
                                    : (bottom - m_view_max.y +
                                       ImGui::GetStyle().ScrollbarSize) ));

            return false;
        }

        _min = ImVec2(m_name_left(*m_layout.rows[i].resolved) - 3.0f,
                      top + 1.0f);
        _max = ImVec2(std::max(m_name_x() + m_layout.name_w - 3.0f,
                               _min.x + 80.0f * scale),
                      bottom - 1.0f);

        return true;
    }

    // hidden in a closed group a moment longer, while it opens
    return false;
}

/*
DPainter::m_band_field_place
  A segment the sheet no longer has gives the rename up; one the grid does
not show is named at the heading's start; a band out of view is scrolled to
first.
*/
bool DPainter::m_band_field_place(
    const DDraft& _typed,
    ImVec2&       _min,
    ImVec2&       _max
)
{
    const float scale = ui_scale();

    if ( (_typed.segment < 0) ||
         (static_cast<std::size_t>(_typed.segment) >= m_doc.segments.size()) )
    {
        m_frame.post("rename.cancel",
                     option_set{});

        return false;
    }

    const float line  = ImGui::GetTextLineHeight();
    float       left  = 1.0e9f;
    float       right = -1.0e9f;

    for (const DColumn& each : m_layout.columns)
    {
        if ( (each.segment >= 0) &&
             (m_band_at(each.segment).user ==
              _typed.segment) )
        {
            left  = std::min(left,
                             m_cells_x(each.x));
            right = std::max(right,
                             m_cells_x(each.x + each.w));
        }
    }

    // a segment the grid does not show is named at the heading's start
    if (left > right)
    {
        left  = m_cells_left;
        right = m_cells_left + 160.0f * scale;
    }

    // a band out of view is scrolled to first
    if ( (right - left <= m_view_max.x - m_cells_left) &&
         ( (left < m_cells_left) ||
           (right > m_view_max.x) ) )
    {
        ImGui::SetScrollX(ImGui::GetScrollX() +
                          ( (left < m_cells_left) ? (left - m_cells_left)
                                                  : (right - m_view_max.x) ));

        return false;
    }

    // wide enough to type in, and inside the view
    const float wide = 140.0f * scale;

    if (right - left < wide)
    {
        const float middle = (left + right) * 0.5f;

        left  = middle - wide * 0.5f;
        right = middle + wide * 0.5f;
    }

    if (right > m_view_max.x)
    {
        left  -= right - m_view_max.x;
        right = m_view_max.x;
    }

    left = std::max(left,
                    m_cells_left);

    const float height = std::max(m_layout.band_h,
                                  line + 4.0f);

    _min = ImVec2(left + 1.0f,
                  m_view_min.y + 2.0f);
    _max = ImVec2(right - 1.0f,
                  m_view_min.y + height - 2.0f);

    return true;
}
/*
DPainter::m_field_place
  Where a rename's field goes: over the row's name, or over the segment's
band. A row or a band out of view is scrolled to, and the field waits for
the frame it shows in; one that is no longer there gives the rename up.
*/
bool DPainter::m_field_place(
    const DDraft& _typed,
    ImVec2&       _min,
    ImVec2&       _max
)
{
    // a row's, or a segment's
    if (_typed.row != 0)
    {
        return m_row_field_place(_typed,
                                 _min,
                                 _max);
    }

    return m_band_field_place(_typed,
                              _min,
                              _max);
}

/**
 * @brief Posts a rename's name: a row's, or a segment's.
 *
 * @param[in,out] _frame  the frame, posted to.
 * @param[in]     _typed  the rename.
 */
void
post_rename(
    imgui_frame&  _frame,
    const DDraft& _typed
)
{
    option_set payload;

    payload.set("text",
                _typed.text);

    // a row's
    if (_typed.row != 0)
    {
        payload.set("value",
                    static_cast<long>(_typed.row));
        _frame.post("rename.commit",
                    std::move(payload));

        return;
    }

    payload.set("value",
                static_cast<long>(_typed.segment));
    _frame.post("rename.segment.commit",
                std::move(payload));

    return;
}

/*
DPainter::m_rename_field
  A rename asked for in the grid is typed where the name is shown. Enter,
or a click elsewhere after an edit, posts the new name; Escape, or a click
elsewhere with nothing typed, gives the rename up. The draft is kept here
between frames, and starts from the name each time a rename begins.
*/
void DPainter::m_rename_field()
{
    DDraft& typed = the_draft();

    if (!m_renaming_here())
    {
        typed = DDraft{};

        return;
    }

    // a rename begun, or begun again, starts from the name
    if ( (m_model.ui.rename_focus)           ||
         (typed.row != m_model.ui.renaming)  ||
         (typed.segment != m_model.ui.renaming_segment) )
    {
        typed         = DDraft{};
        typed.row     = m_model.ui.renaming;
        typed.segment = (m_model.ui.renaming != 0)
                            ? -1
                            : m_model.ui.renaming_segment;
        typed.text    = m_model.ui.rename_text;
        typed.focus   = true;
    }

    ImVec2 min;
    ImVec2 max;

    if (!m_field_place(typed,
                       min,
                       max))
    {
        return;
    }

    const float line = ImGui::GetTextLineHeight();

    ImGui::SetCursorScreenPos(min);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(4.0f,
                               std::max(0.0f,
                                        (max.y - min.y - line) * 0.5f)));
    ImGui::PushID("rename");

    if (typed.focus)
    {
        ImGui::SetKeyboardFocusHere();
        typed.focus = false;
    }

    ImGui::SetNextItemWidth(max.x - min.x);

    const bool entered     = ImGui::InputText(
        "##name",
        &typed.text,
        ImGuiInputTextFlags_EnterReturnsTrue |
            ImGuiInputTextFlags_AutoSelectAll);
    const bool active      = ImGui::IsItemActive();
    const bool here        = ImGui::IsItemHovered();
    const bool deactivated = ImGui::IsItemDeactivated();
    const bool edited      = ImGui::IsItemDeactivatedAfterEdit();
    const bool escaped     = ImGui::IsKeyPressed(ImGuiKey_Escape,
                                                 false);

    ImGui::PopID();
    ImGui::PopStyleVar();

    if (active)
    {
        typed.live = true;
    }

    const bool done     = ( (entered) ||
                            ( (deactivated)  &&
                              (edited)       &&
                              (!escaped) ) );
    const bool given_up =
        ( (!done) &&
          ( (deactivated)      ||
            ( (escaped) &&
              (!typed.live) )  ||
            ( (!typed.live)                                   &&
              (ImGui::IsMouseClicked(ImGuiMouseButton_Left))  &&
              (!here) ) ) );

    if (done)
    {
        post_rename(m_frame,
                    typed);
        typed = DDraft{};
    }
    else if (given_up)
    {
        m_frame.post("rename.cancel",
                     option_set{});
        typed = DDraft{};
    }

    return;
}

/*
DPainter::m_nav_rows / m_nav_columns
  The rows the cursor stops on, in the order the grid shows them - the
sheet's, and the probe and usage rows wherever they are; not the add row,
nor the "Add child..." field - by their places among the layout's rows;
and the columns, left to right: the name and value columns, as they are
shown, then the bits'.
*/
std::vector<std::size_t> DPainter::m_nav_rows() const
{
    std::vector<std::size_t> out;

    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        const DShown kind = m_layout.rows[i].kind;

        if ( (kind == DShown::sheet)  ||
             (kind == DShown::probe)  ||
             (kind == DShown::usage) )
        {
            out.push_back(i);
        }
    }

    return out;
}

/*
DPainter::m_nav_columns
  The name and value columns, in the order shown, then each column of bits, left
to right.
*/
std::vector<DNavColumn> DPainter::m_nav_columns() const
{
    std::vector<DNavColumn> out;
    const bool              names  = (m_layout.name_w > 0.0f);
    const bool              values = (m_layout.value_w > 0.0f);

    if ( (values) &&
         (m_layout.values_first) )
    {
        out.push_back(DNavColumn{ CURSOR_VALUE, -1 });
    }

    if (names)
    {
        out.push_back(DNavColumn{ CURSOR_NAME, -1 });
    }

    if ( (values) &&
         (!m_layout.values_first) )
    {
        out.push_back(DNavColumn{ CURSOR_VALUE, -1 });
    }

    for (std::size_t i = 0; i < m_layout.columns.size(); ++i)
    {
        out.push_back(DNavColumn{ m_layout.columns[i].lsb,
                                  static_cast<int>(i) });
    }

    return out;
}

/*
DPainter::m_row_key
  A row of the sheet's by its id; a probe or usage row by special_cursor; any
other, 0.
*/
int DPainter::m_row_key(
    std::size_t _index
) const
{
    const DGridRow& each = m_layout.rows[_index];

    if (each.kind == DShown::sheet)
    {
        return each.resolved->id;
    }

    if (each.special != nullptr)
    {
        return special_cursor(each.special->id);
    }

    return 0;
}

/*
DPainter::m_row_index
  A search over the layout's rows by row_key.
*/
int DPainter::m_row_index(
    int _key
) const
{
    if (_key == 0)
    {
        return -1;
    }

    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        if (m_row_key(i) == _key)
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

/*
DPainter::m_column_index
  A search over the layout's columns for the one that holds the bit.
*/
int DPainter::m_column_index(
    int _id
) const
{
    if (_id < 0)
    {
        return -1;
    }

    for (std::size_t i = 0; i < m_layout.columns.size(); ++i)
    {
        if ( (m_layout.columns[i].lsb <= _id) &&
             (_id <= m_layout.columns[i].msb) )
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

/*
DPainter::m_filled
  Whether a cell has something in it, as Ctrl and an arrow look for: a bit
of a row's value, of the probe's, or one a usage row counts any symbol
using - any of a column's bits, for a column of several. A row's name and
value always say something.
*/
bool DPainter::m_filled(
    const DGridRow&   _row,
    const DNavColumn& _column
) const
{
    if (_column.index < 0)
    {
        return true;
    }

    const DColumn& each = m_column_at(_column.index);

    switch (_row.kind)
    {
        case DShown::sheet:
            return ( (_row.resolved->has_value) &&
                     (any_in(_row.resolved->bits,
                             each.lsb,
                             each.msb)) );

        case DShown::probe:
            return any_in(m_doc.probe,
                          each.lsb,
                          each.msb);

        case DShown::usage:
        {
            const std::vector<int>& counts = m_usage_of(_row);

            for (int b = each.lsb; b <= each.msb; ++b)
            {
                if ( (b >= 0)                                       &&
                     (static_cast<std::size_t>(b) < counts.size())  &&
                     (counts[static_cast<std::size_t>(b)] > 0) )
                {
                    return true;
                }
            }

            return false;
        }

        default:
            return false;
    }
}

/*
DPainter::m_has_keyboard
  Whether the grid takes the keys: its document's window, or the grid, is
the one in front, and no field is being typed in, no rename is open and no
menu or dialog is.
*/
bool DPainter::m_has_keyboard() const
{
    const ImGuiIO& io = ImGui::GetIO();

    return ( (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))  &&
             (!io.WantTextInput)                                              &&
             (!m_renaming_here())                                             &&
             (!ImGui::IsPopupOpen("",
                                  ImGuiPopupFlags_AnyPopupId |
                                      ImGuiPopupFlags_AnyPopupLevel)) );
}

/*
DPainter::m_keys
  The keys a spreadsheet takes, as Excel takes them, while the grid has the
keyboard - ImGui's own navigation kept off them. The ARROWS move the
cursor a cell; with Shift they move the range's rightmost corner instead, the
cursor staying where it is; with Ctrl, to the edge of what the cursor's row
or column holds: the end of a run of set bits, the next set bit, or the
row's or column's end. HOME goes to the row's first bit - the name and
value columns are the grid's frozen panes, as Excel's are - Ctrl+Home to
the first row's, and Ctrl+End to the last row's cell under the last column
anything is in. END is End mode, the status bar says so: then an arrow
goes as with Ctrl, Home as Ctrl+End, and Enter to the row's last cell with
something in it. PAGE UP and PAGE DOWN move a screen of rows, scrolling with
them; with Alt a screen of columns; with Ctrl to the sheet before or after,
in the tab row. ENTER moves down and TAB right, Shift back: inside a range
of more than one cell, round and round it; after a run of Tabs, Enter goes
back to the column the run began in. Shift+Space selects the range's rows,
Ctrl+Space its columns, Ctrl+A and Ctrl+Shift+Space everything; Shift+
Backspace leaves only the cursor's cell selected, Ctrl+Backspace scrolls
back to it, and Ctrl+. moves it to the range's next corner, clockwise. F8 is
Extend mode, in which the arrows extend as with Shift; Esc ends either
mode. F2 renames the cursor's row in place, its name being the one text a
row has; Space flips the cursor's bit, as a click does.
  Long on purpose: a dispatch over the keys, a case for each.
*/
void DPainter::m_keys()
{
    if ( (!m_keyboard)  ||
         (m_held)       ||
         (the_stroke().active) )
    {
        return;
    }

    keyboard_frame() = ImGui::GetFrameCount();

    // the keys ImGui's navigation would take are the grid's while it has
    // the keyboard - Tab only without Ctrl, which switches windows
    const ImGuiIO& io    = ImGui::GetIO();
    const ImGuiID  owner = ImGui::GetID("##grid.keys");

    for (ImGuiKey each : GRID_KEYS)
    {
        ImGui::SetKeyOwner(each,
                           owner);
    }

    if (!io.KeyCtrl)
    {
        ImGui::SetKeyOwner(ImGuiKey_Tab,
                           owner);
    }

    const bool      ctrl  = io.KeyCtrl;
    const bool      shift = io.KeyShift;
    const bool      alt   = io.KeyAlt;
    const DUiState& ui    = m_model.ui;

    // set_mode
    //   End mode or Extend mode turned on or off.
    auto set_mode = [this](const char* _kind,
                           bool        _on)
    {
        option_set payload;

        payload.set("value",
                    _on);
        m_frame.post(_kind,
                     std::move(payload));

        return;
    };

    // Esc ends either mode; F8 is Extend mode
    if ( (ImGui::IsKeyPressed(ImGuiKey_Escape,
                              false)) &&
         ( (ui.end_mode) ||
           (ui.extend_mode) ) )
    {
        if (ui.end_mode)
        {
            set_mode("grid.end_mode",
                     false);
        }

        if (ui.extend_mode)
        {
            set_mode("grid.extend_mode",
                     false);
        }

        return;
    }

    if ( (ImGui::IsKeyPressed(ImGuiKey_F8,
                              false))  &&
         (!ctrl)                       &&
         (!alt)                        &&
         (!shift) )
    {
        set_mode("grid.extend_mode",
                 !ui.extend_mode);

        return;
    }

    // nothing more to do in a frame no key of the cursor's was pressed in
    const ImGuiKey moving[] = {
        ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_LeftArrow,
        ImGuiKey_RightArrow, ImGuiKey_PageUp, ImGuiKey_PageDown,
        ImGuiKey_Home, ImGuiKey_End, ImGuiKey_Enter, ImGuiKey_KeypadEnter,
        ImGuiKey_Tab, ImGuiKey_Space, ImGuiKey_Backspace, ImGuiKey_Period,
        ImGuiKey_A, ImGuiKey_F2 };
    bool           any      = false;

    for (ImGuiKey each : moving)
    {
        any = ( (any) ||
                (ImGui::IsKeyPressed(each)) );
    }

    if (!any)
    {
        return;
    }

    const std::vector<std::size_t> rows    = m_nav_rows();
    const std::vector<DNavColumn>  columns = m_nav_columns();

    if ( (rows.empty()) ||
         (columns.empty()) )
    {
        return;
    }

    const int end_row    = static_cast<int>(rows.size()) - 1;
    const int end_column = static_cast<int>(columns.size()) - 1;
    int       frozen     = 0;

    for (const DNavColumn& each : columns)
    {
        frozen += (each.index < 0) ? 1 : 0;
    }

    // the first column past the frozen ones, where Home goes
    const int first_open = (frozen <= end_column) ? frozen : 0;

    // place_of_row / place_of_column
    //   a row, as the cursor names it, among those it stops on; a column,
    // by the cursor's name for it - a bit, any of a column's - among the
    // columns; -1 for neither.
    auto place_of_row = [this, &rows](int _key)
    {
        for (std::size_t i = 0; i < rows.size(); ++i)
        {
            if (m_row_key(rows[i]) == _key)
            {
                return static_cast<int>(i);
            }
        }

        return -1;
    };

    auto place_of_column = [this, &columns](int _id)
    {
        for (std::size_t i = 0; i < columns.size(); ++i)
        {
            const DNavColumn& each = columns[i];
            const bool        bits = (each.index >= 0);

            if ( ( (!bits) &&
                   (each.id == _id) ) ||
                 ( (bits)      &&
                   (_id >= 0)  &&
                   (m_column_at(each.index).lsb <=
                    _id)       &&
                   (_id <=
                    m_column_at(each.index).msb) ) )
            {
                return static_cast<int>(i);
            }
        }

        return -1;
    };

    // the cursor, where it is - the first row's first column, for a grid
    // that has none yet - and the range selected from it, while it holds
    const int  active = active_row(m_model);
    const bool placed = (place_of_row(active) >= 0);
    DNavCell   cursor;

    cursor.row    = std::max(0,
                             place_of_row(active));
    cursor.column = place_of_column(ui.cursor_column);

    if (cursor.column < 0)
    {
        cursor.column = std::max(0,
                                 place_of_column(CURSOR_NAME));
    }

    DNavCell from = cursor;
    DNavCell to   = cursor;

    if ( (active != 0) &&
         (active == ui.cursor_row) )
    {
        const DNavCell kept{ place_of_row(ui.from_row),
                             place_of_column(ui.from_column) };
        const DNavCell moved{ place_of_row(ui.to_row),
                              place_of_column(ui.to_column) };

        if ( (kept.row >= 0)     &&
             (kept.column >= 0)  &&
             (moved.row >= 0)    &&
             (moved.column >= 0) )
        {
            from = kept;
            to   = moved;
        }
    }

    // filled_at
    //   whether a cell has something in it, by its places.
    auto filled_at = [this, &rows, &columns](int _row,
                                             int _column)
    {
        return m_filled(m_layout.rows[rows[static_cast<std::size_t>(_row)]],
                        columns[static_cast<std::size_t>(_column)]);
    };

    // moved
    //   a cell moved a cell one way, or to an edge as Ctrl goes, looking
    // along the cursor's own column - moving up or down - or row.
    auto moved = [&](DNavCell _at,
                     int      _down,
                     int      _right,
                     bool     _edge)
    {
        if ( (_edge) &&
             (_down != 0) )
        {
            _at.row = edge_along(_at.row,
                                 _down,
                                 end_row + 1,
                                 [&](int _r)
                                 {
                                     return filled_at(_r,
                                                      cursor.column);
                                 });
        }
        else if (_edge)
        {
            _at.column = edge_along(_at.column,
                                    _right,
                                    end_column + 1,
                                    [&](int _c)
                                    {
                                        return filled_at(cursor.row,
                                                         _c);
                                    });
        }
        else
        {
            _at.row    = std::clamp(_at.row + _down,
                                    0,
                                    end_row);
            _at.column = std::clamp(_at.column + _right,
                                    0,
                                    end_column);
        }

        return _at;
    };

    // to_cell
    //   the cursor moved to a cell, alone selected; or, extending, the
    // range's rightmost corner moved there.
    auto to_cell = [&](const DNavCell& _cell,
                       bool            _extending)
    {
        if (_extending)
        {
            m_go(rows,
                 columns,
                 cursor,
                 from,
                 _cell,
                 true,
                 CURSOR_NONE);
        }
        else
        {
            m_go(rows,
                 columns,
                 _cell,
                 _cell,
                 _cell,
                 false,
                 CURSOR_NONE);
        }

        return;
    };

    // last_used
    //   the last row anything is in, under the last column anything is in:
    // Ctrl+End's cell.
    auto last_used = [&]()
    {
        DNavCell out;

        for (int r = 0; r <= end_row; ++r)
        {
            for (int c = 0; c <= end_column; ++c)
            {
                if (filled_at(r,
                              c))
                {
                    out.row    = r;
                    out.column = std::max(out.column,
                                          c);
                }
            }
        }

        return out;
    };

    const bool extend = ( (shift) ||
                          (ui.extend_mode) );
    const bool edge   = ( (ctrl) ||
                          (ui.end_mode) );

    // the arrows; with Alt they move rows, and with Ctrl+Alt, workspaces
    int down  = 0;
    int right = 0;

    if (!alt)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
        {
            down = -1;
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
        {
            down = 1;
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
        {
            right = -1;
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
        {
            right = 1;
        }
    }

    if ( (down != 0) ||
         (right != 0) )
    {
        to_cell(moved(extend ? to : cursor,
                      down,
                      right,
                      edge),
                extend);

        return;
    }

    // Home: the row's first bit; Ctrl+Home, the first row's; in End mode,
    // the last cell anything is in
    if ( (!alt) &&
         (ImGui::IsKeyPressed(ImGuiKey_Home)) )
    {
        DNavCell there{ extend ? to.row : cursor.row, first_open };

        if (ui.end_mode)
        {
            there = last_used();
        }
        else if (ctrl)
        {
            there.row = 0;
        }

        to_cell(there,
                extend);

        return;
    }

    // Ctrl+End: the last cell anything is in; End alone, End mode
    if ( (!alt) &&
         (ImGui::IsKeyPressed(ImGuiKey_End,
                              false)) )
    {
        if (ctrl)
        {
            to_cell(last_used(),
                    extend);
        }
        else
        {
            set_mode("grid.end_mode",
                     !ui.end_mode);
        }

        return;
    }

    // Page Up and Page Down: a screen of rows, or with Alt of columns,
    // scrolled with the cursor; with Ctrl, the sheet before or after
    const bool page_up   = ImGui::IsKeyPressed(ImGuiKey_PageUp);
    const bool page_down = ( (!page_up) &&
                             (ImGui::IsKeyPressed(ImGuiKey_PageDown)) );

    if ( (page_up) ||
         (page_down) )
    {
        const int step = page_down ? 1 : -1;

        if (ctrl)
        {
            m_next_sheet(step);

            return;
        }

        const ImRect inner = ImGui::GetCurrentWindow()->InnerRect;
        DNavCell     there = extend ? to : cursor;

        if (alt)
        {
            const float seen   = (inner.Max.x - m_cells_left) /
                                 std::max(1.0f,
                                          m_layout.cell_w);
            const int   across = std::max(1,
                                          static_cast<int>(std::floor(seen)));

            there.column = std::clamp(there.column + step * across,
                                      0,
                                      end_column);
            ImGui::SetScrollX(ImGui::GetScrollX() +
                              static_cast<float>(step * across) *
                                  m_layout.cell_w);
        }
        else
        {
            const float seen   = (inner.Max.y - m_rows_top) /
                                 std::max(1.0f,
                                          m_layout.row_h);
            const int   screen = std::max(1,
                                          static_cast<int>(std::floor(seen)));

            there.row = std::clamp(there.row + step * screen,
                                   0,
                                   end_row);
            ImGui::SetScrollY(ImGui::GetScrollY() +
                              static_cast<float>(step * screen) *
                                  m_layout.row_h);
        }

        to_cell(there,
                extend);

        return;
    }

    // within
    //   the cursor moved inside a range of more than one cell, by rows -
    // Enter - or by columns - Tab - on to the next column or row at the
    // range's edge, and from its last cell back to its first.
    auto within = [&](bool _by_rows,
                      int  _step)
    {
        const int  top       = std::min(from.row,
                                        to.row);
        const int  bottom    = std::max(from.row,
                                        to.row);
        const int  left      = std::min(from.column,
                                        to.column);
        const int  rightmost = std::max(from.column,
                                        to.column);
        const int  high      = bottom - top + 1;
        const int  across    = rightmost - left + 1;
        const int  count     = high * across;
        const bool inside    = ( (cursor.row >= top)      &&
                                 (cursor.row <= bottom)   &&
                                 (cursor.column >= left)  &&
                                 (cursor.column <= rightmost) );
        int        at        = 0;

        if (inside)
        {
            at = _by_rows ? ( (cursor.column - left) * high +
                              (cursor.row - top) )
                          : ( (cursor.row - top) * across +
                              (cursor.column - left) );
            at = ( (at + _step) % count + count ) % count;
        }

        const DNavCell there = _by_rows
                                   ? DNavCell{ top + at % high,
                                               left + at / high }
                                   : DNavCell{ top + at / across,
                                               left + at % across };

        m_go(rows,
             columns,
             there,
             from,
             to,
             false,
             CURSOR_NONE);

        return;
    };

    // Enter: down, or Shift+Enter up; in End mode, the row's last cell
    // with something in it
    if ( (!ctrl)  &&
         (!alt)   &&
         ( (ImGui::IsKeyPressed(ImGuiKey_Enter)) ||
           (ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)) ) )
    {
        if (ui.end_mode)
        {
            DNavCell there = shift ? to : cursor;

            for (int c = end_column; c >= 0; --c)
            {
                if (filled_at(cursor.row,
                              c))
                {
                    there.column = c;

                    break;
                }
            }

            to_cell(there,
                    shift);

            return;
        }

        if (from != to)
        {
            within(true,
                   shift ? -1 : 1);

            return;
        }

        DNavCell there = cursor;

        there.row = std::clamp(cursor.row + (shift ? -1 : 1),
                               0,
                               end_row);

        if (ui.tab_column != CURSOR_NONE)
        {
            const int began = place_of_column(ui.tab_column);

            if (began >= 0)
            {
                there.column = began;
            }
        }

        to_cell(there,
                false);

        return;
    }

    // Tab: right, or Shift+Tab left; a run of them remembers the column it
    // began in
    if ( (!ctrl)  &&
         (!alt)   &&
         (ImGui::IsKeyPressed(ImGuiKey_Tab)) )
    {
        if (from != to)
        {
            within(false,
                   shift ? -1 : 1);

            return;
        }

        DNavCell there = cursor;

        there.column = std::clamp(cursor.column + (shift ? -1 : 1),
                                  0,
                                  end_column);
        m_go(rows,
             columns,
             there,
             there,
             there,
             false,
             (ui.tab_column != CURSOR_NONE)
                 ? ui.tab_column
                 : columns[static_cast<std::size_t>(cursor.column)].id);

        return;
    }

    // Shift+Space: the range's rows, whole; Ctrl+Space, its columns;
    // Ctrl+Shift+Space and Ctrl+A, everything
    const bool space = ( (!alt)                        &&
                         (ImGui::IsKeyPressed(ImGuiKey_Space,
                                              false))  &&
                         ( (ctrl) ||
                           (shift) ) );
    const bool all   = ( ( (space)  &&
                           (ctrl)   &&
                           (shift) ) ||
                         ( (ctrl)    &&
                           (!shift)  &&
                           (!alt)    &&
                           (ImGui::IsKeyPressed(ImGuiKey_A,
                                                false)) ) );

    if ( (space) ||
         (all) )
    {
        DNavCell first = from;
        DNavCell last  = to;

        if ( (all) ||
             (ctrl) )
        {
            first.row = 0;
            last.row  = end_row;
        }

        if ( (all) ||
             (shift) )
        {
            first.column = 0;
            last.column  = end_column;
        }

        m_go(rows,
             columns,
             cursor,
             first,
             last,
             false,
             CURSOR_NONE);

        return;
    }

    // Shift+Backspace: the cursor's cell alone; Ctrl+Backspace, scrolled
    // back to
    if ( (!alt) &&
         (ImGui::IsKeyPressed(ImGuiKey_Backspace)) )
    {
        if (ctrl)
        {
            m_scroll_to(m_row_key(rows[static_cast<std::size_t>(cursor.row)]),
                        columns[static_cast<std::size_t>(cursor.column)].id);
        }
        else if (shift)
        {
            m_go(rows,
                 columns,
                 cursor,
                 cursor,
                 cursor,
                 false,
                 CURSOR_NONE);
        }

        return;
    }

    // Ctrl+.: the cursor to the range's next corner, clockwise - the
    // range kept, from the corner across from it
    if ( (ctrl)  &&
         (!alt)  &&
         (ImGui::IsKeyPressed(ImGuiKey_Period,
                              false)) )
    {
        const int      top        = std::min(from.row,
                                             to.row);
        const int      bottom     = std::max(from.row,
                                             to.row);
        const int      left       = std::min(from.column,
                                             to.column);
        const int      rightmost  = std::max(from.column,
                                             to.column);
        const DNavCell corners[4] = { DNavCell{ top, left },
                                      DNavCell{ top, rightmost },
                                      DNavCell{ bottom, rightmost },
                                      DNavCell{ bottom, left } };
        int            at         = 3;

        for (int i = 0; i < 4; ++i)
        {
            if (cursor == corners[i])
            {
                at = i;

                break;
            }
        }

        const DNavCell there  = corners[(at + 1) % 4];
        const DNavCell across = corners[(at + 3) % 4];

        m_go(rows,
             columns,
             there,
             there,
             across,
             false,
             CURSOR_NONE);

        return;
    }

    // F2: the cursor's row renamed, in place - the one text a row has;
    // Space: the cursor's bit flipped, as a click flips it
    const bool renames = ( (!ctrl)   &&
                           (!alt)    &&
                           (!shift)  &&
                           (ImGui::IsKeyPressed(ImGuiKey_F2,
                                                false)) );
    const bool flips   = ( (!ctrl)   &&
                           (!alt)    &&
                           (!shift)  &&
                           (ImGui::IsKeyPressed(ImGuiKey_Space,
                                                false)) );

    // ... the cursor's own, never a row it stands in for
    if ( ( (!renames) &&
           (!flips) ) ||
         (!placed) )
    {
        return;
    }

    const std::size_t index = rows[static_cast<std::size_t>(cursor.row)];
    const DGridRow&   each  = m_layout.rows[index];
    const DNavColumn& here  = columns[static_cast<std::size_t>(cursor.column)];
    option_set        payload;

    if (renames)
    {
        if (each.kind == DShown::sheet)
        {
            payload.set("value",
                        static_cast<long>(each.resolved->id));
            m_frame.post("rename.grid",
                         std::move(payload));
        }

        return;
    }

    if (here.index < 0)
    {
        return;
    }

    const DColumn& below = m_column_at(here.index);

    if ( (below.collapsed) ||
         (below.unused) )
    {
        return;
    }

    if (each.kind == DShown::probe)
    {
        payload.set("value",
                    static_cast<long>(below.lsb));
        payload.set("row",
                    static_cast<long>(m_row_key(index)));
        m_frame.post("grid.probe",
                     std::move(payload));
    }
    else if (each.kind == DShown::sheet)
    {
        payload.set("target",
                    static_cast<long>(each.resolved->id));
        payload.set("value",
                    static_cast<long>(below.lsb));
        m_frame.post("grid.toggle",
                     std::move(payload));
    }

    return;
}

/*
DPainter::m_next_sheet
  Ctrl+Page Down and Ctrl+Page Up: the sheet after this one, or before, in
its tab row - no further than its ends, as Excel's sheets go - or, for a
sheet alone in its row, in its workspace.
*/
void DPainter::m_next_sheet(
    int _step
)
{
    const ImGuiWindow* host = ImGui::GetCurrentWindow()->ParentWindow;

    // sheet_of
    //   the document a window shows, by its name's key: "###doc" and a
    // number; 0 for any other window.
    auto sheet_of = [](const ImGuiWindow* _window)
    {
        if (_window == nullptr)
        {
            return 0;
        }

        const std::string name(_window->Name);
        const std::size_t key = name.rfind("###doc");

        if ( (key == std::string::npos)  ||
             (key + 6 >= name.size())    ||
             (name.find_first_not_of("0123456789",
                                     key + 6) !=
              std::string::npos) )
        {
            return 0;
        }

        return std::atoi(name.c_str() + key + 6);
    };

    if ( (host != nullptr)            &&
         (host->DockNode != nullptr)  &&
         (host->DockNode->TabBar != nullptr) )
    {
        const ImGuiTabBar* bar    = host->DockNode->TabBar;
        int                at     = -1;
        bool               others = false;

        for (int i = 0; i < bar->Tabs.Size; ++i)
        {
            if (bar->Tabs[i].Window == host)
            {
                at = i;
            }
            else if (sheet_of(bar->Tabs[i].Window) != 0)
            {
                others = true;
            }
        }

        if ( (at >= 0) &&
             (others) )
        {
            for (int i = at + _step;
                 ( (i >= 0) &&
                   (i < bar->Tabs.Size) );
                 i += _step)
            {
                const int id = sheet_of(bar->Tabs[i].Window);

                if (id != 0)
                {
                    option_set payload;

                    payload.set("value",
                                static_cast<long>(id));
                    m_frame.post("doc.activate",
                                 std::move(payload));

                    break;
                }
            }

            return;
        }
    }

    m_frame.post((_step > 0) ? "doc.next" : "doc.previous",
                 option_set{});

    return;
}

/**
 * @brief The ids of the sheet's rows a range of the grid covers, in the order
 *        shown, commas between them.
 *
 * @param[in] _layout  the frame's layout.
 * @param[in] _rows    the cursor's rows, as indexes into the layout's.
 * @param[in] _from    the range's first corner's row, among the cursor's.
 * @param[in] _to      its other corner's.
 * @return the ids; empty where it covers none of the sheet's.
 */
std::string
covered_ids(
    const DLayout&                  _layout,
    const std::vector<std::size_t>& _rows,
    int                             _from,
    int                             _to
)
{
    const int   top    = std::min(_from,
                                  _to);
    const int   bottom = std::max(_from,
                                  _to);
    std::string covered;

    for (int r = top; r <= bottom; ++r)
    {
        const DGridRow& each =
            _layout.rows[_rows[static_cast<std::size_t>(r)]];

        // one of the sheet's
        if (each.kind == DShown::sheet)
        {
            covered += (covered.empty() ? "" : ",") +
                       format_dec(static_cast<DU64>(each.resolved->id));
        }
    }

    return covered;
}

/**
 * @brief The bits a range of the grid's columns covers.
 *
 * @param[in]  _layout   the frame's layout.
 * @param[in]  _columns  the cursor's columns.
 * @param[in]  _from     the range's first corner's column, among them.
 * @param[in]  _to       its other corner's.
 * @param[out] _low      receives the lowest bit; -1 where it covers none.
 * @param[out] _high     receives the highest.
 */
void
covered_bits(
    const DLayout&                 _layout,
    const std::vector<DNavColumn>& _columns,
    int                            _from,
    int                            _to,
    int&                           _low,
    int&                           _high
)
{
    const int left      = std::min(_from,
                                   _to);
    const int rightmost = std::max(_from,
                                   _to);

    _low  = -1;
    _high = -1;

    for (int c = left; c <= rightmost; ++c)
    {
        const DNavColumn& each = _columns[static_cast<std::size_t>(c)];

        // a column of bits
        if (each.index >= 0)
        {
            const DColumn& bits = _layout.columns[static_cast<std::size_t>(
                each.index)];

            _low  = (_low < 0) ? bits.lsb : std::min(_low,
                                                     bits.lsb);
            _high = std::max(_high,
                             bits.msb);
        }
    }

    return;
}

/*
DPainter::m_go
  The cursor put on a cell, with the range selected from one corner to
another, as one event: the cells by the cursor's names for them; the rows
of the sheet's the range covers, in the order shown, and the bits it
covers, so the window selects them as the grid shows them; and the column a
run of Tabs began in. The cell the key moved - the rightmost corner, when Shift
moved it - is scrolled into view once the event has been applied.
*/
void DPainter::m_go(
    const std::vector<std::size_t>& _rows,
    const std::vector<DNavColumn>&  _columns,
    const DNavCell&                 _cursor,
    const DNavCell&                 _from,
    const DNavCell&                 _to,
    bool                            _shown_to,
    int                             _tab
)
{
    // key_of / id_of
    //   a cell's row and column, as the cursor names them.
    auto key_of = [this, &_rows](const DNavCell& _cell)
    {
        return static_cast<long>(
            m_row_key(_rows[static_cast<std::size_t>(_cell.row)]));
    };

    auto id_of = [&_columns](const DNavCell& _cell)
    {
        return static_cast<long>(
            _columns[static_cast<std::size_t>(_cell.column)].id);
    };

    option_set payload;

    payload.set("target",
                std::string("cursor"));
    payload.set("row",
                key_of(_cursor));
    payload.set("column",
                id_of(_cursor));

    if ( (_from != _cursor) ||
         (_to != _cursor) )
    {
        payload.set("from_row",
                    key_of(_from));
        payload.set("from_column",
                    id_of(_from));
        payload.set("to_row",
                    key_of(_to));
        payload.set("to_column",
                    id_of(_to));
    }

    // the sheet's rows the range covers, in the order shown
    if (_from.row != _to.row)
    {
        payload.set("rows",
                    covered_ids(m_layout,
                                _rows,
                                _from.row,
                                _to.row));
    }

    // ... and its bits, when it is more than one cell
    int low  = -1;
    int high = -1;

    covered_bits(m_layout,
                 _columns,
                 _from.column,
                 _to.column,
                 low,
                 high);

    if ( (low >= 0) &&
         (_from != _to) )
    {
        payload.set("low",
                    static_cast<long>(low));
        payload.set("high",
                    static_cast<long>(high));
    }

    if (_tab != CURSOR_NONE)
    {
        payload.set("tab",
                    static_cast<long>(_tab));
    }

    m_frame.post("grid.cursor",
                 std::move(payload));

    // in view, once it is there
    DReveal&        pending    = the_reveal();
    const DNavCell& shown_cell = _shown_to ? _to : _cursor;

    pending.row    = static_cast<int>(key_of(shown_cell));
    pending.column = static_cast<int>(id_of(shown_cell));
    pending.frames = 4;

    return;
}

/*
DPainter::m_scroll_to
  A cell scrolled into view, as little as it takes: below the heading, and
right of the name and value columns - which are always in view.
*/
void DPainter::m_scroll_to(
    int _row,
    int _column
)
{
    const int index = m_row_index(_row);

    if (index < 0)
    {
        return;
    }

    const ImRect inner = ImGui::GetCurrentWindow()->InnerRect;
    const float  top   = m_row_y(static_cast<std::size_t>(index));
    float        down  = 0.0f;

    if (top < m_rows_top)
    {
        down = top - m_rows_top;
    }
    else if (top + m_layout.row_h > inner.Max.y)
    {
        down = std::min(top - m_rows_top,
                        top + m_layout.row_h - inner.Max.y);
    }

    if (down != 0.0f)
    {
        ImGui::SetScrollY(ImGui::GetScrollY() + down);
    }

    const int at = m_column_index(_column);

    if (at < 0)
    {
        return;
    }

    const DColumn& each   = m_column_at(at);
    const float    left   = m_cells_x(each.x);
    const float    right  = m_cells_x(each.x + each.w);
    float          across = 0.0f;

    if (left < m_cells_left)
    {
        across = left - m_cells_left;
    }
    else if (right > inner.Max.x)
    {
        across = std::min(left - m_cells_left,
                          right - inner.Max.x);
    }

    if (across != 0.0f)
    {
        ImGui::SetScrollX(ImGui::GetScrollX() + across);
    }

    return;
}

/*
DPainter::m_cursor_mark
  The cursor's cell, outlined as Excel outlines its active cell: in the
accent, faded while the grid does not have the keyboard.
*/
void DPainter::m_cursor_mark()
{
    const int active = active_row(m_model);
    const int index  = m_row_index(active);

    if (index < 0)
    {
        return;
    }

    const float top = m_row_y(static_cast<std::size_t>(index));

    if ( (top + m_layout.row_h < m_rows_top) ||
         (top > m_view_max.y) )
    {
        return;
    }

    const int id = m_model.ui.cursor_column;
    ImVec2    min(0.0f,
                  top);
    ImVec2    max(0.0f,
                  top + m_layout.row_h);
    ImVec2    clip_min(m_cells_left,
                       m_rows_top);
    ImVec2 clip_max = m_view_max;

    if ( (id == CURSOR_NAME) ||
         (id == CURSOR_VALUE) )
    {
        const bool  names = (id == CURSOR_NAME);
        const float width = names ? m_layout.name_w : m_layout.value_w;

        if (width <= 0.0f)
        {
            return;
        }

        min.x    = names ? m_name_x() : m_value_x();
        max.x    = min.x + width;
        clip_min = ImVec2(m_view_min.x,
                          m_rows_top);
        clip_max = ImVec2(m_cells_left,
                          m_view_max.y);
    }
    else
    {
        const int at = m_column_index(id);

        if (at < 0)
        {
            return;
        }

        const DColumn& each = m_column_at(at);

        min.x = m_cells_x(each.x);
        max.x = m_cells_x(each.x + each.w);
    }

    // thicker than a range's outline, and over the cell's own edge, so it
    // reads among the range's cells
    const float thick  = std::max(2.0f,
                                  std::floor(3.0f * ui_scale()));
    const DRgba accent = m_colours.accent;
    const ImU32 ink    = m_keyboard
                             ? to_u32(accent)
                             : to_u32(with_alpha(accent,
                                                 channel(accent,
                                                         3) * 0.5f));
    const float inset  = thick * 0.5f - 1.0f;

    m_list->PushClipRect(clip_min,
                         clip_max,
                         true);
    m_list->AddRect(ImVec2(min.x + inset,
                           min.y + inset),
                    ImVec2(max.x - inset,
                           max.y - inset),
                    ink,
                    0.0f,
                    0,
                    thick);
    m_list->PopClipRect();

    return;
}

/*
DPainter::m_remember
  The rows' ids and labels, the columns and the special rows as drawn, kept in
the grid's sighting.
*/
void DPainter::m_remember() const
{
    DSighting& seen = the_sighting();

    seen.drawn        = true;
    seen.origin       = m_origin;
    seen.view_min     = m_view_min;
    seen.name_w       = m_layout.name_w;
    seen.value_w      = m_layout.value_w;
    seen.values_first = m_layout.values_first;
    seen.band_h       = m_layout.band_h;
    seen.ruler_h      = m_layout.ruler_h;
    seen.header_h     = m_layout.header_h;
    seen.row_h        = m_layout.row_h;
    seen.end          = m_cells_x(m_layout.cells_w);
    seen.room         = m_layout.room;
    seen.columns      = m_layout.columns;
    seen.ids.clear();
    seen.specials.clear();
    seen.tops.clear();
    seen.names.clear();
    seen.add   = -1;
    seen.child = -1;
    seen.add_x = m_name_x() + 6.0f + ImGui::CalcTextSize("+").x +
                 ADD_NEW_GAP * ui_scale() +
                 ImGui::CalcTextSize(ADD_NEW_LABEL).x * 0.5f;
    seen.buttons.clear();
    seen.labels  = m_written;
    seen.ends    = m_written_end;
    seen.notes   = m_noted;
    seen.painted = m_painted;

    for (const DNameButton& each : m_buttons)
    {
        seen.buttons.push_back(ImVec2((each.min.x + each.max.x) * 0.5f,
                                      (each.min.y + each.max.y) * 0.5f));
    }

    for (const DGridRow& each : m_layout.rows)
    {
        const bool sheet_row = (each.kind == DShown::sheet);

        if (each.kind == DShown::add)
        {
            seen.add = static_cast<int>(seen.ids.size());
        }

        if (each.kind == DShown::child)
        {
            seen.child = static_cast<int>(seen.ids.size());
        }

        seen.tops.push_back(m_row_y(seen.ids.size()));
        seen.ids.push_back(sheet_row ? each.resolved->id : 0);
        seen.specials.push_back((each.special != nullptr) ? each.special->id
                                                          : 0);

        // a special row: what it says, in view or not, for grid_special
        if ( (each.special != nullptr) &&
             (seen.ids.size() <= seen.labels.size()) )
        {
            const std::size_t at = seen.ids.size() - 1;

            seen.labels[at] = m_special_label(each);
            seen.notes[at]  = (each.kind == DShown::probe)
                                  ? m_probe_text()
                                  : format_dec(static_cast<DU64>(
                                        m_allocated_of(each))) +
                                        " of " +
                                        format_dec(static_cast<DU64>(
                                            m_doc.width));
        }

        seen.names.push_back(sheet_row ? m_name_left(*each.resolved)
                           : (each.special != nullptr) ? m_special_left(each)
                                                       : m_name_x() + 6.0f);
    }

    return;
}

/*
DPainter::m_follow_reveal
  A cell the keyboard moved the cursor to is scrolled into view once the
cursor is there, waiting a few frames for it.
*/
void DPainter::m_follow_reveal()
{
    DReveal& pending = the_reveal();

    if (pending.frames > 0)
    {
        const DUiState& ui = m_model.ui;

        if ( ( (ui.cursor_row == pending.row) &&
               (ui.cursor_column == pending.column) ) ||
             ( (ui.to_row == pending.row) &&
               (ui.to_column == pending.column) ) )
        {
            m_scroll_to(pending.row,
                        pending.column);
            pending.frames = 0;
        }
        else
        {
            --pending.frames;
        }
    }

    return;
}

/*
DPainter::m_columns_in_view
  The columns in view: from the first whose right edge is past the pinned
columns, to the first whose left edge is past the view; and the first column
neither collapsed nor unused.
*/
void DPainter::m_columns_in_view()
{
    const float shown_from = m_cells_left - m_cells_x(0.0f);
    const float shown_to   = m_view_max.x - m_cells_x(0.0f);

    m_first_column = static_cast<std::size_t>(
        std::upper_bound(m_layout.columns.begin(),
                         m_layout.columns.end(),
                         shown_from,
                         [](float _at, const DColumn& _each)
                         {
                             return (_at < _each.x + _each.w);
                         }) -
        m_layout.columns.begin());
    m_last_column  = static_cast<std::size_t>(
        std::upper_bound(m_layout.columns.begin(),
                         m_layout.columns.end(),
                         shown_to,
                         [](float _at, const DColumn& _each)
                         {
                             return (_at < _each.x);
                         }) -
        m_layout.columns.begin());
    m_first_plain  = m_layout.columns.size();

    for (std::size_t i = 0; i < m_layout.columns.size(); ++i)
    {
        if ( (!m_layout.columns[i].collapsed) &&
             (!m_layout.columns[i].unused) )
        {
            m_first_plain = i;

            break;
        }
    }

    return;
}

/*
DPainter::m_find_hot
  What the mouse is over, so the edges it would drag can light up, the add
row's label show that a press there adds, and a button light.
*/
void DPainter::m_find_hot()
{
    if (ImGui::IsWindowHovered())
    {
        const ImVec2 mouse = ImGui::GetMousePos();
        const DSpot  under = m_at(mouse);

        m_edge_hot     = under.edge;
        m_boundary_hot = under.boundary;
        m_add_hot      = ( (under.row >= 0)   &&
                           (m_row_at(under.row).kind ==
                            DShown::add)      &&
                           (under.name)       &&
                           (under.edge == 0)  &&
                           (mouse.x < m_add_end()) );
        m_button_hot   = under.by;
    }

    return;
}

/*
DPainter::m_draw_cells
  Each row's cells in view, then the column under the mouse lit across every
row.
*/
void DPainter::m_draw_cells()
{
    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        const float top = m_row_y(i);

        if ( (top + m_layout.row_h < m_rows_top) ||
             (top > m_view_max.y) )
        {
            continue;
        }

        m_row_cells(i,
                    m_layout.rows[i]);
    }

    // the hovered column, across every row
    if (m_model.ui.hover_bit >= 0)
    {
        for (std::size_t c = m_first_column; c < m_last_column; ++c)
        {
            const DColumn& each = m_layout.columns[c];

            if ( (m_model.ui.hover_bit >= each.lsb) &&
                 (m_model.ui.hover_bit <= each.msb) )
            {
                m_list->AddRectFilled(ImVec2(m_cells_x(each.x),
                                             m_rows_top),
                                      ImVec2(m_cells_x(each.x + each.w),
                                             m_row_y(m_layout.rows.size())),
                                      to_u32(m_colours.hover));
            }
        }
    }

    return;
}

/*
DPainter::m_draw_pinned
  The pinned name and value columns' ground, over the cells scrolled beneath
them, and each row's label in view.
*/
void DPainter::m_draw_pinned()
{
    m_list->AddRectFilled(ImVec2(m_view_min.x,
                                 m_rows_top),
                          ImVec2(m_cells_left,
                                 m_view_max.y),
                          ImGui::GetColorU32(ImGuiCol_ChildBg));
    m_rows_background();

    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        const float top = m_row_y(i);

        if ( (top + m_layout.row_h < m_rows_top) ||
             (top > m_view_max.y) )
        {
            continue;
        }

        m_row_label(i,
                    m_layout.rows[i]);
    }

    return;
}

/*
DPainter::m_draw_notes
  What each row with no bits writes over its cells, for each such row in
view.
*/
void DPainter::m_draw_notes()
{
    for (std::size_t i = 0; i < m_layout.rows.size(); ++i)
    {
        const float top = m_row_y(i);

        if ( (m_text_row(m_layout.rows[i]))        &&
             (top + m_layout.row_h >= m_rows_top)  &&
             (top <= m_view_max.y) )
        {
            m_row_note(i,
                       m_layout.rows[i]);
        }
    }

    return;
}

/*
DPainter::m_draw_heading
  The heading, then the band edges again, above the heading's fill.
*/
void DPainter::m_draw_heading()
{
    m_header();

    if ( (m_grid.lines) &&
         (m_grid.segments.show) )
    {
        for (std::size_t i = std::max<std::size_t>(1, m_first_column);
             i < m_last_column;
             ++i)
        {
            if (m_layout.columns[i - 1].segment != m_layout.columns[i].segment)
            {
                const float x = m_cells_x(m_layout.columns[i].x);

                if (x >= m_cells_left)
                {
                    draw_line(m_list,
                              ImVec2(x,
                                     m_view_min.y),
                              ImVec2(x,
                                     m_rows_top),
                              m_grid.segments);
                }
            }
        }
    }

    return;
}

/*
DPainter::run
  The columns in view are found first, and the buttons over the name column laid
out, so what the mouse is over can light. Then the rows' grounds, the cells, the
hovered column, the pinned name and value columns over the cells scrolled
beneath them, the lines through both, what a row with no bits writes over its
cells, and the cursor; the heading last, pinned over all of it. Only then is the
input read, from the grid's button, and what was drawn remembered for grid_spot.
*/
void DPainter::run()
{
    m_origin   = ImGui::GetCursorScreenPos();
    m_view_min = ImGui::GetWindowPos();
    m_view_max = ImVec2(m_view_min.x + ImGui::GetWindowSize().x,
                        m_view_min.y + ImGui::GetWindowSize().y);

    m_cells_left = m_view_min.x + m_layout.name_w + m_layout.value_w;
    m_rows_top   = m_view_min.y + m_layout.header_h;
    m_keyboard   = m_has_keyboard();

    m_follow_reveal();
    m_columns_in_view();

    // the buttons over the name column, which what follows finds the mouse
    // on; and room for what the rows write
    m_place_buttons();
    m_written.assign(m_layout.rows.size(),
                     std::string());
    m_written_end.assign(m_layout.rows.size(),
                         0.0f);
    m_noted.assign(m_layout.rows.size(),
                   std::string());
    m_painted.assign(m_layout.rows.size(),
                     DCellsDrawn{});
    m_find_hot();

    // the rows region: below the heading; the cells, right of the pinned
    // columns
    m_list->PushClipRect(ImVec2(m_view_min.x,
                                m_rows_top),
                         m_view_max,
                         true);
    m_rows_background();
    m_list->PushClipRect(ImVec2(m_cells_left,
                                m_rows_top),
                         m_view_max,
                         true);
    m_draw_cells();
    m_list->PopClipRect();

    // the pinned name and value columns, over cells scrolled beneath them
    m_list->PushClipRect(ImVec2(m_view_min.x,
                                m_rows_top),
                         ImVec2(m_cells_left,
                                m_view_max.y),
                         true);
    m_draw_pinned();
    m_list->PopClipRect();

    // the lines, over the cells and through the pinned columns
    m_list->PushClipRect(ImVec2(m_view_min.x,
                                m_view_min.y),
                         m_view_max,
                         true);
    m_lines();
    m_list->PopClipRect();

    // what a row with no bits writes over its cells, over the lines
    m_list->PushClipRect(ImVec2(m_cells_left,
                                m_rows_top),
                         m_view_max,
                         true);
    m_draw_notes();
    m_list->PopClipRect();
    m_list->PopClipRect();

    // the cursor's cell, over the lines; the heading, pinned over all of it
    m_cursor_mark();
    m_list->PushClipRect(m_view_min,
                         m_view_max,
                         true);
    m_draw_heading();
    m_list->PopClipRect();

    m_interact();
    m_remember();

    return;
}

/**
 * @brief A row's index among those a grid last drew.
 *
 * @param[in] _seen     the sighting the grid kept.
 * @param[in] _special  whether the row is a probe or usage row.
 * @param[in] _row      its id; 0 for none.
 * @return the index; -1 for a row not drawn.
 */
int
sighted_index(
    const DSighting& _seen,
    bool             _special,
    int              _row
)
{
    for (std::size_t i = 0; i < _seen.ids.size(); ++i)
    {
        const int id = _special ? _seen.specials[i] : _seen.ids[i];

        if ( (_row != 0) &&
             (id == _row) )
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

/**
 * @brief The column a grid last drew a bit in.
 *
 * @param[in] _seen  the sighting the grid kept.
 * @param[in] _bit   the bit.
 * @return the column; `nullptr` for a bit not drawn.
 */
const DColumn*
sighted_column(
    const DSighting& _seen,
    int              _bit
)
{
    for (const DColumn& each : _seen.columns)
    {
        if ( (_bit >= each.lsb) &&
             (_bit <= each.msb) )
        {
            return &each;
        }
    }

    return nullptr;
}

}  // anonymous namespace

/*
draw_grid
  The grid fills what is left of its panel, in a child window of its own so
it scrolls by itself.
*/
void
draw_grid(
    DModel&      _model,
    imgui_frame& _frame
)
{
    // this document's state, while its grid is drawn
    drawing()    = _model.id;
    drawn_last() = _model.id;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        ImVec2(0.0f,
                               0.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg,
                          ImGui::GetStyleColorVec4(ImGuiCol_ChildBg));

    // ImGui's own navigation stays out of the grid, whose keys move its
    // cursor
    if (ImGui::BeginChild("##bitgrid",
                          ImVec2(0.0f,
                                 0.0f),
                          ImGuiChildFlags_None,
                          ImGuiWindowFlags_HorizontalScrollbar |
                              ImGuiWindowFlags_NoNavInputs))
    {
        // the width to fill: the view's, less a vertical scroll bar
        const float   room  = ImGui::GetCurrentWindow()->InnerRect.GetWidth();
        const DLayout shape = lay_out(_model,
                                      room);
        DPainter      paint(_model,
                            _frame,
                            shape);

        paint.run();
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    return;
}

/*
grid_keyboard
  Whether a grid has the keyboard this frame, and takes its keys: the
window's own shortcuts leave it F2.
*/
bool
grid_keyboard()
{
    return (keyboard_frame() == ImGui::GetFrameCount());
}

/*
grid_spot
  The last frame's geometry, asked about by part: a row's name or a bit's
cell by the row's id - a special row's, "special" and "special.cell", by
its id among the special rows - a band or a ruler boundary by a bit it
holds, the pinned columns' edges and the buttons over the name column by
name; and "below", the room below the rows of the tree, where there is
any.
*/
DGridPoint
grid_spot(
    const std::string& _part,
    int                _row,
    int                _bit
)
{
    return grid_spot(drawn_last(),
                     _part,
                     _row,
                     _bit);
}

/*
grid_spot
  Read from the sighting the document's grid kept when it was last drawn: the
row's index and the column its bit is shown in are found first, then the part's
point within them.
  Long on purpose: a dispatch over the parts a test asks for, a case for each.
*/
DGridPoint
grid_spot(
    int                _document,
    const std::string& _part,
    int                _row,
    int                _bit
)
{
    const DSighting& seen = states()[_document].seen;
    DGridPoint       out;

    if (!seen.drawn)
    {
        return out;
    }

    // the row's index, and the column a bit is shown in
    const int      index   = sighted_index(seen,
                                           _part.compare(0,
                                                         7,
                                                         "special") == 0,
                                           _row);
    const DColumn* holding = sighted_column(seen,
                                            _bit);
    const float    cells   = seen.origin.x + seen.name_w + seen.value_w;
    const float    middle  = (index >= 0)
                               ? seen.tops[static_cast<std::size_t>(index)] +
                                     seen.row_h * 0.5f
                               : 0.0f;
    const float    first   = seen.view_min.y + seen.header_h +
                             seen.row_h * 0.5f;

    if ( ( (_part == "name") ||
           (_part == "special") ) &&
         (index >= 0) )
    {
        out = DGridPoint{ true,
                          seen.names[static_cast<std::size_t>(index)] + 4.0f,
                          middle };
    }
    else if ( (_part == "below") &&
              (seen.add >= 0) )
    {
        // between the add row and the first row after it
        const float from = seen.tops[static_cast<std::size_t>(seen.add)] +
                           seen.row_h;
        const float to   = (static_cast<std::size_t>(seen.add) + 1 <
                            seen.tops.size())
                               ? seen.tops[static_cast<std::size_t>(seen.add) +
                                           1]
                               : from;

        out = DGridPoint{ to - from >= seen.row_h,
                          seen.view_min.x + 12.0f,
                          (from + to) * 0.5f };
    }
    else if ( ( (_part == "cell") ||
                (_part == "special.cell") )  &&
              (index >= 0)                   &&
              (holding != nullptr) )
    {
        out = DGridPoint{ true, cells + holding->x + holding->w * 0.5f,
                          middle };
    }
    else if ( (_part == "band")     &&
              (holding != nullptr)  &&
              (seen.band_h > 0.0f) )
    {
        out = DGridPoint{ true, cells + holding->x + holding->w * 0.5f,
                          seen.view_min.y + seen.band_h * 0.5f };
    }
    else if ( (_part == "boundary")  &&
              (holding != nullptr)   &&
              (seen.ruler_h > 0.0f) )
    {
        out = DGridPoint{ true, cells + holding->x + holding->w,
                          seen.view_min.y + seen.band_h +
                              seen.ruler_h * 0.5f };
    }
    else if (_part == "edge.name")
    {
        out = DGridPoint{ seen.name_w > 0.0f,
                          seen.view_min.x + seen.name_w +
                          (seen.values_first ? seen.value_w : 0.0f),
                          first };
    }
    else if (_part == "edge.value")
    {
        out = DGridPoint{ seen.value_w > 0.0f,
                          seen.view_min.x + seen.value_w +
                          (seen.values_first ? 0.0f : seen.name_w),
                          first };
    }
    else if ( (_part == "heading") &&
              (seen.name_w > 0.0f) )
    {
        // where "symbol" is written, under the buttons over the column
        out = DGridPoint{ true,
                          seen.view_min.x + 12.0f +
                              (seen.values_first ? seen.value_w : 0.0f),
                          seen.view_min.y + seen.header_h - 6.0f };
    }
    else if (_part == "end")
    {
        out = DGridPoint{ true, seen.end, first };
    }
    else if (_part == "room")
    {
        out = DGridPoint{ true, seen.view_min.x + seen.room, first };
    }
    else if ( (_part == "child")  &&
              (seen.child >= 0)   &&
              (seen.name_w > 0.0f) )
    {
        out = DGridPoint{ true,
                          seen.view_min.x + seen.name_w * 0.5f,
                          seen.origin.y + seen.header_h +
                              (static_cast<float>(seen.child) + 0.5f) *
                                  seen.row_h };
    }
    else if ( (_part == "add")  &&
              (seen.add >= 0)   &&
              (seen.name_w > 0.0f) )
    {
        out = DGridPoint{ true,
                          seen.add_x,
                          seen.origin.y + seen.header_h +
                              (static_cast<float>(seen.add) + 0.5f) *
                                  seen.row_h };
    }
    else if (_part.compare(0,
                           9,
                           "names_by.") == 0)
    {
        const std::string which  = _part.substr(9);
        const std::size_t button = (which == "symbol") ? 0u
                                 : (which == "name")   ? 1u
                                 : (which == "value")  ? 2u
                                                       : 3u;

        if (button < seen.buttons.size())
        {
            out = DGridPoint{ true,
                              seen.buttons[button].x,
                              seen.buttons[button].y };
        }
    }

    return out;
}

/*
grid_written
  What the last frame wrote for a row of the sheet's, found by its id among
the rows it drew: the name column's text before it was fitted, and where
the fitted text ended; and what a row with no bits wrote over its cells.
*/
DGridText
grid_written(
    int _row
)
{
    return grid_written(drawn_last(),
                        _row);
}

/*
grid_columns
  From the sighting the document's grid kept when it was last drawn: the symbols
and value columns in the order shown, and the bits from after them to where the
columns end, within the room.
*/
DGridColumnsSeen
grid_columns(
    int _document
)
{
    const auto       found = states().find(_document);
    DGridColumnsSeen out;

    if ( (found == states().end()) ||
         (!found->second.seen.drawn) )
    {
        return out;
    }

    const DSighting& seen  = found->second.seen;
    const float      left  = seen.view_min.x;
    const float      after = left + seen.name_w + seen.value_w;

    out.found        = true;
    out.symbols_from = left + (seen.values_first ? seen.value_w : 0.0f);
    out.symbols_to   = out.symbols_from + seen.name_w;
    out.values_from  = left + (seen.values_first ? 0.0f : seen.name_w);
    out.values_to    = out.values_from + seen.value_w;
    out.bits_from    = after;
    out.bits_to      = std::max(after,
                                std::min(seen.end,
                                         left + seen.room));

    return out;
}

/*
grid_special
  What the last frame wrote for a special row, found by its id among the
special rows: its name - "probe", "allocated", "allocated in" a group -
and its value: the probe's, or how many bits it counts allocated, "N of
W".
*/
DGridText
grid_special(
    int _special
)
{
    const DSighting& seen = states()[drawn_last()].seen;
    DGridText        out;

    for (std::size_t i = 0; i < seen.specials.size(); ++i)
    {
        if ( (_special != 0)                 &&
             (seen.specials[i] == _special)  &&
             (i < seen.labels.size()) )
        {
            out.found = true;
            out.label = seen.labels[i];
            out.note  = (i < seen.notes.size()) ? seen.notes[i]
                                                : std::string();

            break;
        }
    }

    return out;
}

/*
grid_written
  From the sighting the document's grid kept when it was last drawn: the row's
label, where it ends, its note and how its cells were painted.
*/
DGridText
grid_written(
    int _document,
    int _row
)
{
    const DSighting& seen = states()[_document].seen;
    DGridText        out;

    for (std::size_t i = 0; i < seen.ids.size(); ++i)
    {
        if ( (_row != 0)               &&
             (seen.ids[i] == _row)     &&
             (i < seen.labels.size())  &&
             (!seen.labels[i].empty()) )
        {
            out.found = true;
            out.label = seen.labels[i];
            out.end   = (i < seen.ends.size()) ? seen.ends[i] : 0.0f;
            out.note  = (i < seen.notes.size()) ? seen.notes[i]
                                                : std::string();

            if (i < seen.painted.size())
            {
                out.digits   = seen.painted[i].digits;
                out.coloured = seen.painted[i].coloured;
                out.plain    = seen.painted[i].plain;
            }

            break;
        }
    }

    return out;
}

}  // namespace gui
}  // namespace bitwisedom
