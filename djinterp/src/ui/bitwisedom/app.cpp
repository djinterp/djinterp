/*******************************************************************************
* djinterp [tools]                                                       app.cpp
*
* The bitwisedom window: the frame loop and the reducer.
*   apply() is a dispatch on the event's kind. Kinds are grouped by their
* first word - "row.", "grid.", "ops.", "file." - and each group's events
* carry the row, setting or segment they concern in "target", as uxoxo's
* elements pass it through, and the new value in "value".
*   The context menu and renames say where they were asked for in the
* kind's last word - "context.tree", "rename.grid" - since a row's
* "target" is its id. A rename goes through rename_row(), which rewrites
* every reference to the row; the inspector's name field reports only when
* its edit is done, so a rename is never made of a half-typed name.
*   The panels' sizes are remembered between runs in ImGui's settings file,
* beside its tables' column widths, by a settings handler of the window's
* own; what it reads and writes is kept apart from the window, which ImGui
* may outlive.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/app.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/app.hpp"  // corresponding header

// std
#include <algorithm>     // std::find, std::remove, std::clamp, std::rotate,
                         // std::stable_sort
#include <cctype>        // std::tolower
#include <cstddef>       // std::size_t
#include <cstdio>        // std::snprintf
#include <cmath>         // std::isfinite
#include <cstdlib>       // std::getenv, std::strtod, std::strtof
#include <cstring>       // std::strcmp, std::strlen, std::strncmp
#include <ctime>         // std::time, std::strftime, std::tm
#include <filesystem>    // std::filesystem::create_directories
#include <functional>    // std::function
#include <map>           // std::map
#include <system_error>  // std::error_code
#include <utility>       // std::move
#include <variant>       // std::get_if
// windows
#if defined(_WIN32)
    // NOMINMAX
    //   constant: windows.h without its min and max macros, which would
    // replace std::min and std::max, unless the build already asks for that.
    #ifndef NOMINMAX
        #define NOMINMAX 1
    #endif  // NOMINMAX
    #include <windows.h>  // GetActiveWindow, WideCharToMultiByte
    #include <commdlg.h>  // GetOpenFileNameW
#endif  // _WIN32
// imgui
#include <imgui.h>                  // ImGui
#include <misc/cpp/imgui_stdlib.h>  // InputText with std::string
#include <imgui_internal.h>         // ImGuiSettingsHandler, AddSettingsHandler
// uxoxo
#include <uxoxo/cpp/templates/realize.hpp>  // realize
// bitwisedom
#include "../../../inc/djinterp/c/dtime.h"  // d_localtime
#include "../../../inc/djinterp/tools/bitwisedom/cimport.hpp"  // import_code,
                                                               // merge_rows
#include "../../../inc/djinterp/tools/bitwisedom/cimport_options.hpp"  // DImportOptions
#include "../../../inc/djinterp/tools/bitwisedom/expr.hpp"  // parse_expression,
                                                            // print_c
#include "../../../inc/djinterp/tools/bitwisedom/examples.hpp"  // make_example
#include "../../../inc/djinterp/tools/bitwisedom/exchange.hpp"  // read_json_sheet,
                                                                // write_export
#include "../../../inc/djinterp/tools/bitwisedom/json.hpp"  // DJsonValue,
                                                            // write_json
#include "../../../inc/djinterp/tools/bitwisedom/persist.hpp"  // load_sheet,
                                                               // save_sheet
#include "../../../inc/djinterp/tools/bitwisedom/rename.hpp"  // rename_row
#include "../../../inc/ui/bitwisedom/elements.hpp"  // register_renderers
#include "./fonts/fonts.hpp"  // the embedded fonts
#include "../../../inc/ui/bitwisedom/settings.hpp"  // find_setting
#include "../../../inc/ui/bitwisedom/theme.hpp"  // apply_style, mono_font
#include "../../../inc/ui/bitwisedom/view.hpp"  // build_ui

namespace bitwisedom
{
namespace gui
{

namespace
{

using uxoxo::event;
using uxoxo::option_set;

/**
 * @brief The local date, as the generator's banner wants it, through dtime's
 *        d_localtime.
 *
 * @return the date as YYYY.MM.DD; 2026.01.01 where the local time cannot be
 *         had.
 */
std::string
today()
{
    const std::time_t now   = std::time(nullptr);
    std::tm           held  = std::tm();
    const std::tm*    local = d_localtime(&now,
                                          &held);

    if (local == nullptr)
    {
        return "2026.01.01";
    }

    char text[48];  // filled before it is read

    std::snprintf(text,
                  sizeof(text),
                  "%04d.%02d.%02d",
                  local->tm_year + 1900,
                  local->tm_mon + 1,
                  local->tm_mday);

    return text;
}

/**
 * @brief The directory part of a path.
 *
 * @param[in] _path  the path; / and \ both separate its parts.
 * @return the directory, with its separator; empty for a path with none.
 */
std::string
directory_of(
    const std::string& _path
)
{
    const std::size_t slash = _path.find_last_of("/\\");

    return (slash == std::string::npos) ? std::string()
                                        : _path.substr(0,
                                                       slash + 1);
}

/**
 * @brief A payload's number, whether it was posted as a long or as a double.
 *
 * @param[in] _payload   the payload.
 * @param[in] _key       the number's key.
 * @param[in] _fallback  what a key not there, or holding neither, gives.
 * @return the number.
 */
double
as_number(
    const option_set&  _payload,
    const std::string& _key,
    double             _fallback
)
{
    const ::djinterp::DOptionValue* const found = _payload.find(_key);

    if (found == nullptr)
    {
        return _fallback;
    }

    if (const long* const whole = std::get_if<long>(found))
    {
        return static_cast<double>(*whole);
    }

    if (const double* const real = std::get_if<double>(found))
    {
        return *real;
    }

    return _fallback;
}

/**
 * @brief The rows the grid and the tree show, in the order they show them: a
 *        row inside a closed group is not one of them.
 *
 * @param[in] _model  the document.
 * @return the rows' ids.
 */
std::vector<int>
visible_order(
    const DModel& _model
)
{
    std::vector<int> out;

    for (const DResolvedRow* each : shown_rows(_model))
    {
        if (each->visible)
        {
            out.push_back(each->id);
        }
    }

    return out;
}

/**
 * @brief The bits one byte covers, by the sheet's byte numbering, held to its
 *        width.
 *
 * @param[in]  _sheet  the sheet.
 * @param[in]  _byte   the byte's number.
 * @param[out] _low    its lowest bit.
 * @param[out] _high   its highest bit.
 */
void
byte_bits(
    const DSheet& _sheet,
    int           _byte,
    int&          _low,
    int&          _high
)
{
    if (_sheet.bytes == DByteOrder::little)
    {
        _low = 8 * _byte;
    }
    else
    {
        _low = _sheet.width - 8 * (_byte + 1);
    }

    _high = _low + 7;
    _low  = std::clamp(_low,
                       0,
                       _sheet.width - 1);
    _high = std::clamp(_high,
                       0,
                       _sheet.width - 1);

    return;
}

/**
 * @brief A number typed for a sheet - an operand, the probe - as the sheet's
 *        bits.
 *
 * @param[in]  _text   the number, as typed.
 * @param[in]  _width  the sheet's width.
 * @param[out] _bits   the bits; a negative number is its two's complement in
 *                     the width.
 * @return `true` if the text is a number.
 */
bool
sheet_number(
    const std::string& _text,
    int                _width,
    DWide&             _bits
)
{
    const DParsedWide parsed = parse_wide(_text);

    if (!parsed.ok)
    {
        return false;
    }

    _bits = ( (parsed.negative) &&
              (is_wide(_width)) )
                ? widen_signed(static_cast<DI64>(parsed.value.low()),
                               _width)
                : parsed.value;

    return true;
}

// DRemembered
//   struct: what the settings file holds of the window - its theme and
// colour scheme, and the user's preferences - apart from the window, which
// ImGui's context may outlive. The layout of the windows is ImGui's own,
// in the same file.
struct DRemembered
{
    int          theme  = 0;
    int          scheme = 0;
    DPreferences prefs;
    bool         read   = false;  // the file said something of it
};

/**
 * @brief What the settings file holds of the window, apart from the window,
 *        which ImGui's context may outlive.
 *
 * @return the record, a function-local static.
 */
DRemembered&
memory()
{
    static DRemembered held;

    return held;
}

/**
 * @brief The settings handler's ReadOpenFn: the entry a section of the window's
 *        own is read into.
 *
 * @param[in,out] _context  ImGui's context; not read.
 * @param[in,out] _handler  the handler; not read.
 * @param[in]     _name     the section's name.
 * @return memory() for the window's section, "window"; `nullptr` for any other,
 *         whose lines ImGui then skips.
 */
void*
ini_open(
    ImGuiContext*         _context,
    ImGuiSettingsHandler* _handler,
    const char*           _name
)
{
    (void)_context;
    (void)_handler;

    return (std::strcmp(_name,
                        "window") == 0) ? &memory() : nullptr;
}

/**
 * @brief The settings handler's ReadLineFn: one line of the window's section,
 *        KEY=VALUE, read into memory(); a line without an = is skipped.
 *
 * @param[in,out] _context  ImGui's context; not read.
 * @param[in,out] _handler  the handler; not read.
 * @param[in,out] _entry    what ini_open gave; not read: it is always memory().
 * @param[in]     _line     the line.
 */
void
ini_line(
    ImGuiContext*         _context,
    ImGuiSettingsHandler* _handler,
    void*                 _entry,
    const char*           _line
)
{
    (void)_context;
    (void)_handler;
    (void)_entry;

    DRemembered&      held = memory();
    const char* const at   = std::strchr(_line,
                                         '=');

    if (at == nullptr)
    {
        return;
    }

    const std::string key(_line,
                          static_cast<std::size_t>(at - _line));
    const std::string value(at + 1);
    const long        number = std::strtol(value.c_str(),
                                           nullptr,
                                           0);

    // within
    //   a small whole number held to [0, _count), or _field as it was.
    auto within = [number](int& _field,
                           int  _count)
    {
        if ( (number >= 0) &&
             (number < _count) )
        {
            _field = static_cast<int>(number);
        }

        return;
    };

    held.read = true;

    if (key == "theme")
    {
        within(held.theme,
               THEME_COUNT);
    }
    else if (key == "scheme")
    {
        within(held.scheme,
               SCHEME_COUNT);
    }
    else if (key == "merged")
    {
        held.prefs.merged = (number != 0);
    }
    else if (key == "add")
    {
        int style = static_cast<int>(held.prefs.add);

        within(style,
               2);
        held.prefs.add = static_cast<DAddStyle>(style);
    }
    else if (key == "add_kind")
    {
        within(held.prefs.add_kind,
               ADD_KINDS);
    }
    else if (key == "new_colour")
    {
        int mode = static_cast<int>(held.prefs.colour);

        within(mode,
               3);
        held.prefs.colour = static_cast<DNewColour>(mode);
    }
    else if (key == "new_rgba")
    {
        held.prefs.colour_rgba =
            static_cast<DRgba>(std::strtoul(value.c_str(),
                                            nullptr,
                                            16));
    }
    else if (key == "restore")
    {
        held.prefs.restore = (number != 0);
    }
    else if ( (key == "settings_file") &&
              (!value.empty()) )
    {
        held.prefs.settings_files.push_back(value);
    }

    return;
}

/**
 * @brief The settings handler's WriteAllFn: the window's section written from
 *        memory() - its theme, scheme and preferences, and each settings file
 *        on the list.
 *
 * @param[in,out] _context  ImGui's context; not read.
 * @param[in,out] _handler  the handler, whose type names the section.
 * @param[in,out] _out      the settings file's text, which the section joins.
 */
void
ini_write(
    ImGuiContext*         _context,
    ImGuiSettingsHandler* _handler,
    ImGuiTextBuffer*      _out
)
{
    (void)_context;

    const DRemembered& held = memory();

    _out->appendf("[%s][window]\n",
                  _handler->TypeName);
    _out->appendf("theme=%d\nscheme=%d\nmerged=%d\nadd=%d\nadd_kind=%d\n"
                  "new_colour=%d\nnew_rgba=%08X\nrestore=%d\n",
                  held.theme,
                  held.scheme,
                  held.prefs.merged ? 1 : 0,
                  static_cast<int>(held.prefs.add),
                  held.prefs.add_kind,
                  static_cast<int>(held.prefs.colour),
                  static_cast<unsigned int>(held.prefs.colour_rgba),
                  held.prefs.restore ? 1 : 0);

    for (const std::string& each : held.prefs.settings_files)
    {
        _out->appendf("settings_file=%s\n",
                      each.c_str());
    }

    _out->append("\n");

    return;
}

/**
 * @brief Keeps the window's theme, scheme and preferences in memory(), to be
 *        written to the settings file.
 *
 * @param[in] _shell  the window.
 */
void
remember(
    const DShellState& _shell
)
{
    memory().theme  = _shell.theme;
    memory().scheme = _shell.scheme;
    memory().prefs  = _shell.prefs;
    memory().read   = true;

    if (ImGui::GetCurrentContext() != nullptr)
    {
        ImGui::MarkIniSettingsDirty();
    }

    return;
}

/**
 * @brief A path's file name, that name without its extension, and the
 *        extension.
 *
 * @param[in]  _path       the path.
 * @param[out] _name       the file name.
 * @param[out] _stem       the name without its extension.
 * @param[out] _extension  the extension, lower-cased, without its dot; empty
 *                         for none.
 */
void
file_parts(
    const std::string& _path,
    std::string&       _name,
    std::string&       _stem,
    std::string&       _extension
)
{
    const std::size_t slash = _path.find_last_of("/\\");

    _name = (slash == std::string::npos) ? _path : _path.substr(slash + 1);

    const std::size_t dot = _name.rfind('.');

    _stem      = (dot == std::string::npos) ? _name : _name.substr(0,
                                                                   dot);
    _extension = (dot == std::string::npos) ? std::string()
                                            : _name.substr(dot + 1);

    for (char& each : _extension)
    {
        each = static_cast<char>(
            std::tolower(static_cast<unsigned char>(each)));
    }

    return;
}

/**
 * @brief A JSON file's name with what says its shape taken off.
 *
 * @param[in] _path  the file's path.
 * @return the stem: uart_cr for uart_cr.bitwisedom.json, uart_cr.bitfield.json
 *         or uart_cr.export.json.
 */
std::string
json_stem(
    const std::string& _path
)
{
    std::string name;
    std::string stem;
    std::string extension;

    file_parts(_path,
               name,
               stem,
               extension);

    for (const char* shape : { ".bitwisedom", ".bitfield", ".export" })
    {
        const std::string tail = shape;

        if ( (stem.size() > tail.size()) &&
             (stem.compare(stem.size() - tail.size(),
                           tail.size(),
                           tail) ==
              0) )
        {
            stem.erase(stem.size() - tail.size());

            break;
        }
    }

    return stem;
}

/**
 * @brief A settings file's text without the lines ImGui would read back
 *        wrongly.
 *
 * @param[in] _text  the file's text.
 * @return the text, those lines left out.
 *
 * A number that is no number - the weight of a table's column, saved before the
 * table had laid itself out, is "nan" - would leave the column no width at all.
 * The column, without its line, takes its default.
 */
std::string
readable(
    const std::string& _text
)
{
    std::string out;
    std::size_t at = 0;

    while (at < _text.size())
    {
        std::size_t end = _text.find('\n',
                                     at);

        if (end == std::string::npos)
        {
            end = _text.size();
        }

        const std::string line   = _text.substr(at,
                                                end - at);
        const std::size_t equals = line.find('=');
        bool              keep   = true;

        if (equals != std::string::npos)
        {
            const char* const value  = line.c_str() + equals + 1;
            char*             stop   = nullptr;
            const double      number = std::strtod(value,
                                                   &stop);

            keep = ( (stop == value) ||
                     (std::isfinite(number)) );
        }

        if (keep)
        {
            out += line;
            out += '\n';
        }

        at = end + 1;
    }

    return out;
}

/**
 * @brief A file's name as the system means it.
 *
 * @param[in] _utf8  the name, in UTF-8.
 * @return the path.
 *
 * Names travel through the window as UTF-8, and a path made from UTF-8 says so,
 * on every platform.
 */
std::filesystem::path
utf8_path(
    const std::string& _utf8
)
{
#if defined(__cpp_char8_t)
    return std::filesystem::path(std::u8string(_utf8.begin(),
                                               _utf8.end()));
#else
    return std::filesystem::u8path(_utf8);
#endif
}

/**
 * @brief A row as the user adds it, in the colour the preferences give new
 *        rows.
 *
 * @param[in] _prefs  the preferences.
 * @return the row: of no colour of its own, its bits drawn plain; the
 *         palette's, each its own, as a row left to the palette is; or the one
 *         colour, every new row alike.
 */
DRow
new_row(
    const DPreferences& _prefs
)
{
    DRow made;

    switch (_prefs.colour)
    {
        case DNewColour::none:
            made.transparent = true;
            break;

        case DNewColour::automatic:
            break;

        case DNewColour::fixed:
            made.colour = _prefs.colour_rgba;
            break;
    }

    return made;
}

/**
 * @brief The window the renderers draw for: the one whose frame registered them
 *        last.
 *
 * @return the window, a function-local static; `nullptr` for none.
 *
 * A second window - a test's, in an ImGui of its own - registers its own, and
 * each frame puts back those of the window it draws.
 */
const void*&
drawing()
{
    static const void* held = nullptr;

    return held;
}

// SESSION_FORMAT / SESSION_VERSION / SESSION_PAUSE
//   constants: what a session file calls itself; the newest version this
// build reads; and how long, in seconds, the window waits after a change
// before it writes the session again - so a drag across the grid writes
// it once, not every frame.
const char* const SESSION_FORMAT  = "bitwisedom.session";
const int         SESSION_VERSION = 1;
const double      SESSION_PAUSE   = 2.0;

// VALUE_FLOOR
//   constant: the narrowest the grid's value column is dragged or fitted
// to. The settings panel may hide it, at 0; a drag may not, since a hidden
// column has no edge to drag it back by.
const float VALUE_FLOOR = 32.0f;

/**
 * @brief A width held to the bounds its setting has, so a drag in the grid and
 *        the settings panel agree on how wide a column may be.
 *
 * @param[in] _path   the setting's path.
 * @param[in] _width  the width.
 * @return the width, held; as it was, where no setting has the path.
 */
float
within_setting(
    const char* _path,
    float       _width
)
{
    const DSetting* found = find_setting(_path);

    if (found == nullptr)
    {
        return _width;
    }

    return std::clamp(_width,
                      static_cast<float>(found->low),
                      static_cast<float>(found->high));
}

}  // anonymous namespace

