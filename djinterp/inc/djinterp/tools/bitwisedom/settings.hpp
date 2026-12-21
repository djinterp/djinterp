/*******************************************************************************
* djinterp [tools]                                                  settings.hpp
*
* A sheet's settings, by path.
*   A setting is a path - "grid.minor.thickness", "gen.level" - with a
* label, a kind, its bounds or its choices, and how it is read from a sheet
* and written to one. The window draws its settings panels from this table
* and applies what they post through it; the command line's `get` and `set`
* read and write the same paths, so a setting is declared once, and is then
* drawn, editable, and scriptable, with nothing to keep in step.
*   A CHOICE has two names for each of its values: the label the window
* lists - "LSB 0", "byte 0 highest" - and the word a file and a command
* line write - lsb0, big - which is the word the sheet file uses where it
* holds the same value.
*   AS TEXT, a setting's value is what `bitwisedom get` prints and `bitwisedom
* set` reads: a flag as true or false, an integer and a real as numbers, a
* choice as its word, a colour as #RRGGBBAA, text as it is. Nothing is read
* by locale, and a value outside a setting's bounds is refused rather than
* held to them, so that a script learns of its mistake.
*   BY THE FILE'S PATHS, anything a sheet file holds is reached by its path
* in the file, `generator.level`, `rows.0.name`: the members of the object
* the file holds, an array's elements by their index from 0, as this build
* writes a sheet (sheet_object). It is read as the file has it, and written
* as the member there is - a text as it is, a number, true or false, and
* an array or object as JSON - then the sheet is read back from the file's
* object, and must keep the value, or nothing changes: a value the sheet
* does not keep is refused, never dropped in silence (ruling cli-taken 16).
*
* HOW TO USE
* ----------
*   sheet_settings is the table; find_sheet_setting finds a setting by its path,
* setting_text reads one as text and set_setting writes one. sheet_file_paths,
* sheet_file_value and set_sheet_file_value reach anything a sheet file holds by
* its path in the file.
*
* OPTIONS
* -------
*   Which vocabulary a KEY is in is the command line's choice, `--keys` and the
* setting `bitwisedom.keys` (cli.hpp); the table itself is fixed.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. D_CFG_BITWISEDOM_KEYS is the command
* line's (cfg_bitwisedom.h). None of its own. Below C++17 the file is empty
* rather than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of
* bitwisedom's is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/settings.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Kinds
         1.  DSettingKind
    2.  Choices of note
         1.  NAMES_BY_VALUE
2.  THE REGISTRY
    ------------
    1.  The registry
         1.  DSheetSetting
         2.  sheet_settings
             find_sheet_setting
         3.  is_preference
3.  AS TEXT
    -------
    1.  As text
         1.  setting_text
         2.  set_setting
         3.  setting_values
4.  BY THE FILE'S PATHS
    -------------------
    1.  By the file's paths
         1.  sheet_file_paths
         2.  sheet_file_value
         3.  set_sheet_file_value
         4.  compact_json
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_SETTINGS_HPP
#define DJINTERP_TOOLS_BITWISEDOM_SETTINGS_HPP 1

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
#include "./json.hpp"   // DJsonValue
#include "./sheet.hpp"  // DSheet, DRgba


namespace bitwisedom
{


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// DSettingKind
//   enum: what a setting holds, and so how it is edited and written.
enum class DSettingKind
{
    flag,
    integer,
    real,
    colour,
    choice,
    text
};

// 1.2    Choices of note
//------------------------------------------------------------------------------
// 1.2.1
// NAMES_BY_VALUE
//   constant: the first choice of "grid.names_by" that lists the symbols
// column's rows by value - one choice for each DValueForm, in its order.
// The two before it list them by symbol name and by name.
const int NAMES_BY_VALUE = 2;


//==============================================================================
// 2.  THE REGISTRY
//==============================================================================

// 2.1    The registry
//------------------------------------------------------------------------------
// 2.1.1
// DSheetSetting
//   struct: one sheet-wide setting. `read` gives a flag as 0 or 1, an
// integer as itself, a choice as its index, a real as its value and a
// colour as its packed bits; `write` takes the same, held to the setting's
// bounds. A text setting reads and writes through `read_text` and
// `write_text` instead. `choices` are the labels the window lists, and
// `words` the words for the same values, one each. `automatic` is true for
// a setting the theme and scheme choose while the sheet holds none of its
// own - a colour while it is 0, a real while it is below its bounds, which
// `write` takes as -1 - whose text is then `auto`.
struct DSheetSetting
{
    std::string                               path;
    std::string                               label;
    DSettingKind                              kind      = DSettingKind::flag;
    double                                    low       = 0.0;
    double                                    high      = 1.0;
    bool                                      automatic = false;
    std::vector<std::string>                  choices;
    std::vector<std::string>                  words;
    std::string                               help;
    std::function<double(const DSheet&)>      read;
    std::function<std::string(const DSheet&)> read_text;
    std::function<void(DSheet&, double)>      write;
    std::function<void(DSheet&, const std::string&)> write_text;
};

// 2.1.2
// sheet_settings / find_sheet_setting
/**
 * @brief The sheet settings' table, in the order the window's panels list it;
 *        made the first time it is asked for.
 *
 * @return the table.
 */
