/*******************************************************************************
* djinterp [tools]                                              dmake_internal.h
*
* What the Makefile reader's units share, and no other unit sees.
*   The reader's state as each dialect's reader grows the records: a
* statement or a comment added, a refusal recorded in make's words. And the
* scanning every dialect's reader does: blanks skipped, a continuation among
* them; a word's end; the first of a set of bytes outside every reference
* and every backslash's escape.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/ext/make/dmake_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Reading
         1.  dj_make_reader
2.  OPERATIONS
    ----------
    1.  Records
    2.  Scanning
    3.  Dialects
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_MAKE_DMAKE_INTERNAL_H
#define DJINTERP_TOOLS_DAWK_EXT_MAKE_DMAKE_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/tools/dawk/ext/make/dmake.h"  // dj_make


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Reading
//------------------------------------------------------------------------------
// 1.1.1
// dj_make_reader
//   struct: the records being read, the room their arrays have, and where a
//   refusal is written.
struct dj_make_reader
{
    struct dj_make*         make;
    size_t                  statement_capacity;
    size_t                  comment_capacity;
    struct dj_make_problem* problem;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Records
//------------------------------------------------------------------------------
// d_make_reader_statement adds a statement of a kind over a logical line -
// its places the line's, every part empty at the line's start, its branch
// D_MAKE_NONE - and gives its index, or D_MAKE_NONE when memory runs out,
// the reader then failed.  An index stays good as statements are added; a
// pointer to one does not.
//   d_make_reader_comment adds a comment, `_within` the statement its line
// holds or D_MAKE_NONE; false when memory runs out, the reader then failed.
//   d_make_reader_fail records why reading stopped, at a physical line, and
// gives false.
/**
 * @brief Adds a statement of a kind over a logical line: its places the line's,
 *        every part empty at the line's start, its branch D_MAKE_NONE.
 *
 * @note An index stays good as statements are added; a pointer to one does not.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _kind    the kind.
 * @param[in]     _line    the logical line.
 * @return the statement's index; D_MAKE_NONE when memory runs out, the reader
 *         then failed.
 */
size_t
d_make_reader_statement(
    struct dj_make_reader*     _reader,
    enum dj_make_kind          _kind,
    const struct dj_make_line* _line
);

/**
 * @brief Adds a comment.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _start   the comment's start.
 * @param[in]     _end     its end.
 * @param[in]     _within  the statement its line holds, or D_MAKE_NONE.
 * @return true when added; false when memory runs out, the reader then failed.
 */
bool
d_make_reader_comment(
    struct dj_make_reader* _reader,
    size_t                 _start,
    size_t                 _end,
    size_t                 _within
);

/**
 * @brief Records why reading stopped, at a physical line.
 *
 * @param[in,out] _reader   the reader.
 * @param[in]     _line     the line, counted from 1.
 * @param[in]     _message  why.
 * @return false, always.
 */
bool
d_make_reader_fail(
    struct dj_make_reader* _reader,
    size_t                 _line,
    const char*            _message
);

// 2.2    Scanning
//------------------------------------------------------------------------------
// each scans from `_at` to `_end`, within one logical line.
//   d_make_skip_blanks  past the blanks - space, tab, vertical tab, form
//                       feed, CR, and a continuation's backslash and line
//                       ending, which make reads as a space
//   d_make_trim_end     back from `_end` over the same, not before `_at`
//   d_make_word_end     past the run of bytes that are not blanks
//   d_make_find         the first byte of `_stops` that no backslash
//                       escapes - an even run of them before it - outside
//                       every reference, or `_end`
//   d_make_find_with    the same, `_escape` the escape: NMake's `^`
/**
 * @brief The place past the blanks - space, tab, vertical tab, form feed, CR,
 *        and a continuation's backslash and line ending, which make reads as a
 *        space.
 *
 * @param[in] _text  the text.
 * @param[in] _at    where to start.
 * @param[in] _end   the line's end.
 * @return the place past them.
 */
size_t
d_make_skip_blanks(
    const char* _text,
    size_t      _at,
    size_t      _end
);

/**
 * @brief The place back from `_end` over the blanks, not before `_at`.
 *
 * @param[in] _text  the text.
 * @param[in] _at    the line's start.
 * @param[in] _end   where to start back from.
 * @return the place.
 */
size_t
d_make_trim_end(
    const char* _text,
    size_t      _at,
    size_t      _end
);

/**
 * @brief The place past the run of bytes that are not blanks.
 *
 * @param[in] _text  the text.
 * @param[in] _at    where to start.
 * @param[in] _end   the line's end.
 * @return the place.
 */
size_t
d_make_word_end(
    const char* _text,
    size_t      _at,
    size_t      _end
);

/**
 * @brief The first byte of a set that no backslash escapes, outside every
 *        reference.
 *
 * @param[in] _text   the text.
 * @param[in] _at     where to start.
 * @param[in] _end    the line's end.
 * @param[in] _stops  the bytes to find.
 * @return its place; `_end` when there is none.
 */
size_t
d_make_find(
    const char* _text,
    size_t      _at,
    size_t      _end,
    const char* _stops
);

/**
 * @brief The first byte of a set that no escape escapes - an even run of them
 *        before it - outside every reference.
 *
 * @param[in] _text    the text.
 * @param[in] _at      where to start.
 * @param[in] _end     the line's end.
 * @param[in] _stops   the bytes to find.
 * @param[in] _escape  the escape: `\\`, or NMake's `^`.
 * @return its place; `_end` when there is none.
 */
size_t
d_make_find_with(
    const char* _text,
    size_t      _at,
    size_t      _end,
    const char* _stops,
    char        _escape
);

// d_make_is_word reports whether `_start` to `_end` is a word.
/**
 * @brief Whether a stretch of text is a word.
 *
 * @param[in] _text   the text.
 * @param[in] _start  the stretch's start.
 * @param[in] _end    its end.
 * @param[in] _word   the word.
 * @return true when it is; false otherwise.
 */
bool
d_make_is_word(
    const char* _text,
    size_t      _start,
    size_t      _end,
    const char* _word
);

// 2.3    Dialects
//------------------------------------------------------------------------------
// each reads the lines of `_reader->make` into its statements and comments,
// as its make reads them; false, the reader failed, when reading stops.
/**
 * @brief Reads the lines of `_reader->make` into its statements and comments,
 *        as GNU's make reads them.
 *
 * @param[in,out] _reader  the reader.
 * @return true when read; false, the reader failed, when reading stops.
 */
bool
d_make_read_gnu(
    struct dj_make_reader* _reader
);

/**
 * @brief Reads the lines of `_reader->make` into its statements and comments,
 *        as POSIX's make reads them.
 *
 * @param[in,out] _reader  the reader.
 * @return true when read; false, the reader failed, when reading stops.
 */
bool
d_make_read_posix(
    struct dj_make_reader* _reader
);

/**
 * @brief Reads the lines of `_reader->make` into its statements and comments,
 *        as BSD's make reads them.
 *
 * @param[in,out] _reader  the reader.
 * @return true when read; false, the reader failed, when reading stops.
 */
bool
d_make_read_bsd(
    struct dj_make_reader* _reader
);

/**
 * @brief Reads the lines of `_reader->make` into its statements and comments,
 *        as NMake's make reads them.
 *
 * @param[in,out] _reader  the reader.
 * @return true when read; false, the reader failed, when reading stops.
 */
bool
d_make_read_nmake(
    struct dj_make_reader* _reader
);


#endif  // DJINTERP_TOOLS_DAWK_EXT_MAKE_DMAKE_INTERNAL_H
