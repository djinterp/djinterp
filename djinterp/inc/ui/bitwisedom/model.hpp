/*******************************************************************************
* djinterp [tools]                                                     model.hpp
*
* A document's state: its sheet, what it resolves to, its history, and how
* it is being looked at.
*   The application is a loop of the uxoxo kind: the state is drawn, the
* drawing posts events, and after the frame the events are applied to the
* state - never during it. Everything a renderer needs to read is here; the
* one thing renderers write directly is what this frame found - what the
* mouse is over, and whether the operation's preview is in view - which
* is not state the user can undo but a fact about this frame.
*   The caches - the generated header, the operation preview - are
* computed when first wanted after a change, and dropped by the next one.
* The order the rows are shown in is worked out with every resolution: the
* sheet's own, or each group's rows sorted.
*   The grid's CURSOR is a spreadsheet's active cell: a row - of the
* sheet's, or a probe or usage row - and a column - the names', the
* values', or a bit's - with the range selected from it, as Excel keeps
* them. The rows the range covers are the selection, the cursor's row
* first, and the bits it covers the block of cells selected; a selection
* made elsewhere, in the tree, say, takes the cursor with it.
*   Four requests last one frame: opening the context menu, giving a
* rename's field the keyboard, giving it back to the tree's "Add child..."
* field a name was just entered in, and fitting the grid's name column to
* the names of a sheet just imported. The frame they are drawn in clears
* them.
*   The theme and the colour scheme are the window's (shell.hpp), copied
* into every document so its look - the sheet's colours with what it
* leaves automatic filled in from them - is what every renderer draws with.
*
* HOW TO USE
* ----------
*   A model holds one document: its sheet, its resolution, its history and
* its ui_state. Edits go through the app (app.hpp), which keeps undo; a view
* reads the model to build the interface (view.hpp).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A sheet's settings are
* settings.hpp's.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/ui/bitwisedom/model.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_UI_BITWISEDOM_MODEL_HPP
#define DJINTERP_UI_BITWISEDOM_MODEL_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// bitwisedom
#include "../../djinterp/tools/bitwisedom/codegen.hpp"  // DGenerated
#include "../../djinterp/tools/bitwisedom/history.hpp"  // DHistory
#include "../../djinterp/tools/bitwisedom/ops.hpp"      // DOpPreview
#include "../../djinterp/tools/bitwisedom/resolve.hpp"  // DResolution
#include "../../djinterp/tools/bitwisedom/sheet.hpp"    // DSheet


namespace bitwisedom
{
namespace gui
{

// CURSOR_NAME / CURSOR_VALUE / CURSOR_NONE
//   constants: the grid cursor's column on the name column, on the value
// column - a column of bits is its lowest bit - and no column at all.
const int CURSOR_NAME  = -1;
const int CURSOR_VALUE = -2;
const int CURSOR_NONE  = -9;

/**
 * @brief A probe or usage row as the cursor names its row: below zero,
 *        where a row of the sheet's is its id, above it.
 *
 * @param[in] _id  the row's id among the special rows, from 0.
 * @return the cursor's row for it, -1 - _id.
 */
inline
int
special_cursor(
    int _id
)
{
    return (-1 - _id);
}

/**
 * @brief The special row the cursor's row names, as special_cursor made it.
 *
 * @param[in] _row  the cursor's row.
 * @return the special row's id, from 0; -1 for a row of the sheet's, or
 *         none.
 */
inline
int
cursor_special(
    int _row
)
{
    return (_row < 0) ? (-1 - _row) : -1;
}

// DNodeDraft
//   struct: the row the Add node window is making, in one document: the
// row itself - a group, or a symbol of any definition - the group or
// range it goes into, 0 for the sheet's own rows, and whether it goes
// first there or last. What it comes to is worked out on a copy of the
// sheet as it changes: its name and value, what the header would write,
// and why it would be refused. `fresh` is the name the row takes when none
// is typed.
struct DNodeDraft
{
    DRow                draft;
    int                 parent   = 0;
    bool                first    = false;
    bool                bits_set = false;  // the user chose its bits
    DResolvedRow        resolved;
    bool                resolves = false;
    std::vector<DIssue> issues;
    std::string         refused;
    std::string         fresh;
    int                 added    = 0;      // how many it has added so far
};

