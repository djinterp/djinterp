/*******************************************************************************
* djinterp [tools]                                                      view.cpp
*
* The interface, as uxoxo templates built from the window's state.
*   build_ui() is a pure function of what it is given - the window around
* the documents, the document in front, and the documents of the workspace
* in front: it reads, never writes. The window is a menu bar over the
* workspace's dock space. The menu bar has File, Edit, View, Window and
* Tools - the theme and colour scheme a submenu of View - then the list of
* workspaces, the sheet file's name and the status line, and Help at its
* right end.
*   In the dock space: each document in a window of its own, its grid flush
* in it, and beside it a window for each definition file it imported; then
* each tool window the workspace has open - the inspector, the macros and
* the templates, the operations, the issues, the settings pages, the
* display rules, and the symbols tree when the user wants it apart from the
* grid's symbols column. A tool window shows the document in front. The
* Options - every setting, the window's own and the sheet's, and the
* settings files - are a window that floats over the rest.
*   One control adds a row, as the user prefers it: a button and the menu
* of what to add, or a split button. The context menu is one popup, built
* from what the model says it is about: a row, a segment's band, the
* symbols column's heading or its buttons, or the sheet - the sort and the
* display rules among them. The tree shows each group's rows in the order
* the grid does: the sheet's own, or sorted.
*   Every input that sits below something that can appear or vanish carries
* a key, so an edit in progress keeps its focus when, say, an error line
* appears above it. Every table carries one too: ImGui remembers a table's
* column widths by its identity, between frames and between runs.
*   A row is renamed in place: its tree node becomes an input when the
* model says it is being renamed there, and the grid draws its own. A
* closed group's rows are not built; Expand all and Collapse all, over the
* tree's window, on the View menu and on a group's menu, open and close
* every group at once.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/view.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/view.hpp"  // corresponding header

// std
#include <algorithm>  // std::find, std::max, std::stable_sort
#include <cctype>     // std::tolower
#include <cstddef>    // std::size_t
#include <string>     // std::string
#include <vector>     // std::vector
// uxoxo
#include <uxoxo/cpp/templates/elements/button.hpp>        // button
#include <uxoxo/cpp/templates/elements/color_field.hpp>   // color_field
#include <uxoxo/cpp/templates/elements/column.hpp>        // DColumn
#include <uxoxo/cpp/templates/elements/combo.hpp>         // combo
#include <uxoxo/cpp/templates/elements/label.hpp>         // label
#include <uxoxo/cpp/templates/elements/menu.hpp>          // menu_bar, menu,
                                                          // menu_item
#include <uxoxo/cpp/templates/elements/number_field.hpp>  // int_field, slider
#include <uxoxo/cpp/templates/elements/panel.hpp>         // panel
#include <uxoxo/cpp/templates/elements/popup.hpp>         // popup
#include <uxoxo/cpp/templates/elements/row.hpp>           // row
#include <uxoxo/cpp/templates/elements/section.hpp>       // DSection
#include <uxoxo/cpp/templates/elements/selectable.hpp>    // selectable
#include <uxoxo/cpp/templates/elements/separator.hpp>     // separator
#include <uxoxo/cpp/templates/elements/splitter.hpp>      // splitter
#include <uxoxo/cpp/templates/elements/table.hpp>         // table, table_row
#include <uxoxo/cpp/templates/elements/tabs.hpp>          // tabs, tab
#include <uxoxo/cpp/templates/elements/text_field.hpp>    // text_field
#include <uxoxo/cpp/templates/elements/toggle.hpp>        // toggle
#include <uxoxo/cpp/templates/elements/tree_node.hpp>     // tree_node
#include <uxoxo/cpp/templates/elements/window.hpp>        // window
// imgui
#include <imgui.h>  // the frame's metrics, for the strip's height; colours
// bitwisedom
#include "../../../inc/djinterp/tools/bitwisedom/examples.hpp"  // example_list
#include "../../../inc/ui/bitwisedom/app.hpp"  // range_choices, op_targets
#include "../../../inc/ui/bitwisedom/attrs.hpp"  // attrs
#include "../../../inc/ui/bitwisedom/elements.hpp"  // bit_grid, flow_view, ...
#include "../../../inc/ui/bitwisedom/settings.hpp"  // settings
#include "../../../inc/ui/bitwisedom/shell.hpp"  // DShellState, DTool
#include "../../../inc/ui/bitwisedom/theme.hpp"  // ui_scale, legible, to_u32


namespace bitwisedom
{
namespace gui
{

namespace
{

using namespace ::uxoxo::component;
using ::uxoxo::element_template;
using ::uxoxo::option_set;

// DTemplates
//   alias: a list of elements, as a container holds its children.
using DTemplates = std::vector<element_template>;

/**
 * @brief uxoxo's row container, by a name that does not collide: bitwisedom has
 *        a type called row, which hides uxoxo's function inside this namespace.
 *
 * @param[in] _items    the row's children.
 * @param[in] _spacing  the space between them, in pixels.
 * @param[in] _attrs    its attributes.
 * @return the row.
 */
element_template
hrow(
    std::vector<element_template> _items,
    int                           _spacing = 1,
    option_set                    _attrs = option_set{}
)
{
    return ::uxoxo::component::row(std::move(_items),
                                   _spacing,
                                   std::move(_attrs));
}

// MENU_INDENT
//   constant: the room between the menu bar's last menu on the left and
// the file's name after it, at a scale of one.
const double MENU_INDENT = 24.0;

// OPTIONS_PAGES / OPTIONS_COUNT / OPTIONS_FILES / OPTIONS_SHEET
//   constants: the Options window's pages, in the order its list shows
// them; how many there are; the page of the settings files; and the first
// of the pages of the sheet's own settings.
const char* const OPTIONS_PAGES[] = {
    "Environment", "Windows", "Adding rows", "Settings files",
    "Sheet", "Sheet: naming", "Sheet: the grid", "Sheet: colours",
    "Sheet: rows and columns", "Sheet: the header" };
const int OPTIONS_COUNT = 10;
const int OPTIONS_FILES = 3;
const int OPTIONS_SHEET = 4;

// KIND_NAMES / ENCODING_NAMES / OP_NAMES
//   the choices of the inspector's and the operations panel's combos.
const std::vector<std::string> KIND_NAMES = {
    "bit", "range", "value in a range", "literal", "expression", "macro" };

// ------------------------------------------------------------------ helpers

/**
 * @brief A value in hex, its digits grouped in twos.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width it is written at, in bits: as many digits as it
 *                    takes.
 * @return "0x" and the digits.
 */
std::string
hex(
    DU64 _value,
    int  _width
)
{
    return "0x" + group_digits(format_hex(_value,
                                          (_width + 3) / 4,
                                          true),
                               2);
}

/**
 * @brief A value in a line.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the sheet's width.
 * @return in hex, where an integer holds the width; else as its runs, the first
 *         few named.
 */
std::string
brief(
    const DWide& _value,
    int          _width
)
{
    return is_wide(_width) ? runs_text(_value,
                                       3)
                           : hex(_value.low(),
                                 _width);
}

/**
 * @brief A row's value in a line.
 *
 * @param[in] _row    the row, resolved.
 * @param[in] _width  the sheet's width.
 * @return as the other brief gives a value; but a wide sheet's macro as C's
 *         integer, the type it has.
 */
std::string
brief(
    const DResolvedRow& _row,
    int                 _width
)
{
    if ( (is_wide(_width)) &&
         (_row.def == DDefKind::macro) )
    {
        return "0x" + group_digits(format_hex(_row.value,
                                              0,
                                              true),
                                   2);
    }

    return is_wide(_width) ? brief(_row.bits,
                                   _width)
                           : hex(_row.value,
                                 _width);
}

/**
 * @brief A label in the muted tone, wrapped to its width.
 *
 * @param[in] _text  its text.
 * @return the label.
 */
element_template
muted(
    const std::string& _text
)
{
    return label(_text,
                 attrs({ { "tone", "muted" }, { "wrap", true } }));
}

/**
 * @brief Text in a colour, on a panel: the colour as far as it reads there.
 *
 * @param[in] _model   the document, for its theme and scheme, which the panel
 *                     and the text are drawn in.
 * @param[in] _text    the text.
 * @param[in] _colour  the colour; 0, for a row with no fill, takes the theme's
 *                     text.
 * @return the label.
 */
element_template
coloured(
    const DModel&      _model,
    const std::string& _text,
    DRgba              _colour
)
{
    const DSchemeColours surfaces = scheme_for(_model.ui.theme,
                                               _model.ui.scheme);
    const ImVec4         shown    = ImGui::ColorConvertU32ToFloat4(
                                        legible(_colour,
                                                to_u32(surfaces.panel),
                                                to_u32(surfaces.text)));

    return label(_text,
                 attrs({ { "r", static_cast<double>(shown.x) },
                         { "g", static_cast<double>(shown.y) },
                         { "b", static_cast<double>(shown.z) },
                         { "a", 1.0 } }));
}

/**
 * @brief Text in the colour of an issue's severity: errors red, warnings amber,
 *        notes muted.
 *
 * @param[in] _text   the text.
 * @param[in] _level  the severity.
 * @param[in] _wrap   whether it wraps to its width.
 * @return the label.
 */
element_template
level_label(
    const std::string& _text,
    DSeverity          _level,
    bool               _wrap
)
{
    if (_level == DSeverity::error)
    {
        return label(_text,
                     attrs({ { "tone", "error" }, { "wrap", _wrap } }));
    }

    if (_level == DSeverity::warning)
    {
        return label(_text,
                     attrs({ { "r", 0.96 },
                             { "g", 0.68 },
                             { "b", 0.22 },
                             { "a", 1.0 },
                             { "wrap", _wrap } }));
    }

    return label(_text,
                 attrs({ { "tone", "muted" }, { "wrap", _wrap } }));
}

/**
 * @brief A button that posts an action.
 *
 * @param[in] _text     its label.
 * @param[in] _action   the event it posts.
 * @param[in] _extra    attributes laid over its own.
 * @param[in] _enabled  whether it can be pressed.
 * @return the button.
 */
element_template
action_button(
    const std::string& _text,
    const std::string& _action,
    option_set         _extra = option_set{},
    bool               _enabled = true
)
{
    option_set made = attrs({ { "action", _action } });

    return button(label(_text),
                  _enabled,
                  ::djinterp::overlay(made,
                                      _extra));
}

/**
 * @brief A two-column table: labels on the left, controls on the right.
 *
 * @param[in] _id           the table's id, under which ImGui keeps its columns'
 *                          widths.
 * @param[in] _rows         its rows, as form_row makes them.
 * @param[in] _label_width  the label column's width, which can be dragged wider
 *                          and keeps the width.
 * @return the table.
 */
element_template
form(
    const std::string& _id,
    DTemplates         _rows,
    double             _label_width = 128.0
)
{
    // the label column can be dragged wider, and keeps the width
    return table(_id,
                 { "", "" },
                 std::move(_rows),
                 attrs({ { "borders", "none" },
                         { "row_bg", false },
                         { "resizable", true },
                         { "key", "form." + _id },
                         { "widths", format_dec(static_cast<DU64>(
                                         _label_width)) + "\n0" } }));
}

/**
 * @brief A form whose two columns share its width, two parts to three: for a
 *        panel that may be narrow, where a fixed label column would leave the
 *        controls no room.
 *
 * @param[in] _id    the table's id.
 * @param[in] _rows  its rows.
 * @return the table.
 */
element_template
shared_form(
    const std::string& _id,
    DTemplates         _rows
)
{
    return table("shared." + _id,
                 { "", "" },
                 std::move(_rows),
                 attrs({ { "borders", "none" },
                         { "row_bg", false },
                         { "resizable", true },
                         { "key", "form.shared." + _id },
                         { "widths", "2*\n3*" } }));
}

/**
 * @brief One row of a form: a label, and the control beside it.
 *
 * @param[in] _label    the label.
 * @param[in] _control  the control.
 * @return the row.
 */
element_template
form_row(
    const std::string& _label,
    element_template   _control
)
{
    return table_row({ label(_label), std::move(_control) });
}

/**
 * @brief A heading between a form's parts: the part's name in the labels'
 *        column, and a faint line beside it.
 *
 * @param[in] _text  the part's name.
 * @return the row.
 */
element_template
form_heading(
    const std::string& _text
)
{
    return table_row({ label(_text,
                             attrs({ { "tone", "accent" } })),
                       separator() });
}

/**
 * @brief A setting's value as its control shows it: a colour's or the grid's
 *        as the theme and scheme give it, an automatic colour as the colour
 *        it comes to; any other as the document holds it.
 *
 * @param[in] _model  the document.
 * @param[in] _found  the setting.
 * @param[in] _path   its path.
 * @return the value.
 */
double
shown_value(
    const DModel&      _model,
    const DSetting&    _found,
    const std::string& _path
)
{
    // any other setting: the document's
    if ( (_path.compare(0,
                        8,
                        "colours.") != 0) &&
         (_path.compare(0,
                        5,
                        "grid.") != 0) )
    {
        return _found.read(_model.doc);
    }

    // the palette itself says whether it is the scheme's
    if (_path == "colours.palette")
    {
        return _found.read(_model.doc);
    }

    DSheet shown;

    shown.colours = _model.shown.colours;
    shown.grid    = _model.shown.grid;

    return _found.read(shown);
}

/**
 * @brief The control that edits one of the sheet's settings, as its kind wants:
 *        a toggle, a number, a combo, a colour or a text.
 *
 * @param[in] _model  the document, whose setting it reads.
 * @param[in] _path   the setting's path.
 * @param[in] _extra  attributes laid over the control's own.
 * @return the control; a muted label where no setting has the path.
 */
element_template
setting_control(
    const DModel&      _model,
    const std::string& _path,
    option_set         _extra = option_set{}
)
{
    const DSetting* found = find_setting(_path);

    if (found == nullptr)
    {
        return muted("(no setting " + _path + ")");
    }

    // colours and the grid read as they are shown
    const double value = shown_value(_model,
                                     *found,
                                     _path);
    option_set   base  = attrs({ { "target", _path },
                                 { "key", _path },
                                 { "tooltip", found->help } });

    base = ::djinterp::overlay(base,
                               _extra);

    switch (found->kind)
    {
        case DSettingKind::flag:
            return toggle(found->label,
                          value != 0.0,
                          "set",
                          base);

        case DSettingKind::integer:
            return int_field(static_cast<long>(value),
                             "set",
                             ::djinterp::overlay(
                                 attrs({ { "min", static_cast<long>(
                                                      found->low) },
                                         { "max", static_cast<long>(
                                                      found->high) },
                                         { "drag", true },
                                         { "width", 1.0 } }),
                                 base));

        case DSettingKind::real:
            return slider(value,
                          found->low,
                          found->high,
                          "set",
                          ::djinterp::overlay(
                              attrs({ { "format", (found->high <= 1.0)
                                                      ? "%.2f" : "%.1f" },
                                      { "width", 1.0 } }),
                              base));

        case DSettingKind::colour:
        {
            const DRgba colour = static_cast<DRgba>(value);

            return color_field(channel(colour,
                                       0),
                               channel(colour,
                                       1),
                               channel(colour,
                                       2),
                               channel(colour,
                                       3),
                               "set",
                               base);
        }

        case DSettingKind::choice:
            return combo(found->choices,
                         static_cast<long>(value),
                         "set",
                         ::djinterp::overlay(attrs({ { "width", 1.0 } }),
                                             base));

        case DSettingKind::text:
            return text_field(found->read_text(_model.doc),
                              "set",
                              base);
    }

    return muted(_path);
}

/**
 * @brief A form's rows for some of the sheet's settings.
 *
 * @param[in] _model  the document.
 * @param[in] _paths  the settings' paths, in order.
 * @return a row for each: its label and its control; a flag's label is its
 *         toggle's own.
 */
DTemplates
setting_rows(
    const DModel&                   _model,
    const std::vector<std::string>& _paths
)
{
    DTemplates rows;

    for (const std::string& path : _paths)
    {
        const DSetting* found = find_setting(path);

        if (found == nullptr)
        {
            continue;
        }

        if (found->kind == DSettingKind::flag)
        {
            rows.push_back(table_row({ label(""),
                                       setting_control(_model,
                                                       path) }));
        }
        else
        {
            rows.push_back(form_row(found->label,
                                    setting_control(_model,
                                                    path)));
        }
    }

    return rows;
}

/**
 * @brief The menu of what the symbols column lists each row by.
 *
 * @param[in] _model  the document.
 * @return the menu's items.
 *
 * As the buttons over the column choose it: its symbol name, its own name, or
 * its value as the header writes it; then the forms that write every row's
 * value alike, lined up - the two that need an integer's width greyed in a
 * wider sheet, and the two least plain with an example. The one chosen is
 * checked; each is one "set" of "grid.names_by", one step to undo.
 */
DTemplates
names_by_items(
    const DModel& _model
)
{
    const DSetting* found  = find_setting("grid.names_by");
    const long      chosen = (found != nullptr)
                                 ? static_cast<long>(found->read(_model.doc))
                                 : 1L;
    const bool      narrow = !is_wide(_model.doc.width);
    const long      values = static_cast<long>(NAMES_BY_VALUE);

    // choice
    //   one way to list the rows, checked while it is the one.
    auto choice = [chosen](const char* _text,
                           long        _value,
                           const char* _example,
                           bool        _enabled)
    {
        return menu_item(_text,
                         "set",
                         attrs({ { "target", "grid.names_by" },
                                 { "value", _value },
                                 { "checkable", true },
                                 { "checked", chosen == _value },
                                 { "shortcut", _example },
                                 { "enabled", _enabled } }));
    };

    return {
        label("list each row by",
              attrs({ { "tone", "muted" } })),
        choice("Symbol name",
               0L,
               "",
               true),
        choice("Name",
               1L,
               "",
               true),
        choice("Value, as the header writes it",
               values,
               "",
               true),
        separator(),
        label("values lined up",
              attrs({ { "tone", "muted" } })),
        choice("Hex",
               values + 1L,
               "",
               true),
        choice("Decimal",
               values + 2L,
               "",
               narrow),
        choice("Binary",
               values + 3L,
               "",
               narrow),
        choice("Shifted run",
               values + 4L,
               "0x3 << 4",
               true),
        choice("Bits set",
               values + 5L,
               "bits 5:4",
               true) };
}

/**
 * @brief A checkable menu item over one of the sheet's flags.
 *
 * @param[in] _model     the document.
 * @param[in] _text      the item's label.
 * @param[in] _path      the flag's path.
 * @param[in] _shortcut  the shortcut it shows; `nullptr` for none.
 * @return the item.
 */
element_template
setting_toggle(
    const DModel& _model,
    const char*   _text,
    const char*   _path,
    const char*   _shortcut = ""
)
{
    const DSetting* found = find_setting(_path);
    const bool      on    = ( (found != nullptr) &&
                              (found->read(_model.doc) != 0.0) );

    return menu_item(_text,
                     "set",
                     attrs({ { "target", _path },
                             { "value", !on },
                             { "checkable", true },
                             { "checked", on },
                             { "shortcut", _shortcut } }));
}

/**
 * @brief The menu of the order the grid and the tree show each group's rows in.
 *
 * @param[in] _model  the document.
 * @return the menu's items.
 *
 * The sheet's own, or sorted by a key, the one chosen checked; then which way;
 * and the sorted order made the sheet's own, which the header follows. Each
 * choice is one "set" of "grid.sort_by" or "grid.sort_descending", one step to
 * undo.
 */
DTemplates
sort_items(
    const DModel& _model
)
{
    const DGridSettings& grid   = _model.doc.grid;
    const long           chosen = static_cast<long>(grid.sort_by);
    const bool           sorted = (grid.sort_by != DSortKey::sheet);

    // choice
    //   one key, checked while it is the one.
    auto choice = [chosen](const char* _text,
                           DSortKey    _key)
    {
        const long value = static_cast<long>(_key);

        return menu_item(_text,
                         "set",
                         attrs({ { "target", "grid.sort_by" },
                                 { "value", value },
                                 { "checkable", true },
                                 { "checked", chosen == value } }));
    };

    return {
        label("sort each group's rows by",
              attrs({ { "tone", "muted" } })),
        choice("The sheet's own order",
               DSortKey::sheet),
        separator(),
        choice("Symbol name",
               DSortKey::symbol),
        choice("Name",
               DSortKey::name),
        choice("Short name",
               DSortKey::short_name),
        choice("Value",
               DSortKey::value),
        choice("Lowest bit",
               DSortKey::lowest),
        choice("Width",
               DSortKey::width),
        choice("Kind",
               DSortKey::kind),
        choice("Note",
               DSortKey::note),
        separator(),
        menu_item("Descending",
                  "set",
                  attrs({ { "target", "grid.sort_descending" },
                          { "value", !grid.sort_descending },
                          { "checkable", true },
                          { "checked", grid.sort_descending },
                          { "enabled", sorted } })),
        menu_item("Make it the sheet's own order",
                  "grid.sort_keep",
                  attrs({ { "value", 0L },
                          { "enabled", sorted } })) };
}

