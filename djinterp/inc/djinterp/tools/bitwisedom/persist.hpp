/*******************************************************************************
* djinterp [cpp][tools]                                              persist.hpp
*
* Saving and loading sheets, as JSON.
*   A sheet file is one JSON object: the sheet's own fields, its rows as a
* tree, its column segments, and its grid, colour and generator settings.
* Enumerations are written as words and colours as #RRGGBBAA, so the file
* reads as what it means; 64-bit values are written as 0x-prefixed strings,
* which no JSON reader rounds.
*   Loading is forgiving where it can be: a missing key keeps its default, so
* a file from an older version still opens. It is strict where it must be:
* a file that is not JSON, or not a sheet, or from a newer version, is
* refused with the reason.
*
* HOW TO USE
* ----------
*   save_sheet writes a sheet file and load_sheet reads one, or says why not;
* sheet_object and sheet_from_object are the same, as a DJsonValue, for those
* that hold the file's object themselves.
*
* OPTIONS
* -------
*   None: a file holds every setting of its sheet, and nothing is read from
* elsewhere.
*
* CONFIGURATION
* -------------
*   None of its own. Below C++17 the file is empty rather than an error
* (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's is.
*
*
* path:      /inc/djinterp/tools/bitwisedom/persist.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.10.11
*******************************************************************************/

#ifndef DJINTERP_TOOLS_BITWISEDOM_PERSIST_HPP
#define DJINTERP_TOOLS_BITWISEDOM_PERSIST_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>       // std::string
#include <string_view>  // std::string_view
// djinterp
#include "djinterp/cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./json.hpp"   // DJsonValue
#include "./sheet.hpp"  // DSheet


