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

// DToolInfo
//   struct: one tool window's row of the table.
struct DToolInfo
{
    const char* title;
    const char* key;
    DDockSlot   slot;
    bool        open;
};

// TOOLS
//   constant: the tool windows, as tool numbers them. The symbols tree is
// closed at first: the grid's symbol column is the tree, until the user
// asks for the two apart. Macros and Templates sit among the documents.
// The display rules are closed until the grid's menus ask for them; the
// console, until the status bar's message is clicked.
const DToolInfo TOOLS[TOOL_COUNT] = {
    { "Symbols",    "symbols",    DDockSlot::left,   false },
    { "Inspector",  "inspector",  DDockSlot::right,  true },
    { "Macros",     "macros",     DDockSlot::top,    true },
    { "Templates",  "templates",  DDockSlot::top,    true },
    { "Operations", "operations", DDockSlot::bottom, true },
    { "Issues",     "issues",     DDockSlot::bottom, true },
    { "Grid lines", "grid_lines", DDockSlot::bottom, true },
    { "Colours",    "colours",    DDockSlot::bottom, true },
    { "Columns",    "columns",    DDockSlot::bottom, true },
    { "Naming",     "naming",     DDockSlot::bottom, true },
    { "Sheet",      "sheet",      DDockSlot::bottom, true },
    { "Display",    "display",    DDockSlot::bottom, false },
    { "Console",    "console",    DDockSlot::bottom, false } };

/**
 * @brief A tool window's row of the tool windows' table.
 *
 * @param[in] _tool  the tool window; one outside the table is taken as its
 *                   nearest end.
 * @return the row.
 */
const DToolInfo&
info(
    DTool _tool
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
    DTool _tool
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
    DTool _tool
)
{
    return info(_tool).key;
}

/*
tool_slot
  From the tool windows' table.
*/
DDockSlot
tool_slot(
    DTool _tool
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
    DTool _tool
)
{
    return info(_tool).open;
}

/*
tool_for_page
  The bottom panel's pages in their old order; a page outside them is clamped to
its nearest end.
*/
DTool
tool_for_page(
    int _page
)
{
    // PAGES
    //   constant: the bottom panel's pages, in their old order.
    static const DTool PAGES[] = {
        DTool::operations, DTool::macros, DTool::templates, DTool::issues,
        DTool::grid_lines, DTool::colours, DTool::columns, DTool::naming,
        DTool::sheet_page };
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
    int   _workspace,
    DTool _tool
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
    const DShellState& _shell,
    const std::string& _key
)
{
    const auto found = _shell.zoom.find(_key);

    return (found == _shell.zoom.end()) ? 1.0f : found->second;
}

}  // namespace gui
}  // namespace bitwisedom
