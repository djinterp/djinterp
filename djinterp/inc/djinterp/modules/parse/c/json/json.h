/*******************************************************************************
* djinterp [c][parse.json]                                                json.h
*
* A reader of JSON, as RFC 8259 defines it: a text read as the events it is
* made of, one at a time, each with its span.
*   THE EVENTS. A text is read with d_parse_json_next, which gives the next
* event: an object or an array beginning or ending, a member's name, a
* string, a number, true, false or null; then the end of the text, or an
* error. The caller drives, so a consumer that wants a tree builds one
* (json_tree.h is such a consumer), one that wants a stream takes the events
* as they come, and one that wants a single value stops when it has it.
*   NOTHING IS ALLOCATED. The reader is a struct on the caller's storage over
* a source it borrows (source/source_reader.h). A string's text is the
* source's own bytes where it has no escape; where it has one, it is decoded
* into a scratch buffer the caller may give, and otherwise left for the caller
* to decode (d_parse_json_event_decode), its decoded size already known.
*   EVERYTHING HAS A SPAN. Each event carries its bytes' offset and length and
* the line and column it begins at, lines from 1, columns from 1 counted in
* code points. A byte-order mark at the start is passed over, as RFC 8259
* allows, and counts no column. A string's or a name's span holds its quotes;
* a container's
* begin and end events span its brackets, so its whole extent runs from the
* one to the other.
*   ERRORS ARE parse's DIAGNOSTICS, in the domain D_PARSE_DIAG_DOMAIN_JSON,
* worded from the table below, each with its span. A text that is not JSON
* stops at its first error: the reader reports it, gives D_PARSE_JSON_EVENT_
* ERROR, and gives it again at every call after. Two conditions the grammar
* allows but whose meaning RFC 8259 leaves unpredictable are warnings, which
* I-JSON (RFC 7493) makes errors: an escape that is half of a surrogate pair,
* here (its text decoded with U+FFFD in its place), and a name given twice in
* one object, which a reader of single events cannot see and json_tree.h
* reports. A text that only ends too soon - with no value, or inside one - is
* empty or truncated, and only that error is flagged
* D_PARSE_DIAG_FLAG_INCOMPLETE, so a caller reading a stream or a REPL's
* lines can read on and try again.
*   NUMBERS ARE KEPT AS WRITTEN. A number's event gives its spelling, checked
* against the grammar, and its flags say whether it has a sign, a fraction or
* an exponent. d_parse_json_integer gives its exact value where that value is
* an integer of 64 bits or fewer, however it is spelled. A binary floating
* value is a rounding the reader does not choose for its caller: math's
* decimal.h gives the double nearest any spelling the reader accepts.
*
* HOW TO USE
* ----------
*   Initialize a source over the text (d_source_init), then a reader over the
* source, with a sink for its diagnostics or NULL (d_parse_json_reader_init).
* Call d_parse_json_next until it gives D_PARSE_JSON_EVENT_END or _ERROR. For
* a tree, give the reader to d_parse_json_tree_read (json_tree.h).
*
* OPTIONS
* -------
*   D_PARSE_JSON_OPT_IJSON makes an unpaired surrogate an error, and a name
* given twice in one object one too, where json_tree.h reports it. A scratch
* buffer for decoded strings (d_parse_json_reader_scratch), and a lower limit
* on nesting (d_parse_json_reader_depth).
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_JSON_DEPTH_MAX, the deepest a text may nest, which sizes the
* reader; d_parse_json_reader_depth lowers it for one reader. 512 by default.
*
*
* path:      /inc/djinterp/modules/parse/c/json/json.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Diagnostic codes
         1.  dj_parse_json_diag
         2.  D_PARSE_JSON_CODES
    2.  Events
         1.  dj_parse_json_event_kind
         2.  Event flags
    3.  Options and limits
         1.  Reader options
         2.  D_PARSE_JSON_NEST_BYTES
    4.  Integers
         1.  dj_parse_json_integer_status
2.  TYPES
    -----
    1.  dj_parse_json_event
    2.  dj_parse_json_reader
    3.  dj_parse_json_integer
3.  OPERATIONS
    ----------
    1.  The reader
    2.  Strings
    3.  Integers
*/

