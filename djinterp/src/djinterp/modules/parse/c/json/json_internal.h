/*******************************************************************************
* djinterp [parse.json]                                          json_internal.h
*
* The JSON reader's internals, shared by json.c, json_value.c and
* json_tree.c: the machine's states, a position, a number's scan, and the
* helpers more than one of them calls. Not part of parse's interface.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/json/json_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_PARSE_JSON_INTERNAL_H
#define DJINTERP_C_PARSE_JSON_INTERNAL_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/json/json.h"  // the reader


D_EXTERN_C_BEGIN

// dj_internal_json_state
//   enum: what may come next, as a reader's `state` holds it. TOP: the text's
// value; AFTER_TOP: only space, then the end; OBJECT_FIRST: a name or `}`;
// OBJECT_NAME: a name, after a comma; OBJECT_COLON: `:`; OBJECT_VALUE: a
// member's value; OBJECT_NEXT: `,` or `}`; ARRAY_FIRST: a value or `]`;
// ARRAY_VALUE: a value, after a comma; ARRAY_NEXT: `,` or `]`; DONE: the
// end was given; FAILED: an error was.
enum dj_internal_json_state
{
    D_INTERNAL_JSON_TOP          = 0,
    D_INTERNAL_JSON_AFTER_TOP    = 1,
    D_INTERNAL_JSON_OBJECT_FIRST = 2,
    D_INTERNAL_JSON_OBJECT_NAME  = 3,
    D_INTERNAL_JSON_OBJECT_COLON = 4,
    D_INTERNAL_JSON_OBJECT_VALUE = 5,
    D_INTERNAL_JSON_OBJECT_NEXT  = 6,
    D_INTERNAL_JSON_ARRAY_FIRST  = 7,
    D_INTERNAL_JSON_ARRAY_VALUE  = 8,
    D_INTERNAL_JSON_ARRAY_NEXT   = 9,
    D_INTERNAL_JSON_DONE         = 10,
    D_INTERNAL_JSON_FAILED       = 11
};

// dj_internal_json_mark
//   struct: a position, where a span will begin.
struct dj_internal_json_mark
{
    uint32_t offset;
    uint32_t line;
    uint32_t column;
};

// dj_internal_json_number_scan
//   struct: what d_internal_json_scan_number found: a number's `length` and
// flags where it keeps the grammar; where it breaks it, a `reason`, the
// offset `stop` of the byte that breaks it, and `at_end` where that is the
// text's end.
struct dj_internal_json_number_scan
{
    uint32_t    length;
    uint32_t    stop;
    const char* reason;
    uint8_t     flags;
    uint8_t     at_end;
};

/**
 * @brief The template a code's row of parse.json's table gives.
 *
 * @param[in] _code  the code.
 * @return the template, or NULL for a code with no row or a build that carries
 *         no text.
 */
const char*
d_internal_json_pattern(
    uint16_t _code
);

/**
 * @brief Reports a diagnostic in the JSON domain, with a note after it, and
 *        counts it on the reader.
 *
 * @param[in,out] _reader      the reader, whose sink, if any, takes the report.
 * @param[in]     _severity    a dj_parse_severity value.
 * @param[in]     _code        the diagnostic's code.
 * @param[in]     _span        where it stands.
 * @param[in]     _facts       its facts; may be NULL with a count of 0.
 * @param[in]     _fact_count  how many.
 * @param[in]     _note_code   the note's code; 0xFFFF for no note.
 * @param[in]     _note_span   where the note stands; read only with a note.
 */
void
d_internal_json_report(
    struct dj_parse_json_reader*     _reader,
    int                              _severity,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count,
    uint16_t                         _note_code,
    struct dj_parse_span             _note_span
);

/**
 * @brief Writes a code point as at least four upper-case hexadecimal digits,
 *        and a NUL.
 *
 * @param[in]  _code_point  the code point.
 * @param[out] _out         receives the digits; at least 7 bytes.
 * @return the digits' count, 4 to 6.
 */
uint32_t
d_internal_json_hex4(
    uint32_t _code_point,
    char*    _out
);

/**
 * @brief Reads RFC 8259's grammar of a number at the start of a text.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its length in bytes.
 * @param[out] _out   receives what was found, as dj_internal_json_number_scan
 *                    describes.
 */
void
d_internal_json_scan_number(
    const char*                          _text,
    uint32_t                             _size,
    struct dj_internal_json_number_scan* _out
);

/**
 * @brief The value of the four hexadecimal digits after a `\u`.
 *
 * @param[in] _text  the escape, from its backslash.
 * @param[in] _size  the bytes from `_text` to the text's end.
 * @return the value; -1 where a digit is not one, -2 where the text ends first.
 */
long
d_internal_json_u4(
    const char* _text,
    uint32_t    _size
);

/**
 * @brief The bytes UTF-8 takes for a code point.
 *
 * @param[in] _code_point  the code point.
 * @return 1 to 4.
 */
uint32_t
d_internal_json_utf8_size(
    uint32_t _code_point
);

/**
 * @brief Decodes one character of a checked string: an escape or a UTF-8
 *        sequence.
 *
 * @note A high surrogate escape is paired with a low one right after it, and an
 *       unpaired one becomes U+FFFD.
 *
 * @param[in]  _text            the character's first byte.
 * @param[in]  _size            the bytes from `_text` to the string's end.
 * @param[out] _out_code_point  receives the code point.
 * @return the bytes the character takes, or 0.
 */
uint32_t
d_internal_json_decode_one(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _out_code_point
);

/**
 * @brief Writes a code point's UTF-8 at a place, each byte only where it fits.
 *
 * @param[in]  _code_point  the code point.
 * @param[out] _out         the bytes; may be NULL to count only.
 * @param[in]  _at          where the first byte goes.
 * @param[in]  _capacity    how many bytes `_out` holds.
 * @return the bytes the code point takes, written or not, so that a caller
 *         learns the room it needs.
 */
uint32_t
d_internal_json_put_utf8(
    uint32_t _code_point,
    char*    _out,
    uint32_t _at,
    uint32_t _capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_JSON_INTERNAL_H