// SHOWN_NAMES
//   constant: what a display rule sets, as DShownPart numbers them: as a
// menu calls each, and as the Display window's columns do.
const char* const SHOWN_NAMES[SHOWN_PART_COUNT] = {
    "Digits in cells", "Names across ranges", "Colours" };

/**
 * @brief Rows by id, as a display event carries them.
 *
 * @param[in] _rows  the rows' ids.
 * @return the ids, between commas: "3,7,12".
 */
std::string
ids_text(
    const std::vector<int>& _rows
)
{
    std::string out;

    for (int each : _rows)
    {
        out += (out.empty() ? "" : ",") + format_dec(static_cast<DU64>(each));
    }

    return out;
}

/**
 * @brief A rule's or a region's bits, as the menus and the Display window write
 *        them.
 *
 * @param[in] _lsb  the lowest bit.
 * @param[in] _msb  the highest; one below _lsb is every bit.
 * @return the bits, in words.
 */
std::string
bits_text(
    int _lsb,
    int _msb
)
{
    if (_msb < _lsb)
    {
        return "every bit";
    }

    if (_msb == _lsb)
    {
        return "bit " + format_dec(static_cast<DU64>(_lsb));
    }

    return "bits " + format_dec(static_cast<DU64>(_msb)) + ".." +
           format_dec(static_cast<DU64>(_lsb));
}

/**
 * @brief A rule's or a region's rows, as the Display window writes them.
 *
 * @param[in] _model  the document.
 * @param[in] _rows   the rows' ids; none is every row.
 * @return their symbol names, the first few.
 */
std::string
rows_text(
    const DModel&           _model,
    const std::vector<int>& _rows
)
{
    if (_rows.empty())
    {
        return "every row";
    }

    std::string out;
    std::size_t named = 0;

    for (int each : _rows)
    {
        if (named == 3)
        {
            out += " and " + format_dec(static_cast<DU64>(_rows.size() - 3)) +
                   " more";

            break;
        }

        // a symbol by its symbol name; a group by its own
        const DResolvedRow* found = _model.res.find(each);
        const std::string   name  =
            (found == nullptr)                  ? "(gone)"
          : ( (found->kind == DRowKind::group) ||
              (found->full.empty()) )           ? found->local
                                                : found->full;

        out += (out.empty() ? "" : ", ") + name;
        ++named;
    }

    return out;
}

/**
 * @brief A row's lineage, from the resolution.
 *
 * @param[in] _model  the document, resolved.
 * @param[in] _id     the row's id.
 * @return the row's id, then each group's it is in, the nearest first.
 */
std::vector<int>
lineage_in(
    const DModel& _model,
    int           _id
)
{
    std::vector<int>    out;
    const DResolvedRow* at = _model.res.find(_id);

    while (at != nullptr)
    {
        out.push_back(at->id);
        at = _model.res.find(at->parent);
    }

    return out;
}

/**
 * @brief Whether a region of the grid shows a part.
 *
 * @param[in] _model  the document.
 * @param[in] _rows   the region's rows; none is every row.
 * @param[in] _lsb    its lowest bit.
 * @param[in] _msb    its highest; one below _lsb is every bit.
 * @param[in] _part   the part.
 * @return 0 nowhere, 1 in places, 2 everywhere.
 *
 * Read over its rows, at every bit where a rule begins or ends, between which
 * nothing changes.
 */
int
scope_shows(
    const DModel&           _model,
    const std::vector<int>& _rows,
    int                     _lsb,
    int                     _msb,
    DShownPart              _part
)
{
    const DGridSettings& grid  = _model.doc.grid;
    const int            low   = (_msb < _lsb) ? 0 : _lsb;
    const int            high  = (_msb < _lsb) ? (_model.doc.width - 1)
                                               : _msb;
    std::vector<int>     marks = { low };

    for (const DDisplayRule& each : grid.rules)
    {
        if (each.msb < each.lsb)
        {
            continue;
        }

        for (int bit : { each.lsb, each.msb + 1 })
        {
            if ( (bit > low) &&
                 (bit <= high) )
            {
                marks.push_back(bit);
            }
        }
    }

    std::vector<int> ids = _rows;

    if (ids.empty())
    {
        for (const DResolvedRow& each : _model.res.rows)
        {
            ids.push_back(each.id);
        }
    }

    bool any   = false;
    bool every = true;

    for (int id : ids)
    {
        const std::vector<const DDisplayRule*> over =
            rules_over(grid,
                       lineage_in(_model,
                                  id));

        for (int bit : marks)
        {
            const bool on = shows(shown_at(grid,
                                           over,
                                           bit,
                                           bit),
                                  _part);

            any   = ( (any) ||
                      (on) );
            every = ( (every) &&
                      (on) );
        }
    }

    return every ? 2 : (any ? 1 : 0);
}

/**
 * @brief The menu of what a region of the grid shows.
 *
 * @param[in] _model  the document.
 * @param[in] _rows   the region's rows; none is every row.
 * @param[in] _lsb    its lowest bit.
 * @param[in] _msb    its highest; one below _lsb is every bit.
 * @param[in] _what   what the region is, as the menu's first line names it.
 * @return the menu's items.
 *
 * Its digits, the names across its ranges and its colours, each checked where
 * the region shows it all - "in part" where it shows it in places - and a press
 * shows or hides it there; then each shown there and nowhere else; and the
 * region as the rest of the grid shows it, its own rules taken back. Each is
 * one "display.set", one step to undo.
 */
DTemplates
display_items(
    const DModel&           _model,
    const std::vector<int>& _rows,
    int                     _lsb,
    int                     _msb,
    const std::string&      _what
)
{
    const std::string rows  = ids_text(_rows);
    DTemplates        items = { label(_what + ", " + bits_text(_lsb,
                                                               _msb),
                                      attrs({ { "tone", "muted" } })) };
    bool              own   = false;

    // whether a rule is over just this region: it can be taken back
    std::vector<int> sorted = _rows;

    std::sort(sorted.begin(),
              sorted.end());

    for (const DDisplayRule& each : _model.doc.grid.rules)
    {
        std::vector<int> held = each.rows;

        std::sort(held.begin(),
                  held.end());

        own = ( (own) ||
                ( (held == sorted) &&
                  ( ( (each.msb < each.lsb) &&
                      (_msb < _lsb) ) ||
                    ( (each.lsb == _lsb) &&
                      (each.msb == _msb) ) ) ) );
    }

    // event
    //   a display.set over the region.
    auto event = [&](DShownPart _part,
                     long       _value,
                     bool       _only)
    {
        return attrs({ { "rows", rows },
                       { "lsb", static_cast<long>(_lsb) },
                       { "msb", static_cast<long>(_msb) },
                       { "part", static_cast<long>(_part) },
                       { "value", _value },
                       { "only", _only } });
    };

    for (int i = 0; i < SHOWN_PART_COUNT; ++i)
    {
        const DShownPart  part  = static_cast<DShownPart>(i);
        const int         state = scope_shows(_model,
                                              _rows,
                                              _lsb,
                                              _msb,
                                              part);
        const std::string text  = std::string(SHOWN_NAMES[i]) +
                                  ((state == 1) ? " (in part)" : "");

        items.push_back(menu_item(text,
                                  "display.set",
                                  ::djinterp::overlay(
                                      attrs({ { "checkable", true },
                                              { "checked", state == 2 } }),
                                      event(part,
                                            (state == 2) ? 0L : 1L,
                                            false))));
    }

    items.push_back(separator());

    for (int i = 0; i < SHOWN_PART_COUNT; ++i)
    {
        const DShownPart part = static_cast<DShownPart>(i);

        items.push_back(menu_item(std::string(SHOWN_NAMES[i]) +
                                      " here only",
                                  "display.set",
                                  event(part,
                                        1L,
                                        true)));
    }

    items.push_back(separator());
    items.push_back(menu_item("As the rest of the grid",
                              "display.reset",
                              ::djinterp::overlay(attrs({ { "enabled", own } }),
                                                  event(DShownPart::digits,
                                                        -1L,
                                                        false))));
    items.push_back(menu_item("Every display rule...",
                              "tool.open",
                              attrs({ { "value",
                                        static_cast<long>(
                                            DTool::display) } })));

    return items;
}

// DOpenness
//   struct: whether any of a sheet's groups is closed, and whether any is
// open - what Expand all and Collapse all would change.
struct DOpenness
{
    bool closed = false;
    bool open   = false;
};

/**
 * @brief What Expand all and Collapse all would change in a sheet.
 *
 * @param[in] _sheet  the sheet.
 * @return whether any of its groups with rows is closed, and whether any is
 *         open.
 */
DOpenness
openness_of(
    const DSheet& _sheet
)
{
    DOpenness found;

    walk(_sheet,
         [&found](const DRow& _row, const DRow&, int)
         {
             if ( (can_contain(_row)) &&
                  (!_row.children.empty()) )
             {
                 found.closed = ( (found.closed) ||
                                  (_row.collapsed) );
                 found.open   = ( (found.open) ||
                                  (!_row.collapsed) );
             }

             return;
         });

    return found;
}

// --------------------------------------------------------------- the menus

/**
 * @brief A document's file, without the directories it is in: what its tab and
 *        the menus call it.
 *
 * @param[in] _model  the document.
 * @return the name; empty for a document with no file.
 */
std::string
file_name(
    const DModel& _model
)
{
    const std::string& path  = _model.ui.path;
    const std::size_t  slash = path.find_last_of("/\\");
    const std::string  name  = (slash == std::string::npos)
                                   ? path
                                   : path.substr(slash + 1);

    return name.empty() ? std::string("untitled") : name;
}

/**
 * @brief The Theme menu: the themes, then the colour schemes, each checked when
 *        it is the window's; then the sheet's own colours.
 *
 * @param[in] _view  the window and the document in front.
 * @return the menu's items.
 */
DTemplates
look_items(
    const DShellView& _view
)
{
    const DShellState& shell = _view.shell;
    DTemplates         looks;

    for (int i = 0; i < THEME_COUNT; ++i)
    {
        looks.push_back(menu_item(theme_name(i),
                                  "view.theme",
                                  attrs({ { "value", static_cast<long>(i) },
                                          { "checkable", true },
                                          { "checked", shell.theme == i } })));
    }

    looks.push_back(separator("Colour scheme"));

    for (int i = 0; i < SCHEME_COUNT; ++i)
    {
        looks.push_back(menu_item(scheme_name(i),
                                  "view.scheme",
                                  attrs({ { "value", static_cast<long>(i) },
                                          { "checkable", true },
                                          { "checked", shell.scheme == i } })));
    }

    // whether the sheet chooses any colour the scheme would
    const DColourSettings& own   = _view.front.doc.colours;
    const DGridSettings&   lines = _view.front.doc.grid;
    const bool             owned =
        ( (own.palette >= 0)            ||
          (own.saturation >= 0.0f)      ||
          (own.value >= 0.0f)           ||
          (own.accent != 0)             ||
          (own.empty_cell != 0)         ||
          (own.collision != 0)          ||
          (own.probe != 0)              ||
          (own.selection != 0)          ||
          (own.hover != 0)              ||
          (own.ghost != 0)              ||
          (lines.minor.colour != 0)     ||
          (lines.major.colour != 0)     ||
          (lines.rows.colour != 0)      ||
          (lines.groups.colour != 0)    ||
          (lines.segments.colour != 0)  ||
          (lines.border.colour != 0) );

    looks.push_back(separator());
    looks.push_back(menu_item("The sheet's colours...",
                              "tool.open",
                              attrs({ { "value", static_cast<long>(
                                                     DTool::colours) } })));
    looks.push_back(menu_item("Give the sheet the scheme's colours",
                              "colours.automatic",
                              attrs({ { "enabled", owned } })));

    return looks;
}

/**
 * @brief The Examples menu: the examples, on their shelves in the order the
 *        shelves first appear, each with its size beside it.
 *
 * @return the menu's items.
 */
DTemplates
example_items()
{
    const std::vector<DExampleInfo>& list = example_list();
    std::vector<std::string>         shelves;
    DTemplates                       examples;

    for (const DExampleInfo& each : list)
    {
        if (std::find(shelves.begin(),
                      shelves.end(),
                      each.shelf) ==
            shelves.end())
        {
            shelves.push_back(each.shelf);
        }
    }

    for (const std::string& shelf : shelves)
    {
        DTemplates items;

        for (std::size_t i = 0; i < list.size(); ++i)
        {
            if (list[i].shelf != shelf)
            {
                continue;
            }

            const int         width = list[i].width;
            const std::string size  =
                ((width % 8) == 0)
                    ? format_dec(static_cast<DU64>(width / 8)) +
                          ((width == 8) ? " byte" : " bytes")
                    : format_dec(static_cast<DU64>(width)) + " bits";

            items.push_back(menu_item(list[i].title,
                                      "file.example",
                                      attrs({ { "value",
                                                static_cast<long>(i) },
                                              { "shortcut", size } })));
        }

        examples.push_back(menu(shelf,
                                std::move(items)));
    }

    return examples;
}

/**
 * @brief The menu bar.
 *
 * @param[in] _view  the window and the document in front.
 * @return the bar.
 *
 * File, Edit, View, Window and Tools, then - after an indent - the workspace in
 * front, chosen from the workspaces, the sheet in front's file and what the
 * window last said; and Help at its right end. View lists every tool window,
 * each checked while it is open in this workspace; Window holds the workspaces,
 * the sheets of this one and how they are laid out.
 *
 * Long on purpose: a table of the menu bar's menus, an item each.
 */
element_template
menus(
    const DShellView& _view
)
{
    const DShellState& shell  = _view.shell;
    const DModel&      front  = _view.front;
    const DWorkspace&  here   = shell.workspaces[shell.current];
    const long         spaces = static_cast<long>(shell.workspaces.size());

    // view_toggle
    //   a checkable menu item over a flag setting.
    auto view_toggle = [&front](const char* _text,
                                const char* _path,
                                const char* _shortcut)
    {
        return setting_toggle(front,
                              _text,
                              _path,
                              _shortcut);
    };

    const bool      selected = !front.ui.selection.empty();
    const long      first    = selected ? static_cast<long>(
                                              front.ui.selection.front())
                                        : 0L;
    const DOpenness groups   = openness_of(front.doc);

    // the tool windows, each checked while it is open here
    DTemplates tools;

    for (int i = 0; i < TOOL_COUNT; ++i)
    {
        const std::size_t at = static_cast<std::size_t>(i);

        tools.push_back(menu_item(
            (i == 0) ? std::string("Symbols tree")
                     : std::string(tool_title(static_cast<DTool>(i))),
            "tool.toggle",
            attrs({ { "value", static_cast<long>(i) },
                    { "checkable", true },
                    { "checked", here.tools[at] } })));

        // the two beside the sheets, the two among them, the rest below
        if ( (i == 1) ||
             (i == 3) )
        {
            tools.push_back(separator());
        }
    }

    // the workspaces, to switch to or to move the sheet in front to
    DTemplates switch_to;
    DTemplates move_to;

    for (long i = 0; i < spaces; ++i)
    {
        const std::string& name =
            shell.workspaces[static_cast<std::size_t>(i)].name;
        const bool         now  =
            (static_cast<std::size_t>(i) == shell.current);

        switch_to.push_back(menu_item(name,
                                      "workspace.switch",
                                      attrs({ { "value", i },
                                              { "checkable", true },
                                              { "checked", now } })));
        move_to.push_back(menu_item(name,
                                    "workspace.move",
                                    attrs({ { "value", i },
                                            { "enabled", !now } })));
    }

    move_to.push_back(separator());
    move_to.push_back(menu_item("A new workspace",
                                "workspace.move",
                                attrs({ { "value", spaces } })));

    // the sheets of this workspace, the one in front checked
    DTemplates sheets;
    const bool several = (_view.here.size() > 1);

    for (const DModel* each : _view.here)
    {
        sheets.push_back(menu_item(file_name(*each) +
                                       (each->ui.dirty ? " *" : ""),
                                   "doc.activate",
                                   attrs({ { "value", static_cast<long>(
                                                          each->id) },
                                           { "checkable", true },
                                           { "checked",
                                             each->id == front.id } })));
    }

    // the add menu's kinds, two with their keys
    DTemplates adding;

    for (int i = 0; i < ADD_KINDS; ++i)
    {
        const int kind = add_kind_of(i);

        if (kind < 0)
        {
            adding.push_back(separator());
        }

        adding.push_back(menu_item(add_kind_name(i),
                                   "edit.add",
                                   attrs({ { "value", static_cast<long>(kind) },
                                           { "shortcut",
                                             (kind == 0)  ? "Ctrl+B"
                                           : (kind == -1) ? "Ctrl+G"
                                                          : "" } })));
    }

    // the workspaces, as the combo before the file's name lists them: the
    // last choice is a new one
    std::vector<std::string> names;

    for (const DWorkspace& each : shell.workspaces)
    {
        names.push_back(each.name);
    }

    names.push_back("+ New workspace");

    return menu_bar({
        menu("File",
             {
             menu_item("New",
                       "file.new",
                       attrs({ { "shortcut", "Ctrl+N" } })),
             menu_item("Open sheet, bitfield or header",
                       "file.open",
                       attrs({ { "shortcut", "Ctrl+O" } })),
             menu_item("Close",
                       "doc.close",
                       attrs({ { "shortcut", "Ctrl+W" } })),
             separator(),
             menu_item("Import definition files...",
                       "definitions.import"),
             menu_item("Remove the definition file in front",
                       "definitions.remove",
                       attrs({ { "enabled", front.ui.definition >= 0 } })),
             separator(),
             menu_item("Save",
                       "file.save",
                       attrs({ { "shortcut", "Ctrl+S" } })),
             menu_item("Save As...",
                       "file.save_as",
                       attrs({ { "shortcut", "Ctrl+Shift+S" } })),
             menu_item("Export header",
                       "file.export",
                       attrs({ { "shortcut", "Ctrl+E" } })),
             menu_item("Export the bitfield as JSON",
                       "file.export_bitfield"),
             menu_item("Export everything as JSON",
                       "file.export_everything",
                       attrs({ { "shortcut", "Ctrl+Shift+E" } })),
             separator(),
             menu_item("New sheet from the clipboard (code or JSON)",
                       "code.new"),
             menu_item("Copy the whole sheet as code",
                       "code.copy",
                       attrs({ { "value", 0L } })),
             menu_item("Copy the bitfield as JSON",
                       "json.copy"),
             separator(),
             menu("Examples",
                  example_items()),
             separator(),
             menu_item("Quit",
                       "app.quit") }),
        menu("Edit",
             {
             menu_item("Undo",
                       "edit.undo",
                       attrs({ { "shortcut", "Ctrl+Z" },
                               { "enabled", front.steps.can_undo() } })),
             menu_item("Redo",
                       "edit.redo",
                       attrs({ { "shortcut", "Ctrl+Y" },
                               { "enabled", front.steps.can_redo() } })),
             separator(),
             menu("Add",
                  std::move(adding)),
             menu_item("Add node...",
                       "node.open",
                       attrs({ { "shortcut", "Ctrl+Shift+A" } })),
             separator(),
             menu_item("Rename",
                       "rename.tree",
                       attrs({ { "shortcut", "F2" },
                               { "value", first },
                               { "enabled", selected } })),
             menu_item("Copy as code",
                       "code.copy",
                       attrs({ { "shortcut", "Ctrl+Shift+C" },
                               { "value", first },
                               { "enabled", selected } })),
             menu_item("Paste code",
                       "code.paste",
                       attrs({ { "shortcut", "Ctrl+Shift+V" },
                               { "value", first } })),
             separator(),
             menu_item("Duplicate",
                       "edit.duplicate",
                       attrs({ { "shortcut", "Ctrl+D" },
                               { "enabled", selected } })),
             menu_item("Delete",
                       "edit.delete",
                       attrs({ { "shortcut", "Del" },
                               { "enabled", selected } })),
             menu_item("Move up",
                       "edit.move_up",
                       attrs({ { "shortcut", "Alt+Up" },
                               { "enabled", selected } })),
             menu_item("Move down",
                       "edit.move_down",
                       attrs({ { "shortcut", "Alt+Down" },
                               { "enabled", selected } })) }),
        menu("View",
             {
             menu("Tool windows",
                  std::move(tools)),
             menu_item("Put the windows below away",
                       "panel.toggle",
                       attrs({ { "shortcut", "Ctrl+J" } })),
             separator(),
             menu("Columns",
                  {
                  view_toggle("Symbols",
                              "grid.show_names",
                              ""),
                  view_toggle("Value",
                              "grid.show_values",
                              ""),
                  view_toggle("Bit/byte visualizer",
                              "grid.show_bits",
                              ""),
                  separator(),
                  view_toggle("Value before Symbols",
                              "grid.values_first",
                              ""),
                  separator(),
                  // what the symbols column lists rows by, as the buttons
                  // over it choose, and their menu; and the order the rows
                  // are shown in
                  menu("Symbols by",
                       names_by_items(front)),
                  menu("Sort rows by",
                       sort_items(front)) }),
             menu("Grid",
                  {
                      view_toggle("Grid lines",
                                  "grid.lines",
                                  "G"),
                      view_toggle("Bit indices",
                                  "grid.show_indices",
                                  ""),
                      view_toggle("Digits in cells",
                                  "grid.show_digits",
                                  ""),
                      view_toggle("Names across ranges",
                                  "grid.show_labels",
                                  ""),
                      view_toggle("Colours in cells",
                                  "grid.show_colours",
                                  ""),
                      view_toggle("Cell boxes",
                                  "grid.show_cell_boxes",
                                  ""),
                      view_toggle("Proportional cells",
                                  "grid.square_cells",
                                  ""),
                      view_toggle("Probe row",
                                  "grid.show_probe",
                                  ""),
                      view_toggle("Usage row",
                                  "grid.show_usage",
                                  ""),
                      view_toggle("Macro names in the grid",
                                  "grid.full_names",
                                  ""),
                      view_toggle("Abbreviate unused runs",
                                  "grid.abbreviate_unused",
                                  ""),
                      separator(),
                      menu_item("Display rules...",
                                "tool.open",
                                attrs({ { "value",
                                          static_cast<long>(
                                              DTool::display) } }))
                  }),
             menu_item("Expand all groups",
                       "tree.open_all",
                       attrs({ { "value", 0L },
                               { "shortcut", "Ctrl+Shift+Plus" },
                               { "enabled", groups.closed } })),
             menu_item("Collapse all groups",
                       "tree.close_all",
                       attrs({ { "value", 0L },
                               { "shortcut", "Ctrl+Shift+Minus" },
                               { "enabled", groups.open } })),
             separator(),
             menu_item("Zoom in",
                       "view.zoom_in",
                       attrs({ { "shortcut", "Ctrl+=" } })),
             menu_item("Zoom out",
                       "view.zoom_out",
                       attrs({ { "shortcut", "Ctrl+-" } })),
             menu_item("Actual size",
                       "view.zoom_reset",
                       attrs({ { "shortcut", "Ctrl+0" } })),
             menu_item("Every window at actual size",
                       "view.zoom_reset_all",
                       attrs({ { "enabled", !shell.zoom.empty() } })),
             separator(),
             menu("Theme",
                  look_items(_view)),
             separator(),
             menu_item("ImGui demo",
                       "app.demo",
                       attrs({ { "checkable", true },
                               { "checked", shell.demo } })) }),
        menu("Window",
             {
             menu_item("New workspace",
                       "workspace.new"),
             menu_item("Name this workspace...",
                       "workspace.naming"),
             menu_item("Close this workspace",
                       "workspace.close",
                       attrs({ { "enabled", spaces > 1 } })),
             menu("Workspaces",
                  std::move(switch_to)),
             menu_item("Next workspace",
                       "workspace.next",
                       attrs({ { "shortcut", "Ctrl+Alt+Right" },
                               { "enabled", spaces > 1 } })),
             menu_item("Previous workspace",
                       "workspace.previous",
                       attrs({ { "shortcut", "Ctrl+Alt+Left" },
                               { "enabled", spaces > 1 } })),
             menu("Move this sheet to",
                  std::move(move_to)),
             separator(),
             menu_item("Sheets as tabs",
                       "window.arrange",
                       attrs({ { "value", 0L } })),
             menu_item("Sheets in columns",
                       "window.arrange",
                       attrs({ { "value", 1L }, { "enabled", several } })),
             menu_item("Sheets in rows",
                       "window.arrange",
                       attrs({ { "value", 2L }, { "enabled", several } })),
             menu_item("Sheets in a grid",
                       "window.arrange",
                       attrs({ { "value", 3L }, { "enabled", several } })),
             menu_item("Reset the layout",
                       "window.reset_layout"),
             separator("Sheets here"),
             menu(here.name,
                  std::move(sheets)),
             menu_item("Close this sheet",
                       "doc.close",
                       attrs({ { "shortcut", "Ctrl+W" } })),
             menu_item("Close every sheet here",
                       "doc.close_all") }),
        menu("Tools",
             {
             menu_item("Options...",
                       "options.open",
                       attrs({ { "shortcut", "Ctrl+," } })),
             menu_item("Import or export settings...",
                       "options.open",
                       attrs({ { "value", static_cast<long>(
                                              OPTIONS_FILES) } })) }),
        // after the menus, an indent, then the workspace; Help at the bar's
        // right end. The sheet's file is its tab's name, and what the window
        // last said is at the status bar's right end
        menu_bar_rest(
            { combo(names,
                    static_cast<long>(shell.current),
                    "workspace.switch",
                    attrs({ { "width", 150.0 },
                            { "key", "workspace.combo" },
                            { "tooltip", "the workspace in front: its "
                                         "sheets and tool windows, laid "
                                         "out as you left them. Choose "
                                         "another, or a new one "
                                         "(Ctrl+Alt+Left, "
                                         "Ctrl+Alt+Right)" } })) },
            { menu("Help",
                   {
                   menu_item("Keyboard shortcuts",
                             "help.show",
                             attrs({ { "value", 0L } })),
                   separator(),
                   menu_item("About bitwis(e)dom",
                             "help.show",
                             attrs({ { "value", 1L } })) }) },
            attrs({ { "indent", MENU_INDENT },
                    { "key", "menu.rest" } })) });
}