#ifndef DJINTERP_C_PARSE_JSON_H
#define DJINTERP_C_PARSE_JSON_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"                                  // framework root
#include "../../config/c/cfg_parse.h"                                // D_CFG_PARSE_JSON_DEPTH_MAX
#include "../diagnostic.h"                                           // dj_parse_span, the sink
#include "../source/source_reader.h"                                 // dj_source
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                      // uint32_t, int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================


// 1.1    Diagnostic codes
//------------------------------------------------------------------------------
// 1.1.1
// dj_parse_json_diag
//   enum: the conditions D_PARSE_DIAG_DOMAIN_JSON reports. Append-only, as
// every domain's codes are; a code means something only beside its domain.
enum dj_parse_json_diag
{
    D_PARSE_JSON_DIAG_EMPTY             = 0,   // no value in the text
    D_PARSE_JSON_DIAG_TRUNCATED         = 1,   // the text ends inside one
    D_PARSE_JSON_DIAG_UNEXPECTED        = 2,   // a character out of place
    D_PARSE_JSON_DIAG_TRAILING          = 3,   // more after the value
    D_PARSE_JSON_DIAG_LITERAL           = 4,   // a word not true, false, null
    D_PARSE_JSON_DIAG_NUMBER            = 5,   // a number JSON does not spell
    D_PARSE_JSON_DIAG_ESCAPE            = 6,   // a backslash JSON lacks
    D_PARSE_JSON_DIAG_CONTROL           = 7,   // a control character unescaped
    D_PARSE_JSON_DIAG_UTF8              = 8,   // bytes that are not UTF-8
    D_PARSE_JSON_DIAG_SURROGATE         = 9,   // half a pair, kept as U+FFFD
    D_PARSE_JSON_DIAG_SURROGATE_REFUSED = 10,  // the same, under I-JSON
    D_PARSE_JSON_DIAG_TOO_DEEP          = 11,  // past the nesting limit
    D_PARSE_JSON_DIAG_DUPLICATE         = 12,  // a name twice in an object
    D_PARSE_JSON_DIAG_DUPLICATE_REFUSED = 13,  // the same, under I-JSON
    D_PARSE_JSON_DIAG_FIRST_NAMED       = 14,  // note: where it was first
    D_PARSE_JSON_DIAG_TOO_LARGE         = 15,  // a text past 4 GiB
    D_PARSE_JSON_DIAG_STORAGE           = 16   // a tree's storage is full
};

