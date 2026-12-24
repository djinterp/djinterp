/*******************************************************************************
* djinterp [tools]                                             djinterp_script.h
*
* The djinterp program's scripts: the 0.9 interpreter's face for the program
* (docs/djinterp/modules/interp/cpp/DESIGN.html, 6.4), a script of the
* command language read and run with the program's djins as its commands.
*
*     djinterp -c LINE      the line, a script
*     djinterp FILE         the file's text
*     djinterp [-]          standard input's: the whole of it, a script; at
*                           a terminal, or with -i, a prompt, a script at a
*                           time
*
*   A script is read with the djins' raw blocks (interp/cpp/djins.hpp) and
* evaluated with each djin of the program's set a command of it, `awk run
* { print $1 }`, and each of the program's own commands one under its own
* name, `get awk.fs`, a statement at a time (evaluate.hpp, evaluate_each).
* The program's own are given as a record no set registers, run as a djin's
* command is (djins.hpp, run); its `set` binds for the session. What
* each statement comes to is written to the program's output as it comes,
* as a shell writes each command's output: a text as it is, ended by a
* newline where it has none; any other value as the language shows it, on a
* line of its own; nothing, and an empty text, as nothing. A script that
* does not read is said, each error at its place, and runs nothing; a
* statement that comes to trouble is said at its place, and the next one
* runs, as a sequence runs it. Each place is the script's name, its line
* and its column, in characters: `-c:1:9: error: unclosed raw block`. The
* status is the last statement's: 0 done and yes, 1 done and no, 2 trouble;
* a script of no statement, blank or comments alone, is 0.
*   The prompt writes D_CFG_DJINTERP_PROMPT to its stream before a script's
* first line, and D_CFG_DJINTERP_PROMPT_MORE before each line a script that
* has not ended needs (DScript::incomplete), and runs each script as it
* ends. A blank line runs nothing, and a script that does not read, or comes
* to trouble, is said and the prompt goes on. Its lines are counted from the
* first the prompt read, so that a place names the line as typed.
*   The interpreter is C++, a preview with no C face of its own until a C
* core gives it one (the roadmap's ruling 13). These two are the program's
* own face on it, defined in djinterp_script.cpp, and are no library's.
*
* HOW TO USE
* ----------
*   The program's work for a run with no command calls d_djinterp_script_run
* with the text of -c, of FILE or of standard input, or
* d_djinterp_script_prompt with standard input and standard error.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The program's -c,
* FILE and -i choose which is called (djinterp_commands.c).
*
* CONFIGURATION
* -------------
*   D_CFG_DJINTERP_PROMPT, D_CFG_DJINTERP_PROMPT_MORE: the prompt's two texts
* (djinterp_script.cpp). The program calls these where it is built with
* them (D_CFG_DJINTERP_SCRIPTS), as its leaf builds it where a C++ compiler
* is found.
*
*
* requires:  C99   <--> C23, or
*            C++11 <--> C++26
* path:      /src/djinterp/tools/djinterp/djinterp_script.h
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TOOLS_DJINTERP_SCRIPT_H
#define DJINTERP_TOOLS_DJINTERP_SCRIPT_H 1

// std
#include <stddef.h>  // size_t
#include <stdio.h>   // FILE
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN

// forward declarations
struct dj_cli_program;  // the kit's program (cli_program.h)
struct dj_djin;         // the program's own commands (interp/c/djin.h)
struct dj_djin_set;     // the program's djins (interp/c/djin.h)

// d_djinterp_script_run
/**
 * @brief Reads a script and runs it a statement at a time, with the
 *        program's djins as its commands, writing what each comes to.
 *
 * @param[in,out] _program  the program: its output, and its reports.
 * @param[in]     _set      the program's djins.
 * @param[in]     _own      the program's own commands, each a command of
 *                          the script under its name; or NULL for none.
 * @param[in]     _name     the script's name in a report: "-c", the file's
 *                          path, or "-" for standard input.
 * @param[in]     _text     the script's text; need not end in a NUL, and
 *                          may be NULL where `_length` is 0.
 * @param[in]     _length   how many bytes it has.
 * @return the last statement's status: D_CLI_EXIT_OK, _NO or _TROUBLE;
 *         D_CLI_EXIT_OK for a script of no statement; D_CLI_EXIT_TROUBLE,
 *         said, for a script that does not read, an output that refuses
 *         what it is given, and memory that runs out.
 */
int
d_djinterp_script_run(
    struct dj_cli_program*    _program,
    const struct dj_djin_set* _set,
    const struct dj_djin*     _own,
    const char*               _name,
    const char*               _text,
    size_t                    _length
);

// d_djinterp_script_prompt
/**
 * @brief Reads scripts a line at a time at a prompt, and runs each as it
 *        ends, as d_djinterp_script_run runs one, its reports named "-".
 *
 * @param[in,out] _program  the program: its output, and its reports.
 * @param[in]     _set      the program's djins.
 * @param[in]     _own      the program's own commands; or NULL for none.
 * @param[in,out] _in       where the lines are read from.
 * @param[in,out] _prompt   where the prompt is written; NULL for none.
 * @return the last script's status; D_CLI_EXIT_OK where the input ended
 *         before any ran; D_CLI_EXIT_TROUBLE, said, for a script the input
 *         ended inside, an input that could not be read, an output that
 *         refuses what it is given, and memory that runs out.
 */
int
d_djinterp_script_prompt(
    struct dj_cli_program*    _program,
    const struct dj_djin_set* _set,
    const struct dj_djin*     _own,
    FILE*                     _in,
    FILE*                     _prompt
);

D_EXTERN_C_END


#endif  // DJINTERP_TOOLS_DJINTERP_SCRIPT_H
