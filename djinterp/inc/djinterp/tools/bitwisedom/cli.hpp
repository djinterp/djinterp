/*******************************************************************************
* djinterp [tools]                                                       cli.hpp
*
* bitwisedom's command line.
*   `bitwisedom COMMAND ...` reads, writes and changes sheets without the
* window, as GRAMMAR.html (tools/cli/, section 10) sets out: gen, check, show,
* decode, eval, convert and examples read a sheet; new, import, add,
* remove, rename, move, set, get and op make or change one; gui opens the
* window, a module the program loads only then. The program is made with
* djinterp's command-line kit, so its options, its help, its diagnostics
* and its exit statuses are every djinterp program's.
*   `bitwisedom-gen` is the generator's command line from before: the same
* work as `bitwisedom gen`, under the options it always took, so that build
* scripts written for it run unchanged.
*   The window, which is built apart from djinterp (build/cmake/config/ui),
* takes its SHEET operands one of two ways (ruling cli-taken 25): every one
* handed over, what it will not open said on standard error as it starts and
* the run ending in trouble when it closes (window_sheet_opens, the default);
* or by the commands' rules, so that `bitwisedom gui` refuses what they
* refuse, in their words, before any window opens (window_sheet_of).
*   Both programs and the window keep their settings in a djin of
* bitwisedom's own, `bitwisedom`: `bitwisedom.keys`, what `set` and `get`
* take as a KEY, and `bitwisedom.sheets`, what the window does with a SHEET
* it cannot open. Each is read from the user's settings file (in its
* `[bitwisedom]` section, or every program's lines), from the environment
* (`DJINTERP_BITWISEDOM_KEYS`, then `BITWISEDOM_BITWISEDOM_KEYS`) and from
* the command line (`--bitwisedom.keys=paths`), as every djin's setting is;
* `--keys` and `--sheets` stand above it for a run.
*
* HOW TO USE
* ----------
*   main calls run_cli or run_gen_front with its arguments. The window's
* module takes its operands through window_sheet_of or window_sheet_opens,
* and registers the djin with register_djin before its program runs, as
* run_cli does.
*
* OPTIONS
* -------
*   `--keys=WHICH` on `set` and `get` (names, paths or both), `--sheets=HOW`
* on `gui` (report or refuse), and the settings `bitwisedom.keys` and
* `bitwisedom.sheets` beneath them; every djinterp program's standard
* options and settings besides.
*
* CONFIGURATION
* -------------
*   D_CFG_BITWISEDOM_KEYS and D_CFG_BITWISEDOM_GUI_SHEETS
* (cfg_bitwisedom.h) are the two settings' defaults.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/cli.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROGRAMS
    ------------
    1.  The programs
         1.  run_cli
         2.  run_gen_front
2.  THE WINDOW'S SHEETS
    -------------------
    1.  The window's sheets
         1.  DWindowSheet
         2.  window_sheet_of
         3.  window_sheet_opens
3.  THE DJIN
    --------
    1.  The djin
         1.  register_djin
         2.  keys_setting
         3.  sheets_setting
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_CLI_HPP
#define DJINTERP_TOOLS_BITWISEDOM_CLI_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root


namespace djinterp
{
namespace cli
{

class DProgram;

}  // namespace cli
}  // namespace djinterp

namespace bitwisedom
{


//==============================================================================
// 1.  THE PROGRAMS
//==============================================================================

// 1.1    The programs
//------------------------------------------------------------------------------
// 1.1.1
// run_cli
/**
 * @brief Runs `bitwisedom` on main's arguments.
 *
 * @param[in] _argc  the argument count.
 * @param[in] _argv  the arguments, `_argv[0]` the program's path.
 * @return the status main returns: 0 done, 1 done and the answer is no, 2
 *         trouble (GRAMMAR.html, section 8).
 */
D_NODISCARD
int
run_cli(
    int                _argc,
    const char* const* _argv
);

// 1.1.2
// run_gen_front
/**
 * @brief Runs `bitwisedom-gen` on main's arguments: `bitwisedom gen` under
 *        the options bitwisedom-gen always took, and its `--example`,
 *        `--list-examples` and `--save-example`.
 *
 * @param[in] _argc  the argument count.
 * @param[in] _argv  the arguments, `_argv[0]` the program's path.
 * @return the status main returns, as `bitwisedom gen`'s.
 */
