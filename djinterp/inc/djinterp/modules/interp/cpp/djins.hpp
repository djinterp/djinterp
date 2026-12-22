/*******************************************************************************
* djinterp [interp]                                                    djins.hpp
*
* A djin's commands run by the command language (docs/djinterp/modules/
* interp/cpp/DESIGN.html, sections 3.4 and 6.2): the call's face, `run`,
* which runs one command as the program runs it from the command line, and
* the script's, `add_djins`, which makes each djin of a set a command a
* script may name.
*   A djin's command is reached by two words, the djin's name and the
* command's, as on the command line (`djinterp DJIN COMMAND`): in a script,
* `awk run ...`. The words after them are the command's arguments, which the
* kit's argument parser reads with the options and operands the command's
* `define` adds, so that a command reads the same typed in a script as
* typed at a shell. The call record (djin.h) is filled as the program fills
* it, with the command's input, its blocks and a `run_block`, which the
* program, running no script, leaves null.
*   What a call comes to: the value the command left in its output; or, where
* it left none, the text it wrote to its standard output; and its status, 0
* done and yes, 1 done and no, 2 trouble. What it wrote to standard error is
* its message. A command given blocks of the language runs each through
* `run_block` on an item, the block's sequence folded with the item its
* input; one that takes no block, given one, is trouble. A block's place
* among the command's operands counts the words after the command's name:
* in `awk run -F, { ... }`, 1.
*   A raw block, text in a djin's own dialect, is read whole by the reader
* where its resolver says the command takes one; raw_blocks makes that
* resolver from a set of djins, from each command's `block` and
* `block_end`. The call gives the command its text, as the kind
* D_DJIN_BLOCK_RAW, and the command reads it as its dialect does. A raw
* block given to a command that takes blocks of the language is trouble,
* and so is a block of the language given to one that takes a raw block.
*
* HOW TO USE
* ----------
*   Register the djins in a set (djin.h, d_djin_register); give the set to
* add_djins with a commands table; read a script with the set's raw_blocks
* (language.hpp's parse_script); evaluate it with the table (evaluate.hpp).
* Or run one command with run, given the djin's record, its command's and
* the words.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The djins are the
* caller's set.
*
* CONFIGURATION
* -------------
*   C++11, the spine's floor: below it the header is empty, as evaluate.hpp
* is.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/interp/cpp/djins.hpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RUNNING A DJIN'S COMMAND
    ------------------------
    1.  The call's face
         1.  run
    2.  The script's face
         1.  add_djins
         2.  raw_blocks
*/

#ifndef DJINTERP_INTERP_DJINS_HPP
#define DJINTERP_INTERP_DJINS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// the spine is.
#include "../../../env/env.h"                      // D_ENV_LANG_*
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (RE_STD_HAS_INT64) )

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/djin.h"                // dj_djin, dj_djin_command,
                                      // dj_djin_set
#include "./evaluate.hpp"             // DBlock, DCommands, DOutcome, DValue
#include "./language.hpp"             // DBlockEndFn, DRawBlocks


NS_DJINTERP
NS_INTERP


//==============================================================================
// 1.  RUNNING A DJIN'S COMMAND
//==============================================================================

// 1.1    The call's face
//------------------------------------------------------------------------------
// 1.1.1
// run
/**
 * @brief Runs a djin's command, its arguments read as the command line's
 *        are.
 *
 * @param[in]     _djin     the djin.
 * @param[in]     _command  its command.
 * @param[in]     _argv     the command's words, its name first, then its
 *                          arguments.
 * @param[in]     _input    the value the command is given; nothing for none.
 * @param[in]     _blocks   its blocks of the language, in the order written;
 *                          each one's place among the command's operands is
 *                          its place among the words after its script's
 *                          verb (DBlock::argument).
 * @param[in,out] _program  the program, for the command's reports and its -q
 *                          and -v; `nullptr` says nothing.
 * @return what the command came to: the value it left, else the text it
 *         wrote, and its status; trouble, with why, for words the command's
 *         parse refuses, a command with no `run`, or blocks it does not take.
 */
DOutcome
run(
    const struct dj_djin&           _djin,
    const struct dj_djin_command&   _command,
    const std::vector<std::string>& _argv,
    const DValue&                   _input,
    const std::vector<DBlock>&      _blocks  = std::vector<DBlock>(),
    struct dj_cli_program*          _program = nullptr
);

// 1.2    The script's face
//------------------------------------------------------------------------------
// 1.2.1
// add_djins
/**
 * @brief Adds each djin of a set with commands to a commands table, under
 *        its name: a script's command `DJIN COMMAND ARGUMENT...` runs the
 *        djin's command, as run does.
 *
 * @param[in,out] _commands  the table; a command of a djin's name is
 *                           replaced.
 * @param[in]     _set       the djins, which must outlive the table's use.
 * @param[in,out] _program   the program the commands report through;
 *                           `nullptr` says nothing.
 *
 * A djin named with no command, or with one it has not, is trouble, with
 * the djin's commands named.
 */
void
add_djins(
    DCommands&                _commands,
    const struct dj_djin_set& _set,
    struct dj_cli_program*    _program = nullptr
);

// 1.2.2
// raw_blocks
/**
 * @brief Makes the reader's resolver of raw blocks over a set of djins: the
 *        words `DJIN COMMAND` of a command that takes a raw block give its
 *        `block_end`.
 *
 * @param[in] _set  the djins, held by address: it must outlive the
 *                  resolver's use.
 * @return the resolver, for parse_script; it gives `nullptr` for words that
 *         name no djin of the set, no command of the djin, or a command that
 *         takes no raw block.
 */
DRawBlocks
raw_blocks(
    const struct dj_djin_set& _set
);

NS_END  // interp
NS_END  // djinterp

#endif  // floor, for now, and the 64-bit integer


#endif  // DJINTERP_INTERP_DJINS_HPP
