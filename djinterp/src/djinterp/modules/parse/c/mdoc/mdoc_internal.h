/*******************************************************************************
* djinterp [parse.mdoc]                                          mdoc_internal.h
*
* What the mdoc reader's units share: the nodes it reads a page into, the
* state of a read, the words of a line, and the functions each unit gives the
* others. Not installed; nothing outside parse/c/mdoc/ includes it.
*   THE NODES. A page is read into nodes, each with its parent, its first and
* last child and its next sibling, in storage the reader takes as it goes.
* While a node is open it has a scope, which says what closes it: the end of
* its line, its closing macro, or another macro that ends it.
*   A LINE. roff's logical line: its physical lines joined where one ends in a
* backslash, its comment cut off, held as bytes with each byte's offset in
* the source beside it, so a word's span is exact wherever it came from.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/mdoc/mdoc_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  dj_internal_md_state
    2.  dj_internal_md_scope
    3.  D_INTERNAL_MD_ROW_EOLN
    4.  D_INTERNAL_MD_ROW_ARGS
    5.  D_INTERNAL_MD_ROW_LITERAL
    6.  D_INTERNAL_MD_ARGS_ANY
    7.  D_INTERNAL_MD_ARGS_SOME
    8.  D_INTERNAL_MD_STRING_DEPTH
2.  TYPES
    -----
    1.  dj_internal_md_chunk
    2.  dj_internal_md_node
    3.  dj_internal_md_string
    4.  dj_internal_md_word
    5.  dj_internal_md_parser
    6.  dj_internal_md_text
3.  OPERATIONS
    ----------
    1.  d_internal_md_take
    2.  d_internal_md_copy
    3.  d_internal_md_send
    4.  d_internal_md_report
    5.  d_internal_md_span
    6.  d_internal_md_utf8
    7.  d_internal_md_put_utf8
    8.  d_internal_md_row_flags
    9.  d_internal_md_row_args
    10.  d_internal_md_row_pair
    11.  d_internal_md_argument_find
    12.  d_internal_md_is_request
    13.  d_internal_md_prepare
    14.  d_internal_md_next_line
    15.  d_internal_md_split
    16.  d_internal_md_decode
    17.  d_internal_md_say
    18.  d_internal_md_say_opened
    19.  d_internal_md_request
    20.  d_internal_md_add
    21.  d_internal_md_close
    22.  d_internal_md_text
    23.  d_internal_md_parse
*/

#ifndef DJINTERP_C_PARSE_MDOC_INTERNAL_H
#define DJINTERP_C_PARSE_MDOC_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/mdoc/mdoc.h"  // the reader
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// dj_internal_md_state
//   enum: where a reader stands: not yet read, its events under way, done, or
// stopped by an error.
enum dj_internal_md_state
{
    D_INTERNAL_MD_FRESH   = 0,
    D_INTERNAL_MD_WALKING = 1,
    D_INTERNAL_MD_DONE    = 2,
    D_INTERNAL_MD_FAILED  = 3
};

// dj_internal_md_scope
//   enum: what closes an open node: nothing (it is closed, or the document);
// the end of its line; its closing macro; or another macro that ends it.
enum dj_internal_md_scope
{
    D_INTERNAL_MD_SCOPE_NONE     = 0,
    D_INTERNAL_MD_SCOPE_LINE     = 1,
    D_INTERNAL_MD_SCOPE_EXPLICIT = 2,
    D_INTERNAL_MD_SCOPE_IMPLICIT = 3
};

// D_INTERNAL_MD_ROW_EOLN
//   constant: a macro row's flag: the macro takes its whole line's words as
// text, neither calling macros nor treating delimiters apart.
#define D_INTERNAL_MD_ROW_EOLN     0x01u
// D_INTERNAL_MD_ROW_ARGS
//   constant: a macro row's flag: the macro takes flags (-width and the like).
#define D_INTERNAL_MD_ROW_ARGS     0x02u
// D_INTERNAL_MD_ROW_LITERAL
//   constant: a macro row's flag: the macro's words are taken as they stand,
// delimiters among them (.Es, .Pf's prefix, .Lk's inner words).
#define D_INTERNAL_MD_ROW_LITERAL  0x04u