// ----------------------------------------------------------------- the tree

/**
 * @brief The kind of a row, as the tree writes it after its name.
 *
 * @param[in] _row  the row.
 * @return "bit", "range", "value", "literal", "expr" or "macro"; empty for a
 *         group.
 */
std::string
kind_tag(
    const DRow& _row
)
{
    if (_row.kind == DRowKind::group)
    {
        return "";
    }

    switch (_row.def)
    {
        case DDefKind::bit:         return "bit";
        case DDefKind::range:       return "range";
        case DDefKind::field_value: return "value";
        case DDefKind::literal:     return "literal";
        case DDefKind::expression:  return "expr";
        case DDefKind::macro:       return "macro";
    }

    return "";
}

// NO_SWATCH
//   constant: the alpha a tree row's swatch is given when the row has no
// fill: enough for uxoxo to leave the swatch its room, so the name lines up
// with its siblings', and too little for ImGui to draw anything there.
const double NO_SWATCH = 1.0e-3;

/**
 * @brief An "Add child..." field's attributes: its key, its tip, and - when the
 *        window gives it the keyboard, after a child was added or a name
 *        refused - that request, and the text to start from.
 *
 * @param[in] _model   the document.
 * @param[in] _parent  the group's or range's id.
 * @return the attributes.
 */
option_set
child_attrs(
    const DModel& _model,
    int           _parent
)
{
    option_set made = attrs({ { "key", "add." + format_dec(
                                           static_cast<DU64>(_parent)) },
                              { "tooltip", "type a name and press Enter: a "
                                           "bit of that name, at the next "
                                           "bit free here" },
                              { "plus", _model.ui.child_offer != 1 },
                              { "field", _model.ui.child_offer != 2 },
                              { "fill", _model.ui.child_fill } });

    if ( (_model.ui.adding_focus)          &&
         (_model.ui.adding_to == _parent)  &&
         (_model.ui.adding_where == "tree") )
    {
        made.set("focus",
                 true);
        made.set("text",
                 _model.ui.adding_text);
    }

    return made;
}

/**
 * @brief A group's rows in the order the tree shows them: the sheet's own, or
 *        sorted as the grid is.
 *
 * @param[in] _model  the document.
 * @param[in] _row    the group or range.
 * @return its rows.
 */
std::vector<const DRow*>
children_shown(
    const DModel& _model,
    const DRow&   _row
)
{
    std::vector<const DRow*> out;

    out.reserve(_row.children.size());

    for (const DRow& child : _row.children)
    {
        out.push_back(&child);
    }

    if (_model.doc.grid.sort_by != DSortKey::sheet)
    {
        std::stable_sort(out.begin(),
                         out.end(),
                         [&_model](const DRow* _a,
                                   const DRow* _b)
                         {
                             return (place_of(_model,
                                              _a->id) <
                                     place_of(_model,
                                              _b->id));
                         });
    }

    return out;
}

/**
 * @brief A row of the symbols tree, and below it, for an open group, its rows.
 *
 * @param[in] _model  the document.
 * @param[in] _row    the row.
 * @return the tree node.
 *
 * A closed group's rows are not drawn, so they are not built: a sheet of a
 * thousand rows in closed groups builds the groups alone. Under the last of an
 * open group's or range's rows comes a field to name one more. Only the row
 * being renamed carries the input's attributes; the rest are built faster
 * without them, and their absence is the same as false.
 */
element_template
tree_row(
    const DModel& _model,
    const DRow&   _row
)
{
    DTemplates          children;
    const DResolvedRow* resolved = _model.res.find(_row.id);
    const bool          group    = can_contain(_row);

    // a closed group's rows are not drawn, so they are not built: a sheet
    // of a thousand rows in closed groups builds the groups alone
    if ( (!group) ||
         (!_row.collapsed) )
    {
        for (const DRow* child : children_shown(_model,
                                                _row))
        {
            children.push_back(tree_row(_model,
                                        *child));
        }
    }

    // under the last of an open group's or range's rows, a field to name
    // one more: an empty one has none, or every range would have one
    if ( (group)            &&
         (!_row.collapsed)  &&
         (!_row.children.empty()) )
    {
        children.push_back(add_child_field(_row.id,
                                           child_attrs(_model,
                                                       _row.id)));
    }

    const DRgba       colour = (resolved != nullptr) ? resolved->colour
                                                     : DRgba(0);
    const std::string name   = _row.name.empty() ? std::string("(unnamed)")
                                                 : _row.name;
    const bool        broken = ( (resolved != nullptr) &&
                                 (!resolved->error.empty()) );

    std::string tip = (resolved != nullptr) ? resolved->full : name;

    if ( (resolved != nullptr) &&
         (resolved->has_value) )
    {
        tip += " = " + brief(*resolved,
                             _model.doc.width);
    }

    if (broken)
    {
        tip += "\n" + resolved->error;
    }

    const bool open = ( (group) &&
                        (!_row.collapsed) );
    option_set made = attrs({ { "trailing_text", kind_tag(_row) },
                              { "open", open },
                              { "leaf", !group },
                              { "selected", is_selected(_model,
                                                        _row.id) },
                              { "action", "select" },
                              { "toggle_action", "toggle_open" },
                              { "drag_type", "bitwisedom.row" },
                              { "drop_action", "drop" },
                              { "context_action", "context.tree" },
                              { "double_action", "rename.tree" },
                              { "r", static_cast<double>(channel(colour,
                                                                 0)) },
                              { "g", static_cast<double>(channel(colour,
                                                                 1)) },
                              { "b", static_cast<double>(channel(colour,
                                                                 2)) },
                              { "a", _row.transparent ? NO_SWATCH : 1.0 },
                              { "tooltip", tip + "\n(double-click or F2 to "
                                                 "rename; right-click for "
                                                 "more)" },
                              { "key", "row" + format_dec(
                                           static_cast<DU64>(_row.id)) } });

    // renamed here: the node's text is an input. Only the row being renamed
    // carries the input's attributes - the rest of a thousand rows are
    // built faster without them, and their absence is the same as false
    if ( (_model.ui.renaming == _row.id) &&
         (_model.ui.rename_where == "tree") )
    {
        made.set("editing",
                 true);
        made.set("edit_text",
                 _model.ui.rename_text);
        made.set("edit_action",
                 std::string("rename.commit"));
        made.set("cancel_action",
                 std::string("rename.cancel"));
        made.set("focus",
                 _model.ui.rename_focus);
    }

    return tree_node((broken ? "! " : "") + name,
                     _row.id,
                     std::move(children),
                     std::move(made));
}

/**
 * @brief The add control's attributes, as the user prefers it: a button and its
 *        menu, or a split button and the kind it adds; and the colour new rows
 *        take, which its menu sets.
 *
 * @param[in] _shell  the window.
 * @param[in] _key    the control's key.
 * @return the attributes.
 */
option_set
add_attrs(
    const DShellState& _shell,
    const std::string& _key
)
{
    return attrs({ { "style", (_shell.prefs.add == DAddStyle::split)
                                  ? "split"
                                  : "menu" },
                   { "kind", static_cast<long>(_shell.prefs.add_kind) },
                   { "colour", static_cast<long>(_shell.prefs.colour) },
                   { "rgba", static_cast<long>(_shell.prefs.colour_rgba) },
                   { "key", _key },
                   { "tooltip", "add a row: into the selected group or "
                                "range, beside the selected symbol, or at "
                                "the end of the sheet (Ctrl+B a bit, "
                                "Ctrl+G a group)" } });
}

/**
 * @brief The symbols tree, in a window of its own.
 *
 * @param[in] _view  the window and the document in front.
 * @return the window's content.
 *
 * The add control and the buttons that open and close every group above the
 * rows; then the rows, ending in a "+" with its faded "Add new...".
 */
element_template
symbols_tool(
    const DShellView& _view
)
{
    const DModel& front = _view.front;
    DTemplates    rows;

    for (const DRow* child : children_shown(front,
                                            front.doc.root))
    {
        rows.push_back(tree_row(front,
                                *child));
    }

    rows.push_back(add_new_button(attrs({ { "key", "tree.add" },
                                          { "tooltip", "Add a symbol or "
                                                       "show the Probe and "
                                                       "Allocated rows" } })));

    if (rows.size() == 1)
    {
        rows.push_back(muted("An empty sheet. Add a bit, a range or a "
                             "group with the button above, or open an "
                             "example from the File menu."));
    }

    const DOpenness groups = openness_of(front.doc);

    return column({
        hrow({ add_control(add_attrs(_view.shell,
                                     "tree.add_control")),
               action_button("Expand all",
                             "tree.open_all",
                             attrs({ { "value", 0L },
                                     { "small", true },
                                     { "key", "open_all" },
                                     { "tooltip", "open every group, in "
                                       "the tree and the grid "
                                       "(Ctrl+Shift+Plus)" } }),
                             groups.closed),
               action_button("Collapse all",
                             "tree.close_all",
                             attrs({ { "value", 0L },
                                     { "small", true },
                                     { "key", "close_all" },
                                     { "tooltip", "close every group, in "
                                       "the tree and the grid "
                                       "(Ctrl+Shift+Minus)" } }),
                             groups.open) }),
        separator(),
        panel("tree",
              std::move(rows),
              attrs({ { "height", 0.0 } })) });
}

// ------------------------------------------------------------ the inspector

/**
 * @brief The inspector's rows for what a row's value comes to: in hex, decimal
 *        and binary where an integer holds it, else its bits set and C's
 *        constant; and a macro's C type and expansion.
 *
 * @param[in] _model     the document.
 * @param[in] _resolved  the row, resolved.
 * @return the rows; one saying so, for a row with no value.
 */
DTemplates
value_rows(
    const DModel&       _model,
    const DResolvedRow& _resolved
)
{
    const int width = _model.doc.width;

    if (!_resolved.has_value)
    {
        DTemplates rows = { form_row("value",
                                     muted(_resolved.error.empty()
                                               ? std::string("none")
                                               : _resolved.error)) };

        if (!_resolved.expansion.empty())
        {
            rows.push_back(form_row("expands to",
                                    label(_resolved.expansion,
                                          attrs({ { "wrap", true } }))));
        }

        return rows;
    }

    DTemplates rows;

    if (is_wide(width))
    {
        // a set of bits: how many, where, and in hex
        rows.push_back(form_row("bits set",
                                label(format_dec(
                                static_cast<DU64>(
                                    _resolved.bits.count())))));
        rows.push_back(form_row("where",
                                label(runs_text(_resolved.bits,
                                                12),
                                      attrs({ { "wrap", true } }))));
        // past a thousand digits, hex says nothing a reader can take in
        const std::string digits = format_hex(_resolved.bits,
                                              0,
                                              true);

        rows.push_back(form_row("hex",
                                label((digits.size() <= 1024)
                                          ? "0x" + group_digits(digits,
                                                                2)
                                          : format_dec(static_cast<DU64>(
                                                digits.size())) +
                                                " digits, too many to "
                                                "show",
                                      attrs({ { "wrap", true } }))));

        const DCConstant known = wide_constant(_resolved);

        rows.push_back(form_row("in C",
                                label(known.ok
                                      ? (known.negative
                                             ? format_signed(
                                                   static_cast<DI64>(
                                                       known.value))
                                             : format_dec(known.value))
                                      : known.error,
                                      attrs({ { "wrap", true } }))));
    }
    else
    {
        const DU64 value = _resolved.value;

        rows.push_back(form_row("hex",
                                label(hex(value,
                                          width))));
        rows.push_back(form_row("unsigned",
                                label(format_dec(value))));
        rows.push_back(form_row("signed",
                                label(format_signed(
                                sign_extend(value,
                                            width)))));
        rows.push_back(form_row("binary",
                                label(format_bin(value,
                                                 width,
                                                 8,
                                                 ' '),
                                      attrs({ { "wrap", true } }))));
        rows.push_back(form_row("bits set",
                                label(format_dec(
                                static_cast<DU64>(bit_count(value))))));
    }

    // a macro's value is C's: its type, and what its name expands to
    if (!_resolved.ctype.empty())
    {
        rows.push_back(form_row("C type",
                                label(_resolved.ctype)));
    }

    if (!_resolved.expansion.empty())
    {
        rows.push_back(form_row("expands to",
                                label(_resolved.expansion,
                                      attrs({ { "wrap", true } }))));
    }

    return rows;
}

/**
 * @brief An integer field over one of a row's fields, posting a row edit.
 *
 * @param[in] _id     the row's id, the edit's target.
 * @param[in] _act    the prefix of the events it posts.
 * @param[in] _value  the field's value.
 * @param[in] _field  the field's name, the event's suffix and the key.
 * @param[in] _low    the least value it takes.
 * @param[in] _high   the most.
 * @return the field.
 */
element_template
definition_number(
    long               _id,
    const std::string& _act,
    long               _value,
    const std::string& _field,
    long               _low,
    long               _high
)
{
    return int_field(_value,
                     _act + _field,
                     attrs({ { "target", _id },
                             { "min", _low },
                             { "max", _high },
                             { "width", 1.0 },
                             { "key", _field } }));
}

/**
 * @brief The rows that define a range: its lowest bit, width and highest
 *        bit, and the bytes it starts and ends in, by the sheet's byte order.
 *
 * @param[in] _model  the document.
 * @param[in] _row    the row.
 * @param[in] _act    the prefix of the events its editors post.
 * @return the rows.
 */
DTemplates
range_rows(
    const DModel&      _model,
    const DRow&        _row,
    const std::string& _act
)
{
    const int  top    = _model.doc.width - 1;
    const int  msb    = _row.lsb + _row.width - 1;
    const bool little = (_model.doc.bytes == DByteOrder::little);
    DTemplates rows;

    rows.push_back(form_row("lowest bit",
                            definition_number(_row.id,
                                              _act,
                                              _row.lsb,
                                              "lsb",
                                              0,
                                              top)));
    rows.push_back(form_row("width",
                            definition_number(_row.id,
                                              _act,
                                              _row.width,
                                              "width",
                                              1,
                                              _model.doc.width)));
    rows.push_back(form_row("highest bit",
                            definition_number(_row.id,
                                              _act,
                                              msb,
                                              "msb",
                                              _row.lsb,
                                              top)));
    rows.push_back(form_row("from byte",
                            definition_number(_row.id,
                                              _act,
                                              (little) ? _row.lsb / 8
                                                       : (top - msb) / 8,
                                              "byte_low",
                                              0,
                                              top / 8)));
    rows.push_back(form_row("to byte",
                            definition_number(_row.id,
                                              _act,
                                              (little) ? msb / 8
                                                       : (top - _row.lsb) / 8,
                                              "byte_high",
                                              0,
                                              top / 8)));

    return rows;
}