D_NODISCARD
const std::vector<DSheetSetting>&
sheet_settings();

/**
 * @brief Finds a sheet setting by its path.
 *
 * @param[in] _path  the path.
 * @return the entry; nullptr when no setting has it.
 */
D_NODISCARD
const DSheetSetting*
find_sheet_setting(
    const std::string& _path
);

// 2.1.3
// is_preference
/**
 * @brief Says whether a setting is a preference - how a sheet is drawn and
 *        written, which a settings file carries from sheet to sheet - rather
 *        than its content: its title, width, affixes and names are its own.
 *
 * @param[in] _path  the setting's path.
 * @return whether it is.
 */
D_NODISCARD
bool
is_preference(
    const std::string& _path
);


//==============================================================================
// 3.  AS TEXT
//==============================================================================

// 3.1    As text
//------------------------------------------------------------------------------
// 3.1.1
// setting_text
/**
 * @brief Writes a setting's value as text: true or false, a number, a word,
 *        #RRGGBBAA, the text itself, or auto, the theme's and scheme's choice.
 *
 * @param[in] _setting  the setting.
 * @param[in] _sheet    the sheet it is read from.
 * @return the text.
 */
D_NODISCARD
std::string
setting_text(
    const DSheetSetting& _setting,
    const DSheet&        _sheet
);

// 3.1.2
// set_setting
/**
 * @brief Writes a setting's value, given as text.
 *
 * @note A flag takes true, false, yes, no, on, off, 1 or 0, in any case; an
 *       integer, decimal digits, or 0x, 0o or 0b and the digits of that
 *       base, `_` between digits; a real, a decimal number; a choice, one
 *       of its words; a colour, #RRGGBB or #RRGGBBAA; text, anything. A
 *       setting the theme and scheme may choose takes `auto` too, in any
 *       case, which gives the choice back to them.
 *
 * @param[in,out] _sheet    the sheet.
 * @param[in]     _setting  the setting.
 * @param[in]     _value    the value.
 * @param[out]    _error    why it was refused, when it was: in lower case,
 *                          no full stop, without the path.
 * @return `true` if the sheet now holds the value; `false`, the sheet as it
 *         was, for a value of the wrong form or outside the setting's
 *         bounds.
 */
D_NODISCARD
bool
set_setting(
    DSheet&              _sheet,
    const DSheetSetting& _setting,
    const std::string&   _value,
    std::string&         _error
);

// 3.1.3
// setting_values
/**
 * @brief Says what values a setting takes, as help and a refusal say it: "true
 *        or false", "an integer from 2 to 32", "lsb0 or msb0", "a number from 0
 *        to 1, or auto".
 *
 * @param[in] _setting  the setting.
 * @return the words, joined as English joins a list.
 */
D_NODISCARD
std::string
setting_values(
    const DSheetSetting& _setting
);


//==============================================================================
// 4.  BY THE FILE'S PATHS
//==============================================================================

// 4.1    By the file's paths
//------------------------------------------------------------------------------
// 4.1.1
// sheet_file_paths
/**
 * @brief Lists every path a sheet's file holds, each member and each element of
 *        an array, in the file's order: `format`, `version`, ..., `rows`,
 *        `rows.0`, `rows.0.id`, ...
 *
 * @param[in] _sheet  the sheet.
 * @return the paths.
 */
D_NODISCARD
std::vector<std::string>
sheet_file_paths(
    const DSheet& _sheet
);

// 4.1.2
// sheet_file_value
/**
 * @brief The value a sheet's file holds at a path.
 *
 * @param[in]  _sheet  the sheet.
 * @param[in]  _path   the path: members' names and arrays' indices, joined
 *                     by `.`.
 * @param[out] _value  the value, when the file holds the path.
 * @return `true` if the file holds the path.
 */
D_NODISCARD
bool
sheet_file_value(
    const DSheet&      _sheet,
    const std::string& _path,
    DJsonValue&        _value
);

// 4.1.3
// set_sheet_file_value
/**
 * @brief Writes a value, given as text, at a path of a sheet's file, and
 *        reads the sheet back from the file's object.
 *
 * @note The text is read as the member at the path is: a text, as it is; a
 *       number, as JSON writes one; true or false; null, an array or an
 *       object, as JSON of the same kind.
 *
 * @param[in,out] _sheet  the sheet.
 * @param[in]     _path   a path the file holds.
 * @param[in]     _value  the value, as text.
 * @param[out]    _error  why it was refused, when it was: in lower case, no
 *                        full stop, without the path.
 * @return `true` if the sheet now holds the value; `false`, the sheet as it
 *         was, for a path the file does not hold, a value of the wrong
 *         form, a sheet the file's object no longer makes, or a value the
 *         sheet does not keep.
 */
D_NODISCARD
bool
set_sheet_file_value(
    DSheet&            _sheet,
    const std::string& _path,
    const std::string& _value,
    std::string&       _error
);

// 4.1.4
// compact_json
/**
 * @brief Writes a value as one line of JSON, as `bitwisedom get` prints an
 *        array or an object a path names.
 *
 * @param[in] _value  the value.
 * @return the line: a scalar as write_json writes it, its line's end aside; an
 *         array or an object, its parts so, joined without blanks.
 */
D_NODISCARD
std::string
compact_json(
    const DJsonValue& _value
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_SETTINGS_HPP
