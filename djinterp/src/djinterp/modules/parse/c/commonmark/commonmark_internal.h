/*******************************************************************************
* djinterp [parse.commonmark]                              commonmark_internal.h
*
* What the CommonMark reader's units share: its storage, the blocks and the
* inlines it reads a document into, the reference definitions, and the
* helpers each unit calls in the others.
*   STORAGE. Chunks, newest first, each a header and the bytes after it, taken
* in turn; a chunk is the caller's buffer, or one from the heap. Nothing taken
* is given back before the reader is released, so every pointer the reader
* gives stays valid until then.
*   BLOCKS. A block keeps its children, its place among its siblings, and,
* while it is a leaf that takes lines, the pieces of source its lines are. A
* leaf's text is put together when it closes: each piece, U+FFFD for each byte
* that cannot be read, and a line feed for each line's end; its pieces' map
* takes an offset in that text back to the source, for a span.
*   INLINES. A paragraph's or a heading's inlines are read when the events
* reach it, into nodes kept as the specification's tree has them.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/commonmark/commonmark_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_INTERNAL_CM_TAB_STOP
    2.  D_INTERNAL_CM_CODE_INDENT
    3.  D_INTERNAL_CM_LABEL_MAX
    4.  D_INTERNAL_CM_TICKS_MAX
    5.  D_INTERNAL_CM_PARENS_MAX
    6.  dj_internal_cm_state
2.  TYPES
    -----
    1.  dj_internal_cm_chunk
    2.  dj_internal_cm_line
    3.  dj_internal_cm_seg
    4.  dj_internal_cm_block
    5.  dj_internal_cm_inline
    6.  dj_internal_cm_ref
    7.  dj_internal_cm_refs
    8.  dj_internal_cm_text
3.  OPERATIONS
    ----------
    1.  d_internal_cm_take
    2.  d_internal_cm_copy
    3.  d_internal_cm_report
    4.  d_internal_cm_span
    5.  d_internal_cm_utf8
    6.  d_internal_cm_put_utf8
    7.  d_internal_cm_is_space
    8.  d_internal_cm_is_punct
    9.  d_internal_cm_is_ascii_punct
    10.  d_internal_cm_entity
    11.  d_internal_cm_reference
    12.  d_internal_cm_unescape
    13.  d_internal_cm_normalize
    14.  d_internal_cm_scan_label
    15.  d_internal_cm_scan_url
    16.  d_internal_cm_scan_title
    17.  d_internal_cm_scan_spacechars
    18.  d_internal_cm_scan_uri
    19.  d_internal_cm_scan_email
    20.  d_internal_cm_scan_html
    21.  d_internal_cm_scan_html_start
    22.  d_internal_cm_scan_html_end
    23.  d_internal_cm_read_blocks
    24.  d_internal_cm_read_reference
    25.  d_internal_cm_index_references
    26.  d_internal_cm_read_inlines
*/

#ifndef DJINTERP_C_PARSE_COMMONMARK_COMMONMARK_INTERNAL_H
#define DJINTERP_C_PARSE_COMMONMARK_COMMONMARK_INTERNAL_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/commonmark/commonmark.h"  // the reader
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t,
                                                             // int32_t


// forward declarations: an inline, which a block points to before its own
// definition below
struct dj_internal_cm_inline;


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// D_INTERNAL_CM_TAB_STOP
//   constant: the columns between tab stops, as CommonMark counts them.
#define D_INTERNAL_CM_TAB_STOP     4u
// D_INTERNAL_CM_CODE_INDENT
//   constant: the indentation that makes an indented code block.
#define D_INTERNAL_CM_CODE_INDENT  4u
// D_INTERNAL_CM_LABEL_MAX
//   constant: the most characters a link label may hold.
#define D_INTERNAL_CM_LABEL_MAX    999u
// D_INTERNAL_CM_TICKS_MAX
//   constant: the longest backtick run whose closer is looked for.
#define D_INTERNAL_CM_TICKS_MAX    80u
// D_INTERNAL_CM_PARENS_MAX
//   constant: the most parentheses a link destination may nest.
#define D_INTERNAL_CM_PARENS_MAX   32u

