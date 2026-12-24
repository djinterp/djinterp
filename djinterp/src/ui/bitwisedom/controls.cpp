/*******************************************************************************
* djinterp [tools]                                                  controls.cpp
*
* The controls the interface has no uxoxo element for: the "+" that adds,
* with a faded "Add new..." beside it; the add control - "+ Add" and the
* menu of what to add, or a split button whose face adds the kind it shows
* - with the colour new rows take on its menu; the "Add child..." field at
* the end of a group's or a range's rows in the tree; the rest of the menu
* bar, which puts the Help menu at the bar's right end; and the docking -
* the dock space a workspace's windows dock in, and the windows themselves.
*   The field's text is its own while it is typed - kept here, by the
* field's ImGui ID, between frames, as uxoxo keeps an edit's draft - and
* is posted only by Enter, so a click elsewhere never adds a row half
* named. The window answers by asking, for one frame, that the field take
* the keyboard again: empty, for the next name, or with the name it
* refused, to be put right.
*   The menu bar's rest measures the menus it puts at the right end as
* ImGui lays a menu out in a bar - its title, and half a spacing either
* side widened to a spacing - so the last one's title ends as far from the
* bar's right edge as the first menu's begins from its left. What comes
* before them is cut short of them: a long status line ends in an ellipsis
* rather than running under Help.
*   THE DOCK SPACE is ImGui's, one per workspace. The first time a
* workspace is shown, and whenever its layout is reset, it is laid out as a
* new workspace is: the inspector down the right, the tool windows below
* the documents, the symbols tree on the left, and the documents - the
* macros and the templates among them - in the middle, the dock space's
* central node. Every window of the workspace is docked in its place, open
* or not, so one opened later opens there; a place with no open window
* takes no room. An arrangement lays the documents out afresh in that
* middle: as tabs of one window, in columns, in rows, or in a grid.
*   A DOCK WINDOW is an ImGui window that docks: dragged by its tab to
* another window's, or to an edge of one, as Visual Studio's are, or out on
* its own. Its x posts its close action. A window shown for the first time
* docks beside the window it is told to, or in the middle; it never takes
* the keyboard by appearing, only when it is asked to come to the front or
* the user clicks in it - and then it says so, once. What its content
* posts it passes on, with its document's id, so the event acts on the
* document whose window it came from. Each draws its content at its own
* zoom: its text larger or smaller, and its spacings with it, as a
* browser's page zooms; Ctrl and the wheel over it ask for another.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/controls.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.18
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/elements.hpp"  // corresponding header

// std
#include <algorithm>      // std::max, std::min
#include <cstring>        // std::strstr
#include <cfloat>         // FLT_MAX
#include <cmath>          // std::ceil, std::sqrt
#include <cstddef>        // std::size_t
#include <cstdlib>        // std::strtoul
#include <string>         // std::string
#include <unordered_map>  // std::unordered_map
#include <utility>        // std::move
#include <vector>         // std::vector
// imgui
#include <imgui.h>                  // ImGui
#include <imgui_internal.h>         // DockBuilder, ImGuiDockNode
#include <misc/cpp/imgui_stdlib.h>  // InputTextWithHint over std::string
// bitwisedom
#include "../../../inc/ui/bitwisedom/settings.hpp"  // ADD_KINDS, add_kind_name
#include "../../../inc/ui/bitwisedom/theme.hpp"     // ui_scale


namespace bitwisedom
{
namespace gui
{

namespace
{

using uxoxo::option_set;
using uxoxo::platform::imgui_blueprint;
using uxoxo::platform::imgui_frame;

/**
 * @brief What is typed in each "Add child..." field, by the field's ImGui ID,
 *        while there is any.
 *
 * @return the drafts, a function-local static.
 */
std::unordered_map<ImGuiID, std::string>&
drafts()
{
    static std::unordered_map<ImGuiID, std::string> held;

    return held;
}

/**
 * @brief Whether a text is nothing but spaces.
 *
 * @param[in] _text  the text.
 * @return `true` if it holds nothing but spaces, tabs and line breaks, or
 *         nothing.
 */
bool
blank(
    const std::string& _text
)
{
    return (_text.find_first_not_of(" \t\r\n") == std::string::npos);
}

// DSpotted
//   struct: where a control was last drawn: the middle of it, in which ImGui
// and which of its frames.
struct DSpotted
{
    const ImGuiContext* context = nullptr;
    int                 frame   = -1;
    ImVec2              middle;
};

/**
 * @brief Each control's last spot, by its key and part.
 *
 * @return the spots, a function-local static.
 */
std::unordered_map<std::string, DSpotted>&
spots()
{
    static std::unordered_map<std::string, DSpotted> held;

    return held;
}

/**
 * @brief Keeps the last item drawn as where the control with a key was, in this
 *        context and frame.
 *
 * @param[in] _key  the control's key, and its part.
 */
void
spot(
    const std::string& _key
)
{
    const ImVec2 low  = ImGui::GetItemRectMin();
    const ImVec2 high = ImGui::GetItemRectMax();

    spots()[_key] = DSpotted{ ImGui::GetCurrentContext(),
                              ImGui::GetFrameCount(),
                              ImVec2((low.x + high.x) * 0.5f,
                                     (low.y + high.y) * 0.5f) };

    return;
}

/**
 * @brief The element's "tooltip", under a mouse that has rested on the last
 *        item.
 *
 * @param[in] _attrs  the element's attributes.
 */
void
tip(
    const option_set& _attrs
)
{
    const std::string text = _attrs.as_string("tooltip",
                                              "");

    if ( (!text.empty()) &&
         (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) )
    {
        ImGui::SetTooltip("%s",
                          text.c_str());
    }

    return;
}

/**
 * @brief Draws some of an element's children, each under its key, or its index,
 *        as uxoxo's containers draw theirs.
 *
 * @param[in]     _children  the children.
 * @param[in]     _from      the first to draw.
 * @param[in]     _to        one past the last.
 * @param[in,out] _frame     the frame they draw in.
 */
void
draw_children(
    const DBlueprintList& _children,
    std::size_t           _from,
    std::size_t           _to,
    imgui_frame&          _frame
)
{
    for (std::size_t i = _from; i < _to; ++i)
    {
        const imgui_blueprint& child = _children[i];

        // an empty draw is a child that renders nothing
        if (!child.draw)
        {
            continue;
        }

        if (!child.key.empty())
        {
            ImGui::PushID(child.key.c_str());
        }
        else
        {
            ImGui::PushID(static_cast<int>(i));
        }

        child.draw(_frame);
        ImGui::PopID();
    }

    return;
}

/**
 * @brief A text's lines.
 *
 * @param[in] _text  the text.
 * @return each line, without its break.
 */
std::vector<std::string>
lines(
    const std::string& _text
)
{
    std::vector<std::string> out;
    std::size_t              at = 0;

    while (at < _text.size())
    {
        std::size_t end = _text.find('\n',
                                     at);

        if (end == std::string::npos)
        {
            end = _text.size();
        }

        if (end > at)
        {
            out.push_back(_text.substr(at,
                                       end - at));
        }

        at = end + 1;
    }

    return out;
}

/**
 * @brief The central node of a dock space's tree: where its documents go.
 *
 * @param[in,out] _node  the tree's root, or a node within it; `nullptr` for
 *                       none.
 * @return the central node, or `nullptr` where the tree has none.
 *
 * Found by walking the tree, not from the root's record of it, which a merge
 * earlier in the frame can leave behind.
 */
ImGuiDockNode*
central(
    ImGuiDockNode* _node
)
{
    if (_node == nullptr)
    {
        return nullptr;
    }

    if (_node->IsCentralNode())
    {
        return _node;
    }

    for (ImGuiDockNode* child : _node->ChildNodes)
    {
        if (ImGuiDockNode* const found = central(child))
        {
            return found;
        }
    }

    return nullptr;
}

/**
 * @brief How many of a tree's leaves hold windows.
 *
 * @param[in,out] _node  the tree's root; `nullptr` for none.
 * @param[out]    _last  the last such leaf found; left as it was where there is
 *                       none.
 * @return the count.
 */
int
leaves_with_windows(
    ImGuiDockNode*  _node,
    ImGuiDockNode*& _last
)
{
    if (_node == nullptr)
    {
        return 0;
    }

    if (_node->IsLeafNode())
    {
        if (_node->Windows.Size > 0)
        {
            _last = _node;

            return 1;
        }

        return 0;
    }

    return ( leaves_with_windows(_node->ChildNodes[0],
                                 _last) +
             leaves_with_windows(_node->ChildNodes[1],
                                 _last) );
}

/**
 * @brief Makes a root's record of its middle, and of its one node with windows,
 *        true again after a merge.
 *
 * @param[in,out] _root  the dock space's root node.
 *
 * ImGui makes it so once a frame; a split later in the same frame reads it, and
 * would follow a node the merge freed.
 */
void
refresh_root(
    ImGuiDockNode* _root
)
{
    ImGuiDockNode* last  = nullptr;
    const int      count = leaves_with_windows(_root,
                                               last);

    _root->CentralNode          = central(_root);
    _root->CountNodeWithWindows = count;
    _root->OnlyNodeWithWindows  = (count == 1) ? last : nullptr;

    return;
}

/**
 * @brief Docks every window docked by reference to one node - not in it this
 *        frame, or never shown at all - by reference to another instead.
 *
 * @param[in] _from  the node they point at.
 * @param[in] _to    the node they are to point at.
 *
 * A node split has no windows of its own, and a window that points at one would
 * float.
 */
void
repoint(
    ImGuiID _from,
    ImGuiID _to
)
{
    ImGuiContext& context = *GImGui;

    for (ImGuiWindow* each : context.Windows)
    {
        if ( (each->DockNode == nullptr) &&
             (each->DockId == _from) )
        {
            each->DockId = _to;
        }
    }

    for (ImGuiWindowSettings* each = context.SettingsWindows.begin();
         each != nullptr;
         each = context.SettingsWindows.next_chunk(each))
    {
        if (each->DockId == _from)
        {
            each->DockId = _to;
        }
    }

    return;
}