// D_INTERNAL_MD_ARGS_ANY
//   constant: a macro row's count of words: any number.
#define D_INTERNAL_MD_ARGS_ANY   (-1)
// D_INTERNAL_MD_ARGS_SOME
//   constant: a macro row's count of words: any number, at least one, as
// MACRO SYNTAX's ">0"; taken as any, and an element given none is said.
#define D_INTERNAL_MD_ARGS_SOME  (-2)

// D_INTERNAL_MD_STRING_DEPTH
//   constant: how deep strings may name strings before the reader stops
// expanding them.
#define D_INTERNAL_MD_STRING_DEPTH  8u


//==============================================================================
// 2.  TYPES
//==============================================================================

// dj_internal_md_chunk
//   struct: a run of storage; the reader takes from the newest.
struct dj_internal_md_chunk
{
    struct dj_internal_md_chunk* next;      // the one before it
    uint32_t                     capacity;  // its bytes, with this header's
    uint32_t                     used;      // its bytes taken
    uint8_t                      heap;      // 1: from the heap
    uint8_t                      reserved[7];
};

// dj_internal_md_node
//   struct: one node, open while it may take children. `offset` and `end`
// are its span's bytes; `line` and `line_start` its first line and where
// that line begins, for the column. `list` is a list's type, an
// enum dj_parse_mdoc_argument, on its block and on its items.
struct dj_internal_md_node
{
    struct dj_internal_md_node* parent;
    struct dj_internal_md_node* first;
    struct dj_internal_md_node* last;
    struct dj_internal_md_node* next;
    const char*                 text;        // its text, or its macro's name
    uint32_t                    size;
    uint32_t                    offset;      // where its span begins
    uint32_t                    end;         // where it ends, exclusive
    uint32_t                    line;
    uint32_t                    line_start;
    uint32_t                    flags;       // D_PARSE_MDOC_FLAG_*
    uint16_t                    macro;       // enum dj_parse_mdoc_macro
    uint8_t                     type;        // enum dj_parse_mdoc_node
    uint8_t                     argument;    // enum dj_parse_mdoc_argument
    uint8_t                     scope;       // enum dj_internal_md_scope
    uint8_t                     open;        // 1 while it takes children
    uint8_t                     list;        // a list's type
    uint8_t                     literal;     // a literal display's body
    uint8_t                     pending;     // 1: its end came while a
                                             // block in it was open; it
                                             // closes when that block does
};

// dj_internal_md_string
//   struct: a string the page defines with .ds, its value as written.
struct dj_internal_md_string
{
    struct dj_internal_md_string* next;
    char*                         name;
    char*                         value;
    uint32_t                      name_size;
    uint32_t                      value_size;
};

// dj_internal_md_word
//   struct: one word of a line: its bytes in the line, `start` to `end`, and
// its span's, `from` to `to`, quotes and all. `tab` marks a cell's tab;
// `bare` a word a tab touches, which no macro may be called by.
struct dj_internal_md_word
{
    uint32_t start;
    uint32_t end;
    uint32_t from;
    uint32_t to;
    uint8_t  quoted;
    uint8_t  tab;
    uint8_t  bare;
    uint8_t  reserved;
};