namespace
{

#if defined(_WIN32)

/**
 * @brief The directory the window keeps what it remembers in.
 *
 * @return the directory; empty where there is nowhere to keep one.
 *
 * On Windows: %APPDATA%\bitwisedom, read wide, so a user name outside the
 * code page still names the folder; empty when APPDATA is not set.
 */
std::filesystem::path
config_root()
{
    const wchar_t* const appdata = _wgetenv(L"APPDATA");

    // nowhere to keep anything
    if ( (appdata == nullptr) ||
         (appdata[0] == L'\0') )
    {
        return std::filesystem::path();
    }

    return std::filesystem::path(appdata) / "bitwisedom";
}

/**
 * @brief A wide string as UTF-8.
 *
 * @param[in] _wide  the string.
 * @return the string in UTF-8; empty when it is empty, or cannot be
 *         converted.
 */
std::string
utf8_text(
    const std::wstring& _wide
)
{
    // nothing to convert
    if (_wide.empty())
    {
        return std::string();
    }

    const int   size =
        WideCharToMultiByte(CP_UTF8,
                            0,
                            _wide.c_str(),
                            static_cast<int>(_wide.size()),
                            nullptr,
                            0,
                            nullptr,
                            nullptr);
    std::string out(static_cast<std::size_t>(std::max(size,
                                                      0)),
                    '\0');

    // a size of 0 is a failure, with nothing to write
    if (size > 0)
    {
        (void)WideCharToMultiByte(CP_UTF8,
                                  0,
                                  _wide.c_str(),
                                  static_cast<int>(_wide.size()),
                                  &out[0],
                                  size,
                                  nullptr,
                                  nullptr);
    }

    return out;
}

/**
 * @brief A Browse... button beside the item before it, for one sheet,
 *        bitfield or header.
 *
 * @param[in,out] _path  the path, which the file chosen replaces.
 *
 * On Windows: Explorer's picker, whose path, absolute and in UTF-8,
 * replaces _path's; a picker cancelled leaves it as it was.
 */
void
browse_sheet(
    std::string& _path
)
{
    ImGui::SameLine();

    // not pressed this frame
    if (!ImGui::Button("Browse..."))
    {
        return;
    }

    std::vector<wchar_t> name(32768,
                              L'\0');
    OPENFILENAMEW        chooser{};

    chooser.lStructSize = sizeof(chooser);
    chooser.hwndOwner   = GetActiveWindow();
    chooser.lpstrFilter = L"Sheets, bitfields and headers\0"
                          L"*.json;*.h;*.hpp;*.hh;*.hxx\0"
                          L"All files\0*.*\0\0";
    chooser.lpstrFile   = name.data();
    chooser.nMaxFile    = static_cast<DWORD>(name.size());
    chooser.Flags       = OFN_EXPLORER       |
                          OFN_FILEMUSTEXIST  |
                          OFN_PATHMUSTEXIST;

    // the file chosen, if the picker was not cancelled
    if (GetOpenFileNameW(&chooser))
    {
        _path = utf8_text(std::wstring(name.data()));
    }

    return;
}

/**
 * @brief A Browse files... button, for definition files.
 *
 * @param[in,out] _paths  the paths, one a line, which the files chosen
 *                        join.
 *
 * On Windows: Explorer's picker, which takes several files at once, whose
 * paths, absolute and in UTF-8, join _paths. The picker's buffer holds the
 * folder, then each file's name after it, every one ending in a 0, and a
 * second 0 after the last; one file chosen is the folder's entry alone, as
 * a full path.
 */
void
browse_definitions(
    std::string& _paths
)
{
    // not pressed this frame
    if (!ImGui::Button("Browse files..."))
    {
        return;
    }

    std::vector<wchar_t> names(32768,
                               L'\0');
    OPENFILENAMEW        chooser{};

    chooser.lStructSize = sizeof(chooser);
    chooser.hwndOwner   = GetActiveWindow();
    chooser.lpstrFilter =
        L"C/C++ sources\0*.h;*.hpp;*.hh;*.hxx;*.c;*.cpp;*.inl\0"
        L"All files\0*.*\0\0";
    chooser.lpstrFile   = names.data();
    chooser.nMaxFile    = static_cast<DWORD>(names.size());
    chooser.Flags       = OFN_EXPLORER          |
                          OFN_ALLOWMULTISELECT  |
                          OFN_FILEMUSTEXIST     |
                          OFN_PATHMUSTEXIST;

    // cancelled: nothing to add
    if (!GetOpenFileNameW(&chooser))
    {
        return;
    }

    const wchar_t*     cursor = names.data();
    const std::wstring directory(cursor);

    cursor += directory.size() + 1;

    // a path the field already holds keeps its own line
    if ( (!_paths.empty()) &&
         (_paths.back() != '\n') )
    {
        _paths += '\n';
    }

    // one file: its full path
    if (*cursor == L'\0')
    {
        _paths += utf8_text(directory) + "\n";

        return;
    }

    // each file's name, after the folder
    while (*cursor != L'\0')
    {
        const std::wstring file(cursor);

        _paths += utf8_text(directory + L"\\" + file) + "\n";
        cursor += file.size() + 1;
    }

    return;
}

#else

/**
 * @brief The directory the window keeps what it remembers in.
 *
 * @return the directory; empty where there is nowhere to keep one.
 *
 * Beyond Windows: $XDG_CONFIG_HOME/bitwisedom, or ~/.config/bitwisedom; empty
 * when neither variable is set.
 */
std::filesystem::path
config_root()
{
    const char* const config = std::getenv("XDG_CONFIG_HOME");
    const char* const home   = std::getenv("HOME");

    // the XDG directory, where one is named
    if ( (config != nullptr) &&
         (config[0] != '\0') )
    {
        return std::filesystem::path(config) / "bitwisedom";
    }

    // the home directory's .config
    if ( (home != nullptr) &&
         (home[0] != '\0') )
    {
        return std::filesystem::path(home) / ".config" / "bitwisedom";
    }

    return std::filesystem::path();
}

/**
 * @brief A Browse... button beside the item before it, for one sheet, bitfield
 *        or header.
 *
 * @param[in,out] _path  the path, which the file chosen replaces.
 *
 * Nothing, beyond Windows: a path is typed.
 */
void
browse_sheet(
    std::string& _path
)
{
    (void)_path;

    return;
}

/**
 * @brief A Browse files... button, for definition files.
 *
 * @param[in,out] _paths  the paths, one a line, which the files chosen join.
 *
 * Nothing, beyond Windows: paths are typed.
 */
void
browse_definitions(
    std::string& _paths
)
{
    (void)_paths;

    return;
}

#endif  // _WIN32

/**
 * @brief Reads the definition files a list of paths names.
 *
 * @param[in]     _paths   the paths, one a line, each trimmed of spaces and
 *                         quotes; an empty line names none.
 * @param[in,out] _errors  each path that could not be read, and why, a line
 *                         each, joins it.
 * @return each file read, whole, in the order named.
 */
std::vector<DDefinitionSource>
read_definitions(
    const std::string& _paths,
    std::string&       _errors
)
{
    std::vector<DDefinitionSource> files;
    std::size_t                    begin = 0;

    // each line, a path
    while (begin < _paths.size())
    {
        const std::size_t finish = _paths.find('\n',
                                                begin);
        std::string       path   = _paths.substr(begin,
                                                 finish - begin);

        begin = (finish == std::string::npos) ? _paths.size()
                                              : finish + 1;

        const std::size_t start = path.find_first_not_of(" \t\r\n\"");
        const std::size_t last  = path.find_last_not_of(" \t\r\n\"");

        // a line of nothing but spaces and quotes names no file
        if (start == std::string::npos)
        {
            continue;
        }

        path = path.substr(start,
                           last - start + 1);

        std::string body;
        std::string error;

        // the file's text, or why it could not be read
        if (read_file(path,
                      body,
                      error))
        {
            files.push_back(DDefinitionSource{ path, body, false });
        }
        else
        {
            _errors += path + ": " + error + "\n";
        }
    }

    return files;
}

/**
 * @brief A file in the directory the window keeps what it remembers in, the
 *        directory made if it is not there.
 *
 * @param[in] _name  the file's name.
 * @return its path, in UTF-8, which is how ImGui and read_file open a file by
 *         name; empty when there is nowhere to keep one.
 */
std::string
config_file(
    const char* _name
)
{
    namespace fs = std::filesystem;

    const fs::path where = config_root();

    // nowhere to keep one
    if (where.empty())
    {
        return std::string();
    }

    std::error_code failed;

    fs::create_directories(where,
                           failed);

    // the directory could not be made
    if (failed)
    {
        return std::string();
    }

    const auto named = (where / _name).u8string();

    return std::string(named.begin(),
                       named.end());
}

/**
 * @brief A file put first on a list of files, and nowhere else on it.
 *
 * @param[in,out] _files  the list.
 * @param[in]     _path   the file.
 */
void
keep_first(
    std::vector<std::string>& _files,
    const std::string&        _path
)
{
    _files.erase(std::remove(_files.begin(),
                             _files.end(),
                             _path),
                 _files.end());
    _files.insert(_files.begin(),
                  _path);

    return;
}

/**
 * @brief A row of a sheet's taken into a list, once, as long as it is there.
 *
 * @param[in]     _sheet    the sheet.
 * @param[in]     _id       the row's id.
 * @param[in,out] _covered  the list.
 */
void
take_row(
    const DSheet&     _sheet,
    long              _id,
    std::vector<int>& _covered
)
{
    const int id = static_cast<int>(_id);

    if ( (id > 0)                   &&
         (find_row(_sheet,
                   id) != nullptr)  &&
         (std::find(_covered.begin(),
                    _covered.end(),
                    id) ==
          _covered.end()) )
    {
        _covered.push_back(id);
    }

    return;
}

/**
 * @brief The rows of a sheet's a range of the grid covers: as the cursor's
 *        move lists them, in "rows", in the order the grid shows them; or
 *        its corners'.
 *
 * @param[in] _sheet    the sheet.
 * @param[in] _payload  the move.
 * @param[in] _from     the range's first corner's row.
 * @param[in] _to       its other corner's.
 * @return the rows, each once.
 */
std::vector<int>
covered_rows(
    const DSheet&     _sheet,
    const option_set& _payload,
    int               _from,
    int               _to
)
{
    const std::string listed = _payload.as_string("rows",
                                                  "");
    std::vector<int>  covered;
    std::size_t       at     = 0;

    // its corners'
    if (!_payload.has("rows"))
    {
        take_row(_sheet,
                 _from,
                 covered);
        take_row(_sheet,
                 _to,
                 covered);

        return covered;
    }

    while (at < listed.size())
    {
        std::size_t end = listed.find(',',
                                      at);

        if (end == std::string::npos)
        {
            end = listed.size();
        }

        take_row(_sheet,
                 std::strtol(listed.substr(at,
                                           end - at).c_str(),
                             nullptr,
                             10),
                 covered);
        at = end + 1;
    }

    return covered;
}

/**
 * @brief A row in the making, made another kind: what the kind starts with,
 *        its name, notes and colour kept. A field's value starts in the range
 *        it goes into, else the sheet's last range; an expression, as 0; a
 *        macro, as (x) of x.
 *
 * @param[in] _fresh   a new row, as the preferences make one.
 * @param[in] _draft   the row in the making.
 * @param[in] _chosen  the kind, by NODE_KINDS' index; the last, a group.
 * @param[in] _sheet   the sheet.
 * @param[in] _parent  the group or range it goes into; 0, the sheet's rows.
 * @return the row.
 */
DRow
node_of_kind(
    DRow          _fresh,
    const DRow&   _draft,
    long          _chosen,
    const DSheet& _sheet,
    int           _parent
)
{
    DRow made = std::move(_fresh);

    made.name        = _draft.name;
    made.short_name  = _draft.short_name;
    made.note        = _draft.note;
    made.colour      = _draft.colour;
    made.transparent = _draft.transparent;

    // a group
    if (_chosen == NODE_KIND_COUNT - 1)
    {
        made.kind = DRowKind::group;

        return made;
    }

    made.def = static_cast<DDefKind>(_chosen);

    if (made.def == DDefKind::field_value)
    {
        const std::vector<int> ranges = range_choices(_sheet);
        const DRow*            holder = find_row(_sheet,
                                                 _parent);

        made.field = ( (holder != nullptr)                 &&
                       (holder->kind == DRowKind::symbol)  &&
                       (holder->def == DDefKind::range) )
                         ? holder->id
                         : (ranges.empty() ? 0 : ranges.back());
    }
    else if (made.def == DDefKind::expression)
    {
        made.expr = "0";
    }
    else if (made.def == DDefKind::macro)
    {
        made.params = "x";
        made.body   = "(x)";
    }

    return made;
}

/**
 * @brief The ids a list names, each a whole number, commas between them; an
 *        empty item, left out.
 *
 * @param[in] _text  the list.
 * @return the ids, in order.
 */
std::vector<int>
listed_ids(
    const std::string& _text
)
{
    std::vector<int> rows;
    std::size_t      at = 0;

    while (at < _text.size())
    {
        const std::size_t comma = _text.find(',',
                                             at);
        const std::string each  = _text.substr(at,
                                               comma - at);

        if (!each.empty())
        {
            rows.push_back(static_cast<int>(parse_integer(each).value));
        }

        at = (comma == std::string::npos) ? _text.size() : comma + 1;
    }

    return rows;
}

/**
 * @brief One of a column segment's fields written: its name, its low and high
 *        bits, whether it is collapsed, or its colour, from "r", "g", "b" and
 *        "a"; another name, nothing.
 *
 * @param[in,out] _segment  the segment.
 * @param[in]     _field    the field's name.
 * @param[in]     _payload  the value, in "value" but for the colour.
 */
void
write_segment_field(
    DColumnSegment&    _segment,
    const std::string& _field,
    const option_set&  _payload
)
{
    if (_field == "name")
    {
        _segment.name = _payload.as_string("value",
                                           _segment.name);
    }
    else if (_field == "lsb")
    {
        _segment.lsb = static_cast<int>(_payload.as_long("value",
                                                         _segment.lsb));
    }
    else if (_field == "msb")
    {
        _segment.msb = static_cast<int>(_payload.as_long("value",
                                                         _segment.msb));
    }
    else if (_field == "collapsed")
    {
        _segment.collapsed = _payload.as_bool("value",
                                              _segment.collapsed);
    }
    else if (_field == "colour")
    {
        _segment.colour =
            make_rgba(static_cast<float>(_payload.as_double("r",
                                                            1.0)),
                      static_cast<float>(_payload.as_double("g",
                                                            1.0)),
                      static_cast<float>(_payload.as_double("b",
                                                            1.0)),
                      static_cast<float>(_payload.as_double("a",
                                                            1.0)));
    }

    return;
}

/**
 * @brief A new macro template: over an array, on a wide sheet, reading it;
 *        else masking x by the row.
 *
 * @param[in] _wide  whether the sheet is wide.
 * @return the template.
 */
DMacroTemplate
new_template(
    bool _wide
)
{
    DMacroTemplate made;

    made.applies = applies_bit(DDefKind::range);
    made.name    = "{NAME}_MACRO";

    // a wide sheet's, over an array
    if (_wide)
    {
        made.wide   = true;
        made.params = "a";
        made.body   = "({GET})";
        made.note   = "{LOCAL}, read from the array a";
    }
    else
    {
        made.params = "x";
        made.body   = "((x) & {NAME})";
        made.note   = "x masked by {LOCAL}";
    }

    return made;
}

/**
 * @brief A sheet's macro templates of its own kind, wide or not, put back as
 *        they are by default; the other kind's stay as they are.
 *
 * @param[in,out] _sheet  the sheet.
 */
void
default_kind(
    DSheet& _sheet
)
{
    const bool                  wide = is_wide(_sheet.width);
    std::vector<DMacroTemplate> kept;

    for (const DMacroTemplate& each : _sheet.gen.templates)
    {
        // the other kind's
        if (each.wide != wide)
        {
            kept.push_back(each);
        }
    }

    for (const DMacroTemplate& each :
         (wide ? default_wide_templates() : default_templates()))
    {
        kept.push_back(each);
    }

    _sheet.gen.templates = std::move(kept);

    return;
}

/**
 * @brief One of a macro template's fields written: whether it is enabled, its
 *        name, parameters, body or note, or - "applies.N" - whether it applies
 *        to kind N; another name, nothing.
 *
 * @param[in,out] _made     the template.
 * @param[in]     _field    the field's name.
 * @param[in]     _payload  the value, in "value".
 */
void
write_template_field(
    DMacroTemplate&    _made,
    const std::string& _field,
    const option_set&  _payload
)
{
    if (_field == "enabled")
    {
        _made.enabled = _payload.as_bool("value",
                                         _made.enabled);
    }
    else if (_field == "name")
    {
        _made.name = _payload.as_string("value",
                                        _made.name);
    }
    else if (_field == "params")
    {
        _made.params = _payload.as_string("value",
                                          _made.params);
    }
    else if (_field == "body")
    {
        _made.body = _payload.as_string("value",
                                        _made.body);
    }
    else if (_field == "note")
    {
        _made.note = _payload.as_string("value",
                                        _made.note);
    }
    else if (_field.compare(0,
                            8,
                            "applies.") == 0)
    {
        const int  bit =
            1 << static_cast<int>(parse_integer(_field.substr(8)).value & 7u);
        const bool on  = _payload.as_bool("value",
                                          false);

        _made.applies = on ? (_made.applies | bit)
                           : (_made.applies & ~bit);
    }

    return;
}

// DChordAction
//   struct: a key chord, and the action it posts.
struct DChordAction
{
    ImGuiKeyChord keys;
    const char*   action;
};

// CHORDS
//   constant: the window's own key chords, and the actions they post, as their
// menu items post them.
const DChordAction CHORDS[] = {
    { ImGuiMod_Ctrl | ImGuiKey_Z, "edit.undo" },
    { ImGuiMod_Ctrl | ImGuiKey_Y, "edit.redo" },
    { ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z, "edit.redo" },
    { ImGuiMod_Ctrl | ImGuiKey_S, "file.save" },
    { ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, "file.save_as" },
    { ImGuiMod_Ctrl | ImGuiKey_O, "file.open" },
    { ImGuiMod_Ctrl | ImGuiKey_E, "file.export" },
    { ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_E, "file.export_everything" },
    { ImGuiMod_Ctrl | ImGuiKey_D, "edit.duplicate" },
    { ImGuiKey_Delete, "edit.delete" },
    { ImGuiMod_Ctrl | ImGuiKey_G, "edit.add_group" },
    { ImGuiMod_Ctrl | ImGuiKey_B, "edit.add_bit" },
    { ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_A, "node.open" },
    { ImGuiMod_Alt | ImGuiKey_UpArrow, "edit.move_up" },
    { ImGuiMod_Alt | ImGuiKey_DownArrow, "edit.move_down" },
    { ImGuiMod_Ctrl | ImGuiKey_J, "panel.toggle" },

    // the documents and the window around them: a new sheet, the one in
    // front closed, the window in front zoomed as a browser's page is, the
    // Options, and the workspace beside this one
    { ImGuiMod_Ctrl | ImGuiKey_N, "file.new" },
    { ImGuiMod_Ctrl | ImGuiKey_W, "doc.close" },
    { ImGuiMod_Ctrl | ImGuiKey_Equal, "view.zoom_in" },
    { ImGuiMod_Ctrl | ImGuiKey_Minus, "view.zoom_out" },
    { ImGuiMod_Ctrl | ImGuiKey_0, "view.zoom_reset" },
    { ImGuiMod_Ctrl | ImGuiKey_Comma, "options.open" },
    { ImGuiMod_Ctrl | ImGuiMod_Alt | ImGuiKey_RightArrow, "workspace.next" },
    { ImGuiMod_Ctrl | ImGuiMod_Alt | ImGuiKey_LeftArrow, "workspace.previous" },

    // every group opened or closed: Ctrl+Shift with the main keyboard's
    // plus or minus, or Ctrl with the keypad's
    { ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Equal, "tree.open_all" },
    { ImGuiMod_Ctrl | ImGuiKey_KeypadAdd, "tree.open_all" },
    { ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Minus, "tree.close_all" },
    { ImGuiMod_Ctrl | ImGuiKey_KeypadSubtract, "tree.close_all" }
};

/**
 * @brief Ids as a JSON array.
 *
 * @param[in] _ids  the ids.
 * @return the array.
 */
DJsonValue
ids_value(
    const std::vector<int>& _ids
)
{
    DJsonValue out = DJsonValue::array();

    for (int each : _ids)
    {
        out.push(DJsonValue::number(each));
    }

    return out;
}

/**
 * @brief A workspace as the session file keeps it: its id and name, its
 *        documents and the one in front, its tool windows open and those put
 *        away, and the windows whose tabs are pinned, by their keys.
 *
 * @param[in] _space  the workspace.
 * @return the object.
 */
DJsonValue
workspace_value(
    const DWorkspace& _space
)
{
    DJsonValue one    = DJsonValue::object();
    DJsonValue tools  = DJsonValue::array();
    DJsonValue stowed = DJsonValue::array();
    DJsonValue pinned = DJsonValue::array();

    for (int i = 0; i < TOOL_COUNT; ++i)
    {
        // a tool window open in it
        if (_space.tools[static_cast<std::size_t>(i)])
        {
            tools.push(DJsonValue::string(tool_key(static_cast<DTool>(i))));
        }
    }

    for (int i : _space.stowed)
    {
        stowed.push(DJsonValue::string(tool_key(static_cast<DTool>(i))));
    }

    for (const std::string& key : _space.pinned)
    {
        pinned.push(DJsonValue::string(key));
    }

    one.set("id",
            DJsonValue::number(_space.id));
    one.set("name",
            DJsonValue::string(_space.name));
    one.set("documents",
            ids_value(_space.documents));
    one.set("active",
            DJsonValue::number(_space.active));
    one.set("tools",
            std::move(tools));
    one.set("stowed",
            std::move(stowed));
    one.set("pinned",
            std::move(pinned));

    return one;
}

/**
 * @brief A document as the session file keeps it: its id; where it is kept,
 *        and whether it is changed, as it was made, or an example browsed;
 *        what is selected in it; its operation; and its sheet.
 *
 * @param[in] _doc  the document.
 * @return the object.
 */
DJsonValue
document_value(
    const DModel& _doc
)
{
    const DUiState& ui  = _doc.ui;
    DJsonValue      one = DJsonValue::object();

    one.set("id",
            DJsonValue::number(_doc.id));
    one.set("path",
            DJsonValue::string(ui.path));
    one.set("file",
            DJsonValue::string(ui.file));
    one.set("dirty",
            DJsonValue::boolean(ui.dirty));
    one.set("pristine",
            DJsonValue::boolean(ui.pristine));
    one.set("browsing",
            DJsonValue::boolean(ui.browsing));
    one.set("selection",
            ids_value(ui.selection));
    one.set("anchor",
            DJsonValue::number(ui.anchor));
    one.set("op",
            DJsonValue::number(ui.op));
    one.set("operand",
            DJsonValue::string(ui.operand));
    one.set("op_probe",
            DJsonValue::boolean(ui.op_probe));
    one.set("op_preview",
            DJsonValue::boolean(ui.op_preview));
    one.set("sheet",
            sheet_object(_doc.doc));

    return one;
}

/**
 * @brief A member's whole number.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's name.
 * @param[in] _fallback  what an absent member is.
 * @return the number, or `_fallback`.
 */
DI64
member_whole(
    const DJsonValue& _object,
    const char*       _key,
    DI64              _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return (found != nullptr) ? found->as_int(_fallback) : _fallback;
}

/**
 * @brief A member's flag.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's name.
 * @param[in] _fallback  what an absent member is.
 * @return the flag, or `_fallback`.
 */
bool
member_truth(
    const DJsonValue& _object,
    const char*       _key,
    bool              _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return (found != nullptr) ? found->as_bool(_fallback) : _fallback;
}

/**
 * @brief A member's text.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's name.
 * @param[in] _fallback  what an absent member is.
 * @return the text, or `_fallback`.
 */
std::string
member_words(
    const DJsonValue&  _object,
    const char*        _key,
    const std::string& _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return (found != nullptr) ? found->as_string(_fallback) : _fallback;
}

/**
 * @brief A member's array of whole numbers.
 *
 * @param[in] _object  the object.
 * @param[in] _key     the member's name.
 * @return the numbers; none, for an absent member or one not an array.
 */
std::vector<int>
member_ids(
    const DJsonValue& _object,
    const char*       _key
)
{
    std::vector<int>  out;
    const DJsonValue* found = _object.find(_key);

    if ( (found != nullptr) &&
         (found->type == DJsonType::array) )
    {
        for (const DJsonValue& each : found->items)
        {
            out.push_back(static_cast<int>(each.as_int(0)));
        }
    }

    return out;
}

/**
 * @brief A member's tool windows, by their keys.
 *
 * @param[in] _object  the object.
 * @param[in] _key     the member's name.
 * @return the tool windows; a key no tool window has, left out.
 */
std::vector<int>
member_tools(
    const DJsonValue& _object,
    const char*       _key
)
{
    std::vector<int>  out;
    const DJsonValue* found = _object.find(_key);

    // absent, or not an array
    if ( (found == nullptr) ||
         (found->type != DJsonType::array) )
    {
        return out;
    }

    for (const DJsonValue& name : found->items)
    {
        for (int i = 0; i < TOOL_COUNT; ++i)
        {
            if (name.as_string("") ==
                tool_key(static_cast<DTool>(i)))
            {
                out.push_back(i);
            }
        }
    }

    return out;
}

/**
 * @brief A document as the session file kept it: its sheet with its unsaved
 *        changes, where it is kept, what is selected in it, and its
 *        operation - a sheet saved and unchanged since read again from its
 *        file, which may have changed while the window was closed.
 *
 * @param[in] _each  the document's object.
 * @param[in] _made  the documents read before it.
 * @return the document; `nullptr` for one with no id of its own, or no sheet
 *         to read.
 */
std::unique_ptr<DModel>
read_document(
    const DJsonValue&                           _each,
    const std::vector<std::unique_ptr<DModel>>& _made
)
{
    std::unique_ptr<DModel> one  = std::make_unique<DModel>();
    const DJsonValue* const kept = _each.find("sheet");
    DUiState&               ui   = one->ui;
    std::string             error;

    one->id    = static_cast<int>(member_whole(_each,
                                               "id",
                                               0));
    one->today = today();

    const bool taken =
        std::any_of(_made.begin(),
                    _made.end(),
                    [&one](const std::unique_ptr<DModel>& _other)
                    {
                        return (_other->id == one->id);
                    });

    if ( (one->id <= 0)     ||
         (taken)            ||
         (kept == nullptr)  ||
         (!sheet_from_object(*kept,
                             one->doc,
                             error)) )
    {
        return nullptr;
    }

    ui.path       = member_words(_each,
                                 "path",
                                 ui.path);
    ui.file       = member_words(_each,
                                 "file",
                                 ui.path);
    ui.dirty      = member_truth(_each,
                                 "dirty",
                                 false);
    ui.pristine   = member_truth(_each,
                                 "pristine",
                                 false);
    ui.browsing   = member_truth(_each,
                                 "browsing",
                                 false);
    ui.selection  = member_ids(_each,
                               "selection");
    ui.anchor     = static_cast<int>(member_whole(_each,
                                                  "anchor",
                                                  0));
    ui.op         = static_cast<int>(std::clamp<DI64>(member_whole(_each,
                                                                   "op",
                                                                   0),
                                                      0,
                                                      OP_COUNT - 1));
    ui.operand    = member_words(_each,
                                 "operand",
                                 ui.operand);
    ui.op_probe   = member_truth(_each,
                                 "op_probe",
                                 false);
    ui.op_preview = member_truth(_each,
                                 "op_preview",
                                 true);

    // a sheet saved, and unchanged since, is its file's
    if ( (!ui.dirty)     &&
         (!ui.browsing)  &&
         (!ui.file.empty()) )
    {
        std::string body;
        DSheet      read;

        if ( (read_file(ui.file,
                        body,
                        error)) &&
             (load_sheet(body,
                         read,
                         error)) )
        {
            one->doc = std::move(read);
        }
    }

    return one;
}

/**
 * @brief A workspace's documents, as the session file kept them: each one
 *        that was read, and is no other workspace's; and the one in front,
 *        else its last.
 *
 * @param[in]     _each     the workspace's object.
 * @param[in]     _made     the documents read.
 * @param[in,out] _claimed  the documents the workspaces before it took;
 *                          then this one's too.
 * @param[in,out] _one      the workspace, given them.
 */
void
claim_documents(
    const DJsonValue&                           _each,
    const std::vector<std::unique_ptr<DModel>>& _made,
    std::vector<int>&                           _claimed,
    DWorkspace&                                 _one
)
{
    for (int id : member_ids(_each,
                             "documents"))
    {
        const bool read =
            std::any_of(_made.begin(),
                        _made.end(),
                        [id](const std::unique_ptr<DModel>& _doc)
                        {
                            return (_doc->id == id);
                        });

        // read, and no other's
        if ( (read) &&
             (std::find(_claimed.begin(),
                        _claimed.end(),
                        id) ==
              _claimed.end()) )
        {
            _one.documents.push_back(id);
            _claimed.push_back(id);
        }
    }

    _one.active = static_cast<int>(member_whole(_each,
                                                "active",
                                                0));

    // the one in front, not among them: its last
    if (std::find(_one.documents.begin(),
                  _one.documents.end(),
                  _one.active) == _one.documents.end())
    {
        _one.active = _one.documents.empty() ? 0 : _one.documents.back();
    }

    return;
}

/**
 * @brief A workspace as the session file kept it: its id and name, its
 *        documents, its tool windows open and those put away, and the
 *        windows whose tabs are pinned.
 *
 * @param[in]     _each     the workspace's object.
 * @param[in]     _laid     the workspaces read before it.
 * @param[in]     _made     the documents read.
 * @param[in,out] _claimed  the documents the workspaces before it took.
 * @param[out]    _one      receives the workspace.
 * @return `true` if it was read; `false` for one with no id of its own.
 */
bool
read_workspace(
    const DJsonValue&                           _each,
    const std::vector<DWorkspace>&              _laid,
    const std::vector<std::unique_ptr<DModel>>& _made,
    std::vector<int>&                           _claimed,
    DWorkspace&                                 _one
)
{
    _one.id   = static_cast<int>(member_whole(_each,
                                              "id",
                                              0));
    _one.name = member_words(_each,
                             "name",
                             std::string());

    const bool taken = std::any_of(_laid.begin(),
                                   _laid.end(),
                                   [&_one](const DWorkspace& _other)
                                   {
                                       return (_other.id == _one.id);
                                   });

    if ( (_one.id <= 0) ||
         (taken) )
    {
        return false;
    }

    // no name: its number
    if (_one.name.empty())
    {
        _one.name = "Workspace " + format_dec(static_cast<DU64>(_one.id));
    }

    claim_documents(_each,
                    _made,
                    _claimed,
                    _one);

    for (int i : member_tools(_each,
                              "tools"))
    {
        _one.tools[static_cast<std::size_t>(i)] = true;
    }

    _one.stowed = member_tools(_each,
                               "stowed");

    // the windows whose tabs are pinned, by their keys
    const DJsonValue* held = _each.find("pinned");

    if ( (held != nullptr) &&
         (held->type == DJsonType::array) )
    {
        for (const DJsonValue& name : held->items)
        {
            const std::string key = name.as_string("");

            if (!key.empty())
            {
                _one.pinned.push_back(key);
            }
        }
    }

    return true;
}

/**
 * @brief The session file read, when it is one.
 *
 * @param[in]  _path  the file.
 * @param[out] _root  receives its object.
 * @return `true` if it was read, and is an object of the session's format.
 */
bool
read_session_file(
    const std::string& _path,
    DJsonValue&        _root
)
{
    std::string text;
    std::string error;

    return ( (read_file(_path,
                        text,
                        error))                 &&
             (parse_json(text,
                         _root,
                         error))                &&
             (_root.type == DJsonType::object)  &&
             (_root.find("format") != nullptr)  &&
             (_root.find("format")->as_string("") == SESSION_FORMAT) );
}

/**
 * @brief The documents, as the session file kept them.
 *
 * @param[in] _sheets  the documents' array.
 * @return each one read.
 */
std::vector<std::unique_ptr<DModel>>
read_documents(
    const DJsonValue& _sheets
)
{
    std::vector<std::unique_ptr<DModel>> made;

    for (const DJsonValue& each : _sheets.items)
    {
        std::unique_ptr<DModel> one = read_document(each,
                                                    made);

        if (one != nullptr)
        {
            made.push_back(std::move(one));
        }
    }

    return made;
}

/**
 * @brief The workspaces, as the session file kept them; a document no
 *        workspace claims goes to the first.
 *
 * @param[in] _spaces  the workspaces' array.
 * @param[in] _made    the documents read.
 * @return each one read.
 */
std::vector<DWorkspace>
read_workspaces(
    const DJsonValue&                           _spaces,
    const std::vector<std::unique_ptr<DModel>>& _made
)
{
    std::vector<DWorkspace> laid;
    std::vector<int>        claimed;

    for (const DJsonValue& each : _spaces.items)
    {
        DWorkspace one;

        if (read_workspace(each,
                           laid,
                           _made,
                           claimed,
                           one))
        {
            laid.push_back(std::move(one));
        }
    }

    // none read
    if (laid.empty())
    {
        return laid;
    }

    for (const std::unique_ptr<DModel>& each : _made)
    {
        // claimed by none
        if (std::find(claimed.begin(),
                      claimed.end(),
                      each->id) ==
            claimed.end())
        {
            laid.front().documents.push_back(each->id);
        }
    }

    return laid;
}

/**
 * @brief Each window's zoom, as the session file kept it; a zoom out of the
 *        range a window takes, left out.
 *
 * @param[in]  _root  the session's object.
 * @param[out] _zoom  given each window's zoom, by its key.
 */
void
read_zooms(
    const DJsonValue&             _root,
    std::map<std::string, float>& _zoom
)
{
    const DJsonValue* zooms = _root.find("zoom");

    // none kept
    if ( (zooms == nullptr) ||
         (zooms->type != DJsonType::object) )
    {
        return;
    }

    for (const DJsonMember& each : zooms->members)
    {
        const float level = static_cast<float>(each.value.as_real(1.0));

        if ( (level >= ZOOM_LEAST) &&
             (level <= ZOOM_MOST) )
        {
            _zoom[each.key] = level;
        }
    }

    return;
}

}  // anonymous namespace

/*
preferences_path
  In the folder config_file makes: bitwisedom.ini, which ImGui reads and writes
itself.
*/
std::string
preferences_path()
{
    return config_file("bitwisedom.ini");
}

/*
session_path
  Beside the settings file: session.json.
*/
std::string
session_path()
{
    return config_file("session.json");
}

// --------------------------------------------------------------- utilities

const char* const NODE_KINDS[NODE_KIND_COUNT] = {
    "Bit", "Range", "Value in a range", "Literal", "Expression", "Macro",
    "Group" };

/*
op_targets
  The selection itself, copied: an operation acts on every selected row.
*/
std::vector<int>
op_targets(
    const DModel& _model
)
{
    return _model.ui.selection;
}

// ------------------------------------------------------------------- the app

