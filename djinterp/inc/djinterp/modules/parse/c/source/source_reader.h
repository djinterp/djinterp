/*******************************************************************************
* djinterp [parse]                                               source_reader.h
*
* Translation phases 1 and 2, and the line index every consumer needs.
*   This module is below lexing and does not depend on it.  A verifier that
* measures banner geometry wants lines and columns and no tokens at all, and
* gets them here; the scanner wants a character stream with splices already
* invisible, and gets that here too.  Keeping the two apart is why the banner
* checker need not link a lexer.
*   A splice - a backslash immediately followed by a newline - is removed
* by the reader rather than by a pass over a copy of the file.  A copy would
* have to carry a position map to put a diagnostic back on a physical line,
* and the map would be consulted far more often than splices actually occur.
* Instead every character read tests one byte for a backslash, which is rare,
* and the physical position is always exact because it was never left.
*   The cost is that a token spanning a splice has a byte range wider than
* its spelling.  The reader reports this so the scanner can flag it; nothing
* here rewrites the source.
*
* HOW TO USE
* ----------
*   Initialize a dj_source over the bytes (d_source_init), and ask it for lines
* and columns. Read characters through a dj_reader (d_reader_init), with
* d_reader_peek and d_reader_next, which see past splices; d_reader_line and
* d_reader_column place what was read.
*
* OPTIONS
* -------
*   The D_READER_OPT_ flags: trigraphs translated, blanks allowed before a
* splice's newline, and UTF-8 validated with columns counted in code points.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/source/source_reader.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Constants
         1.  D_SOURCE_END
         2.  Reader options
    2.  Types
         1.  dj_source
         2.  dj_reader
2.  OPERATIONS
    ----------
    1.  Source lifetime
    2.  Line index
    3.  Reading
    4.  Position
*/

#ifndef DJINTERP_C_PARSE_SOURCE_READER_H
#define DJINTERP_C_PARSE_SOURCE_READER_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint8_t


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_SOURCE_END
//   constant: the value a read returns past the end.  Negative, so it cannot
// be confused with any byte; a NUL byte inside the range is a byte like any
// other and is read as zero, because a source with an embedded NUL is
// ill-formed source rather than a shorter file.
#define D_SOURCE_END (-1)

// 1.1.2
// Reader options
//   constant: the two rewritings the reader may perform, both of which are
// language-level facts passed down from a dialect rather than decided here.
// D_READER_OPT_NONE
//   constant: no reader option.
#define D_READER_OPT_NONE          0x0000u
// D_READER_OPT_TRIGRAPH
//   constant: translate `??=` and the rest.
#define D_READER_OPT_TRIGRAPH      0x0001u
// D_READER_OPT_SPLICE_SPACE
//   constant: allow blanks before the newline.
#define D_READER_OPT_SPLICE_SPACE  0x0002u
// D_READER_OPT_UTF8
//   constant: validate UTF-8, count columns in code points.
#define D_READER_OPT_UTF8          0x0004u

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_source
//   struct: a borrowed byte range and its name.  The bytes are not copied and
//   must outlive every reader over them.  `name` is carried only so that a
//   diagnostic can quote it and may be NULL.  `id` is the `source` a
//   dj_parse_span reports, zero for the primary input; a caller reading several
//   sources numbers them itself after d_source_init.
struct dj_source
{
    const char* text;
    size_t      length;
    const char* name;
    uint32_t    id;
};