// DUiState
//   struct: how a document is being used - not part of its sheet, and not
// undone with it.
struct DUiState
{
    std::vector<int> selection;                   // the first is the inspected
    int              anchor             = 0;      // where a shift-click runs
                                                  // from
    int              hover_row          = 0;      // this frame's, written by
                                                  // draws
    int              hover_bit          = -1;
    std::string      path               = "untitled.bitwisedom.json";
    std::string      file;                        // where it was read or saved
    std::string      status;
    bool             status_error       = false;
    int              definition         = -1;     // the definition file in
                                                  // front
    int              definition_editing = -1;     // ... being edited
    bool             definition_raise   = false;  // ... to the front, for
                                                  // one frame

    // the window's look, which every document is drawn in alike
    int         theme      = 0;  // 0 dark, 1 light
    int         scheme     = 0;  // a colour scheme
    int         op         = 0;
    std::string operand    = "1";
    bool        op_probe   = false;
    bool        op_preview = true;
    std::string probe_text;
    int         drag_row   = 0;  // a stroke across a row's cells
    int         drag_from  = -1;
    int         drag_to    = -1;
    bool        drag_set   = true;
    // Shift+drag selects a rectangle of visible grid cells, without
    // changing the rows' bit definitions. Grid cells are selected by ID.
    std::vector<int> grid_rect_rows;
    int              grid_rect_low  = -1;
    int              grid_rect_high = -1;
    // the grid's cursor, as Excel's active cell: its row - a row of the
    // sheet's by its id, a probe or usage row as special_cursor names it,
    // 0 for none - and its column, CURSOR_NAME, CURSOR_VALUE or a bit; the
    // range selected from it, the corner that stays and the one Shift
    // moves; the column a run of Tabs began in, which Enter goes back to;
    // and End mode and Extend mode, which the status bar shows
    int  cursor_row    = 0;
    int  cursor_column = CURSOR_NAME;
    int  from_row      = 0;
    int  from_column   = CURSOR_NAME;
    int  to_row        = 0;
    int  to_column     = CURSOR_NAME;
    int  tab_column    = CURSOR_NONE;
    int  cursor_chose  = 0;      // the selection's first row
                                 // when the cursor last chose it
    bool end_mode      = false;
    bool extend_mode   = false;
    bool dirty         = false;  // changed since saved
    bool pristine      = true;   // new, and never touched
    bool browsing      = false;  // an example, not yet touched:
                                 // the next one takes its place
    bool preview_shown = false;  // this frame's: the
                                 // operation's preview is in
                                 // view
    bool in_front      = false;  // this frame's: the document
                                 // is the one in front

    // the context menu: what it is about, and a request to open it, which
    // lasts one frame
    std::string              menu_kind;          // "row", "segment", "sheet",
                                                 // "names_by", "special"
    std::string              menu_where;         // "tree", "grid", "table"
    int                      menu_row     = 0;
    int                      menu_special = 0;   // a special row's id
    std::string              menu_tab;           // a tab's window's key,
    std::string              menu_tab_title;     // ... its name, and
    std::vector<std::string> menu_tabs;          // ... its row's, in order
    int                      menu_segment = -1;  // the sheet's, or -1
    int                      menu_lsb     = 0;   // the segment's bits
    int                      menu_msb     = 0;
    bool                     menu_open    = false;

    // a rename in progress: a row's or a segment's, in the tree or the
    // grid; the field takes the keyboard in its first frame
    int         renaming         = 0;
    int         renaming_segment = -1;
    std::string rename_text;
    std::string rename_where;  // "tree" or "grid"
    bool        rename_focus     = false;

    // a child just named in a tree's "Add child..." field: the group or
    // range it went to, and a request, for one frame, that the field take
    // the keyboard again - empty for the next name, or with a name it
    // refused, to be put right
    int         adding_to    = -1;
    std::string adding_text;
    bool        adding_focus = false;
    std::string adding_where = "tree";  // or "grid"

    // the document's file renamed in its tab: the name typed over the tab,
    // which takes the keyboard in its first frame
    bool file_renaming     = false;
    bool file_rename_focus = false;

    // the Add node window's row in the making; and, as the preferences
    // have it, what ends a group's rows to add one more - 0 the field and
    // a +, 1 the field, 2 the + - and whether the field fills its column
    DNodeDraft node;
    int        child_offer = 0;
    bool       child_fill  = false;

    // what the last import said, until the next one; and a request, for
    // one frame, that the grid fit its name and value columns to a sheet
    // just imported or taken from the examples
    std::string              import_name;
    std::vector<std::string> import_notes;
    bool                     fit_columns = false;
};