/*
DApp::DApp
  Docking is turned on, and the window's own section of ImGui's settings file
registered once, only while there is a context. The settings file is read before
the first frame, so the window's theme, scheme and preferences are in place when
it is first drawn; a settings file on the list that is no longer where it was is
dropped from it. The renderers find their document, and the console its actions,
through lambdas over this window. The session, where there is one, is restored;
otherwise an example is shown.
*/
DApp::DApp(
    std::string _preferences,
    std::string _session
)
    : m_preferences(std::move(_preferences)),
      m_session(std::move(_session))
{
    // windows dock as Visual Studio's do: dragged by their tabs onto
    // another window's, or to an edge of one
    if (ImGui::GetCurrentContext() != nullptr)
    {
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    }

    // the window's own section of ImGui's settings file, beside the
    // layout of its windows and the tables' columns
    if ( (ImGui::GetCurrentContext() != nullptr) &&
         (ImGui::FindSettingsHandler("bitwisedom") == nullptr) )
    {
        ImGuiSettingsHandler handler;
        handler.TypeName   = "bitwisedom";
        handler.TypeHash   = ImHashStr("bitwisedom");
        handler.ReadOpenFn = ini_open;
        handler.ReadLineFn = ini_line;
        handler.WriteAllFn = ini_write;
        ImGui::AddSettingsHandler(&handler);
    }

    // the settings file, read before the first frame: ImGui's windows and
    // tables, and the window's own through the handler above
    std::string text;
    std::string error;

    if ( (!m_preferences.empty())                 &&
         (ImGui::GetCurrentContext() != nullptr)  &&
         (read_file(m_preferences,
                    text,
                    error)) )
    {
        const std::string kept = readable(text);

        ImGui::LoadIniSettingsFromMemory(kept.c_str(),
                                         kept.size());
    }

    // what the settings file remembered of the window: its theme, its
    // scheme and the user's preferences - the settings files on the list
    // only while they are where they were
    if (memory().read)
    {
        namespace fs = std::filesystem;

        m_shell.theme  = memory().theme;
        m_shell.scheme = memory().scheme;
        m_shell.prefs  = memory().prefs;

        std::vector<std::string>& files = m_shell.prefs.settings_files;
        std::error_code           failed;

        files.erase(std::remove_if(files.begin(),
                                   files.end(),
                                   [&failed](const std::string& _path)
                                   {
                                       return !fs::exists(utf8_path(_path),
                                                          failed);
                                   }),
                    files.end());
        remember(m_shell);
    }

    register_renderers([this](int _id) -> DModel*
                       {
                           return (_id == 0) ? m_doc : m_find_document(_id);
                       },
                       [this]() -> const std::vector<DActionEntry>*
                       {
                           return &m_shell.actions;
                       });
    drawing() = this;

    // where it was left - or, the first time, an example to look at
    if (!m_restore_session())
    {
        (void)m_add_workspace();
        (void)m_open_document();
        m_load_sheet_into(make_example("uart_cr"),
                          "uart_cr.bitwisedom.json");
        m_front().ui.browsing = true;
        m_status("uart_cr: an example - File > Examples has more",
                 false);
    }
}

/*
DApp::~DApp
  The settings file and the session are written while the documents still exist;
a renderer still drawing this window is told it is gone.
*/
DApp::~DApp()
{
    m_keep_preferences();
    m_keep_session(true);

    if (drawing() == this)
    {
        drawing() = nullptr;
    }

    return;
}

/*
DApp::m_keep_preferences
  The settings file, written whenever ImGui says its settings have changed,
and when the window closes: what ImGui holds, without what it could not
read back.
*/
void DApp::m_keep_preferences()
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }

    ImGui::GetIO().WantSaveIniSettings = false;

    if (m_preferences.empty())
    {
        return;
    }

    std::size_t       size  = 0;
    const char* const saved = ImGui::SaveIniSettingsToMemory(&size);
    std::string       error;

    (void)write_file(m_preferences,
                     readable(std::string(saved,
                                          size)),
                     error);

    return;
}

/*
DApp::m_keep_session
  The session file: every workspace, every document in them - its sheet
with its unsaved changes, where it is kept, what is selected in it, its
operation - and each window's zoom. It is written a moment after what it
keeps last changed, and at once when the window closes; the layout of the
windows is ImGui's, in the settings file.
*/
void DApp::m_keep_session(
    bool _now
)
{
    if ( (m_session.empty()) ||
         (m_doc == nullptr) )
    {
        return;
    }

    // a mark that moves whenever anything kept changes
    long mark = static_cast<long>(m_shell.version) * 1000003L;

    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        mark += static_cast<long>(each->version);
    }

    const double time = (ImGui::GetCurrentContext() != nullptr)
                            ? ImGui::GetTime()
                            : 0.0;

    if ( (!_now) &&
         ( (mark == m_session_mark) ||
           (time - m_session_time < SESSION_PAUSE) ) )
    {
        return;
    }

    DJsonValue  root   = DJsonValue::object();
    DJsonValue  zooms  = DJsonValue::object();
    DJsonValue  spaces = DJsonValue::array();
    DJsonValue  sheets = DJsonValue::array();
    std::string error;

    root.set("format",
             DJsonValue::string(SESSION_FORMAT));
    root.set("version",
             DJsonValue::number(SESSION_VERSION));
    root.set("current",
             DJsonValue::number(
                 static_cast<DI64>(m_shell.current)));
    root.set("next_document",
             DJsonValue::number(m_next));
    root.set("next_workspace",
             DJsonValue::number(m_next_ws));
    root.set("focused",
             DJsonValue::string(m_shell.focused));

    for (const auto& each : m_shell.zoom)
    {
        zooms.set(each.first,
                  DJsonValue::real(each.second));
    }

    for (const DWorkspace& each : m_shell.workspaces)
    {
        spaces.push(workspace_value(each));
    }

    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        sheets.push(document_value(*each));
    }

    root.set("zoom",
             std::move(zooms));
    root.set("workspaces",
             std::move(spaces));
    root.set("documents",
             std::move(sheets));
    (void)write_file(m_session,
                     write_json(root) + "\n",
                     error);

    m_session_mark = mark;
    m_session_time = time;

    return;
}

/*
DApp::m_restore_session
  The window as the session file left it, when the user would have it open
where it was left: its workspaces, its documents - a sheet saved and
unchanged read again from its file, which may have changed since - the
one in front of each, their tool windows and each window's zoom. False,
and nothing changed, when there is no session to open.
*/
bool DApp::m_restore_session()
{
    DJsonValue root;

    if ( (m_session.empty())       ||
         (!m_shell.prefs.restore)  ||
         (!read_session_file(m_session,
                             root)) )
    {
        return false;
    }

    const DJsonValue* sheets = root.find("documents");
    const DJsonValue* spaces = root.find("workspaces");

    if ( (sheets == nullptr)                 ||
         (spaces == nullptr)                 ||
         (sheets->type != DJsonType::array)  ||
         (spaces->type != DJsonType::array) )
    {
        return false;
    }

    // the documents, then the workspaces they are in
    std::vector<std::unique_ptr<DModel>> made     = read_documents(*sheets);
    std::vector<DWorkspace>              laid     = read_workspaces(*spaces,
                                                                    made);
    int                                  most_doc = 0;
    int                                  most_ws  = 0;

    if ( (made.empty()) ||
         (laid.empty()) )
    {
        return false;
    }

    for (const std::unique_ptr<DModel>& each : made)
    {
        most_doc = std::max(most_doc,
                            each->id);
    }

    for (const DWorkspace& each : laid)
    {
        most_ws = std::max(most_ws,
                           each.id);
    }

    m_docs             = std::move(made);
    m_shell.workspaces = std::move(laid);
    m_shell.current    = static_cast<std::size_t>(std::clamp<DI64>(
        member_whole(root,
                     "current",
                     0),
        0,
        static_cast<DI64>(m_shell.workspaces.size()) - 1));
    m_next             = std::max(static_cast<int>(
                                      member_whole(root,
                                                   "next_document",
                                                   0)),
                                  most_doc + 1);
    m_next_ws          = std::max(static_cast<int>(
                                      member_whole(root,
                                                   "next_workspace",
                                                   0)),
                                  most_ws + 1);
    m_shell.focused    = member_words(root,
                                      "focused",
                                      std::string());
    read_zooms(root,
               m_shell.zoom);

    // the document in front: the front workspace's - a new one, for a
    // workspace left empty
    const int front = m_current().active;

    m_doc = (front != 0) ? m_find_document(front) : nullptr;

    if (m_doc == nullptr)
    {
        m_doc = m_docs.front().get();
        m_to_workspace(m_shell.current);
    }

    // its window in front of its dock
    m_current().raise = m_doc->id;

    m_restyle();
    m_shell_changed();
    m_status("opened where it was left: " +
                 format_dec(m_docs.size()) + " sheet(s) in " +
                 format_dec(m_shell.workspaces.size()) + " workspace(s)",
             false);

    // what was read is what the file holds
    m_session_mark = -1;

    return true;
}

/*
DApp::load_fonts
  Both fonts from their compressed copies in the program, at one size: the
interface's first, so it is ImGui's default, then the monospace font for values
and code.
*/
void DApp::load_fonts(
    float _size
)
{
    ImGuiIO& io = ImGui::GetIO();

    io.Fonts->AddFontFromMemoryCompressedTTF(fonts::interface_data(),
                                             fonts::interface_size(),
                                             _size);
    mono_font() = io.Fonts->AddFontFromMemoryCompressedTTF(fonts::mono_data(),
                                                           fonts::mono_size(),
                                                           _size);

    return;
}

/*
DApp::quitting
  File > Exit, or the window's close, sets the shell's quit.
*/
bool DApp::quitting() const
{
    return m_shell.quit;
}

/*
DApp::state
  The document in front: m_doc always names one.
*/
const DModel& DApp::state() const
{
    return *m_doc;
}

/*
DApp::shell
  The window around the documents, as it stands.
*/
const DShellState& DApp::shell() const
{
    return m_shell;
}

/*
DApp::documents
  Each open document, in the order they were opened, read only.
*/
std::vector<const DModel*> DApp::documents() const
{
    std::vector<const DModel*> out;

    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        out.push_back(each.get());
    }

    return out;
}

/*
DApp::document
  A search over the open documents, which are few.
*/
const DModel* DApp::document(
    int _id
) const
{
    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        if (each->id == _id)
        {
            return each.get();
        }
    }

    return nullptr;
}

/*
DApp::post
  Queued, not applied: the next frame applies the queue first, in the order the
events came. It is how events from outside a frame - the host's, a test's -
reach the window.
*/
void DApp::post(
    const event& _event
)
{
    m_queue.push_back(_event);

    return;
}

// ------------------------------------------------- documents and workspaces

/*
DApp::m_front
  The document in front: m_doc always names one.
*/
DModel& DApp::m_front()
{
    return *m_doc;
}

/*
DApp::m_front
  The document in front, read only.
*/
const DModel& DApp::m_front() const
{
    return *m_doc;
}

/*
DApp::m_find_document
  A search over the open documents, which are few.
*/
DModel* DApp::m_find_document(
    int _id
)
{
    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        if (each->id == _id)
        {
            return each.get();
        }
    }

    return nullptr;
}

/*
DApp::m_open_document
  A new, empty document in the workspace in front, put in front of it: the
look the window has, and today's date for its header's banner.
*/
DModel& DApp::m_open_document()
{
    std::unique_ptr<DModel> made = std::make_unique<DModel>();

    made->id        = m_next++;
    made->today     = today();
    made->ui.theme  = m_shell.theme;
    made->ui.scheme = m_shell.scheme;
    made->shown     = make_look(made->doc,
                                m_shell.theme,
                                m_shell.scheme);
    made->res       = resolve(made->doc,
                              made->shown.colours);
    sort_rows(*made);

    DModel& out = *made;

    m_docs.push_back(std::move(made));
    m_current().documents.push_back(out.id);
    m_activate(out.id);

    return out;
}

/*
DApp::m_activate
  A document put in front: of its workspace, which is put in front of the
window if it is not already - and its window brought to the front of its
dock, unless the user brought it there already, by clicking in it. A
document already in front stays so, and nothing is built again.
*/
void DApp::m_activate(
    int  _id,
    bool _raise
)
{
    DModel* const found = m_find_document(_id);

    if (found == nullptr)
    {
        return;
    }

    DWorkspace* holder = m_holding(_id);

    if ( (found == m_doc)          &&
         (holder == &m_current())  &&
         (m_current().active == _id) )
    {
        return;
    }

    m_doc = found;

    if (holder != nullptr)
    {
        holder->active  = _id;
        holder->raise   = _raise ? _id : 0;
        m_shell.current = static_cast<std::size_t>(
                              holder - m_shell.workspaces.data());
    }

    m_shell_changed();

    return;
}

/*
DApp::m_current
  The workspace in front: the shell's current always names one.
*/
DWorkspace& DApp::m_current()
{
    return m_shell.workspaces[m_shell.current];
}

/*
DApp::m_holding
  A search over each workspace's documents; a document is in one workspace at
most.
*/
DWorkspace* DApp::m_holding(
    int _document
)
{
    for (DWorkspace& each : m_shell.workspaces)
    {
        if (std::find(each.documents.begin(),
                      each.documents.end(),
                      _document) != each.documents.end())
        {
            return &each;
        }
    }

    return nullptr;
}

/*
DApp::m_add_workspace
  A new workspace, with the tool windows a workspace opens with - the
symbols tree among them only when the user keeps it apart from the grid -
and no documents yet. It is added, not put in front.
*/
DWorkspace& DApp::m_add_workspace()
{
    DWorkspace made;

    made.id   = m_next_ws++;
    made.name = "Workspace " + format_dec(static_cast<DU64>(made.id));

    for (int i = 0; i < TOOL_COUNT; ++i)
    {
        const DTool each = static_cast<DTool>(i);

        made.tools[static_cast<std::size_t>(i)] =
            (each == DTool::symbols) ? (!m_shell.prefs.merged)
                                     : tool_open(each);
    }

    m_shell.workspaces.push_back(made);
    m_shell_changed();

    return m_shell.workspaces.back();
}

/*
DApp::m_to_workspace
  A workspace put in front, with the document in front of it - a new one,
if it has none.
*/
void DApp::m_to_workspace(
    std::size_t _index
)
{
    if (_index >= m_shell.workspaces.size())
    {
        return;
    }

    m_shell.current = _index;

    if (m_current().documents.empty())
    {
        (void)m_open_document();
        m_load_sheet_into(make_document("untitled",
                                        32),
                          "untitled.bitwisedom.json");
        m_front().ui.pristine = true;
    }
    else
    {
        const int front = m_current().active;

        m_activate( (m_find_document(front) != nullptr)
                        ? front
                        : m_current().documents.back() );
    }

    m_status(m_current().name,
             false);

    return;
}

/*
DApp::m_move_document
  A document taken from its workspace to another, docked there among the
other documents, and put in front of it - and that workspace in front of
the window. The workspace it left keeps a document: a new one, if it was
its last.
*/
void DApp::m_move_document(
    int         _document,
    std::size_t _index
)
{
    DWorkspace* from = m_holding(_document);

    if ( (from == nullptr)                      ||
         (_index >= m_shell.workspaces.size())  ||
         (&m_shell.workspaces[_index] == from) )
    {
        return;
    }

    std::vector<int>& left = from->documents;

    left.erase(std::remove(left.begin(),
                           left.end(),
                           _document),
               left.end());

    if (from->active == _document)
    {
        from->active = left.empty() ? 0 : left.back();
    }

    DWorkspace& to = m_shell.workspaces[_index];

    to.documents.push_back(_document);
    to.placed.push_back(_document);
    m_activate(_document);
    m_status("moved to " + to.name,
             false);

    return;
}

/*
DApp::m_close_document
  A document closed, unless it has changes and the user has not said to
lose them: then the dialog asks first. The workspace it was in puts
another document in front - a new one, if it was the last.
*/
void DApp::m_close_document(
    int  _id,
    bool _discard
)
{
    DModel* closing = m_find_document(_id);

    if (closing == nullptr)
    {
        return;
    }

    if ( (closing->ui.dirty) &&
         (!_discard) )
    {
        m_closing      = _id;
        m_closing_open = true;
        m_activate(_id);

        return;
    }

    DWorkspace* from = m_holding(_id);

    if (from != nullptr)
    {
        std::vector<int>& left = from->documents;

        left.erase(std::remove(left.begin(),
                               left.end(),
                               _id),
                   left.end());

        if (from->active == _id)
        {
            from->active = left.empty() ? 0 : left.back();
        }
    }

    const bool        front = (m_doc == closing);
    const std::string name  = closing->ui.path;

    // its window is forgotten with it: a document opened later never
    // takes its place
    m_forget.push_back("###" + document_key(_id));

    for (std::size_t i = 0; i < closing->doc.definitions.size(); ++i)
    {
        m_forget.push_back("###" + document_key(_id) + ".def" +
                           format_dec(static_cast<DU64>(i)));
    }

    m_docs.erase(std::remove_if(m_docs.begin(),
                                m_docs.end(),
                                [_id](const std::unique_ptr<DModel>& _each)
                                {
                                    return (_each->id == _id);
                                }),
                 m_docs.end());

    if (front)
    {
        m_doc = nullptr;

        const std::size_t index =
            (from == nullptr) ? m_shell.current
                              : static_cast<std::size_t>(
                                    from - m_shell.workspaces.data());

        m_shell.current = index;

        if (m_current().documents.empty())
        {
            (void)m_open_document();
            m_load_sheet_into(make_document("untitled",
                                            32),
                              "untitled.bitwisedom.json");
            m_front().ui.pristine = true;
        }
        else
        {
            m_activate(m_current().active);
        }
    }

    m_status("closed " + name,
             false);
    m_shell_changed();

    return;
}

/*
DApp::m_tool_to
  A tool window of the workspace in front opened or closed, and brought to
the front of its dock once.
*/
void DApp::m_tool_to(
    DTool _tool,
    bool  _open,
    bool  _focus
)
{
    const std::size_t index = static_cast<std::size_t>(_tool);

    m_current().tools[index] = _open;
    m_current().focus[index] = ( (_open) &&
                                 (_focus) );
    m_shell_changed();

    return;
}

/*
DApp::m_shell_changed
  The shell's version moves on, so the next frame realizes the interface again.
*/
void DApp::m_shell_changed()
{
    ++m_shell.version;

    return;
}

/*
DApp::m_zoom
  A window's zoom, by its key, a step in or out - or, for a step of 0,
back to 1.
*/
void DApp::m_zoom(
    const std::string& _key,
    float              _step
)
{
    if (_key.empty())
    {
        return;
    }

    if (_step == 0.0f)
    {
        m_shell.zoom.erase(_key);
    }
    else
    {
        const float now  = zoom_of(m_shell,
                                   _key);
        const float next = std::clamp(
            std::round((now + _step) * 100.0f) / 100.0f,
            ZOOM_LEAST,
            ZOOM_MOST);

        if (std::fabs(next - 1.0f) < 0.001f)
        {
            m_shell.zoom.erase(_key);
        }
        else
        {
            m_shell.zoom[_key] = next;
        }
    }

    m_status("zoom " + format_dec(static_cast<DU64>(
                           std::lround(zoom_of(m_shell,
                                               _key) * 100.0f))) + "%",
             false);
    m_shell_changed();

    return;
}

/*
DApp::m_status
  The status bar's text and whether it is an error, kept in the document in
front; its version moves on so the bar is drawn again.
*/
void DApp::m_status(
    const std::string& _text,
    bool               _error
)
{
    m_front().ui.status       = _text;
    m_front().ui.status_error = _error;
    ++m_front().version;

    return;
}

/*
DApp::m_changed
  After any change to the sheet: its look and its resolution worked out again,
its rows sorted, its preview and header marked stale and its version moved on;
the Add node window's row tried again on the sheet as it now is; and the
selection rid of rows that no longer exist.
*/
void DApp::m_changed()
{
    m_front().ui.theme  = m_shell.theme;
    m_front().ui.scheme = m_shell.scheme;
    m_front().shown     = make_look(m_front().doc,
                                    m_shell.theme,
                                    m_shell.scheme);
    m_front().res       = resolve(m_front().doc,
                                  m_front().shown.colours);
    sort_rows(m_front());
    m_front().preview_valid = false;
    m_front().header_valid  = false;
    ++m_front().version;

    // the Add node window's row, tried on the sheet as it is now
    if (m_shell.node_open)
    {
        m_refresh_node();
    }

    // a selected row that no longer exists is no longer selected
    std::vector<int>& selection = m_front().ui.selection;

    selection.erase(std::remove_if(selection.begin(),
                                   selection.end(),
                                   [this](int _id)
                                   {
                                       return (m_front().res.find(_id) ==
                                               nullptr);
                                   }),
                    selection.end());

    return;
}

/*
DApp::m_edit
  The sheet as it was is recorded as a step first, under _key: a step whose key
the last one shares merges with it, so typing into one field is one step to
undo. Then the change, the sheet marked unsaved, and everything worked out
again; the window's title is told only when the sheet first becomes unsaved.
*/
template<typename Change>
void DApp::m_edit(
    const std::string& _key,
    Change             _change
)
{
    const bool was = m_front().ui.dirty;

    m_front().steps.record(m_front().doc,
                           _key);
    _change(m_front().doc);
    m_front().ui.dirty    = true;
    m_front().ui.pristine = false;
    m_front().ui.browsing = false;
    m_changed();

    // its title says so
    if (!was)
    {
        m_shell_changed();
    }

    return;
}

/*
DApp::m_quietly
  As edit, without recording a step: for a change that belongs to one already
recorded.
*/
template<typename Change>
void DApp::m_quietly(
    Change _change
)
{
    const bool was = m_front().ui.dirty;

    _change(m_front().doc);
    m_front().ui.dirty    = true;
    m_front().ui.pristine = false;
    m_front().ui.browsing = false;
    m_changed();

    if (!was)
    {
        m_shell_changed();
    }

    return;
}

/*
DApp::m_open_all
  A group and every group within it opened or closed - every group the
sheet has, for the root's id. As one group's arrow does, it changes how the
sheet is seen, which is saved with it, and is not a step to undo. A sheet
already so is left as it was, and not marked changed.
*/
void DApp::m_open_all(
    int  _group,
    bool _open
)
{
    const int count = open_groups(m_front().doc,
                                  _group,
                                  _open);

    if (count > 0)
    {
        if (!m_front().ui.dirty)
        {
            m_shell_changed();
        }

        m_front().ui.dirty    = true;
        m_front().ui.pristine = false;
        m_front().ui.browsing = false;
        m_changed();
    }

    // what was asked for: every group, or one and the groups within it
    const DRow*       group = find_row(m_front().doc,
                                       _group);
    const bool        every = (_group == m_front().doc.root.id);
    const std::string state = _open ? "open" : "closed";
    const std::string what  =
        every ? std::string("every group")
              : ( ( (group != nullptr) &&
                    (!group->name.empty()) ) ? group->name
                                             : std::string("the group") ) +
                    " and the groups within it";

    if (count == 0)
    {
        m_status(what + (every ? " was " : " were ") + state + " already",
                 false);
    }
    else
    {
        m_status(what + (every ? " is " : " are ") + state + " (" +
                     format_dec(static_cast<DU64>(count)) +
                     ((count == 1) ? " group " : " groups ") +
                     (_open ? "opened)" : "closed)"),
                 false);
    }

    return;
}

/*
DApp::m_load_sheet_into
  The document's sheet replaced whole, and with it everything that belonged to
the old one: its steps, its selection and rectangle, its paths, its definition
in front and its import notes. The sheet arrives clean, and its window comes to
the front.
*/
void DApp::m_load_sheet_into(
    DSheet             _sheet,
    const std::string& _path
)
{
    m_front().doc = std::move(_sheet);
    m_front().steps.clear();
    m_front().ui.selection.clear();
    m_front().ui.grid_rect_rows.clear();
    m_front().ui.grid_rect_low  = -1;
    m_front().ui.grid_rect_high = -1;
    m_front().ui.path           = _path;
    m_front().ui.file           = _path;
    m_front().ui.definition     = -1;
    m_front().ui.dirty          = false;
    m_front().ui.pristine       = false;
    m_front().ui.browsing       = false;
    m_front().ui.import_name.clear();
    m_front().ui.import_notes.clear();

    // a sheet just opened is shown: its window comes to the front
    if (DWorkspace* holder = m_holding(m_front().id))
    {
        holder->raise = m_front().id;
    }

    m_changed();
    m_shell_changed();

    return;
}

/*
DApp::m_take_queue
  Before any window is drawn: the windows of documents and workspaces closed
forgotten, so none is drawn half forgotten; then the events queued from
outside the frame, applied.
*/
void DApp::m_take_queue()
{
    std::vector<event> queued;

    for (const std::string& each : m_forget)
    {
        ImGui::ClearWindowSettings(each.c_str());
    }

    m_forget.clear();
    queued.swap(m_queue);

    for (const event& each : queued)
    {
        m_apply(each);
    }

    return;
}

/*
DApp::m_refresh_caches
  What the interface draws from, worked out again where a change dropped it:
the style, when the theme, the scheme or the accent has moved on; the
operation's preview; the generated header; and what the preferences say the
documents' rows end with.
*/
void DApp::m_refresh_caches()
{
    const int style =
        m_shell.theme * 1000003 +
        m_shell.scheme * 7919 +
        static_cast<int>(m_front().shown.colours.accent & 0xFFFFFu);

    if (style != m_styled)
    {
        apply_style(m_front().shown,
                    m_shell.scheme);
        m_styled = style;
    }

    // the operation's preview
    if (!m_front().preview_valid)
    {
        DWide operand;

        (void)sheet_number(m_front().ui.operand,
                           m_front().doc.width,
                           operand);

        m_front().preview       =
            preview_op(m_front().doc,
                       m_front().res,
                       op_targets(m_front()),
                       static_cast<DOpKind>(std::clamp(m_front().ui.op,
                                                       0,
                                                       OP_COUNT - 1)),
                       operand,
                       m_front().ui.op_probe);
        m_front().preview_valid = true;
    }

    // the generated header
    if (!m_front().header_valid)
    {
        m_front().header       = generate(m_front().doc,
                                          m_front().res,
                                          m_front().today);
        m_front().header_valid = true;
    }

    for (const DModel* each : documents())
    {
        DModel* held = m_find_document(each->id);

        if (held != nullptr)
        {
            held->ui.child_offer = static_cast<int>(m_shell.prefs.child);
            held->ui.child_fill  = m_shell.prefs.child_fill;
        }
    }

    return;
}

/*
DApp::m_rebuild
  The interface realized again, from the workspace in front's documents,
when the document in front, or the window around it, has moved on since it
was last.
*/
void DApp::m_rebuild()
{
    std::vector<const DModel*> here;

    // nothing moved on
    if ( (m_built == m_front().version)  &&
         (m_built_doc == m_front().id)   &&
         (m_built_shell == m_shell.version) )
    {
        return;
    }

    for (int id : m_current().documents)
    {
        const DModel* const found = document(id);

        if (found != nullptr)
        {
            here.push_back(found);
        }
    }

    m_blueprint   = uxoxo::realize<uxoxo::platform::imgui_platform>(
        build_ui(DShellView{ m_shell, m_front(), here, documents() }));
    m_built       = m_front().version;
    m_built_doc   = m_front().id;
    m_built_shell = m_shell.version;

    return;
}

/*
DApp::m_draw_host
  The window's whole work area, one host with no menu bar of its own:
uxoxo's platform draws the menu bar, as it draws every bar but the main one,
in a strip of its own along the window's top. In it, the interface - each
document's hovered row and bit forgotten first - then the shortcuts and the
window's dialogs.
*/
void DApp::m_draw_host(
    uxoxo::platform::imgui_frame& _posted
)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,
                        0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,
                        0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        ImVec2(0.0f,
                               0.0f));
    ImGui::Begin("bitwisedom",
                 nullptr,
                 ImGuiWindowFlags_NoDecoration          |
                 ImGuiWindowFlags_NoMove                |
                 ImGuiWindowFlags_NoDocking             |
                 ImGuiWindowFlags_NoBringToFrontOnFocus |
                 ImGuiWindowFlags_NoNavFocus);
    ImGui::PopStyleVar(3);

    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        each->ui.hover_row = 0;
        each->ui.hover_bit = -1;
    }

    if (m_blueprint.draw)
    {
        m_blueprint.draw(_posted);
    }

    m_shortcuts(_posted);
    m_save_as_dialog();
    m_open_dialog();
    m_import_definitions_dialog();
    m_help_dialog();
    m_close_dialog();
    m_naming_dialog();
    ImGui::End();

    return;
}

