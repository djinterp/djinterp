/*******************************************************************************
* djinterp [tools]                                                   resolve.hpp
*
* Resolving a sheet: every row's macro name, value, colour and issues.
*   A sheet says what each symbol is defined as; its resolution says what
* that comes to. Names are composed from the affix cascade, values computed
* - expressions in dependency order, a cycle reported rather than followed
* - and the sheet checked: names C would reject or reserves, names defined
* twice, bits outside the width, numbers an encoding cannot hold, and
* allocations that overlap within a group that asks for its bits to be
* exclusive.
*   The usage of each bit - how many bit and range symbols claim it - is
* the distribution the grid's usage row shows, and the one an operation's
* preview compares before and after.
*   A macro row is evaluated as C: the sheet's macros, its environment text
* and the standard headers' definitions form an environment (cenv.hpp), its
* other symbols are constants of the types their literals give them, and
* the macro's name is expanded and evaluated in it. Its type and expansion
* are kept, and what the evaluation found - undefined behaviour above all
* - is reported on the row.
*   A resolution is computed whole, from scratch, after every edit: sheets
* are small, and a resolution that is always fresh cannot go stale.
*   The order rows are shown in is the sheet's own, or each group's rows
* sorted by a key - a name, the value, the lowest bit - which a window
* asks for; the header follows the sheet's own order either way.
*
* HOW TO USE
* ----------
*   resolve a sheet whenever it changes, and read the resolution: each row's
* macro name, value, colour, type and issues, and the bits' usage. display_order
* gives the order rows are shown in; is_identifier and is_reserved check a name
* as C would.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The order shown is the
* sheet's `grid.sort_by`, and everything else the sheet's own.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's
* is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/resolve.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESULTS
    -------
    1.  issue
         1.  DSeverity
         2.  DIssue
    2.  DResolvedRow
         1.  DResolvedRow
    3.  resolution
         1.  DResolution
2.  OPERATIONS
    ----------
    1.  resolve
    2.  Names
    3.  A wide sheet's C
         1.  DCConstant
    4.  The order rows are shown in
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_RESOLVE_HPP
#define DJINTERP_TOOLS_BITWISEDOM_RESOLVE_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <map>      // std::map
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./sheet.hpp"  // DSheet, DRow, DRgba


namespace bitwisedom
{


//==============================================================================
// 1.  RESULTS
//==============================================================================

// 1.1    issue
//------------------------------------------------------------------------------
// 1.1.1
// DSeverity
//   enum: how much an issue matters. An error keeps a symbol out of the
// generated header; a warning and a note do not.
enum class DSeverity : int
{
    note = 0,
    warning,
    error
};

// 1.1.2
// DIssue
//   struct: one thing the check found, and the row it is about.
struct DIssue
{
    DSeverity   level = DSeverity::note;
    int         row   = 0;
    std::string message;
};

// 1.2    DResolvedRow
//------------------------------------------------------------------------------
// 1.2.1
// DResolvedRow
//   struct: what one row comes to. `bits` is every bit the row sets, in any
// sheet - what the grid shows; `value` is the row's value as an integer:
// in a sheet up to 64 bits wide, the same bits, and in a wider one, the
// low 64 of them. `span_lsb` and `span_width` are the bits a bit, range or
// field_value symbol lives in (a field_value's are its field's); -1 and 0
// for the others.
struct DResolvedRow
{
    int         id         = 0;
    int         parent     = 0;
    int         depth      = 0;
    DRowKind    kind       = DRowKind::symbol;
    DDefKind    def        = DDefKind::bit;
    std::string local;
    std::string full;
    std::string prefix;          // every prefix the name took, in order
    std::string suffix;          // every suffix the name took, in order
    bool        has_value  = false;
    DU64        value      = 0;
    DWide       bits;
    bool        negative   = false;
    DI64        number     = 0;  // a field_value's number, decoded back
    int         span_lsb   = -1;
    int         span_width = 0;
    int         field      = 0;  // a field_value's range row, if any
    bool        visible    = true;
    DRgba       colour     = 0;
    DRadix      fmt        = DRadix::hex;
    DIntSuffix  suf        = DIntSuffix::u;
    DWide       overlap;         // bits shared with an exclusive sibling
    int         children   = 0;
    std::string error;
    std::string ctype;           // a macro's value's C type
    std::string expansion;       // a macro's name, fully expanded
};

// 1.3    resolution
//------------------------------------------------------------------------------
// 1.3.1
// DResolution
//   struct: a whole sheet resolved. `rows` is in the tree's depth-first
// order, root excluded; `usage` has an entry per bit of the sheet's width.
// `definition_notes` has, for each of the sheet's definition files, what
// the preprocessor could not read in it, or assumed, each "line N: ...".
struct DResolution
{
    int                                   width    = 0;
    std::vector<DResolvedRow>             rows;
    std::vector<DIssue>                   issues;
    std::vector<std::vector<std::string>> definition_notes;
    std::vector<int>                      usage;
    DWide                                 allocated;
    DWide                                 collisions;
    int                                   errors   = 0;
    int                                   warnings = 0;
    std::map<int, std::size_t>            index;
    std::map<std::string, int>            by_full;

    /**
     * @brief The resolved row for an id.
     *
     * @param[in] _id  the row's id.
     * @return the row, or `nullptr` when no row has the id.
     */
    D_NODISCARD
    const DResolvedRow* find(
        int _id
    ) const
    {
        const auto found = index.find(_id);

        return (found == index.end()) ? nullptr
                                      : &rows[found->second];
    }
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    resolve
//------------------------------------------------------------------------------
/**
 * @brief Resolves a sheet.
 *
 * @param[in] _sheet  the sheet.
 * @return every row's name, value and colour, every issue found, and the
 *         usage of each bit. A row in error has no value and is named in
 *         an issue of severity error.
 */