/**
 * @brief The field a field value sets, or its own bits where it sets none,
 *        as a combo and, for its own bits, their lowest bit and width.
 *
 * @param[in]     _model  the document.
 * @param[in]     _row    the row.
 * @param[in]     _act    the prefix of the events its editors post.
 * @param[in,out] _rows   the rows, added to.
 */
void
field_rows(
    const DModel&      _model,
    const DRow&        _row,
    const std::string& _act,
    DTemplates&        _rows
)
{
    const std::vector<int>   ranges = range_choices(_model.doc);
    std::vector<std::string> names  = { "(its own bits)" };
    long                     chosen = 0;

    for (std::size_t i = 0; i < ranges.size(); ++i)
    {
        const DResolvedRow* each = _model.res.find(ranges[i]);
        names.push_back((each != nullptr) ? each->full : "?");

        if (ranges[i] == _row.field)
        {
            chosen = static_cast<long>(i) + 1;
        }
    }

    _rows.push_back(form_row("field",
                             combo(names,
                                   chosen,
                                   _act + "field",
                                   attrs({ { "target", _row.id },
                                           { "width", 1.0 } }))));

    // its own bits
    if (_row.field == 0)
    {
        _rows.push_back(form_row("lowest bit",
                                 definition_number(_row.id,
                                                   _act,
                                                   _row.lsb,
                                                   "lsb",
                                                   0,
                                                   _model.doc.width - 1)));
        _rows.push_back(form_row("width",
                                 definition_number(_row.id,
                                                   _act,
                                                   _row.width,
                                                   "width",
                                                   1,
                                                   _model.doc.width)));
    }

    return;
}

/**
 * @brief The rows that define a field value: the field it sets, its
 *        encoding, an offset binary's bias, the number, and what its bits
 *        can hold.
 *
 * @param[in] _model     the document.
 * @param[in] _row       the row.
 * @param[in] _resolved  the row, resolved.
 * @param[in] _act       the prefix of the events its editors post.
 * @return the rows.
 */
DTemplates
field_value_rows(
    const DModel&       _model,
    const DRow&         _row,
    const DResolvedRow& _resolved,
    const std::string&  _act
)
{
    const long               id = _row.id;
    DTemplates               rows;
    std::vector<std::string> encodings;

    field_rows(_model,
               _row,
               _act,
               rows);

    for (int i = 0; i < ENCODING_COUNT; ++i)
    {
        encodings.emplace_back(
            encoding_name(static_cast<DEncoding>(i)));
    }

    rows.push_back(form_row("encoding",
                            combo(encodings,
                                  static_cast<long>(_row.enc),
                                  _act + "encoding",
                                  attrs({ { "target", id },
                                          { "width", 1.0 } }))));

    // an offset binary's bias
    if (_row.enc == DEncoding::offset_binary)
    {
        rows.push_back(form_row("bias",
                                int_field(static_cast<long>(_row.bias),
                                          _act + "bias",
                                          attrs({ { "target", id },
                                                  { "width", 1.0 },
                                                  { "key", "bias" } }))));
    }

    rows.push_back(form_row(
        "number",
        text_field(format_signed(_row.number),
                   _act + "number",
                   attrs({ { "target", id },
                           { "key", "number" },
                           { "tooltip", "a signed number: -3, 0x1F, "
                                        "0b101" } }))));

    const int         width = std::max(1,
                                       _resolved.span_width);
    const DValueRange range = range_of(_row.enc,
                                       width,
                                       _row.bias);

    rows.push_back(form_row(
        "holds",
        muted(format_signed(range.low) + " .. " +
              format_signed(range.high) + " in " +
              format_dec(static_cast<DU64>(width)) + " bits")));

    return rows;
}

/**
 * @brief The rows that define a literal: its value, whether it is written as
 *        negative, and the fewest digits the header writes it with.
 *
 * @param[in] _model     the document.
 * @param[in] _row       the row.
 * @param[in] _resolved  the row, resolved.
 * @param[in] _act       the prefix of the events its editors post.
 * @return the rows.
 */
DTemplates
literal_rows(
    const DModel&       _model,
    const DRow&         _row,
    const DResolvedRow& _resolved,
    const std::string&  _act
)
{
    const long id = _row.id;
    DTemplates rows;

    rows.push_back(form_row(
        "value",
        text_field(_row.negative
                       ? format_signed(sign_extend(_resolved.value,
                                                   _model.doc.width))
                       : "0x" + format_hex(_row.literal,
                                           0,
                                           true),
                   _act + "literal",
                   attrs({ { "target", id },
                           { "key", "literal" },
                           { "tooltip", "0x1F, 31, 037, 0b11111, "
                                        "or a negative number" } }))));
    rows.push_back(table_row({ label(""),
                               toggle("written as negative",
                                      _row.negative,
                                      _act + "negative",
                                      attrs({ { "target", id } })) }));
    rows.push_back(form_row(
        "least digits",
        int_field(_row.digits,
                  _act + "digits",
                  attrs({ { "target", id },
                          { "min", 0L },
                          { "max", 64L },
                          { "width", 1.0 },
                          { "key", "digits" },
                          { "tooltip", "the fewest digits the "
                                       "header writes it with: "
                                       "0x0A00 is 4; 0 for as "
                                       "few as it needs" } }))));

    return rows;
}

/**
 * @brief The rows that define a macro: its parameters, whether one with none
 *        is called with parentheses, and its body.
 *
 * @param[in] _row  the row.
 * @param[in] _act  the prefix of the events its editors post.
 * @return the rows.
 */
DTemplates
macro_rows(
    const DRow&        _row,
    const std::string& _act
)
{
    const long id = _row.id;
    DTemplates rows;

    rows.push_back(form_row("parameters",
                            text_field(_row.params,
                                       _act + "params",
                                       attrs({ { "target", id },
                                               { "key", "params" },
                                               { "placeholder",
                                                 "x, v" } }))));

    // no parameters: whether it is called with parentheses
    if (_row.params.empty())
    {
        rows.push_back(table_row({
            label(""),
            toggle("function-like: NAME()",
                   _row.callable,
                   _act + "callable",
                   attrs({ { "target", id },
                           { "tooltip", "a macro that takes no "
                                        "arguments but is called "
                                        "with parentheses" } })) }));
    }

    rows.push_back(form_row("body",
                            text_field(_row.body,
                                       _act + "body",
                                       attrs({ { "target", id },
                                               { "key", "body" },
                                               { "multiline", true },
                                               { "height", 90.0 },
                                               { "tooltip",
                                                 "C, with {NAME} "
                                                 "for a symbol's "
                                                 "macro name. Its "
                                                 "lines are kept "
                                                 "as they are "
                                                 "written" } }))));

    return rows;
}

/**
 * @brief The inspector's rows for what defines a row: its kind and, by its
 *        kind, its bits, its range, its value, its literal, its expression or
 *        its macro's body, each an editor posting a row edit.
 *
 * @param[in] _model     the document.
 * @param[in] _row       the row.
 * @param[in] _resolved  the row, resolved.
 * @param[in] _act       the prefix of the events its editors post.
 * @return the rows.
 */
DTemplates
definition_rows(
    const DModel&       _model,
    const DRow&         _row,
    const DResolvedRow& _resolved,
    const std::string&  _act = "row."
)
{
    switch (_row.def)
    {
        case DDefKind::bit:
            return { form_row("bit",
                              definition_number(_row.id,
                                                _act,
                                                _row.bit,
                                                "bit",
                                                0,
                                                _model.doc.width - 1)) };

        case DDefKind::range:
            return range_rows(_model,
                              _row,
                              _act);

        case DDefKind::field_value:
            return field_value_rows(_model,
                                    _row,
                                    _resolved,
                                    _act);

        case DDefKind::literal:
            return literal_rows(_model,
                                _row,
                                _resolved,
                                _act);

        case DDefKind::expression:
            return { form_row(
                "C expression",
                text_field(_row.expr,
                           _act + "expr",
                           attrs({ { "target", _row.id },
                                   { "key", "expr" },
                                   { "multiline", true },
                                   { "height", 76.0 },
                                   { "tooltip", "C's integer operators over "
                                                "other symbols' names, with "
                                                "BIT(n), MASK(w) and "
                                                "GENMASK(hi, lo). Supports "
                                                "multiline C-style backslash "
                                                "continuations." } }))) };

        case DDefKind::macro:
            return macro_rows(_row,
                              _act);
    }

    return DTemplates();
}

/**
 * @brief The inspector's rows every row has: its name and how it is written -
 *        its naming, format and suffix - and whether the header has it.
 *
 * @param[in] _model  the document.
 * @param[in] _row    the row.
 * @param[in] _act    the prefix of the events its editors post.
 * @return the rows.
 */
DTemplates
common_rows(
    const DModel&      _model,
    const DRow&        _row,
    const std::string& _act = "row."
)
{
    const long          id       = _row.id;
    const DResolvedRow* resolved = _model.res.find(_row.id);
    const DRgba         colour   = (resolved != nullptr) ? resolved->colour
                                                         : _row.colour;

    // text
    //   a text field over one of the row's fields.
    auto text = [id, &_act](const std::string& _value,
                            const std::string& _field,
                            const std::string& _tip)
    {
        return text_field(_value,
                          _act + _field,
                          attrs({ { "target", id },
                                  { "key", _field },
                                  { "tooltip", _tip } }));
    };

    DTemplates rows;

    rows.push_back(form_row("short name",
                            text(_row.short_name,
                                 "short",
                                 "what the grid shows when the name will "
                                 "not fit")));
    rows.push_back(form_row("note",
                            text(_row.note,
                                 "note",
                                 "the brief in the generated header")));
    rows.push_back(form_row("prefix",
                            text(_row.prefix,
                                 "prefix",
                                 (_row.kind == DRowKind::group)
                                     ? "put before every name in the group"
                                     : "put before this name")));
    rows.push_back(form_row("suffix",
                            text(_row.suffix,
                                 "suffix",
                                 (_row.kind == DRowKind::group)
                                     ? "put after every name in the group"
                                     : "put after this name")));
    rows.push_back(form_row(
        "colour",
        hrow({ color_field(channel(colour,
                                   0),
                           channel(colour,
                                   1),
                           channel(colour,
                                   2),
                           channel(colour,
                                   3),
                           _act + "colour",
                           attrs({ { "target", id } })),
               action_button("Auto",
                             _act + "auto_colour",
                             attrs({ { "target", id }, { "small", true } }),
                             ( (_row.colour != 0) ||
                               (_row.transparent) )),
               toggle("No fill",
                      _row.transparent,
                      _act + "transparent",
                      attrs({ { "target", id },
                              { "tooltip", "Transparent cells: no row "
                                           "fill or range tint" } })) })));
    rows.push_back(form_row(
        "literals",
        combo({ "as the group", "hex", "decimal", "octal", "binary",
                "shifts" },
              static_cast<long>(_row.fmt) + 1,
              _act + "radix",
              attrs({ { "target", id }, { "width", 1.0 } }))));
    rows.push_back(form_row(
        "suffix type",
        combo({ "as the group", "none", "u", "ul", "ull" },
              static_cast<long>(_row.suf) + 1,
              _act + "int_suffix",
              attrs({ { "target", id }, { "width", 1.0 } }))));
    rows.push_back(table_row({ label(""),
                               toggle("in the header",
                                      _row.emit,
                                      _act + "emit",
                                      attrs({ { "target", id } })) }));

    return rows;
}

/**
 * @brief A row's issues, each in its severity's colour.
 *
 * @param[in] _model  the document, resolved.
 * @param[in] _id     the row's id.
 * @return the list.
 */
element_template
issue_list(
    const DModel& _model,
    int           _id
)
{
    DTemplates lines;

    for (const DIssue& each : _model.res.issues)
    {
        if (each.row != _id)
        {
            continue;
        }

        lines.push_back(level_label(each.message,
                                    each.level,
                                    true));
    }

    return column(std::move(lines),
                  1,
                  attrs({ { "key", "issues" } }));
}

/**
 * @brief A range's toggles over its children: its name as their prefix,
 *        their rows collapsed, and their allocations exclusive.
 *
 * @param[in]     _row   the range.
 * @param[in,out] _rows  the form's rows, added to.
 */
void
range_toggles(
    const DRow& _row,
    DTemplates& _rows
)
{
    const long id = static_cast<long>(_row.id);

    _rows.push_back(form_row("",
                             toggle("Use name as prefix",
                                    _row.name_children,
                                    "row.name_children",
                                    attrs({ { "target", id },
                                            { "tooltip",
                                              "Prepend this range name to "
                                              "nested symbol names" } }))));
    _rows.push_back(form_row("",
                             toggle("Collapse children",
                                    _row.collapsed,
                                    "row.collapsed",
                                    attrs({ { "target", id } }))));
    _rows.push_back(form_row("",
                             toggle("Exclusive children",
                                    _row.exclusive,
                                    "row.exclusive",
                                    attrs({ { "target", id },
                                            { "tooltip",
                                              "Warn for conflicting sibling "
                                              "allocations; contained ranges "
                                              "are allowed" } }))));

    return;
}

/**
 * @brief The inspector for a symbol: one form, top to bottom - its definition,
 *        then the value it comes to, then its naming and format, each part
 *        under a heading of its own - and its issues; a range has the add
 *        control, to add into it.
 *
 * @param[in] _model  the document.
 * @param[in] _row    the symbol.
 * @param[in] _add    the add control's attributes.
 * @return the inspector.
 */
element_template
symbol_inspector(
    const DModel&     _model,
    const DRow&       _row,
    const option_set& _add
)
{
    const DResolvedRow* resolved = _model.res.find(_row.id);

    if (resolved == nullptr)
    {
        return muted("resolving...");
    }

    DTemplates top;

    top.push_back(form_row("name",
                           text_field(_row.name,
                                      "row.name",
                                      attrs({ { "target", static_cast<long>(
                                                              _row.id) },
                                              { "key", "name" },
                                              { "commit", true },
                                              { "tooltip",
                                                "Enter renames it, and "
                                                "every reference to it" } }))));
    top.push_back(form_row("kind",
                           combo(KIND_NAMES,
                                 static_cast<long>(_row.def),
                                 "row.def",
                                 attrs({ { "target", static_cast<long>(
                                                         _row.id) },
                                         { "width", 1.0 } }))));

    for (element_template& each : definition_rows(_model,
                                                  _row,
                                                  *resolved))
    {
        top.push_back(std::move(each));
    }

    // a range's children: named under it, collapsed, exclusive
    if (_row.def == DDefKind::range)
    {
        range_toggles(_row,
                      top);
    }

    // a range holds rows: the add control adds into it
    DTemplates actions;

    if (_row.def == DDefKind::range)
    {
        actions.push_back(add_control(_add));
    }

    // one form, top to bottom: the definition, then the value it comes to,
    // then its naming and format, each part under a heading of its own
    top.push_back(form_heading("value"));

    for (element_template& each : value_rows(_model,
                                             *resolved))
    {
        top.push_back(std::move(each));
    }

    top.push_back(table_row({ label(""),
                              action_button("Into the probe",
                                            "probe.row",
                                            attrs({ { "value",
                                                      static_cast<long>(
                                                          _row.id) },
                                                    { "small", true } }),
                                            resolved->has_value) }));
    top.push_back(form_heading("naming and format"));

    for (element_template& each : common_rows(_model,
                                              _row))
    {
        top.push_back(std::move(each));
    }

    return column({
        coloured(_model,
                 resolved->full.empty() ? "(unnamed)" : resolved->full,
                 resolved->colour),
        issue_list(_model,
                   _row.id),
        shared_form("inspector",
                    std::move(top)),
        column(std::move(actions)),
        separator(),
        hrow({ action_button("Duplicate",
                             "edit.duplicate"),
               action_button("Delete",
                             "edit.delete"),
               action_button("Up",
                             "edit.move_up"),
               action_button("Down",
                             "edit.move_down") }) });
}

/**
 * @brief The inspector for a group: whether it is open and isolated, then the
 *        union of its symbols, and its naming and format - one form, each part
 *        under a heading of its own - and the add control, to add into it.
 *
 * @param[in] _model  the document.
 * @param[in] _row    the group.
 * @param[in] _add    the add control's attributes.
 * @return the inspector.
 */
element_template
group_inspector(
    const DModel&     _model,
    const DRow&       _row,
    const option_set& _add
)
{
    const DResolvedRow* resolved = _model.res.find(_row.id);
    const long          id       = _row.id;

    if (resolved == nullptr)
    {
        return muted("resolving...");
    }

    DTemplates top;

    top.push_back(form_row("name",
                           text_field(_row.name,
                                      "row.name",
                                      attrs({ { "target", id },
                                              { "key", "name" },
                                              { "commit", true } }))));
    top.push_back(table_row({ label(""),
                              toggle("collapsed",
                                     _row.collapsed,
                                     "row.collapsed",
                                     attrs({ { "target", id } })) }));
    const std::string isolate_tip = "names here ignore the prefixes and "
                                    "suffixes of the groups around this one";

    top.push_back(table_row({ label(""),
                              toggle("own names only",
                                     _row.isolate,
                                     "row.isolate",
                                     attrs({ { "target", id },
                                             { "tooltip", isolate_tip } })) }));
    top.push_back(table_row({ label(""),
                              toggle(
                                  "Use name as prefix",
                                  _row.name_children,
                                  "row.name_children",
                                  attrs({ { "target", id },
                                          { "tooltip",
                                            "Include this group's name "
                                            "before every descendant's "
                                            "name. Nested groups can "
                                            "also add their names." } })) }));
    top.push_back(table_row({ label(""),
                              toggle("exclusive bits",
                                     _row.exclusive,
                                     "row.exclusive",
                                     attrs({ { "target", id },
                                             { "tooltip",
                                               "warn when two of its bit or "
                                               "range symbols share a "
                                               "bit" } })) }));

    // then the union of its symbols, and its naming and format: one form,
    // each part under a heading of its own
    top.push_back(form_heading("union of its symbols"));

    for (element_template& each : value_rows(_model,
                                             *resolved))
    {
        top.push_back(std::move(each));
    }

    top.push_back(form_heading("naming and format"));

    for (element_template& each : common_rows(_model,
                                              _row))
    {
        top.push_back(std::move(each));
    }

    return column({
        coloured(_model,
                 "group " + (_row.name.empty() ? std::string("(unnamed)")
                                               : _row.name),
                 resolved->colour),
        muted(format_dec(static_cast<DU64>(resolved->children)) +
              (_row.name_children
                   ? " rows; group name prefixes descendants"
                   : " rows; group name is not inherited")),
        shared_form("inspector",
                    std::move(top)),
        separator(),
        hrow({ add_control(_add),
               action_button("Delete",
                             "edit.delete") }) });
}

/**
 * @brief The inspector when nothing is selected: the sheet's own settings, how
 *        many symbols it has and how its bits are used, and how to begin.
 *
 * @param[in] _model  the document in front.
 * @return the inspector.
 */
element_template
sheet_inspector(
    const DModel& _model
)
{
    int symbols = 0;

    for (const DResolvedRow& each : _model.res.rows)
    {
        symbols += (each.kind == DRowKind::symbol) ? 1 : 0;
    }

    return column({
        coloured(_model,
                 _model.doc.title,
                 _model.shown.colours.accent),
        muted(format_dec(static_cast<DU64>(symbols)) + " symbols in " +
              format_dec(static_cast<DU64>(_model.doc.width)) + " bits; " +
              format_dec(static_cast<DU64>(_model.res.allocated.count())) +
              " bits allocated, " +
              format_dec(static_cast<DU64>(_model.res.collisions.count())) +
              " colliding."),
        muted("Select a row in the tree or the grid to inspect it. Click a "
              "cell to set or move a bit, drag across cells to define a "
              "range, and click a column heading to collapse its segment."),
        shared_form("sheet",
                    setting_rows(_model,
                                 { "sheet.title",
                                   "sheet.width",
                                   "sheet.prefix",
                                   "sheet.suffix",
                                   "sheet.numbering",
                                   "sheet.msb_left",
                                   "sheet.bytes" })) });
}

/**
 * @brief The inspector, in a window of its own.
 *
 * @param[in] _view  the window and the document in front.
 * @return the window's content.
 *
 * The row selected first, the group it is, or the sheet when nothing is
 * selected.
 */
element_template
inspector_tool(
    const DShellView& _view
)
{
    const DModel&    front    = _view.front;
    const option_set add      = add_attrs(_view.shell,
                                          "inspector.add");
    const DRow*      selected = inspected(front);
    element_template content  =
        (selected == nullptr)                 ? sheet_inspector(front)
      : (selected->kind == DRowKind::group)   ? group_inspector(front,
                                                                *selected,
                                                                add)
                                              : symbol_inspector(front,
                                                                 *selected,
                                                                 add);

    if (front.ui.selection.size() > 1)
    {
        content = column({ muted(format_dec(front.ui.selection.size()) +
                                 " rows selected; the first is shown, and "
                                 "operations act on all of them."),
                           std::move(content) });
    }

    return content;
}

