/*******************************************************************************
* djinterp [tools]                                           djinterp_commands.h
*
* The djinterp program's 0.8 preview: a program on the command-line kit
* whose commands read the djins and the settings of the program's registry
* (docs/djinterp/modules/interp/cpp/DESIGN.html, 6.4).
*
*     djinterp list                        the djins, a line each, then the
*                                          settings no djin names
*     djinterp describe DJIN               a djin's commands and settings,
*                                          or a frame's settings
*     djinterp get [--show-origin] [NAME]...
*                                          settings as statements that load
*                                          back; every one, without a NAME
*     djinterp set [--section=PROGRAM] [--unchecked] SETTING...
*                                          settings, each NAME=VALUE,
*                                          written to the user's file, for
*                                          every program or PROGRAM alone,
*                                          read as FILE's next run; another
*                                          program's, at --unchecked, as
*                                          given
*     djinterp DJIN COMMAND [ARGUMENT]...  a djin's command
*     djinterp -c LINE | SCRIPT | [-i]     with no command, a script of the
*                                          language, the djins' commands
*                                          its commands (djinterp_script.h)
*                                          where it is built with them
*
*   The djins are the program's own, registered before its first parse:
* desc's, and awk's where it is built with dawk's interpreter. `list` names
* each, then the settings the registry holds that no djin names - the kit's
* `cli` among them - as "settings only".
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/djinterp/djinterp_commands.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TOOLS_DJINTERP_COMMANDS_H
#define DJINTERP_TOOLS_DJINTERP_COMMANDS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"               // framework root
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser
#include "../../../../inc/djinterp/tools/cli/c/cli_program.h"  // dj_cli_program


D_EXTERN_C_BEGIN

// d_djinterp_program_make
/**
 * @brief Makes the program over a parser d_arg_parser_init made: the kit's
 *        program, its djins' set over the program's registry, its four
 *        commands, a command group for each djin with commands, and, where
 *        it is built with the interpreter, the run with no command, which
 *        runs a script.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether everything was made; on failure the program's run says
 *         why, as the kit's does.
 */
bool
d_djinterp_program_make(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
);

D_EXTERN_C_END


#endif  // DJINTERP_TOOLS_DJINTERP_COMMANDS_H
