/*******************************************************************************
* djinterp [tools]                                                       dedit.h
*
* Line editing:
*   Reads one line of a file by number, and replaces one line of a file in
* place, replaces a run of lines, or moves one sideways, whole or not at
* all.  Both preserve what they do not change: a line's own terminator is
* reproduced, so a fixer never normalises line endings it was not asked
* about.
*   This is deliberately the whole of the write path.  A repair that needs
* more than one line, or needs two edits ordered against each other, does not
* belong here - it belongs in the edit-collection engine that replaces this
* file once more than one extension produces repairs.
*
* HOW TO USE
* ----------
*   Reads and writes a file in place, one line or one run of lines at a time,
* each call whole or not at all; lines count from 1.
*     d_edit_read_line(path, line, text, sizeof(text));
*     d_edit_rewrite_line(path, line, replacement);
*     if (d_edit_may_shift_lines(path, first, last, delta))
*         d_edit_shift_lines(path, first, last, delta);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dedit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Reading
    2.  Writing
    3.  Shifting
*/

#ifndef DJINTERP_TOOLS_DAWK_DEDIT_H
#define DJINTERP_TOOLS_DAWK_DEDIT_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

// 1.1    Reading
//------------------------------------------------------------------------------
/**
 * @brief Drops a trailing newline and carriage return from a line.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @return the length without them.
 */
size_t
d_edit_trim_end(
    char*  _text,
    size_t _length
);

/**
 * @brief Reads one line of a file, by number, without its terminator.
 *
 * @param[in]  _path      the path.
 * @param[in]  _line      the line's number, counted from 1.
 * @param[out] _out       receives the text, terminated.
 * @param[in]  _out_size  the size of `_out`.
 * @return true when the line was read; false when the file cannot be read, has
 *         no such line, or the line does not fit in `_out`.
 */
bool
d_edit_read_line(
    const char* _path,
    uint32_t    _line,
    char*       _out,
    size_t      _out_size
);

// 1.2    Writing
//------------------------------------------------------------------------------
/**
 * @brief Replaces one line of a file in place.
 *
 * @param[in] _path         the path.
 * @param[in] _line         the line's number, counted from 1.
 * @param[in] _replacement  the line that takes its place, without a terminator.
 * @return true when the file was rewritten; false when it could not be read or
 *         written, or has no such line.
 */
bool
d_edit_rewrite_line(
    const char* _path,
    uint32_t    _line,
    const char* _replacement
);

/**
 * @brief Removes one line of a file, terminator and all.
 *
 * @param[in] _path  the path.
 * @param[in] _line  the line's number, counted from 1.
 * @return true when the file was rewritten; false when it could not be read or
 *         written, or has no such line.
 */
bool
d_edit_delete_line(
    const char* _path,
    uint32_t    _line
);

/**
 * @brief Inserts a line before another, spelling its terminator as the file
 *        spells its own.
 *
 * @param[in] _path  the path.
 * @param[in] _line  the line it goes before, counted from 1; one past the last
 *                   appends.
 * @param[in] _text  the line, without a terminator.
 * @return true when the file was rewritten; false when it could not be read or
 *         written, or `_line` is past the end.
 */
bool
d_edit_insert_line(
    const char* _path,
    uint32_t    _line,
    const char* _text
);

/**
 * @brief Replaces lines `_first` to `_last` of a file with `_text`.
 *
 * @param[in] _path   the file, rewritten in place.
 * @param[in] _first  the first line replaced, 1-based.
 * @param[in] _last   the last line replaced, at or after `_first`.
 * @param[in] _text   the lines that take their place, separated by `\n`
 *                    and with no terminator after the last.
 * @return true when the lines were replaced; false, with the file untouched,
 *         when it cannot be read or has fewer lines, and false when it
 *         cannot be written.
 * @post Each new line ends as `_first` did, LF or CRLF, and the last as
 *       `_last` did, so no line ending changes that was not asked about.
 */
bool
d_edit_replace_lines(
    const char* _path,
    uint32_t    _first,
    uint32_t    _last,
    const char* _text
);

// 1.3    Shifting
//------------------------------------------------------------------------------
/**
 * @brief Reports whether lines `_first` to `_last` of a file can all move
 *        `_delta` columns.
 *
 * @param[in] _path   the file.
 * @param[in] _first  the first line that moves, 1-based.
 * @param[in] _last   the last line that moves, at or after `_first`.
 * @param[in] _delta  columns right, or left where negative.
 * @return true when every line that holds anything can move: to the left,
 *         over spaces it has; to the right, ending within 80 characters.
 *         False otherwise, or when the file cannot be read or has fewer
 *         lines.
 */
bool
d_edit_may_shift_lines(
    const char* _path,
    uint32_t    _first,
    uint32_t    _last,
    int         _delta
);

/**
 * @brief Moves lines `_first` to `_last` of a file `_delta` columns, whole
 *        or not at all.
 *
 * @param[in] _path   the file, rewritten in place.
 * @param[in] _first  the first line that moves, 1-based.
 * @param[in] _last   the last line that moves, at or after `_first`.
 * @param[in] _delta  columns right, or left where negative.
 * @return true when the lines moved; false, with the file untouched, when
 *         d_edit_may_shift_lines refuses or the file cannot be read, and
 *         false when it cannot be written.
 * @post An empty line stays empty, and every line keeps its terminator.
 */
bool
d_edit_shift_lines(
    const char* _path,
    uint32_t    _first,
    uint32_t    _last,
    int         _delta
);


#endif  // DJINTERP_TOOLS_DAWK_DEDIT_H