// dj_internal_md_parser
//   struct: one read: the reader, the page, the open node content goes into,
// the line being read and the modes earlier lines set.
struct dj_internal_md_parser
{
    struct dj_parse_mdoc_reader* reader;
    const char*                  text;         // the page
    uint32_t                     length;
    struct dj_internal_md_node*  document;
    struct dj_internal_md_node*  current;      // where content goes
    uint32_t                     depth;        // nodes open, the document's
    char*                        line;         // the logical line's bytes
    uint32_t*                    map;          // each byte's offset
    struct dj_internal_md_word*  words;        // its words
    uint32_t                     capacity;     // the line's room
    uint32_t                     size;         // the line's bytes
    uint32_t                     word_count;
    uint32_t                     number;       // its first line's number
    uint32_t                     start;        // its first line's offset
    uint32_t                     at;           // the next line's offset
    uint32_t                     at_number;    // and its number
    uint32_t                     comment;      // where its comment begins
    uint32_t                     comment_end;  // and ends, or 0
    uint8_t                      synopsis;     // in the SYNOPSIS section
    uint8_t                      nofill;       // after .nf, before .fi
    uint8_t                      smoff;        // after .Sm off
    uint8_t                      nospace;      // the next node has no space
    uint8_t                      eos_block;    // a \& ends the last word
    uint8_t                      failed;       // a limit stopped the read
    uint8_t                      first;        // the line's first node is
                                               // yet to come
    uint8_t                      text_line;    // the line is a text line
};

