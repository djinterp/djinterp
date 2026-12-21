/*******************************************************************************
* djinterp [tools]                                                       djman.h
*
* djman, the man-page renderer's program: a program on the command-line kit
* that writes a program's manual page from its help description and its
* prose, or from a hand-written mdoc(7) page, as mdoc, man(7) or the wiki's
* CommonMark (parse.man, man.h).
*
*     djman [--format=FORMAT] [-o FILE] DESCRIPTION [PROSE]
*                               the page of a description (djinterp.help/1.0)
*                               and its prose, CommonMark
*     djman [--format=FORMAT] [-o FILE] PAGE
*                               a hand-written mdoc page, as another form
*     djman MANIFEST            each page a manifest (djinterp.man/1.0)
*                               names, written where it says
*
*   What a file is, djman reads from it: a description and a manifest are
* JSON objects, told apart by their `format`; any other file is an mdoc
* page. `--spans` says how the prose's code spans are read, over a page's
* manifest entry, over the knob's default (D_CFG_PARSE_MAN_SPANS);
* `--section`, `--date` and `--os` the page's head; `--check` reads and
* checks, and writes nothing. A page with an error is not written.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/djman/djman.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_DJMAN_H
#define DJINTERP_TOOLS_DJMAN_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"               // framework root
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser
#include "../../../../inc/djinterp/tools/cli/c/cli_program.h"  // dj_cli_program


D_EXTERN_C_BEGIN

// d_djman_program_make
/**
 * @brief Makes the program over a parser d_arg_parser_init made: the kit's
 *        program, its options, its operands, and its work.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether everything was made; on failure the program's run says
 *         why, as the kit's does.
 */
bool
d_djman_program_make(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
);

D_EXTERN_C_END


#endif  // DJINTERP_TOOLS_DJMAN_H
