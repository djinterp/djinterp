/*******************************************************************************
* djinterp [tools]                                                       app.hpp
*
* The bitwisedom window: sheets, each in a window of its own, edited through
* uxoxo over Dear ImGui.
*   Each frame draws the realized interface and collects the events it
* posts; after the frame the events are applied, in order, by apply(). The
* interface is realized again only when the document in front, or the
* window around the documents, has changed since it was last realized -
* their versions say when - so an idle frame costs a draw and nothing more.
*   An edit to a sheet goes through edit(): the sheet as it was is kept for
* undo under the edit's merge key, the change is made, and the sheet is
* resolved again. Edits to how a sheet is looked at - the selection, the
* operand - change its document without touching history, and edits to
* the window - its workspaces, its tool windows, a window's zoom - change
* the shell.
*   Every document belongs to one workspace, and the window shows the
* workspace in front: its documents and its tool windows, docked as the
* user left them. An event posted from a document's window carries that
* document's id, and brings it to the front before it is applied; the tool
* windows show, and act on, the document in front.
*   The host - a GLFW or a Win32 main - owns the ImGui context and the
* backend, and calls frame() between ImGui's NewFrame and Render. It gives
* the window preferences_path(), the settings file where ImGui keeps the
* layout of the windows and the widths of the tables' columns, and the
* window keeps its own preferences there beside them; and session_path(),
* where the window keeps its workspaces and documents - unsaved changes
* too - so that it opens where it was left. The window reads both before
* the first frame and writes them as they change and when it closes -
* itself, rather than through ImGui's IniFilename, so that a value ImGui
* could not read back is never kept.
*   The dialogs - Save As, the definition files to import, closing a sheet
* with changes, naming a workspace, and Help's keyboard shortcuts and about
* box - are the window's own ImGui popups, drawn after the interface.
*
* HOW TO USE
* ----------
*   A host makes one app, calls load_fonts() once, then frame() between
* ImGui's NewFrame and Render each frame; post() queues an event, applied
* after the frame. The app reads its preferences and its session as it is
* made, and writes them as they change; preferences_path() and
* session_path() name those two files.
*
* OPTIONS
* -------
*   The user's preferences (shell.hpp) and each sheet's settings
* (settings.hpp), kept in the preferences file beside ImGui's own layout.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It builds where uxoxo and Dear ImGui
* do.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/ui/bitwisedom/app.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_UI_BITWISEDOM_APP_HPP
#define DJINTERP_UI_BITWISEDOM_APP_HPP 1

// std
#include <memory>  // std::unique_ptr
#include <string>  // std::string
#include <vector>  // std::vector
// uxoxo
#include <uxoxo/modules/imgui/cpp/imgui_platform.hpp>  // imgui_blueprint, event
// bitwisedom
#include "../../djinterp/tools/bitwisedom/edit.hpp"  // range_choices,
                                                     // container_choices
#include "./model.hpp"  // DModel
#include "./shell.hpp"  // DShellState, DWorkspace, DTool


namespace bitwisedom
{
namespace gui
{

// DApp
//   class: the window's state, and the loop step that draws and edits it.
class DApp
{
public:
    /**
     * @brief Makes the window, which keeps what it remembers between runs
     *        in the settings file and the session file named.
     *
     * @pre    ImGui's context exists, with IniFilename null: the window
     *         reads and writes the file itself.
     *
     * @param[in] _preferences  the settings file - preferences_path() for
     *                          a user's window; empty, for a screenshot or
     *                          a test, keeps nothing.
     * @param[in] _session      the session file - session_path() for a
     *                          user's window; empty keeps no session, and
     *                          the window opens on an example.
     */
    explicit
    DApp(
         std::string _preferences = std::string(),
         std::string _session = std::string()
    );

    /**
     * @brief The window closed: its preferences and its session written to
     *        their files, where it has them, and its renderers no longer
     *        drawing it.
     */
    ~DApp();

    DApp(
         const DApp&
    ) = delete;

    DApp& operator=(
        const DApp&
    ) = delete;

    /**
     * @brief Draws one frame and applies what it posted.
     *
     * @pre    ImGui::NewFrame has been called for this frame, and the fonts
     *         have been loaded with load_fonts().
     * @post   The model reflects every event posted during the frame.
     */
    void frame();

    // queueing - an event applied before the next frame, as if posted
    void post(
        const uxoxo::event& _event
    );

    // the document in front, and the window around the documents
    D_NODISCARD
    bool quitting() const;

    D_NODISCARD
    const DModel& state() const;

    D_NODISCARD
    const DShellState& shell() const;

    // documents - every one open, in every workspace, in the order opened;
    // one by its id, or nullptr
    D_NODISCARD
    std::vector<const DModel*> documents() const;

    D_NODISCARD
    const DModel* document(
        int _id
    ) const;

    // fonts - loads the interface and monospace fonts into ImGui's atlas;
    // call once, after the context is created and before the first frame
    static
    void load_fonts(
        float _size
    );