// 1.2.2
// dj_reader
//   struct: a position in a source, with splices and trigraphs already
//   resolved.  Copying a reader by assignment is well defined and is how
//   lookahead is implemented: save, read ahead, restore.  There is no hidden
//   state and nothing to release.
//     `spliced` accumulates rather than reporting the last read, and is
//   cleared by its consumer - the scanner clears it once per token - so that
//   the question "did a splice lie anywhere in this token" is answerable
//   without inspecting every character of it.  `malformed` and
//   `malformed_offset` accumulate the same way under D_READER_OPT_UTF8: the
//   first ill-formed UTF-8 byte read since the consumer last cleared them.
//     Under D_READER_OPT_UTF8 the column counts code points, which is how the
//   style guide measures a line; without it, bytes.  `pending` is how many
//   continuation bytes of an already-validated sequence remain to be read.
struct dj_reader
{
    const struct dj_source* source;
    size_t                  offset;            // physical byte offset
    uint32_t                line;              // one-based physical line
    uint32_t                column;            // one-based column
    unsigned                options;           // D_READER_OPT_* bits
    bool                    spliced;           // a splice crossed since cleared
    bool                    malformed;         // bad UTF-8 read since cleared
    uint8_t                 pending;           // continuation bytes to come
    size_t                  malformed_offset;  // the first bad byte
    uint32_t                malformed_line;    // and where it stands
    uint32_t                malformed_column;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Source lifetime
//------------------------------------------------------------------------------
// A source borrows; there is nothing to free.  d_source_init binds the bytes
// as they are; d_source_skip_bom then moves past a UTF-8 byte-order mark if
// one is present, so offset zero is the first byte of content rather than
// the first byte of the file, and reports whether it did.
/**
 * @brief Binds a source to a borrowed byte range, as it is.
 *
 * @param[out] _out_source  the source; ignored if NULL.
 * @param[in]  _text        the bytes, which must outlive the source; NULL for
 *                          none.
 * @param[in]  _length      how many bytes `_text` holds; ignored when it is
 *                          NULL.
 * @param[in]  _name        the source's name for diagnostics, borrowed; may be
 *                          NULL.
 */
void
d_source_init(
    struct dj_source* _out_source,
    const char*       _text,
    size_t            _length,
    const char*       _name
);

/**
 * @brief Moves a source's start past a UTF-8 byte-order mark.
 *
 * @param[in,out] _source  the source; may be NULL.
 * @return true when there was a mark and it was passed, false otherwise.
 */
bool
d_source_skip_bom(
    struct dj_source* _source
);

// 2.2    Line index
//------------------------------------------------------------------------------
// the line index is what a verifier uses without lexing anything.  Lines are
// physical: a spliced line is two lines here, because a style rule about line
// width is a rule about the file as written.
/**
 * @brief Counts the physical lines in a source; a trailing line ending opens no
 *        further line.
 *
 * @param[in] _source  the source; may be NULL.
 * @return the count; 0 for NULL or an empty source.
 */
size_t
d_source_line_count(
    const struct dj_source* _source
);

/**
 * @brief Locates one physical line, its line ending excluded.
 *
 * @note Performs no lexing; a verifier needs no scanner linked to use it.
 *
 * @param[in]  _source      the source to read.
 * @param[in]  _line        the one-based line number.
 * @param[out] _out_text    receives a pointer into the source.
 * @param[out] _out_length  receives the line's length in bytes.
 * @return `true` if the line exists - a final line ending opens none, as
 *         d_source_line_count counts them - `false` otherwise, with both
 *         outputs untouched.
 */
bool
d_source_line_at(
    const struct dj_source* _source,
    uint32_t                _line,
    const char**            _out_text,
    size_t*                 _out_length
);

/**
 * @brief The one-based physical line holding an offset.
 *
 * @param[in] _source  the source; may be NULL.
 * @param[in] _offset  the offset, at most the source's length.
 * @return the line; 0 for NULL, a source without text or an offset past the
 *         end.
 */
uint32_t
d_source_line_of(
    const struct dj_source* _source,
    size_t                  _offset
);

// 2.3    Reading
//------------------------------------------------------------------------------
/**
 * @brief Decodes one UTF-8 sequence, rejecting every ill-formed one.
 *
 * @note Well-formed means Table 3-7 of the Unicode Standard: no overlong
 *       form, no surrogate, nothing above U+10FFFF, and every continuation
 *       byte present.  C++23 makes an ill-formed UTF-8 source ill-formed;
 *       this is the test it names, and it is phase 1's, so it lives here.
 *
 * @param[in]  _text            the first byte of the sequence.
 * @param[in]  _length          bytes available from `_text`.
 * @param[out] _out_code_point  receives the code point; untouched on failure.
 * @return the sequence's length, 1 to 4, or 0 if the bytes at `_text` do not
 *         begin a well-formed sequence.
 */
size_t
d_source_utf8_decode(
    const char* _text,
    size_t      _length,
    uint32_t*   _out_code_point
);

/**
 * @brief Positions a reader at the start of a source.
 *
 * @param[out] _out_reader  the reader; ignored if NULL.
 * @param[in]  _source      the source, which must outlive the reader.
 * @param[in]  _options     D_READER_OPT_* bits.
 */
void
d_reader_init(
    struct dj_reader*       _out_reader,
    const struct dj_source* _source,
    unsigned                _options
);

/**
 * @brief The logical character some positions ahead, without moving.
 *
 * @param[in] _reader  the reader.
 * @param[in] _ahead   how many logical characters ahead; a splice is no
 *                     position.
 * @return the character, or D_SOURCE_END past the end.
 */
int
d_reader_peek(
    const struct dj_reader* _reader,
    size_t                  _ahead
);

/**
 * @brief The logical character at the position, moving past it.
 *
 * @param[in,out] _reader  the reader.
 * @return the character, or D_SOURCE_END past the end.
 */
int
d_reader_next(
    struct dj_reader* _reader
);

/**
 * @brief Moves past a run of logical characters where they are the ones given.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _text    the characters, terminated; not empty.
 * @return true when they matched and were taken, false otherwise, with nothing
 *         taken.
 */
bool
d_reader_match(
    struct dj_reader* _reader,
    const char*       _text
);

/**
 * @brief Moves a reader to a physical offset, working out its line and column
 *        again.
 *
 * @param[in,out] _reader  the reader; ignored if NULL or without a source.
 * @param[in]     _offset  the offset; one past the end is held at the end.
 */
void
d_reader_seek(
    struct dj_reader* _reader,
    size_t            _offset
);

// the physical pair ignores phase 1 and 2 entirely.  A raw string literal's
// contents are physical text - a backslash-newline inside one is two
// characters, not a splice - so a scanner reading a raw body must both peek
// and advance through these, never mixing a physical peek with a logical
// advance, which would consume the splice the peek had just reported.
/**
 * @brief The physical byte some positions ahead, phases 1 and 2 ignored,
 *        without moving.
 *
 * @param[in] _reader  the reader.
 * @param[in] _ahead   how many bytes ahead.
 * @return the byte, or D_SOURCE_END past the end.
 */
int
d_reader_peek_physical(
    const struct dj_reader* _reader,
    size_t                  _ahead
);

/**
 * @brief The physical byte at the position, phases 1 and 2 ignored, moving past
 *        it.
 *
 * @param[in,out] _reader  the reader.
 * @return the byte, or D_SOURCE_END past the end.
 */
int
d_reader_next_physical(
    struct dj_reader* _reader
);

// 2.4    Position
//------------------------------------------------------------------------------
/**
 * @brief Whether the reader has read its source to the end.
 *
 * @param[in] _reader  the reader.
 * @return true at the end, false before it.
 */
bool
d_reader_at_end(
    const struct dj_reader* _reader
);

/**
 * @brief Whether the reader stands at the first column of a line.
 *
 * @param[in] _reader  the reader; may be NULL.
 * @return true at a line's first column, false otherwise.
 */
bool
d_reader_at_line_start(
    const struct dj_reader* _reader
);

/**
 * @brief The physical byte offset of a reader's position.
 *
 * @param[in] _reader  the reader; may be NULL.
 * @return the offset; 0 for NULL.
 */
size_t
d_reader_offset(
    const struct dj_reader* _reader
);

/**
 * @brief The one-based physical line of a reader's position.
 *
 * @param[in] _reader  the reader; may be NULL.
 * @return the line; 0 for NULL.
 */
uint32_t
d_reader_line(
    const struct dj_reader* _reader
);

/**
 * @brief The one-based column of a reader's position, where under
 *        D_READER_OPT_UTF8 a continuation byte shares its lead's column.
 *
 * @param[in] _reader  the reader; may be NULL.
 * @return the column; 0 for NULL.
 */
uint32_t
d_reader_column(
    const struct dj_reader* _reader
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_SOURCE_READER_H