D_NODISCARD
int
run_gen_front(
    int                _argc,
    const char* const* _argv
);


//==============================================================================
// 2.  THE WINDOW'S SHEETS
//==============================================================================

// 2.1    The window's sheets
//------------------------------------------------------------------------------
// 2.1.1
// DWindowSheet
//   struct: a SHEET operand as the window opens one: a built-in example, by
// its place in example_names(), or a file - a sheet, a bitfield, an export,
// or code to import - by its path.
struct DWindowSheet
{
    int         example = -1;
    std::string path;
};

// 2.1.2
// window_sheet_of
/**
 * @brief Takes a SHEET operand for the window, by the rules the commands
 *        read one by: `example:NAME` names a built-in example; anything
 *        else is a file, which must be readable; and `-`, standard input,
 *        is refused, since a window cannot read it.
 *
 * @param[in]  _program  the window's program, which says what is wrong
 *                       with the operand as the commands say it.
 * @param[in]  _operand  the operand.
 * @param[out] _sheet    the example or the file.
 * @return `true` if the window can open it; `false`, having said why.
 */
D_NODISCARD
bool
window_sheet_of(
    ::djinterp::cli::DProgram& _program,
    const std::string&         _operand,
    DWindowSheet&              _sheet
);

// 2.1.3
// window_sheet_opens
/**
 * @brief Takes a SHEET operand as the window will open it, whether it can
 *        or not: `example:NAME` a built-in example, by its place, where
 *        there is one; anything else a file, by its path.
 *
 * @note What the window will not open is said as an error, in the
 *       commands' words, without ending the run: a name no example has; `-`,
 *       standard input, which a window cannot read; a file it cannot read;
 *       JSON that is no sheet, bitfield or export; code with no #define to
 *       import. The file is read as the window reads it.
 *
 * @param[in]  _program  the window's program, which says what is wrong.
 * @param[in]  _operand  the operand.
 * @param[out] _sheet    the example, or the file the window is to try.
 * @return `true` if the window will open it; `false`, having said why.
 */
D_NODISCARD
bool
window_sheet_opens(
    ::djinterp::cli::DProgram& _program,
    const std::string&         _operand,
    DWindowSheet&              _sheet
);


//==============================================================================
// 3.  THE DJIN
//==============================================================================

// 3.1    The djin
//------------------------------------------------------------------------------
// 3.1.1
// register_djin
/**
 * @brief Registers bitwisedom's djin, `bitwisedom`, in the program's
 *        registry, its two rows' defaults the knobs: `keys` (names, paths
 *        or both; D_CFG_BITWISEDOM_KEYS) and `sheets` (refuse or report;
 *        D_CFG_BITWISEDOM_GUI_SHEETS). Before the program's first parse,
 *        so that the kit reads them from the user's file, the environment
 *        and the command line.
 *
 * @note One already there is kept. A program that cannot register it reads
 *       the knobs, as the two queries below do.
 *
 * @return `true` if the djin is in the registry.
 */
D_NODISCARD
bool
register_djin();

// 3.1.2
// keys_setting
/**
 * @brief Reads `bitwisedom.keys`: what `set` and `get` take as a KEY where
 *        `--keys` does not say.
 *
 * @return D_CFG_BITWISEDOM_KEYS_* bits: the djin's `keys` row, or the knob
 *         D_INTERNAL_BITWISEDOM_KEYS where the djin is not registered.
 */
D_NODISCARD
int
keys_setting();

// 3.1.3
// sheets_setting
/**
 * @brief Reads `bitwisedom.sheets`: what the window does with a SHEET it cannot
 *        open where `--sheets` does not say.
 *
 * @return one of D_CFG_BITWISEDOM_GUI_SHEETS_*: the djin's `sheets` row, or the
 *         knob D_INTERNAL_BITWISEDOM_GUI_SHEETS where the djin is not
 *         registered.
 */
D_NODISCARD
int
sheets_setting();

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_CLI_HPP