// 1.1.2
// D_PARSE_JSON_CODES
//   macro: parse.json's code table, one row per code above, in the log's form
// (log.h section 2.4), as expr/parse.h's D_PARSE_EXPR_CODES is for
// parse.expr. A row is X(m, number, name, class, grade, template, facts):
// the module's token, as the table is given it; the code's value; its name
// under parse.json; its class in the shared vocabulary and its grade, as
// tokens; the template its message is written from; and the facts that
// template may name. Every record carries its span besides.
//   The facts: `found`, what stands where it cannot, in words ('}', a comma,
// the end of the text); `expected`, what may stand there; `why`, a word on a
// common slip (a comment, a quote JSON does not use); `inside`, what the
// text ends inside; `word`, a literal's letters as written; `reason`, how a
// number breaks the grammar; `escape`, an escape as written; `code`, a
// character's code point in hexadecimal; `limit`, the nesting limit; `name`,
// a member's name, decoded. A surrogate's and a name's rows come in two
// grades: a warning by default, an error under D_PARSE_JSON_OPT_IJSON. The
// table needs no header: it is text until expanded. json.c holds each
// row's name and number to the enum at compile time.
#define D_PARSE_JSON_CODES(X, m)                                              \
    X(m, 0, empty,             SYNTAX_MISSING,     REJECTED,                  \
      "the text holds no value",                                              \
      ())                                                                     \
    X(m, 1, truncated,         FORMAT_TRUNCATED,   REJECTED,                  \
      "the text ends inside {?inside}{inside}{:}a value{/}",                  \
      (inside))                                                               \
    X(m, 2, unexpected,        SYNTAX_UNEXPECTED,  REJECTED,                  \
      "{found} stands where {expected} must{?why}: {why}{/}",                 \
      (found, expected, why))                                                 \
    X(m, 3, trailing,          SYNTAX_UNEXPECTED,  REJECTED,                  \
      "{found} follows the value, and a JSON text is one value",              \
      (found))                                                                \
    X(m, 4, literal,           SYNTAX_UNEXPECTED,  REJECTED,                  \
      "'{word}' is no JSON value: the words are true, false and null",        \
      (word))                                                                 \
    X(m, 5, number,            FORMAT_MALFORMED,   REJECTED,                  \
      "a number {reason}",                                                    \
      (reason))                                                               \
    X(m, 6, escape,            FORMAT_MALFORMED,   REJECTED,                  \
      "{escape} is no escape JSON has",                                       \
      (escape))                                                               \
    X(m, 7, control,           FORMAT_MALFORMED,   REJECTED,                  \
      "a string holds the control character U+{code} unescaped",              \
      (code))                                                                 \
    X(m, 8, utf8,              FORMAT_MALFORMED,   REJECTED,                  \
      "the bytes here are not UTF-8",                                         \
      ())                                                                     \
    X(m, 9, surrogate,         VALUE_RANGE,        CAVEAT,                    \
      "{escape} is half of a surrogate pair, the other half missing; "        \
      "U+FFFD stands in its place",                                           \
      (escape))                                                               \
    X(m, 10, surrogate_refused, VALUE_RANGE,       REJECTED,                  \
      "{escape} is half of a surrogate pair, the other half missing, "        \
      "which I-JSON refuses",                                                 \
      (escape))                                                               \
    X(m, 11, too_deep,         QUANTITY_DEPTH,     REJECTED,                  \
      "the text nests deeper than {limit}",                                   \
      (limit))                                                                \
    X(m, 12, duplicate,        CONSTRAINT_VIOLATED, CAVEAT,                   \
      "'{name}' names a second member of one object; both are kept",          \
      (name))                                                                 \
    X(m, 13, duplicate_refused, CONSTRAINT_VIOLATED, REJECTED,                \
      "'{name}' names a second member of one object, which I-JSON refuses",   \
      (name))                                                                 \
    X(m, 14, first_named,      CONSTRAINT_VIOLATED, NOTE,                     \
      "'{name}' named its first member here",                                 \
      (name))                                                                 \
    X(m, 15, too_large,        QUANTITY_SIZE,      REJECTED,                  \
      "the text is larger than the 4 GiB a span can reach",                   \
      ())                                                                     \
    X(m, 16, storage,          RESOURCE_BUDGET,    FAILED,                    \
      "the tree's storage for {what} is full",                                \
      (what))


// 1.2    Events
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_json_event_kind
//   enum: what an event is. A member is a NAME event and then its value's
// events; END comes once, after the text's one value and its trailing
// space; ERROR comes once an error is reported, and at every call after.
enum dj_parse_json_event_kind
{
    D_PARSE_JSON_EVENT_NONE         = 0,   // nothing read yet
    D_PARSE_JSON_EVENT_OBJECT_BEGIN = 1,   // `{`
    D_PARSE_JSON_EVENT_OBJECT_END   = 2,   // `}`
    D_PARSE_JSON_EVENT_ARRAY_BEGIN  = 3,   // `[`
    D_PARSE_JSON_EVENT_ARRAY_END    = 4,   // `]`
    D_PARSE_JSON_EVENT_NAME         = 5,   // a member's name
    D_PARSE_JSON_EVENT_STRING       = 6,   // a string value
    D_PARSE_JSON_EVENT_NUMBER       = 7,   // a number
    D_PARSE_JSON_EVENT_TRUE         = 8,   // `true`
    D_PARSE_JSON_EVENT_FALSE        = 9,   // `false`
    D_PARSE_JSON_EVENT_NULL         = 10,  // `null`
    D_PARSE_JSON_EVENT_END          = 11,  // the text is read, and is JSON
    D_PARSE_JSON_EVENT_ERROR        = 12   // the text is not JSON
};

