/*******************************************************************************
* djinterp [tools]                                                  settings.hpp
*
* The settings registries: every sheet-wide setting, and every one of the
* window's own, by path.
*   A sheet's settings are the model's table (settings.hpp in the model),
* which the command line's `get` and `set` read and write as well: here
* each is given a `write` that takes the payload an editing element posts.
* The settings panels are built from this table, and the one "set" event
* they post is applied through it, so a setting is declared once and is
* then drawn, editable and scriptable, with nothing to keep in step.
*   The window's own settings - the user's, which no sheet keeps - are a
* second table of the same shape, by paths under "environment.": the theme,
* how a row is added, the colour a new row takes, whether the window opens
* where it was left. They are read from and written to the shell, and the
* same "set" event edits them.
*   A settings file holds both: the window's settings, and a sheet's that
* are preferences rather than its content - how it is drawn and written,
* not its title, its width or its names. Exported from one sheet and
* imported into another, it makes the second look and write as the first.
*   Values travel as uxoxo payloads: a flag as a bool, an integer or a
* choice as a long, a real as a double, text as a string, and a colour as
* the four reals "r", "g", "b", "a" a color_field reports.
*
* HOW TO USE
* ----------
*   settings() lists every sheet-wide setting and environment_settings()
* the window's own, each by path, with its label, kind, range or choices
* and help, and how it is read from and written to a sheet; the settings
* dialog and the session file go through them.
*
* OPTIONS
* -------
*   Every setting the two registries list, by its path.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/ui/bitwisedom/settings.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_UI_BITWISEDOM_SETTINGS_HPP
#define DJINTERP_UI_BITWISEDOM_SETTINGS_HPP 1

// std
#include <functional>  // std::function
#include <string>      // std::string
#include <vector>      // std::vector
// uxoxo
#include <uxoxo/cpp/templates/element.hpp>  // option_set
// bitwisedom
#include "../../djinterp/tools/bitwisedom/settings.hpp"  // DSheetSetting,
                                                         // DSettingKind,
                                                         // NAMES_BY_VALUE
#include "../../djinterp/tools/bitwisedom/sheet.hpp"     // DSheet, DRgba
#include "./shell.hpp"                                   // DShellState


namespace bitwisedom
{
namespace gui
{

// DSetting
//   struct: one sheet-wide setting as the window edits it: the model's
// (bitwisedom::DSheetSetting), with `write` taking the payload an editing
// element posted. `read` gives a flag, integer or choice as a long, a real
// as its value, a colour as its packed bits. The kind is the model's
// DSettingKind.
struct DSetting
{
    std::string                               path;
    std::string                               label;
    DSettingKind                              kind = DSettingKind::flag;
    double                                    low  = 0.0;
    double                                    high = 1.0;
    std::vector<std::string>                  choices;
    std::string                               help;
    std::function<double(const DSheet&)>      read;
    std::function<std::string(const DSheet&)> read_text;
    std::function<void(DSheet&,
                       const uxoxo::option_set&)> write;
};

// registry - the table, made from the model's, and one entry by path
// (nullptr when unknown)
const std::vector<DSetting>&
settings();

const DSetting*
find_setting(
    const std::string& _path
);

// DEnvSetting
//   struct: one of the window's own settings, by a path under
// "environment.": read from and written to the shell as a sheet's setting
// is to a sheet. A text setting has none here.
struct DEnvSetting
{
    std::string                               path;
    std::string                               label;
    DSettingKind                              kind = DSettingKind::flag;
    double                                    low  = 0.0;
    double                                    high = 1.0;
    std::vector<std::string>                  choices;
    std::string                               help;
    std::function<double(const DShellState&)> read;
    std::function<void(DShellState&,
                       const uxoxo::option_set&)>   write;
};

// ENVIRONMENT
//   constant: the first part of every path of the window's own settings.
const char* const ENVIRONMENT = "environment.";

// ADD_KINDS
//   constant: the kinds a row may be added as, in the order the add menus
// list them and "environment.add_kind" numbers them: a bit, a range, a
// value in a range, a literal, an expression, a macro, and a group.
const int ADD_KINDS = 7;

/**
 * @brief A kind to add's name, by its place among ADD_KINDS.
 *
 * @param[in] _index  its place, from 0; one outside them is taken as the
 *                    nearest end.
 * @return the name, as the add menus show it.
 */
D_NODISCARD
const char*
add_kind_name(
    int _index
);

/**
 * @brief The kind "edit.add" takes for a kind to add, by its place among
 *        ADD_KINDS.
 *
 * @param[in] _index  its place, from 0; one outside them is taken as the
 *                    nearest end.
 * @return a DDefKind's number, or -1 for a group.
 */
D_NODISCARD
int
add_kind_of(
    int _index
);

// registry - the window's own table, and one entry by path
const std::vector<DEnvSetting>&
environment_settings();

const DEnvSetting*
find_env_setting(
    const std::string& _path
);

/**
 * @brief Whether a path names one of the window's own settings.
 *
 * @param[in] _path  a setting's path.
 * @return `true` if it begins with ENVIRONMENT.
 */
D_NODISCARD
bool
is_environment(
    const std::string& _path
);

/**
 * @brief Whether a sheet's setting is a preference a settings file
 *        carries - how the sheet is drawn and written - rather than its
 *        content: its title, width, affixes and names are its own.
 *
 * @param[in] _setting  one of the sheet's settings.
 * @return `true` if a settings file carries it.
 */
D_NODISCARD
bool
is_preference(
    const DSetting& _setting
);

// SETTINGS_FORMAT / SETTINGS_VERSION
//   constants: what a settings file calls itself, and the newest version
// this build reads.
const char* const SETTINGS_FORMAT  = "bitwisedom.settings";
const int         SETTINGS_VERSION = 1;

// DSettingValue
//   struct: one setting a settings file holds: its path, and the payload a
// "set" of it posts.
struct DSettingValue
{
    std::string       path;
    uxoxo::option_set payload;
};

/**
 * @brief The window's own settings, and a sheet's preferences, as a
 *        settings file's text.
 *
 * @param[in] _shell  the window, whose own settings are written.
 * @param[in] _sheet  the sheet whose preferences are written.
 * @return the file's text: JSON, its settings by path.
 */
D_NODISCARD
std::string
write_settings(
    const DShellState& _shell,
    const DSheet&      _sheet
);

/**
 * @brief Reads a settings file's text into the "set"s that apply it.
 *
 * @param[in]  _text    the file's text.
 * @param[out] _values  each setting it holds that this build knows, the
 *                      window's first; a path it does not know, or a value
 *                      of the wrong kind, is passed over.
 * @param[out] _error   why the text is not a settings file, when it is not.
 * @return `true` if the text is a settings file.
 */
D_NODISCARD
bool
read_settings(
    const std::string&          _text,
    std::vector<DSettingValue>& _values,
    std::string&                _error
);

}  // namespace gui
}  // namespace bitwisedom


#endif  // DJINTERP_UI_BITWISEDOM_SETTINGS_HPP