/**
 * @brief Lays a dock space out as a new workspace's.
 *
 * @param[in] _space   the dock space's id.
 * @param[in] _size    its size.
 * @param[in] _layout  a line for each window: its name and its place - "left",
 *                     "right", "top" or "bottom"; "top" is the middle.
 *
 * The inspector goes down the right the whole height, the tool windows below
 * the rest, the symbols tree on the left above them, and the documents in the
 * middle, the central node. Every window named is docked in its place, open or
 * not, so one opened later opens there.
 */
void
lay_out(
    ImGuiID            _space,
    const ImVec2&      _size,
    const std::string& _layout
)
{
    ImGui::DockBuilderRemoveNode(_space);
    ImGui::DockBuilderAddNode(_space,
                              ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(_space,
                                  ImVec2(std::max(_size.x,
                                                  64.0f),
                                         std::max(_size.y,
                                                  64.0f)));

    ImGuiID       middle = _space;
    const ImGuiID right  = ImGui::DockBuilderSplitNode(middle,
                                                       ImGuiDir_Right,
                                                       0.24f,
                                                       nullptr,
                                                       &middle);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(middle,
                                                       ImGuiDir_Down,
                                                       0.34f,
                                                       nullptr,
                                                       &middle);
    const ImGuiID left   = ImGui::DockBuilderSplitNode(middle,
                                                       ImGuiDir_Left,
                                                       0.22f,
                                                       nullptr,
                                                       &middle);

    for (const std::string& line : lines(_layout))
    {
        const std::size_t tab   = line.find('\t');
        const std::string name  = line.substr(0,
                                              tab);
        const std::string place = (tab == std::string::npos)
                                      ? std::string("top")
                                      : line.substr(tab + 1);
        const ImGuiID     node  = (place == "left")   ? left
                                : (place == "right")  ? right
                                : (place == "bottom") ? bottom
                                                      : middle;

        ImGui::DockBuilderDockWindow(name.c_str(),
                                     node);
    }

    ImGui::DockBuilderFinish(_space);

    return;
}

/**
 * @brief Docks each window in the middle of a dock space: out of its node
 *        first - which may merge nodes, the middle among them - then into the
 *        middle, found afresh.
 *
 * @param[in] _root     the dock space's root node.
 * @param[in] _windows  the windows.
 */
void
to_middle(
    ImGuiDockNode*                   _root,
    const std::vector<ImGuiWindow*>& _windows
)
{
    ImGuiContext& context = *GImGui;

    for (ImGuiWindow* each : _windows)
    {
        ImGuiDockNode* middle = central(_root);

        // no middle, or the window already there
        if ( (middle == nullptr) ||
             (each->DockNode == middle) )
        {
            continue;
        }

        ImGui::DockContextProcessUndockWindow(&context,
                                              each,
                                              true);
        refresh_root(_root);
        middle = _root->CentralNode;

        if (middle != nullptr)
        {
            ImGui::SetWindowDock(each,
                                 middle->ID,
                                 ImGuiCond_Always);
        }
    }

    return;
}

/**
 * @brief Splits a dock node into a grid of cells: rows split off downward,
 *        each split into its cells rightward, every row as even as the
 *        count allows and the last the shortest.
 *
 * @param[in] _node     the node.
 * @param[in] _count    the cells.
 * @param[in] _columns  the cells across a full row.
 * @return the cells, row by row; the first, top left, is what is left of the
 *         node.
 */
std::vector<ImGuiID>
split_cells(
    ImGuiID _node,
    int     _count,
    int     _columns
)
{
    const int            rows = (_count + _columns - 1) / _columns;
    std::vector<ImGuiID> cells;
    ImGuiID              rest = _node;

    for (int r = 0; r < rows; ++r)
    {
        ImGuiID line = rest;

        // a row split off the rest, but for the last
        if (r < rows - 1)
        {
            ImGuiID below = 0;

            ImGui::DockBuilderSplitNode(rest,
                                        ImGuiDir_Down,
                                        static_cast<float>(rows - r - 1) /
                                            static_cast<float>(rows - r),
                                        &below,
                                        &line);
            rest = below;
        }

        const int across = std::min(_columns,
                                    _count - r * _columns);
        ImGuiID   left   = line;

        for (int c = 0; c < across; ++c)
        {
            ImGuiID cell = left;

            // a cell split off the row, but for the last
            if (c < across - 1)
            {
                ImGuiID right = 0;

                ImGui::DockBuilderSplitNode(left,
                                            ImGuiDir_Right,
                                            static_cast<float>(across - c - 1) /
                                                static_cast<float>(across - c),
                                            &right,
                                            &cell);
                left = right;
            }

            cells.push_back(cell);
        }
    }

    return cells;
}

/**
 * @brief Lays the documents out afresh in the dock space's middle.
 *
 * @param[in] _space      the dock space's id.
 * @param[in] _documents  the documents' window keys, a line each.
 * @param[in] _way        how: 0 as tabs, all in the middle; 1 in columns; 2 in
 *                        rows; 3 in a grid.
 * @return `true` if it has laid them out; `false` while a document has not yet
 *         been shown once, for it to wait until each has.
 *
 * Each document is taken from wherever it is docked and pointed at the middle;
 * then, for columns, rows or a grid, the middle is split into a cell for each,
 * the grid's rows as even as their number allows and its last row the shortest.
 * The windows that shared the middle with them, the macros and the templates,
 * stay in its first cell.
 */
bool
arrange(
    ImGuiID            _space,
    const std::string& _documents,
    int                _way
)
{
    ImGuiDockNode*            root = ImGui::DockBuilderGetNode(_space);
    std::vector<ImGuiWindow*> windows;

    if (root == nullptr)
    {
        return false;
    }

    for (const std::string& name : lines(_documents))
    {
        ImGuiWindow* const found = ImGui::FindWindowByName(name.c_str());

        // a document not shown yet: the arrangement waits for it
        if (found == nullptr)
        {
            return false;
        }

        windows.push_back(found);
    }

    if (windows.empty())
    {
        return true;
    }

    to_middle(root,
              windows);

    ImGuiDockNode* middle = central(root);

    if ( (_way <= 0)           ||
         (windows.size() < 2)  ||
         (middle == nullptr) )
    {
        ImGui::DockBuilderFinish(_space);

        return true;
    }

    // the cells: the first, top left, keeps what the middle held
    const int                  count   = static_cast<int>(windows.size());
    const int                  columns =
        (_way == 1) ? count
      : (_way == 2) ? 1
                    : static_cast<int>(std::ceil(std::sqrt(
                          static_cast<double>(count))));
    const ImGuiID              was     = middle->ID;
    const std::vector<ImGuiID> cells   = split_cells(was,
                                                     count,
                                                     columns);

    // what pointed at the middle points at its first cell; each document
    // goes to its own
    repoint(was,
            cells.front());

    for (std::size_t i = 0; i < windows.size(); ++i)
    {
        ImGui::SetWindowDock(windows[i],
                             cells[i],
                             ImGuiCond_Always);
    }

    ImGui::DockBuilderFinish(_space);

    return true;
}

/**
 * @brief Chooses a docked window's tab in its dock, from the next frame.
 *
 * @param[in,out] _window  the window; `nullptr`, or one not docked with a tab
 *                         bar, chooses nothing.
 */
void
choose_tab(
    ImGuiWindow* _window
)
{
    if ( (_window == nullptr)            ||
         (_window->DockNode == nullptr)  ||
         (_window->DockNode->TabBar == nullptr) )
    {
        return;
    }

    ImGuiTabBar* const  bar = _window->DockNode->TabBar;
    ImGuiTabItem* const tab = ImGui::TabBarFindTabByID(bar,
                                                       _window->TabId);

    if (tab != nullptr)
    {
        ImGui::TabBarQueueFocus(bar,
                                tab);
    }

    return;
}

/**
 * @brief A dock space's id, as an attribute carries it: decimal text.
 *
 * @param[in] _attrs  the attributes.
 * @param[in] _key    the attribute's name.
 * @return the id; 0 for none.
 */
ImGuiID
dock_of(
    const option_set& _attrs,
    const char*       _key
)
{
    const std::string text = _attrs.as_string(_key,
                                              "0");

    return static_cast<ImGuiID>(std::strtoul(text.c_str(),
                                             nullptr,
                                             10));
}

// DSpaceTimes
//   struct: when a dock space began to be shown without a break, when it
// was last shown, and when it was last laid out afresh.
struct DSpaceTimes
{
    int since = -1;
    int last  = -1;
    int laid  = -1;
};

/**
 * @brief Each dock space's times, by its id, in the ImGui drawing it.
 *
 * @return the times, kept for each ImGui context.
 */
std::unordered_map<ImGuiID, DSpaceTimes>&
spaces()
{
    static std::unordered_map<const ImGuiContext*,
                              std::unordered_map<ImGuiID, DSpaceTimes>> held;

    return held[ImGui::GetCurrentContext()];
}

// SETTLING
//   constant: how many frames a dock space is shown, after it appears or
// is laid out afresh, before its nodes' sizes are its windows' - the first
// frames size its nodes before the windows docked in them are drawn.
const int SETTLING = 2;

/**
 * @brief Whether a dock space's nodes have their sizes.
 *
 * @param[in] _space  the dock space's id.
 * @return `true` once it has been shown for SETTLING frames since it appeared
 *         and since it was laid out.
 */
bool
settled(
    ImGuiID _space
)
{
    const DSpaceTimes& times = spaces()[_space];
    const int          now   = ImGui::GetFrameCount();

    return ( (times.since >= 0)               &&
             (now - times.since >= SETTLING)  &&
             (now - times.laid >= SETTLING) );
}

// DSighting
//   struct: when a dock window last drew its content, and in which ImGui:
// a window of one context is no window of another's.
struct DSighting
{
    const ImGuiContext* context = nullptr;
    int                 frame   = -1;
};

/**
 * @brief Each dock window's last sighting, by its key.
 *
 * @return the sightings, a function-local static.
 */
std::unordered_map<std::string, DSighting>&
seen()
{
    static std::unordered_map<std::string, DSighting> held;

    return held;
}

/**
 * @brief The key of the dock window that last took the keyboard.
 *
 * @return the key, kept for each ImGui context.
 */
std::string&
in_front()
{
    static std::unordered_map<const ImGuiContext*, std::string> held;

    return held[ImGui::GetCurrentContext()];
}

// DZoomed
//   struct: the font size and spacings a window's content is drawn at, its
// zoom applied, pushed while it draws and popped after.
struct DZoomed
{
    bool pushed = false;

    /**
     * @brief Pushes a window's font size and spacings at its zoom, for its
     *        content.
     *
     * @param[in] _zoom  the zoom; at 1, nothing is pushed.
     */
    explicit
    DZoomed(
        float _zoom
    )
    {
        if (std::fabs(_zoom - 1.0f) < 0.001f)
        {
            return;
        }

        const ImGuiStyle& style = ImGui::GetStyle();

        ImGui::PushFont(nullptr,
                        font_base() * _zoom);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                            ImVec2(style.FramePadding.x * _zoom,
                                   style.FramePadding.y * _zoom));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                            ImVec2(style.ItemSpacing.x * _zoom,
                                   style.ItemSpacing.y * _zoom));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing,
                            ImVec2(style.ItemInnerSpacing.x * _zoom,
                                   style.ItemInnerSpacing.y * _zoom));
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,
                            ImVec2(style.CellPadding.x * _zoom,
                                   style.CellPadding.y * _zoom));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                            ImVec2(style.WindowPadding.x * _zoom,
                                   style.WindowPadding.y * _zoom));
        ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing,
                            style.IndentSpacing * _zoom);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,
                            style.FrameRounding * _zoom);
        pushed = true;
    }

    /**
     * @brief Pops what was pushed, if anything was.
     */
    ~DZoomed()
    {
        if (pushed)
        {
            ImGui::PopStyleVar(7);
            ImGui::PopFont();
        }
    }

    DZoomed(
        const DZoomed&
    ) = delete;

    DZoomed& operator=(
        const DZoomed&
    ) = delete;
};

