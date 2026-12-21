/*******************************************************************************
* djinterp [tools]                                                   codegen.hpp
*
* The C/C++ header generator: a sheet as macros.
*   Every symbol becomes an object-like macro - or, for C++, a constant -
* named by the affix cascade and valued by its definition, written in the
* radix and with the integer suffix the cascade gives it. An expression
* keeps its form with every name replaced by a macro name; a macro row is
* written as its author wrote it, with {name} placeholders replaced the same
* way. Beside each symbol go the macro templates that apply to its kind.
*   STYLES. In the djinterp style the header follows the house style guide:
* the banner at its fixed geometry, a table of contents, numbered sections
* for groups, a two-line brief over every macro, aligned values and an
* include guard derived from the file name. The plain style writes the same
* macros with one comment line apiece.
*   LEVELS. The language level decides what may be written: a binary literal
* needs C23 or C++14, `ull` needs C99 or C++11, `inline constexpr` C++17. A
* setting the level cannot honour is replaced by the nearest it can, and a
* note says so.
*
* HOW TO USE
* ----------
*   generate writes a resolved sheet's header, with the generator's notes
* (generated); generate_code writes the code of some rows alone, a group
* standing for everything in it. format_literal and standard_name are its
* pieces, for a caller that shows one.
*
* OPTIONS
* -------
*   Every choice is the sheet's generator settings (sheet.hpp, 3.3): the style,
* the form, the language and level, the guard, the radix and suffixes, and which
* templates go beside each symbol; the command line's `gen` options set them for
* a run.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's
* is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/codegen.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESULTS
    -------
    1.  generated
         1.  DGenerated
2.  OPERATIONS
    ----------
    1.  generate
    2.  Literals and names
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_CODEGEN_HPP
#define DJINTERP_TOOLS_BITWISEDOM_CODEGEN_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./resolve.hpp"  // DResolution
#include "./sheet.hpp"    // DSheet, DGenSettings


namespace bitwisedom
{


//==============================================================================
// 1.  RESULTS
//==============================================================================

// 1.1    generated
//------------------------------------------------------------------------------
// 1.1.1
// DGenerated
//   struct: a generated header, and what the generator had to say about it.
// `skipped` counts symbols left out because they are in error.
struct DGenerated
{
    std::string              text;
    std::vector<std::string> notes;
    int                      macros  = 0;
    int                      skipped = 0;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    generate
//------------------------------------------------------------------------------
/**
 * @brief Writes a sheet as a C or C++ header.
 *
 * @param[in] _sheet       the sheet; its gen settings say how.
 * @param[in] _resolution  its resolution.
 * @param[in] _date        the banner's date, as YYYY.MM.DD.
 * @return the header's text and the generator's notes. Symbols in error,
 *         and rows not marked for emission, are left out.
 */
D_NODISCARD
DGenerated
generate(
    const DSheet&      _sheet,
    const DResolution& _resolution,
    const std::string& _date
);

/**
 * @brief Writes some of a sheet's rows as code to paste elsewhere.
 *
 * @note The rows' definitions, briefs and templates, under their groups'
 *       names, as the header writes them - without the banner, the table
 *       of contents, the guard, or the section numbers, which belong to a
 *       whole header.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _resolution  its resolution.
 * @param[in] _rows        the rows; a group stands for everything in it.
 * @return the code and the generator's notes.
 */
D_NODISCARD
DGenerated
generate_code(
    const DSheet&           _sheet,
    const DResolution&      _resolution,
    const std::vector<int>& _rows
);

// 2.2    Literals and names
//------------------------------------------------------------------------------
/**
 * @brief Names a language level.
 *
 * @param[in] _level  the level.
 * @return the name.
 */
D_NODISCARD
const char*
standard_name(
    DStandard _level
);

/**
 * @brief Says whether a level is C++'s.
 *
 * @param[in] _level  the level.
 * @return whether it is.
 */
D_NODISCARD
bool
is_cpp(
    DStandard _level
);

/**
 * @brief Says whether a level spells binary literals: C23, and C++14 on.
 *
 * @param[in] _level  the level.
 * @return whether it does.
 */
D_NODISCARD
bool
has_binary_literals(
    DStandard _level
);

/**
 * @brief Says whether a level has long long: every level but C++98.
 *
 * @param[in] _level  the level.
 * @return whether it does.
 */
D_NODISCARD
bool
has_long_long(
    DStandard _level
);

/**
 * @brief Writes one number as a C integer literal.
 *
 * @param[in] _value   the bits.
 * @param[in] _width   the sheet's width, for padding.
 * @param[in] _radix   the base; shift is written by the caller, and here
 *                     means hexadecimal.
 * @param[in] _suffix  the integer suffix.
 * @param[in] _sheet   the sheet, for the case and padding settings.
 * @param[in] _pad     whether to pad to the width's digits.
 * @param[in] _digits  the fewest digits to write, prefix aside; 0 for no
 *                     fewer than the value needs.
 * @return the literal, prefix and suffix included.
 */
D_NODISCARD
std::string
format_literal(
    DU64          _value,
    int           _width,
    DRadix        _radix,
    DIntSuffix    _suffix,
    const DSheet& _sheet,
    bool          _pad,
    int           _digits = 0
);

/**
 * @brief Makes a header guard from a file's name.
 *
 * @param[in] _file_name  the file's name.
 * @return the guard: letters and digits upper-cased, every other run one
 *         underscore, none at the end; one that would start with a digit, or be
 *         empty, after BITWISEDOM_.
 */
D_NODISCARD
std::string
derive_guard(
    const std::string& _file_name
);

/**
 * @brief The prefix of a wide sheet's array macros.
 *
 * @note A sheet wider than an integer is written as an array of words, and
 *       its header defines what works on such an array: the prefix with
 *       WORD_BITS, WORDS, WORD(n), MASK(n), TEST(a, n), SET(a, n) and
 *       CLEAR(a, n). The prefix is the sheet's own, or, when it has none,
 *       its title made a name; either way it ends in an underscore.
 *
 * @param[in] _sheet  the sheet.
 * @return the prefix.
 */
D_NODISCARD
std::string
bitset_prefix(
    const DSheet& _sheet
);

/**
 * @brief Writes one elementary #define per resolvable symbol: the initial,
 *        deliberately plain .h/.hpp export.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _resolved  its resolution.
 * @return the text: a #define a symbol on one line, a function-like macro with
 *         its parameters; a symbol in error, or with nothing to define it as,
 *         passed over.
 */
D_NODISCARD
std::string
generate_simple_defines(
    const DSheet&      _sheet,
    const DResolution& _resolved
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_CODEGEN_HPP
