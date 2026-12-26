/*******************************************************************************
* djinterp [text]                                                 command_line.h
*
* Command lines: splitting a line into words, and quoting a word so that the
* same rules give it back, by three sets of rules.
*   D_COMMAND_LINE_POSIX is a POSIX shell's, without its expansions:
* whitespace separates; single quotes keep every byte up to the next; double
* quotes keep every byte but a backslash before `$`, a backquote, `"`, a
* backslash or a line break; a backslash outside quotes keeps the byte after
* it. D_COMMAND_LINE_WINDOWS is the Microsoft C runtime's, as it builds argv
* and CommandLineToArgvW does: a space or a tab separates; double quotes
* group; 2n backslashes before a quote are n and the quote opens or closes,
* 2n + 1 are n and a literal quote; two quotes within quotes are one.
* D_COMMAND_LINE_GNU is libiberty's buildargv, as GCC reads a response file:
* whitespace separates; single and double quotes keep all up to their match;
* a backslash keeps the next byte inside quotes as outside.
*   Words go to a caller's struct dj_command_line_words a piece at a time, so
* that a split needs no storage of its own and the caller keeps the words
* however it likes; quoted text goes through a struct dj_pack_sink.
*   The argument parser's split and quote, dawk's ninja back end, and any
* program that writes a command for a shell or reads a response file, from one
* copy of the rules.
*
* HOW TO USE
* ----------
*   Split, with a context that keeps the words:
*         const struct dj_command_line_words words = { take, end, &list };
*         const int status = d_command_line_split(line, length,
*                                                 D_COMMAND_LINE_POSIX, 0u,
*                                                 words);
* and quote a word for a shell:
*         d_command_line_quote(sink, word, length, D_COMMAND_LINE_POSIX, 0u);
*
* OPTIONS
* -------
*   For a split: D_COMMAND_LINE_PROGRAM_NAME, the C runtime's reading of a
* program's name first; D_COMMAND_LINE_LINE_BREAKS, line breaks separating the
* C runtime's arguments too. For a quote: D_COMMAND_LINE_ALWAYS_QUOTE, quotes
* even where the rules would leave the word as it is.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/command_line.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS AND TYPES
    -------------------
    1.  dj_command_line_style
    2.  Flags
    3.  dj_command_line_status
    4.  dj_command_line_words
2.  SPLITTING
    ---------
3.  QUOTING
    -------
*/

#ifndef DJINTERP_C_TEXT_COMMAND_LINE_H
#define DJINTERP_C_TEXT_COMMAND_LINE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"           // framework root
#include "../util/sink_common.h"  // dj_pack_sink


//==============================================================================
// 1.  CONSTANTS AND TYPES
//==============================================================================

// 1.1
// dj_command_line_style
//   enum: a set of rules.
enum dj_command_line_style
{
    // a POSIX shell's, without expansions
    D_COMMAND_LINE_POSIX   = 0,
    // the Microsoft C runtime's
    D_COMMAND_LINE_WINDOWS = 1,
    // libiberty's buildargv, GCC's response files
    D_COMMAND_LINE_GNU     = 2
};

// 1.2    Flags
//------------------------------------------------------------------------------
// D_COMMAND_LINE_PROGRAM_NAME
//   flag: a split by the C runtime's rules reads the first word as a
// program's name, as the runtime does: up to a space or a tab outside quotes,
// quotes dropped, a backslash an ordinary byte.
#define D_COMMAND_LINE_PROGRAM_NAME  0x1u

// D_COMMAND_LINE_LINE_BREAKS
//   flag: a split by the C runtime's rules takes a line feed or a carriage
// return outside quotes as a separator too, as a response file holds them.
#define D_COMMAND_LINE_LINE_BREAKS   0x2u

// D_COMMAND_LINE_ALWAYS_QUOTE
//   flag: a quote writes the word in quotes even where the rules would give
// it back as it is.
#define D_COMMAND_LINE_ALWAYS_QUOTE  0x4u