private:
    void m_keep_preferences();

    void m_keep_session(
        bool _now
    );

    bool m_restore_session();

    // the documents and workspaces
    DModel& m_front();

    const DModel& m_front() const;

    DModel& m_open_document();

    DModel& m_fresh_document();

    DModel* m_find_document(
        int _id
    );

    void m_activate(
        int  _id,
        bool _raise = true
    );

    void m_close_document(
        int  _id,
        bool _discard
    );

    void m_close_dialog();

    void m_naming_dialog();

    DWorkspace& m_current();

    DWorkspace* m_holding(
        int _document
    );

    DWorkspace& m_add_workspace();

    void m_to_workspace(
        std::size_t _index
    );

    void m_close_workspace(
        std::size_t _index
    );

    void m_move_document(
        int         _document,
        std::size_t _index
    );

    void m_tool_to(
        DTool _tool,
        bool  _open,
        bool  _focus
    );

    void m_shell_changed();

    void m_restyle();

    std::string m_zoom_key() const;

    void m_zoom(
        const std::string& _key,
        float              _step
    );

    void m_set_environment(
        const uxoxo::option_set& _payload
    );

    void m_settings_file(
        const std::string&       _kind,
        const uxoxo::option_set& _payload
    );

    void m_export_settings(
        const std::string& _path
    );

    void m_import_settings(
        const std::string& _path
    );

    void m_delete_settings_file(
        std::size_t _index
    );

    void m_apply(
        const uxoxo::event& _event
    );

    bool m_apply_shell(
        const uxoxo::event& _event
    );

    void m_changed();

    void m_status(
        const std::string& _text,
        bool               _error
    );

    template<typename Change>
    void m_edit(
        const std::string& _key,
        Change             _change
    );

    template<typename Change>
    void m_quietly(
        Change _change
    );

    void m_shortcuts(
        uxoxo::platform::imgui_frame& _frame
    );

    // a frame's steps
    void m_take_queue();

    void m_refresh_caches();

    void m_rebuild();

    void m_draw_host(
        uxoxo::platform::imgui_frame& _posted
    );

    void m_settle_frame();

    // actions
    void m_select(
        int _id,
        int _column
    );

    void m_place_cursor(
        int _row,
        int _column,
        int _to_row,
        int _to_column
    );

    void m_cursor_to(
        const uxoxo::option_set& _payload
    );

    void m_open_all(
        int  _group,
        bool _open
    );

    void m_add_row(
        int _kind
    );

    void m_add_child(
        int                _parent,
        const std::string& _text
    );

    void m_delete_rows();

    void m_duplicate_rows();

    void m_move_row_by(
        int _step
    );

    void m_sorted_note();

    void m_drop_row(
        int _dragged,
        int _onto
    );

    void m_grid_toggle(
        int _id,
        int _bit
    );

    void m_grid_span(
        int  _id,
        int  _low,
        int  _high,
        bool _set
    );

    void m_collapse_segment(
        const uxoxo::option_set& _payload
    );

    void m_row_edit(
        const uxoxo::event& _event
    );

    void m_segment_edit(
        const uxoxo::event& _event
    );

    void m_display_edit(
        const uxoxo::event& _event
    );

    void m_display_region(
        const uxoxo::option_set& _payload,
        bool                     _reset
    );

    void m_display_rule_part(
        const uxoxo::option_set& _payload
    );

    void m_special_edit(
        const uxoxo::event& _event
    );

    void m_node_edit(
        const uxoxo::event& _event
    );

    void m_note_action(
        const uxoxo::event& _event
    );

    void m_open_node(
        int _parent
    );

    void m_refresh_node();

    void m_add_node(
        bool _close
    );

    void m_keep_sorted();

    void m_template_edit(
        const uxoxo::event& _event
    );

    void m_open_file(
        const std::string& _path
    );

    void m_save_file(
        int _extension = -1
    );

    void m_save_as_dialog();

    void m_open_dialog();

    void m_rename_file(
        const std::string& _text
    );

    void m_close_tabs(
        const std::string& _which
    );

    bool m_close_tab(
        const std::string& _key,
        bool               _asked
    );

    void m_import_definitions_dialog();

    void m_help_dialog();

    std::string m_macro_header() const;

    void m_export_header();

    void m_export_json(
        bool _everything
    );

    void m_import_json_text(
        const std::string& _path,
        const std::string& _text
    );

    void m_load_sheet_into(
        DSheet             _sheet,
        const std::string& _path
    );

    void m_apply_operation();

    // the context menu, renames, and code in and out
    void m_open_menu(
        const std::string&       _kind,
        const std::string&       _where,
        const uxoxo::option_set& _payload
    );

    void m_begin_rename(
        int                _id,
        const std::string& _where
    );

    void m_finish_rename(
        int                _id,
        const std::string& _text
    );

    void m_begin_segment_rename(
        const uxoxo::option_set& _payload
    );

    void m_finish_segment_rename(
        const std::string& _text
    );

    void m_copy_code(
        int _id
    );

    void m_paste_code(
        int _id
    );

    void m_import_code_text(
        const std::string& _path,
        const std::string& _text
    );

    void m_grid_width(
        const uxoxo::option_set& _payload
    );

    std::vector<std::unique_ptr<DModel>> m_docs;
    DModel*     m_doc               = nullptr;  // in front
    int         m_next              = 1;        // the next id
    int         m_next_ws           = 1;
    DShellState m_shell;
    uxoxo::platform::imgui_blueprint m_blueprint;
    int         m_built             = -1;
    int         m_built_doc         = -1;
    int         m_built_shell       = -1;
    int         m_styled            = -1;
    std::vector<uxoxo::event> m_queue;
    std::string m_preferences;
    std::string m_session;
    long        m_session_mark      = -1;       // last kept
    double      m_session_time      = 0.0;
    bool        m_save_as_open      = false;
    bool        m_save_as_focus     = false;
    std::string m_save_as_path;
    bool        m_open_open         = false;
    bool        m_open_focus        = false;
    std::string m_open_path;
    int         m_save_as_extension = 0;        // h=0, hpp=1
    bool        m_import_open       = false;
    std::string m_import_paths;
    bool        m_help_open         = false;    // for one frame
    int         m_help              = 0;        // 0 keys, 1 about
    int         m_closing           = 0;        // asked to close
    bool        m_closing_open      = false;
    bool        m_naming_open       = false;    // a workspace
    std::string m_naming_text;
    std::vector<std::string> m_forget;          // windows' settings
};

