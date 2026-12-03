/*******************************************************************************
* djinterp [c][parse]                                            json_internal.h
*
* The JSON reader's internals, shared by json.c, json_value.c and
* json_tree.c: the machine's states, a position, a number's scan, and the
* helpers more than one of them calls. Not part of parse's interface.
*
*
* path:      /src/djinterp/c/modules/parse/json/json_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.01
*******************************************************************************/

#ifndef DJINTERP_C_PARSE_JSON_INTERNAL_H
#define DJINTERP_C_PARSE_JSON_INTERNAL_H 1

// djinterp
#include "../../../../../../inc/djinterp/c/modules/parse/json/json.h"  // the reader


D_EXTERN_C_BEGIN


// d_internal_json_state
//   enum: what may come next, as a reader's `state` holds it. TOP: the text's
// value; AFTER_TOP: only space, then the end; OBJECT_FIRST: a name or `}`;
// OBJECT_NAME: a name, after a comma; OBJECT_COLON: `:`; OBJECT_VALUE: a
// member's value; OBJECT_NEXT: `,` or `}`; ARRAY_FIRST: a value or `]`;
// ARRAY_VALUE: a value, after a comma; ARRAY_NEXT: `,` or `]`; DONE: the
// end was given; FAILED: an error was.
enum d_internal_json_state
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

// d_internal_json_mark
//   struct: a position, where a span will begin.
struct d_internal_json_mark
{
    uint32_t offset;
    uint32_t line;
    uint32_t column;
};

// d_internal_json_number_scan
//   struct: what d_internal_json_scan_number found: a number's `length` and
// flags where it keeps the grammar; where it breaks it, a `reason`, the
// offset `stop` of the byte that breaks it, and `at_end` where that is the
// text's end.
struct d_internal_json_number_scan
{
    uint32_t    length;
    uint32_t    stop;
    const char* reason;
    uint8_t     flags;
    uint8_t     at_end;
};

// the template a code's row gives, or NULL
const char* d_internal_json_pattern(
    uint16_t _code
);

// a report in the JSON domain, with a note after it unless the note's code
// is 0xFFFF, counted on the reader
void d_internal_json_report(
    struct dj_parse_json_reader*     _reader,
    int                              _severity,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count,
    uint16_t                         _note_code,
    struct dj_parse_span             _note_span
);

// a code point as four or more hexadecimal digits and a NUL, in 7 bytes
uint32_t d_internal_json_hex4(
    uint32_t _code_point,
    char*    _out
);

// RFC 8259's grammar of a number, at the start of a text
void d_internal_json_scan_number(
    const char*                         _text,
    uint32_t                            _size,
    struct d_internal_json_number_scan* _out
);

// the four digits after `\u`: -1 for a digit that is not one, -2 for an end
long d_internal_json_u4(
    const char* _text,
    uint32_t    _size
);

// the bytes UTF-8 takes for a code point
uint32_t d_internal_json_utf8_size(
    uint32_t _code_point
);

// one character of a checked string, an escape or a UTF-8 sequence: its code
// point, U+FFFD for an unpaired surrogate; the bytes it takes, or 0
uint32_t d_internal_json_decode_one(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _out_code_point
);

// writes a code point's UTF-8 at `_at` where each byte fits; its byte count
uint32_t d_internal_json_put_utf8(
    uint32_t _code_point,
    char*    _out,
    uint32_t _at,
    uint32_t _capacity
);


D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_JSON_INTERNAL_H