// dj_internal_cm_state
//   enum: where a reader stands. FRESH: nothing read; READY: the blocks are
// read and the events go on; DONE: the end was given; FAILED: an error was.
enum dj_internal_cm_state
{
    D_INTERNAL_CM_FRESH  = 0,
    D_INTERNAL_CM_READY  = 1,
    D_INTERNAL_CM_DONE   = 2,
    D_INTERNAL_CM_FAILED = 3
};


//==============================================================================
// 2.  TYPES
//==============================================================================

// dj_internal_cm_chunk
//   struct: a chunk of storage: the next older chunk, its size and what is
// taken of it; its bytes follow the header.
struct dj_internal_cm_chunk
{
    struct dj_internal_cm_chunk* next;
    uint32_t                     capacity;
    uint32_t                     used;
    uint8_t                      heap;
    uint8_t                      reserved[7];
};

// dj_internal_cm_line
//   struct: one line's content in a leaf block: its bytes in the source to
// the line's end, the line's ending, where the line starts, and the spaces a
// tab partly taken by indentation leaves before it.
struct dj_internal_cm_line
{
    struct dj_internal_cm_line* next;
    uint32_t                    offset;  // the content's first byte
    uint32_t                    length;  // its bytes, the ending excluded
    uint32_t                    eol;     // the ending's bytes: 0, 1 or 2
    uint32_t                    start;   // the line's first byte
    uint32_t                    number;  // the line, from 1
    uint32_t                    spaces;  // spaces that stand before it
};

// dj_internal_cm_seg
//   struct: one piece of a leaf's text and the source it stands for: `size`
// bytes at `text` stand for `length` bytes at `offset`, on the line that
// begins at `start`.
struct dj_internal_cm_seg
{
    uint32_t text;
    uint32_t size;
    uint32_t offset;
    uint32_t length;
    uint32_t start;
    uint32_t number;
};

// dj_internal_cm_block
//   struct: a block, as the reader reads the document into them.
struct dj_internal_cm_block
{
    struct dj_internal_cm_block*  parent;
    struct dj_internal_cm_block*  first;
    struct dj_internal_cm_block*  last;
    struct dj_internal_cm_block*  next;
    struct dj_internal_cm_block*  prev;
    struct dj_internal_cm_line*   lines;    // a leaf's lines, while open
    struct dj_internal_cm_line*   tail;
    struct dj_internal_cm_seg*    segs;     // a leaf's text's map
    struct dj_internal_cm_inline* inlines;  // its inlines, once read
    char*                         text;     // a leaf's text, once closed
    char*                         info;     // a code block's info string
    uint32_t                      size;
    uint32_t                      seg_count;
    uint32_t                      info_size;
    uint32_t                      offset;   // where the block begins
    uint32_t                      line;
    uint32_t                      line_start;
    uint32_t                      end;      // where it ends, exclusive
    uint32_t                      list_start;
    uint32_t                      marker_offset;
    uint32_t                      padding;
    uint32_t                      fence_length;
    uint32_t                      fence_offset;
    uint32_t                      depth;
    uint16_t                      flags;    // D_PARSE_COMMONMARK_FLAG_*
    uint8_t                       type;     // enum dj_parse_commonmark_node
    uint8_t                       open;
    uint8_t                       last_line_blank;
    uint8_t                       level;    // heading level; HTML start
    uint8_t                       marker;   // bullet, delimiter, fence
    uint8_t                       read;     // its inlines are read
};