/**
 * @brief Where the window keeps what it remembers between runs: the
 *        widths of its tables' columns and the sizes of its panels.
 *
 * @note %APPDATA%\bitwisedom on Windows; elsewhere $XDG_CONFIG_HOME/
 *       bitwisedom, or ~/.config/bitwisedom. The directory is made if it
 *       is not there.
 *
 * @return the settings file's path, or the empty string when there is
 *         nowhere to keep one - and then nothing is kept.
 */
std::string
preferences_path();

/**
 * @brief Where the window keeps its session - its workspaces, its
 *        documents and their unsaved changes - between runs: beside the
 *        settings file, as session.json.
 *
 * @return the session file's path, or the empty string when there is
 *         nowhere to keep one.
 */
std::string
session_path();

// NODE_KINDS / NODE_KIND_COUNT
//   the kinds of row the Add node window makes, as its Kind lists them:
// each definition, in DDefKind's order, then a group.
extern const char* const NODE_KINDS[];
const int NODE_KIND_COUNT = 7;

/**
 * @brief What an operation acts on: the selected rows.
 *
 * @param[in] _model  the document.
 * @return the ids of the selected rows, the inspected row first.
 */
std::vector<int>
op_targets(
    const DModel& _model
);

}  // namespace gui
}  // namespace bitwisedom


#endif  // DJINTERP_UI_BITWISEDOM_APP_HPP