/**
 * @brief The add control's faces. Split: "+" and the kind it adds, which adds
 *        it, and flush beside it an arrow; as a menu: "+ Add".
 *
 * @param[in]     _attrs  the control's attributes, for its tooltip.
 * @param[in,out] _frame  the frame, posted to.
 * @param[in]     _split  whether the control is split.
 * @param[in]     _kind   the kind the split face adds.
 * @param[in]     _key    the control's key, each face kept under it.
 * @return `true` if the face that opens the menu was pressed.
 */
bool
add_faces(
    const option_set&  _attrs,
    imgui_frame&       _frame,
    bool               _split,
    int                _kind,
    const std::string& _key
)
{
    bool open = false;

    // as a menu: one face
    if (!_split)
    {
        open = ImGui::SmallButton("+ Add");
        spot(_key);
        tip(_attrs);

        return open;
    }

    const std::string face = std::string("+ ") + add_kind_name(_kind);

    if (ImGui::SmallButton(face.c_str()))
    {
        option_set payload;

        payload.set("value",
                    static_cast<long>(add_kind_of(_kind)));
        _frame.post("edit.add",
                    std::move(payload));
    }

    spot(_key);
    tip(_attrs);
    ImGui::SameLine(0.0f,
                    1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(ImGui::GetStyle().FramePadding.x,
                               0.0f));
    open = ImGui::ArrowButtonEx("##add.more",
                                ImGuiDir_Down,
                                ImVec2(ImGui::GetFontSize(),
                                       ImGui::GetFontSize()));
    ImGui::PopStyleVar();
    spot(_key + ".more");

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
    {
        ImGui::SetTooltip("add something else");
    }

    return open;
}

/**
 * @brief The add menu's kinds, a group last: one chosen is added, and - from a
 *        split control - is the kind its face adds from then on.
 *
 * @param[in,out] _frame  the frame, posted to.
 * @param[in]     _split  whether the control is split.
 * @param[in]     _kind   the kind the split face adds.
 * @param[in]     _key    the control's key, each kind kept under it.
 */
void
add_kinds(
    imgui_frame&       _frame,
    bool               _split,
    int                _kind,
    const std::string& _key
)
{
    for (int i = 0; i < ADD_KINDS; ++i)
    {
        const int made = add_kind_of(i);

        // the group, apart
        if (made < 0)
        {
            ImGui::Separator();
        }

        const bool chosen = ImGui::MenuItem(add_kind_name(i),
                                            nullptr,
                                            ( (_split) &&
                                              (i == _kind) ));

        spot(_key + ".kind." + std::to_string(i));

        if (chosen)
        {
            option_set payload;

            payload.set("value",
                        static_cast<long>(made));
            _frame.post("edit.add",
                        std::move(payload));

            // the split button adds this kind from now on
            if ( (_split) &&
                 (i != _kind) )
            {
                option_set choice;

                choice.set("target",
                           std::string("environment.add_kind"));
                choice.set("value",
                           static_cast<long>(i));
                _frame.post("set",
                            std::move(choice));
            }
        }
    }

    return;
}

/**
 * @brief The add menu's colours for new rows: none, the palette's, or the
 *        one colour a swatch there chooses, which choosing also makes the
 *        way new rows take theirs.
 *
 * @param[in]     _attrs   the control's attributes: the one colour, "rgba".
 * @param[in,out] _frame   the frame, posted to.
 * @param[in]     _colour  the way new rows take theirs now, 0 to 2.
 * @param[in]     _key     the control's key, each part kept under it.
 */
void
add_colours(
    const option_set&  _attrs,
    imgui_frame&       _frame,
    long               _colour,
    const std::string& _key
)
{
    // WAYS
    //   constant: the colours new rows may take, as DNewColour numbers
    // them.
    static const char* const WAYS[] = {
        "None: their bits drawn plain",
        "Each its own, from the palette",
        "The colour the Options choose" };

    for (long i = 0; i < 3; ++i)
    {
        const bool chosen = ImGui::MenuItem(WAYS[i],
                                            nullptr,
                                            _colour == i);

        spot(_key + ".colour." + std::to_string(i));

        if ( (chosen) &&
             (_colour != i) )
        {
            option_set choice;

            choice.set("target",
                       std::string("environment.new_colour"));
            choice.set("value",
                       i);
            _frame.post("set",
                        std::move(choice));
        }
    }

    // the one colour: chosen here, it is what every new row takes
    const DRgba packed   = static_cast<DRgba>(_attrs.as_long("rgba",
                                                             0x4C8DFFFFL));
    float       shade[4] = { channel(packed,
                                     0),
                             channel(packed,
                                     1),
                             channel(packed,
                                     2),
                             channel(packed,
                                     3) };

    ImGui::Separator();

    const bool picked = ImGui::ColorEdit4("the colour##add.rgba",
                                          shade,
                                          ImGuiColorEditFlags_NoInputs |
                                          ImGuiColorEditFlags_AlphaBar);

    spot(_key + ".rgba");

    if (!picked)
    {
        return;
    }

    option_set choice;

    choice.set("target",
               std::string("environment.new_rgba"));
    choice.set("r",
               static_cast<double>(shade[0]));
    choice.set("g",
               static_cast<double>(shade[1]));
    choice.set("b",
               static_cast<double>(shade[2]));
    choice.set("a",
               static_cast<double>(shade[3]));
    _frame.post("set",
                std::move(choice));

    // the one colour, now the way new rows take theirs
    if (_colour != 2)
    {
        option_set way;

        way.set("target",
                std::string("environment.new_colour"));
        way.set("value",
                2L);
        _frame.post("set",
                    std::move(way));
    }

    return;
}

/**
 * @brief The + before a group's or range's add field: it opens the Add node
 *        window for it, posting "node_action" with its id.
 *
 * @param[in]     _attrs   the field's attributes: "node_action".
 * @param[in,out] _frame   the frame, posted to.
 * @param[in]     _parent  the group's or range's id.
 * @param[in]     _where   where the field is, which its spot is kept under.
 * @param[in]     _tall    the button's side.
 */
void
add_node_button(
    const option_set&  _attrs,
    imgui_frame&       _frame,
    long               _parent,
    const std::string& _where,
    float              _tall
)
{
    if (ImGui::Button("+##add_node",
                      ImVec2(_tall,
                             _tall)))
    {
        option_set payload;

        payload.set("value",
                    _parent);
        _frame.post(_attrs.as_string("node_action",
                                     "node.open"),
                    std::move(payload));
    }

    // its tooltip, while it is not held
    if ( (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) &&
         (!ImGui::IsItemActive()) )
    {
        ImGui::SetTooltip("Add node...: any kind of row, made in full");
    }

    spot("add_child." + _where + ".plus");

    return;
}

/**
 * @brief Before an add field is drawn: the keyboard, and the text to start
 *        from, when the window gives them; and the field in line with the
 *        rows above it - where their swatches and names begin - in the tree,
 *        the grid placing the field itself.
 *
 * @param[in]     _attrs  the field's attributes: "focus", "text" and
 *                        "indent".
 * @param[in]     _plus   whether a + is drawn before the field.
 * @param[in]     _field  whether the field is drawn.
 * @param[in,out] _text   what is typed, replaced by the text to start from.
 */
void
child_start(
    const option_set& _attrs,
    bool              _plus,
    bool              _field,
    std::string&      _text
)
{
    // the window gives the field the keyboard, and the text to start from
    if ( (_field) &&
         (_attrs.as_bool("focus",
                         false)) )
    {
        _text = _attrs.as_string("text",
                                 "");
        ImGui::SetKeyboardFocusHere(_plus ? 1 : 0);
    }

    // in line with the rows above it
    if (_attrs.as_bool("indent",
                       true))
    {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                             ImGui::GetTreeNodeToLabelSpacing());
    }

    return;
}

/**
 * @brief An add field's input: as wide as what it holds - the hint, or the
 *        text and a letter more - unless it fills the room. Escape clears it.
 *
 * @param[in]     _attrs  the field's attributes: "fill".
 * @param[in,out] _text   what is typed.
 * @param[in]     _room   the room it has.
 * @return `true` if Enter was pressed in it.
 */
bool
child_input(
    const option_set& _attrs,
    std::string&      _text,
    float             _room
)
{
    const float fitted = std::max(ImGui::CalcTextSize(ADD_CHILD_HINT).x,
                                  ImGui::CalcTextSize(_text.c_str()).x +
                                      ImGui::CalcTextSize("M").x) +
                         ImGui::GetStyle().FramePadding.x * 2.0f;

    ImGui::SetNextItemWidth(std::max(1.0f,
                                     _attrs.as_bool("fill",
                                                    true)
                                         ? _room
                                         : std::min(_room,
                                                    fitted)));

    return ImGui::InputTextWithHint("##add_child",
                                    ADD_CHILD_HINT,
                                    &_text,
                                    ImGuiInputTextFlags_EnterReturnsTrue |
                                        ImGuiInputTextFlags_EscapeClearsAll);
}