// 1.3
// dj_command_line_status
//   enum: what a split or a quote did.
enum dj_command_line_status
{
    // done
    D_COMMAND_LINE_OK              = 0,
    // a POSIX single quote that is not closed
    D_COMMAND_LINE_UNCLOSED_SINGLE = 1,
    // a POSIX double quote that is not closed
    D_COMMAND_LINE_UNCLOSED_DOUBLE = 2,
    // the words' context or the sink refused bytes
    D_COMMAND_LINE_REFUSED         = 3,
    // a NULL text with a length, or a style that is none of the three
    D_COMMAND_LINE_BAD_ARGUMENT    = 4
};

// 1.4
// dj_command_line_words
//   struct: where a split's words go: `take` receives the bytes of the word
// under way, in order and in pieces, and `end` says it is whole, which it may
// be with no bytes, as two quotes with nothing between them make it. Each
// returns nonzero when it kept what it was given, and 0 to stop the split.
struct dj_command_line_words
{
    int   (*take)(void* _context, const char* _bytes, size_t _length);
    int   (*end)(void* _context);
    void* context;
};

//   C linkage for the functions, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN


//==============================================================================
// 2.  SPLITTING
//==============================================================================

/**
 * @brief Splits a line into words by a set of rules.
 *
 * @note Text of whitespace alone holds no words, by every set of rules, but
 *       for the empty name that D_COMMAND_LINE_PROGRAM_NAME reads from it, as
 *       the C runtime does. A NUL byte is an ordinary one.
 *
 * @param[in] _line    the line; may be NULL when `_length` is 0.
 * @param[in] _length  its length.
 * @param[in] _style   a dj_command_line_style.
 * @param[in] _flags   D_COMMAND_LINE_PROGRAM_NAME and
 *                     D_COMMAND_LINE_LINE_BREAKS, which the C runtime's rules
 *                     read; 0 for none.
 * @param[in] _words   where the words go; `take` and `end` not NULL.
 * @return D_COMMAND_LINE_OK; D_COMMAND_LINE_UNCLOSED_SINGLE or
 *         D_COMMAND_LINE_UNCLOSED_DOUBLE for a POSIX quote that is not
 *         closed; D_COMMAND_LINE_REFUSED when `take` or `end` refused; or
 *         D_COMMAND_LINE_BAD_ARGUMENT. The words before a failure have gone
 *         to `_words` already, and so may pieces of the word under way, whose
 *         `end` never comes: a caller drops what it holds of an unended word.
 */
int
d_command_line_split(
    const char*                  _line,
    size_t                       _length,
    int                          _style,
    unsigned                     _flags,
    struct dj_command_line_words _words
);


//==============================================================================
// 3.  QUOTING
//==============================================================================

/**
 * @brief Whether a word must be quoted to come back whole by a set of rules.
 *
 * @param[in] _word    the word; may be NULL when `_length` is 0.
 * @param[in] _length  its length.
 * @param[in] _style   a dj_command_line_style.
 * @return true for an empty word, and for one holding a byte its rules read
 *         specially: for POSIX's, any byte but an ASCII letter, a digit or
 *         one of `@%+=:,./-_`, which no shell reads specially, as Python's
 *         shlex.quote judges; for the C runtime's, a space, a tab, a line
 *         break or a double quote; for GNU's, whitespace, a quote or a
 *         backslash.
 */
bool
d_command_line_needs_quotes(
    const char* _word,
    size_t      _length,
    int         _style
);

/**
 * @brief Writes a word so that a split by the same rules gives it back as
 *        one word.
 *
 * @note POSIX's: in single quotes, each `'` written `'\''`. The C runtime's:
 *       in double quotes, a run of backslashes doubled before a `"`, which is
 *       escaped, and before the closing quote. GNU's: each special byte after
 *       a backslash, an empty word as `''`.
 *
 * @param[in] _sink    the sink.
 * @param[in] _word    the word; may be NULL when `_length` is 0.
 * @param[in] _length  its length.
 * @param[in] _style   a dj_command_line_style.
 * @param[in] _flags   D_COMMAND_LINE_ALWAYS_QUOTE, or 0 to write a word that
 *                     needs no quotes as it is.
 * @return D_COMMAND_LINE_OK; D_COMMAND_LINE_REFUSED when the sink refused; or
 *         D_COMMAND_LINE_BAD_ARGUMENT.
 */
int
d_command_line_quote(
    struct dj_pack_sink _sink,
    const char*         _word,
    size_t              _length,
    int                 _style,
    unsigned            _flags
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_COMMAND_LINE_H
