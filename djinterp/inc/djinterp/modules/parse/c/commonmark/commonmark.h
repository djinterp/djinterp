/*******************************************************************************
* djinterp [parse.commonmark]                                       commonmark.h
*
* A reader of CommonMark, as its specification (0.31.2) defines it: a text read
* as the events its document is made of, one at a time, each with its span.
*   THE EVENTS. A text is read with d_parse_commonmark_next, which gives the
* next event: a node entered, a node left, or a node with nothing inside it;
* then the end of the text, or an error. A node is a block (the document, a
* block quote, a list, an item, a code block, an HTML block, a paragraph, a
* heading, a thematic break) or an inline (text, a soft or a hard line break,
* a code span, raw HTML, emphasis, strong emphasis, a link, an image), as the
* specification's own tree has them. The caller drives, so a consumer that
* wants a tree builds one (commonmark_tree.h is such a consumer), and one that
* wants a stream takes the events as they come.
*   THE WHOLE TEXT FIRST. A link may use a reference defined after it, so the
* first call reads the text's blocks, and its reference definitions, through
* to the end; each paragraph's and heading's inlines are read as the events
* reach it. Every input is a CommonMark document, so nothing in the text is
* an error: the errors are the reader's limits (nesting, size, storage).
*   STORAGE. The reader keeps the blocks, the definitions and the text it
* decodes in storage of its own: chunks from the heap where
* D_CFG_PARSE_COMMONMARK_HEAP allows, or a buffer the caller gives
* (d_parse_commonmark_reader_storage), which a build without the heap needs.
* What an event points to stays valid until the reader is released.
*   EVERYTHING HAS A SPAN. Each event carries the bytes' offset and length of
* its node, and the line and column it begins at, lines from 1, columns from 1
* counted in code points. An entering and a leaving event carry the same span,
* the whole node's. A byte-order mark at the start is passed over, and counts
* no column.
*   TEXT IS DECODED. A text's or a title's backslash escapes are resolved and
* its character references decoded; a link's destination is given as the
* specification leaves it, decoded, not percent-encoded. A code span's or a
* code block's text is literal, as the specification gives it. The bytes
* U+0000 and malformed UTF-8 stand as U+FFFD, each reported as a warning.
*
* HOW TO USE
* ----------
*   Initialize a source over the text (d_source_init), then a reader over the
* source, with a sink for its diagnostics or NULL
* (d_parse_commonmark_reader_init). Call d_parse_commonmark_next until it
* gives D_PARSE_COMMONMARK_EVENT_END or _ERROR, then release the reader
* (d_parse_commonmark_reader_release). For a tree, give the reader to
* d_parse_commonmark_tree_read (commonmark_tree.h).
*
* OPTIONS
* -------
*   One flag so far, D_PARSE_COMMONMARK_OPT_NONE. Storage the caller gives
* (d_parse_commonmark_reader_storage), and a lower limit on nesting
* (d_parse_commonmark_reader_depth).
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_COMMONMARK_HEAP, whether the reader may take storage from the
* heap; D_CFG_PARSE_COMMONMARK_DEPTH_MAX, the deepest a document may nest,
* blocks and inlines together; d_parse_commonmark_reader_depth lowers it for
* one reader. 256 by default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/commonmark/commonmark.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Diagnostic codes
         1.  dj_parse_commonmark_diag
         2.  D_PARSE_COMMONMARK_CODES
    2.  Nodes and events
         1.  dj_parse_commonmark_node
         2.  dj_parse_commonmark_event_kind
         3.  Event flags
    3.  Options
2.  TYPES
    -----
    1.  dj_parse_commonmark_event
    2.  dj_parse_commonmark_reader
3.  OPERATIONS
    ----------
    1.  The reader
    2.  Names
*/

#ifndef DJINTERP_C_PARSE_COMMONMARK_H
#define DJINTERP_C_PARSE_COMMONMARK_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_CFG_PARSE_COMMONMARK_DEPTH_MAX
#include "../diagnostic.h"             // dj_parse_span, the sink
#include "../source/source_reader.h"   // dj_source
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                      // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Diagnostic codes
//------------------------------------------------------------------------------
// 1.1.1
// dj_parse_commonmark_diag
//   enum: the conditions D_PARSE_DIAG_DOMAIN_COMMONMARK reports. Append-only,
// as every domain's codes are; a code means something only beside its domain.
enum dj_parse_commonmark_diag
{
    D_PARSE_COMMONMARK_DIAG_UTF8      = 0,  // bytes that are not UTF-8
    D_PARSE_COMMONMARK_DIAG_NUL       = 1,  // U+0000, read as U+FFFD
    D_PARSE_COMMONMARK_DIAG_TOO_DEEP  = 2,  // past the nesting limit
    D_PARSE_COMMONMARK_DIAG_TOO_LARGE = 3,  // a text past 4 GiB
    D_PARSE_COMMONMARK_DIAG_STORAGE   = 4   // the reader's storage is full
};