// ---------------------------------------------------------- the tool windows

/**
 * @brief The Operations window: the operation, its operand and whether it acts
 *        on the probe; the rows it would change and how, previewed; and Apply.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
operations_tab(
    const DModel& _model
)
{
    std::vector<std::string> names;

    for (int i = 0; i < OP_COUNT; ++i)
    {
        const DOpInfo info = describe(static_cast<DOpKind>(i));
        names.push_back(std::string(info.name) +
                        ((info.spelling[0] != '\0')
                             ? std::string("   ") + info.spelling
                             : std::string()));
    }

    const DOpKind op      = static_cast<DOpKind>(_model.ui.op);
    const DOpInfo info    = describe(op);
    const bool    operand = (info.operand[0] != '\0');
    const auto    targets = op_targets(_model);

    DTemplates rows;

    for (const DOpRow& each : _model.preview.rows)
    {
        const DResolvedRow* resolved = _model.res.find(each.id);
        const std::string   name     = (resolved != nullptr) ? resolved->full
                                                             : "?";

        rows.push_back(table_row({
            selectable(name,
                       false,
                       "select",
                       each.id,
                       attrs({ { "span", true },
                               { "context_action", "context.table" },
                               { "double_action", "rename.table" } })),
            label(brief(each.before,
                        _model.doc.width)),
            label(brief(each.after,
                        _model.doc.width)),
            label(each.lost > 0 ? format_dec(static_cast<DU64>(each.lost))
                                : std::string("-"),
                  attrs({ { "tone", (each.lost > 0) ? "error" : "muted" } })),
            label(each.gained > 0 ? format_dec(static_cast<DU64>(each.gained))
                                  : std::string("-"),
                  attrs({ { "tone", "muted" } })),
            label(each.rewrite) }));
    }

    if (_model.preview.probe)
    {
        rows.push_back(table_row({
            label("(probe)",
                  attrs({ { "tone", "accent" } })),
            label(brief(_model.preview.probe_before,
                        _model.doc.width)),
            label(brief(_model.preview.probe_after,
                        _model.doc.width)),
            label(""), label(""), label("the probe value") }));
    }

    const int before = _model.preview.collisions_before.count();
    const int after  = _model.preview.collisions_after.count();

    return column({
        hrow({ combo(names,
                     _model.ui.op,
                     "ops.op",
                     attrs({ { "width", 220.0 } })),
               text_field(_model.ui.operand,
                          "ops.operand",
                          attrs({ { "width", 110.0 },
                                  { "key", "operand" },
                                  { "enabled", operand },
                                  { "placeholder", info.operand } })),
               toggle("the probe too",
                      _model.ui.op_probe,
                      "ops.probe"),
               toggle("show in the grid",
                      _model.ui.op_preview,
                      "ops.preview"),
               action_button("Apply",
                             "ops.apply",
                             attrs({ { "tone", "accent" } }),
                             ( (!targets.empty()) ||
                               (_model.ui.op_probe) )) }),
        muted(targets.empty()
                  ? std::string("Select rows to operate on -- a group stands "
                                "for every symbol in it -- or include the "
                                "probe.")
                  : format_dec(_model.preview.rows.size()) +
                        " symbol(s). Collisions: " +
                        format_dec(static_cast<DU64>(before)) + " bit(s) " +
                        "before, " + format_dec(static_cast<DU64>(after)) +
                        " after."),
        flow_view(attrs({ { "height", 128.0 } })),
        table("preview",
              { "symbol", "before", "after", "lost", "gained", "becomes" },
              std::move(rows),
              attrs({ { "borders", "rows" },
                      { "key", "table.preview" },
                      { "widths", "0\n110\n110\n44\n52\n0" } })) });
}

/**
 * @brief The Macros window: how the header is written - its banner, guard,
 *        comments, sections, alignment and hex - and, for a wide sheet, its
 *        data model and array words.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
macros_tab(
    const DModel& _model
)
{
    DTemplates notes;

    for (const std::string& note : _model.header.notes)
    {
        notes.push_back(label(note,
                              attrs({ { "tone", "accent" },
                                      { "wrap", true } })));
    }

    // narrow
    //   a setting's control at a fixed width, for a row of them.
    auto narrow = [&_model](const char* _path,
                            double      _width)
    {
        return setting_control(_model,
                               _path,
                               attrs({ { "width", _width } }));
    };

    DTemplates second = { setting_control(_model,
                                          "gen.banner"),
                          setting_control(_model,
                                          "gen.guard"),
                          setting_control(_model,
                                          "gen.pragma_once"),
                          setting_control(_model,
                                          "gen.comments"),
                          setting_control(_model,
                                          "gen.sections"),
                          setting_control(_model,
                                          "gen.align"),
                          setting_control(_model,
                                          "gen.pad"),
                          setting_control(_model,
                                          "gen.upper_hex"),
                          label("data model"),
                          narrow("gen.model",
                                 170.0) };

    // a wide sheet is written as arrays of words
    if (is_wide(_model.doc.width))
    {
        second.push_back(label("array words"));
        second.push_back(narrow("gen.word",
                                90.0));
    }

    return column({
        hrow({ narrow("gen.level",
                      90.0),
               narrow("gen.form",
                      130.0),
               narrow("gen.style",
                      100.0),
               narrow("gen.base",
                      90.0),
               narrow("gen.suffix",
                      64.0),
               label("file"),
               narrow("gen.file_name",
                      160.0),
               action_button("Copy",
                             "gen.copy"),
               action_button("Export",
                             "file.export",
                             attrs({ { "tone", "accent" } })) }),
        hrow(std::move(second)),
        column(std::move(notes),
               1,
               attrs({ { "key", "notes" } })),
        code_view(attrs({ { "height", 0.0 } })) });
}

/**
 * @brief The Templates window: the macro templates of the sheet's kind, wide or
 *        narrow, each a row of its fields and the kinds of row it applies to.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
templates_tab(
    const DModel& _model
)
{
    const char* const kinds[] = { "bit", "range", "value", "literal",
                                  "expr" };
    const bool        wide    = is_wide(_model.doc.width);
    DTemplates        rows;

    for (std::size_t i = 0; i < _model.doc.gen.templates.size(); ++i)
    {
        const DMacroTemplate& made   = _model.doc.gen.templates[i];
        const std::string     prefix = format_dec(i) + ".";

        // a sheet's own kind: a wide sheet's templates, or a narrow one's
        if (made.wide != wide)
        {
            continue;
        }

        // field
        //   one editable column of a template.
        auto field = [&prefix](const std::string& _value,
                               const std::string& _name)
        {
            return text_field(_value,
                              "template.set",
                              attrs({ { "target", prefix + _name },
                                      { "key", prefix + _name } }));
        };

        DTemplates applies;

        for (int k = 0; k < 5; ++k)
        {
            applies.push_back(toggle(kinds[k],
                                     (made.applies & (1 << k)) != 0,
                                     "template.set",
                                     attrs({ { "target", prefix + "applies." +
                                                         format_dec(
                                                             static_cast<DU64>(
                                                                 k)) } })));
        }

        rows.push_back(table_row({
            toggle("",
                   made.enabled,
                   "template.set",
                   attrs({ { "target", prefix + "enabled" } })),
            field(made.name,
                  "name"),
            field(made.params,
                  "params"),
            field(made.body,
                  "body"),
            hrow(std::move(applies),
                 2),
            field(made.note,
                  "note"),
            action_button("x",
                          "template.remove",
                          attrs({ { "value", static_cast<long>(i) },
                                  { "small", true } })) }));
    }

    const std::string help =
        wide ? "Macros written beside every symbol of the kinds ticked. This "
               "sheet is wider than an integer, so its symbols are places "
               "in arrays of words, and these are its own templates; a "
               "narrow sheet keeps others. In the name, parameters and body: "
               "{NAME} is the symbol's macro name, {LOCAL} its own, {VALUE} "
               "its value, {WIDTH} its width, {BIT} its bit, {PREFIX} and "
               "{SUFFIX} its affixes; {WORD} is the word a bit or range "
               "begins in, {WORD_SHIFT} where in it, {WORD_MASK} its bits "
               "there and {WORD_BITS} a word's width; {FIELD} is a value's "
               "range; {GET} reads a range from an array named a, and {PUT} "
               "writes v into it; {BITSET} is the prefix of the array "
               "macros. No parameters writes an object-like macro."
             : "Macros written beside every symbol of the kinds ticked. In "
               "the name, parameters and body: {NAME} is the symbol's macro "
               "name, {LOCAL} its own, {VALUE} its value, {MASK} its mask (a "
               "value's field), {SHIFT} its lowest bit, {WIDTH} its width, "
               "{BIT} its bit, {PREFIX} and {SUFFIX} its affixes. No "
               "parameters writes an object-like macro.";

    return column({
        muted(help),
        hrow({ action_button("Add a template",
                             "template.add"),
               action_button("Restore the defaults",
                             "template.defaults") }),
        table("templates",
              { "on", "name", "parameters", "body", "applies to", "note",
                "" },
              std::move(rows),
              attrs({ { "borders", "inner" },
                      { "key", "table.templates" },
                      { "widths", "28\n150\n70\n0\n300\n160\n24" } })) });
}

/**
 * @brief The Issues window: what the last import said, then every issue the
 *        sheet has, a row each; or that it has none.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
issues_tab(
    const DModel& _model
)
{
    DTemplates rows;

    for (const DIssue& each : _model.res.issues)
    {
        const DResolvedRow* where = _model.res.find(each.row);
        const char* const   level =
            (each.level == DSeverity::error)   ? "error"
          : (each.level == DSeverity::warning) ? "warning"
                                               : "note";

        // a sheet-wide issue is the environment's
        if (where == nullptr)
        {
            rows.push_back(table_row({
                level_label(level,
                            each.level,
                            false),
                label("(environment)",
                      attrs({ { "tone", "muted" } })),
                label(each.message,
                      attrs({ { "wrap", true } })) }));

            continue;
        }

        rows.push_back(table_row({
            level_label(level,
                        each.level,
                        false),
            selectable(where->full,
                       is_selected(_model,
                                   each.row),
                       "select",
                       each.row,
                       attrs({ { "span", true },
                               { "context_action", "context.table" },
                               { "double_action", "rename.table" } })),
            label(each.message,
                  attrs({ { "wrap", true } })) }));
    }

    DTemplates page;

    // what the last import said
    if (!_model.ui.import_notes.empty())
    {
        DTemplates notes;

        for (const std::string& each : _model.ui.import_notes)
        {
            notes.push_back(muted(each));
        }

        page.push_back(section("From the import of " + _model.ui.import_name +
                                   " (" + format_dec(
                                       _model.ui.import_notes.size()) + ")",
                               std::move(notes)));
    }

    if (rows.empty())
    {
        page.push_back(label("No issues: every symbol resolves, nothing "
                             "collides, and every name is a C name.",
                             attrs({ { "tone", "ok" } })));

        return column(std::move(page));
    }

    page.push_back(table("issues",
                         { "level", "symbol", "message" },
                         std::move(rows),
                         attrs({ { "borders", "rows" },
                                 { "key", "table.issues" },
                                 { "widths", "70\n220\n0" } })));

    return column(std::move(page));
}

/**
 * @brief The Grid lines window's cells: proportional, a row is as tall as its
 *        share of a cell's width, and the cell height waits, unused, for that
 *        to be turned off; the gap and the rounding wait for the cells to be
 *        boxes; then the columns' widths, the indent and the indices.
 *
 * @param[in] _model  the document in front.
 * @return the form's rows.
 */
DTemplates
cell_rows(
    const DModel& _model
)
{
    const DGridSettings& grid  = _model.doc.grid;
    DTemplates           cells = setting_rows(_model,
                                              { "grid.fill",
                                                "grid.square_cells",
                                                "grid.cell_width" });

    // waiting
    //   a setting's row, enabled only while it has an effect.
    auto waiting = [&_model, &cells](const char* _path,
                                     bool        _enabled)
    {
        const DSetting* found = find_setting(_path);

        if (found != nullptr)
        {
            cells.push_back(form_row(found->label,
                                     setting_control(_model,
                                                     _path,
                                                     attrs({ { "enabled",
                                                               _enabled } }))));
        }

        return;
    };

    waiting("grid.cell_ratio",
            grid.square_cells);
    waiting("grid.cell_height",
            !grid.square_cells);
    waiting("grid.cell_gap",
            grid.show_cell_boxes);
    waiting("grid.rounding",
            grid.show_cell_boxes);

    for (element_template& each : setting_rows(
                                      _model,
                                      {
                                      "grid.name_width", "grid.value_width",
                                      "grid.indent", "grid.index_every" }))
    {
        cells.push_back(std::move(each));
    }

    return cells;
}

/**
 * @brief The Grid lines window, and the grid's cells: each kind of line, shown
 *        or not, its thickness and colour; the cells' shape, and the indices
 *        and digits.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
grid_tab(
    const DModel& _model
)
{
    struct line_row
    {
        const char* key;
        const char* name;
    };

    const line_row lines[] = { { "minor", "between bits" },
                               { "major", "every n bits" },
                               { "rows", "between rows" },
                               { "groups", "above groups" },
                               { "segments", "segment edges" },
                               { "border", "around the grid" } };
    DTemplates     rows;

    for (const line_row& each : lines)
    {
        const std::string base = std::string("grid.") + each.key;

        rows.push_back(table_row({
            label(each.name),
            setting_control(_model,
                            base + ".show",
                            attrs({ { "text", "" } })),
            setting_control(_model,
                            base + ".thickness"),
            setting_control(_model,
                            base + ".colour"),
            setting_control(_model,
                            base + ".style") }));
    }

    // the cells: their shape, and each setting that waits on another
    DTemplates cells = cell_rows(_model);

    return hrow({
        panel("lines",
              { hrow({ setting_control(_model,
                                       "grid.lines"),
                       label("major line every"),
                       setting_control(_model,
                                       "grid.major_every",
                                       attrs({ { "width", 60.0 } })),
                       label("bits") }),
                setting_control(_model,
                                "grid.lines_past_rows"),
                table("lines",
                      { "line", "show", "thickness", "colour", "style" },
                      std::move(rows),
                      attrs({ { "borders", "rows" },
                              { "key", "table.lines" },
                              { "widths", "110\n44\n0\n52\n90" } })) },
              attrs({ { "width", 560.0 }, { "height", 0.0 } })),
        panel("cells",
              { form("cells",
                     std::move(cells),
                     120.0) },
              attrs({ { "width", 300.0 }, { "height", 0.0 } })),
        panel("labels",
              { form("labels",
                     setting_rows(_model,
                                  {
                                  "grid.show_indices", "grid.show_digits",
                                  "grid.show_labels", "grid.show_cell_boxes",
                                  "grid.show_names", "grid.show_values",
                                  "grid.show_bits", "grid.values_first",
                                  "grid.show_probe", "grid.show_usage",
                                  "grid.full_names" }),
                     8.0),
                // what the symbols column lists rows by: the buttons over
                // it, as a choice
                form("symbols by",
                     setting_rows(_model,
                                  { "grid.names_by" }),
                     80.0) },
              attrs({ { "width", 0.0 }, { "height", 0.0 } })) });
}

/**
 * @brief The Colours window: the sheet's colours - how values are coloured, the
 *        alphas, and the accent, empty-cell, collision, probe, selection, hover
 *        and ghost colours - beside the scheme's, which the Theme menu sets.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
colours_tab(
    const DModel& _model
)
{
    return hrow({
        panel("scheme",
              { muted(std::string("The theme and the colour scheme are the "
                                  "window's: Theme menu, now ") +
                      theme_name(_model.ui.theme) + ", " +
                      scheme_name(_model.ui.scheme) + ". What is set here "
                      "is the sheet's own, and stays with it."),
                form("scheme",
                     setting_rows(_model,
                                  {
                                  "colours.palette",
                                  "colours.saturation", "colours.value",
                                  "colours.mode", "colours.set_alpha",
                                  "colours.range_alpha" }),
                     140.0),
                hrow({ action_button("Use the scheme's colours",
                                     "colours.automatic",
                                     attrs({ { "tooltip",
                                               "every colour here, and the "
                                               "grid lines', back to the "
                                               "theme's and scheme's; the "
                                               "rows' own colours stay" } }))
                     }) },
              attrs({ { "width", 400.0 }, { "height", 0.0 } })),
        panel("roles",
              { form("roles",
                     setting_rows(_model,
                                  {
                                  "colours.accent", "colours.empty_cell",
                                  "colours.collision", "colours.probe",
                                  "colours.selection", "colours.hover",
                                  "colours.ghost" }),
                     120.0) },
              attrs({ { "width", 0.0 }, { "height", 0.0 } })) });
}

/**
 * @brief The Columns window: the grid's segments, a row each, and how the
 *        columns are grouped and abbreviated.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
columns_tab(
    const DModel& _model
)
{
    DTemplates rows;

    for (std::size_t i = 0; i < _model.doc.segments.size(); ++i)
    {
        const DColumnSegment& each   = _model.doc.segments[i];
        const std::string     prefix = format_dec(i) + ".";
        const DRgba           colour = (each.colour != 0)
                                           ? each.colour
                                           : _model.shown.colours.accent;

        rows.push_back(table_row({
            text_field(each.name,
                       "segment.set",
                       attrs({ { "target", prefix + "name" },
                               { "key", prefix + "name" } })),
            int_field(each.lsb,
                      "segment.set",
                      attrs({ { "target", prefix + "lsb" },
                              { "min", 0L },
                              { "max", static_cast<long>(_model.doc.width -
                                                         1) },
                              { "drag", true },
                              { "width", 1.0 } })),
            int_field(each.msb,
                      "segment.set",
                      attrs({ { "target", prefix + "msb" },
                              { "min", 0L },
                              { "max", static_cast<long>(_model.doc.width -
                                                         1) },
                              { "drag", true },
                              { "width", 1.0 } })),
            color_field(channel(colour,
                                0),
                        channel(colour,
                                1),
                        channel(colour,
                                2),
                        channel(colour,
                                3),
                        "segment.set",
                        attrs({ { "target", prefix + "colour" } })),
            toggle("",
                   each.collapsed,
                   "segment.set",
                   attrs({ { "target", prefix + "collapsed" } })),
            action_button("x",
                          "segment.remove",
                          attrs({ { "value", static_cast<long>(i) },
                                  { "small", true } })) }));
    }

    return hrow({
        panel("segments",
              { muted("Segments name runs of columns. A collapsed segment "
                      "is one narrow column; click its heading in the grid "
                      "to collapse or expand it."),
                hrow({ action_button("Add a segment",
                                     "segment.add",
                                     attrs({ { "tooltip", "over the selected "
                                               "range, or bits 0..7" } })) }),
                table("segments",
                      { "name", "lowest", "highest", "colour", "collapsed",
                        "" },
                      std::move(rows),
                      attrs({ { "borders", "rows" },
                              { "key", "table.segments" },
                              { "widths", "0\n70\n70\n52\n70\n24" } })) },
              attrs({ { "width", 560.0 }, { "height", 0.0 } })),
        panel("abbreviation",
              { form("abbreviation",
                     setting_rows(
                         _model,
                         {
                         "grid.auto_segments", "grid.collapsed",
                         "grid.abbreviate_unused", "grid.unused_run" }),
                     170.0) },
              attrs({ { "width", 0.0 }, { "height", 0.0 } })) });
}

/**
 * @brief The Display window: what the grid shows, and where.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 *
 * Its own settings - digits, the names across its ranges, its colours - then
 * each display rule that shows or hides them in a part of it: its rows, its
 * bits, and each part as the grid has it, shown or hidden; the last rule over a
 * cell wins. A rule is made from the grid's menus, on a row, a segment's
 * heading or a block selected.
 */