/*
DApp::m_settle_frame
  Once the interface drawn is the one built for the document in front: a
menu opened, a field focused, the columns fitted, a window brought to the
front, documents docked afresh and a layout built again are so for one frame
only, and are let go; an arrangement waits until it is made.
*/
void DApp::m_settle_frame()
{
    const bool drawn = ( (m_built == m_front().version)  &&
                         (m_built_doc == m_front().id)   &&
                         (m_built_shell == m_shell.version) );

    if ( (drawn) &&
         ( (m_front().ui.menu_open)          ||
           (m_front().ui.rename_focus)       ||
           (m_front().ui.adding_focus)       ||
           (m_front().ui.file_rename_focus)  ||
           (m_front().ui.definition_raise)   ||
           (m_front().ui.fit_columns) ) )
    {
        m_front().ui.menu_open         = false;
        m_front().ui.rename_focus      = false;
        m_front().ui.adding_focus      = false;
        m_front().ui.file_rename_focus = false;
        m_front().ui.definition_raise  = false;
        m_front().ui.fit_columns       = false;
        ++m_front().version;
    }

    DWorkspace& here  = m_current();
    const bool  asked = ( (!here.placed.empty())  ||
                          (here.reset)            ||
                          (here.raise != 0)       ||
                          (std::find(here.focus.begin(),
                                     here.focus.end(),
                                     true) != here.focus.end()) );

    // the workspace's asks, and the Add node window's
    if ( (drawn) &&
         ( (asked) ||
           (m_shell.node_raise) ) )
    {
        here.placed.clear();
        here.reset = false;
        here.raise = 0;
        here.focus.fill(false);
        m_shell.node_raise = false;
        m_shell_changed();
    }

    return;
}

/*
DApp::frame
  The interface is realized again only when the document in front, or the
window around it, has moved on; the style is set again only when the theme
or accent has. The window is one host, filling the screen under its menu
bar, whose dock space the documents' and the tool windows dock in.
*/
void DApp::frame()
{
    uxoxo::platform::imgui_frame posted;

    // the renderers draw this window's documents
    if (drawing() != this)
    {
        register_renderers([this](int _id) -> DModel*
                           {
                               return (_id == 0) ? m_doc
                                                 : m_find_document(_id);
                           },
                           [this]() -> const std::vector<DActionEntry>*
                           {
                               return &m_shell.actions;
                           });
        drawing() = this;
    }

    m_take_queue();
    m_refresh_caches();
    m_rebuild();
    m_draw_host(posted);

    if (m_shell.demo)
    {
        ImGui::ShowDemoWindow(&m_shell.demo);
    }

    m_settle_frame();

    for (const event& each : posted.events)
    {
        m_apply(each);
    }

    if (ImGui::GetIO().WantSaveIniSettings)
    {
        m_keep_preferences();
    }

    m_keep_session(false);

    return;
}

/*
DApp::m_shortcuts
  The window's own key chords, tested every frame while no field takes text.
Each posts the event its menu item posts, so a shortcut and its item always do
the same thing.
*/
void DApp::m_shortcuts(
    uxoxo::platform::imgui_frame& _frame
)
{
    // typing into a field owns the keyboard
    if (ImGui::GetIO().WantTextInput)
    {
        return;
    }

    for (const DChordAction& each : CHORDS)
    {
        if (ImGui::IsKeyChordPressed(each.keys))
        {
            _frame.post(each.action,
                        option_set{});
        }
    }

    // the selected row: renamed, copied as code, or code pasted beside it
    const long selected = m_front().ui.selection.empty()
                              ? 0L
                              : static_cast<long>(
                                    m_front().ui.selection.front());

    // with_row
    //   posts an action about the selected row when its chord is pressed.
    auto with_row = [&_frame, selected](ImGuiKeyChord _keys,
                                        const char*   _action)
    {
        if (ImGui::IsKeyChordPressed(_keys))
        {
            option_set payload;
            payload.set("value",
                        selected);
            _frame.post(_action,
                        std::move(payload));
        }

        return;
    };

    // F2 renames the selected row, but in a grid with the keyboard, which
    // edits its cursor's cell
    if ( (selected != 0) &&
         (!grid_keyboard()) )
    {
        with_row(ImGuiKey_F2,
                 "rename.tree");
    }

    with_row(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_C,
             "code.copy");
    with_row(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_V,
             "code.paste");

    if (ImGui::IsKeyChordPressed(ImGuiKey_G))
    {
        option_set payload;
        payload.set("value",
                    !m_front().doc.grid.lines);
        payload.set("target",
                    "grid.lines");
        _frame.post("set",
                    std::move(payload));
    }

    return;
}

// ------------------------------------------------------------------- apply

/*
DApp::m_apply
  An event the interface posted, applied: noted for the console; brought to
its document first, when it came from a document's window that is not in
front - and dropped, when that document has closed since; then the
window's own, which m_apply_shell takes; then, by its kind, the settings,
the sheet's rows, its edits and its tools, each a step to undo where it
changes the sheet.
  Long on purpose: a dispatch over the events, a case for each.
*/
void DApp::m_apply(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;
    const long         value   = payload.as_long("value",
                                                 0);

    // what the user did, for the console
    m_note_action(_event);

    // an event from a document's window is that document's: it comes to
    // the front first - unless it has been closed since
    const long owner = payload.as_long("document",
                                       0);

    if ( (owner != 0) &&
         (owner != m_front().id) )
    {
        if (m_find_document(static_cast<int>(owner)) == nullptr)
        {
            return;
        }

        m_activate(static_cast<int>(owner),
                   false);
    }

    // the window around the documents
    if (m_apply_shell(_event))
    {
        return;
    }

    // settings, by path: the window's own, or the sheet's
    if (kind == "set")
    {
        const std::string path  = payload.as_string("target",
                                                    "");
        const DSetting*   found = find_setting(path);

        if (is_environment(path))
        {
            m_set_environment(payload);

            return;
        }

        if (found != nullptr)
        {
            // a cell width set by hand is the width the cells take: the
            // room to spare no longer widens them
            const bool by_hand = ( (path == "grid.cell_width") &&
                                   (m_front().doc.grid.fill ==
                                    DGridFill::cells) );

            m_edit("set:" + path,
                   [found, &payload, by_hand](DSheet& _sheet)
                   {
                       found->write(_sheet,
                                    payload);

                       if (by_hand)
                       {
                           _sheet.grid.fill = DGridFill::none;
                       }
                   });

            if (by_hand)
            {
                m_status("cells sized by hand: the room to spare goes to "
                         "nothing now (Grid lines, Room to spare goes to)",
                         false);
            }
        }

        return;
    }

    // a name, from the inspector, is a rename: its references follow
    if (kind == "row.name")
    {
        m_finish_rename(static_cast<int>(payload.as_long("target",
                                                         0)),
                        payload.as_string("value",
                                          ""));

        return;
    }

    if (kind.compare(0,
                     4,
                     "row.") == 0)
    {
        m_row_edit(_event);

        return;
    }

    if (kind.compare(0,
                     8,
                     "segment.") == 0)
    {
        m_segment_edit(_event);

        return;
    }

    if (kind.compare(0,
                     8,
                     "display.") == 0)
    {
        m_display_edit(_event);

        return;
    }

    if (kind.compare(0,
                     8,
                     "special.") == 0)
    {
        m_special_edit(_event);

        return;
    }

    if (kind.compare(0,
                     5,
                     "node.") == 0)
    {
        m_node_edit(_event);

        return;
    }

    if (kind == "grid.sort_keep")
    {
        m_keep_sorted();

        return;
    }

    if (kind.compare(0,
                     9,
                     "template.") == 0)
    {
        m_template_edit(_event);

        return;
    }

    // ------------------------------------------------------------ selection
    if (kind == "select")
    {
        m_select(static_cast<int>(value),
                 static_cast<int>(payload.as_long("column",
                                                  CURSOR_NONE)));
    }
    else if (kind == "grid.cursor")
    {
        m_cursor_to(payload);
    }
    else if (kind == "grid.end_mode")
    {
        m_front().ui.end_mode = payload.as_bool("value",
                                                false);
        ++m_front().version;
    }
    else if (kind == "grid.extend_mode")
    {
        m_front().ui.extend_mode = payload.as_bool("value",
                                                   false);
        ++m_front().version;
    }
    else if (kind == "toggle_open")
    {
        const int  id   = static_cast<int>(value);
        const bool open = payload.as_bool("open",
                                          true);

        m_quietly([id, open](DSheet& _sheet)
                  {
                      DRow* found = find_row(_sheet,
                                             id);

                      if (found != nullptr)
                      {
                          found->collapsed = !open;
                      }
                  });
    }
    else if ( (kind == "tree.open_all") ||
              (kind == "tree.close_all") )
    {
        m_open_all(static_cast<int>(value),
                   (kind == "tree.open_all"));
    }
    else if (kind == "drop")
    {
        m_drop_row(static_cast<int>(value),
                   static_cast<int>(payload.as_long("target",
                                                    0)));
    }
    // ----------------------------------------------------------------- edit
    else if (kind == "edit.undo")
    {
        if (m_front().steps.undo(m_front().doc))
        {
            m_changed();
            m_status("undone",
                     false);
        }
    }
    else if (kind == "edit.redo")
    {
        if (m_front().steps.redo(m_front().doc))
        {
            m_changed();
            m_status("redone",
                     false);
        }
    }
    else if (kind == "edit.add")
    {
        m_add_row(static_cast<int>(value));
    }
    else if (kind == "edit.add_bit")
    {
        m_add_row(static_cast<int>(DDefKind::bit));
    }
    else if (kind == "edit.add_group")
    {
        m_add_row(-1);
    }
    else if (kind == "tree.add_child")
    {
        // the field it was named in has the keyboard back: the tree's, or
        // the grid's
        m_front().ui.adding_where = payload.as_string("where",
                                                      "tree");
        m_add_child(static_cast<int>(value),
                    payload.as_string("text",
                                      ""));
    }
    else if (kind == "edit.delete")
    {
        m_delete_rows();
    }
    else if (kind == "edit.duplicate")
    {
        m_duplicate_rows();
    }
    else if (kind == "edit.move_up")
    {
        m_move_row_by(-1);
    }
    else if (kind == "edit.move_down")
    {
        m_move_row_by(1);
    }
    // ----------------------------------------------------------------- grid
    else if (kind == "grid.toggle")
    {
        const int id = static_cast<int>(payload.as_long("target",
                                                        0));

        m_grid_toggle(id,
                      static_cast<int>(value));

        if (find_row(m_front().doc,
                     id) != nullptr)
        {
            m_place_cursor(id,
                           static_cast<int>(value),
                           id,
                           static_cast<int>(value));
        }
    }
    else if (kind == "grid.rectangle")
    {
        const int              from = static_cast<int>(payload.as_long("target",
                                                                       0));
        const int              to = static_cast<int>(payload.as_long("last",
                                                                     0));
        const std::vector<int> order = visible_order(m_front());
        const auto             first = std::find(order.begin(),
                                                 order.end(),
                                                 from);
        const auto             last = std::find(order.begin(),
                                                order.end(),
                                                to);
        if ( (first != order.end()) &&
             (last != order.end()) )
        {
            m_front().ui.grid_rect_rows.assign(std::min(first,
                                                        last),
                                               std::max(first,
                                                        last) + 1);
            m_front().ui.selection      = m_front().ui.grid_rect_rows;
            m_front().ui.grid_rect_low  = static_cast<int>(
                 payload.as_long("low",
                                 0));
            m_front().ui.grid_rect_high = static_cast<int>(
                 payload.as_long("high",
                                 0));
            m_front().ui.anchor         = from;

            // the cursor where the drag began, the range to where it ended
            const int column = static_cast<int>(
                payload.as_long("column",
                                m_front().ui.grid_rect_low));
            const int across = static_cast<int>(
                payload.as_long("to_column",
                                m_front().ui.grid_rect_high));

            m_place_cursor(from,
                           column,
                           to,
                           across);
            m_front().preview_valid = false;
            ++m_front().version;
        }
    }
    else if (kind == "grid.span")
    {
        const int id     = static_cast<int>(payload.as_long("target",
                                                            0));
        const int high   = static_cast<int>(payload.as_long("high",
                                                            0));
        const int column = static_cast<int>(payload.as_long("column",
                                                            high));

        m_grid_span(id,
                    static_cast<int>(payload.as_long("low",
                                                     0)),
                    high,
                    payload.as_bool("set",
                                    true));

        if (find_row(m_front().doc,
                     id) != nullptr)
        {
            m_place_cursor(id,
                           column,
                           id,
                           column);
        }
    }
    else if (kind == "grid.probe")
    {
        const int bit = static_cast<int>(value);
        const int row = static_cast<int>(payload.as_long("row",
                                                         0));

        m_quietly([bit](DSheet& _sheet)
                  {
                      _sheet.probe.set(bit,
                                       !_sheet.probe.test(bit));
                  });

        // the cursor on the probe's cell, nothing else selected
        if (row < 0)
        {
            m_front().ui.selection.clear();
            m_place_cursor(row,
                           bit,
                           row,
                           bit);
        }
    }
    else if (kind == "grid.segment")
    {
        m_collapse_segment(payload);
    }
    else if (kind == "grid.resize")
    {
        const std::string column = payload.as_string("target",
                                                     "name");
        const float       delta  =
            static_cast<float>(as_number(payload,
                                         "value",
                                         0.0));

        m_quietly([column, delta](DSheet& _sheet)
                  {
                      const bool values = (column == "value");
                      float&     width  = values ? _sheet.grid.value_width
                                                 : _sheet.grid.name_width;

                      // a drag narrows the value column, but does not hide
                      // it: a hidden column has no edge to drag it back by
                      width = within_setting(values ? "grid.value_width"
                                                    : "grid.name_width",
                                             width + delta);

                      if (values)
                      {
                          width = std::max(width,
                                           VALUE_FLOOR);
                      }
                  });
    }
    else if (kind == "colours.automatic")
    {
        m_edit("colours.automatic",
               [](DSheet& _sheet)
               {
                   automatic_colours(_sheet);
               });
        m_status("the sheet's colours are the scheme's again",
                 false);
    }
    // ---------------------------------------------------------- operations
    else if (kind == "ops.op")
    {
        m_front().ui.op         = static_cast<int>(value);
        m_front().preview_valid = false;
        ++m_front().version;
    }
    else if (kind == "ops.operand")
    {
        m_front().ui.operand    = payload.as_string("value",
                                                    "");
        m_front().preview_valid = false;
        ++m_front().version;
    }
    else if (kind == "ops.probe")
    {
        m_front().ui.op_probe   = payload.as_bool("value",
                                                  false);
        m_front().preview_valid = false;
        ++m_front().version;
    }
    else if (kind == "ops.preview")
    {
        m_front().ui.op_preview = payload.as_bool("value",
                                                  true);
        ++m_front().version;
    }
    else if (kind == "ops.apply")
    {
        m_apply_operation();
    }
    // ---------------------------------------------------------------- probe
    else if (kind == "probe.text")
    {
        DWide bits;

        if (sheet_number(payload.as_string("value",
                                           ""),
                         m_front().doc.width,
                         bits))
        {
            m_quietly([&bits](DSheet& _sheet) { _sheet.probe = bits; });
        }
    }
    else if (kind == "probe.clear")
    {
        m_quietly([](DSheet& _sheet) { _sheet.probe = DWide(); });
    }
    else if (kind == "probe.row")
    {
        const DResolvedRow* found = m_front().res.find(static_cast<int>(value));

        if ( (found != nullptr) &&
             (found->has_value) )
        {
            const DWide bits = found->bits;

            m_quietly([&bits](DSheet& _sheet) { _sheet.probe = bits; });
        }
    }
    // ------------------------------------------------------------ the files
    else if (kind == "file.path")
    {
        m_front().ui.path = payload.as_string("value",
                                              m_front().ui.path);
        ++m_front().version;
    }
    // the sheet's file renamed in its tab: the name typed over the tab
    else if (kind == "doc.rename")
    {
        m_front().ui.file_renaming     = true;
        m_front().ui.file_rename_focus = true;
        ++m_front().version;
    }
    else if (kind == "doc.rename.cancel")
    {
        m_front().ui.file_renaming = false;
        ++m_front().version;
    }
    else if (kind == "doc.rename.commit")
    {
        m_rename_file(payload.as_string("text",
                                        ""));
    }
    else if (kind == "file.new")
    {
        // a sheet of its own, beside the others
        (void)m_open_document();
        m_load_sheet_into(make_document("untitled",
                                        32),
                          "untitled.bitwisedom.json");
        m_front().ui.selection.assign(1,
                                      m_front().doc.root.children.front().id);
        m_front().ui.anchor   = m_front().ui.selection.front();
        m_front().ui.pristine = true;
        ++m_front().version;
        m_status("a new sheet",
                 false);
    }
    else if (kind == "file.example")
    {
        const std::vector<std::string> names = example_names();
        const std::size_t              index =
            static_cast<std::size_t>(std::clamp<long>(
                value, 0, static_cast<long>(names.size()) - 1));

        // in place of an example only looked at, or a new sheet untouched;
        // beside the rest
        (void)m_fresh_document();
        m_load_sheet_into(make_example(names[index]),
                          names[index] + ".bitwisedom.json");
        m_front().ui.fit_columns = true;
        m_front().ui.browsing    = true;
        m_status("the " + names[index] + " example",
                 false);
    }
    else if (kind == "file.open")
    {
        // the file named; or, with none, the dialog that asks for one,
        // starting in the folder of the sheet in front
        const std::string asked = payload.as_string("value",
                                                    "");

        if (!asked.empty())
        {
            m_open_file(asked);
        }
        else
        {
            const std::string& path  = m_front().ui.path;
            const std::size_t  slash = path.find_last_of("/\\");

            m_open_path  = (slash == std::string::npos)
                               ? std::string()
                               : path.substr(0,
                                             slash + 1);
            m_open_open  = true;
            m_open_focus = true;
        }
    }
    else if (kind == "definitions.import")
    {
        m_import_open = true;
    }
    else if (kind == "definitions.remove")
    {
        // the file named, or the one last in front
        const long index = payload.has("value") ? value
                                                : m_front().ui.definition;

        if ( (index >= 0) &&
             (static_cast<std::size_t>(index) <
              m_front().doc.definitions.size()) )
        {
            m_edit("definitions.remove",
                   [index](DSheet& _sheet)
                   {
                       _sheet.definitions.erase(_sheet.definitions.begin() +
                                                index);
                   });
            m_front().ui.definition = -1;
            m_status("removed the imported definition file",
                     false);
        }
    }
    else if (kind == "definitions.front")
    {
        // a definition file's window came to the front
        m_front().ui.definition = static_cast<int>(value);
    }
    else if (kind == "definitions.show")
    {
        // a definition file's window brought to the front
        if ( (value >= 0) &&
             (static_cast<std::size_t>(value) <
              m_front().doc.definitions.size()) )
        {
            m_front().ui.definition       = static_cast<int>(value);
            m_front().ui.definition_raise = true;
            ++m_front().version;
        }
    }
    else if (kind == "definitions.edit")
    {
        // a definition file's text as an editor, or back as a view
        const int index = static_cast<int>(value);

        m_front().ui.definition_editing =
            (m_front().ui.definition_editing == index) ? -1 : index;
        ++m_front().version;
    }
    else if (kind == "definitions.text")
    {
        // what is typed into a definition file: one step to undo while
        // the typing goes on
        const std::size_t index = static_cast<std::size_t>(value);
        const std::string text  = payload.as_string("text",
                                                    "");

        if (index < m_front().doc.definitions.size())
        {
            m_edit("definitions.text:" + format_dec(static_cast<DU64>(index)),
                   [index, &text](DSheet& _sheet)
                   {
                       _sheet.definitions[index].text = text;
                   });
        }
    }
    else if (kind == "definitions.toggle")
    {
        const std::size_t index = static_cast<std::size_t>(value);

        // a definition file the sheet holds: its other lines shown or not
        if (index < m_front().doc.definitions.size())
        {
            m_edit("definitions.toggle",
                   [index](DSheet& _sheet)
                   {
                       _sheet.definitions[index].show_other =
                           !_sheet.definitions[index].show_other;
                   });
        }
    }
    else if (kind == "context.add")
    {
        m_front().ui.menu_kind  = "sheet";
        m_front().ui.menu_where = "add";
        m_front().ui.menu_open  = true;
        ++m_front().version;
    }
    else if (kind == "file.save")
    {
        m_save_file();
    }
    else if (kind == "file.save_as")
    {
        m_save_as_path      = m_front().ui.path;
        m_save_as_extension =
            ( (m_front().doc.gen.file_name.size() >= 4) &&
              (m_front().doc.gen.file_name.substr(
                  m_front().doc.gen.file_name.size() - 4) == ".hpp") ) ? 1 : 0;
        m_save_as_open      = true;
        m_save_as_focus     = true;
    }
    else if (kind == "file.export")
    {
        m_export_header();
    }
    else if (kind == "file.export_bitfield")
    {
        m_export_json(false);
    }
    else if (kind == "file.export_everything")
    {
        m_export_json(true);
    }
    else if (kind == "json.copy")
    {
        ImGui::SetClipboardText(write_bitfield(m_front().doc).c_str());
        m_status("the bitfield is on the clipboard, as JSON",
                 false);
    }
    else if (kind == "gen.copy")
    {
        const DGenerated header = generate(m_front().doc,
                                           m_front().res,
                                           m_front().today);

        ImGui::SetClipboardText(header.text.c_str());
        m_status("the header is on the clipboard",
                 false);
    }
    // ------------------------------------------- the menu and renames
    else if ( (kind == "context.tree")  ||
              (kind == "context.grid")  ||
              (kind == "context.table") )
    {
        m_open_menu("row",
                    kind.substr(8),
                    payload);
    }
    else if (kind == "context.segment")
    {
        m_open_menu("segment",
                    "grid",
                    payload);
    }
    else if (kind == "context.sheet")
    {
        m_open_menu("sheet",
                    "grid",
                    payload);
    }
    else if (kind == "context.names_by")
    {
        m_open_menu("names_by",
                    "grid",
                    payload);
    }
    else if (kind == "context.columns")
    {
        m_open_menu("columns",
                    "grid",
                    payload);
    }
    else if (kind == "context.special")
    {
        m_open_menu("special",
                    "grid",
                    payload);
    }
    else if (kind == "context.tab")
    {
        // a tab right-clicked: its window, and every tab of its row, in
        // order
        DUiState& ui = m_front().ui;

        ui.menu_kind      = "tab";
        ui.menu_where     = "tab";
        ui.menu_tab       = payload.as_string("key",
                                              "");
        ui.menu_tab_title = payload.as_string("title",
                                              ui.menu_tab);
        ui.menu_tabs.clear();

        const std::string every = payload.as_string("tabs",
                                                    "");
        std::size_t       from  = 0;

        while (from < every.size())
        {
            std::size_t end = every.find('\n',
                                         from);

            if (end == std::string::npos)
            {
                end = every.size();
            }

            if (end > from)
            {
                ui.menu_tabs.push_back(every.substr(from,
                                                    end - from));
            }

            from = end + 1;
        }

        ui.menu_open = true;
        ++m_front().version;
    }
    else if (kind == "tab.pin")
    {
        // a window's tab pinned - before the others, with no x, kept by
        // closes of other tabs - or let go
        std::vector<std::string>& pinned = m_current().pinned;
        const std::string         key    = payload.as_string("target",
                                                             "");
        const auto                found  = std::find(pinned.begin(),
                                                     pinned.end(),
                                                     key);
        const bool                pin    =
            payload.as_bool("value",
                            found == pinned.end());

        if ( (pin)                    &&
             (found == pinned.end())  &&
             (!key.empty()) )
        {
            pinned.push_back(key);
            m_status("tab pinned: closing other tabs leaves it",
                     false);
        }
        else if ( (!pin) &&
                  (found != pinned.end()) )
        {
            pinned.erase(found);
            m_status("tab unpinned",
                     false);
        }

        m_shell_changed();
    }
    else if (kind == "tabs.close")
    {
        m_close_tabs(payload.as_string("which",
                                       "this"));
    }
    else if ( (kind == "rename.tree")  ||
              (kind == "rename.grid")  ||
              (kind == "rename.table") )
    {
        m_begin_rename(static_cast<int>(value),
                       (kind == "rename.grid") ? "grid" : "tree");
    }
    else if (kind == "rename.commit")
    {
        m_finish_rename(static_cast<int>(value),
                        payload.as_string("text",
                                          ""));
    }
    else if (kind == "rename.cancel")
    {
        m_front().ui.renaming         = 0;
        m_front().ui.renaming_segment = -1;
        ++m_front().version;
    }
    else if (kind == "rename.segment")
    {
        m_begin_segment_rename(payload);
    }
    else if (kind == "rename.segment.commit")
    {
        m_finish_segment_rename(payload.as_string("text",
                                                  ""));
    }
    // ---------------------------------------------------- code in and out
    else if (kind == "code.copy")
    {
        m_copy_code(static_cast<int>(value));
    }
    else if (kind == "code.paste")
    {
        m_paste_code(static_cast<int>(value));
    }
    else if (kind == "code.new")
    {
        const char* const clipboard = ImGui::GetClipboardText();
        const std::string text      = (clipboard != nullptr) ? clipboard
                                                             : "";

        // JSON - a sheet, a bitfield or an export - or code
        if (looks_like_sheet(text))
        {
            m_import_json_text(std::string(),
                               text);
        }
        else
        {
            m_import_code_text(std::string(),
                               text);
        }
    }
    else if (kind == "file.drop")
    {
        m_open_file(payload.as_string("value",
                                      ""));
    }
    // --------------------------------------------------------- the grid's
    else if (kind == "grid.width")
    {
        m_grid_width(payload);
    }
    else if (kind == "grid.swap_text")
    {
        m_edit("grid.order",
               [](DSheet& s)
               {
                   s.grid.values_first = !s.grid.values_first;
               });
    }
    // ----------------------------------------------------------------- help
    else if (kind == "help.show")
    {
        m_help      = (value == 1) ? 1 : 0;
        m_help_open = true;
    }

    return;
}

// --------------------------------------------------------------- the shell