D_NODISCARD
DResolution
resolve(
    const DSheet& _sheet
);

/**
 * @brief Resolves a sheet as a window shows it.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _look   the colours it is shown with, every automatic one
 *                    filled in (make_look): the rows the sheet leaves
 *                    automatic take their colours from its palette,
 *                    saturation and brightness.
 * @return as resolve(_sheet).
 */
D_NODISCARD
DResolution
resolve(
    const DSheet&          _sheet,
    const DColourSettings& _look
);

// 2.2    Names
//------------------------------------------------------------------------------
/**
 * @brief Finds the row a name means, as seen from one row.
 *
 * @note A macro name matches first. A local name then matches if one row
 *       has it, or one sibling of _from does; otherwise it is ambiguous.
 *
 * @param[in]  _resolution  the sheet's resolution.
 * @param[in]  _name        the name, local or macro.
 * @param[in]  _from        the row the name is written in.
 * @param[out] _error       why there is no row, when there is none.
 * @return the row's id, or 0.
 */
D_NODISCARD
int
find_name(
    const DResolution& _resolution,
    const std::string& _name,
    int                _from,
    std::string&       _error
);

// 2.3    A wide sheet's C
//------------------------------------------------------------------------------
// 2.3.1
// DCConstant
//   struct: the integer C knows a row of a wide sheet by, if it knows it by
// one.
struct DCConstant
{
    bool        ok       = false;
    DU64        value    = 0;
    bool        negative = false;
    std::string error;
};

/**
 * @brief The integer a row of a sheet wider than an integer is in C.
 *
 * @note No integer holds such a sheet's values, so its symbols are what
 *       names a place in its arrays: a bit or a range is its lowest bit's
 *       number, a value the bits its field holds - what the field's _GET
 *       reads, so a negative number is its field's pattern - a literal
 *       its number, a macro the integer it evaluates to. An expression's
 *       bits, and a literal's past the 64th, are a set no integer holds,
 *       and have none.
 *
 * @param[in] _row  the resolved row.
 * @return the integer, or `ok == false` and why.
 */
D_NODISCARD
DCConstant
wide_constant(
    const DResolvedRow& _row
);

/**
 * @brief Says whether a name is a C identifier: a letter or an underscore, then
 *        letters, digits and underscores.
 *
 * @param[in] _name  the name.
 * @return whether it is.
 */
D_NODISCARD
bool
is_identifier(
    const std::string& _name
);

/**
 * @brief Says whether a name has a form C and C++ reserve: an underscore and a
 *        capital to begin, or two underscores anywhere.
 *
 * @param[in] _name  the name.
 * @return whether it has.
 */
D_NODISCARD
bool
is_reserved(
    const std::string& _name
);

/**
 * @brief A macro row's body as C: each {NAME} replaced by that symbol's
 *        macro name.
 *
 * @note A brace pair is a placeholder only around a name that is not one
 *       of the macro's parameters and names a symbol; any other is C's
 *       brace, and stays.
 *
 * @param[in]  _resolution  the sheet's resolution.
 * @param[in]  _macro       the macro row.
 * @param[out] _unknown     the placeholders' names that name no symbol;
 *                          may be nullptr.
 * @return the body.
 */
D_NODISCARD
std::string
macro_body(
    const DResolution&        _resolution,
    const DRow&               _macro,
    std::vector<std::string>* _unknown
);

// 2.4    The order rows are shown in
//------------------------------------------------------------------------------
/**
 * @brief The order a sheet's rows are shown in: the sheet's own, or each
 *        group's rows sorted as its grid's sort_by and sort_descending say
 *        - groups first among their siblings, sorted by name where the
 *        key is a name and in the sheet's order where it is not; rows the
 *        key says nothing of, such as a symbol with no value sorted by
 *        value, after those it does; and rows the key cannot tell apart in
 *        the sheet's order.
 *
 * @param[in] _sheet       the sheet, whose grid says how to sort.
 * @param[in] _resolution  the sheet's resolution.
 * @return indices into _resolution.rows, each row once, depth-first as
 *         rows is: every row after the group it is in, and before that
 *         group's next row. For the sheet's own order, 0, 1, 2, ...
 */
D_NODISCARD
std::vector<std::size_t>
display_order(
    const DSheet&      _sheet,
    const DResolution& _resolution
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_RESOLVE_HPP