element_template
display_tab(
    const DModel& _model
)
{
    // PART_CHOICES
    //   constant: a rule's choices for one part, as its combo lists them;
    // a rule's -1, 1 and 0 in that order.
    static const std::vector<std::string> PART_CHOICES = {
        "as the grid", "shown", "hidden" };

    const std::vector<DDisplayRule>& rules = _model.doc.grid.rules;
    DTemplates                       rows;

    for (std::size_t i = 0; i < rules.size(); ++i)
    {
        const DDisplayRule& each   = rules[i];
        const std::string   prefix = format_dec(i) + ".";
        DTemplates          cells  = { label(rows_text(_model,
                                                       each.rows)),
                                       label(bits_text(each.lsb,
                                                       each.msb)) };

        for (int part = 0; part < SHOWN_PART_COUNT; ++part)
        {
            const int  value  = rule_part(each,
                                          static_cast<DShownPart>(part));
            const long choice = (value < 0) ? 0L : ( (value > 0) ? 1L : 2L );

            cells.push_back(combo(PART_CHOICES,
                                  choice,
                                  "display.edit",
                                  attrs({ { "target",
                                            prefix + format_dec(
                                                static_cast<DU64>(part)) },
                                          { "key", prefix + "part" +
                                                   format_dec(
                                                       static_cast<DU64>(
                                                           part)) },
                                          { "width", 1.0 } })));
        }

        cells.push_back(action_button("x",
                                      "display.remove",
                                      attrs({ { "value",
                                                static_cast<long>(i) },
                                              { "small", true },
                                              { "key", prefix + "remove" },
                                              { "tooltip", "remove the "
                                                           "rule" } })));
        rows.push_back(table_row(std::move(cells)));
    }

    DTemplates rule_list;

    if (rules.empty())
    {
        rule_list.push_back(muted("No rules: every cell shows what the grid "
                                  "does. Right-click a row, a segment's "
                                  "heading, or a block selected with "
                                  "Shift and a drag, and choose Show in..."));
    }
    else
    {
        rule_list.push_back(table("rules",
                                  { "rows", "bits", "digits", "names",
                                    "colours", "" },
                                  std::move(rows),
                                  attrs({ { "borders", "rows" },
                                          { "key", "table.rules" },
                                          { "widths",
                                            "0\n90\n96\n96\n96\n24" } })));
        rule_list.push_back(hrow({ action_button(
            "Clear every rule",
            "display.clear",
            attrs({ { "value", 0L },
                    { "tooltip", "every cell as the grid shows it" } })) }));
    }

    return hrow({
        panel("display_grid",
              { label("The grid shows",
                      attrs({ { "tone", "heading" } })),
                setting_control(_model,
                                "grid.show_digits"),
                setting_control(_model,
                                "grid.show_labels"),
                setting_control(_model,
                                "grid.show_colours"),
                muted("Rules show or hide these in parts of the grid: a "
                      "row, a group and every row in it, a run of bits, or "
                      "a block of both. The last rule over a cell wins.") },
              attrs({ { "width", 300.0 }, { "height", 0.0 } })),
        panel("display_rules",
              std::move(rule_list),
              attrs({ { "width", 0.0 }, { "height", 0.0 } })) });
}

/**
 * @brief The Sheet window: the sheet's own settings, and the probe.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
sheet_tab(
    const DModel& _model
)
{
    return hrow({
        panel("sheet",
              { form("sheet",
                     setting_rows(_model,
                                  {
                                  "sheet.title", "sheet.width", "sheet.prefix",
                                  "sheet.suffix", "sheet.numbering",
                                  "sheet.msb_left", "sheet.bytes" }),
                     150.0) },
              attrs({ { "width", 460.0 }, { "height", 0.0 } })),
        panel("probe",
              { label("The probe",
                      attrs({ { "tone", "heading" } })),
                muted("A scratch value, shown in the grid's top row. Click "
                      "its cells to flip bits, or type a value. The "
                      "operations act on it when asked."),
                hrow({ text_field("0x" + format_hex(_model.doc.probe,
                                                    0,
                                                    true),
                                  "probe.text",
                                  attrs({ { "width", 200.0 },
                                          { "key", "probe" } })),
                       action_button("Clear",
                                     "probe.clear") }),
                label(is_wide(_model.doc.width)
                          ? runs_text(_model.doc.probe,
                                      12)
                          : format_bin(_model.doc.probe.low(),
                                       _model.doc.width,
                                       8,
                                       ' '),
                      attrs({ { "wrap", true } })) },
              attrs({ { "width", 0.0 }, { "height", 0.0 } })) });
}

/**
 * @brief The Naming window: the sheet-wide trimming of names, kept out of the
 *        inspector, and the selected row's name as it comes out.
 *
 * @param[in] _model  the document in front.
 * @return the window's content.
 */
element_template
naming_tab(
    const DModel& _model
)
{
    DTemplates          preview;
    const DRow*         selected = find_row(_model.doc,
                                            _model.ui.selection.empty()
                                            ? 0 : _model.ui.selection.front());
    const DResolvedRow* resolved = selected != nullptr
        ? _model.res.find(selected->id) : nullptr;

    if (resolved != nullptr)
    {
        preview.push_back(label("Selected symbol",
                                attrs({ { "tone", "heading" } })));
        preview.push_back(form("naming_preview",
                               {
                                   form_row("local",
                                            label(selected->name)),
                                   form_row("full",
                                            label(resolved->full))
                               },
                               90.0));
    }
    else
    {
        preview.push_back(muted("Select a symbol or group to see its "
                                "effective name here."));
    }

    return hrow({
        panel("trim_rules",
              { label("Trim local names",
                      attrs({ { "tone", "heading" } })),
                muted("Comma-separated exact characters or sequences "
                      "to remove from the ends of each node's name. "
                      "Empty fields keep the name unchanged."),
                form("trimming",
                     setting_rows(_model,
                                  {
                                  "sheet.trim_both", "sheet.trim_left",
                                  "sheet.trim_right" }),
                     125.0),
                muted("Example: Right only = _ removes trailing _ "
                      "from D_FOO_ before names are joined. "
                      "Existing prefixes and suffixes stay untouched.") },
              attrs({ { "width", 440.0 }, { "height", 0.0 } })),
        panel("name_preview",
              std::move(preview),
              attrs({ { "width", 0.0 }, { "height", 0.0 } }))
    });
}

/**
 * @brief The Console window: every action the user has taken, as the window
 *        heard it.
 *
 * @param[in] _view  the window; the list reads its actions as each frame is
 *                   drawn.
 * @return the window's content.
 */
element_template
console_tab(
    const DShellView& _view
);

/**
 * @brief A tool window's content: what it shows of the document in front.
 *
 * @param[in] _view  the window and the document in front.
 * @param[in] _tool  the tool window.
 * @return the content.
 */
element_template
tool_content(
    const DShellView& _view,
    DTool             _tool
)
{
    const DModel& front = _view.front;

    switch (_tool)
    {
        case DTool::symbols:    return symbols_tool(_view);
        case DTool::inspector:  return inspector_tool(_view);
        case DTool::macros:     return macros_tab(front);
        case DTool::templates:  return templates_tab(front);
        case DTool::operations: return operations_tab(front);
        case DTool::issues:     return issues_tab(front);
        case DTool::grid_lines: return grid_tab(front);
        case DTool::colours:    return colours_tab(front);
        case DTool::columns:    return columns_tab(front);
        case DTool::naming:     return naming_tab(front);
        case DTool::sheet_page: return sheet_tab(front);
        case DTool::display:    return display_tab(front);
        case DTool::console:    return console_tab(_view);
    }

    return muted("");
}

/**
 * @brief A tool window's title: the issues' says how many there are.
 *
 * @param[in] _model  the document in front.
 * @param[in] _tool   the tool window.
 * @return the title.
 */
std::string
tool_caption(
    const DModel& _model,
    DTool         _tool
)
{
    if (_tool != DTool::issues)
    {
        return tool_title(_tool);
    }

    const int count = _model.res.errors + _model.res.warnings;

    return "Issues" + ((count > 0)
                           ? " (" + format_dec(static_cast<DU64>(count)) + ")"
                           : std::string());
}

// ------------------------------------------------------- the context menu

/**
 * @brief The add menu: each kind of row, then the Add node window.
 *
 * @return the menu's items.
 */
DTemplates
add_items()
{
    return {
        menu_item("Bit",
                  "edit.add",
                  attrs({ { "value", 0L } })),
        menu_item("Range",
                  "edit.add",
                  attrs({ { "value", 1L } })),
        menu_item("Value in a range",
                  "edit.add",
                  attrs({ { "value", 2L } })),
        menu_item("Literal",
                  "edit.add",
                  attrs({ { "value", 3L } })),
        menu_item("Expression",
                  "edit.add",
                  attrs({ { "value", 4L } })),
        menu_item("Macro",
                  "edit.add",
                  attrs({ { "value", 5L } })),
        separator(),
        menu_item("Group",
                  "edit.add",
                  attrs({ { "value", -1L } })),
        separator(),
        menu_item("Add node...",
                  "node.open") };
}

/**
 * @brief Whether the workspace has a window's tab pinned.
 *
 * @param[in] _workspace  the workspace.
 * @param[in] _key        the window's key.
 * @return `true` if it is pinned.
 */
bool
pinned_here(
    const DWorkspace&  _workspace,
    const std::string& _key
)
{
    return (std::find(_workspace.pinned.begin(),
                      _workspace.pinned.end(),
                      _key) != _workspace.pinned.end());
}

/**
 * @brief The menu of where the sheets' tabs run and which end they keep to.
 *
 * @param[in] _shell  the window.
 * @return the menu's items.
 *
 * Only what the Dear ImGui under uxoxo can do (tab_row_places) is offered, and
 * what it cannot shows as it is drawn.
 */
DTemplates
tab_places_menu(
    const DShellState& _shell
)
{
    // what the Dear ImGui under uxoxo can do with the row: begin it over a
    // column, and end it there and keep the tabs right
    const int  can   = tab_row_places();
    const bool right = ( (_shell.prefs.tabs_right) &&
                         (can >= 2) );
    const int  over  = static_cast<int>(_shell.prefs.tabs_over);
    DTemplates places;

    // each column the row can run over: every one, at least
    for (int i = 0; i < 4; ++i)
    {
        static const char* const OVER[] = { "Every column",
                                            "The bits",
                                            "The symbols column",
                                            "The value column" };
        const bool               able   = ( (i == 0) ||
                                            (can >= 1) );

        places.push_back(menu_item(
            OVER[i],
            "set",
            attrs({ { "target", std::string("environment.tabs_over") },
                    { "value", static_cast<long>(i) },
                    { "checkable", true },
                    { "checked", over == i },
                    { "enabled", able } })));
    }

    places.push_back(separator());
    places.push_back(menu_item(
        "At the left",
        "set",
        attrs({ { "target", std::string("environment.tabs_align") },
                { "value", 0L },
                { "checkable", true },
                { "checked", !right },
                { "enabled", can >= 2 } })));
    places.push_back(menu_item(
        "At the right",
        "set",
        attrs({ { "target", std::string("environment.tabs_align") },
                { "value", 1L },
                { "checkable", true },
                { "checked", right },
                { "enabled", can >= 2 } })));

    return places;
}

/**
 * @brief A tab's menu.
 *
 * @param[in] _view  the window and the document in front.
 * @return the menu's items.
 *
 * Close it, every other tab of its row, or those to its left or its right -
 * pinned tabs staying - pin or unpin it, rename a sheet's file, and where the
 * sheets' tabs run and which end they keep to.
 */
DTemplates
tab_items(
    const DShellView& _view
)
{
    const DShellState&              shell = _view.shell;
    const DWorkspace&               here  = shell.workspaces[shell.current];
    const DUiState&                 ui    = _view.front.ui;
    const std::vector<std::string>& tabs  = ui.menu_tabs;
    const auto                      at    = std::find(tabs.begin(),
                                                      tabs.end(),
                                                      ui.menu_tab);
    const bool                      held  = pinned_here(here,
                                                        ui.menu_tab);

    // closable
    //   how many of a run of tabs a close would close: those not pinned.
    auto closable = [&here](std::vector<std::string>::const_iterator _from,
                            std::vector<std::string>::const_iterator _to)
    {
        long count = 0;

        for (auto it = _from; it != _to; ++it)
        {
            count += pinned_here(here,
                                 *it) ? 0L : 1L;
        }

        return count;
    };

    const long left  = (at == tabs.end()) ? 0L
                                          : closable(tabs.begin(),
                                                     at);
    const long right = (at == tabs.end()) ? 0L
                                          : closable(at + 1,
                                                     tabs.end());
    const bool sheet = ( (ui.menu_tab.compare(0,
                                              3,
                                              "doc") == 0) &&
                         (ui.menu_tab.find('.') == std::string::npos) );

    // closing
    //   a "tabs.close" item: which tabs, and whether there are any.
    auto closing = [](const char* _text,
                      const char* _which,
                      bool        _any)
    {
        return menu_item(_text,
                         "tabs.close",
                         attrs({ { "which", std::string(_which) },
                                 { "enabled", _any } }));
    };

    DTemplates items = {
        label(ui.menu_tab_title,
              attrs({ { "tone", "muted" } })),
        separator(),
        closing("Close",
                "this",
                true),
        closing("Close all other tabs",
                "others",
                (left + right) > 0),
        closing("Close all tabs to the left",
                "left",
                left > 0),
        closing("Close all tabs to the right",
                "right",
                right > 0),
        separator(),
        menu_item(held ? "Unpin tab" : "Pin tab",
                  "tab.pin",
                  attrs({ { "target", ui.menu_tab },
                          { "value", !held } })) };

    if (sheet)
    {
        items.push_back(menu_item("Rename its file",
                                  "doc.rename",
                                  attrs({ { "value", static_cast<long>(
                                                         _view.front.id) } })));
    }

    items.push_back(separator());
    items.push_back(menu("The sheets' tabs",
                         tab_places_menu(shell)));

    return items;
}

/**
 * @brief The popup's first items for a row: its name, then renaming it,
 *        copying and pasting code, adding, duplicating, deleting and moving
 *        it; a group's opening and closing; the probe; and its issues.
 *
 * @param[in] _front     the document in front.
 * @param[in] _row       the row.
 * @param[in] _resolved  the row, resolved; or `nullptr`.
 * @param[in] _issues    whether the row has issues.
 * @return the items.
 */
DTemplates
row_edit_items(
    const DModel&       _front,
    const DRow&         _row,
    const DResolvedRow* _resolved,
    bool                _issues
)
{
    const DUiState& ui = _front.ui;
    const long      id = ui.menu_row;
    DTemplates      items;

    items.push_back(label((_resolved != nullptr) ? _resolved->full
                                                 : _row.name,
                          attrs({ { "tone", "muted" } })));
    items.push_back(separator());
    items.push_back(menu_item("Rename",
                              (ui.menu_where == "grid") ? "rename.grid"
                                                        : "rename.tree",
                              attrs({ { "value", id },
                                      { "shortcut", "F2" } })));
    items.push_back(menu_item("Copy as code",
                              "code.copy",
                              attrs({ { "value", id },
                                      { "shortcut",
                                        "Ctrl+Shift+C" } })));
    items.push_back(menu_item(
        can_contain(_row) ? "Paste code into it"
                          : "Paste code after it",
        "code.paste",
        attrs({ { "value", id }, { "shortcut", "Ctrl+Shift+V" } })));
    items.push_back(separator());
    items.push_back(menu(can_contain(_row)
                             ? "Add into it"
                             : "Add after it",
                         add_items()));
    items.push_back(menu_item("Duplicate",
                              "edit.duplicate",
                              attrs({ { "shortcut", "Ctrl+D" } })));
    items.push_back(menu_item("Delete",
                              "edit.delete",
                              attrs({ { "shortcut", "Del" } })));
    items.push_back(menu_item("Move up",
                              "edit.move_up",
                              attrs({ { "shortcut", "Alt+Up" } })));
    items.push_back(menu_item("Move down",
                              "edit.move_down",
                              attrs({ { "shortcut", "Alt+Down" } })));

    // a group, opened or closed with every group in it
    if (can_contain(_row))
    {
        items.push_back(separator());
        items.push_back(menu_item("Expand all inside",
                                  "tree.open_all",
                                  attrs({ { "value", id } })));
        items.push_back(menu_item("Collapse all inside",
                                  "tree.close_all",
                                  attrs({ { "value", id } })));
    }

    // a row with a value: into the probe
    if ( (_resolved != nullptr) &&
         (_resolved->has_value) )
    {
        items.push_back(separator());
        items.push_back(menu_item("Into the probe",
                                  "probe.row",
                                  attrs({ { "value", id } })));
    }

    // a row with issues: the Issues tab
    if (_issues)
    {
        items.push_back(menu_item("Show its issues",
                                  "tab.show",
                                  attrs({ { "value", 3L } })));
    }

    return items;
}

/**
 * @brief The popup's last items for a row: what it shows - it, the rows
 *        selected with it, or the block selected around it - and the order
 *        rows are shown in.
 *
 * @param[in]     _front     the document in front.
 * @param[in]     _row       the row.
 * @param[in]     _resolved  the row, resolved; or `nullptr`.
 * @param[in,out] _items     the items, added to.
 */
void
row_show_items(
    const DModel&       _front,
    const DRow&         _row,
    const DResolvedRow* _resolved,
    DTemplates&         _items
)
{
    const DUiState&   ui     = _front.ui;
    const bool        many   = ( (is_selected(_front,
                                              ui.menu_row)) &&
                                 (ui.selection.size() > 1) );
    const bool        parent = ( (can_contain(_row)) &&
                                 (!_row.children.empty()) );
    const std::string name   =
        (_resolved == nullptr)     ? _row.name
      : (_resolved->full.empty())  ? _resolved->local
                                   : _resolved->full;
    const std::string what   =
        many ? format_dec(static_cast<DU64>(ui.selection.size())) +
                   " rows selected"
      : (parent) ? name + " and its rows"
                 : name;

    _items.push_back(separator());
    _items.push_back(menu(many ? "Show in the rows selected"
                        : (_row.kind == DRowKind::group)
                             ? "Show in this group"
                        : (parent)
                             ? "Show in this range"
                             : "Show in this row",
                          display_items(_front,
                                        many ? ui.selection
                                             : std::vector<int>{
                                                   ui.menu_row },
                                        0,
                                        -1,
                                        what)));

    // a block selected around it
    if ( (!ui.grid_rect_rows.empty()) &&
         (std::find(ui.grid_rect_rows.begin(),
                    ui.grid_rect_rows.end(),
                    ui.menu_row) != ui.grid_rect_rows.end()) )
    {
        _items.push_back(menu("Show in the block selected",
                              display_items(_front,
                                            ui.grid_rect_rows,
                                            ui.grid_rect_low,
                                            ui.grid_rect_high,
                                            format_dec(
                                                static_cast<DU64>(
                                                    ui.grid_rect_rows
                                                        .size())) +
                                                " rows")));
    }

    _items.push_back(menu("Sort rows by",
                          sort_items(_front)));

    return;
}

/**
 * @brief The popup's items for a row: its edits, then what it shows.
 *
 * @param[in] _front  the document in front, its menu opened for a row.
 * @return the items; none where the row is gone.
 */
DTemplates
row_items(
    const DModel& _front
)
{
    const DUiState&     ui       = _front.ui;
    const DRow*         r        = find_row(_front.doc,
                                            ui.menu_row);
    const DResolvedRow* resolved = _front.res.find(ui.menu_row);
    bool                issues   = false;

    // a row gone since the menu opened
    if (r == nullptr)
    {
        return DTemplates();
    }

    for (const DIssue& each : _front.res.issues)
    {
        issues = ( (issues) ||
                   (each.row == ui.menu_row) );
    }

    DTemplates items = row_edit_items(_front,
                                      *r,
                                      resolved,
                                      issues);

    row_show_items(_front,
                   *r,
                   resolved,
                   items);

    return items;
}

/**
 * @brief The popup's items for a segment of the grid's columns: its bits;
 *        renaming, collapsing or removing it; and what its bits show, in
 *        every row.
 *
 * @param[in] _front  the document in front, its menu opened for a segment.
 * @return the items.
 */
DTemplates
segment_items(
    const DModel& _front
)
{
    const DUiState&  ui        = _front.ui;
    const bool       user      = ( (ui.menu_segment >= 0) &&
                                   (static_cast<std::size_t>(
                                        ui.menu_segment) <
                                    _front.doc.segments.size()) );
    const bool       collapsed =
        ( (user) &&
          (_front.doc.segments[static_cast<std::size_t>(
               ui.menu_segment)].collapsed) );
    const long       index     = user ? static_cast<long>(ui.menu_segment)
                                      : -1L;
    const option_set band      =
        attrs({ { "value", index },
                { "lsb", static_cast<long>(ui.menu_lsb) },
                { "msb", static_cast<long>(ui.menu_msb) } });
    DTemplates       items;

    items.push_back(label("bits " +
                              format_dec(static_cast<DU64>(ui.menu_msb)) +
                              ".." +
                              format_dec(static_cast<DU64>(ui.menu_lsb)),
                          attrs({ { "tone", "muted" } })));
    items.push_back(separator());
    items.push_back(menu_item("Rename",
                              "rename.segment",
                              band));
    items.push_back(menu_item(collapsed ? "Expand" : "Collapse",
                              "grid.segment",
                              band));

    // a segment of the user's: removed
    if (user)
    {
        items.push_back(menu_item("Remove the segment",
                                  "segment.remove",
                                  attrs({ { "value", index } })));
    }

    // what its bits show, in every row
    items.push_back(separator());
    items.push_back(menu("Show in these bits",
                         display_items(_front,
                                       {},
                                       ui.menu_lsb,
                                       ui.menu_msb,
                                       "every row")));

    return items;
}