// dj_internal_md_text
//   struct: a run of text decoded from a line: its bytes, its flags, and
// whether a \c in it joins what follows.
struct dj_internal_md_text
{
    char*    data;
    uint32_t size;
    uint32_t flags;   // D_PARSE_MDOC_FLAG_* it earned
    uint8_t  joined;  // 1: a \c joins what follows to it
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    Storage and reports (mdoc.c)
//------------------------------------------------------------------------------
/**
 * @brief Takes zeroed storage from the reader's chunks.
 *
 * @param[in,out] _reader  the reader; one whose storage is full reports it
 *                         once and is failed.
 * @param[in]     _size    the bytes wanted.
 * @param[in]     _what    what they are for, for the report.
 * @return the storage, aligned for any member; NULL where none is left.
 */
void*
d_internal_md_take(
    struct dj_parse_mdoc_reader* _reader,
    uint32_t                     _size,
    const char*                  _what
);

/**
 * @brief Copies bytes into storage, with a NUL after them.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _data    the bytes.
 * @param[in]     _size    their count.
 * @return the copy; NULL where storage is full.
 */
char*
d_internal_md_copy(
    struct dj_parse_mdoc_reader* _reader,
    const char*                  _data,
    uint32_t                     _size
);

/**
 * @brief Counts a diagnostic, by its first report's severity, and reports it,
 *        with the notes that follow it, where there is a sink.
 *
 * @param[in,out] _reader   the reader.
 * @param[in,out] _reports  the diagnostic, then its notes, each flagged a
 *                          continuation; each given its domain and template.
 * @param[in]     _count    how many; 1 for a diagnostic with no notes.
 */
void
d_internal_md_send(
    struct dj_parse_mdoc_reader* _reader,
    struct dj_parse_diag_report* _reports,
    uint32_t                     _count
);

/**
 * @brief Counts a diagnostic, and reports it where there is a sink.
 *
 * @param[in,out] _reader      the reader.
 * @param[in]     _severity    enum dj_parse_severity.
 * @param[in]     _code        enum dj_parse_mdoc_diag.
 * @param[in]     _span        where.
 * @param[in]     _facts       its facts; may be NULL with 0.
 * @param[in]     _fact_count  how many.
 */
void
d_internal_md_report(
    struct dj_parse_mdoc_reader*     _reader,
    int                              _severity,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count
);

/**
 * @brief A run's span, its column counted in code points from its line's
 *        start.
 *
 * @param[in,out] _reader  the reader, whose column cache it keeps.
 * @param[in]     _offset  the run's first byte.
 * @param[in]     _length  its bytes.
 * @param[in]     _start   where its line begins.
 * @param[in]     _line    its line's number.
 * @return the span.
 */
struct dj_parse_span
d_internal_md_span(
    struct dj_parse_mdoc_reader* _reader,
    uint32_t                     _offset,
    uint32_t                     _length,
    uint32_t                     _start,
    uint32_t                     _line
);

/**
 * @brief One character's code point and bytes, as Table 3-7 of the Unicode
 *        Standard reads UTF-8.
 *
 * @param[in]  _text  the bytes.
 * @param[in]  _size  how many there are.
 * @param[out] _code  the code point.
 * @return the character's bytes; 0 where they are not well formed.
 */
uint32_t
d_internal_md_utf8(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _code
);

/**
 * @brief A code point's UTF-8.
 *
 * @param[in]  _code  the code point; one that is no scalar value is U+FFFD.
 * @param[out] _out   room for four bytes, or NULL to count them.
 * @return its bytes.
 */
uint32_t
d_internal_md_put_utf8(
    uint32_t _code,
    char*    _out
);

// 3.2    The macro table (mdoc.c)
//------------------------------------------------------------------------------
/**
 * @brief A macro's row flags, D_INTERNAL_MD_ROW_*.
 *
 * @param[in] _macro  the macro.
 * @return its flags; 0 for one with no row.
 */
uint8_t
d_internal_md_row_flags(
    int _macro
);

/**
 * @brief How many words an in-line macro takes before its scope ends.
 *
 * @param[in] _macro  the macro.
 * @return the count, D_INTERNAL_MD_ARGS_ANY or D_INTERNAL_MD_ARGS_SOME.
 */
int
d_internal_md_row_args(
    int _macro
);

/**
 * @brief The macro that closes an explicit block, or that one closes.
 *
 * @param[in] _macro  an opening or a closing macro.
 * @return its partner; D_PARSE_MDOC_MACRO_NONE for any other.
 */
int
d_internal_md_row_pair(
    int _macro
);

/**
 * @brief Finds an argument a macro takes, by its name after the hyphen.
 *
 * @param[in] _macro  the macro.
 * @param[in] _name   the name.
 * @param[in] _size   its bytes.
 * @return the argument, enum dj_parse_mdoc_argument; NONE where the macro
 *         takes no such argument.
 */
int
d_internal_md_argument_find(
    int         _macro,
    const char* _name,
    uint32_t    _size
);

/**
 * @brief Whether a roff(7) request has the name.
 *
 * @param[in] _name  the name.
 * @param[in] _size  its bytes.
 * @return true where roff(7) has a request of that name.
 */
bool
d_internal_md_is_request(
    const char* _name,
    uint32_t    _size
);

// 3.3    Lines, words and escapes (mdoc_roff.c)
//------------------------------------------------------------------------------
/**
 * @brief Takes the room a read's longest logical line needs, its bytes, their
 *        offsets and its words.
 *
 * @param[in,out] _p  the parser, before its first line.
 * @return true, or false where storage is full.
 */
bool
d_internal_md_prepare(
    struct dj_internal_md_parser* _p
);

/**
 * @brief Reads the next logical line into the parser's line: physical lines
 *        joined at a trailing backslash or \#, the comment cut off.
 *
 * @param[in,out] _p  the parser.
 * @return true where a line was read; false at the page's end.
 */
bool
d_internal_md_next_line(
    struct dj_internal_md_parser* _p
);

/**
 * @brief Splits the line, from a byte on, into words, as roff reads a macro
 *        line's arguments.
 *
 * @param[in,out] _p     the parser, whose words it fills.
 * @param[in]     _from  the byte to begin at.
 * @param[in]     _tabs  true where a tab ends a cell, in a column list's item.
 */
void
d_internal_md_split(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from,
    bool                          _tabs
);

/**
 * @brief Decodes a run of the line into storage: its escapes resolved, a
 *        quoted word's "" read as one quote.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _start   the run's first byte in the line.
 * @param[in]     _end     one past its last.
 * @param[in]     _quoted  true for a quoted word's bytes.
 * @param[out]    _out     the text and the flags it earned.
 * @return true, or false where storage is full.
 */
bool
d_internal_md_decode(
    struct dj_internal_md_parser* _p,
    uint32_t                      _start,
    uint32_t                      _end,
    bool                          _quoted,
    struct dj_internal_md_text*   _out
);

/**
 * @brief Reports what a run of the page holds, from one byte to another,
 *        with up to two facts, as a warning.
 *
 * @param[in,out] _p      the parser.
 * @param[in]     _code   enum dj_parse_mdoc_diag.
 * @param[in]     _from   the run's first byte in the page.
 * @param[in]     _to     one past its last.
 * @param[in]     _names  the facts' names, NULL where there is no fact.
 * @param[in]     _texts  their texts.
 * @param[in]     _sizes  their bytes.
 */
void
d_internal_md_say(
    struct dj_internal_md_parser* _p,
    uint16_t                      _code,
    uint32_t                      _from,
    uint32_t                      _to,
    const char* const             _names[2],
    const char* const             _texts[2],
    const uint32_t                _sizes[2]
);

/**
 * @brief Reports a block never closed, or broken, as d_internal_md_say does,
 *        with a note at the macro that opened it.
 *
 * @param[in,out] _p           the parser.
 * @param[in]     _code        UNCLOSED or BROKEN.
 * @param[in]     _from        the report's first byte in the page.
 * @param[in]     _to          one past its last.
 * @param[in]     _names       the facts' names; NULL past the last.
 * @param[in]     _texts       their texts.
 * @param[in]     _block       the block, whose name and place the note
 *                             gives.
 * @param[in]     _incomplete  whether the page's end closes it, so more
 *                             text may.
 */
void
d_internal_md_say_opened(
    struct dj_internal_md_parser*     _p,
    uint16_t                          _code,
    uint32_t                          _from,
    uint32_t                          _to,
    const char* const                 _names[2],
    const char* const                 _texts[2],
    const struct dj_internal_md_node* _block,
    bool                              _incomplete
);

/**
 * @brief Reads a roff request's line: gives it as an element, and does what
 *        the reader does for it (strings, bodies passed over, modes).
 *
 * @param[in,out] _p      the parser, its line a request's.
 * @param[in]     _name   the request's name's first byte in the line.
 * @param[in]     _after  one past its name.
 */
void
d_internal_md_request(
    struct dj_internal_md_parser* _p,
    uint32_t                      _name,
    uint32_t                      _after
);

// 3.4    Nodes (mdoc_macro.c)
//------------------------------------------------------------------------------
/**
 * @brief A new node under the current one, open or closed.
 *
 * @param[in,out] _p      the parser.
 * @param[in]     _type   enum dj_parse_mdoc_node.
 * @param[in]     _macro  enum dj_parse_mdoc_macro.
 * @param[in]     _from   its span's first byte in the line.
 * @param[in]     _scope  enum dj_internal_md_scope; NONE adds it closed.
 * @return the node; NULL where storage is full or the page nests too deep.
 */
struct dj_internal_md_node*
d_internal_md_add(
    struct dj_internal_md_parser* _p,
    uint8_t                       _type,
    uint16_t                      _macro,
    uint32_t                      _from,
    uint8_t                       _scope
);

/**
 * @brief Closes the current node, its span ending at a byte of the line, and
 *        makes its parent current.
 *
 * @param[in,out] _p    the parser.
 * @param[in]     _end  one past the span's last byte in the line, or the
 *                      line's size to end at the line's end.
 */
void
d_internal_md_close(
    struct dj_internal_md_parser* _p,
    uint32_t                      _end
);

/**
 * @brief Adds a run of the line, decoded, as a TEXT under the current node.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _word    the word, or NULL for a run given by `_from`.
 * @param[in]     _from    a run's first byte, where `_word` is NULL.
 * @param[in]     _to      one past its last.
 * @param[in]     _flags   flags it has besides those decoding earns.
 * @return the node; NULL where storage is full.
 */
struct dj_internal_md_node*
d_internal_md_text(
    struct dj_internal_md_parser*      _p,
    const struct dj_internal_md_word*  _word,
    uint32_t                           _from,
    uint32_t                           _to,
    uint32_t                           _flags
);

/**
 * @brief Reads a page into nodes: every line, then every block left open.
 *
 * @param[in,out] _p  the parser, its document made.
 * @return true, or false where a limit stopped it.
 */
bool
d_internal_md_parse(
    struct dj_internal_md_parser* _p
);


#endif  // DJINTERP_C_PARSE_MDOC_INTERNAL_H