// 1.1.2
// D_PARSE_COMMONMARK_CODES
//   x-macro: parse.commonmark's code table, one row per code above, in the
// log's form (log.h section 2.4), as json.h's D_PARSE_JSON_CODES is for
// parse.json. A row is X(m, number, name, class, grade, template, facts): the
// module's token, as the table is given it; the code's value; its name under
// parse.commonmark; its class in the shared vocabulary and its grade, as
// tokens; the template its message is written from; and the facts that template
// may name. Every record carries its span besides.
//   The facts: `limit`, the nesting limit; `what`, the storage that is full.
// The table needs no header: it is text until expanded. commonmark.c holds
// each row's name and number to the enum at compile time.
#define D_PARSE_COMMONMARK_CODES(X, m)                                                                               \
    X(m, 0, utf8,      FORMAT_MALFORMED, CAVEAT,   "the bytes here are not UTF-8; U+FFFD stands in their place", ()) \
    X(m, 1, nul,       VALUE_RANGE,      CAVEAT,   "the text holds U+0000, which U+FFFD replaces", ())              \
    X(m, 2, too_deep,  QUANTITY_DEPTH,   REJECTED, "the document nests deeper than {limit}", (limit))               \
    X(m, 3, too_large, QUANTITY_SIZE,    REJECTED, "the text is larger than the 4 GiB a span can reach", ())        \
    X(m, 4, storage,   RESOURCE_BUDGET,  FAILED,   "the reader's storage for {what} is full", (what))

// 1.2    Nodes and events
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_commonmark_node
//   enum: what a node is, as the specification's tree has it. Blocks first,
// then inlines; D_PARSE_COMMONMARK_NODE_INLINE is the first inline.
enum dj_parse_commonmark_node
{
    D_PARSE_COMMONMARK_NODE_NONE           = 0,
    D_PARSE_COMMONMARK_NODE_DOCUMENT       = 1,
    D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE    = 2,
    D_PARSE_COMMONMARK_NODE_LIST           = 3,
    D_PARSE_COMMONMARK_NODE_ITEM           = 4,
    D_PARSE_COMMONMARK_NODE_CODE_BLOCK     = 5,
    D_PARSE_COMMONMARK_NODE_HTML_BLOCK     = 6,
    D_PARSE_COMMONMARK_NODE_PARAGRAPH      = 7,
    D_PARSE_COMMONMARK_NODE_HEADING        = 8,
    D_PARSE_COMMONMARK_NODE_THEMATIC_BREAK = 9,
    D_PARSE_COMMONMARK_NODE_TEXT           = 10,
    D_PARSE_COMMONMARK_NODE_SOFTBREAK      = 11,
    D_PARSE_COMMONMARK_NODE_LINEBREAK      = 12,
    D_PARSE_COMMONMARK_NODE_CODE           = 13,
    D_PARSE_COMMONMARK_NODE_HTML_INLINE    = 14,
    D_PARSE_COMMONMARK_NODE_EMPH           = 15,
    D_PARSE_COMMONMARK_NODE_STRONG         = 16,
    D_PARSE_COMMONMARK_NODE_LINK           = 17,
    D_PARSE_COMMONMARK_NODE_IMAGE          = 18
};

// D_PARSE_COMMONMARK_NODE_INLINE
//   constant: the first inline node; every node below it is a block.
#define D_PARSE_COMMONMARK_NODE_INLINE  D_PARSE_COMMONMARK_NODE_TEXT