/**
 * @brief The popup's items for a probe or usage row: where it is shown,
 *        another of it, removing it, and clearing the probe.
 *
 * @param[in] _front  the document in front, its menu opened for the row.
 * @return the items; none where the row is gone.
 */
DTemplates
special_items(
    const DModel& _front
)
{
    const DSpecialRow* one = find_special(_front.doc.grid,
                                          _front.ui.menu_special);
    DTemplates         items;

    // a row gone since the menu opened
    if (one == nullptr)
    {
        return items;
    }

    const long id    = one->id;
    const bool probe = (one->kind == DSpecialKind::probe);

    // place
    //   a "special.place" item, checked where the row is.
    auto place = [&items, id, one](const char*   _label,
                                   DSpecialPlace _where)
    {
        items.push_back(menu_item(
            _label,
            "special.place",
            attrs({ { "value", id },
                    { "place", std::string(place_name(_where)) },
                    { "parent", 0L },
                    { "before", 0L },
                    { "ahead", 0L },
                    { "checkable", true },
                    { "checked", one->place == _where },
                    { "enabled", ( (one->place != _where) ||
                                   (_where !=
                                    DSpecialPlace::tree) ) } })));

        return;
    };

    items.push_back(label(probe ? "the probe" : "the usage",
                          attrs({ { "tone", "muted" } })));
    items.push_back(separator());
    place("Pin to the top",
          DSpecialPlace::top);
    place("Pin to the bottom",
          DSpecialPlace::bottom);
    place("Among the rows",
          DSpecialPlace::tree);
    items.push_back(label(probe ? "drag it by its name to place it "
                                  "among the rows"
                                : "drag it by its name into a group "
                                  "to count only the group's",
                          attrs({ { "tone", "muted" } })));
    items.push_back(separator());
    items.push_back(menu_item(probe ? "Add another probe row"
                                    : "Add another usage row",
                              "special.duplicate",
                              attrs({ { "value", id } })));
    items.push_back(menu_item("Remove this row",
                              "special.remove",
                              attrs({ { "value", id } })));

    // the probe: cleared
    if (probe)
    {
        items.push_back(separator());
        items.push_back(menu_item("Clear the probe",
                                  "probe.clear",
                                  attrs({ { "value", 0L } })));
    }

    return items;
}

/**
 * @brief The popup's items for the symbols and value columns' heading: the
 *        order they show the rows in, what they list them by, and which of
 *        them are shown.
 *
 * @param[in] _front  the document in front.
 * @return the items.
 */
DTemplates
columns_items(
    const DModel& _front
)
{
    DTemplates items = sort_items(_front);

    items.push_back(separator());
    items.push_back(menu("Symbols by",
                         names_by_items(_front)));
    items.push_back(separator());
    items.push_back(setting_toggle(_front,
                                   "Symbols column",
                                   "grid.show_names"));
    items.push_back(setting_toggle(_front,
                                   "Value column",
                                   "grid.show_values"));
    items.push_back(setting_toggle(_front,
                                   "Value before Symbols",
                                   "grid.values_first"));

    return items;
}

/**
 * @brief The popup's items for the add control: each kind to add, then the
 *        probe's and the usage's rows, shown or not.
 *
 * @param[in] _front  the document in front.
 * @return the items.
 */
DTemplates
add_menu_items(
    const DModel& _front
)
{
    const bool probe = _front.doc.grid.show_probe;
    const bool usage = _front.doc.grid.show_usage;
    DTemplates items = add_items();

    items.push_back(separator());
    items.push_back(menu_item("Show probe",
                              "set",
                              attrs({ { "target", "grid.show_probe" },
                                      { "value", !probe },
                                      { "checkable", true },
                                      { "checked", probe } })));
    items.push_back(menu_item("Show allocated",
                              "set",
                              attrs({ { "target", "grid.show_usage" },
                                      { "value", !usage },
                                      { "checkable", true },
                                      { "checked", usage } })));

    return items;
}

/**
 * @brief The popup's items for the sheet: adding, pasting and copying code,
 *        opening and closing every group, the rows' order, and what every
 *        row shows, with the display rules over them.
 *
 * @param[in] _front  the document in front.
 * @return the items.
 */
DTemplates
sheet_items(
    const DModel& _front
)
{
    const long display = static_cast<long>(DTool::display);
    const bool rules   = !_front.doc.grid.rules.empty();
    DTemplates items;
    DTemplates everywhere;

    items.push_back(menu("Add",
                         add_items()));
    items.push_back(menu_item("Paste code",
                              "code.paste",
                              attrs({ { "value", 0L },
                                      { "shortcut", "Ctrl+Shift+V" } })));
    items.push_back(menu_item("Copy the whole sheet as code",
                              "code.copy",
                              attrs({ { "value", 0L } })));
    items.push_back(separator());
    items.push_back(menu_item("Expand all groups",
                              "tree.open_all",
                              attrs({ { "value", 0L },
                                      { "shortcut",
                                        "Ctrl+Shift+Plus" } })));
    items.push_back(menu_item("Collapse all groups",
                              "tree.close_all",
                              attrs({ { "value", 0L },
                                      { "shortcut",
                                        "Ctrl+Shift+Minus" } })));
    items.push_back(separator());
    items.push_back(menu("Sort rows by",
                         sort_items(_front)));

    // what every row shows, and the display rules over them
    everywhere.push_back(setting_toggle(_front,
                                        "Digits in cells",
                                        "grid.show_digits"));
    everywhere.push_back(setting_toggle(_front,
                                        "Names across ranges",
                                        "grid.show_labels"));
    everywhere.push_back(setting_toggle(_front,
                                        "Colours",
                                        "grid.show_colours"));
    everywhere.push_back(separator());
    everywhere.push_back(menu_item("Every display rule...",
                                   "tool.open",
                                   attrs({ { "value", display } })));
    everywhere.push_back(menu_item("Clear the display rules",
                                   "display.clear",
                                   attrs({ { "value", 0L },
                                           { "enabled", rules } })));
    items.push_back(menu("Show everywhere",
                         std::move(everywhere)));

    return items;
}

/**
 * @brief The one popup the window has.
 *
 * @param[in] _view  the window and the document in front.
 * @return the popup.
 *
 * Its items are made from what the model says it was opened for: a row, a
 * segment of the grid's columns, a probe or usage row, a button over the
 * symbols column, their heading, the add control, a tab, or the sheet.
 */
element_template
context_menu(
    const DShellView& _view
)
{
    const DModel&   front = _view.front;
    const DUiState& ui    = front.ui;
    DTemplates      items;

    // what it was opened for
    if (ui.menu_kind == "tab")
    {
        items = tab_items(_view);
    }
    else if (ui.menu_kind == "row")
    {
        items = row_items(front);
    }
    else if (ui.menu_kind == "segment")
    {
        items = segment_items(front);
    }
    else if (ui.menu_kind == "special")
    {
        items = special_items(front);
    }
    else if (ui.menu_kind == "names_by")
    {
        // a right-click on a button over the symbols column
        items = names_by_items(front);
        items.push_back(separator());
        items.push_back(menu("Sort rows by",
                             sort_items(front)));
    }
    else if (ui.menu_kind == "columns")
    {
        items = columns_items(front);
    }
    else if (ui.menu_where == "add")
    {
        items = add_menu_items(front);
    }
    else
    {
        items = sheet_items(front);
    }

    return popup("context",
                 std::move(items),
                 attrs({ { "open", ui.menu_open },
                         { "key", "context" } }));
}

// --------------------------------------------------------- the dock windows

/**
 * @brief A place in a new workspace's layout, as the dock space's layout names
 *        it.
 *
 * @param[in] _slot  the place.
 * @return "left", "right", "top" or "bottom".
 */
const char*
slot_name(
    DDockSlot _slot
)
{
    switch (_slot)
    {
        case DDockSlot::left:   return "left";
        case DDockSlot::right:  return "right";
        case DDockSlot::bottom: return "bottom";
        case DDockSlot::top:    break;
    }

    return "top";
}

/**
 * @brief A workspace's dock space's id, as its attribute carries it: text,
 *        which holds every id a 32-bit hash makes on every platform.
 *
 * @param[in] _workspace  the workspace.
 * @return the id, in decimal.
 */
std::string
dock_text(
    const DWorkspace& _workspace
)
{
    return format_dec(static_cast<DU64>(dock_id(_workspace.id)));
}

/**
 * @brief The key of a document's window for one of its definition files.
 *
 * @param[in] _document  the document's id.
 * @param[in] _index     the file's place among the sheet's.
 * @return the key.
 */
std::string
definition_key(
    int         _document,
    std::size_t _index
)
{
    return document_key(_document) + ".def" +
           format_dec(static_cast<DU64>(_index));
}

/**
 * @brief A document's window: its bit grid, flush, under a tab with its file's
 *        name and a dot while it has changes.
 *
 * @param[in] _view      the window.
 * @param[in] _document  the document.
 * @param[in] _with      the key of the window it docks beside the first time it
 *                       is shown; empty for the middle.
 * @return the window.
 *
 * It docks beside the document before it the first time it is shown - or in the
 * middle - and among this workspace's documents at once when it has just come
 * from another.
 */
element_template
document_window(
    const DShellView&  _view,
    const DModel&      _document,
    const std::string& _with
)
{
    const DShellState& shell   = _view.shell;
    const DWorkspace&  here    = shell.workspaces[shell.current];
    const std::string  key     = document_key(_document.id);
    const long         id      = static_cast<long>(_document.id);
    const bool         front   = (_document.id == _view.front.id);
    const bool         placed  =
        (std::find(here.placed.begin(),
                   here.placed.end(),
                   _document.id) !=
         here.placed.end());
    const bool         ops     =
        here.tools[static_cast<std::size_t>(DTool::operations)];
    const std::string  preview =
        ( (front) &&
          (ops) ) ? tool_window_key(here.id,
                                    DTool::operations)
                  : std::string();

    return dock_window(key,
                       file_name(_document),
                       { bit_grid(attrs({ { "document", id },
                                          { "preview_window", preview },
                                          { "front", front },
                                          { "key", "grid" } })) },
                       attrs({ { "dockspace", dock_text(here) },
                               { "dock_with", _with },
                               { "place", placed },
                               { "focus", here.raise == _document.id },
                               { "zoom", static_cast<double>(
                                             zoom_of(shell,
                                                     key)) },
                               { "zoom_action", "view.zoom" },
                               { "close_action", "doc.close" },
                               { "focus_action", "doc.activate" },
                               { "value", id },
                               { "document", id },
                               { "unsaved", _document.ui.dirty },
                               { "scroll", false },
                               { "flush", true },
                               { "tab_row", true },
                               { "tabs_over", static_cast<long>(
                                                  shell.prefs.tabs_over) },
                               { "tabs_right", shell.prefs.tabs_right },
                               { "pinned", pinned_here(here,
                                                       key) },
                               { "tab_menu_action", "context.tab" },
                               { "rename_action", "doc.rename" },
                               { "renaming", _document.ui.file_renaming },
                               { "rename_focus",
                                 _document.ui.file_rename_focus },
                               { "rename_text", file_name(_document) },
                               { "rename_commit", "doc.rename.commit" },
                               { "rename_cancel", "doc.rename.cancel" } }));
}

/**
 * @brief One of a document's imported definition files, beside the document:
 *        its x removes the file from the sheet, a step to undo.
 *
 * @param[in] _view      the window.
 * @param[in] _document  the document.
 * @param[in] _index     the file's place among the sheet's.
 * @return the window.
 */
element_template
definition_window(
    const DShellView& _view,
    const DModel&     _document,
    std::size_t       _index
)
{
    const DShellState&       shell  = _view.shell;
    const DWorkspace&        here   = shell.workspaces[shell.current];
    const DDefinitionSource& source = _document.doc.definitions[_index];
    const std::string        key    = definition_key(_document.id,
                                                     _index);
    const long               id     = static_cast<long>(_document.id);
    const std::size_t        slash  = source.path.find_last_of("/\\");
    std::string              name   = (slash == std::string::npos)
                                          ? source.path
                                          : source.path.substr(slash + 1);

    if (name.empty())
    {
        name = "definitions " + format_dec(static_cast<DU64>(_index) + 1);
    }

    return dock_window(key,
                       name,
                       { definition_view(attrs({
                             { "document", id },
                             { "value", static_cast<long>(_index) },
                             { "key", "definition" } })) },
                       attrs({ { "dockspace", dock_text(here) },
                               { "dock_with", document_key(_document.id) },
                               { "focus",
                                 ( (_document.ui.definition_raise) &&
                                   (_document.ui.definition ==
                                    static_cast<int>(_index)) ) },
                               { "zoom", static_cast<double>(
                                             zoom_of(shell,
                                                     key)) },
                               { "zoom_action", "view.zoom" },
                               { "pinned", pinned_here(here,
                                                       key) },
                               { "tab_menu_action", "context.tab" },
                               { "close_action", "definitions.remove" },
                               { "focus_action", "definitions.front" },
                               { "value", static_cast<long>(_index) },
                               { "document", id } }));
}

/**
 * @brief A tool window of the workspace in front, showing the document in
 *        front: its x closes it, and View opens it again where it was.
 *
 * @param[in] _view  the window and the document in front.
 * @param[in] _tool  the tool window.
 * @return the window.
 */
element_template
tool_window(
    const DShellView& _view,
    DTool             _tool
)
{
    const DShellState& shell = _view.shell;
    const DWorkspace&  here  = shell.workspaces[shell.current];
    const std::string  key   = tool_window_key(here.id,
                                               _tool);
    const std::size_t  index = static_cast<std::size_t>(_tool);

    return dock_window(key,
                       tool_caption(_view.front,
                                    _tool),
                       { tool_content(_view,
                                      _tool) },
                       attrs({ { "dockspace", dock_text(here) },
                               { "focus", here.focus[index] },
                               { "zoom", static_cast<double>(
                                             zoom_of(shell,
                                                     key)) },
                               { "zoom_action", "view.zoom" },
                               { "close_action", "tool.close" },
                               { "pinned", pinned_here(here,
                                                       key) },
                               { "tab_menu_action", "context.tab" },
                               { "value", static_cast<long>(index) },
                               { "hscroll", true } }));
}

// ---------------------------------------------------------------- options

/**
 * @brief The control that edits one of the window's own settings, as its kind
 *        wants.
 *
 * @param[in] _shell  the window.
 * @param[in] _path   the setting's path.
 * @return the control; a muted label where no setting has the path.
 */
element_template
env_control(
    const DShellState& _shell,
    const std::string& _path
)
{
    const DEnvSetting* found = find_env_setting(_path);

    if (found == nullptr)
    {
        return muted("(no setting " + _path + ")");
    }

    const double     value = found->read(_shell);
    const option_set base  = attrs({ { "target", _path },
                                     { "key", _path },
                                     { "tooltip", found->help } });

    switch (found->kind)
    {
        case DSettingKind::flag:
            return toggle(found->label,
                          value != 0.0,
                          "set",
                          base);

        case DSettingKind::choice:
            return combo(found->choices,
                         static_cast<long>(value),
                         "set",
                         ::djinterp::overlay(attrs({ { "width", 1.0 } }),
                                             base));

        case DSettingKind::colour:
        {
            const DRgba colour = static_cast<DRgba>(value);

            return color_field(channel(colour,
                                       0),
                               channel(colour,
                                       1),
                               channel(colour,
                                       2),
                               channel(colour,
                                       3),
                               "set",
                               base);
        }

        default:
            break;
    }

    return muted(_path);
}

/**
 * @brief The settings a page of the Options window shows.
 *
 * @param[in] _page  the page.
 * @return their paths, in order; none for the settings files' page.
 */
std::vector<std::string>
page_paths(
    int _page
)
{
    // COLUMNS
    //   constant: the grid's settings the columns' page shows, not the
    // grid's.
    static const std::vector<std::string> COLUMNS = {
        "grid.sort_by", "grid.sort_descending", "grid.auto_segments",
        "grid.collapsed", "grid.abbreviate_unused", "grid.unused_run" };

    std::vector<std::string> out;

    // under
    //   every sheet setting whose path begins so, but those named.
    auto under = [&out](const std::string&              _head,
                        const std::vector<std::string>& _not)
    {
        for (const DSetting& each : settings())
        {
            if ( (each.path.compare(0,
                                    _head.size(),
                                    _head) == 0) &&
                 (std::find(_not.begin(),
                            _not.end(),
                            each.path) ==
                  _not.end()) )
            {
                out.push_back(each.path);
            }
        }

        return;
    };

    switch (_page)
    {
        case 0:
            return { "environment.theme", "environment.scheme",
                     "environment.restore" };

        case 1:
            return { "environment.merged", "environment.tabs_over",
                     "environment.tabs_align" };

        case 2:
            return { "environment.add", "environment.add_kind",
                     "environment.child", "environment.child_fill",
                     "environment.node_as",
                     "environment.new_colour", "environment.new_rgba" };

        case 4:
            return { "sheet.title", "sheet.width", "sheet.numbering",
                     "sheet.msb_left", "sheet.bytes", "sheet.prefix",
                     "sheet.suffix" };

        case 5:
            return { "sheet.trim_both", "sheet.trim_left",
                     "sheet.trim_right", "sheet.environment" };

        case 6:
            under("grid.",
                  COLUMNS);
            break;

        case 7:
            under("colours.",
                  {});
            break;

        case 8:
            return COLUMNS;

        case 9:
            under("gen.",
                  {});
            break;

        default:
            break;
    }

    return out;
}

/**
 * @brief A setting's label where nothing around it says what it is about: a
 *        grid line's four, as "Lines between bits: thickness".
 *
 * @param[in] _path   the setting's path.
 * @param[in] _label  its own label.
 * @return the label.
 */
std::string
full_label(
    const std::string& _path,
    const std::string& _label
)
{
    // LINES
    //   constant: each kind of grid line's key, and what it is called.
    static const char* const LINES[][2] = {
        { "minor", "between bits" },     { "major", "every n bits" },
        { "rows", "between rows" },      { "groups", "above groups" },
        { "segments", "at segment edges" }, { "border", "around the grid" } };

    for (const auto& each : LINES)
    {
        const std::string head = std::string("grid.") + each[0] + ".";

        if (_path.compare(0,
                          head.size(),
                          head) == 0)
        {
            return std::string("Lines ") + each[1] + ": " + _label;
        }
    }

    return _label;
}

/**
 * @brief A form's rows for settings, the window's own or the sheet's.
 *
 * @param[in] _view   the window and the document in front.
 * @param[in] _paths  the settings' paths, in order.
 * @return a row for each; a flag's label is its toggle's own.
 */
DTemplates
option_rows(
    const DShellView&               _view,
    const std::vector<std::string>& _paths
)
{
    DTemplates rows;

    for (const std::string& path : _paths)
    {
        if (is_environment(path))
        {
            const DEnvSetting* found = find_env_setting(path);

            if (found == nullptr)
            {
                continue;
            }

            rows.push_back((found->kind == DSettingKind::flag)
                               ? table_row({ label(""),
                                             env_control(_view.shell,
                                                         path) })
                               : form_row(found->label,
                                          env_control(_view.shell,
                                                      path)));

            continue;
        }

        const DSetting* found = find_setting(path);

        if (found == nullptr)
        {
            continue;
        }

        // a flag's label is its own; a line's says which line
        const std::string said = full_label(path,
                                            found->label);

        rows.push_back((found->kind == DSettingKind::flag)
                           ? table_row({ label(""),
                                         setting_control(
                                             _view.front,
                                             path,
                                             attrs({ { "text", said } })) })
                           : form_row(said,
                                      setting_control(_view.front,
                                                      path)));
    }

    return rows;
}

/**
 * @brief A text in lower case, to search without regard to case.
 *
 * @param[in] _text  the text, taken by value.
 * @return the text, its ASCII letters lowered.
 */
std::string
lowered(
    std::string _text
)
{
    for (char& each : _text)
    {
        each = static_cast<char>(
            std::tolower(static_cast<unsigned char>(each)));
    }

    return _text;
}

/**
 * @brief Whether a setting's label, path or help holds the text searched for.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _query  the text searched for, lower-cased.
 * @return `true` if one holds it.
 */