/**
 * @brief Keeps where an add field is, and where it ends: for a test.
 *
 * @param[in] _where  where the field is, which the spots are kept under.
 */
void
spot_field(
    const std::string& _where
)
{
    spot("add_child." + _where + ".field");
    spots()["add_child." + _where + ".end"] =
        DSpotted{ ImGui::GetCurrentContext(),
                  ImGui::GetFrameCount(),
                  ImVec2(ImGui::GetItemRectMax().x,
                         (ImGui::GetItemRectMin().y +
                          ImGui::GetItemRectMax().y) * 0.5f) };

    return;
}

/**
 * @brief Keeps what is typed in a field until the next frame; forgets it once
 *        the field is empty.
 *
 * @param[in] _id    the field's id.
 * @param[in] _text  what is typed.
 */
void
keep_draft(
    ImGuiID            _id,
    const std::string& _text
)
{
    if (_text.empty())
    {
        drafts().erase(_id);
    }
    else
    {
        drafts()[_id] = _text;
    }

    return;
}

/**
 * @brief The status bar's left: the grid's modes first, as Excel's status bar
 *        shows them - End Mode, Extend Selection - then what the sheet is,
 *        faded, cut short of the room.
 *
 * @param[in] _mode     the modes on; or empty.
 * @param[in] _summary  what the sheet is.
 * @param[in] _room     the room before the message.
 */
void
status_left(
    const std::string& _mode,
    const std::string& _summary,
    float              _room
)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    std::string       left  = _summary;
    float             room  = _room;

    // the modes, and the room they take
    if (!_mode.empty())
    {
        ImGui::TextUnformatted(_mode.c_str());
        ImGui::SameLine(0.0f,
                        style.ItemSpacing.x * 3.0f);
        room -= ImGui::CalcTextSize(_mode.c_str()).x +
                style.ItemSpacing.x * 3.0f;
    }

    while ( (!left.empty()) &&
            (ImGui::CalcTextSize(left.c_str()).x > room) )
    {
        left.pop_back();
    }

    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImGui::GetStyleColorVec4(
                              ImGuiCol_TextDisabled));
    ImGui::TextUnformatted(left.c_str());
    ImGui::PopStyleColor();

    return;
}

}  // anonymous namespace

/*
draw_add_new
  The "+" is a small button, as the add buttons above the tree are; the
words beside it are an invisible button of their size with the words drawn
over it, so a press on them is a press of the "+" too. They are the
theme's text, faded, and whole under the mouse.
*/
void
draw_add_new(
    const option_set& _attrs,
    imgui_frame&      _frame
)
{
    const std::string action = _attrs.as_string("action",
                                                "context.add");
    bool              chosen = ImGui::SmallButton("+");

    tip(_attrs);
    ImGui::SameLine(0.0f,
                    ADD_NEW_GAP * ui_scale());

    const ImVec2 at   = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::CalcTextSize(ADD_NEW_LABEL);

    chosen = ( (ImGui::InvisibleButton("##add_new",
                                       size)) ||
               (chosen) );

    const bool hovered = ImGui::IsItemHovered();
    ImVec4     ink     = ImGui::GetStyleColorVec4(ImGuiCol_Text);

    ink.w *= hovered ? 1.0f : ADD_NEW_FADE;

    ImGui::GetWindowDrawList()->AddText(at,
                                        ImGui::GetColorU32(ink),
                                        ADD_NEW_LABEL);

    if (hovered)
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }

    tip(_attrs);

    // either part reports the action, passing any value through
    if ( (chosen) &&
         (!action.empty()) )
    {
        option_set                            payload;
        const ::djinterp::DOptionValue* const value = _attrs.find("value");

        if (value != nullptr)
        {
            payload.set("value",
                        *value);
        }

        _frame.post(action,
                    std::move(payload));
    }

    return;
}

/*
draw_add_control
  A small button as the add buttons always were. As a menu: "+ Add", and
its press opens the menu. Split: "+" and the kind it adds, and beside it,
flush, an arrow that opens the menu - where a kind chosen is added, and is
what the face adds from then on. The menu lists every kind, a group last,
and then the colour new rows take: none, the palette's, or one colour for
every new row, which a swatch there chooses.
  Each part is kept where it was drawn, under the control's key - for a
test that drives it.
*/
void
draw_add_control(
    const option_set& _attrs,
    imgui_frame&      _frame
)
{
    const bool        split  = (_attrs.as_string("style",
                                                 "menu") ==
                                "split");
    const int         kind   = static_cast<int>(_attrs.as_long("kind",
                                                               0));
    const long        colour = _attrs.as_long("colour",
                                              0);
    const std::string key    = _attrs.as_string("key",
                                                "add");
    const bool        open   = add_faces(_attrs,
                                         _frame,
                                         split,
                                         kind,
                                         key);

    if (open)
    {
        ImGui::OpenPopup("##add.menu");
    }

    if (!ImGui::BeginPopup("##add.menu"))
    {
        return;
    }

    ImGui::TextDisabled("add");
    add_kinds(_frame,
              split,
              kind,
              key);
    ImGui::Separator();

    // the colour new rows take
    if (ImGui::BeginMenu("New rows' colour"))
    {
        add_colours(_attrs,
                    _frame,
                    colour,
                    key);
        ImGui::EndMenu();
    }

    spot(key + ".colours");

    ImGui::EndPopup();

    return;
}

/*
draw_add_child
  One line, about as tall as a tree row, where the rows above it put their
names: a + that opens the Add node window for the group or range - what
"node_action" posts, with its id - and the field, as wide as what it holds
or, with "fill", to the panel's edge - or "width", the room the caller
gives it, + and all. "plus" and "field" say which of the two are drawn.
Enter posts what was typed - unless it is blank - and lets the text go;
the window asks for the keyboard back, through "focus", with "text" to
start from. Escape clears what was typed, and leaves the field when there
is nothing to clear.
*/
void
draw_add_child(
    const option_set& _attrs,
    imgui_frame&      _frame
)
{
    const long        parent = _attrs.as_long("value",
                                              0);
    const std::string action = _attrs.as_string("action",
                                                "tree.add_child");
    const std::string where  = _attrs.as_string("where",
                                                "tree");
    const bool        plus   = _attrs.as_bool("plus",
                                              false);
    const bool        field  = _attrs.as_bool("field",
                                              true);
    const ImGuiID     id     = ImGui::GetID("##add_child");
    const auto        found  = drafts().find(id);
    std::string       text   = (found != drafts().end()) ? found->second
                                                         : std::string();

    child_start(_attrs,
                plus,
                field,
                text);

    const ImGuiStyle& style = ImGui::GetStyle();
    const float       pad_y = std::max(0.0f,
                                       ui_scale());
    const float       tall  = ImGui::GetTextLineHeight() + 2.0f * pad_y;
    const double      given = _attrs.as_double("width",
                                               -1.0);
    float             room  = (given > 0.0)
                                  ? static_cast<float>(given)
                                  : ImGui::GetContentRegionAvail().x;

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(style.FramePadding.x,
                               pad_y));

    // the +: the Add node window, for this group or range
    if (plus)
    {
        add_node_button(_attrs,
                        _frame,
                        parent,
                        where,
                        tall);
        room -= tall + style.ItemSpacing.x * 0.5f;

        if (field)
        {
            ImGui::SameLine(0.0f,
                            style.ItemSpacing.x * 0.5f);
        }
    }

    if (!field)
    {
        ImGui::PopStyleVar();

        return;
    }

    const bool entered = child_input(_attrs,
                                     text,
                                     room);

    ImGui::PopStyleVar();
    spot_field(where);

    if (!ImGui::IsItemActive())
    {
        tip(_attrs);
    }

    // a name, posted; what is typed, kept until it is
    if ( (entered) &&
         (!blank(text)) )
    {
        option_set payload;

        payload.set("value",
                    parent);
        payload.set("text",
                    text);
        payload.set("where",
                    where);
        _frame.post(action,
                    std::move(payload));
        text.clear();
    }

    keep_draft(id,
               text);

    return;
}