/*
DApp::m_apply_shell
  The events about the window around the documents: the documents
themselves, brought to the front and closed; the workspaces; the windows,
their arrangement and their zoom; the tool windows; the look; the Options
window and the settings files. True when the event was one of these.
  Long on purpose: a dispatch over the window's events, a case for each.
*/
bool DApp::m_apply_shell(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;
    const long         value   = payload.as_long("value",
                                                 0);
    const long         count   = static_cast<long>(m_shell.workspaces.size());

    // ------------------------------------------------------------ documents
    if (kind == "doc.activate")
    {
        // a document's window the user brought to the front, or one asked
        // for from a menu, whose window comes to the front too
        m_activate(static_cast<int>(value),
                   !payload.as_bool("clicked",
                                    false));
    }
    else if ( (kind == "doc.next") ||
              (kind == "doc.previous") )
    {
        // the sheet after the one in front, or before, in its workspace -
        // no further than either end
        const std::vector<int>& order = m_current().documents;
        const auto              at    = std::find(order.begin(),
                                                  order.end(),
                                                  m_front().id);

        if (at != order.end())
        {
            const long step  = (kind == "doc.next") ? 1L : -1L;
            const long there = static_cast<long>(at - order.begin()) + step;

            if ( (there >= 0) &&
                 (there < static_cast<long>(order.size())) )
            {
                m_activate(order[static_cast<std::size_t>(there)],
                           true);
            }
        }
    }
    else if (kind == "doc.close")
    {
        m_close_document((value == 0) ? m_front().id : static_cast<int>(value),
                         false);
    }
    else if (kind == "doc.close_all")
    {
        // every document in the workspace; the first with changes asks,
        // and the rest wait for another Close all
        const std::vector<int> here = m_current().documents;

        for (int id : here)
        {
            m_close_document(id,
                             false);

            if (m_closing != 0)
            {
                break;
            }
        }
    }
    else if (kind == "doc.discard")
    {
        // closed, its changes lost: the dialog's "Don't save"
        m_close_document((value == 0) ? m_front().id : static_cast<int>(value),
                         true);
    }
    // ----------------------------------------------------------- workspaces
    else if (kind == "workspace.new")
    {
        (void)m_add_workspace();
        m_to_workspace(m_shell.workspaces.size() - 1);
    }
    else if (kind == "workspace.switch")
    {
        // the combo's last choice is a new workspace
        if ( (value >= 0) &&
             (value < count) )
        {
            m_to_workspace(static_cast<std::size_t>(value));
        }
        else if (value == count)
        {
            (void)m_add_workspace();
            m_to_workspace(static_cast<std::size_t>(count));
        }
    }
    else if ( (kind == "workspace.next") ||
              (kind == "workspace.previous") )
    {
        const long step = (kind == "workspace.next") ? 1L : count - 1L;

        m_to_workspace(static_cast<std::size_t>(
            (static_cast<long>(m_shell.current) + step) % count));
    }
    else if (kind == "workspace.close")
    {
        m_close_workspace(payload.has("value")
                              ? static_cast<std::size_t>(std::max(0L,
                                                                  value))
                              : m_shell.current);
    }
    else if (kind == "workspace.naming")
    {
        m_naming_open = true;
        m_naming_text = m_current().name;
    }
    else if (kind == "workspace.rename")
    {
        const std::string text  = payload.as_string("value",
                                                    "");
        const std::size_t first = text.find_first_not_of(" \t\r\n");
        const std::size_t last  = text.find_last_not_of(" \t\r\n");

        if (first != std::string::npos)
        {
            m_current().name = text.substr(first,
                                           last - first + 1);
            m_shell_changed();
            m_status("the workspace is " + m_current().name,
                     false);
        }
    }
    else if (kind == "workspace.move")
    {
        // a document - the one in front, for none - to a workspace; past
        // the last, to a new one
        const long target = payload.as_long("target",
                                            0);
        const int  moved  = (target == 0) ? m_front().id
                                          : static_cast<int>(target);

        if (value == count)
        {
            (void)m_add_workspace();
        }

        const long last =
            static_cast<long>(m_shell.workspaces.size()) - 1L;

        m_move_document(moved,
                        static_cast<std::size_t>(std::clamp(value,
                                                            0L,
                                                            last)));
    }
    // -------------------------------------------------------------- windows
    else if (kind == "window.arrange")
    {
        static const char* const WAYS[ARRANGEMENT_COUNT] = {
            "as tabs of one window", "side by side, in columns",
            "one above another, in rows", "in a grid" };
        const int                way                     = static_cast<int>(
            std::clamp(value,
                       0L,
                       static_cast<long>(ARRANGEMENT_COUNT - 1)));

        m_current().arrange = way;
        m_shell_changed();
        m_status("the sheets are laid out " + std::string(WAYS[way]),
                 false);
    }
    else if (kind == "window.arranged")
    {
        // the dock space laid the documents out: the request is done
        m_current().arrange = -1;
        m_shell_changed();
    }
    else if (kind == "window.reset_layout")
    {
        m_current().reset = true;
        m_shell_changed();
        m_status("the windows are where a new workspace has them",
                 false);
    }
    else if (kind == "window.focus")
    {
        // the window the zoom keys act on; nothing to draw again
        m_shell.focused = payload.as_string("target",
                                            "");
    }
    // ---------------------------------------------------------- tool windows
    else if ( (kind == "tool.open")   ||
              (kind == "tool.close")  ||
              (kind == "tool.toggle") )
    {
        const int  index = static_cast<int>(
            std::clamp(value,
                       0L,
                       static_cast<long>(TOOL_COUNT - 1)));
        const bool open  =
            ( (kind == "tool.open") ||
              ( (kind == "tool.toggle") &&
                (!m_current().tools[static_cast<std::size_t>(index)]) ) );

        m_tool_to(static_cast<DTool>(index),
                  open,
                  open);
    }
    else if (kind == "tab.show")
    {
        // a page of the old bottom panel, by its old number: its window
        m_tool_to(tool_for_page(static_cast<int>(value)),
                  true,
                  true);
    }
    else if (kind == "panel.toggle")
    {
        // the tool windows below the documents: put away, or back
        DWorkspace& here = m_current();
        bool        any  = false;

        for (int i = 0; i < TOOL_COUNT; ++i)
        {
            any = ( (any) ||
                    ( (tool_slot(static_cast<DTool>(i)) == DDockSlot::bottom) &&
                      (here.tools[static_cast<std::size_t>(i)]) ) );
        }

        if (any)
        {
            here.stowed.clear();

            for (int i = 0; i < TOOL_COUNT; ++i)
            {
                const std::size_t at = static_cast<std::size_t>(i);

                if ( (tool_slot(static_cast<DTool>(i)) == DDockSlot::bottom) &&
                     (here.tools[at]) )
                {
                    here.stowed.push_back(i);
                    here.tools[at] = false;
                }
            }
        }
        else
        {
            for (int i = 0; i < TOOL_COUNT; ++i)
            {
                const DTool each   = static_cast<DTool>(i);
                const bool  stowed = (std::find(here.stowed.begin(),
                                                here.stowed.end(),
                                                i) != here.stowed.end());

                if ( (tool_slot(each) == DDockSlot::bottom) &&
                     ( (stowed) ||
                       ( (here.stowed.empty()) &&
                         (tool_open(each)) ) ) )
                {
                    here.tools[static_cast<std::size_t>(i)] = true;
                }
            }

            here.stowed.clear();
        }

        m_shell_changed();
    }
    else if ( (kind == "view.symbols") ||
              (kind == "view.inspector") )
    {
        const DTool which = (kind == "view.symbols") ? DTool::symbols
                                                     : DTool::inspector;
        const bool  shown = m_current().tools[static_cast<std::size_t>(which)];
        const bool  open  = payload.as_bool("value",
                                            !shown);

        m_tool_to(which,
                  open,
                  open);
    }
    // ----------------------------------------------------------------- zoom
    else if (kind == "view.zoom")
    {
        const std::string key = payload.as_string("target",
                                                  "");

        m_zoom(key.empty() ? m_zoom_key() : key,
               static_cast<float>(value) * ZOOM_STEP);
    }
    else if (kind == "view.zoom_in")
    {
        m_zoom(m_zoom_key(),
               ZOOM_STEP);
    }
    else if (kind == "view.zoom_out")
    {
        m_zoom(m_zoom_key(),
               -ZOOM_STEP);
    }
    else if (kind == "view.zoom_reset")
    {
        m_zoom(m_zoom_key(),
               0.0f);
    }
    else if (kind == "view.zoom_reset_all")
    {
        m_shell.zoom.clear();
        m_shell_changed();
        m_status("every window at 100%",
                 false);
    }
    // ------------------------------------------------------------- the look
    else if ( (kind == "view.theme") ||
              (kind == "view.scheme") )
    {
        option_set made;

        made.set("target",
                 std::string((kind == "view.theme")
                                 ? "environment.theme"
                                 : "environment.scheme"));
        made.set("value",
                 value);
        m_set_environment(made);
    }
    // ------------------------------------------------------------------ app
    else if (kind == "app.quit")
    {
        m_shell.quit = true;
    }
    else if (kind == "app.demo")
    {
        m_shell.demo = payload.as_bool("value",
                                       !m_shell.demo);
        m_shell_changed();
    }
    // -------------------------------------------------------------- options
    else if (kind == "options.open")
    {
        m_shell.options_open = true;

        if (payload.has("value"))
        {
            m_shell.options_page = static_cast<int>(value);
        }

        m_shell_changed();
    }
    else if (kind == "options.close")
    {
        m_shell.options_open = false;
        m_shell_changed();
    }
    else if (kind == "options.page")
    {
        m_shell.options_page = static_cast<int>(value);
        m_shell.options_search.clear();
        m_shell_changed();
    }
    else if (kind == "options.search")
    {
        m_shell.options_search = payload.as_string("value",
                                                   "");
        m_shell_changed();
    }
    else if (kind.compare(0,
                          9,
                          "settings.") == 0)
    {
        m_settings_file(kind,
                        payload);
    }
    else
    {
        return false;
    }

    return true;
}

/*
DApp::m_set_environment
  One of the window's own settings, set as its control posted it - and
what follows from it: every sheet drawn in a new theme or scheme, the
symbols tree's window opened or closed in every workspace. The settings
file keeps it.
*/
void DApp::m_set_environment(
    const option_set& _payload
)
{
    const std::string  path  = _payload.as_string("target",
                                                  "");
    const DEnvSetting* found = find_env_setting(path);

    if (found == nullptr)
    {
        return;
    }

    const int  theme  = m_shell.theme;
    const int  scheme = m_shell.scheme;
    const bool merged = m_shell.prefs.merged;

    found->write(m_shell,
                 _payload);

    if ( (m_shell.theme != theme) ||
         (m_shell.scheme != scheme) )
    {
        m_restyle();
    }

    if (m_shell.prefs.merged != merged)
    {
        for (DWorkspace& each : m_shell.workspaces)
        {
            each.tools[static_cast<std::size_t>(DTool::symbols)] =
                !m_shell.prefs.merged;
        }
    }

    remember(m_shell);
    m_shell_changed();

    return;
}

/*
DApp::m_restyle
  Every document drawn again in the window's theme and colour scheme.
*/
void DApp::m_restyle()
{
    DModel* const front = m_doc;

    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        m_doc = each.get();
        m_changed();
    }

    m_doc = front;

    return;
}

/*
DApp::m_zoom_key
  The window the zoom keys and menu act on: the one last in front, if it is
still one of this workspace's - else the document in front.
*/
std::string DApp::m_zoom_key() const
{
    const DWorkspace&  here   = m_shell.workspaces[m_shell.current];
    const std::string  prefix = "w" + format_dec(static_cast<DU64>(here.id)) +
                                ".";
    const std::string& last   = m_shell.focused;

    if (last.compare(0,
                     prefix.size(),
                     prefix) == 0)
    {
        return last;
    }

    for (int id : here.documents)
    {
        if (last == document_key(id))
        {
            return last;
        }
    }

    return document_key(m_doc->id);
}

/*
DApp::m_export_settings
  The window's settings and the sheet's preferences written to a settings
file, which is then first on the list the window keeps.
*/
void DApp::m_export_settings(
    const std::string& _path
)
{
    std::string error;

    if (_path.empty())
    {
        m_status("name the settings file first",
                 true);

        return;
    }

    if (!write_file(_path,
                    write_settings(m_shell,
                                   m_front().doc),
                    error))
    {
        m_status(error,
                 true);

        return;
    }

    keep_first(m_shell.prefs.settings_files,
               _path);
    remember(m_shell);
    m_shell_changed();
    m_status("the settings are in " + _path,
             false);

    return;
}

/*
DApp::m_import_settings
  A settings file read and applied: the window's settings at once, the
sheet's preferences as one step to undo; the file is then first on the list
the window keeps.
*/
void DApp::m_import_settings(
    const std::string& _path
)
{
    std::string                text;
    std::string                error;
    std::vector<DSettingValue> values;
    int                        sheet_values = 0;

    if (_path.empty())
    {
        m_status("name the settings file first",
                 true);

        return;
    }

    if ( (!read_file(_path,
                     text,
                     error)) ||
         (!read_settings(text,
                         values,
                         error)) )
    {
        m_status(_path + ": " + error,
                 true);

        return;
    }

    for (const DSettingValue& each : values)
    {
        // the window's, at once
        if (is_environment(each.path))
        {
            option_set made = each.payload;

            made.set("target",
                     each.path);
            m_set_environment(made);
        }
        else
        {
            ++sheet_values;
        }
    }

    // the sheet's, one step to undo
    if (sheet_values > 0)
    {
        m_edit(std::string(),
               [&values](DSheet& _sheet)
               {
                   for (const DSettingValue& each : values)
                   {
                       const DSetting* found = find_setting(each.path);

                       if ( (found != nullptr) &&
                            (!is_environment(each.path)) )
                       {
                           found->write(_sheet,
                                        each.payload);
                       }
                   }
               });
    }

    keep_first(m_shell.prefs.settings_files,
               _path);
    remember(m_shell);
    m_shell_changed();
    m_status("applied " + format_dec(values.size()) + " setting(s) from " +
                 _path,
             false);

    return;
}

/*
DApp::m_delete_settings_file
  A settings file on the list deleted, and taken off the list; the status
says when it could not be deleted.
*/
void DApp::m_delete_settings_file(
    std::size_t _index
)
{
    namespace fs = std::filesystem;

    std::vector<std::string>& files = m_shell.prefs.settings_files;
    const std::string         path  = files[_index];
    std::error_code           failed;

    fs::remove(utf8_path(path),
               failed);
    files.erase(files.begin() + static_cast<std::ptrdiff_t>(_index));
    remember(m_shell);
    m_shell_changed();

    if (failed)
    {
        m_status(path + " is off the list, but was not deleted: " +
                     failed.message(),
                 true);
    }
    else
    {
        m_status("deleted " + path,
                 false);
    }

    return;
}

/*
DApp::m_settings_file
  The settings files: the window's settings and the sheet's preferences
written to one, read from one and applied, and the files the window keeps
a list of - applied again, forgotten, or deleted. A file is kept on the
list while it is where it was written or read.
*/
void DApp::m_settings_file(
    const std::string& _kind,
    const option_set&  _payload
)
{
    std::vector<std::string>& files  = m_shell.prefs.settings_files;
    const long                index  = _payload.as_long("value",
                                                        -1);
    const bool                listed =
        ( (index >= 0) &&
          (static_cast<std::size_t>(index) < files.size()) );

    if (_kind == "settings.path")
    {
        m_shell.settings_path = _payload.as_string("value",
                                                   "");
        m_shell_changed();
    }
    else if (_kind == "settings.export")
    {
        m_export_settings(_payload.as_string("value",
                                             m_shell.settings_path));
    }
    else if (_kind == "settings.import")
    {
        m_import_settings(_payload.as_string("value",
                                             m_shell.settings_path));
    }
    else if (_kind == "settings.apply")
    {
        m_import_settings(listed ? files[static_cast<std::size_t>(index)]
                                 : std::string());
    }
    else if ( (_kind == "settings.forget") &&
              (listed) )
    {
        const std::string path = files[static_cast<std::size_t>(index)];

        files.erase(files.begin() + index);
        remember(m_shell);
        m_shell_changed();
        m_status(path + " is off the list, and still where it was",
                 false);
    }
    else if ( (_kind == "settings.delete") &&
              (listed) )
    {
        m_delete_settings_file(static_cast<std::size_t>(index));
    }

    return;
}

/*
DApp::m_fresh_document
  Where something opened goes: the document in front, if it is a new sheet
never touched or an example only looked at - else a new document beside
it.
*/
DModel& DApp::m_fresh_document()
{
    if ( ( (m_front().ui.pristine) ||
           (m_front().ui.browsing) ) &&
         (!m_front().ui.dirty) )
    {
        return m_front();
    }

    return m_open_document();
}

/*
DApp::m_close_workspace
  A workspace closed: its documents go to the workspace before it - or
after it, for the first - docked among the documents there, which comes
to the front. The window keeps one workspace at least.
*/
void DApp::m_close_workspace(
    std::size_t _index
)
{
    if ( (m_shell.workspaces.size() < 2) ||
         (_index >= m_shell.workspaces.size()) )
    {
        m_status("the window keeps one workspace at least",
                 true);

        return;
    }

    const DWorkspace  closing = m_shell.workspaces[_index];
    const std::size_t into    = (_index > 0) ? _index - 1 : 1;

    {
        DWorkspace& next = m_shell.workspaces[into];

        for (int id : closing.documents)
        {
            next.documents.push_back(id);
            next.placed.push_back(id);
        }

        if ( (closing.active != 0) &&
             (!closing.documents.empty()) )
        {
            next.active = closing.active;
        }
    }

    // its tool windows are forgotten with it
    for (int i = 0; i < TOOL_COUNT; ++i)
    {
        m_forget.push_back("###" + tool_window_key(closing.id,
                                                   static_cast<DTool>(i)));
    }

    m_shell.workspaces.erase(m_shell.workspaces.begin() +
                             static_cast<std::ptrdiff_t>(_index));

    const std::size_t now  = (into > _index) ? into - 1 : into;
    const DWorkspace& here = m_shell.workspaces[now];

    m_shell.current = now;
    m_doc           = nullptr;

    if (here.documents.empty())
    {
        m_to_workspace(now);
    }
    else
    {
        m_activate( (m_find_document(here.active) != nullptr)
                        ? here.active
                        : here.documents.back() );
    }

    m_status("closed " + closing.name +
                 (closing.documents.empty()
                      ? std::string()
                      : "; its sheets are in " + m_current().name),
             false);
    m_shell_changed();

    return;
}