// 1.2.2
// Event flags
//   constant: what an event's text is. ESCAPED: a string or a name with at
// least one escape, so its text is decoded rather than the source's bytes;
// REPLACED: an escaped string in which U+FFFD stands for an unpaired
// surrogate; NEGATIVE, FRACTION, EXPONENT: a number with a minus sign, with a
// fraction, with an exponent. A number with none of the last two is written
// as an integer. DUPLICATE is json_tree.h's, for a member whose name an
// earlier member of its object has.
// D_PARSE_JSON_FLAG_ESCAPED
//   constant: a string or a name with an escape, its text decoded.
#define D_PARSE_JSON_FLAG_ESCAPED    0x01u
// D_PARSE_JSON_FLAG_REPLACED
//   constant: an escaped string in which U+FFFD stands for an unpaired
// surrogate.
#define D_PARSE_JSON_FLAG_REPLACED   0x02u
// D_PARSE_JSON_FLAG_NEGATIVE
//   constant: a number with a minus sign.
#define D_PARSE_JSON_FLAG_NEGATIVE   0x04u
// D_PARSE_JSON_FLAG_FRACTION
//   constant: a number with a fraction.
#define D_PARSE_JSON_FLAG_FRACTION   0x08u
// D_PARSE_JSON_FLAG_EXPONENT
//   constant: a number with an exponent.
#define D_PARSE_JSON_FLAG_EXPONENT   0x10u
// D_PARSE_JSON_FLAG_DUPLICATE
//   constant: a member whose name an earlier member of its object has
// (json_tree.h).
#define D_PARSE_JSON_FLAG_DUPLICATE  0x20u


// 1.3    Options and limits
//------------------------------------------------------------------------------
// 1.3.1
// Reader options
//   constant: IJSON: the two conditions RFC 8259 leaves to the reader, an
// unpaired surrogate and a name given twice in one object, are errors, as
// I-JSON (RFC 7493) has them, rather than warnings.
// D_PARSE_JSON_OPT_NONE
//   constant: no reader option.
#define D_PARSE_JSON_OPT_NONE        0x0000u
// D_PARSE_JSON_OPT_IJSON
//   constant: an unpaired surrogate and a name given twice are errors, as
// I-JSON has them.
#define D_PARSE_JSON_OPT_IJSON       0x0001u

// 1.3.2
// D_PARSE_JSON_NEST_BYTES
//   constant: the bytes a reader keeps to know, at each depth open, whether
// it is in an object or an array: one bit a level, as deep as the knob.
#define D_PARSE_JSON_NEST_BYTES  ((D_CFG_PARSE_JSON_DEPTH_MAX + 7) / 8)


// 1.4    Integers
//------------------------------------------------------------------------------
// 1.4.1
// dj_parse_json_integer_status
//   enum: what d_parse_json_integer found. EXACT: the number is an integer
// whose magnitude fits 64 bits, given exactly; FRACTION: its value is not an
// integer; RANGE: an integer whose magnitude needs more than 64 bits;
// MALFORMED: the text is not a JSON number.
enum dj_parse_json_integer_status
{
    D_PARSE_JSON_INTEGER_EXACT     = 0,
    D_PARSE_JSON_INTEGER_FRACTION  = 1,
    D_PARSE_JSON_INTEGER_RANGE     = 2,
    D_PARSE_JSON_INTEGER_MALFORMED = 3
};


//==============================================================================
// 2.  TYPES
//==============================================================================


// 2.1    dj_parse_json_event
//------------------------------------------------------------------------------
// dj_parse_json_event
//   struct: one event. `depth` is how many containers are open around it,
// 0 at the top: a container's begin and end events stand at the depth of
// the container itself. `text` and `size`: a NAME's or a STRING's value,
// decoded, and a NUMBER's spelling; NULL and 0 for the rest. An escaped
// string's text is in the reader's scratch, valid until the next event, or
// NULL where the scratch is absent or too small; `size` is its decoded size
// even then, so a caller knows what d_parse_json_event_decode needs.
struct dj_parse_json_event
{
    uint8_t              kind;      // enum dj_parse_json_event_kind
    uint8_t              flags;     // D_PARSE_JSON_FLAG_*
    uint16_t             reserved;  // 0
    uint32_t             depth;
    struct dj_parse_span span;
    const char*          text;
    uint32_t             size;
};

// 2.2    dj_parse_json_reader
//------------------------------------------------------------------------------
// dj_parse_json_reader
//   struct: a reader: where it stands in its source, what may come next, and
// what is open. Initialize it with d_parse_json_reader_init; its members are
// the reader's own between calls. `nest` holds a bit for each depth open,
// set for an object; `errors` and `warnings` count what it reported, sink or
// no sink.
struct dj_parse_json_reader
{
    const struct dj_source*    source;
    struct dj_parse_diag_sink* sink;
    char*                      scratch;
    uint32_t                   scratch_capacity;
    uint32_t                   offset;
    uint32_t                   line;
    uint32_t                   column;
    uint32_t                   depth;
    uint32_t                   depth_max;
    uint32_t                   errors;
    uint32_t                   warnings;
    unsigned                   options;
    uint8_t                    state;
    uint8_t                    reserved[3];
    uint8_t                    nest[D_PARSE_JSON_NEST_BYTES];
};