// 1.2.2
// dj_parse_commonmark_event_kind
//   enum: what an event is. ENTER and EXIT come in pairs around a node's
// children: the document, a block quote, a list, an item, a paragraph, a
// heading, emphasis, strong emphasis, a link and an image. LEAF is a node
// with no children: a code block, an HTML block, a thematic break, text, a
// line break, a code span, raw HTML. END comes once, after the document's
// EXIT; ERROR comes once an error is reported, and at every call after.
enum dj_parse_commonmark_event_kind
{
    D_PARSE_COMMONMARK_EVENT_NONE  = 0,  // nothing read yet
    D_PARSE_COMMONMARK_EVENT_ENTER = 1,  // a node, before its children
    D_PARSE_COMMONMARK_EVENT_EXIT  = 2,  // the same node, after them
    D_PARSE_COMMONMARK_EVENT_LEAF  = 3,  // a node with no children
    D_PARSE_COMMONMARK_EVENT_END   = 4,  // the text is read
    D_PARSE_COMMONMARK_EVENT_ERROR = 5   // a limit stopped the reader
};

// 1.2.3
// Event flags
//   constant: what more an event's node is. ORDERED and TIGHT: a list's
// kind, and whether it is tight; FENCED: a code block with fences, not
// indented; SETEXT: a heading underlined, not opened with #; AUTOLINK and
// EMAIL: a link written <uri> or <email>; TITLED: a link or an image with a
// title, which may be empty; REFERENCE: a link or an image whose destination
// and title a reference definition gives; NESTED: a block whose parent is a
// block quote or an item, not the document; DECODED: a text, a title or a
// destination whose bytes differ from the source's, an escape resolved or a
// reference decoded; REPLACED: one in which U+FFFD stands for U+0000 or for
// bytes that are not UTF-8.
// D_PARSE_COMMONMARK_FLAG_ORDERED
//   constant: an ordered list, or an item of one.
#define D_PARSE_COMMONMARK_FLAG_ORDERED    0x0001u
// D_PARSE_COMMONMARK_FLAG_TIGHT
//   constant: a tight list, or an item of one.
#define D_PARSE_COMMONMARK_FLAG_TIGHT      0x0002u
// D_PARSE_COMMONMARK_FLAG_FENCED
//   constant: a fenced code block.
#define D_PARSE_COMMONMARK_FLAG_FENCED     0x0004u
// D_PARSE_COMMONMARK_FLAG_SETEXT
//   constant: a setext heading.
#define D_PARSE_COMMONMARK_FLAG_SETEXT     0x0008u
// D_PARSE_COMMONMARK_FLAG_AUTOLINK
//   constant: a link written as an autolink.
#define D_PARSE_COMMONMARK_FLAG_AUTOLINK   0x0010u
// D_PARSE_COMMONMARK_FLAG_EMAIL
//   constant: an autolink to an email address, its destination "mailto:".
#define D_PARSE_COMMONMARK_FLAG_EMAIL      0x0020u
// D_PARSE_COMMONMARK_FLAG_TITLED
//   constant: a link or an image with a title.
#define D_PARSE_COMMONMARK_FLAG_TITLED     0x0040u
// D_PARSE_COMMONMARK_FLAG_REFERENCE
//   constant: a link or an image resolved through a reference definition.
#define D_PARSE_COMMONMARK_FLAG_REFERENCE  0x0080u
// D_PARSE_COMMONMARK_FLAG_NESTED
//   constant: a block inside a block quote or an item.
#define D_PARSE_COMMONMARK_FLAG_NESTED     0x0100u
// D_PARSE_COMMONMARK_FLAG_DECODED
//   constant: text whose bytes differ from the source's.
#define D_PARSE_COMMONMARK_FLAG_DECODED    0x0200u
// D_PARSE_COMMONMARK_FLAG_REPLACED
//   constant: text in which U+FFFD stands for what could not be read.
#define D_PARSE_COMMONMARK_FLAG_REPLACED   0x0400u

// 1.3    Options
//------------------------------------------------------------------------------
// D_PARSE_COMMONMARK_OPT_NONE
//   constant: no reader option.
#define D_PARSE_COMMONMARK_OPT_NONE  0x0000u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_parse_commonmark_event
//------------------------------------------------------------------------------
// dj_parse_commonmark_event
//   struct: one event. `depth` is how many nodes are open around it, 0 for
// the document. `text` and `size`: a TEXT's, a CODE's, an HTML_INLINE's or an
// HTML_BLOCK's text, and a CODE_BLOCK's literal, each with its line endings;
// a LINK's or an IMAGE's destination. `info` and `info_size`: a CODE_BLOCK's
// info string, decoded; a LINK's or an IMAGE's title. NULL and 0 where a node
// has none. `level`: a HEADING's, 1 to 6; an HTML_BLOCK's start condition, 1
// to 7. `start`: an ordered LIST's or ITEM's first number. `marker`: a LIST's
// or an ITEM's bullet ('-', '+', '*') or delimiter ('.', ')'); a fenced
// CODE_BLOCK's fence character.
struct dj_parse_commonmark_event
{
    uint8_t              kind;      // enum dj_parse_commonmark_event_kind
    uint8_t              node;      // enum dj_parse_commonmark_node
    uint16_t             flags;     // D_PARSE_COMMONMARK_FLAG_*
    uint8_t              level;
    uint8_t              marker;
    uint16_t             reserved;  // 0
    uint32_t             depth;
    uint32_t             start;
    struct dj_parse_span span;
    const char*          text;
    uint32_t             size;
    const char*          info;
    uint32_t             info_size;
};