// dj_internal_cm_inline
//   struct: an inline, as a leaf's text is read into them. `start` and `end`
// are offsets in the leaf's text.
struct dj_internal_cm_inline
{
    struct dj_internal_cm_inline* parent;
    struct dj_internal_cm_inline* first;
    struct dj_internal_cm_inline* last;
    struct dj_internal_cm_inline* next;
    struct dj_internal_cm_inline* prev;
    const char*                   text;
    const char*                   title;
    uint32_t                      size;
    uint32_t                      title_size;
    uint32_t                      start;
    uint32_t                      end;
    struct dj_parse_span          span;        // once its events give it
    uint16_t                      flags;
    uint8_t                       type;
    uint8_t                       spanned;
};

// dj_internal_cm_ref
//   struct: a reference definition: its label, normalized, and the
// destination and the title it gives, decoded.
struct dj_internal_cm_ref
{
    struct dj_internal_cm_ref* next;         // in the order defined
    struct dj_internal_cm_ref* chain;        // in its bucket
    const char*                label;
    const char*                url;
    const char*                title;
    uint32_t                   label_size;
    uint32_t                   url_size;
    uint32_t                   title_size;
    uint32_t                   hash;
    uint8_t                    titled;
    uint8_t                    reserved[3];
};

// dj_internal_cm_refs
//   struct: the reference definitions: in the order defined while the
// blocks are read, then in buckets by their label's hash.
struct dj_internal_cm_refs
{
    struct dj_internal_cm_ref*  first;
    struct dj_internal_cm_ref*  last;
    struct dj_internal_cm_ref** buckets;
    uint32_t                    count;
    uint32_t                    mask;
};

