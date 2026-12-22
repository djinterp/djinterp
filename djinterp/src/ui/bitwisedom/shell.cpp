/*******************************************************************************
* djinterp [tools]                                                     shell.cpp
*
* The tool windows' table, and the keys windows are known by.
*   Every tool window has a title, a key that names its window within a
* workspace - so two workspaces each have an inspector of their own, laid
* out as each was left - a place it is first docked, and whether a
* workspace never laid out before opens it.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/shell.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.18
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/shell.hpp"  // corresponding header

// std
#include <algorithm>  // std::clamp
// imgui
#include <imgui.h>  // ImHashStr's seedless cousin, ImGui::GetID's rules
#include <imgui_internal.h>  // ImHashStr


namespace bitwisedom
{
namespace gui
{

namespace
{

// tool_info
//   struct: one tool window's row of the table.
struct tool_info
{
    const char* title;
    const char* key;
    dock_slot   slot;
    bool        open;
};

// TOOLS
//   constant: the tool windows, as tool numbers them. The symbols tree is
// closed at first: the grid's symbol column is the tree, until the user
// asks for the two apart. Macros and Templates sit among the documents.
// The display rules are closed until the grid's menus ask for them; the
// console, until the status bar's message is clicked.
const tool_info TOOLS[TOOL_COUNT] = {
    { "Symbols",    "symbols",    dock_slot::left,   false },
    { "Inspector",  "inspector",  dock_slot::right,  true },
    { "Macros",     "macros",     dock_slot::top,    true },
    { "Templates",  "templates",  dock_slot::top,    true },
    { "Operations", "operations", dock_slot::bottom, true },
    { "Issues",     "issues",     dock_slot::bottom, true },
    { "Grid lines", "grid_lines", dock_slot::bottom, true },
    { "Colours",    "colours",    dock_slot::bottom, true },
    { "Columns",    "columns",    dock_slot::bottom, true },
    { "Naming",     "naming",     dock_slot::bottom, true },
    { "Sheet",      "sheet",      dock_slot::bottom, true },
    { "Display",    "display",    dock_slot::bottom, false },
    { "Console",    "console",    dock_slot::bottom, false } };

/**
 * @brief A tool window's row of the tool windows' table.
 *
 * @param[in] _tool  the tool window; one outside the table is taken as its
 *                   nearest end.
 * @return the row.
 */
const tool_info&
info(
    tool _tool
)
{
    const int index = std::clamp(static_cast<int>(_tool),
                                 0,
                                 TOOL_COUNT - 1);

    return TOOLS[index];
}

}  // anonymous namespace

/*
tool_title
  From the tool windows' table.
*/
const char*
tool_title(
    tool _tool
)
{
    return info(_tool).title;
}

/*
tool_key
  From the tool windows' table.
*/
const char*
tool_key(
    tool _tool
)
{
    return info(_tool).key;
}

/*
tool_slot
  From the tool windows' table.
*/
dock_slot
tool_slot(
    tool _tool
)
{
    return info(_tool).slot;
}

/*
tool_open
  From the tool windows' table.
*/
bool
tool_open(
    tool _tool
)
{
    return info(_tool).open;
}

/*
tool_for_page
  The bottom panel's pages in their old order; a page outside them is clamped to
its nearest end.
*/
tool
tool_for_page(
    int _page
)
{
    // PAGES
    //   constant: the bottom panel's pages, in their old order.
    static const tool PAGES[] = {
        tool::operations, tool::macros, tool::templates, tool::issues,
        tool::grid_lines, tool::colours, tool::columns, tool::naming,
        tool::sheet_page };
    const int count = static_cast<int>(sizeof(PAGES) / sizeof(PAGES[0]));

    return PAGES[std::clamp(_page,
                            0,
                            count - 1)];
}

/*
document_key
  "doc" and the document's id.
*/
std::string
document_key(
    int _document
)
{
    return "doc" + std::to_string(_document);
}

/*
tool_window_key
  "w", the workspace's number, a dot and the tool window's key.
*/
std::string
tool_window_key(
    int  _workspace,
    tool _tool
)
{
    return "w" + std::to_string(_workspace) + "." + tool_key(_tool);
}

/*
dock_id
  ImGui's hash of a name the workspace's number makes, so the id is the same in
every run and the layout ImGui saved finds its dock space again.
*/
unsigned int
dock_id(
    int _workspace
)
{
    const std::string name = "bitwisedom.dock.w" + std::to_string(_workspace);

    return static_cast<unsigned int>(ImHashStr(name.c_str()));
}

/*
zoom_of
  A window the shell holds no zoom for is at 1.
*/
float
zoom_of(
    const shell_state& _shell,
    const std::string& _key
)
{
    const auto found = _shell.zoom.find(_key);

    return (found == _shell.zoom.end()) ? 1.0f : found->second;
}

}  // namespace gui
}  // namespace bitwisedom