/*
draw_action_list
  The console's actions: how many so far, then a table that fills what is
left of its window and scrolls, the latest first - its heading kept in
view, and only the lines in view drawn, so two thousand cost what thirty
do. The time, the sheet and the times over are faded; the action and what
it carried are not.
*/
void
draw_action_list(
    const std::vector<DActionEntry>& _actions
)
{
    const ImVec4 faded = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

    ImGui::PushStyleColor(ImGuiCol_Text,
                          faded);

    if (_actions.empty())
    {
        ImGui::TextUnformatted("Nothing done yet. Every action you take is "
                               "listed here, the latest first.");
    }
    else
    {
        ImGui::Text("%lu action(s) so far, the latest first -- as the "
                    "window heard them: each a name, and what it carried.",
                    static_cast<unsigned long>(_actions.size()));
    }

    ImGui::PopStyleColor();
    spot("console.count");

    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg          |
                                  ImGuiTableFlags_BordersInnerH  |
                                  ImGuiTableFlags_ScrollY        |
                                  ImGuiTableFlags_Resizable      |
                                  ImGuiTableFlags_SizingFixedFit;

    if (!ImGui::BeginTable("##actions",
                           5,
                           flags,
                           ImVec2(0.0f,
                                  0.0f)))
    {
        return;
    }

    const float scale = ui_scale();

    ImGui::TableSetupScrollFreeze(0,
                                  1);
    ImGui::TableSetupColumn("time",
                            ImGuiTableColumnFlags_WidthFixed,
                            70.0f * scale);
    ImGui::TableSetupColumn("action",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f * scale);
    ImGui::TableSetupColumn("details",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("sheet",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f * scale);
    ImGui::TableSetupColumn("##times",
                            ImGuiTableColumnFlags_WidthFixed,
                            44.0f * scale);
    ImGui::TableHeadersRow();

    ImGuiListClipper clipper;

    clipper.Begin(static_cast<int>(_actions.size()));

    while (clipper.Step())
    {
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
        {
            const DActionEntry& each =
                _actions[_actions.size() - 1 - static_cast<std::size_t>(i)];

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(faded,
                               "%s",
                               each.when.c_str());
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(each.kind.c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::TextUnformatted(each.detail.empty() ? "--"
                                                       : each.detail.c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::TextColored(faded,
                               "%s",
                               each.sheet.c_str());
            ImGui::TableSetColumnIndex(4);

            if (each.times > 1)
            {
                ImGui::TextColored(faded,
                                   "x%d",
                                   each.times);
            }
        }
    }

    ImGui::EndTable();

    return;
}

/*
draw_status_bar
  A bar along the window's foot, below the dock space - ImGui's side bar of
the viewport, which takes its height from the room the windows are laid
out in. What the sheet in front is on the left, faded; what the window
last said at the right end, after a "*" while the sheet has changes: a
click there opens the console; and before the sheet, the grid's End mode
and Extend mode while they are on. What is on the left is cut short of it.
*/
void
draw_status_bar(
    const option_set& _attrs,
    imgui_frame&      _frame
)
{
    ImGuiViewport* const   viewport = ImGui::GetMainViewport();
    const ImGuiWindowFlags flags    = ImGuiWindowFlags_NoScrollbar      |
                                      ImGuiWindowFlags_NoSavedSettings  |
                                      ImGuiWindowFlags_MenuBar;

    if ( (ImGui::BeginViewportSideBar("##bitwisedom.status",
                                      viewport,
                                      ImGuiDir_Down,
                                      ImGui::GetFrameHeight(),
                                      flags)) &&
         (ImGui::BeginMenuBar()) )
    {
        const ImGuiStyle& style   = ImGui::GetStyle();
        const bool        dirty   = _attrs.as_bool("dirty",
                                                   false);
        const bool        failed  = _attrs.as_bool("error",
                                                   false);
        std::string       message = _attrs.as_string("right",
                                                     "");
        const std::string summary = _attrs.as_string("left",
                                                     "");

        if (message.empty())
        {
            message = "Ready";
        }

        const std::string right  = (dirty ? "*  " : "") + message;
        const float       wide   = ImGui::CalcTextSize(right.c_str()).x;
        const float       ending = ImGui::GetWindowWidth() -
                                   style.WindowPadding.x -
                                   style.ItemSpacing.x;
        const float       starts = std::max(ImGui::GetCursorPosX(),
                                            ending - wide);

        // the grid's modes, and what the sheet is, cut short of the message
        status_left(_attrs.as_string("mode",
                                     ""),
                    summary,
                    starts - ImGui::GetCursorPosX() -
                        style.ItemSpacing.x * 2.0f);

        // the message, at the right end: the console, on a click
        ImGui::SameLine(starts);
        ImGui::PushStyleColor(ImGuiCol_Text,
                              failed ? ImVec4(0.94f,
                                              0.36f,
                                              0.33f,
                                              1.0f)
                                     : ImGui::GetStyleColorVec4(
                                           ImGuiCol_Text));

        if (ImGui::Selectable((right + "##status.message").c_str(),
                              false,
                              ImGuiSelectableFlags_None,
                              ImVec2(wide,
                                     0.0f)))
        {
            option_set payload;

            payload.set("value",
                        _attrs.as_long("value",
                                       0));
            _frame.post(_attrs.as_string("action",
                                         "tool.open"),
                        std::move(payload));
        }

        ImGui::PopStyleColor();
        spot("status.message");
        tip(_attrs);

        ImGui::EndMenuBar();
    }

    ImGui::End();

    return;
}

/*
draw_menu_bar_rest
  The trailing menus' room is worked out before anything is drawn, from
their titles: a menu in a bar takes its title's width and two spacings,
the title half a spacing in, and its highlight the whole of it, centred on
the title. Their span stops half a spacing past the last title, so that
title ends a margin and half a spacing from the bar's right edge - as the
first menu's begins from its left. The leading items are drawn after the
indent, clipped a spacing short of the first trailing menu; the trailing
menus, where the room begins. The cursor is moved only when something is
drawn after it, as ImGui asks.
*/
void
draw_menu_bar_rest(
    const option_set&     _attrs,
    const DBlueprintList& _children,
    imgui_frame&          _frame
)
{
    const ImGuiStyle& style    = ImGui::GetStyle();
    const float       spacing  = style.ItemSpacing.x;
    const long        asked    = std::max(0L,
                                          _attrs.as_long("trailing",
                                                         0));
    const std::size_t trailing = std::min(static_cast<std::size_t>(asked),
                                          _children.size());
    const std::size_t leading  = _children.size() - trailing;
    float             span     = 0.0f;

    for (std::size_t i = leading; i < _children.size(); ++i)
    {
        span += ImGui::CalcTextSize(_children[i].text.c_str()).x +
                spacing * 2.0f;
    }

    // the span ends half a spacing past the last title: a spacing short of
    // that menu's share
    if (trailing > 0)
    {
        span -= spacing;
    }

    const float  margin = std::max(style.WindowPadding.x,
                                   style.ItemSpacing.x);
    const float  start  = ImGui::GetWindowPos().x + ImGui::GetWindowSize().x -
                          margin - span;
    const ImVec2 cursor = ImGui::GetCursorScreenPos();

    // the leading items, after the indent, cut short of the trailing menus
    if (leading > 0)
    {
        const float indent = static_cast<float>(
                                 _attrs.as_double("indent",
                                                  0.0)) *
                             ui_scale();

        ImGui::SetCursorScreenPos(ImVec2(cursor.x + indent,
                                         cursor.y));
        ImGui::PushClipRect(ImVec2(-FLT_MAX,
                                   -FLT_MAX),
                            ImVec2(start - spacing,
                                   FLT_MAX),
                            true);
        draw_children(_children,
                      0,
                      leading,
                      _frame);
        ImGui::PopClipRect();
    }

    // the trailing menus, at the bar's right end
    if (trailing > 0)
    {
        ImGui::SetCursorScreenPos(ImVec2(std::max(start,
                                                  cursor.x),
                                         cursor.y));
        draw_children(_children,
                      leading,
                      _children.size(),
                      _frame);
    }

    return;
}

/*
control_spot
  A spot counts only when it was seen in this context in this frame or the last:
a spot from a window since closed, or from another test's context, is not found.
*/
DGridPoint
control_spot(
    const std::string& _key
)
{
    const auto found = spots().find(_key);

    if ( (found == spots().end())                               ||
         (found->second.context != ImGui::GetCurrentContext())  ||
         (ImGui::GetFrameCount() - found->second.frame > 1) )
    {
        return DGridPoint{};
    }

    return DGridPoint{ true,
                       found->second.middle.x,
                       found->second.middle.y };
}

/*
window_seen
  Seen in this context in this frame or the last, as control_spot counts a spot.
*/
bool
window_seen(
    const std::string& _key
)
{
    const auto found = seen().find(_key);

    return ( (found != seen().end())                                &&
             (found->second.context == ImGui::GetCurrentContext())  &&
             (ImGui::GetFrameCount() - found->second.frame <= 1) );
}

// PIN_ROOM
//   what a pinned tab's name begins with: room for its pin.
const char* const PIN_ROOM = "      ";

/**
 * @brief What is being typed over a window's tab, renaming it, by the window's
 *        key.
 *
 * @return the drafts, a function-local static.
 */
std::map<std::string, std::string>&
tab_drafts()
{
    static std::map<std::string, std::string> held;

    return held;
}

// BITWISEDOM_TAB_PLACES
//   constant: how far uxoxo's Dear ImGui lets a dock node's tab bar be
// placed: 0, not at all; 1, its start inset (IMGUI_DOCK_TAB_BAR_INSET 1,
// uxoxo's own, which ruling cli e takes for 0.9); 2, its end inset too, and
// its tabs kept at its right end (the overlay of 2026.10.20).
#if ( defined(IMGUI_DOCK_TAB_BAR_INSET) &&                                     \
      (IMGUI_DOCK_TAB_BAR_INSET >= 2) )
    #define BITWISEDOM_TAB_PLACES 2
#elif ( defined(IMGUI_DOCK_TAB_BAR_INSET) &&                                   \
        (IMGUI_DOCK_TAB_BAR_INSET >= 1) )
    #define BITWISEDOM_TAB_PLACES 1
#else
    #define BITWISEDOM_TAB_PLACES 0
#endif

// DTabPlace
//   struct: where a dock node's tab bar is to be, from the node's left
// edge: from `from` to `to` - 0 for the node's own right edge - its tabs
// at its left end or, `right`, its right; and whether the document asking
// was the node's window in view, whose say wins.
struct DTabPlace
{
    float from    = 0.0f;
    float to      = 0.0f;
    bool  right   = false;
    bool  in_view = false;
};

/**
 * @brief Each dock node's tab bar, by the node's id, as the documents docked
 *        there asked in the frame before, kept until the dock space is next
 *        drawn.
 *
 * @return the places, a function-local static.
 */
std::map<ImGuiID, DTabPlace>&
tab_places()
{
    static std::map<ImGuiID, DTabPlace> held;

    return held;
}

/**
 * @brief Puts every dock node's tab bar where its documents asked, and the tabs
 *        of a node no document asked for across its width, at its left; then
 *        lets the requests go, for the next frame's.
 *
 * @param[in] _pinned  the keys of the pinned tabs, which go before the rest:
 *                     one moved a frame, as ImGui moves tabs.
 */
void
set_tab_places(
    const std::vector<std::string>& _pinned
)
{
    ImGuiContext& context = *GImGui;

    for (ImGuiStoragePair& each : context.DockContext.Nodes.Data)
    {
        ImGuiDockNode* node = static_cast<ImGuiDockNode*>(each.val_p);

        if (node == nullptr)
        {
            continue;
        }

#if BITWISEDOM_TAB_PLACES >= 1
        const auto found = tab_places().find(node->ID);
        const bool asked = (found != tab_places().end());

        node->TabBarInsetLeft  = asked ? found->second.from : 0.0f;
#endif
#if BITWISEDOM_TAB_PLACES >= 2
        node->TabBarInsetRight = asked ? found->second.to : 0.0f;
        node->TabBarAlignRight = ( (asked) &&
                                   (found->second.right) );
#endif

        // the pinned before the rest: the first pinned tab after a tab not
        // pinned moved to where that one is
        ImGuiTabBar* bar = node->TabBar;

        if ( (bar == nullptr)   ||
             (_pinned.empty())  ||
             (bar->ReorderRequestTabId != 0) )
        {
            continue;
        }

        // pinned
        //   whether a tab's window is one of those pinned, by its key.
        auto pinned = [&_pinned](const ImGuiTabItem& _tab)
        {
            if (_tab.Window == nullptr)
            {
                return false;
            }

            const char* const name = std::strstr(_tab.Window->Name,
                                                 "###");

            return ( (name != nullptr) &&
                     (std::find(_pinned.begin(),
                                _pinned.end(),
                                std::string(name + 3)) != _pinned.end()) );
        };

        int loose = -1;

        for (int i = 0; i < bar->Tabs.Size; ++i)
        {
            const bool held = pinned(bar->Tabs[i]);

            if ( (!held) &&
                 (loose < 0) )
            {
                loose = i;
            }
            else if ( (held) &&
                      (loose >= 0) )
            {
                ImGui::TabBarQueueReorder(bar,
                                          &bar->Tabs[i],
                                          loose - i);

                break;
            }
        }
    }

    tab_places().clear();

    return;
}

/*
tab_row_places
  BITWISEDOM_TAB_PLACES, for the menus and the Options, which see no ImGui
internals.
*/
int
tab_row_places()
{
    return BITWISEDOM_TAB_PLACES;
}

/**
 * @brief The keys of the windows a dock node's tabs show, in the order the tabs
 *        are in.
 *
 * @param[in] _node  the node; one without a tab bar has none.
 * @return what follows "###" in each window's name.
 */
std::vector<std::string>
tab_keys(
    const ImGuiDockNode* _node
)
{
    std::vector<std::string> out;

    if ( (_node == nullptr) ||
         (_node->TabBar == nullptr) )
    {
        return out;
    }

    for (const ImGuiTabItem& each : _node->TabBar->Tabs)
    {
        const char* const name = (each.Window != nullptr)
                               ? std::strstr(each.Window->Name,
                                             "###")
                               : nullptr;

        if (name != nullptr)
        {
            out.emplace_back(name + 3);
        }
    }

    return out;
}

/**
 * @brief Draws a pushpin, its head up and to the right, its point down and to
 *        the left.
 *
 * @param[in,out] _list    the draw list to draw it in.
 * @param[in]     _at      its centre.
 * @param[in]     _size    its size.
 * @param[in]     _colour  its colour.
 */
void
draw_pin(
    ImDrawList* _list,
    ImVec2      _at,
    float       _size,
    ImU32       _colour
)
{
    const float r = _size * 0.24f;
    const ImVec2 head(_at.x + _size * 0.18f,
                      _at.y - _size * 0.18f);
    const ImVec2 base(_at.x - _size * 0.02f,
                      _at.y + _size * 0.02f);
    const ImVec2 tip(_at.x - _size * 0.36f,
                     _at.y + _size * 0.36f);

    _list->AddCircleFilled(head,
                           r,
                           _colour);
    _list->AddLine(ImVec2(head.x - r * 1.3f,
                          head.y - r * 0.2f),
                   ImVec2(head.x + r * 0.2f,
                          head.y + r * 1.3f),
                   _colour,
                   std::max(1.5f,
                            _size * 0.12f));
    _list->AddLine(base,
                   tip,
                   _colour,
                   std::max(1.0f,
                            _size * 0.08f));

    return;
}

/*
draw_dock_space
  The workspace's dock space, laid out first when it is new or its layout
was reset, and its documents arranged when asked - "window.arranged"
posted once they are: both before the dock space is drawn, as ImGui asks
of its dock builder. Each node's tabs are over the columns its documents
asked for the frame before, and its pinned tabs - "pinned", their keys a
line each - before the rest. It fills what is left of the window.
*/
void
draw_dock_space(
    const option_set& _attrs,
    imgui_frame&      _frame
)
{
    const ImGuiID space = dock_of(_attrs,
                                  "id");

    if (space == 0)
    {
        return;
    }

    DSpaceTimes& times = spaces()[space];
    const int    now   = ImGui::GetFrameCount();

    if (times.last != now - 1)
    {
        times.since = now;
    }

    times.last = now;

    {
        std::vector<std::string> pinned;

        for (const std::string& each : lines(_attrs.as_string("pinned",
                                                              "")))
        {
            pinned.push_back(each);
        }

        set_tab_places(pinned);
    }

    if ( (ImGui::DockBuilderGetNode(space) == nullptr) ||
         (_attrs.as_bool("reset",
                         false)) )
    {
        lay_out(space,
                ImGui::GetContentRegionAvail(),
                _attrs.as_string("layout",
                                 ""));
        times.laid = now;
    }

    const long way = _attrs.as_long("arrange",
                                    -1);

    // laid out, once the nodes have their sizes, it says so: the request
    // lasts until then
    if ( (way >= 0)        &&
         (settled(space))  &&
         (arrange(space,
                  _attrs.as_string("documents",
                                   ""),
                  static_cast<int>(way))) )
    {
        _frame.post("window.arranged",
                    option_set{});
    }

    ImGui::DockSpace(space,
                     ImVec2(0.0f,
                            0.0f),
                     ImGuiDockNodeFlags_None);

    return;
}

namespace
{

#if BITWISEDOM_TAB_PLACES >= 1

/**
 * @brief Paints the grid's ground up through a tab row, and an edge, either
 *        side of the tabs, where they do not reach.
 *
 * @param[in,out] _window  the window whose draw list it is painted in.
 * @param[in]     _node    the window's dock node, whose top the row is.
 * @param[in]     _left    the row's left end.
 * @param[in]     _right   its right end.
 * @param[in]     _from    where the tabs begin.
 * @param[in]     _to      where they end.
 */
void
paint_tab_row_ground(
    ImGuiWindow*         _window,
    const ImGuiDockNode* _node,
    float                _left,
    float                _right,
    float                _from,
    float                _to
)
{
    const ImGuiStyle& style  = ImGui::GetStyle();
    const float       top    = _node->Pos.y;
    const float       foot   = top + ImGui::GetFontSize() +
                               style.FramePadding.y * 2.0f;
    const ImU32       ground = ImGui::GetColorU32(ImGuiCol_ChildBg) |
                               IM_COL32_A_MASK;
    const ImU32       edge   = ImGui::GetColorU32(ImGuiCol_Separator);
    ImDrawList* const list   = _window->DrawList;

    list->PushClipRect(ImVec2(_left,
                              top),
                       ImVec2(_right,
                              foot),
                       false);

    // the ground left of the tabs, and its edge
    if (_from > _left + 0.5f)
    {
        list->AddRectFilled(ImVec2(_left,
                                   top),
                            ImVec2(_from,
                                   foot),
                            ground);
        list->AddLine(ImVec2(_from - 1.0f,
                             top),
                      ImVec2(_from - 1.0f,
                             foot),
                      edge);
    }

    // the ground right of them, and its edge
    if (_to < _right - 0.5f)
    {
        list->AddRectFilled(ImVec2(_to,
                                   top),
                            ImVec2(_right,
                                   foot),
                            ground);
        list->AddLine(ImVec2(_to,
                             top),
                      ImVec2(_to,
                             foot),
                      edge);
    }

    list->PopClipRect();

    return;
}

/**
 * @brief Places a document's tab row over the grid's columns the preferences
 *        name.
 *
 * @param[in]     _attrs     the document's window's attributes: "tabs_over" and
 *                           "tabs_right".
 * @param[in]     _key       the window's key, under which the row's ends are
 *                           kept for the tests.
 * @param[in,out] _window    the window, docked with a tab bar.
 * @param[in]     _document  the document's id.
 * @param[in]     _shown     whether the window is in view this frame.
 *
 * Its node's tabs go over every column, the bits, the symbols column or the
 * value column, at their left or their right, from the next frame; the
 * grid's ground goes up through the row either side of them, while the
 * window is shown. The document in view has the say, where a node holds
 * several. Where the tab bar can only begin inset, it runs on to the node's
 * right edge, its tabs at its left.
 */
void
place_tab_row(
    const option_set&  _attrs,
    const std::string& _key,
    ImGuiWindow*       _window,
    long               _document,
    bool               _shown
)
{
    ImGuiDockNode* const    node  = _window->DockNode;
    const DGridColumnsSeen seen  = grid_columns(static_cast<int>(_document));
    const long              over  = _attrs.as_long("tabs_over",
                                                   0);
    const float             left  = node->Pos.x;
    const float             right = node->Pos.x + node->Size.x;
    float                   from  = left;
    float                   to    = right;

    // the columns the preferences name, where the grid shows them
    if ( (seen.found)  &&
         (over == 1)   &&
         (seen.bits_to > seen.bits_from) )
    {
        from = seen.bits_from;
        to   = seen.bits_to;
    }
    else if ( (seen.found)  &&
              (over == 2)   &&
              (seen.symbols_to > seen.symbols_from) )
    {
        from = seen.symbols_from;
        to   = seen.symbols_to;
    }
    else if ( (seen.found)  &&
              (over == 3)   &&
              (seen.values_to > seen.values_from) )
    {
        from = seen.values_from;
        to   = seen.values_to;
    }

    from = std::clamp(from,
                      left,
                      right);
    to   = std::clamp(to,
                      from,
                      right);
#if BITWISEDOM_TAB_PLACES < 2
    to   = right;
#endif

    DTabPlace& asked = tab_places()[node->ID];

    // the place asked for, from the next frame: the document in view has
    // the say over one only hidden behind it
    if ( (_shown) ||
         (!asked.in_view) )
    {
        asked.from    = (from > left + 0.5f) ? from - left : 0.0f;
        asked.to      = (to < right - 0.5f) ? to - left : 0.0f;
        asked.right   = ( (BITWISEDOM_TAB_PLACES >= 2) &&
                          (_attrs.as_bool("tabs_right",
                                          false)) );
        asked.in_view = _shown;
    }

    // the grid's ground either side of tabs that do not span the row
    if ( (_shown) &&
         ( (from > left + 0.5f) ||
           (to < right - 0.5f) ) )
    {
        paint_tab_row_ground(_window,
                             node,
                             left,
                             right,
                             from,
                             to);
    }

    // where the row's tabs begin and end, for the tests to find
    if (_shown)
    {
        spots()[_key + ".tab_row.from"] =
            DSpotted{ ImGui::GetCurrentContext(), ImGui::GetFrameCount(),
                      ImVec2(from,
                             node->Pos.y) };
        spots()[_key + ".tab_row.to"] =
            DSpotted{ ImGui::GetCurrentContext(), ImGui::GetFrameCount(),
                      ImVec2(to,
                             node->Pos.y) };
    }

    return;
}

#else

/**
 * @brief Places a document's tab row over the grid's columns the preferences
 *        name.
 *
 * @param[in]     _attrs     the document's window's attributes: "tabs_over" and
 *                           "tabs_right".
 * @param[in]     _key       the window's key, under which the row's ends are
 *                           kept for the tests.
 * @param[in,out] _window    the window, docked with a tab bar.
 * @param[in]     _document  the document's id.
 * @param[in]     _shown     whether the window is in view this frame.
 *
 * Nothing, where uxoxo's Dear ImGui cannot place a tab bar: the tabs stay at
 * the left of the whole row.
 */
void
place_tab_row(
    const option_set&  _attrs,
    const std::string& _key,
    ImGuiWindow*       _window,
    long               _document,
    bool               _shown
)
{
    (void)_attrs;
    (void)_key;
    (void)_window;
    (void)_document;
    (void)_shown;

    return;
}

#endif  // BITWISEDOM_TAB_PLACES >= 1

/**
 * @brief Posts an action with a window's "value".
 *
 * @param[in,out] _inner   the window's frame, posted to.
 * @param[in]     _action  the action.
 * @param[in]     _attrs   the window's attributes.
 */
void
post_value(
    imgui_frame&       _inner,
    const std::string& _action,
    const option_set&  _attrs
)
{
    option_set payload;

    payload.set("value",
                _attrs.as_long("value",
                               0));
    _inner.post(_action,
                std::move(payload));

    return;
}

/**
 * @brief Asks where a dock window docks, before it begins: beside the window
 *        it is told to dock with, where that one is docked, or in the middle.
 *
 * @param[in] _attrs   the window's attributes: "dock_with".
 * @param[in] _space   the dock space's id.
 * @param[in] _placed  whether it has just been moved to this workspace, which
 *                     docks it at once; else only the first time it is shown.
 */
void
dock_next(
    const option_set& _attrs,
    ImGuiID           _space,
    bool              _placed
)
{
    const std::string with   = _attrs.as_string("dock_with",
                                                "");
    ImGuiID           target = 0;

    // beside the window it is told to dock with
    if (!with.empty())
    {
        const ImGuiWindow* beside =
            ImGui::FindWindowByName(("###" + with).c_str());

        if ( (beside != nullptr) &&
             (beside->DockNode != nullptr) )
        {
            target = beside->DockNode->ID;
        }
    }

    // else in the middle
    if (target == 0)
    {
        ImGuiDockNode* middle = central(ImGui::DockBuilderGetNode(_space));

        target = (middle != nullptr) ? middle->ID : _space;
    }

    ImGui::SetNextWindowDockID(target,
                               _placed ? ImGuiCond_Always
                                       : ImGuiCond_FirstUseEver);

    return;
}

/**
 * @brief Places a window of its own, before it begins: in the middle of the
 *        window, at the size asked, the first time it is shown.
 *
 * @param[in] _attrs  the window's attributes: "width" and "height".
 */
void
own_window_place(
    const option_set& _attrs
)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float          scale    = ui_scale();

    ImGui::SetNextWindowPos(viewport->GetCenter(),
                            ImGuiCond_FirstUseEver,
                            ImVec2(0.5f,
                                   0.5f));
    ImGui::SetNextWindowSize(
        ImVec2(static_cast<float>(_attrs.as_double("width",
                                                   760.0)) *
                   scale,
               static_cast<float>(_attrs.as_double("height",
                                                   520.0)) *
                   scale),
        ImGuiCond_FirstUseEver);

    return;
}

/**
 * @brief A dock window's flags: it takes no keyboard when it appears, docked;
 *        it does not scroll, or scrolls across too, as asked; a window of its
 *        own neither docks nor collapses; and it is marked unsaved, as asked.
 *
 * @param[in] _attrs     the window's attributes: "scroll", "hscroll" and
 *                       "unsaved".
 * @param[in] _dockable  whether it docks.
 * @return the flags.
 */
ImGuiWindowFlags
dock_window_flags(
    const option_set& _attrs,
    bool              _dockable
)
{
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoFocusOnAppearing;

    if (!_attrs.as_bool("scroll",
                        true))
    {
        flags |= ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoScrollWithMouse;
    }

    if (_attrs.as_bool("hscroll",
                       false))
    {
        flags |= ImGuiWindowFlags_HorizontalScrollbar;
    }

    // a window of its own
    if (!_dockable)
    {
        flags |= ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse;
        flags &= ~ImGuiWindowFlags_NoFocusOnAppearing;
    }

    if (_attrs.as_bool("unsaved",
                       false))
    {
        flags |= ImGuiWindowFlags_UnsavedDocument;
    }

    return flags;
}

/**
 * @brief A docked window's tab, as its dock node laid it out this frame,
 *        clicked: a double-click asks to rename what the window shows; a
 *        right-click, for the tab's menu - with every tab of the node, in
 *        order. Its centre is kept, for a test.
 *
 * @param[in]     _attrs   the window's attributes: "rename_action" and
 *                         "tab_menu_action".
 * @param[in]     _window  the window, docked.
 * @param[in]     _key     the window's key.
 * @param[in]     _title   the window's title.
 * @param[in,out] _inner   the window's frame, posted to.
 */
void
tab_clicks(
    const option_set&  _attrs,
    ImGuiWindow*       _window,
    const std::string& _key,
    const std::string& _title,
    imgui_frame&       _inner
)
{
    const ImRect      tab     = _window->DC.DockTabItemRect;
    const ImGuiIO&    io      = ImGui::GetIO();
    const std::string renames = _attrs.as_string("rename_action",
                                                 "");
    const std::string menus   = _attrs.as_string("tab_menu_action",
                                                 "");

    if ( (!renames.empty())                                    &&
         (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))  &&
         (tab.Contains(io.MouseClickedPos[ImGuiMouseButton_Left])) )
    {
        post_value(_inner,
                   renames,
                   _attrs);
    }

    if ( (!menus.empty())                                 &&
         (ImGui::IsMouseClicked(ImGuiMouseButton_Right))  &&
         (tab.Contains(io.MouseClickedPos[ImGuiMouseButton_Right])) )
    {
        std::string every;

        for (const std::string& each : tab_keys(_window->DockNode))
        {
            every += each + "\n";
        }

        option_set payload;

        payload.set("value",
                    _attrs.as_long("value",
                                   0));
        payload.set("key",
                    _key);
        payload.set("title",
                    _title);
        payload.set("tabs",
                    every);
        _inner.post(menus,
                    std::move(payload));
    }

    spots()[_key + ".tab"] = DSpotted{ ImGui::GetCurrentContext(),
                                       ImGui::GetFrameCount(),
                                       tab.GetCenter() };

    return;
}