/*
DApp::m_close_dialog
  A sheet with changes the user asked to close: saved first, closed with
its changes lost, or kept open.
*/
void DApp::m_close_dialog()
{
    const char* const title = "Close the sheet?##bitwisedom";

    if (m_closing_open)
    {
        ImGui::OpenPopup(title);
        m_closing_open = false;
    }

    if (!ImGui::BeginPopupModal(title,
                                nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    const DModel* closing = m_find_document(m_closing);

    if (closing == nullptr)
    {
        m_closing = 0;
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();

        return;
    }

    const float width = 110.0f * ui_scale();

    ImGui::Text("%s has changes that are not saved.",
                closing->ui.path.c_str());
    ImGui::TextDisabled("Save them before it closes?");
    ImGui::Separator();

    if (ImGui::Button("Save",
                      ImVec2(width,
                             0.0f)))
    {
        const int id = m_closing;

        m_activate(id);
        m_save_file();

        // saved: closed; not saved: open still, the status line says why
        if (!m_front().ui.dirty)
        {
            m_close_document(id,
                             true);
        }

        m_closing = 0;
        ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();

    if (ImGui::Button("Don't save",
                      ImVec2(width,
                             0.0f)))
    {
        const int id = m_closing;

        m_closing = 0;
        m_close_document(id,
                         true);
        ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();

    if ( (ImGui::Button("Cancel",
                        ImVec2(width,
                               0.0f))) ||
         (ImGui::IsKeyPressed(ImGuiKey_Escape,
                              false)) )
    {
        m_closing = 0;
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();

    return;
}

/*
DApp::m_naming_dialog
  The workspace in front, given a name: Enter or OK names it, Escape or
Cancel leaves it as it was.
*/
void DApp::m_naming_dialog()
{
    const char* const title = "Name the workspace##bitwisedom";
    bool              focus = false;

    if (m_naming_open)
    {
        ImGui::OpenPopup(title);
        m_naming_open = false;
        focus         = true;
    }

    if (!ImGui::BeginPopupModal(title,
                                nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    const float width = 110.0f * ui_scale();

    if (focus)
    {
        ImGui::SetKeyboardFocusHere();
    }

    ImGui::SetNextItemWidth(width * 3.0f);

    const bool entered = ImGui::InputText("##workspace.name",
                                          &m_naming_text,
                                          ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::Separator();

    if ( (ImGui::Button("OK",
                        ImVec2(width,
                               0.0f))) ||
         (entered) )
    {
        option_set made;

        made.set("value",
                 m_naming_text);
        post(event{ "workspace.rename", made });
        ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();

    if ( (ImGui::Button("Cancel",
                        ImVec2(width,
                               0.0f))) ||
         (ImGui::IsKeyPressed(ImGuiKey_Escape,
                              false)) )
    {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();

    return;
}

// --------------------------------------------------------------- selection

/*
DApp::m_select
  A plain click selects one row; Ctrl adds or removes one; Shift selects the
visible rows from the anchor to this one.
*/
void DApp::m_select(
    int _id,
    int _column
)
{
    const ImGuiIO&    io        = ImGui::GetIO();
    DUiState&         ui        = m_front().ui;
    std::vector<int>& selection = ui.selection;
    ui.grid_rect_rows.clear();
    ui.grid_rect_low  = -1;
    ui.grid_rect_high = -1;

    // the cursor's column: the one pressed in, or the one it was in
    const int column = (_column != CURSOR_NONE) ? _column
                     : (ui.cursor_row != 0)     ? ui.cursor_column
                                                : CURSOR_NAME;

    if ( (io.KeyShift) &&
         (ui.anchor != 0) )
    {
        const std::vector<int> order = visible_order(m_front());
        const auto             from  = std::find(order.begin(),
                                                 order.end(),
                                                 ui.anchor);
        const auto             to    = std::find(order.begin(),
                                                 order.end(),
                                                 _id);

        if ( (from != order.end()) &&
             (to != order.end()) )
        {
            selection.assign((from < to) ? from : to,
                             ((from < to) ? to : from) + 1);

            // the cursor stays on the anchor, the range runs to the row
            m_place_cursor(ui.anchor,
                           column,
                           _id,
                           column);

            return;
        }
    }

    if (io.KeyCtrl)
    {
        const auto found = std::find(selection.begin(),
                                     selection.end(),
                                     _id);

        if (found != selection.end())
        {
            selection.erase(found);
        }
        else
        {
            selection.insert(selection.begin(),
                             _id);
        }
    }
    else
    {
        selection.assign(1,
                         _id);
    }

    ui.anchor               = _id;
    m_front().preview_valid = false;
    m_place_cursor(_id,
                   column,
                   _id,
                   column);

    return;
}

/*
DApp::m_place_cursor
  The grid's cursor put on a cell, with the range from it to another -
itself, for one cell: the cells as the cursor names them. A run of Tabs
and End mode end with it.
*/
void DApp::m_place_cursor(
    int _row,
    int _column,
    int _to_row,
    int _to_column
)
{
    DUiState& ui = m_front().ui;

    ui.cursor_row    = _row;
    ui.cursor_column = _column;
    ui.from_row      = _row;
    ui.from_column   = _column;
    ui.to_row        = _to_row;
    ui.to_column     = _to_column;
    ui.tab_column    = CURSOR_NONE;
    ui.cursor_chose  = ui.selection.empty() ? 0 : ui.selection.front();
    ui.end_mode      = false;
    ++m_front().version;

    return;
}

/*
DApp::m_cursor_to
  The grid's cursor moved, as its keys move it, Excel's way: the cell it is
on, the range selected from one corner to the other - the cursor's own
cell when there are none - and the column a run of Tabs began in. The
rows of the sheet's the range covers - "rows", in the order the grid shows
them, or the corners' - are the selection, the cursor's first; the bits
it covers - "low" to "high" - are the block of cells selected, when it is
more than one cell. End mode ends with the move.
*/
void DApp::m_cursor_to(
    const option_set& _payload
)
{
    DUiState& ui     = m_front().ui;
    const int row    = static_cast<int>(_payload.as_long("row",
                                                         0));
    const int column = static_cast<int>(_payload.as_long("column",
                                                         CURSOR_NAME));

    ui.cursor_row    = row;
    ui.cursor_column = column;
    ui.from_row      = static_cast<int>(_payload.as_long("from_row",
                                                         row));
    ui.from_column   = static_cast<int>(_payload.as_long("from_column",
                                                         column));
    ui.to_row        = static_cast<int>(_payload.as_long("to_row",
                                                         row));
    ui.to_column     = static_cast<int>(_payload.as_long("to_column",
                                                         column));
    ui.tab_column    = static_cast<int>(_payload.as_long("tab",
                                                         CURSOR_NONE));
    ui.end_mode      = false;

    // the rows the range covers, of the sheet's
    const std::vector<int> covered = covered_rows(m_front().doc,
                                                  _payload,
                                                  ui.from_row,
                                                  ui.to_row);

    // the selection: the cursor's row first
    std::vector<int>& selection = ui.selection;

    selection.clear();

    if ( (row > 0) &&
         (find_row(m_front().doc,
                   row) != nullptr) )
    {
        selection.push_back(row);
    }

    for (int each : covered)
    {
        if (each != row)
        {
            selection.push_back(each);
        }
    }

    ui.anchor       = selection.empty() ? 0 : selection.front();
    ui.cursor_chose = ui.anchor;

    // the block of bits, for a range of more than one cell
    const long low  = _payload.as_long("low",
                                       -1);
    const long high = _payload.as_long("high",
                                       -1);
    const bool one  = ( (ui.from_row == ui.to_row) &&
                        (ui.from_column == ui.to_column) );

    if ( (!one)         &&
         (low >= 0)     &&
         (high >= low)  &&
         (!covered.empty()) )
    {
        ui.grid_rect_rows = covered;
        ui.grid_rect_low  = static_cast<int>(low);
        ui.grid_rect_high = static_cast<int>(high);
    }
    else
    {
        ui.grid_rect_rows.clear();
        ui.grid_rect_low  = -1;
        ui.grid_rect_high = -1;
    }

    m_front().preview_valid = false;
    ++m_front().version;

    return;
}

// ------------------------------------------------------------- rows: tree

/*
DApp::m_add_row
  A new row goes into the selected group, or beside the selected symbol,
or at the end of the sheet. A bit takes the lowest bit its group leaves
free; a range starts there, one bit wide; a value is placed in the range
selected, or the nearest range before it.
*/
void DApp::m_add_row(
    int _kind
)
{
    const DRow* selected = inspected(m_front());
    const int   parent   = (selected != nullptr) ? selected->id : 0;
    DRow        made     = new_row(m_shell.prefs);

    if (_kind < 0)
    {
        made.kind = DRowKind::group;
        made.name = fresh_name(m_front().doc,
                               made.kind,
                               made.def);
    }
    else
    {
        made.def  = static_cast<DDefKind>(std::clamp(_kind,
                                                     0,
                                                     DEF_KIND_COUNT - 1));
        made.name = fresh_name(m_front().doc,
                               made.kind,
                               made.def);

        const int free = next_free_bit(m_front().doc,
                                       parent);

        switch (made.def)
        {
            case DDefKind::bit:
                made.bit = (free < 0) ? 0 : free;
                break;

            case DDefKind::range:
                made.name_children = true;
                made.lsb           = (free < 0) ? 0 : free;
                made.width         = 1;
                break;

            case DDefKind::field_value:
            {
                const std::vector<int> ranges = range_choices(m_front().doc);

                // the selected range, else the last range in the sheet
                if ( (selected != nullptr)                 &&
                     (selected->kind == DRowKind::symbol)  &&
                     (selected->def == DDefKind::range) )
                {
                    made.field = selected->id;
                }
                else if (!ranges.empty())
                {
                    made.field = ranges.back();
                }

                break;
            }

            case DDefKind::literal:
                break;

            case DDefKind::expression:
                made.expr = "0";
                break;

            case DDefKind::macro:
                made.params = "x";
                made.body   = "(x)";
                break;
        }
    }

    int added = 0;

    m_edit(std::string(),
           [&added, parent, &made](DSheet& _sheet)
           {
               added = insert_row(_sheet,
                                  parent,
                                  -1,
                                  made);
           });

    if (added != 0)
    {
        m_front().ui.selection.assign(1,
                                      added);
        m_front().ui.anchor = added;
        ++m_front().version;
    }

    return;
}

/*
DApp::m_add_child
  A name entered in the "Add child..." field under a group's or a range's
rows is a bit of that name, at the lowest bit there that is free - or, in
a range with none free, at the range's own lowest bit, where the collision
shows. The name is tried on a copy of the sheet first: one that is not a C
identifier once its affixes are added, or that is another symbol's, is
refused as a rename would be, and the field gets it back to be put right.
Either way the field has the keyboard again, for the next name.
*/
void DApp::m_add_child(
    int                _parent,
    const std::string& _text
)
{
    const std::size_t first = _text.find_first_not_of(" \t\r\n");
    const std::size_t last  = _text.find_last_not_of(" \t\r\n");

    // nothing was typed
    if (first == std::string::npos)
    {
        return;
    }

    const std::string name   = _text.substr(first,
                                            last - first + 1);
    const DRow* const holder = find_row(m_front().doc,
                                        _parent);

    // the field's group or range has gone, or holds rows no more
    if ( (holder == nullptr) ||
         (!can_contain(*holder)) )
    {
        m_status("there is no group or range to add " + name + " to",
                 true);

        return;
    }

    DRow made = new_row(m_shell.prefs);

    made.def  = DDefKind::bit;
    made.name = name;
    made.bit  = place_bit(m_front().doc,
                          _parent);

    DTrial    tried = try_insert(m_front().doc,
                                 _parent,
                                 -1,
                                 made);
    const int added = tried.added;

    // refused: the field has the name back, and the status line says why
    if (!tried.refused.empty())
    {
        m_front().ui.adding_to    = _parent;
        m_front().ui.adding_text  = _text;
        m_front().ui.adding_focus = true;
        ++m_front().version;
        m_status(tried.refused,
                 true);

        return;
    }

    const std::string said = tried.named.find(added)->full + " added, at "
                             "bit " + format_dec(static_cast<DU64>(made.bit));

    m_edit(std::string(),
           [&tried](DSheet& _sheet)
           {
               _sheet = std::move(tried.result);
           });

    m_front().ui.selection.assign(1,
                                  added);
    m_front().ui.anchor    = added;
    m_front().ui.adding_to = _parent;
    m_front().ui.adding_text.clear();
    m_front().ui.adding_focus = true;
    ++m_front().version;
    m_status(said,
             false);

    return;
}

/*
DApp::m_delete_rows
  The selection's rows removed as one step; the selection is then empty, and the
status bar counts them.
*/
void DApp::m_delete_rows()
{
    const std::vector<int> doomed = m_front().ui.selection;

    if (doomed.empty())
    {
        return;
    }

    m_edit(std::string(),
           [&doomed](DSheet& _sheet)
           {
               (void)remove_rows(_sheet,
                                 doomed);
           });

    m_front().ui.selection.clear();
    m_status(format_dec(doomed.size()) + " row(s) deleted",
             false);

    return;
}

/*
DApp::m_duplicate_rows
  The selection's rows copied as one step, and the copies selected in their
place.
*/
void DApp::m_duplicate_rows()
{
    const std::vector<int> originals = m_front().ui.selection;
    std::vector<int>       copies;

    if (originals.empty())
    {
        return;
    }

    m_edit(std::string(),
           [&originals, &copies](DSheet& _sheet)
           {
               copies = ::bitwisedom::duplicate_rows(_sheet,
                                                     originals);
           });

    m_front().ui.selection = copies;
    ++m_front().version;

    return;
}

/*
DApp::m_move_row_by
  The inspected row moved _step places among its siblings as one step; the
status bar says when the rows are sorted, since a sorted grid does not show the
move.
*/
void DApp::m_move_row_by(
    int _step
)
{
    const DRow* selected = inspected(m_front());

    if (selected == nullptr)
    {
        return;
    }

    const int id = selected->id;

    m_edit(std::string(),
           [id, _step](DSheet& _sheet)
           {
               (void)move_by(_sheet,
                             id,
                             _step);
           });

    m_sorted_note();

    return;
}

/*
DApp::m_sorted_note
  While the rows are shown sorted, a row moved by hand moves in the sheet
-- and the header - but is shown where the sort puts it: the status line
says so.
*/
void DApp::m_sorted_note()
{
    if (m_front().doc.grid.sort_by != DSortKey::sheet)
    {
        m_status("moved in the sheet's own order; the rows are shown sorted - "
                 "Make it the sheet's own order, on the Sort menu, to order "
                 "them by hand",
                 false);
    }

    return;
}

/*
DApp::m_drop_row
  A row dropped on a group goes to the end of it; dropped on a symbol, it
goes just before that symbol, in that symbol's group.
*/
void DApp::m_drop_row(
    int _dragged,
    int _onto
)
{
    const DRow* const onto = find_row(m_front().doc,
                                      _onto);

    if ( (onto == nullptr) ||
         (_dragged == _onto) )
    {
        return;
    }

    int parent = _onto;
    int index  = -1;

    if (!can_contain(*onto))
    {
        const DRow* holder = parent_of(m_front().doc,
                                       _onto);

        if (holder == nullptr)
        {
            return;
        }

        parent = holder->id;

        for (std::size_t i = 0; i < holder->children.size(); ++i)
        {
            if (holder->children[i].id == _onto)
            {
                index = static_cast<int>(i);
            }
        }
    }

    bool moved = false;

    m_edit(std::string(),
           [&moved, _dragged, parent, index](DSheet& _sheet)
           {
               moved = move_row(_sheet,
                                _dragged,
                                parent,
                                index);
           });

    if (!moved)
    {
        m_status("a group cannot be moved into itself",
                 true);
    }
    else
    {
        m_sorted_note();
    }

    return;
}

// --------------------------------------------------------------- rows: edit

namespace
{

/*
write_field
  One of a row's fields, as the inspector edits it - or the Add node
window, its row in the making: by its name, from the event's payload. A
range or a byte is worked out in the sheet the row is in, and a value's
default bias from its field's width there.
  Long on purpose: a dispatch over the row's fields, a case for each.
*/
void
write_field(
    DRow&              _row,
    const std::string& _field,
    const option_set&  _payload,
    const DSheet&      _sheet,
    const DResolution& _res
)
{
    DRow&                  r      = _row;
    const std::string&     field  = _field;
    const long             number = _payload.as_long("value",
                                                     0);
    const bool             flag   = _payload.as_bool("value",
                                                     false);
    const std::string      text   = _payload.as_string("value",
                                                       "");
    const std::vector<int> ranges = range_choices(_sheet);

    if      (field == "name")       { r.name       = text; }
    else if (field == "short")      { r.short_name = text; }
    else if (field == "note")       { r.note       = text; }
    else if (field == "prefix")     { r.prefix     = text; }
    else if (field == "suffix")     { r.suffix     = text; }
    else if (field == "expr")       { r.expr       = text; }
    else if (field == "params")     { r.params     = text; }
    else if (field == "body")       { r.body       = text; }
    else if (field == "emit")       { r.emit       = flag; }
    else if (field == "collapsed")  { r.collapsed  = flag; }
    else if (field == "isolate")    { r.isolate    = flag; }
    else if (field == "name_children") { r.name_children = flag; }
    else if (field == "exclusive")  { r.exclusive  = flag; }
    else if (field == "negative")   { r.negative   = flag; }
    else if (field == "callable")   { r.callable   = flag; }
    else if (field == "digits")
    {
        r.digits = static_cast<int>(std::clamp<long>(number, 0, 64));
    }
    else if (field == "auto_colour")
    {
        r.colour      = 0;
        r.transparent = false;
    }
    else if (field == "transparent")
    {
        r.transparent = flag;
    }
    else if (field == "bit")
    {
        r.bit = static_cast<int>(number);
    }
    else if (field == "lsb")
    {
        r.lsb = static_cast<int>(number);
    }
    else if (field == "width")
    {
        r.width = static_cast<int>(number);
    }
    else if (field == "msb")
    {
        r.width = static_cast<int>(number) - r.lsb + 1;
    }
    else if ( (field == "byte_low") ||
              (field == "byte_high") )
    {
        int low  = 0;
        int high = 0;
        int keep = 0;
        int top  = 0;

        byte_bits(_sheet,
                  static_cast<int>(number),
                  low,
                  high);

        // the byte named and the end of the range not named
        if (field == "byte_low")
        {
            keep    = r.lsb + r.width - 1;
            top     = std::max(keep,
                               high);
            r.lsb   = std::min(low,
                               keep);
            r.width = top - r.lsb + 1;
        }
        else
        {
            keep    = r.lsb;
            r.lsb   = std::min(keep,
                               low);
            r.width = std::max(high,
                               keep) - r.lsb + 1;
        }
    }
    else if (field == "def")
    {
        r.def = static_cast<DDefKind>(
            std::clamp<long>(number, 0, DEF_KIND_COUNT - 1));

        // a value with nowhere to go takes the last range
        if ( (r.def == DDefKind::field_value)  &&
             (r.field == 0)                    &&
             (!ranges.empty()) )
        {
            r.field = ranges.back();
        }
    }
    else if (field == "field")
    {
        // choice 0 is "its own bits"; the rest are the ranges
        r.field = ( (number > 0) &&
                    (static_cast<std::size_t>(number) <=
                     ranges.size()) )
                      ? ranges[static_cast<std::size_t>(number) - 1]
                      : 0;
    }
    else if (field == "encoding")
    {
        r.enc = static_cast<DEncoding>(
            std::clamp<long>(number, 0, ENCODING_COUNT - 1));

        if ( (r.enc == DEncoding::offset_binary) &&
             (r.bias == 0) )
        {
            const DResolvedRow* field_row = _res.find(r.field);
            const int           width     =
                (field_row != nullptr) ? field_row->span_width
                                       : r.width;

            r.bias = default_bias(width);
        }
    }
    else if (field == "bias")
    {
        r.bias = number;
    }
    else if (field == "number")
    {
        const DParsedInteger parsed = parse_integer(text);

        if (parsed.ok)
        {
            r.number = static_cast<DI64>(parsed.value);
        }
    }
    else if (field == "literal")
    {
        const DParsedWide parsed = parse_wide(text);

        if (parsed.ok)
        {
            r.literal  = parsed.value;
            r.negative = parsed.negative;
        }
    }
    else if (field == "radix")
    {
        r.fmt = static_cast<DRadix>(
            std::clamp<long>(number, 0, 5) - 1);
    }
    else if (field == "int_suffix")
    {
        r.suf = static_cast<DIntSuffix>(
            std::clamp<long>(number, 0, 4) - 1);
    }
    else if (field == "colour")
    {
        r.transparent = false;
        r.colour      = make_rgba(static_cast<float>(_payload.as_double("r",
                                                                        1.0)),
                                  static_cast<float>(_payload.as_double("g",
                                                                        1.0)),
                                  static_cast<float>(_payload.as_double("b",
                                                                        1.0)),
                                  static_cast<float>(_payload.as_double("a",
                                                                        1.0)));
    }

    return;
}

}  // anonymous namespace

/*
DApp::m_row_edit
  One of a row's fields, by the event's kind after "row.", written by
write_field as a step keyed by the row and the field: typing into one field is
one step to undo. Its range or byte is worked out in the sheet as resolved
before the change.
*/
void DApp::m_row_edit(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;
    const int          id      =
        static_cast<int>(payload.as_long("target",
                                         0));
    const std::string  field   = kind.substr(4);

    if (find_row(m_front().doc,
                 id) == nullptr)
    {
        return;
    }

    const DResolution& res = m_front().res;

    m_edit("row." + field + ":" + format_dec(static_cast<DU64>(id)),
           [&](DSheet& _sheet)
           {
               write_field(*find_row(_sheet,
                                     id),
                           field,
                           payload,
                           _sheet,
                           res);
           });

    return;
}

// --------------------------------------------------------------- rows: grid

/*
DApp::m_grid_toggle
  What a click on a cell means depends on the row: a literal flips the bit;
a bit symbol moves to it; a value flips the bit within its field and is
read back as a number; a range stretches to take the bit in (a drag sets a
range exactly). Expressions and macros are defined by their text, and a
click leaves them be.
*/
void DApp::m_grid_toggle(
    int _id,
    int _bit
)
{
    const DRow*         source   = find_row(m_front().doc,
                                            _id);
    const DResolvedRow* resolved = m_front().res.find(_id);

    if ( (source == nullptr)                 ||
         (resolved == nullptr)               ||
         (source->kind != DRowKind::symbol)  ||
         (_bit < 0)                          ||
         (_bit >= m_front().doc.width) )
    {
        return;
    }

    if ( (source->def == DDefKind::expression) ||
         (source->def == DDefKind::macro) )
    {
        m_status(source->name + " is defined by its text; edit it in the "
                 "inspector",
                 false);

        return;
    }

    if ( (source->def == DDefKind::field_value) &&
         ( (_bit < resolved->span_lsb) ||
           (_bit >= resolved->span_lsb + resolved->span_width) ) )
    {
        m_status(source->name + "'s bits are its field's",
                 false);

        return;
    }

    const int lsb   = resolved->span_lsb;
    const int width = resolved->span_width;

    m_edit("grid:" + format_dec(static_cast<DU64>(_id)),
           [_id, _bit, lsb, width, resolved](DSheet& _sheet)
           {
               DRow& r = *find_row(_sheet,
                                   _id);

               switch (r.def)
               {
                   case DDefKind::bit:
                       r.bit = _bit;
                       break;

                   case DDefKind::range:
                   {
                       // a click outside the range stretches it to the bit
                       const int high = std::max(r.lsb + r.width - 1,
                                                 _bit);

                       r.lsb   = std::min(r.lsb,
                                          _bit);
                       r.width = high - r.lsb + 1;
                       break;
                   }

                   case DDefKind::literal:
                       // the bits as they are shown, one flipped: a
                       // negative number becomes the bits it showed
                       r.literal = resolved->bits;
                       r.literal.set(_bit,
                                     !resolved->bits.test(_bit));
                       r.negative = false;
                       break;

                   case DDefKind::field_value:
                   {
                       const DU64 bits = resolved->bits.field(lsb,
                                                              width) ^
                                      range_mask(_bit - lsb,
                                                 1);

                       r.number = decode(r.enc,
                                         width,
                                         r.bias,
                                         bits);
                       break;
                   }

                   default:
                       break;
               }
           });

    return;
}

/*
DApp::m_grid_span
  A run of bits a stroke across the grid's cells covers: for a range, its bits
become the run; for a literal, the run is set or cleared in the value as it is
shown. The step is keyed by the row, so a stroke dragged on is one step.
*/
void DApp::m_grid_span(
    int  _id,
    int  _low,
    int  _high,
    bool _set
)
{
    const DRow* const source = find_row(m_front().doc,
                                        _id);
    const int         low    = std::min(_low,
                                        _high);
    const int         high   = std::max(_low,
                                        _high);

    if ( (source == nullptr)  ||
         (low < 0)            ||
         (high >= m_front().doc.width) )
    {
        return;
    }

    const DResolvedRow* resolved = m_front().res.find(_id);
    const DWide         shown    = (resolved != nullptr) ? resolved->bits
                                                         : DWide();

    m_edit("grid:" + format_dec(static_cast<DU64>(_id)),
           [_id, low, high, _set, &shown](DSheet& _sheet)
           {
               DRow& r = *find_row(_sheet,
                                   _id);

               if (r.def == DDefKind::range)
               {
                   r.lsb   = low;
                   r.width = high - low + 1;
               }
               else if (r.def == DDefKind::literal)
               {
                   // the bits as they are shown, a run set or cleared
                   const DWide span = DWide::run(low,
                                                 high - low + 1);

                   r.literal  = _set ? (shown | span)
                                     : (shown & complement(span,
                                                           MAX_WIDTH));
                   r.negative = false;
               }
           });

    return;
}

/*
DApp::m_collapse_segment
  A user's segment collapses and expands in place. An automatic one - a
byte, say - has nothing to keep the state in, so clicking it makes it a
segment of the user's, collapsed, named for its bits.
*/
void DApp::m_collapse_segment(
    const option_set& _payload
)
{
    const long index = _payload.as_long("value",
                                        -1);
    const int  lsb   = static_cast<int>(_payload.as_long("lsb",
                                                         0));
    const int  msb   = static_cast<int>(_payload.as_long("msb",
                                                         0));

    m_quietly([index, lsb, msb](DSheet& _sheet)
              {
                  if ( (index >= 0) &&
                       (static_cast<std::size_t>(index) <
                        _sheet.segments.size()) )
                  {
                      DColumnSegment& segment =
                          _sheet.segments[static_cast<std::size_t>(index)];
                      segment.collapsed = !segment.collapsed;

                      return;
                  }

                  DColumnSegment made;
                  made.name      = format_dec(static_cast<DU64>(msb)) + ":" +
                                   format_dec(static_cast<DU64>(lsb));
                  made.lsb       = lsb;
                  made.msb       = msb;
                  made.collapsed = true;
                  _sheet.segments.push_back(made);
              });

    return;
}

// ------------------------------------------------------------ the console

namespace
{

// QUIET
//   constant: what the window tells itself, not what the user did: the
// console lists none of it.
const char* const QUIET[] = { "window.focus", "window.arranged" };

/**
 * @brief One of an action's values, as the console writes it.
 *
 * @param[in] _value  the value.
 * @return a flag's word, a number's digits, or a text quoted and cut to 48
 *         characters, its line breaks made spaces.
 */
std::string
value_text(
    const ::djinterp::DOptionValue& _value
)
{
    if (const bool* const flag = std::get_if<bool>(&_value))
    {
        return *flag ? "true" : "false";
    }

    if (const long* const whole = std::get_if<long>(&_value))
    {
        return std::to_string(*whole);
    }

    if (const double* const real = std::get_if<double>(&_value))
    {
        char written[32];  // filled before it is read

        std::snprintf(written,
                      sizeof(written),
                      "%g",
                      *real);

        return written;
    }

    const std::string& text = std::get<std::string>(_value);
    std::string        line = text.substr(0,
                                          48);

    std::replace(line.begin(),
                 line.end(),
                 '\n',
                 ' ');

    return "\"" + line + ( (text.size() > 48) ? "...\"" : "\"" );
}

}  // anonymous namespace

/*
DApp::m_note_action
  What the user did, kept for the console: the action's name, what it
carried - but the document it came from, which the console names as the
sheet - and when; not what the window does by itself, as a sheet arrives
or a window takes the keyboard. The same action again, on the same
target, is one action more times over: a drag, a slider, a name typed
letter by letter. Only so many are kept, the oldest let go first.
*/
void DApp::m_note_action(
    const event& _event
)
{
    for (const char* each : QUIET)
    {
        if (_event.kind == each)
        {
            return;
        }
    }

    // the grid fitting its columns to a sheet just arrived
    if (_event.payload.as_bool("arriving",
                               false))
    {
        return;
    }

    std::string detail;

    for (const auto& entry : _event.payload.m_entries)
    {
        if (entry.first == "document")
        {
            continue;
        }

        detail += (detail.empty() ? "" : ", ") + entry.first + " " +
                  value_text(entry.second);
    }

    const long           owner    = _event.payload.as_long("document",
                                                           0);
    const DModel*        found    = (owner != 0)
                                        ? document(static_cast<int>(owner))
                                        : m_doc;
    const std::string    path     = (found != nullptr) ? found->ui.path
                                                       : std::string();
    const std::string    sheet    = path.substr(path.find_last_of("/\\") + 1);
    const std::time_t    now      = std::time(nullptr);
    std::tm              held     = std::tm();
    const std::tm* const local    = d_localtime(&now,
                                                &held);
    char                 when[16] = "";

    if (local != nullptr)
    {
        (void)std::strftime(when,
                            sizeof(when),
                            "%H:%M:%S",
                            local);
    }

    std::vector<DActionEntry>&            actions = m_shell.actions;
    const ::djinterp::DOptionValue* const target  =
        _event.payload.find("target");

    // the same action again, on the same target: one more time
    if ( (!actions.empty())                    &&
         (actions.back().kind == _event.kind)  &&
         (actions.back().sheet == sheet)       &&
         ( (actions.back().detail == detail)  ||
           ( (target != nullptr)  &&
             (detail.find("target " + value_text(*target)) !=
              std::string::npos)  &&
             (actions.back().detail.find("target " + value_text(*target)) !=
              std::string::npos) ) ) )
    {
        ++actions.back().times;
        actions.back().detail = detail;
        actions.back().when   = when;
    }
    else
    {
        actions.push_back(DActionEntry{ when, _event.kind, detail, sheet, 1 });

        if (actions.size() > ACTIONS_KEPT)
        {
            actions.erase(actions.begin());
        }
    }

    return;
}

// ------------------------------------------------------------- Add node

/*
DApp::m_node_edit
  The Add node window: "node.open" opens it on the document the event is
from, its row going into group or range "value" - 0 for the sheet's own
rows; "node.close" closes it. "node.kind" makes its row another kind, by
NODE_KINDS' index; "node.parent", by container_choices' index, puts it in
another group or range; "node.first", first there or last. Every other
"node.FIELD" is one of the row's fields, as the inspector's "row.FIELD"
is. "node.add" adds the row - "close" closing the window after - and the
window starts the next. Nothing but the add is a step to undo.
*/
void DApp::m_node_edit(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;
    const std::string  field   = kind.substr(5);
    DNodeDraft&        n       = m_front().ui.node;

    if (field == "open")
    {
        // into the group or range named, or the one the row selected is,
        // or is in
        int         into     = static_cast<int>(payload.as_long("value",
                                                                0));
        const DRow* selected = inspected(m_front());

        if ( (!payload.has("value")) &&
             (selected != nullptr) )
        {
            const DRow* holder = can_contain(*selected)
                                    ? selected
                                    : parent_of(m_front().doc,
                                                selected->id);

            into = (holder != nullptr) ? holder->id : 0;
        }

        m_open_node(into);

        return;
    }

    if (field == "close")
    {
        m_shell.node_open = false;
        m_shell_changed();

        return;
    }

    if (field == "add")
    {
        m_add_node(payload.as_bool("close",
                                   false));

        return;
    }

    if (field == "kind")
    {
        const long chosen = std::clamp<long>(payload.as_long("value",
                                                             0),
                                             0,
                                             NODE_KIND_COUNT - 1);

        n.draft    = node_of_kind(new_row(m_shell.prefs),
                                  n.draft,
                                  chosen,
                                  m_front().doc,
                                  n.parent);
        n.bits_set = false;
    }
    else if (field == "parent")
    {
        const std::vector<int> choices = container_choices(m_front().doc);
        const long             index   = payload.as_long("value",
                                                         0);

        n.parent   = ( (index >= 0) &&
                       (static_cast<std::size_t>(index) < choices.size()) )
                         ? choices[static_cast<std::size_t>(index)]
                         : 0;
        n.bits_set = false;
    }
    else if (field == "first")
    {
        n.first = (payload.as_long("value",
                                   0) != 0);
    }
    else
    {
        write_field(n.draft,
                    field,
                    payload,
                    m_front().doc,
                    m_front().res);

        n.bits_set = ( (n.bits_set)           ||
                       (field == "bit")       ||
                       (field == "lsb")       ||
                       (field == "width")     ||
                       (field == "msb")       ||
                       (field == "byte_low")  ||
                       (field == "byte_high") );
    }

    m_refresh_node();
    ++m_front().version;

    return;
}

/*
DApp::m_open_node
  The Add node window, open on the document in front, its row going into a
group or range - a bit, at the next bit free there, until another kind is
chosen; one already being made keeps what it has, in its new place. It is
brought to the front.
*/
void DApp::m_open_node(
    int _parent
)
{
    DNodeDraft&       n      = m_front().ui.node;
    const DRow* const holder = find_row(m_front().doc,
                                        _parent);

    if ( (n.fresh.empty()) &&
         (n.draft.name.empty()) )
    {
        n.draft     = new_row(m_shell.prefs);
        n.draft.def = DDefKind::bit;
    }

    n.parent   = ( (holder != nullptr) &&
                   (can_contain(*holder)) ) ? _parent : 0;
    n.bits_set = false;

    m_shell.node_open  = true;
    m_shell.node_raise = true;
    m_refresh_node();
    ++m_front().version;
    m_shell_changed();

    return;
}

/*
DApp::m_refresh_node
  What the row in the making comes to: put in a copy of the sheet where it
would go - at the next bit free there, unless its bits were chosen - and
the copy resolved. A name that is not a C identifier once its affixes are
added, or that is another symbol's, is why it would be refused; the issues
the copy finds with it are shown with it.
*/
void DApp::m_refresh_node()
{
    DNodeDraft& n = m_front().ui.node;

    // its group gone: the sheet's own rows
    if (n.parent != 0)
    {
        const DRow* const holder = find_row(m_front().doc,
                                            n.parent);

        if ( (holder == nullptr) ||
             (!can_contain(*holder)) )
        {
            n.parent = 0;
        }
    }

    // its bits: the next free, until it is given its own
    if ( (!n.bits_set) &&
         (n.draft.kind == DRowKind::symbol) )
    {
        n.draft.bit = place_bit(m_front().doc,
                                n.parent);
        n.draft.lsb = n.draft.bit;
    }

    // the name it takes when none is typed
    n.fresh = fresh_name(m_front().doc,
                         n.draft.kind,
                         n.draft.def);

    // tried on a copy, resolved with the colours the window shows
    DRow made = n.draft;

    if (made.name.empty())
    {
        made.name = n.fresh;
    }

    const DTrial              tried = try_insert(m_front().doc,
                                                 n.parent,
                                                 n.first ? 0 : -1,
                                                 made,
                                                 m_front().shown.colours);
    const DResolvedRow* const found = tried.named.find(tried.added);

    n.resolves = (found != nullptr);
    n.issues   = tried.issues;
    n.refused  = tried.refused;

    if (found != nullptr)
    {
        n.resolved = *found;
    }

    return;
}

/*
DApp::m_add_node
  The row in the making, added where it goes: one step to undo, selected,
and said on the status line. The window starts the next - the same kind,
in the same place, at the next bit free, with no name typed - or closes.
A row it would refuse is not added; the status line says why.
*/
void DApp::m_add_node(
    bool _close
)
{
    DNodeDraft& n = m_front().ui.node;

    m_refresh_node();

    if (!n.refused.empty())
    {
        m_status(n.refused,
                 true);
        ++m_front().version;

        return;
    }

    DRow made = n.draft;

    if (made.name.empty())
    {
        made.name = n.fresh;
    }

    const int  parent = n.parent;
    const bool first  = n.first;
    int        added  = 0;

    m_edit(std::string(),
           [&added, &made, parent, first](DSheet& _sheet)
           {
               added = insert_row(_sheet,
                                  parent,
                                  first ? 0 : -1,
                                  made);
           });

    const DResolvedRow* found = m_front().res.find(added);
    std::string         said  =
        ( (found != nullptr) &&
          (!found->full.empty()) ) ? found->full
                                   : made.name;

    said += " added";

    if ( (made.kind == DRowKind::symbol) &&
         (made.def == DDefKind::bit) )
    {
        said += ", at bit " + format_dec(static_cast<DU64>(made.bit));
    }

    if (added != 0)
    {
        m_front().ui.selection.assign(1,
                                      added);
        m_front().ui.anchor = added;
        ++n.added;
    }

    m_status(said,
             false);

    // the next: no name typed, at the next bit free
    n.draft.name.clear();
    n.draft.short_name.clear();
    n.draft.note.clear();
    n.bits_set = false;
    m_refresh_node();
    ++m_front().version;

    if (_close)
    {
        m_shell.node_open = false;
        m_shell_changed();
    }

    return;
}

// ------------------------------------------------------- the special rows

/*
DApp::m_special_edit
  The probe and usage rows: where each is shown, and how many. Each names a
special row by its id, "value". "special.place" puts it "place" - "top",
"bottom" or "tree" - and, among the rows, before row "before", or at the
end of group "parent"'s rows; "ahead" is the special row it is put before
in their order, 0 for last. "special.duplicate" adds another of its kind
just after it, placed as it is; "special.remove" takes it away - the last
of its kind is hidden instead, and keeps its place. Each shows its kind,
and is one step to undo.
*/
void DApp::m_special_edit(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;
    const int          id      = static_cast<int>(payload.as_long("value",
                                                                  0));
    const DSpecialRow* found   = find_special(m_front().doc.grid,
                                              id);

    if (found == nullptr)
    {
        return;
    }

    const DSpecialKind of   = found->kind;
    const char* const  what = (of == DSpecialKind::probe) ? "probe"
                                                          : "usage";

    // shown
    //   the grid's switch for every row of the kind.
    auto shown = [of](DGridSettings& _grid) -> bool&
    {
        return (of == DSpecialKind::probe) ? _grid.show_probe
                                           : _grid.show_usage;
    };

    if (kind == "special.place")
    {
        const std::string   where  = payload.as_string("place",
                                                       "bottom");
        const DSpecialPlace place  =
            (where == "top")  ? DSpecialPlace::top
          : (where == "tree") ? DSpecialPlace::tree
                              : DSpecialPlace::bottom;
        const int           parent = static_cast<int>(payload.as_long("parent",
                                                                      0));
        const int           before = static_cast<int>(payload.as_long("before",
                                                                      0));
        const int           ahead  = static_cast<int>(payload.as_long("ahead",
                                                                      0));

        m_edit(std::string(),
               [&](DSheet& _sheet)
               {
                   (void)place_special(_sheet.grid,
                                       id,
                                       place,
                                       parent,
                                       before,
                                       ahead);
                   shown(_sheet.grid) = true;
                   (void)settle_specials(_sheet);
               });

        m_status(std::string("the ") + what + " row " +
                     ( (place == DSpecialPlace::top)    ? "pinned to the top"
                     : (place == DSpecialPlace::bottom) ? "pinned to the bottom"
                     : (of == DSpecialKind::usage)
                           ? "placed among the rows: in a group, it counts "
                             "the group's"
                           : "placed among the rows" ),
                 false);
    }
    else if (kind == "special.duplicate")
    {
        m_edit(std::string(),
               [&](DSheet& _sheet)
               {
                   (void)add_special(_sheet.grid,
                                     of,
                                     id);
                   shown(_sheet.grid) = true;
               });

        int count = 0;

        for (const DSpecialRow& each : m_front().doc.grid.specials)
        {
            count += (each.kind == of) ? 1 : 0;
        }

        m_status(std::string("another ") + what + " row: " +
                     format_dec(static_cast<DU64>(count)) +
                     ( (of == DSpecialKind::probe) ? ", all showing the one "
                                                     "probe"
                                                   : " now" ),
                 false);
    }
    else if (kind == "special.remove")
    {
        m_edit(std::string(),
               [&](DSheet& _sheet)
               {
                   (void)remove_special(_sheet.grid,
                                        id);
               });

        m_status(std::string("the ") + what + " row removed",
                 false);
    }

    return;
}

// ------------------------------------------------------- the display rules

/*
DApp::m_display_region
  "display.set": a part of what the grid shows - digits, names, colours -
shown or hidden over a region: rows, by id, as "rows" lists them ("" for
every row), from bit "lsb" to "msb" (every bit when msb is below lsb),
"value" 1 shown, 0 hidden, -1 as the rest of the grid; "only" there and
nowhere else. "display.reset": the region given back to the grid, every
part. One step to undo.
*/
void DApp::m_display_region(
    const option_set& _payload,
    bool              _reset
)
{
    const std::vector<int> rows  = listed_ids(_payload.as_string("rows",
                                                                 ""));
    const int              lsb   = static_cast<int>(_payload.as_long("lsb",
                                                                     0));
    const int              msb   = static_cast<int>(_payload.as_long("msb",
                                                                     -1));
    const int              part  = static_cast<int>(
        std::clamp(_payload.as_long("part",
                                    0),
                   0L,
                   static_cast<long>(SHOWN_PART_COUNT - 1)));
    const int              value = static_cast<int>(_payload.as_long("value",
                                                                     1));
    const bool             only  = _payload.as_bool("only",
                                                    false);

    m_edit(std::string(),
           [&](DSheet& _sheet)
           {
               // every part, as the grid shows it
               if (_reset)
               {
                   for (int i = 0; i < SHOWN_PART_COUNT; ++i)
                   {
                       set_shown(_sheet.grid,
                                 rows,
                                 lsb,
                                 msb,
                                 static_cast<DShownPart>(i),
                                 -1,
                                 false);
                   }

                   return;
               }

               set_shown(_sheet.grid,
                         rows,
                         lsb,
                         msb,
                         static_cast<DShownPart>(part),
                         value,
                         only);
           });

    return;
}

/*
DApp::m_display_rule_part
  "display.edit": one part of one rule, "target" "N.P", from the Display
window's combo - 0 as the grid, 1 shown, 2 hidden; a rule left setting
nothing goes. One step to undo.
*/
void DApp::m_display_rule_part(
    const option_set& _payload
)
{
    const std::string target = _payload.as_string("target",
                                                  "");
    const std::size_t dot    = target.find('.');

    if (dot == std::string::npos)
    {
        return;
    }

    const long        index  = static_cast<long>(
        parse_integer(target.substr(0,
                                    dot)).value);
    const long        part   = static_cast<long>(
        parse_integer(target.substr(dot + 1)).value);
    const long        choice = _payload.as_long("value",
                                                0);
    const int         value  = (choice == 1) ? 1 : ( (choice == 2) ? 0 : -1 );
    const std::size_t held   = m_front().doc.grid.rules.size();

    if ( (index < 0)                                ||
         (static_cast<std::size_t>(index) >= held)  ||
         (part < 0)                                 ||
         (part >= SHOWN_PART_COUNT) )
    {
        return;
    }

    m_edit("display." + target,
           [index, part, value](DSheet& _sheet)
           {
               std::vector<DDisplayRule>& rules = _sheet.grid.rules;

               rule_part(rules[static_cast<std::size_t>(index)],
                         static_cast<DShownPart>(part)) = value;

               // a rule left setting nothing goes
               const DDisplayRule& each =
                   rules[static_cast<std::size_t>(index)];

               if ( (each.digits < 0)  &&
                    (each.names < 0)   &&
                    (each.colour < 0) )
               {
                   rules.erase(rules.begin() + index);
               }
           });

    return;
}

/*
DApp::m_display_edit
  What a part of the grid shows: "display.set" and "display.reset" over a
region, as m_display_region has them; "display.edit", one part of one rule,
as m_display_rule_part has it; "display.remove" removes rule "value";
"display.clear", every rule. Each is one step to undo.
*/
void DApp::m_display_edit(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;

    if ( (kind == "display.set") ||
         (kind == "display.reset") )
    {
        m_display_region(payload,
                         kind == "display.reset");
    }
    else if (kind == "display.edit")
    {
        m_display_rule_part(payload);
    }
    else if (kind == "display.remove")
    {
        const long index = payload.as_long("value",
                                           -1);

        m_edit(std::string(),
               [index](DSheet& _sheet)
               {
                   std::vector<DDisplayRule>& rules = _sheet.grid.rules;

                   if ( (index >= 0) &&
                        (static_cast<std::size_t>(index) < rules.size()) )
                   {
                       rules.erase(rules.begin() + index);
                   }
               });
    }
    else if (kind == "display.clear")
    {
        m_edit(std::string(),
               [](DSheet& _sheet)
               {
                   _sheet.grid.rules.clear();
               });
    }

    return;
}

/*
DApp::m_keep_sorted
  The order the rows are shown in, made the sheet's own - the model's
sort_rows, by the grid's key and way round - and the sort put back to the
sheet's, so the header, which follows the sheet, follows it too. One step
to undo.
*/
void DApp::m_keep_sorted()
{
    const DSortKey key        = m_front().doc.grid.sort_by;
    const bool     descending = m_front().doc.grid.sort_descending;

    if (key == DSortKey::sheet)
    {
        return;
    }

    m_edit(std::string(),
           [key, descending](DSheet& _sheet)
           {
               (void)sort_rows(_sheet,
                               key,
                               descending);
           });

    m_status("the rows are in the sheet in the order they were shown",
             false);

    return;
}

// ------------------------------------------------- segments and templates

/*
DApp::m_segment_edit
  The column segments' events: one added over the selected range's bits, or the
low byte; one removed; or one of a segment's fields written, each a step.
*/
void DApp::m_segment_edit(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;

    if (kind == "segment.add")
    {
        const DRow* selected = inspected(m_front());
        int         lsb      = 0;
        int         msb      = std::min(7,
                                        m_front().doc.width - 1);

        // a selected range gives the new segment its bits
        if ( (selected != nullptr)                 &&
             (selected->kind == DRowKind::symbol)  &&
             (selected->def == DDefKind::range) )
        {
            lsb = selected->lsb;
            msb = selected->lsb + selected->width - 1;
        }

        m_edit(std::string(),
               [lsb, msb, selected](DSheet& _sheet)
               {
                   DColumnSegment made;

                   made.name = (selected != nullptr) ? selected->name
                                                     : std::string("segment");
                   made.lsb  = lsb;
                   made.msb  = msb;
                   _sheet.segments.push_back(made);
               });

        return;
    }

    if (kind == "segment.remove")
    {
        const long index = payload.as_long("value",
                                           -1);

        m_edit(std::string(),
               [index](DSheet& _sheet)
               {
                   if ( (index >= 0) &&
                        (static_cast<std::size_t>(index) <
                         _sheet.segments.size()) )
                   {
                       _sheet.segments.erase(_sheet.segments.begin() + index);
                   }
               });

        return;
    }

    // segment.set: target "index.field"
    const std::string target = payload.as_string("target",
                                                 "");
    const std::size_t dot    = target.find('.');

    if (dot == std::string::npos)
    {
        return;
    }

    const std::size_t index = static_cast<std::size_t>(
        parse_integer(target.substr(0,
                                    dot)).value);
    const std::string field = target.substr(dot + 1);

    m_edit("segment:" + target,
           [index, field, &payload](DSheet& _sheet)
           {
               if (index < _sheet.segments.size())
               {
                   write_segment_field(_sheet.segments[index],
                                       field,
                                       payload);
               }
           });

    return;
}

/*
DApp::m_template_edit
  The macro templates' events: one added - over an array, on a wide sheet - one
removed, or the defaults put back; or one of a template's fields written, each a
step.
*/
void DApp::m_template_edit(
    const event& _event
)
{
    const std::string& kind    = _event.kind;
    const option_set&  payload = _event.payload;

    if (kind == "template.add")
    {
        m_edit(std::string(),
               [](DSheet& _sheet)
               {
                   _sheet.gen.templates.push_back(new_template(
                       is_wide(_sheet.width)));
               });

        return;
    }

    if (kind == "template.remove")
    {
        const long index = payload.as_long("value",
                                           -1);

        m_edit(std::string(),
               [index](DSheet& _sheet)
               {
                   if ( (index >= 0) &&
                        (static_cast<std::size_t>(index) <
                         _sheet.gen.templates.size()) )
                   {
                       _sheet.gen.templates.erase(
                           _sheet.gen.templates.begin() + index);
                   }
               });

        return;
    }

    if (kind == "template.defaults")
    {
        m_edit(std::string(),
               [](DSheet& _sheet)
               {
                   default_kind(_sheet);
               });

        return;
    }

    // template.set: target "index.field"
    const std::string target = payload.as_string("target",
                                                 "");
    const std::size_t dot    = target.find('.');

    if (dot == std::string::npos)
    {
        return;
    }

    const std::size_t index = static_cast<std::size_t>(
        parse_integer(target.substr(0,
                                    dot)).value);
    const std::string field = target.substr(dot + 1);

    m_edit("template:" + target,
           [index, field, &payload](DSheet& _sheet)
           {
               if (index < _sheet.gen.templates.size())
               {
                   write_template_field(_sheet.gen.templates[index],
                                        field,
                                        payload);
               }
           });

    return;
}

// ------------------------------------------------------------------- files

/*
DApp::m_open_file
  A file opened in a document of its own - or in a new sheet never
touched, or an example only looked at, which it takes the place of. A file
already open brings its document to the front instead. The path typed into
the document in front's field was a file to open, not that document's new
name: the field has the document's own file back.
*/
void DApp::m_open_file(
    const std::string& _path
)
{
    if (_path.empty())
    {
        m_status("type the path of a sheet, a bitfield or a header in the "
                 "field, then Open",
                 true);

        return;
    }

    for (const std::unique_ptr<DModel>& each : m_docs)
    {
        if ( (each->ui.file == _path) &&
             (!each->ui.browsing) )
        {
            const int id = each->id;

            if (m_front().ui.path != m_front().ui.file)
            {
                m_front().ui.path = m_front().ui.file;
                ++m_front().version;
            }

            m_activate(id);
            m_status(_path + " is open already",
                     false);

            return;
        }
    }

    std::string text;
    std::string error;

    if (!read_file(_path,
                   text,
                   error))
    {
        m_status(error,
                 true);

        return;
    }

    if ( (!m_front().ui.pristine)      &&
         (!m_front().ui.browsing)      &&
         (!m_front().ui.file.empty())  &&
         (m_front().ui.path != m_front().ui.file) )
    {
        m_front().ui.path = m_front().ui.file;
        ++m_front().version;
    }

    // a header, or any other code, is imported as a new sheet
    if (!looks_like_sheet(text))
    {
        m_import_code_text(_path,
                           text);

        return;
    }

    m_import_json_text(_path,
                       text);

    return;
}

/*
DApp::m_macro_header
  The macro file's text, deliberately minimal: a #define for each symbol
that can have one, its references to other symbols spelled as their full
macro names.
*/
std::string DApp::m_macro_header() const
{
    return generate_simple_defines(m_front().doc,
                                   m_front().res);
}

/*
DApp::m_save_file
  The sheet saved: its document as JSON, at its path - with .bitwisedom.json
added when the path does not end in json - and its macro file beside it,
named for the document, a .hpp when _extension is 1, or when it is
negative and the macro file's name so far ends in .hpp, else a .h. The
extension chosen is kept in the document. Only when both files are
written are the steps sealed and the sheet clean; a failure says why in
the status bar.
*/
void DApp::m_save_file(
    int _extension
)
{
    // no path to save at: Save As asks for one
    if (m_front().ui.path.empty())
    {
        m_status("Choose a JSON document path first (File > Save As).",
                 true);

        return;
    }

    std::string path = m_front().ui.path;
    std::string error;
    std::string name;
    std::string stem;
    std::string extension;

    // the macro file's own extension, unless Save As chose one
    const std::string& file  = m_front().doc.gen.file_name;
    const bool         wide  = ( (file.size() >= 4) &&
                                 (file.compare(file.size() - 4,
                                               4,
                                               ".hpp") == 0) );
    const int          kind  = (_extension >= 0) ? _extension
                                                 : (wide ? 1 : 0);
    const char* const  ender = (kind == 1) ? ".hpp"
                                           : ".h";

    file_parts(path,
               name,
               stem,
               extension);

    // a path that names no JSON file: the document's own ending added
    if (extension != "json")
    {
        path += ".bitwisedom.json";
    }

    const std::string header_path = directory_of(path) +
                                    json_stem(path)    +
                                    ender;

    // the macro file's extension is one of the document's settings
    m_front().doc.gen.file_name = json_stem(path) + ender;

    // the document first: nothing is sealed unless both files are written
    if (!write_file(path,
                    save_sheet(m_front().doc),
                    error))
    {
        m_status(error,
                 true);

        return;
    }

    // the macro file second
    if (!write_file(header_path,
                    m_macro_header(),
                    error))
    {
        m_status("JSON saved, but header failed: " + error,
                 true);

        return;
    }

    m_front().ui.path      = path;
    m_front().ui.file      = path;
    m_front().ui.dirty     = false;
    m_front().ui.pristine  = false;
    m_front().ui.browsing  = false;
    m_front().header_valid = false;
    m_front().steps.seal();
    m_status("saved " + path + " and " + header_path,
             false);
    ++m_front().version;

    // its window's title says so
    m_shell_changed();

    return;
}

/*
DApp::m_close_tabs
  The tabs a tab's menu closes, of the row it was opened on: "this" one;
every "other"; or those to its "left" or "right" - a pinned tab staying
but when it is the one closed. A sheet with changes asks first, as Close
does, and the rest wait for the menu again; a definition file's tab is
closed alone - its x takes the file from its sheet, a step to undo - and
stays among others.
*/
void DApp::m_close_tabs(
    const std::string& _which
)
{
    // the row as the menu had it: closing sheets changes the one in front
    const std::vector<std::string> tabs = m_front().ui.menu_tabs;
    const std::string              key  = m_front().ui.menu_tab;
    const auto                     at   = std::find(tabs.begin(),
                                                    tabs.end(),
                                                    key);
    const std::vector<std::string> held = m_current().pinned;
    std::vector<std::string>       doomed;
    int                            kept = 0;

    if (_which == "this")
    {
        doomed.push_back(key);
    }
    else if (at != tabs.end())
    {
        const std::size_t here = static_cast<std::size_t>(at - tabs.begin());

        for (std::size_t i = 0; i < tabs.size(); ++i)
        {
            const bool wanted = (_which == "left")  ? (i < here)
                              : (_which == "right") ? (i > here)
                                                    : (i != here);

            if (!wanted)
            {
                continue;
            }

            if (std::find(held.begin(),
                          held.end(),
                          tabs[i]) != held.end())
            {
                ++kept;

                continue;
            }

            doomed.push_back(tabs[i]);
        }
    }

    for (const std::string& each : doomed)
    {
        if (!m_close_tab(each,
                         (_which == "this")))
        {
            break;
        }
    }

    if (kept > 0)
    {
        m_status(format_dec(static_cast<DU64>(kept)) +
                     " pinned tab(s) left open",
                 false);
    }

    m_shell_changed();

    return;
}

/*
DApp::m_close_tab
  One tab's window closed, by its key: a sheet, as Close closes it - false
when it stopped to ask about its changes, and the rest should wait; a tool
window, as its x closes it; the Add node window; and a definition file's,
only when it was _asked for alone, its file taken from its sheet.
*/
bool DApp::m_close_tab(
    const std::string& _key,
    bool               _asked
)
{
    // pinned no more, once closed
    std::vector<std::string>& pinned = m_current().pinned;

    pinned.erase(std::remove(pinned.begin(),
                             pinned.end(),
                             _key),
                 pinned.end());

    if ( (_key == "node.tab") ||
         (_key == "node.window") )
    {
        m_shell.node_open = false;

        return true;
    }

    for (int i = 0; i < TOOL_COUNT; ++i)
    {
        if (_key == tool_window_key(m_current().id,
                                    static_cast<DTool>(i)))
        {
            m_tool_to(static_cast<DTool>(i),
                      false,
                      false);

            return true;
        }
    }

    if (_key.compare(0,
                     3,
                     "doc") != 0)
    {
        return true;
    }

    const std::size_t dot = _key.find(".def");
    const int         id  = std::atoi(_key.c_str() + 3);

    if (dot == std::string::npos)
    {
        m_close_document(id,
                         false);

        return (m_closing == 0);
    }

    // a definition file: taken from its sheet, when asked for alone
    if ( (_asked) &&
         (m_find_document(id) != nullptr) )
    {
        event removed;

        removed.kind = "definitions.remove";
        removed.payload.set("value",
                            static_cast<long>(std::atoi(_key.c_str() + dot +
                                                        4)));
        removed.payload.set("document",
                            static_cast<long>(id));
        m_apply(removed);
    }

    return true;
}

/*
DApp::m_rename_file
  The sheet's file named anew, in its tab: the folder it is in kept, and
".bitwisedom.json" put after a name with no ".json" of its own. A name
that is empty, or names a folder, or holds what no file name may, is
refused, and the tab keeps its name. Nothing on the disk changes: the sheet
is marked changed, and Save writes it under its new name.
*/
void DApp::m_rename_file(
    const std::string& _text
)
{
    const std::size_t first = _text.find_first_not_of(" \t\r\n");
    const std::size_t last  = _text.find_last_not_of(" \t\r\n");

    m_front().ui.file_renaming = false;
    ++m_front().version;

    if (first == std::string::npos)
    {
        m_status("a file needs a name",
                 true);

        return;
    }

    std::string name = _text.substr(first,
                                    last - first + 1);

    if ( (name.find_first_of("/\\<>:\"|?*") != std::string::npos)  ||
         (name == ".")                                             ||
         (name == "..") )
    {
        m_status("'" + name + "' is not a file's name: no folders, and none "
                 "of < > : \" / \\ | ? *",
                 true);

        return;
    }

    const std::string json = ".json";

    if ( (name.size() < json.size()) ||
         (name.compare(name.size() - json.size(),
                       json.size(),
                       json) != 0) )
    {
        const std::string sheet = ".bitwisedom";

        name += ( (name.size() >= sheet.size()) &&
                  (name.compare(name.size() - sheet.size(),
                                sheet.size(),
                                sheet) == 0) )
                    ? json
                    : sheet + json;
    }

    const std::string& path   = m_front().ui.path;
    const std::size_t  slash  = path.find_last_of("/\\");
    const std::string  folder = (slash == std::string::npos)
                                    ? std::string()
                                    : path.substr(0,
                                                  slash + 1);
    const std::string  was    = (slash == std::string::npos)
                                    ? path
                                    : path.substr(slash + 1);

    if (name == was)
    {
        return;
    }

    m_front().ui.path     = folder + name;
    m_front().ui.dirty    = true;
    m_front().ui.pristine = false;
    m_status("renamed " + name + ": Save writes it under that name",
             false);
    m_shell_changed();

    return;
}

/*
DApp::m_open_dialog
  File > Open's question: the file to open - a sheet, a bitfield or a
header - typed, or, on Windows, chosen in Explorer's picker. Enter or Open
opens it as a new sheet; Escape or Cancel asks nothing.
*/
void DApp::m_open_dialog()
{
    if (m_open_open)
    {
        ImGui::OpenPopup("Open##bitwisedom");
        m_open_open = false;
    }

    if (!ImGui::BeginPopupModal("Open##bitwisedom",
                                nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    ImGui::TextUnformatted("A sheet (.bitwisedom.json), a bitfield (.json), "
                           "or a C or C++ header");

    if (m_open_focus)
    {
        ImGui::SetKeyboardFocusHere();
        m_open_focus = false;
    }

    ImGui::SetNextItemWidth(480.0f);

    const bool entered = ImGui::InputText("##open_path",
                                          &m_open_path,
                                          ImGuiInputTextFlags_EnterReturnsTrue);

    browse_sheet(m_open_path);

    ImGui::Separator();

    const bool valid =
        (m_open_path.find_first_not_of(" \t\r\n") != std::string::npos);

    ImGui::BeginDisabled(!valid);

    if ( (ImGui::Button("Open",
                        ImVec2(110.0f,
                               0.0f))) ||
         ( (valid) &&
           (entered) ) )
    {
        m_open_file(m_open_path);
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndDisabled();
    ImGui::SameLine();

    if ( (ImGui::Button("Cancel",
                        ImVec2(110.0f,
                               0.0f))) ||
         (ImGui::IsKeyPressed(ImGuiKey_Escape)) )
    {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();

    return;
}

/*
DApp::m_save_as_dialog
  Save As, a modal popup: the document's path, and whether its macro file is
a .h or a .hpp. Save, or Enter with a path typed, saves both files and
closes the popup once they are written; a failure stays open, its reason in
the status bar. Cancel, or Escape, closes it with nothing saved.
*/
void DApp::m_save_as_dialog()
{
    // asked for this frame: opened once
    if (m_save_as_open)
    {
        ImGui::OpenPopup("Save As##bitwisedom");
        m_save_as_open = false;
    }

    // not open: nothing to draw
    if (!ImGui::BeginPopupModal("Save As##bitwisedom",
                                nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    ImGui::TextUnformatted("Document (JSON)");

    // the path's field takes the keys once, as the popup opens
    if (m_save_as_focus)
    {
        ImGui::SetKeyboardFocusHere();
        m_save_as_focus = false;
    }

    ImGui::SetNextItemWidth(440.0f);
    ImGui::InputText("##save_path",
                     &m_save_as_path);
    ImGui::TextUnformatted("Companion macro file");
    ImGui::RadioButton(".h",
                       &m_save_as_extension,
                       0);
    ImGui::SameLine();
    ImGui::RadioButton(".hpp",
                       &m_save_as_extension,
                       1);
    ImGui::Separator();

    const bool valid = !m_save_as_path.empty();

    ImGui::BeginDisabled(!valid);

    // saved, by the button or by Enter with a path to save at
    if ( (ImGui::Button("Save",
                        ImVec2(110,
                               0))) ||
         ( (valid) &&
           (ImGui::IsKeyPressed(ImGuiKey_Enter)) ) )
    {
        m_front().ui.path = m_save_as_path;
        m_save_file(m_save_as_extension);

        // both files written: the popup's work is done
        if ( (!m_front().ui.dirty) &&
             (!m_front().ui.status_error) )
        {
            ImGui::CloseCurrentPopup();
        }
    }

    ImGui::EndDisabled();
    ImGui::SameLine();

    // cancelled, by the button or by Escape
    if ( (ImGui::Button("Cancel",
                        ImVec2(110,
                               0))) ||
         (ImGui::IsKeyPressed(ImGuiKey_Escape)) )
    {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();

    return;
}

/*
DApp::m_import_definitions_dialog
  Import definition files, a modal popup: a field of paths, one a line, and
on Windows Explorer's picker to fill it. Import reads each file and puts
it in the sheet, its text embedded in the sheet's document - a file the
sheet holds already, by its path, takes the text anew - as one step to
undo; the last becomes the definition in front. A path that cannot be read
is named in the status bar, with why. Cancel closes the popup, its paths
kept for the next time.
*/
void DApp::m_import_definitions_dialog()
{
    // asked for this frame: opened once
    if (m_import_open)
    {
        ImGui::OpenPopup("Import definition files##bitwisedom");
        m_import_open = false;
    }

    // not open: nothing to draw
    if (!ImGui::BeginPopupModal("Import definition files##bitwisedom",
                                nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    ImGui::TextUnformatted("File paths (one .h/.hpp/.c/.cpp per line)");
    ImGui::SetNextItemWidth(560.0f);
    ImGui::InputTextMultiline("##definition.paths",
                              &m_import_paths,
                              ImVec2(560.0f,
                                     130.0f));

    browse_definitions(m_import_paths);

    ImGui::TextDisabled("Files are embedded in the JSON document.");
    ImGui::Separator();

    // each path read, and the files read put in the sheet
    if (ImGui::Button("Import",
                      ImVec2(100.0f,
                             0.0f)))
    {
        std::string                    errors;
        std::vector<DDefinitionSource> files = read_definitions(m_import_paths,
                                                                errors);

        // the files read, as one step; else why nothing was
        if (!files.empty())
        {
            const std::size_t count = files.size();

            m_edit("definitions.import",
                   [&files](DSheet& _sheet)
                   {
                       // each file read, by its path
                       for (DDefinitionSource& item : files)
                       {
                           const auto found = std::find_if(
                               _sheet.definitions.begin(),
                               _sheet.definitions.end(),
                               [&item](const DDefinitionSource& _held)
                               {
                                   return (_held.path == item.path);
                               });

                           // a file the sheet holds already takes the text
                           // anew; another is added after the rest
                           if (found != _sheet.definitions.end())
                           {
                               found->text = std::move(item.text);
                           }
                           else
                           {
                               _sheet.definitions.push_back(std::move(item));
                           }
                       }
                   });

            m_front().ui.definition       =
                static_cast<int>(m_front().doc.definitions.size()) - 1;
            m_front().ui.definition_raise = true;
            m_status("imported " + format_dec(static_cast<DU64>(count)) +
                         " definition file(s)" +
                         (errors.empty() ? ""
                                         : " (some failed: " + errors + ")"),
                     !errors.empty());
            m_import_paths.clear();
            ImGui::CloseCurrentPopup();
        }
        else
        {
            m_status(errors.empty() ? "Enter one or more file paths." : errors,
                     true);
        }
    }

    ImGui::SameLine();

    // cancelled: the paths stay for the next time
    if (ImGui::Button("Cancel",
                      ImVec2(100.0f,
                             0.0f)))
    {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();

    return;
}

/*
DApp::m_help_dialog
  Help's two pages, each a modal popup the window draws after the rest: the
keyboard shortcuts - the keys shortcuts() answers, the "Add child..."
field's, and what the mouse does in the grid - in a table; and what
bitwis(e)dom is. Close, or Escape, closes either.
  Long on purpose: a table of the shortcuts, a row each.
*/
void DApp::m_help_dialog()
{
    const char* const keys  = "Keyboard shortcuts##bitwisedom";
    const char* const about = "About bitwis(e)dom##bitwisedom";

    if (m_help_open)
    {
        ImGui::OpenPopup((m_help == 1) ? about : keys);
        m_help_open = false;
    }

    // close
    //   the Close button that ends a page; it, or Escape, closes the popup.
    auto close = []()
    {
        ImGui::Separator();

        if ( (ImGui::Button("Close",
                            ImVec2(110.0f * ui_scale(),
                                   0.0f))) ||
             (ImGui::IsKeyPressed(ImGuiKey_Escape,
                                  false)) )
        {
            ImGui::CloseCurrentPopup();
        }

        return;
    };

    if (ImGui::BeginPopupModal(keys,
                               nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize))
    {
        // HELP_KEYS
        //   constant: each key or gesture, and what it does; a row with no
        // key is a heading.
        static const char* const HELP_KEYS[][2] = {
            { "", "The keyboard" },
            { "Ctrl+N", "a new sheet, in a window of its own" },
            { "Ctrl+O", "open a sheet, a bitfield or a C header" },
            { "Ctrl+W", "close the sheet in front" },
            { "Ctrl+S", "save the sheet, and its header beside it" },
            { "Ctrl+Shift+S", "save as" },
            { "Ctrl+E", "export the header" },
            { "Ctrl+Shift+E", "export everything as JSON" },
            { "Ctrl+Z", "undo" },
            { "Ctrl+Y, Ctrl+Shift+Z", "redo" },
            { "Ctrl+B", "add a bit" },
            { "Ctrl+G", "add a group" },
            { "Ctrl+Shift+A", "the Add node window: any kind of row, made "
                              "in full" },
            { "Ctrl+D", "duplicate the selected rows" },
            { "Del", "delete the selected rows" },
            { "Alt+Up, Alt+Down", "move the selected row up or down" },
            { "F2", "rename the selected row - in the grid, in place" },
            { "Ctrl+Shift+C", "copy the selected row as code" },
            { "Ctrl+Shift+V", "paste code after the selected row" },
            { "Ctrl+Shift+Plus", "expand every group (or Ctrl+keypad +)" },
            { "Ctrl+Shift+Minus",
              "collapse every group (or Ctrl+keypad -)" },
            { "Ctrl+J", "put the windows below the sheets away, or back" },
            { "Ctrl+=, Ctrl+-", "zoom the window in front in or out, as a "
                                "browser does (or Ctrl and the wheel)" },
            { "Ctrl+0", "the window in front at its actual size" },
            { "Ctrl+Alt+Right, Left", "the next or the last workspace" },
            { "Ctrl+,", "the Options" },
            { "G", "grid lines on or off" },
            { "Enter", "in an \"Add child...\" field: add a bit of that "
                       "name" },
            { "Escape", "in an \"Add child...\" field: clear it" },
            { "", "The keyboard, in the grid - as Excel's" },
            { "arrows", "move the cursor a cell; Shift extends the range" },
            { "Ctrl+arrow", "to the edge of the bits set, or the end; "
                            "Ctrl+Shift extends" },
            { "Home, Shift+Home", "the row's first bit; extend to it" },
            { "Ctrl+Home, Ctrl+End", "the first row's first bit; the last "
                                     "cell anything is in" },
            { "End", "End mode: then an arrow goes to the edge, Home to "
                     "the last cell, Enter to the row's last" },
            { "Page Up, Page Down", "a screen of rows; Shift extends" },
            { "Alt+Page Up, Down", "a screen of columns" },
            { "Ctrl+Page Up, Down", "the sheet before or after" },
            { "Enter, Shift+Enter", "down, up - round a range; back to "
                                    "where a run of Tabs began" },
            { "Tab, Shift+Tab", "right, left - round a range" },
            { "Shift+Space", "select the range's rows" },
            { "Ctrl+Space", "select the range's columns" },
            { "Ctrl+A", "select everything (or Ctrl+Shift+Space)" },
            { "Shift+Backspace", "the cursor's cell alone selected" },
            { "Ctrl+Backspace", "scroll back to the cursor" },
            { "Ctrl+.", "the cursor to the range's next corner" },
            { "Space", "flip the cursor's bit, as a click does" },
            { "F8", "Extend mode: the arrows extend the range" },
            { "Escape", "End mode and Extend mode off" },
            { "", "The mouse, in the grid" },
            { "click a name", "select its row; Ctrl adds, Shift extends" },
            { "click a cell", "set or move the row's bit there" },
            { "drag across cells", "define a range, or paint a literal" },
            { "Shift+drag", "select a rectangle of cells" },
            { "double-click a name", "rename it where it is" },
            { "click a band", "collapse or expand its segment" },
            { "right-click", "the menu for what is under the mouse" },
            { "drag a column's edge", "size it; double-click to fit it" },
            { "drag a ruler boundary",
              "size every cell; double-click to put them back" },
            { "symbol name, name, value",
              "the buttons over the symbols column: list each row by its "
              "symbol name, its own name or its value" },
            { "value, pressed again",
              "write the values another way, lined up: hex, decimal, "
              "binary, a shifted run, the bits set" },
            { "right-click a button", "every way to list the rows" },
            { "right-click the heading",
              "sort each group's rows: by name, value, lowest bit..." },
            { "right-click a row or a band",
              "show digits, names or colours there, or there only" },
            { "drag the probe or usage",
              "by its name, among the rows - in a group, a usage row "
              "counts the group's - or pin it, from its menu" },
            { "+ under a group's rows", "the Add node window, for it" },
            { "", "The windows" },
            { "drag a tab", "dock it beside, above or below another, or "
                            "float it, as Visual Studio does" },
            { "a tab's x", "close it; View > Tool windows opens it again" },
            { "double-click a sheet's tab", "rename its file" },
            { "right-click a tab", "close it, the others, those to its "
                                   "left or right; pin it; where the "
                                   "tabs run" },
            { "the workspace list", "after the menus: switch workspaces, "
                                    "or add one" },
            { "the status bar's message",
              "the console: every action so far" } };

        if (ImGui::BeginTable("##keys",
                              2,
                              ImGuiTableFlags_SizingFixedFit |
                                  ImGuiTableFlags_RowBg))
        {
            for (const auto& each : HELP_KEYS)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);

                // a heading spans the row, in the accent
                if (each[0][0] == '\0')
                {
                    ImGui::TextColored(
                        ImGui::GetStyleColorVec4(ImGuiCol_CheckMark),
                        "%s",
                        each[1]);

                    continue;
                }

                ImGui::TextUnformatted(each[0]);
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(each[1]);
            }

            ImGui::EndTable();
        }

        close();
        ImGui::EndPopup();
    }

    if (ImGui::BeginPopupModal(about,
                               nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::PushFont(nullptr,
                        font_base() * 1.3f);
        ImGui::TextUnformatted("bitwis(e)dom");
        ImGui::PopFont();
        ImGui::TextUnformatted("A bitfield manager: symbols mapped to "
                               "values, shown across their bits, and");
        ImGui::TextUnformatted("written out as C and C++ macros - and C "
                               "read back in as a sheet.");
        ImGui::TextDisabled("Built on djinterp, its window drawn by uxoxo "
                            "over Dear ImGui %s.",
                            IMGUI_VERSION);
        close();
        ImGui::EndPopup();
    }

    return;
}

/*
DApp::m_export_header
  The macro file alone written, beside the document and named for it - or
for the sheet's title, while the document has no path - as a .hpp when the
document's macro file is one, else a .h. The status bar says where, or why
it could not be written.
*/
void DApp::m_export_header()
{
    const std::string  stem = json_stem(m_front().ui.path);
    const std::string& file = m_front().doc.gen.file_name;
    const bool         hpp  = ( (file.size() >= 4) &&
                                (file.compare(file.size() - 4,
                                              4,
                                              ".hpp") == 0) );
    const std::string  path = directory_of(m_front().ui.path) +
                              (stem.empty() ? m_front().doc.title : stem) +
                              (hpp ? ".hpp" : ".h");
    std::string        error;

    // not written: why
    if (!write_file(path,
                    m_macro_header(),
                    error))
    {
        m_status(error,
                 true);

        return;
    }

    m_status("exported basic #defines to " + path,
             false);

    return;
}

/*
DApp::m_export_json
  The sheet as JSON beside its file: the bitfield alone, which a person or
a program can write as well as read, or everything - the sheet, every
row as it resolves, the issues and the header.
*/
void DApp::m_export_json(
    bool _everything
)
{
    const std::string stem = json_stem(m_front().ui.path);
    const std::string path = directory_of(m_front().ui.path) +
                             (stem.empty() ? m_front().doc.title : stem) +
                             (_everything ? ".export.json"
                                          : ".bitfield.json");
    std::string       error;
    const std::string text =
        _everything ? write_export(m_front().doc,
                                   m_front().res,
                                   generate(m_front().doc,
                                            m_front().res,
                                            m_front().today))
                    : write_bitfield(m_front().doc);

    if (!write_file(path,
                    text,
                    error))
    {
        m_status(error,
                 true);

        return;
    }

    m_status("wrote " + path,
             false);

    return;
}

/*
DApp::m_import_json_text
  JSON as a sheet: a sheet file opens as itself; a bitfield, or an export,
is a new sheet beside the file it came from - or, from the clipboard,
beside the sheet that was open - named for it, and not yet saved. What
the reading passed over is listed on the Issues page.
*/
void DApp::m_import_json_text(
    const std::string& _path,
    const std::string& _text
)
{
    DJsonRead   read = read_json_sheet(_text);
    std::string name;
    std::string stem;
    std::string extension;

    file_parts(_path,
               name,
               stem,
               extension);

    const std::string from = _path.empty() ? std::string("the clipboard")
                                           : name;

    if (!read.ok)
    {
        m_status(from + ": " + read.error,
                 true);

        return;
    }

    if ( (read.shape == DJsonShape::sheet) &&
         (!_path.empty()) )
    {
        (void)m_fresh_document();
        m_load_sheet_into(std::move(read.result),
                          _path);
        m_status("opened " + _path,
                 false);

        return;
    }

    const std::string base  = _path.empty() ? read.result.title
                                            : json_stem(_path);
    const std::string where = directory_of(_path.empty() ? m_front().ui.path
                                                         : _path);
    const char* const shape = (read.shape == DJsonShape::bitfield)
                                  ? "a bitfield"
                              : (read.shape == DJsonShape::everything)
                                  ? "an export"
                                  : "a sheet";
    int               rows  = 0;

    walk(read.result,
         [&rows](const DRow&, const DRow&, int)
         {
             ++rows;
         });

    (void)m_fresh_document();
    m_load_sheet_into(std::move(read.result),
                      where + base + ".bitwisedom.json");

    m_front().ui.dirty        = true;
    m_front().ui.import_name  = from;
    m_front().ui.import_notes = read.notes;
    m_front().ui.fit_columns  = true;

    m_status("read " + from + ", " + shape + ": " +
                 format_dec(static_cast<DU64>(rows)) + " row(s)" +
                 (read.notes.empty()
                      ? std::string()
                      : "; " + format_dec(read.notes.size()) +
                            " key(s) passed over, on the Issues page"),
             false);

    return;
}

// ------------------------------------------- the menu, renames and code

/*
DApp::m_open_menu
  The row right-clicked is the row the menu acts on: it is selected, and
put first in the selection, which is the one the inspector shows and an
addition goes beside.
*/
void DApp::m_open_menu(
    const std::string&       _kind,
    const std::string&       _where,
    const uxoxo::option_set& _payload
)
{
    DUiState& ui = m_front().ui;

    ui.menu_kind  = _kind;
    ui.menu_where = _where;
    ui.menu_open  = true;

    if (_kind == "row")
    {
        const int id = static_cast<int>(_payload.as_long("value",
                                                         0));

        if (find_row(m_front().doc,
                     id) == nullptr)
        {
            ui.menu_open = false;

            return;
        }

        std::vector<int>& selection = ui.selection;
        const auto        found     = std::find(selection.begin(),
                                                selection.end(),
                                                id);

        if (found == selection.end())
        {
            selection.assign(1,
                             id);
        }
        else
        {
            std::rotate(selection.begin(),
                        found,
                        found + 1);
        }

        ui.menu_row             = id;
        ui.anchor               = id;
        m_front().preview_valid = false;
    }
    else if (_kind == "segment")
    {
        ui.menu_segment = static_cast<int>(_payload.as_long("value",
                                                            -1));
        ui.menu_lsb     = static_cast<int>(_payload.as_long("lsb",
                                                            0));
        ui.menu_msb     = static_cast<int>(_payload.as_long("msb",
                                                            0));
    }
    else if (_kind == "special")
    {
        ui.menu_special = static_cast<int>(_payload.as_long("value",
                                                            0));

        if (find_special(m_front().doc.grid,
                         ui.menu_special) == nullptr)
        {
            ui.menu_open = false;
        }
    }

    ++m_front().version;

    return;
}

/*
DApp::m_begin_rename
  A row is renamed where it was asked for: in the tree, whose groups around
it are opened so that it shows, or in the grid. It is selected, and the
field takes the keyboard.
*/
void DApp::m_begin_rename(
    int                _id,
    const std::string& _where
)
{
    const DRow* const found = find_row(m_front().doc,
                                       _id);

    if ( (found == nullptr) ||
         (_id == 0) )
    {
        return;
    }

    // the tree is the grid's symbols column while its own window is
    // closed: the row is renamed there
    const std::string where =
        ( (_where == "tree") &&
          (!m_current().tools[static_cast<std::size_t>(DTool::symbols)]) )
            ? std::string("grid")
            : _where;

    // the groups around it, opened
    bool closed = false;

    for (DRow* parent = parent_of(m_front().doc,
                                  _id);
         ( (parent != nullptr) &&
           (parent->id != 0) );
         parent = parent_of(m_front().doc,
                            parent->id))
    {
        closed = ( (closed) ||
                   (parent->collapsed) );
    }

    if (closed)
    {
        const int id = _id;

        m_quietly([id](DSheet& _sheet)
                  {
                      for (DRow* parent = parent_of(_sheet,
                                                    id);
                           ( (parent != nullptr) &&
                             (parent->id != 0) );
                           parent = parent_of(_sheet,
                                              parent->id))
                    {
                        parent->collapsed = false;
                    }
                  });
    }

    DUiState& ui = m_front().ui;

    ui.selection.assign(1,
                        _id);
    ui.anchor           = _id;
    ui.renaming         = _id;
    ui.renaming_segment = -1;
    ui.rename_text      = find_row(m_front().doc,
                                   _id)->name;
    ui.rename_where     = where;
    ui.rename_focus     = true;
    ++m_front().version;

    return;
}

/*
DApp::m_finish_rename
  The rename is tried on a copy first: a name that is no C identifier, or
another symbol's, leaves the sheet and its history as they were, and the
status line says why.
*/
void DApp::m_finish_rename(
    int                _id,
    const std::string& _text
)
{
    m_front().ui.renaming = 0;
    ++m_front().version;

    const DRow* found = find_row(m_front().doc,
                                 _id);

    if ( (found == nullptr) ||
         (found->name == _text) )
    {
        return;
    }

    const std::string before = found->name;
    DSheet            trial  = m_front().doc;
    const DRenamed    done   = rename_row(trial,
                                          _id,
                                          _text);

    if (!done.ok)
    {
        m_status(done.error,
                 true);

        return;
    }

    m_edit(std::string(),
           [&trial](DSheet& _sheet)
           {
               _sheet = std::move(trial);
           });

    m_status("renamed " + (before.empty() ? std::string("(unnamed)") : before) +
                 " to " + _text +
                 ((done.references > 0)
                      ? "; " + format_dec(static_cast<DU64>(done.references)) +
                            " reference(s) rewritten"
                      : std::string()),
             false);

    return;
}

/*
DApp::m_begin_segment_rename
  A band the sheet made itself - a byte, say - has no name to keep, so
renaming it first makes it a segment of the sheet's own.
*/
void DApp::m_begin_segment_rename(
    const uxoxo::option_set& _payload
)
{
    long      index = _payload.as_long("value",
                                       -1);
    const int lsb   = static_cast<int>(_payload.as_long("lsb",
                                                        0));
    const int msb   = static_cast<int>(_payload.as_long("msb",
                                                        0));

    if (index < 0)
    {
        m_edit(std::string(),
               [lsb, msb](DSheet& _sheet)
               {
                   DColumnSegment made;
                   made.name = format_dec(static_cast<DU64>(msb)) + ":" +
                               format_dec(static_cast<DU64>(lsb));
                   made.lsb  = lsb;
                   made.msb  = msb;
                   _sheet.segments.push_back(made);
               });

        index = static_cast<long>(m_front().doc.segments.size()) - 1;
    }

    if ( (index < 0) ||
         (static_cast<std::size_t>(index) >= m_front().doc.segments.size()) )
    {
        return;
    }

    DUiState& ui = m_front().ui;

    ui.renaming         = 0;
    ui.renaming_segment = static_cast<int>(index);
    ui.rename_text      =
        m_front().doc.segments[static_cast<std::size_t>(index)].name;
    ui.rename_where     = "grid";
    ui.rename_focus     = true;
    ++m_front().version;

    return;
}

/*
DApp::m_finish_segment_rename
  The rename ends either way; the name typed is kept as a step unless it is the
segment's own, or the segment has gone.
*/
void DApp::m_finish_segment_rename(
    const std::string& _text
)
{
    const int index = m_front().ui.renaming_segment;

    m_front().ui.renaming_segment = -1;
    ++m_front().version;

    if ( (index < 0)                                                         ||
         (static_cast<std::size_t>(index) >= m_front().doc.segments.size())  ||
         (m_front().doc.segments[static_cast<std::size_t>(index)].name ==
          _text) )
    {
        return;
    }

    m_edit(std::string(),
           [index, &_text](DSheet& _sheet)
           {
               _sheet.segments[static_cast<std::size_t>(index)].name = _text;
           });

    return;
}

/*
DApp::m_copy_code
  The selection as code to paste elsewhere when the row asked about is in
it, the row alone when it is not, and the whole sheet for none.
*/
void DApp::m_copy_code(
    int _id
)
{
    std::vector<int> rows;

    if (_id == 0)
    {
        for (const DRow& child : m_front().doc.root.children)
        {
            rows.push_back(child.id);
        }
    }
    else if (is_selected(m_front(),
                         _id))
    {
        rows = m_front().ui.selection;
    }
    else
    {
        rows.push_back(_id);
    }

    const DGenerated code = generate_code(m_front().doc,
                                          m_front().res,
                                          rows);

    ImGui::SetClipboardText(code.text.c_str());
    m_status(format_dec(static_cast<DU64>(code.macros)) +
                 " definition(s) on the clipboard, as code",
             false);

    return;
}

/*
DApp::m_paste_code
  The clipboard's #defines read at the sheet's level and merged into it:
beside the row asked about, or into it when it is a group. A name the
sheet has already takes the pasted definition.
*/
void DApp::m_paste_code(
    int _id
)
{
    const char* const clipboard = ImGui::GetClipboardText();
    DImportOptions    options;

    options.level = m_front().doc.gen.level;
    options.model = m_front().doc.gen.model;
    options.title = m_front().doc.title;

    const DImported in = import_code((clipboard != nullptr) ? clipboard : "",
                                     options);

    if (!in.ok)
    {
        m_status("the clipboard holds no #define to paste",
                 true);

        return;
    }

    DMerged result;

    m_edit(std::string(),
           [&result, &in, _id](DSheet& _sheet)
           {
               result = merge_rows(_sheet,
                                   _id,
                                   in.result);
           });

    m_front().ui.selection    = result.ids;
    m_front().ui.import_name  = "the clipboard";
    m_front().ui.import_notes = in.notes;
    m_front().ui.import_notes.insert(m_front().ui.import_notes.end(),
                                     result.notes.begin(),
                                     result.notes.end());
    ++m_front().version;

    m_status("pasted " + format_dec(static_cast<DU64>(in.definitions)) +
                 " definition(s): " +
                 format_dec(static_cast<DU64>(result.added)) + " added, " +
                 format_dec(static_cast<DU64>(result.updated)) + " replaced",
             false);

    return;
}

/*
DApp::m_import_code_text
  Code made a new sheet, saved - when it is saved - beside the code it
came from, under its name. A C++ file is read as C++, at C++17 when the
sheet was C; the rest at the sheet's own level.
*/
void DApp::m_import_code_text(
    const std::string& _path,
    const std::string& _text
)
{
    std::string name;
    std::string stem;
    std::string extension;

    file_parts(_path,
               name,
               stem,
               extension);

    const bool cpp_file = ( (extension == "hpp")  ||
                            (extension == "hh")   ||
                            (extension == "hxx")  ||
                            (extension == "h++")  ||
                            (extension == "cpp")  ||
                            (extension == "cc")   ||
                            (extension == "cxx")  ||
                            (extension == "ipp")  ||
                            (extension == "inl") );
    const bool header   = ( (cpp_file) ||
                            (extension == "h") );

    DImportOptions options;
    options.level     = ( (cpp_file) &&
                          (!is_cpp(m_front().doc.gen.level)) )
                            ? DStandard::cpp17
                            : m_front().doc.gen.level;
    options.model     = m_front().doc.gen.model;
    options.title     = stem.empty() ? std::string("pasted") : stem;
    options.file_name = header ? name : options.title + ".h";

    DImported in = import_code(_text,
                               options);

    if (!in.ok)
    {
        m_status((_path.empty() ? std::string("the clipboard") : _path) +
                     " has no #define to import",
                 true);

        return;
    }

    const std::string sheet_path = directory_of(_path) + options.title +
                                   ".bitwisedom.json";

    (void)m_fresh_document();
    m_load_sheet_into(std::move(in.result),
                      sheet_path);

    m_front().ui.dirty        = true;
    m_front().ui.import_name  = _path.empty() ? std::string("the clipboard")
                                              : name;
    m_front().ui.import_notes = in.notes;
    m_front().ui.fit_columns  = true;

    m_status("imported " + m_front().ui.import_name + ": " +
                 format_dec(static_cast<DU64>(in.definitions)) +
                 " definition(s) - " +
                 format_dec(static_cast<DU64>(in.literals)) + " literal(s), " +
                 format_dec(static_cast<DU64>(in.allocations)) +
                 " bit(s) or range(s), " +
                 format_dec(static_cast<DU64>(in.macros)) + " macro(s) - in " +
                 format_dec(static_cast<DU64>(in.groups)) +
                 " group(s); see Issues",
             false);

    return;
}

/*
DApp::m_grid_width
  A column of the grid set to a width: the name or value column fitted to its
text, or the bits' cells. A fit made as a sheet arrives is part of its arriving:
the sheet is left no more changed than it was, nor any less new.
*/
void DApp::m_grid_width(
    const uxoxo::option_set& _payload
)
{
    const std::string column = _payload.as_string("target",
                                                  "name");
    const float       width  =
        static_cast<float>(as_number(_payload,
                                     "value",
                                     0.0));

    // a fit as a sheet arrives is part of its arriving: the sheet is no
    // more changed than it was, nor any less new
    const bool arriving = _payload.as_bool("arriving",
                                           false);
    const bool dirty    = m_front().ui.dirty;
    const bool pristine = m_front().ui.pristine;
    const bool browsing = m_front().ui.browsing;

    if (width <= 0.0f)
    {
        return;
    }

    const bool reset = _payload.as_bool("reset",
                                        false);

    m_quietly([&column, width, reset](DSheet& _sheet)
              {
                  if (column == "value")
                  {
                      _sheet.grid.value_width =
                          std::max(within_setting("grid.value_width",
                                                  width),
                                   VALUE_FLOOR);
                  }
                  else if (column == "cells")
                  {
                      // sized by hand, the cells keep the width: the room to
                      // spare no longer widens them
                      _sheet.grid.cell_width =
                          within_setting("grid.cell_width",
                                         width);
                      _sheet.grid.fill       = reset ? DGridFill::cells
                                                     : DGridFill::none;
                  }
                  else
                  {
                      _sheet.grid.name_width =
                          within_setting("grid.name_width",
                                         width);
                  }
              });

    if (arriving)
    {
        m_front().ui.dirty    = dirty;
        m_front().ui.pristine = pristine;
        m_front().ui.browsing = browsing;
    }

    return;
}

// -------------------------------------------------------------- operations

/*
DApp::m_apply_operation
  The operation chosen, applied to its targets as one step: its operand read at
the sheet's width, and refused, with why, where the operation takes one and it
is not a number. The resolution before the change is what each target's value is
read from; the status bar counts the rows changed.
*/
void DApp::m_apply_operation()
{
    const DOpKind op   = static_cast<DOpKind>(
        std::clamp(m_front().ui.op,
                   0,
                   OP_COUNT - 1));
    const DOpInfo info = describe(op);
    DWide         operand;

    if ( (!sheet_number(m_front().ui.operand,
                        m_front().doc.width,
                        operand)) &&
         (info.operand[0] != '\0') )
    {
        m_status("the operand is not a number: " +
                     parse_wide(m_front().ui.operand).error,
                 true);

        return;
    }

    const std::vector<int> targets = op_targets(m_front());
    const bool             probe   = m_front().ui.op_probe;
    const DResolution      before  = m_front().res;
    int                    count   = 0;

    m_edit(std::string(),
           [&](DSheet& _sheet)
           {
               count = apply_op_to(_sheet,
                                   before,
                                   targets,
                                   op,
                                   operand,
                                   probe);
           });

    m_status(std::string(info.name) + ": " +
                 format_dec(static_cast<DU64>(count)) + " changed",
             false);

    return;
}

}  // namespace gui
}  // namespace bitwisedom