// DModel
//   struct: one document: everything its windows draw from. Its id names
// it to the window, unchanged while it is open.
struct DModel
{
    int         id = 0;
    DSheet      doc;
    DLook       shown;  // doc's colours, as the window draws them
    DResolution res;
    DHistory    steps;

    // the rows as the grid and the tree show them, sorted as the grid's
    // sort_by says: indices into res.rows; and each row's place among them,
    // by its index in res.rows. sort_rows keeps them with res
    std::vector<std::size_t> order;
    std::vector<std::size_t> place;

    DUiState    ui;
    DOpPreview  preview;
    bool        preview_valid = false;
    DGenerated  header;
    bool        header_valid  = false;
    int         version       = 0;
    std::string today         = "2026.10.04";
};

/**
 * @brief The order the grid and the tree show a model's rows in, worked out
 *        again: after every resolution.
 *
 * @param[in,out] _model  the document: its order and each row's place in
 *                        it are set from its sheet and its resolution.
 */
inline
void
sort_rows(
    DModel& _model
)
{
    _model.order = display_order(_model.doc,
                                 _model.res);
    _model.place.assign(_model.order.size(),
                        0);

    for (std::size_t i = 0; i < _model.order.size(); ++i)
    {
        _model.place[_model.order[i]] = i;
    }

    return;
}

/**
 * @brief A model's rows, in the order the grid and the tree show them.
 *
 * @param[in] _model  the document.
 * @return each resolved row, in the shown order; in the sheet's own order
 *         while the shown order is out of step with the resolution. The
 *         pointers last until the next resolution.
 */
inline
std::vector<const DResolvedRow*>
shown_rows(
    const DModel& _model
)
{
    const std::vector<DResolvedRow>& rows = _model.res.rows;
    std::vector<const DResolvedRow*> out;

    out.reserve(rows.size());

    if (_model.order.size() == rows.size())
    {
        for (std::size_t each : _model.order)
        {
            out.push_back(&rows[each]);
        }
    }
    else
    {
        for (const DResolvedRow& each : rows)
        {
            out.push_back(&each);
        }
    }

    return out;
}

/**
 * @brief Where a row comes among those the grid and the tree show: for
 *        sorting a group's children as they are shown.
 *
 * @param[in] _model  the document.
 * @param[in] _id     the row's id.
 * @return its place in the shown order (in the resolution's, while the
 *         shown order is out of step), or the count of rows for an id
 *         that names none.
 */
inline
std::size_t
place_of(
    const DModel& _model,
    int           _id
)
{
    const auto found = _model.res.index.find(_id);

    if (found == _model.res.index.end())
    {
        return _model.res.rows.size();
    }

    return (_model.place.size() == _model.res.rows.size())
               ? _model.place[found->second]
               : found->second;
}

/**
 * @brief The row the inspector shows: the selection's first.
 *
 * @param[in] _model  the document.
 * @return the row, or `nullptr` when nothing is selected.
 */
inline
const DRow*
inspected(
    const DModel& _model
)
{
    if (_model.ui.selection.empty())
    {
        return nullptr;
    }

    return find_row(_model.doc,
                    _model.ui.selection.front());
}

/**
 * @brief Whether a row is part of the selection.
 *
 * @param[in] _model  the document.
 * @param[in] _id     the row's id.
 * @return `true` if the selection holds it.
 */
inline
bool
is_selected(
    const DModel& _model,
    int           _id
)
{
    for (int each : _model.ui.selection)
    {
        if (each == _id)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief The row the grid's cursor is on.
 *
 * @param[in] _model  the document.
 * @return the cursor's own row while the selection holds it - a probe or
 *         usage row while the selection is the one it chose - and
 *         otherwise the selection's first, so the cursor follows a
 *         selection made elsewhere; 0 for none.
 *
 * While the row is the cursor's own, the range selected from it holds.
 */
inline
int
active_row(
    const DModel& _model
)
{
    const DUiState& ui = _model.ui;

    // a probe or usage row: the cursor's, while the selection is the one
    // it chose - none, or the rows of its range
    if (ui.cursor_row < 0)
    {
        return ( (ui.selection.empty()) ||
                 (ui.selection.front() == ui.cursor_chose) )
                   ? ui.cursor_row
                   : ui.selection.front();
    }

    if ( (ui.cursor_row > 0) &&
         (is_selected(_model,
                      ui.cursor_row)) )
    {
        return ui.cursor_row;
    }

    return ui.selection.empty() ? ui.cursor_row : ui.selection.front();
}

}  // namespace gui
}  // namespace bitwisedom


#endif  // DJINTERP_UI_BITWISEDOM_MODEL_HPP
