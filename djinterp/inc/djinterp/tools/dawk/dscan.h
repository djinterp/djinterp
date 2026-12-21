/*******************************************************************************
* djinterp [tools]                                                       dscan.h
*
*   Where an awk block ends: the scanner a reader of another language uses to
* find the brace that closes an awk program inside its own text, as
* djinterp's reader does for an awk block. It lexes as dawk does (dlex.h):
* strings and their escapes, a regular expression wherever awk reads a slash
* as one, a comment to the end of its line, a backslash before a newline. So
* a brace inside any of those closes nothing, and braces the program opens
* close their own.
*   A block the text ends inside is UNCLOSED: more text could close it, so a
* reader at a prompt waits for more. That takes in text ending inside a
* string, a regular expression, an escape or a comment, or after a backslash
* that would continue the line. A string or a regular expression a newline
* ends is LEXICAL, as is a byte that begins no token: awk refuses them
* whatever follows, so the reader reports them at once.
*   Both are reported through parse's diagnostic sink, in the domain
* D_PARSE_DIAG_DOMAIN_AWK; an UNCLOSED block's diagnostic carries
* D_PARSE_DIAG_FLAG_INCOMPLETE. This unit is the only one of dawk's that
* needs parse: dlex.h needs nothing of djinterp, and dawk the tool builds
* without it.
*
* HOW TO USE
* ----------
* With `text` the bytes after an awk block's opening brace, and `at` where
* they start in their source:
*     struct dj_awk_block_end end;
*
*     if (d_awk_scan_block(text, length, &at, diag, &end))
*     {
*         ... the program is text[0] to text[end.offset - 1] ...
*     }
*     else if (end.status == D_AWK_BLOCK_UNCLOSED)
*     {
*         ... read more, and scan the whole text again ...
*     }
* The sink holds the error either way it fails, the first with the flag.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It needs parse's diagnostic.h, with the
* domain and the flag above.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dscan.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Results
         1.  dj_awk_block_status
         2.  dj_awk_scan_diag
         3.  dj_awk_block_end
2.  OPERATIONS
    ----------
    1.  Scanning
         1.  d_awk_scan_block
*/

#ifndef DJINTERP_TOOLS_DAWK_DSCAN_H
#define DJINTERP_TOOLS_DAWK_DSCAN_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../modules/parse/c/diagnostic.h"  // dj_parse_diag_sink, span

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Results
//------------------------------------------------------------------------------
// 1.1.1
// dj_awk_block_status
//   enum: how a scan ended.
enum dj_awk_block_status
{
    D_AWK_BLOCK_CLOSED = 0,  // the closing brace was found
    D_AWK_BLOCK_UNCLOSED,    // the text ended first: more could close it
    D_AWK_BLOCK_LEXICAL,     // awk's lexer refused a token first
    D_AWK_BLOCK_NO_MEMORY    // memory ran out
};

// 1.1.2
// dj_awk_scan_diag
//   enum: the scanner's codes, in the domain D_PARSE_DIAG_DOMAIN_AWK. A
// string, a regular expression, an escape or a byte may be UNCLOSED or
// LEXICAL as the text ends; the code says which token, the status which.
enum dj_awk_scan_diag
{
    D_AWK_SCAN_DIAG_BLOCK = 0,  // the text ends before the closing brace
    D_AWK_SCAN_DIAG_STRING,     // a string literal not closed
    D_AWK_SCAN_DIAG_REGEX,      // a regular expression not closed
    D_AWK_SCAN_DIAG_ESCAPE,     // a backslash with nothing after it
    D_AWK_SCAN_DIAG_BYTE,       // a byte that begins no token
    D_AWK_SCAN_DIAG_MEMORY      // memory ran out
};

// 1.1.3
// dj_awk_block_end
//   struct: where and how a scan ended. The position counts from the start
// of the text scanned, the byte after the block's opening brace, with lines
// and columns from 1 and columns in bytes; the sink's span adds where the
// text starts in its source.
struct dj_awk_block_end
{
    enum dj_awk_block_status status;
    enum dj_awk_scan_diag    code;     // as reported; BLOCK when closed
    size_t                   offset;   // the closing brace's, or the error's
    size_t                   line;
    size_t                   column;
    const char*              message;  // NULL when closed; static text
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Scanning
//------------------------------------------------------------------------------
// 2.1.1
// d_awk_scan_block
//   function: finds the brace that closes an awk block.
/**
 * @brief Scans the text after an awk block's opening brace for the brace
 *        that closes it, lexing as dawk does.
 *
 * @note A scan that fails reports one diagnostic to the sink: severity
 *       ERROR, FATAL for memory; domain D_PARSE_DIAG_DOMAIN_AWK; the code;
 *       the span, at the error, plus `_at`'s place; and the lexer's own
 *       words, which may say more than `message` (the byte, say). An
 *       UNCLOSED one carries D_PARSE_DIAG_FLAG_INCOMPLETE. A scan that finds
 *       the brace reports nothing.
 * @note The position, in `_out` as in the span, is where dawk's own parser
 *       would report the same error: for a string or a regular expression a
 *       newline ends, the newline; for one the text ends inside, the end.
 *
 * @param[in]     _text    the bytes after the opening brace; need not end in
 *                         a NUL; may be NULL when `_length` is 0.
 * @param[in]     _length  how many there are.
 * @param[in]     _at      where `_text` starts in its source, for the
 *                         sink's span: its `source`, `offset`, `line` and
 *                         `column`; a line of 0 leaves the span's line and
 *                         column 0, as not computed. NULL for the start of
 *                         source 0.
 * @param[in,out] _diag    the sink; may be NULL.
 * @param[out]    _out     where and how the scan ended; may be NULL.
 * @return `true` if the closing brace was found; `false` otherwise, with
 *         `_out` and the sink saying why, or, for no text with a length,
 *         with neither touched.
 */
bool
d_awk_scan_block(
    const char*                 _text,
    size_t                      _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    struct dj_awk_block_end*    _out
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TOOLS_DAWK_DSCAN_H