/**
 * @brief What a dock window asks for before it begins: where it docks when it
 *        is first shown, or has just been moved here; where a window of its
 *        own stands; and, brought to the front, the keyboard and its tab.
 *
 * @param[in] _attrs     the window's attributes: "dockspace", "place" and
 *                       "focus".
 * @param[in] _name      the window's name.
 * @param[in] _dockable  whether it docks.
 * @return `true` if it is brought to the front.
 */
bool
before_begin(
    const option_set&  _attrs,
    const std::string& _name,
    bool               _dockable
)
{
    const ImGuiID space  = dock_of(_attrs,
                                   "dockspace");
    const bool    placed = _attrs.as_bool("place",
                                          false);
    const bool    raised = _attrs.as_bool("focus",
                                          false);

    // where it docks when it is first shown, or has just been moved here
    if ( (_dockable)   &&
         (space != 0)  &&
         ( (placed) ||
           (ImGui::FindWindowByName(_name.c_str()) == nullptr) ) )
    {
        dock_next(_attrs,
                  space,
                  placed);
    }

    // a window of its own: the middle of the window, at the size asked
    if (!_dockable)
    {
        own_window_place(_attrs);
    }

    // brought to the front: the keyboard given it, and its tab chosen in
    // its dock - ImGui chooses a docked window's tab by the keyboard only
    // while nothing else takes it in the same frame
    if (raised)
    {
        choose_tab(ImGui::FindWindowByName(_name.c_str()));
        ImGui::SetNextWindowFocus();
    }

    return raised;
}