// dj_internal_cm_text
//   struct: a run of bytes the reader gives: where they are and how many.
struct dj_internal_cm_text
{
    const char* data;
    uint32_t    size;
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    Storage and reports (commonmark.c)
//------------------------------------------------------------------------------
/**
 * @brief Takes storage from the reader's chunks, a new chunk where the heap
 *        allows and the last is full; reports and fails the reader if none.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _size    the bytes wanted.
 * @param[in]     _what    what they are for, as the report names it.
 * @return the storage, zeroed and aligned for any member; NULL where none is
 *         left.
 */
void*
d_internal_cm_take(
    struct dj_parse_commonmark_reader* _reader,
    uint32_t                           _size,
    const char*                        _what
);

/**
 * @brief Copies bytes into the reader's storage.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _data    the bytes.
 * @param[in]     _size    their count.
 * @return the copy, with a NUL after it; NULL where no storage is left.
 */
char*
d_internal_cm_copy(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _data,
    uint32_t                           _size
);

/**
 * @brief Reports a diagnostic in the CommonMark domain, and counts it.
 *
 * @param[in,out] _reader    the reader, whose sink, if any, takes the report.
 * @param[in]     _severity  a dj_parse_severity value.
 * @param[in]     _code      the code.
 * @param[in]     _span      where it stands.
 * @param[in]     _fact      its one fact; may be NULL.
 */
void
d_internal_cm_report(
    struct dj_parse_commonmark_reader* _reader,
    int                                _severity,
    uint16_t                           _code,
    struct dj_parse_span               _span,
    const struct dj_parse_diag_fact*   _fact
);

/**
 * @brief The span of a run of source bytes, its line and column found from
 *        the line's start, or from the last column counted on that line.
 *
 * @param[in] _reader  the reader.
 * @param[in] _offset  the run's first byte.
 * @param[in] _length  its bytes.
 * @param[in] _start   the first byte of the line it begins on.
 * @param[in] _line    that line, from 1.
 * @return the span.
 */
struct dj_parse_span
d_internal_cm_span(
    struct dj_parse_commonmark_reader* _reader,
    uint32_t                                 _offset,
    uint32_t                                 _length,
    uint32_t                                 _start,
    uint32_t                                 _line
);

// 3.2    Characters (commonmark.c)
//------------------------------------------------------------------------------
/**
 * @brief Decodes one UTF-8 character.
 *
 * @param[in]  _text  the bytes.
 * @param[in]  _size  how many may be read.
 * @param[out] _code  the code point.
 * @return the character's bytes; 0 where the bytes are not UTF-8.
 */
uint32_t
d_internal_cm_utf8(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _code
);

/**
 * @brief Writes a code point as UTF-8.
 *
 * @param[in]  _code  the code point; one not a scalar value writes U+FFFD.
 * @param[out] _out   at least 4 bytes.
 * @return the bytes written.
 */
uint32_t
d_internal_cm_put_utf8(
    uint32_t _code,
    char*    _out
);

/**
 * @brief Whether a code point is CommonMark's Unicode whitespace.
 *
 * @param[in] _code  the code point.
 * @return true for the tab, line feed, form feed, carriage return and Zs.
 */
bool
d_internal_cm_is_space(
    uint32_t _code
);

/**
 * @brief Whether a code point is CommonMark's Unicode punctuation.
 *
 * @param[in] _code  the code point.
 * @return true for ASCII punctuation and General_Category P* and S*.
 */
bool
d_internal_cm_is_punct(
    uint32_t _code
);

/**
 * @brief Whether a byte is ASCII punctuation, which a backslash may escape.
 *
 * @param[in] _c  the byte.
 * @return true for !"#$%&'()*+,-./:;<=>?@[\]^_`{|}~.
 */
bool
d_internal_cm_is_ascii_punct(
    int _c
);

/**
 * @brief The UTF-8 a named character reference stands for.
 *
 * @param[in] _name  its name, without & and ;.
 * @param[in] _size  the name's bytes.
 * @return the UTF-8, NUL-terminated; NULL for no such name.
 */
const char*
d_internal_cm_entity(
    const char* _name,
    uint32_t    _size
);

/**
 * @brief Decodes a character reference at the start of a text, after its &.
 *
 * @param[in]  _text  the text after the &.
 * @param[in]  _size  its bytes.
 * @param[out] _out   at least 8 bytes, for what it stands for.
 * @param[out] _used  the reference's bytes after the &, with its ;.
 * @return the bytes written to _out; 0 where no reference stands there.
 */
uint32_t
d_internal_cm_reference(
    const char* _text,
    uint32_t    _size,
    char*       _out,
    uint32_t*   _used
);

/**
 * @brief Decodes character references and resolves backslash escapes, each
 *        once, as a destination, a title or an info string is read.
 *
 * @param[in,out] _reader  the reader, whose storage takes the result.
 * @param[in]     _text    the bytes.
 * @param[in]     _size    their count.
 * @param[out]    _out     the decoded text, or the bytes themselves where
 *                         nothing changes.
 * @return true where the text changed; false otherwise.
 */
bool
d_internal_cm_unescape(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _text,
    uint32_t                           _size,
    struct dj_internal_cm_text*        _out
);

/**
 * @brief Normalizes a link label: case-folded, its whitespace runs one
 *        space, trimmed.
 *
 * @param[in,out] _reader  the reader, whose storage takes the result.
 * @param[in]     _text    the label's bytes, between its brackets.
 * @param[in]     _size    their count.
 * @param[out]    _out     the label.
 * @return true where the label holds something; false where it is empty or
 *         no storage is left.
 */
bool
d_internal_cm_normalize(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _text,
    uint32_t                           _size,
    struct dj_internal_cm_text*        _out
);

// 3.3    Scanners (commonmark_scan.c)
//------------------------------------------------------------------------------
/**
 * @brief The bytes of a link label at a text's start, its brackets with it.
 *
 * @param[in]  _text   the text, at the [.
 * @param[in]  _size   its bytes.
 * @param[out] _label  the label between the brackets, trimmed.
 * @return the bytes through the ]; 0 for no label.
 */
uint32_t
d_internal_cm_scan_label(
    const char*                 _text,
    uint32_t                    _size,
    struct dj_internal_cm_text* _label
);

/**
 * @brief The bytes of a link destination at a text's start.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its bytes.
 * @param[out] _url   the destination, without its angle brackets.
 * @return the bytes read; -1 for no destination.
 */
int32_t
d_internal_cm_scan_url(
    const char*                 _text,
    uint32_t                    _size,
    struct dj_internal_cm_text* _url
);

/**
 * @brief The bytes of a link title at a text's start, its delimiters with it.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return the bytes read; 0 for no title.
 */
uint32_t
d_internal_cm_scan_title(
    const char* _text,
    uint32_t    _size
);

/**
 * @brief The spaces, tabs and at most one line ending at a text's start.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return the bytes read.
 */
uint32_t
d_internal_cm_scan_spacechars(
    const char* _text,
    uint32_t    _size
);

/**
 * @brief The bytes of an autolink's URI, after its <, through its >.
 *
 * @param[in] _text  the text after the <.
 * @param[in] _size  its bytes.
 * @return the bytes through the >; 0 for none.
 */
uint32_t
d_internal_cm_scan_uri(
    const char* _text,
    uint32_t    _size
);

/**
 * @brief The bytes of an autolink's email address, after its <, through its >.
 *
 * @param[in] _text  the text after the <.
 * @param[in] _size  its bytes.
 * @return the bytes through the >; 0 for none.
 */
uint32_t
d_internal_cm_scan_email(
    const char* _text,
    uint32_t    _size
);

/**
 * @brief The bytes of raw HTML, after its <: an open or a closing tag, a
 *        comment, a processing instruction, a declaration or a CDATA section.
 *
 * @param[in] _text  the text after the <.
 * @param[in] _size  its bytes.
 * @return the bytes through its end; 0 for none.
 */
uint32_t
d_internal_cm_scan_html(
    const char* _text,
    uint32_t    _size
);

/**
 * @brief Which start condition of an HTML block a line meets, at its first
 *        character that is not a space.
 *
 * @param[in] _text       the line from that character.
 * @param[in] _size       its bytes, the ending excluded.
 * @param[in] _paragraph  whether the line could continue a paragraph, which
 *                        the seventh condition cannot interrupt.
 * @return 1 to 7; 0 for none.
 */
uint32_t
d_internal_cm_scan_html_start(
    const char* _text,
    uint32_t    _size,
    bool        _paragraph
);

/**
 * @brief Whether a line meets an HTML block's end condition.
 *
 * @param[in] _text  the line.
 * @param[in] _size  its bytes, the ending excluded.
 * @param[in] _type  the block's start condition, 1 to 5.
 * @return true where it ends the block.
 */
bool
d_internal_cm_scan_html_end(
    const char* _text,
    uint32_t    _size,
    uint32_t    _type
);

// 3.4    The blocks and the inlines
//------------------------------------------------------------------------------
/**
 * @brief Reads a whole source into blocks and reference definitions
 *        (commonmark_block.c).
 *
 * @param[in,out] _reader  the reader, fresh.
 * @return true where it read the whole source; false where a limit stopped
 *         it, reported.
 */
bool
d_internal_cm_read_blocks(
    struct dj_parse_commonmark_reader* _reader
);

/**
 * @brief Reads a reference definition at the start of a paragraph's text,
 *        and keeps it (commonmark_inline.c).
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _text    the text, at the [.
 * @param[in]     _size    its bytes.
 * @return the bytes the definition takes, its line's end with it; 0 where
 *         none stands there.
 */
uint32_t
d_internal_cm_read_reference(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _text,
    uint32_t                           _size
);

/**
 * @brief Puts the reference definitions in their buckets, the first of each
 *        label kept (commonmark_inline.c).
 *
 * @param[in,out] _reader  the reader, its blocks read.
 * @return true; false where no storage is left.
 */
bool
d_internal_cm_index_references(
    struct dj_parse_commonmark_reader* _reader
);

/**
 * @brief Reads a paragraph's or a heading's inlines (commonmark_inline.c).
 *
 * @param[in,out] _reader  the reader.
 * @param[in,out] _block   the leaf, closed.
 * @return true; false where no storage is left.
 */
bool
d_internal_cm_read_inlines(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_internal_cm_block*       _block
);


#endif  // DJINTERP_C_PARSE_COMMONMARK_COMMONMARK_INTERNAL_H