// 2.2    dj_parse_commonmark_reader
//------------------------------------------------------------------------------
// dj_parse_commonmark_reader
//   struct: a reader: its source, its storage, the document's blocks once
// read, and where the events stand in them. Initialize it with
// d_parse_commonmark_reader_init and release it with
// d_parse_commonmark_reader_release; its members are the reader's own
// between calls. `errors` and `warnings` count what it reported, sink or no
// sink.
struct dj_parse_commonmark_reader
{
    const struct dj_source*    source;
    struct dj_parse_diag_sink* sink;
    void*                      chunks;         // storage chunks, newest first
    void*                      document;       // the document, once read
    void*                      references;     // the reference definitions
    void*                      at;             // the node the events stand at
    void*                      leaf;           // the leaf being read
    void*                      buffer;         // storage the caller gave
    uint32_t                   buffer_capacity;
    uint32_t                   column_line;    // the last column counted:
    uint32_t                   column_offset;  // its line's start, its
    uint32_t                   column_value;   // offset, and the column
    uint32_t                   depth;
    uint32_t                   depth_max;
    uint32_t                   errors;
    uint32_t                   warnings;
    unsigned                   options;
    uint8_t                    state;
    uint8_t                    leaving;        // 1: the next event leaves `at`
    uint8_t                    in_inline;      // 1: `at` is an inline
    uint8_t                    reserved;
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
 * @param[in]  _options  D_PARSE_COMMONMARK_OPT_* bits.
 */
void
d_parse_commonmark_reader_init(
    struct dj_parse_commonmark_reader* _reader,
    const struct dj_source*            _source,
    struct dj_parse_diag_sink*         _sink,
    unsigned                           _options
);

/**
 * @brief Gives a reader the storage it keeps the document in, which it then
 *        uses alone, taking nothing from the heap.
 *
 * @note A text needs about three to five times its size, more for one of many
 *       short lines; a reader whose storage fills reports it and stops.
 *
 * @param[in,out] _reader    the reader, before its first event.
 * @param[in]     _buffer    the storage, borrowed until the reader is
 *                           released; NULL takes it away.
 * @param[in]     _capacity  its size in bytes.
 */
void
d_parse_commonmark_reader_storage(
    struct dj_parse_commonmark_reader* _reader,
    void*                              _buffer,
    uint32_t                           _capacity
);

/**
 * @brief Sets the deepest a document may nest for one reader.
 *
 * @note A limit above D_CFG_PARSE_COMMONMARK_DEPTH_MAX, or 0, is the knob's.
 *
 * @param[in,out] _reader  the reader, before its first event.
 * @param[in]     _limit   the most nodes that may be open at once.
 */
void
d_parse_commonmark_reader_depth(
    struct dj_parse_commonmark_reader* _reader,
    uint32_t                           _limit
);

/**
 * @brief Reads the next event.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _event   the event; may be NULL to read past one.
 * @return the event's kind, enum dj_parse_commonmark_event_kind.
 */
int
d_parse_commonmark_next(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_parse_commonmark_event*  _event
);

/**
 * @brief Gives back what a reader took from the heap; what its events
 *        pointed to is gone with it.
 *
 * @param[in,out] _reader  the reader; may be NULL.
 */
void
d_parse_commonmark_reader_release(
    struct dj_parse_commonmark_reader* _reader
);

// 3.2    Names
//------------------------------------------------------------------------------
/**
 * @brief A node's name, as the specification's tree spells it.
 *
 * @param[in] _node  the node, enum dj_parse_commonmark_node.
 * @return "document", "block_quote", ... "image"; "none" for anything else.
 */
const char*
d_parse_commonmark_node_name(
    int _node
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_COMMONMARK_H
