/*******************************************************************************
* djinterp [interp]                                                   awk_djin.h
*
*   awk as a djin (docs/djinterp/modules/interp/cpp/DESIGN.html, section 7):
* the record djinterp registers as `awk`, whose settings are the awk frame
* (tools/dawk/dframe.h) and whose one command, `run`, runs an awk program
* through dawk's hooks alone (dinterp.h, dsource.h), as decision 6 has it.
*   `run` takes the program as a raw block, as the text of its first operand,
* or from a file (-f); its other operands are awk's, files and assignments.
* A raw block is the program's one rule, with no pattern, its braces the
* action's: `awk run { print $1 }` runs `{ print $1 }`. A program of more
* rules, or of BEGIN and END, is given as text.
* The frame's rows are given to the run first, then -F and each -v, which
* win over them. Its input, where no file is named, is the call's value: a
* text goes to dawk whole, for RS to split; a list one record for each item,
* through a record source; a number or a truth its text. With no value, a
* run from a script reads nothing, and one from the command line, which has
* no `run_block`, reads standard input, as awk does. What print and printf
* write comes back through the call's output, and "/dev/stderr" through its
* error. Its status: 0 for an exit of 0, 1 for 1, and trouble for any other,
* and for a program that does not parse.
*   A raw block's end is dawk's to find: d_awk_djin_block_end is the
* command's `block_end`, over awk's scanner (dscan.h), so that a brace in one
* of awk's strings or regular expressions closes nothing.
*
* HOW TO USE
* ----------
*   Register the record in a program's set, which registers the awk frame in
* its registry, and link dawk's interpreter with it:
*     d_djin_register(&djins, d_awk_djin_record());
* In a script, `awk run { print $1 }`, read with the set's raw_blocks
* (interp/cpp/djins.hpp); on the command line, `djinterp awk run
* '{ print $1 }' FILE`.
*
* OPTIONS
* -------
*   The awk frame's four rows, awk.fs, awk.ofs, awk.rs and awk.ors
* (dframe.h). `run` takes -F FS, -v NAME=VALUE, which may be given again,
* and -f FILE.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. dawk's interpreter opens pipes with
* POSIX's popen, so a build links it where the C library declares popen;
* D_AWK_STRICT_POSIX refuses the record source a list goes through. On the
* option core's 64-bit floor, as the frame is.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/interp/c/awk_djin.h
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RECORD
    ----------
    1.  d_awk_djin_record
    2.  d_awk_djin_block_end
*/

#ifndef DJINTERP_C_INTERP_AWK_DJIN_H
#define DJINTERP_C_INTERP_AWK_DJIN_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./djin.h"               // struct dj_djin
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN

// forward declarations
struct dj_parse_span;       // parse's span (parse/c/diagnostic.h)
struct dj_parse_diag_sink;  // parse's diagnostic sink (parse/c/diagnostic.h)


//==============================================================================
// 1.  THE RECORD
//==============================================================================

// 1.1    d_awk_djin_record
//------------------------------------------------------------------------------
/**
 * @brief Gives awk's djin record: `awk`, its command `run`, and the awk
 *        frame as its settings.
 *
 * @return the record, static; never null.
 */
const struct dj_djin*
d_awk_djin_record(void);

// 1.2    d_awk_djin_block_end
//------------------------------------------------------------------------------
/**
 * @brief Finds the brace that closes a raw block of awk: `run`'s
 *        `block_end`, over d_awk_scan_block.
 *
 * @param[in]     _text    the bytes after the opening brace; need not end in
 *                         a NUL; may be null where `_length` is 0.
 * @param[in]     _length  how many there are.
 * @param[in]     _at      where they start, for the sink's spans; or null.
 * @param[in,out] _diag    parse's diagnostic sink; or null.
 * @param[out]    _end     the closing brace's offset among the bytes.
 * @return `true` where the block closed; `false` otherwise, with the
 *         scanner's one diagnostic in the sink, flagged
 *         D_PARSE_DIAG_FLAG_INCOMPLETE where the text ran out first.
 */
bool
d_awk_djin_block_end(
    const char*                 _text,
    size_t                      _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    size_t*                     _end
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_INTERP_AWK_DJIN_H