namespace bitwisedom
{

// SHEET_FORMAT / SHEET_VERSION
//   constants: what a sheet file calls itself, and the newest version this
// build reads.
const char* const SHEET_FORMAT  = "bitwisedom.sheet";
const int         SHEET_VERSION = 1;

/**
 * @brief Writes a sheet as a sheet file's text.
 *
 * @param[in] _sheet  the sheet.
 * @return the text: sheet_object, written by write_json.
 */
D_NODISCARD
std::string
save_sheet(
    const DSheet& _sheet
);

/**
 * @brief Reads a sheet from file text.
 *
 * @param[in]  _text   the file's text.
 * @param[out] _sheet  the sheet, when the text is one.
 * @param[out] _error  why it is not, when it is not.
 * @return `true` if _sheet now holds the file's sheet.
 */
D_NODISCARD
bool
load_sheet(
    std::string_view _text,
    DSheet&          _sheet,
    std::string&     _error
);

/**
 * @brief Makes a sheet the JSON object a sheet file holds, for the formats that
 *        carry one (exchange.hpp).
 *
 * @param[in] _sheet  the sheet.
 * @return the object: the format and version, then the sheet's own settings,
 *         its definitions' sources, its rows, its segments, and its look and
 *         generator.
 */
D_NODISCARD
DJsonValue
sheet_object(
    const DSheet& _sheet
);

/**
 * @brief Reads a sheet from the JSON object a sheet file holds.
 *
 * @note The format and the version are checked first; then each part the object
 *       has, its defaults where it has none, and the colours of a file from
 *       before themes forgotten, so that they follow the theme.
 *
 * @param[in]  _object  the object.
 * @param[out] _sheet   receives the sheet.
 * @param[out] _error   receives why, when it is refused.
 * @return whether it was read; a version past this build's is refused.
 */
D_NODISCARD
bool
sheet_from_object(
    const DJsonValue& _object,
    DSheet&           _sheet,
    std::string&      _error
);

/**
 * @brief Makes generator settings the object a sheet file holds.
 *
 * @param[in] _gen  the settings.
 * @return the object.
 */
D_NODISCARD
DJsonValue
generator_object(
    const DGenSettings& _gen
);

/**
 * @brief Reads generator settings from the object a sheet file holds, keeping
 *        whatever it leaves out.
 *
 * @param[in]     _object  the object; nullptr for none.
 * @param[in,out] _gen     the settings.
 */
void
read_generator(
    const DJsonValue* _object,
    DGenSettings&     _gen
);

/**
 * @brief Says the word a file writes a DEncoding as.
 *
 * @param[in] _value  the value.
 * @return the word.
 */
D_NODISCARD
std::string
enum_word(
    DEncoding _value
);

/**
 * @brief Says the word a file writes a DRadix as.
 *
 * @param[in] _value  the value.
 * @return the word.
 */
D_NODISCARD
std::string
enum_word(
    DRadix _value
);

/**
 * @brief Says the word a file writes a DIntSuffix as.
 *
 * @param[in] _value  the value.
 * @return the word.
 */
D_NODISCARD
std::string
enum_word(
    DIntSuffix _value
);

/**
 * @brief Says the word a file writes a DNumbering as.
 *
 * @param[in] _value  the value.
 * @return the word.
 */
D_NODISCARD
std::string
enum_word(
    DNumbering _value
);

/**
 * @brief Says the word a file writes a DByteOrder as.
 *
 * @param[in] _value  the value.
 * @return the word.
 */
D_NODISCARD
std::string
enum_word(
    DByteOrder _value
);

/**
 * @brief Says the word a file writes a DDefKind as.
 *
 * @param[in] _value  the value.
 * @return the word.
 */
D_NODISCARD
std::string
enum_word(
    DDefKind _value
);

/**
 * @brief Reads a word a file writes a DEncoding as.
 *
 * @param[in]  _word   the word.
 * @param[out] _value  receives the value; left as it was for any other word.
 * @return whether the word is one.
 */
D_NODISCARD
bool
read_enum(
    const std::string& _word,
    DEncoding&         _value
);

/**
 * @brief Reads a word a file writes a DRadix as.
 *
 * @param[in]  _word   the word.
 * @param[out] _value  receives the value; left as it was for any other word.
 * @return whether the word is one.
 */
D_NODISCARD
bool
read_enum(
    const std::string& _word,
    DRadix&            _value
);

/**
 * @brief Reads a word a file writes a DIntSuffix as.
 *
 * @param[in]  _word   the word.
 * @param[out] _value  receives the value; left as it was for any other word.
 * @return whether the word is one.
 */
D_NODISCARD
bool
read_enum(
    const std::string& _word,
    DIntSuffix&        _value
);

/**
 * @brief Reads a word a file writes a DNumbering as.
 *
 * @param[in]  _word   the word.
 * @param[out] _value  receives the value; left as it was for any other word.
 * @return whether the word is one.
 */
D_NODISCARD
bool
read_enum(
    const std::string& _word,
    DNumbering&        _value
);

/**
 * @brief Reads a word a file writes a DByteOrder as.
 *
 * @param[in]  _word   the word.
 * @param[out] _value  receives the value; left as it was for any other word.
 * @return whether the word is one.
 */
D_NODISCARD
bool
read_enum(
    const std::string& _word,
    DByteOrder&        _value
);

/**
 * @brief Reads a word a file writes a DDefKind as.
 *
 * @param[in]  _word   the word.
 * @param[out] _value  receives the value; left as it was for any other word.
 * @return whether the word is one.
 */
D_NODISCARD
bool
read_enum(
    const std::string& _word,
    DDefKind&          _value
);

/**
 * @brief Reads a whole file, as bytes, by a UTF-8 path.
 *
 * @param[in]  _path   the path.
 * @param[out] _text   receives the bytes.
 * @param[out] _error  receives why, on failure.
 * @return whether it was read.
 */
D_NODISCARD
bool
read_file(
    const std::string& _path,
    std::string&       _text,
    std::string&       _error
);

/**
 * @brief Replaces a file, as bytes, by a UTF-8 path.
 *
 * @param[in]  _path   the path.
 * @param[in]  _text   the bytes.
 * @param[out] _error  receives why, on failure.
 * @return whether it was written.
 */
D_NODISCARD
bool
write_file(
    const std::string& _path,
    const std::string& _text,
    std::string&       _error
);

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_TOOLS_BITWISEDOM_PERSIST_HPP