/**
 * @brief Begins a dock window: flush, as asked, and a window of its own
 *        standing out from the docked ones beneath it, as a dialog does.
 *
 * @param[in]  _attrs     the window's attributes: its flags', and "flush".
 * @param[in]  _name      the window's name.
 * @param[in]  _dockable  whether it docks.
 * @param[out] _open      cleared when its x is pressed; or `nullptr`, for a
 *                        window with no x.
 * @return `true` if it is shown.
 */
bool
begin_dock_window(
    const option_set&  _attrs,
    const std::string& _name,
    bool               _dockable,
    bool*              _open
)
{
    const bool flush = _attrs.as_bool("flush",
                                      false);

    if (flush)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                            ImVec2(0.0f,
                                   0.0f));
    }

    // a window of its own stands out
    if (!_dockable)
    {
        ImGui::PushStyleColor(ImGuiCol_WindowBg,
                              ImGui::GetStyleColorVec4(ImGuiCol_PopupBg));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,
                            1.0f);
    }

    const bool shown = ImGui::Begin(_name.c_str(),
                                    _open,
                                    dock_window_flags(_attrs,
                                                      _dockable));

    if (!_dockable)
    {
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
    }

    if (flush)
    {
        ImGui::PopStyleVar();
    }

    return shown;
}

/**
 * @brief A pinned window's pin, in the room its name leaves at its tab's
 *        left, drawn over the tab where the dock node drew it.
 *
 * @param[in] _window  the window, docked, its node in a host window.
 */