bool
matches(
    const std::string& _path,
    const std::string& _query
)
{
    std::string said = _path;

    if (const DEnvSetting* own = find_env_setting(_path))
    {
        said += " " + own->label + " " + own->help;
    }
    else if (const DSetting* found = find_setting(_path))
    {
        said += " " + full_label(_path,
                                 found->label) + " " + found->help;
    }

    return (lowered(said).find(lowered(_query)) != std::string::npos);
}

/**
 * @brief The Options window's settings files page.
 *
 * @param[in] _view  the window.
 * @return the page's rows.
 *
 * A file to export the settings to or import them from, and the files the
 * window keeps, each to apply again, to forget, or to delete.
 */
DTemplates
files_page(
    const DShellView& _view
)
{
    const DShellState&              shell = _view.shell;
    const std::vector<std::string>& files = shell.prefs.settings_files;
    const bool                      named = !shell.settings_path.empty();
    DTemplates                      rows;

    for (std::size_t i = 0; i < files.size(); ++i)
    {
        const long index = static_cast<long>(i);

        rows.push_back(table_row({
            label(files[i],
                  attrs({ { "wrap", true } })),
            hrow({ action_button("Apply",
                                 "settings.apply",
                                 attrs({ { "value", index },
                                         { "small", true },
                                         { "tooltip", "the window and the "
                                           "sheet in front take its "
                                           "settings" } })),
                   action_button("Forget",
                                 "settings.forget",
                                 attrs({ { "value", index },
                                         { "small", true },
                                         { "tooltip", "off the list; the "
                                           "file stays where it is" } })),
                   action_button("Delete",
                                 "settings.delete",
                                 attrs({ { "value", index },
                                         { "small", true },
                                         { "tooltip", "the file deleted, "
                                           "and off the list" } })) }) }));
    }

    DTemplates page = {
        muted("A settings file holds the window's own settings and the "
              "sheet's preferences: how it is drawn and how its header is "
              "written -- not its title, width or names. Export them, and "
              "import them into another sheet, or another window. The "
              "files are kept on the list below while they are where they "
              "were, until you forget or delete them."),
        hrow({ text_field(shell.settings_path,
                          "settings.path",
                          attrs({ { "key", "settings.path" },
                                  { "width", 360.0 },
                                  { "placeholder",
                                    "my.bitwisedom-settings.json" },
                                  { "tooltip", "the settings file to "
                                               "export to or import "
                                               "from" } })),
               action_button("Export",
                             "settings.export",
                             attrs({ { "tooltip", "write the window's "
                                       "settings and the sheet's "
                                       "preferences to the file" } }),
                             named),
               action_button("Import",
                             "settings.import",
                             attrs({ { "tooltip", "read the file, and "
                                       "apply what it holds: one step to "
                                       "undo, for the sheet's" } }),
                             named) }) };

    if (rows.empty())
    {
        page.push_back(muted("No settings files kept yet."));
    }
    else
    {
        page.push_back(table("settings.files",
                             { "file", "" },
                             std::move(rows),
                             attrs({ { "borders", "rows" },
                                     { "key", "table.settings_files" },
                                     { "widths", "0\n190" } })));
    }

    return page;
}

/**
 * @brief The places a row in the making can go: the sheet's own rows, and
 *        each group or range, by its full name.
 *
 * @param[in]  _model   the document in front.
 * @param[in]  _parent  the place it goes now.
 * @param[out] _into    receives that place's index among them.
 * @return the places' names.
 */
std::vector<std::string>
place_names(
    const DModel& _model,
    int           _parent,
    long*         _into
)
{
    const std::vector<int>   places = container_choices(_model.doc);
    std::vector<std::string> names;

    for (std::size_t i = 0; i < places.size(); ++i)
    {
        const DResolvedRow* each = _model.res.find(places[i]);

        names.push_back( (places[i] == 0) ? std::string("the sheet's own rows")
                       : (each == nullptr) ? std::string("?")
                       : (each->full.empty()) ? each->local
                                              : each->full);

        // the place it goes now
        if (places[i] == _parent)
        {
            *_into = static_cast<long>(i);
        }
    }

    return names;
}

/**
 * @brief What a row in the making comes to, tried on a copy of the sheet: its
 *        name and value, the issues it would have, and why it was refused.
 *
 * @param[in] _model  the document in front, whose row in the making it shows.
 * @param[in] _group  whether the row is a group, which has no value.
 * @return the parts.
 */
DTemplates
node_result(
    const DModel& _model,
    bool          _group
)
{
    const DNodeDraft& n = _model.ui.node;
    DTemplates        result;

    // it resolves: its name, and its value
    if (n.resolves)
    {
        const std::string named = n.resolved.full.empty() ? n.resolved.local
                                                          : n.resolved.full;

        result.push_back(coloured(_model,
                                  named,
                                  n.resolved.colour));

        if ( (!_group) &&
             (n.resolved.has_value) )
        {
            result.push_back(shared_form("node.value",
                                         value_rows(_model,
                                                    n.resolved)));
        }
    }

    for (const DIssue& each : n.issues)
    {
        result.push_back(level_label(each.message,
                                     each.level,
                                     true));
    }

    // refused, and why
    if (!n.refused.empty())
    {
        result.push_back(level_label(n.refused,
                                     DSeverity::error,
                                     true));
    }

    return result;
}

/**
 * @brief The Add node window's form.
 *
 * @param[in] _model  the document in front, whose row in the making it shows.
 * @return the form's parts.
 *
 * What kind of row, where it goes - in which group or range, first or last -
 * its name, and everything else a row has, as the inspector shows it; then what
 * it comes to, tried on a copy of the sheet - its name and value, and the
 * issues it would have - and the buttons that add it.
 */
DTemplates
node_content(
    const DModel& _model
)
{
    const DNodeDraft& n     = _model.ui.node;
    const DRow&       draft = n.draft;
    const bool        group = (draft.kind == DRowKind::group);
    DTemplates        top;

    // where it goes: the sheet's own rows, or a group or range
    long                           into  = 0;
    const std::vector<std::string> names = place_names(_model,
                                                       n.parent,
                                                       &into);
    const std::vector<std::string> kinds(NODE_KINDS,
                                         NODE_KINDS + NODE_KIND_COUNT);

    top.push_back(form_row("kind",
                           combo(kinds,
                                 group ? static_cast<long>(NODE_KIND_COUNT - 1)
                                       : static_cast<long>(draft.def),
                                 "node.kind",
                                 attrs({ { "width", 1.0 },
                                         { "key", "node.kind" } }))));
    top.push_back(form_row("into",
                           combo(names,
                                 into,
                                 "node.parent",
                                 attrs({ { "width", 1.0 },
                                         { "key", "node.parent" } }))));
    top.push_back(form_row("goes",
                           combo({ "last there", "first there" },
                                 n.first ? 1L : 0L,
                                 "node.first",
                                 attrs({ { "width", 1.0 },
                                         { "key", "node.first" } }))));
    top.push_back(form_row("name",
                           text_field(draft.name,
                                      "node.name",
                                      attrs({ { "key", "node.name" },
                                              { "placeholder", n.fresh },
                                              { "tooltip",
                                                "left empty, it is " +
                                                    n.fresh } }))));

    if (!group)
    {
        const DResolvedRow shown = n.resolves ? n.resolved : DResolvedRow{};

        for (element_template& each : definition_rows(_model,
                                                      draft,
                                                      shown,
                                                      "node."))
        {
            top.push_back(std::move(each));
        }
    }

    // what it comes to
    DTemplates result = node_result(_model,
                                    group);
    const bool can    = n.refused.empty();

    return {
        muted("A row of any kind, made in full before it is added. Each add "
              "is a step to undo; the window stays open for the next."),
        shared_form("node.definition",
                    std::move(top)),
        section("Naming and format",
                { shared_form("node.common",
                              common_rows(_model,
                                          draft,
                                          "node.")) }),
        separator("What it comes to"),
        column(std::move(result),
               2,
               attrs({ { "key", "node.result" } })),
        separator(),
        hrow({ action_button("Add",
                             "node.add",
                             attrs({ { "close", false },
                                     { "key", "node.add" },
                                     { "tooltip", "add it, and start the "
                                                  "next" } }),
                             can),
               action_button("Add and close",
                             "node.add",
                             attrs({ { "close", true },
                                     { "key", "node.add_close" } }),
                             can),
               action_button("Close",
                             "node.close",
                             attrs({ { "key", "node.close" } })) }) };
}

/*
console_tab
  The console: every action the user has taken, as the window heard it -
its name and what it carried, the sheet it was done in, and when - the
latest first. An action done many times in a row - a drag, a slider, a
name typed - is one line, with how many times. The list reads the actions
as each frame is drawn: an action taken is listed without the window being
built again.
*/
element_template
console_tab(
    const DShellView& _view
)
{
    (void)_view;

    return action_list(attrs({ { "key", "console.list" } }));
}

/**
 * @brief What the status bar says of the sheet in front: its file, its width,
 *        its symbols and its issues, the row selected, and the bit the grid's
 *        cursor is on.
 *
 * @param[in] _model  the document in front.
 * @return the text.
 */
std::string
status_text(
    const DModel& _model
)
{
    int symbols = 0;

    for (const DResolvedRow& each : _model.res.rows)
    {
        symbols += (each.kind == DRowKind::symbol) ? 1 : 0;
    }

    std::string text = file_name(_model) + "    " +
                       format_dec(static_cast<DU64>(_model.doc.width)) +
                       " bits    " +
                       format_dec(static_cast<DU64>(symbols)) +
                       " symbol(s)    ";

    if ( (_model.res.errors == 0) &&
         (_model.res.warnings == 0) )
    {
        text += "no issues";
    }
    else
    {
        text += format_dec(static_cast<DU64>(_model.res.errors)) +
                " error(s), " +
                format_dec(static_cast<DU64>(_model.res.warnings)) +
                " warning(s)";
    }

    const std::vector<int>& selection = _model.ui.selection;

    if (selection.size() == 1)
    {
        const DResolvedRow* chosen = _model.res.find(selection.front());

        if (chosen != nullptr)
        {
            text += "    " + (chosen->full.empty() ? chosen->local
                                                   : chosen->full);
        }
    }
    else if (selection.size() > 1)
    {
        text += "    " + format_dec(static_cast<DU64>(selection.size())) +
                " rows selected";
    }

    // the cursor's bit, as the sheet numbers its bits
    const DUiState& ui = _model.ui;

    if ( (ui.cursor_row != 0)                   &&
         (active_row(_model) == ui.cursor_row)  &&
         (ui.cursor_column >= 0)                &&
         (ui.cursor_column < _model.doc.width) )
    {
        const int shown = (_model.doc.bits == DNumbering::lsb0)
                              ? ui.cursor_column
                              : (_model.doc.width - 1 - ui.cursor_column);

        text += "    bit " + format_dec(static_cast<DU64>(shown));
    }

    return text;
}

/**
 * @brief The Add node window: a tab among the sheets, or a window of its own
 *        over them, as the preferences say.
 *
 * @param[in] _view  the window and the document in front.
 * @return the window.
 *
 * Each is its own window to ImGui, so either keeps where it was put. It shows
 * the document in front's row in the making.
 */
element_template
add_node_window(
    const DShellView& _view
)
{
    const DShellState& shell = _view.shell;
    const DWorkspace&  here  = shell.workspaces[shell.current];
    const bool         tab   = (shell.prefs.node_as == DNodeWindow::tab);
    const std::string  key   = tab ? "node.tab" : "node.window";
    option_set         made  = attrs({
        { "close_action", "node.close" },
        { "focus", shell.node_raise },
        { "zoom", static_cast<double>(zoom_of(shell,
                                              key)) },
        { "zoom_action", "view.zoom" },
        { "document", static_cast<long>(_view.front.id) } });

    if (tab)
    {
        made = ::djinterp::overlay(made,
                                   attrs({ { "dockspace", dock_text(here) },
                                           { "dock_with",
                                             document_key(_view.front.id) },
                                           { "pinned",
                                             pinned_here(here,
                                                         key) },
                                           { "tab_menu_action",
                                             "context.tab" },
                                           { "hscroll", true } }));
    }
    else
    {
        made = ::djinterp::overlay(made,
                                   attrs({ { "dockable", false },
                                           { "width", 560.0 },
                                           { "height", 640.0 } }));
    }

    return dock_window(key,
                       "Add node",
                       { column(node_content(_view.front),
                                4,
                                attrs({ { "key", "node" } })) },
                       made);
}

/**
 * @brief Every setting the Options window's search finds, under its page's
 *        title; a word where it finds none.
 *
 * @param[in] _view  the window and the document in front.
 * @return the parts.
 */
DTemplates
found_settings(
    const DShellView& _view
)
{
    const DShellState& shell = _view.shell;
    DTemplates         shown;

    for (int i = 0; i < OPTIONS_COUNT; ++i)
    {
        std::vector<std::string> hits;

        for (const std::string& path : page_paths(i))
        {
            if (matches(path,
                        shell.options_search))
            {
                hits.push_back(path);
            }
        }

        // a page with settings the search finds
        if (!hits.empty())
        {
            shown.push_back(separator(OPTIONS_PAGES[i]));
            shown.push_back(form("options.found." +
                                     format_dec(static_cast<DU64>(i)),
                                 option_rows(_view,
                                             hits),
                                 170.0));
        }
    }

    // none found
    if (shown.empty())
    {
        shown.push_back(muted("No setting is called that."));
    }

    return shown;
}

/**
 * @brief One of the Options window's pages: its title, what it is, its
 *        settings, and the button its page has.
 *
 * @param[in] _view  the window and the document in front.
 * @param[in] _page  the page, not the files'.
 * @return the parts.
 */
DTemplates
options_page(
    const DShellView& _view,
    int               _page
)
{
    const DShellState& shell = _view.shell;
    DTemplates         shown;

    shown.push_back(label(OPTIONS_PAGES[_page],
                          attrs({ { "tone", "heading" } })));

    // what the page is: the sheet's, or the windows'
    if (_page >= OPTIONS_SHEET)
    {
        shown.push_back(muted("The sheet's own, saved with it: " +
                              _view.front.doc.title + ". Each change "
                              "is a step to undo."));
    }
    else if (_page == 1)
    {
        shown.push_back(muted("Windows dock as Visual Studio's do: drag "
                              "one by its tab onto another's, or to an "
                              "edge. Window lays the sheets out, and "
                              "resets the layout."));
    }

    shown.push_back(form("options.page." +
                             format_dec(static_cast<DU64>(_page)),
                         option_rows(_view,
                                     page_paths(_page)),
                         170.0));

    // the page's button
    if (_page == 0)
    {
        shown.push_back(hrow({ action_button(
            "Every window at actual size",
            "view.zoom_reset_all",
            attrs({ { "tooltip", "each window's zoom back to 100%" } }),
            !shell.zoom.empty()) }));
    }
    else if (_page == 1)
    {
        shown.push_back(hrow({ action_button(
            "Reset the layout",
            "window.reset_layout",
            attrs({ { "tooltip", "this workspace's windows where a new "
                                 "workspace has them" } })) }));
    }

    return shown;
}

/**
 * @brief The Options: every setting in one place, as Visual Studio's are.
 *
 * @param[in] _view  the window and the document in front.
 * @return the window.
 *
 * A search field and the pages down the left; the page, or every setting the
 * search finds, on the right. The window's own settings apply at once and are
 * kept for the next run; the sheet's are the sheet in front's, saved with it,
 * and each change is a step to undo.
 */
element_template
options_window(
    const DShellView& _view
)
{
    const DShellState& shell = _view.shell;
    const int          page  = std::clamp(shell.options_page,
                                          0,
                                          OPTIONS_COUNT - 1);
    const bool         found = !shell.options_search.empty();
    DTemplates         nav;
    DTemplates         shown;

    nav.push_back(text_field(shell.options_search,
                             "options.search",
                             attrs({ { "key", "options.search" },
                                     { "placeholder", "Search the settings" },
                                     { "width", 1.0 } })));

    for (int i = 0; i < OPTIONS_COUNT; ++i)
    {
        nav.push_back(selectable(
                          OPTIONS_PAGES[i],
                          ( (!found) &&
                            (i == page) ),
                          "options.page",
                          i,
                          attrs({ { "key", "options.page." +
                                           format_dec(
                                               static_cast<DU64>(i)) } })));
    }

    // the search's settings, the files, or the page
    if (found)
    {
        shown = found_settings(_view);
    }
    else if (page == OPTIONS_FILES)
    {
        shown = files_page(_view);
    }
    else
    {
        shown = options_page(_view,
                             page);
    }

    return dock_window(
        "options",
        "Options",
        { hrow({ panel("options.nav",
                       std::move(nav),
                       attrs({ { "width", 190.0 }, { "height", -34.0 } })),
                 panel("options.shown",
                       std::move(shown),
                       attrs({ { "width", 0.0 }, { "height", -34.0 } })) },
               0),
          hrow({ action_button("Close",
                               "options.close") }) },
        attrs({ { "dockable", false },
                { "close_action", "options.close" },
                { "width", 860.0 },
                { "height", 580.0 },
                { "zoom", static_cast<double>(zoom_of(shell,
                                                      "options")) },
                { "zoom_action", "view.zoom" } }));
}

/**
 * @brief The status bar, of the document in front: what it holds, its
 *        selection's modes, the last action's words and whether they are an
 *        error, and whether it is changed; a click opens the console.
 *
 * @param[in] _front  the document in front.
 * @return the bar.
 */
element_template
front_status(
    const DModel& _front
)
{
    const DUiState&   ui   = _front.ui;
    const std::string mode = (ui.extend_mode)
                             ? ( (ui.end_mode) ? "Extend Selection   End Mode"
                                               : "Extend Selection" )
                             : ( (ui.end_mode) ? "End Mode"
                                               : "" );

    return status_bar(attrs({ { "left", status_text(_front) },
                              { "mode", mode },
                              { "right", ui.status },
                              { "error", ui.status_error },
                              { "dirty", ui.dirty },
                              { "action", "tool.open" },
                              { "value", static_cast<long>(DTool::console) },
                              { "tooltip", "the console: every action so "
                                           "far" },
                              { "key", "status" } }));
}

}  // anonymous namespace

/*
build_ui
  The window: its menu bar; the dock space of the workspace in front, laid
out as a new workspace's the first time it is shown; a window for each of
its documents, and for each definition file they hold; its tool windows
that are open; the Options, when they are; and the one context menu.
*/
element_template
build_ui(
    const DShellView& _view
)
{
    const DShellState& shell = _view.shell;
    const DWorkspace&  here  = shell.workspaces[shell.current];
    std::string        layout;
    std::string        documents;
    std::string        pinned;

    for (const std::string& each : here.pinned)
    {
        pinned += each + "\n";
    }

    // every window of the workspace, in its place in a new workspace's
    // layout; the documents, in order, to be arranged
    for (const DModel* each : _view.here)
    {
        const std::string name = "###" + document_key(each->id);

        layout    += name + "\ttop\n";
        documents += name + "\n";

        for (std::size_t i = 0; i < each->doc.definitions.size(); ++i)
        {
            layout += "###" + definition_key(each->id,
                                             i) + "\ttop\n";
        }
    }

    for (int i = 0; i < TOOL_COUNT; ++i)
    {
        const DTool each = static_cast<DTool>(i);

        layout += "###" + tool_window_key(here.id,
                                          each) + "\t" +
                  slot_name(tool_slot(each)) + "\n";
    }

    DTemplates  whole = { menus(_view),
                          front_status(_view.front),
                          dock_space(attrs({ { "id", dock_text(here) },
                                             { "layout", layout },
                                             { "pinned", pinned },
                                             { "reset", here.reset },
                                             { "arrange", static_cast<long>(
                                                              here.arrange) },
                                             { "documents", documents },
                                             { "key", "dock" } })) };
    std::string with;

    for (const DModel* each : _view.here)
    {
        whole.push_back(document_window(_view,
                                        *each,
                                        with));
        with = document_key(each->id);

        for (std::size_t i = 0; i < each->doc.definitions.size(); ++i)
        {
            whole.push_back(definition_window(_view,
                                              *each,
                                              i));
        }
    }

    for (int i = 0; i < TOOL_COUNT; ++i)
    {
        if (here.tools[static_cast<std::size_t>(i)])
        {
            whole.push_back(tool_window(_view,
                                        static_cast<DTool>(i)));
        }
    }

    if (shell.options_open)
    {
        whole.push_back(options_window(_view));
    }

    if (shell.node_open)
    {
        whole.push_back(add_node_window(_view));
    }

    whole.push_back(context_menu(_view));

    return column(std::move(whole),
                  0,
                  attrs({ { "key", "shell" } }));
}
}  // namespace gui
}  // namespace bitwisedom