// 2.3    dj_parse_json_integer
//------------------------------------------------------------------------------
// dj_parse_json_integer
//   struct: an integer as a magnitude, `high` and `low`, and a sign, so the
// struct is the same in C and every C++, whether or not a build can spell a
// 64-bit type, as diagnostic.h's facts are. Zero is never negative.
struct dj_parse_json_integer
{
    uint32_t low;
    uint32_t high;
    uint8_t  negative;
    uint8_t  reserved[3];
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================


// 3.1    The reader
//------------------------------------------------------------------------------
/**
 * @brief Readies a reader over a source.
 *
 * @param[out] _reader   the reader.
 * @param[in]  _source   the text, borrowed for as long as the reader reads.
 * @param[in]  _sink     where its diagnostics go; may be NULL.
 * @param[in]  _options  D_PARSE_JSON_OPT_* bits.
 */
void
d_parse_json_reader_init(
    struct dj_parse_json_reader* _reader,
    const struct dj_source*      _source,
    struct dj_parse_diag_sink*   _sink,
    unsigned                     _options
);

/**
 * @brief Gives a reader a buffer to decode escaped strings into.
 *
 * @param[in,out] _reader    the reader.
 * @param[in]     _scratch   the buffer; NULL takes it away.
 * @param[in]     _capacity  its size in bytes.
 */
void
d_parse_json_reader_scratch(
    struct dj_parse_json_reader* _reader,
    char*                        _scratch,
    uint32_t                     _capacity
);

/**
 * @brief Sets the deepest a text may nest for one reader.
 *
 * @note A limit above D_CFG_PARSE_JSON_DEPTH_MAX, or 0, is the knob's.
 *
 * @param[in,out] _reader  the reader, before its first event.
 * @param[in]     _limit   the most containers that may be open at once.
 */
void
d_parse_json_reader_depth(
    struct dj_parse_json_reader* _reader,
    uint32_t                     _limit
);

/**
 * @brief Reads the next event.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _event   the event; may be NULL to read past one.
 * @return the event's kind, enum dj_parse_json_event_kind.
 */
int
d_parse_json_next(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event
);

// 3.2    Strings
//------------------------------------------------------------------------------
/**
 * @brief Decodes a string's escapes into UTF-8.
 *
 * @note An unpaired surrogate is written as U+FFFD. The text is not checked
 *       again: give it only text the reader has read as a string.
 *
 * @param[in]  _text      the bytes between a string's quotes.
 * @param[in]  _size      their count.
 * @param[out] _out       where the decoded bytes go; may be NULL with 0.
 * @param[in]  _capacity  its size; no NUL is written.
 * @return the decoded size, which is written only where it fits.
 */
uint32_t
d_parse_json_string_decode(
    const char* _text,
    uint32_t    _size,
    char*       _out,
    uint32_t    _capacity
);

/**
 * @brief Decodes a NAME's or a STRING's text, wherever it stands.
 *
 * @param[in]  _reader    the reader that gave the event.
 * @param[in]  _event     the event.
 * @param[out] _out       where the text goes, at least the event's `size`.
 * @param[in]  _capacity  its size.
 * @return true when the text was written; false for another kind of event,
 *         or a buffer too small.
 */
bool
d_parse_json_event_decode(
    const struct dj_parse_json_reader* _reader,
    const struct dj_parse_json_event*  _event,
    char*                              _out,
    uint32_t                           _capacity
);

// 3.3    Integers
//------------------------------------------------------------------------------
/**
 * @brief The exact integer a JSON number is, however it is spelled.
 *
 * @note 1, 1.0, 10e-1 and 0.1e1 are each 1. -0 is 0.
 *
 * @param[in]  _text  a number's spelling, as its event gives it.
 * @param[in]  _size  its bytes.
 * @param[out] _out   the integer, written only for EXACT.
 * @return enum dj_parse_json_integer_status.
 */
int
d_parse_json_integer(
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_json_integer* _out
);

/**
 * @brief An integer as an int32_t, where it fits one.
 *
 * @param[in]  _integer  the integer.
 * @param[out] _out      the value, written only where it fits.
 * @return true when it fits.
 */
bool
d_parse_json_integer_i32(
    const struct dj_parse_json_integer* _integer,
    int32_t*                            _out
);


D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_JSON_H