void
draw_tab_pin(
    ImGuiWindow* _window
)
{
    const ImRect tab  = _window->DC.DockTabItemRect;
    ImDrawList*  list = _window->DockNode->HostWindow->DrawList;
    const float  room = ImGui::CalcTextSize(PIN_ROOM).x;
    const float  size = std::min(ImGui::GetFontSize() * 0.85f,
                                 room * 0.85f);

    list->PushClipRect(tab.Min,
                       tab.Max,
                       false);
    draw_pin(list,
             ImVec2(tab.Min.x + ImGui::GetStyle().FramePadding.x +
                        room * 0.45f,
                    tab.GetCenter().y),
             size,
             ImGui::GetColorU32(ImGuiCol_Text));
    list->PopClipRect();

    return;
}

/**
 * @brief A docked window's name typed over its tab, while it is renamed:
 *        Enter or a click away keeps it, Escape does not.
 *
 * @param[in]     _attrs   the window's attributes: "rename_focus",
 *                         "rename_text", "rename_commit" and
 *                         "rename_cancel".
 * @param[in]     _key     the window's key, its draft kept under it.
 * @param[in]     _window  the window, docked.
 * @param[in,out] _inner   the window's frame, posted to.
 */
void
tab_rename(
    const option_set&  _attrs,
    const std::string& _key,
    ImGuiWindow*       _window,
    imgui_frame&       _inner
)
{
    const ImRect tab   = _window->DC.DockTabItemRect;
    std::string& typed = tab_drafts()[_key];
    const ImVec2 back  = ImGui::GetCursorScreenPos();
    const float  wide  = std::max(tab.GetWidth(),
                                  220.0f * ui_scale());
    const bool   first = _attrs.as_bool("rename_focus",
                                        false);

    // the first frame: the name to start from, and the keyboard
    if (first)
    {
        typed = _attrs.as_string("rename_text",
                                 "");
        ImGui::SetKeyboardFocusHere();
    }

    ImGui::PushClipRect(tab.Min,
                        ImVec2(tab.Min.x + wide,
                               tab.Max.y),
                        false);
    ImGui::SetCursorScreenPos(tab.Min);
    ImGui::SetNextItemWidth(wide);

    const bool entered = ImGui::InputText(
        "##tab.rename",
        &typed,
        ImGuiInputTextFlags_EnterReturnsTrue |
            ImGuiInputTextFlags_AutoSelectAll);

    spot(_key + ".rename");

    const bool escaped = ( (ImGui::IsItemActive()) &&
                           (ImGui::IsKeyPressed(ImGuiKey_Escape)) );
    const bool left    = ( (!first)                  &&
                           (!ImGui::IsItemActive())  &&
                           (!entered) );

    ImGui::PopClipRect();
    ImGui::SetCursorScreenPos(back);

    // kept, or not
    if ( (entered) ||
         ( (left) &&
           (!escaped) ) )
    {
        option_set payload;

        payload.set("value",
                    _attrs.as_long("value",
                                   0));
        payload.set("text",
                    typed);
        _inner.post(_attrs.as_string("rename_commit",
                                     ""),
                    std::move(payload));
    }
    else if (escaped)
    {
        post_value(_inner,
                   _attrs.as_string("rename_cancel",
                                    ""),
                   _attrs);
    }

    return;
}

/**
 * @brief A docked window's tab: clicked; its pin, pinned; a document's tab
 *        row, over the grid's columns the preferences name; and its name
 *        typed over it, while it is renamed.
 *
 * @param[in]     _attrs   the window's attributes: "tab_row", "renaming",
 *                         "document", and the tab's own.
 * @param[in]     _window  the window, docked.
 * @param[in]     _key     the window's key.
 * @param[in]     _title   the window's title.
 * @param[in]     _pinned  whether it is pinned.
 * @param[in]     _shown   whether it is shown.
 * @param[in,out] _inner   the window's frame, posted to.
 */
void
window_tab(
    const option_set&  _attrs,
    ImGuiWindow*       _window,
    const std::string& _key,
    const std::string& _title,
    bool               _pinned,
    bool               _shown,
    imgui_frame&       _inner
)
{
    tab_clicks(_attrs,
               _window,
               _key,
               _title,
               _inner);

    // pinned: its pin
    if ( (_pinned) &&
         (_window->DockNode->HostWindow != nullptr) )
    {
        draw_tab_pin(_window);
    }

    // a document's tab row
    if (_attrs.as_bool("tab_row",
                       false))
    {
        place_tab_row(_attrs,
                      _key,
                      _window,
                      _attrs.as_long("document",
                                     0),
                      _shown);
    }

    // its name typed over its tab, while it is renamed
    if ( (_shown) &&
         (_attrs.as_bool("renaming",
                         false)) )
    {
        tab_rename(_attrs,
                   _key,
                   _window,
                   _inner);
    }

    return;
}

/**
 * @brief A shown dock window's content, drawn at its zoom; a step of zoom, on
 *        Ctrl and the wheel over it; and the keyboard taken - by a click in
 *        it, or by its coming to the front - said once.
 *
 * @param[in]     _attrs     the window's attributes: "zoom",
 *                           "zoom_action" and "focus_action".
 * @param[in]     _children  its content.
 * @param[in]     _key       the window's key.
 * @param[in,out] _inner     the window's frame, drawn into and posted to.
 */
void
window_content(
    const option_set&     _attrs,
    const DBlueprintList& _children,
    const std::string&    _key,
    imgui_frame&          _inner
)
{
    const ImGuiIO&    io    = ImGui::GetIO();
    const float       zoom  = std::clamp(static_cast<float>(
                                             _attrs.as_double("zoom",
                                                              1.0)),
                                         0.25f,
                                         4.0f);
    const std::string zooms = _attrs.as_string("zoom_action",
                                               "");
    const float       was   = zoom_now();

    seen()[_key] = DSighting{ ImGui::GetCurrentContext(),
                              ImGui::GetFrameCount() };

    // the content, at the window's zoom
    zoom_now() = zoom;

    {
        const DZoomed scope(zoom);

        draw_children(_children,
                      0,
                      _children.size(),
                      _inner);
    }

    zoom_now() = was;

    // Ctrl and the wheel over it: a step of zoom, in or out
    if ( (!zooms.empty())         &&
         (io.KeyCtrl)             &&
         (io.MouseWheel != 0.0f)  &&
         (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows)) )
    {
        option_set payload;

        payload.set("target",
                    _key);
        payload.set("value",
                    (io.MouseWheel > 0.0f) ? 1L : -1L);
        _inner.post(zooms,
                    std::move(payload));
    }

    // the keyboard taken, said once
    if ( (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) &&
         (in_front() != _key) )
    {
        const std::string action = _attrs.as_string("focus_action",
                                                    "");
        option_set        where;

        in_front() = _key;
        where.set("target",
                  _key);
        _inner.post("window.focus",
                    std::move(where));

        if (!action.empty())
        {
            option_set payload;

            payload.set("value",
                        _attrs.as_long("value",
                                       0));
            payload.set("clicked",
                        true);
            _inner.post(action,
                        std::move(payload));
        }
    }

    return;
}

/**
 * @brief Passes a window's events on, each with the window's document.
 *
 * @param[in,out] _inner     the window's frame, its events taken.
 * @param[in]     _document  the window's document's id; or 0, for none.
 * @param[in,out] _frame     the frame they are passed to.
 */
void
pass_on(
    imgui_frame& _inner,
    long         _document,
    imgui_frame& _frame
)
{
    for (uxoxo::event& each : _inner.events)
    {
        // the document's id, unless the event names its own
        if ( (_document != 0) &&
             (!each.payload.has("document")) )
        {
            each.payload.set("document",
                             _document);
        }

        _frame.events.push_back(std::move(each));
    }

    return;
}

}  // anonymous namespace

/*
draw_dock_window
  The window's docking is asked for before it begins: beside the window it
is told to dock with, or in the middle, the first time it is shown; at
once, when it has just been moved to this workspace. A document's window
is drawn flush, its grid scrolling itself, and marked unsaved - a dot on
its tab - while its sheet has changes. Its content is drawn at its zoom,
into a frame of its own whose events - and the window's own - are passed
on with its document's id.
*/
void
draw_dock_window(
    const option_set&     _attrs,
    const DBlueprintList& _children,
    imgui_frame&          _frame
)
{
    const std::string key      = _attrs.as_string("key",
                                                  "window");
    const bool        pinned   = _attrs.as_bool("pinned",
                                                false);
    const std::string title    = _attrs.as_string("title",
                                                  key);
    const std::string name     = (pinned ? std::string(PIN_ROOM)
                                         : std::string()) +
                                 title + "###" + key;
    const long        document = _attrs.as_long("document",
                                                0);
    const bool        dockable = _attrs.as_bool("dockable",
                                                true);
    const std::string closing  = _attrs.as_string("close_action",
                                                  "");
    const bool        raised   = before_begin(_attrs,
                                              name,
                                              dockable);
    bool              open     = true;
    imgui_frame       inner;

    // pinned, it has no x: it is closed from its menu
    const bool   shown  = begin_dock_window(_attrs,
                                            name,
                                            dockable,
                                            ( (closing.empty()) ||
                                              (pinned) )
                                                ? nullptr
                                                : &open);
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    const bool   docked = ( (window->DockIsActive)                 &&
                            (window->DockNode != nullptr)          &&
                            (!window->DockNode->IsHiddenTabBar())  &&
                            (!window->DockNode->IsNoTabBar()) );

    // a window docked by this Begin, its first, has its tab only now
    if (raised)
    {
        choose_tab(window);
    }

    // its tab, docked
    if (docked)
    {
        window_tab(_attrs,
                   window,
                   key,
                   title,
                   pinned,
                   shown,
                   inner);
    }

    if (shown)
    {
        window_content(_attrs,
                       _children,
                       key,
                       inner);
    }

    ImGui::End();

    // closed by its x
    if ( (!open) &&
         (!closing.empty()) )
    {
        post_value(inner,
                   closing,
                   _attrs);
    }

    pass_on(inner,
            document,
            _frame);

    return;
}

}  // namespace gui
}  // namespace bitwisedom
