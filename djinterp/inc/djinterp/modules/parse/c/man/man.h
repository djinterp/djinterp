/*******************************************************************************
* djinterp [parse.man]                                                     man.h
*
* The man-page renderer: one page model, read from a program's help
* description with its prose, or from a hand-written mdoc(7) page, and written
* as mdoc(7), as man(7) or as the wiki's Markdown.
*   ONE MODEL. A page is a tree: the page, its sections and subsections, their
* blocks (paragraphs, lists, tagged lists, quotes, literal text, synopsis
* lines) and the inlines in those (text, code spans of a kind, emphasis,
* links, cross-references, breaks). Each reader fills it; each writer walks
* it, so the three outputs say the same thing.
*   THE DESCRIPTION AND ITS PROSE. A program on the command-line kit prints
* its description as JSON (HELP_JSON.md, "djinterp.help/1.0"). The renderer
* reads it, refusing a major version it does not know or a newer minor, and
* builds the page's NAME, SYNOPSIS, option and command lists, ENVIRONMENT,
* EXIT STATUS and SEE ALSO from it; the page's CommonMark prose gives every
* section's text, headings of level 1 its sections and of level 2 their
* subsections. What mdoc cannot express the renderer refuses, naming the line
* and column: a thematic break, a heading below level 2 or inside a list or a
* quote, raw HTML, an image, a link's title, markup in a link's text, strong
* emphasis inside emphasis, a link in a heading.
*   CODE SPANS ARE CHECKED. Each code span of the prose is read for its kind,
* by its form, by its mark (Pandoc's attribute: `--output`{.opt}), as an
* option alone, or not at all (man_options.h), and checked against the
* description, so a page cannot name an option or a setting the program does
* not have. Each kind is written as its own macro: Fl, Va, Ev, Cm, Pa, Ar,
* Li.
*   A HAND-WRITTEN PAGE. An mdoc page is read into the same model; its mdoc
* output is the page itself, as written, and its man(7) and wiki outputs are
* made from the model.
*
* HOW TO USE
* ----------
*   Read a description (d_parse_man_help_read), ready a page
* (d_parse_man_page_init) and its options (d_parse_man_options_init), then
* build the page from the description and its prose
* (d_parse_man_page_from_help), or from an mdoc page
* (d_parse_man_page_from_mdoc). Write it with d_parse_man_write, as many
* times and in as many forms as wanted; release the page and the description
* when done.
*
* OPTIONS
* -------
*   dj_parse_man_options, in man_options.h, holds a run's choices: how code
* spans are read, the page's section and date, and the operating system
* line.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_MAN compiles the renderer, which needs the JSON, CommonMark
* and mdoc readers' heap forms; D_CFG_PARSE_MAN_SPANS is how code spans are
* read by default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/man/man.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Diagnostic codes
         1.  dj_parse_man_diag
         2.  D_PARSE_MAN_CODES
    2.  Nodes
         1.  dj_parse_man_node
         2.  D_PARSE_MAN_NO_NODE
         3.  Node flags
    3.  Code spans
         1.  dj_parse_man_kind
    4.  dj_parse_man_format
2.  TYPES
    -----
    1.  dj_parse_man_help
    2.  dj_parse_man_page_node
    3.  dj_parse_man_page
    4.  dj_parse_man_out
3.  OPERATIONS
    ----------
    1.  The description
    2.  The page
    3.  Walking
    4.  Writing
*/

#ifndef DJINTERP_C_PARSE_MAN_H
#define DJINTERP_C_PARSE_MAN_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_MAN
#include "../diagnostic.h"             // dj_parse_span, the sink
#include "../json/json_tree.h"         // dj_parse_json_tree
#include "../source/source_reader.h"   // dj_source
#include "./man_options.h"             // dj_parse_man_options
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
// dj_parse_man_diag
//   enum: the conditions D_PARSE_DIAG_DOMAIN_MAN reports. Append-only, as
// every domain's codes are; a code means something only beside its domain.
enum dj_parse_man_diag
{
    D_PARSE_MAN_DIAG_FORMAT    = 0,   // no format, or not the help's
    D_PARSE_MAN_DIAG_MAJOR     = 1,   // a major version not known
    D_PARSE_MAN_DIAG_MINOR     = 2,   // a minor newer than known
    D_PARSE_MAN_DIAG_SHAPE     = 3,   // a member of the wrong type
    D_PARSE_MAN_DIAG_REFUSED   = 4,   // what mdoc cannot express
    D_PARSE_MAN_DIAG_OUTSIDE   = 5,   // prose before the first section
    D_PARSE_MAN_DIAG_GENERATED = 6,   // a section the description gives
    D_PARSE_MAN_DIAG_UNKNOWN   = 7,   // a span names nothing it may
    D_PARSE_MAN_DIAG_VALUE     = 8,   // a value its name does not take
    D_PARSE_MAN_DIAG_NEAR      = 9,   // plain, but near a known name
    D_PARSE_MAN_DIAG_AMBIGUOUS = 10,  // two forms claim a span
    D_PARSE_MAN_DIAG_MARK      = 11,  // a mark of no kind
    D_PARSE_MAN_DIAG_READER    = 12,  // a reader refused its text
    D_PARSE_MAN_DIAG_STORAGE   = 13   // the page's storage is full
};

// 1.1.2
// D_PARSE_MAN_CODES
//   x-macro: parse.man's code table, one row per code above, in the log's form
// (log.h section 2.4), as commonmark.h's D_PARSE_COMMONMARK_CODES is for
// parse.commonmark. A row is X(m, number, name, class, grade, template, facts):
// the module's token, as the table is given it; the code's value; its name
// under parse.man; its class in the shared vocabulary and its grade, as tokens;
// the template its message is written from; and the facts that template may
// name. Every record carries its span besides.
//   The facts: `what`, what is refused or what the reader read; `kind`, a
// span's kind; `name`, what a span names; `value`, the value it gives;
// `near`, the known name it is near; `have`, the version a reader knows;
// `section`, a section's title. man.c holds each row's name and number to
// the enum at compile time.
#define D_PARSE_MAN_CODES(X, m)                                                                                                                 \
    X(m, 0,  format,    FORMAT_MALFORMED,    REJECTED, "the description has no format, or not djinterp.help's", ())                           \
    X(m, 1,  major,     FORMAT_UNSUPPORTED,  REJECTED, "the description is {what}; the renderer reads {have}", (what, have))                   \
    X(m, 2,  minor,     FORMAT_UNSUPPORTED,  REJECTED, "the description is {what}, newer than the {have} the renderer knows", (what, have))    \
    X(m, 3,  shape,     FORMAT_MALFORMED,    REJECTED, "the description's {what} is not of the shape HELP_JSON.md gives", (what))              \
    X(m, 4,  refused,   OPERATION_UNSUPPORTED, REJECTED, "a man page cannot hold {what}", (what))                                              \
    X(m, 5,  outside,   CONSTRAINT_VIOLATED, REJECTED, "the prose begins before its first section's heading", ())                             \
    X(m, 6,  generated, CONSTRAINT_VIOLATED, REJECTED, "{section} is made from the description; the prose cannot hold it", (section))        \
    X(m, 7,  unknown,   LOOKUP_NOT_FOUND,    REJECTED, "{name} is no {kind} the program has", (name, kind))                                    \
    X(m, 8,  value,     VALUE_RANGE,         REJECTED, "{value} is not a value {name} takes", (value, name))                                  \
    X(m, 9,  near,      LOOKUP_NOT_FOUND,    CAVEAT,   "{name} is near {near}, but is neither; it is written as plain code", (name, near))        \
    X(m, 10, ambiguous, CONSTRAINT_VIOLATED, CAVEAT,   "{name} is a command and a setting both; it is written as plain code", (name))             \
    X(m, 11, mark,      LOOKUP_NOT_FOUND,    REJECTED, "{kind} is no kind of code span", (kind))                                               \
    X(m, 12, reader,    FORMAT_MALFORMED,    REJECTED, "the {what} could not be read", (what))                                                 \
    X(m, 13, storage,   RESOURCE_BUDGET,     FAILED,   "the page's storage for {what} is full", (what))

// 1.2    Nodes
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_man_node
//   enum: what a node of a page is. The page, then its blocks, then the
// inlines from D_PARSE_MAN_NODE_TEXT on, then a synopsis line's parts.
//   PAGE: its text the page's name, its info the line NAME gives it, its
// start the section number. SECTION, SUBSECTION: their text the title.
// LIST: ORDERED and TIGHT, its start an ordered list's first number. TAGS: a
// tagged list, of TAGs, each a HEAD of inlines and then blocks. LITERAL: its
// text the lines, its info a language. SYNOPSIS: one line of a command's
// usage, of SYN_ parts.
//   CODE: its text the span, its kind enum dj_parse_man_kind. LINK: its text
// the destination, its children its text, none for an autolink. XREF: its
// text a page's name, its info the section.
//   SYN_NAME: a command's name or path. SYN_OPTION: an option as typed, or
// short flags together ("-hqv"), its info the value's placeholder. SYN_ARG:
// an argument's name. Each part is OPTIONAL where it is bracketed; a value
// is OPTIONAL_VALUE where it follows a long name's = only, and EQUALS where
// it follows = though it must be given; an argument REPEATS where it takes
// more than one.
enum dj_parse_man_node
{
    D_PARSE_MAN_NODE_NONE       = 0,
    D_PARSE_MAN_NODE_PAGE       = 1,
    D_PARSE_MAN_NODE_SECTION    = 2,
    D_PARSE_MAN_NODE_SUBSECTION = 3,
    D_PARSE_MAN_NODE_PARAGRAPH  = 4,
    D_PARSE_MAN_NODE_LIST       = 5,
    D_PARSE_MAN_NODE_ITEM       = 6,
    D_PARSE_MAN_NODE_TAGS       = 7,
    D_PARSE_MAN_NODE_TAG        = 8,
    D_PARSE_MAN_NODE_HEAD       = 9,
    D_PARSE_MAN_NODE_QUOTE      = 10,
    D_PARSE_MAN_NODE_LITERAL    = 11,
    D_PARSE_MAN_NODE_SYNOPSIS   = 12,
    D_PARSE_MAN_NODE_TEXT       = 13,
    D_PARSE_MAN_NODE_CODE       = 14,
    D_PARSE_MAN_NODE_EMPH       = 15,
    D_PARSE_MAN_NODE_STRONG     = 16,
    D_PARSE_MAN_NODE_LINK       = 17,
    D_PARSE_MAN_NODE_XREF       = 18,
    D_PARSE_MAN_NODE_SOFTBREAK  = 19,
    D_PARSE_MAN_NODE_LINEBREAK  = 20,
    D_PARSE_MAN_NODE_SYN_NAME   = 21,
    D_PARSE_MAN_NODE_SYN_OPTION = 22,
    D_PARSE_MAN_NODE_SYN_ARG    = 23
};

// D_PARSE_MAN_NODE_INLINE
//   constant: the first inline node; every node below it is a block.
#define D_PARSE_MAN_NODE_INLINE  D_PARSE_MAN_NODE_TEXT

// 1.2.2
// D_PARSE_MAN_NO_NODE
//   constant: the index of no node: the page's parent, a last sibling's next,
// a childless node's first.
#define D_PARSE_MAN_NO_NODE  0xFFFFFFFFu

// 1.2.3
// Node flags
//   constant: what more a node is.
// D_PARSE_MAN_FLAG_ORDERED
//   constant: an ordered list.
#define D_PARSE_MAN_FLAG_ORDERED         0x0001u
// D_PARSE_MAN_FLAG_TIGHT
//   constant: a tight list, its items' paragraphs without space between.
#define D_PARSE_MAN_FLAG_TIGHT           0x0002u
// D_PARSE_MAN_FLAG_AUTOLINK
//   constant: a link written as its destination.
#define D_PARSE_MAN_FLAG_AUTOLINK        0x0004u
// D_PARSE_MAN_FLAG_EMAIL
//   constant: a link to an email address, its destination "mailto:".
#define D_PARSE_MAN_FLAG_EMAIL           0x0008u
// D_PARSE_MAN_FLAG_OPTIONAL
//   constant: a synopsis part in brackets.
#define D_PARSE_MAN_FLAG_OPTIONAL        0x0010u
// D_PARSE_MAN_FLAG_OPTIONAL_VALUE
//   constant: an option whose value follows its long name's = only.
#define D_PARSE_MAN_FLAG_OPTIONAL_VALUE  0x0020u
// D_PARSE_MAN_FLAG_REPEATS
//   constant: an argument that takes more than one value.
#define D_PARSE_MAN_FLAG_REPEATS         0x0040u
// D_PARSE_MAN_FLAG_WRITTEN
//   constant: on the page, a page read from mdoc, whose mdoc output is the
// page as written.
#define D_PARSE_MAN_FLAG_WRITTEN         0x0080u
// D_PARSE_MAN_FLAG_EQUALS
//   constant: an option whose value, though not optional, follows its =, as
// --mode=MODE: a long name's, in a page made from a description; in a page
// read from mdoc, where it is so written.
#define D_PARSE_MAN_FLAG_EQUALS          0x0100u

// 1.3    Code spans
//------------------------------------------------------------------------------
// 1.3.1
// dj_parse_man_kind
//   enum: what a code span names, as HELP_JSON.md's nine kinds, and plain
// code; each is written with the mdoc macro beside it.
enum dj_parse_man_kind
{
    D_PARSE_MAN_KIND_PLAIN = 0,  // plain code: Li
    D_PARSE_MAN_KIND_OPT   = 1,  // an option: Fl
    D_PARSE_MAN_KIND_SET   = 2,  // a setting: Va
    D_PARSE_MAN_KIND_ENV   = 3,  // an environment variable: Ev
    D_PARSE_MAN_KIND_CMD   = 4,  // a command: Cm
    D_PARSE_MAN_KIND_FILE  = 5,  // a path: Pa
    D_PARSE_MAN_KIND_ARG   = 6,  // a placeholder: Ar
    D_PARSE_MAN_KIND_DJIN  = 7,  // a djin: Va
    D_PARSE_MAN_KIND_VAL   = 8,  // a value an option or a setting takes: Cm
    D_PARSE_MAN_KIND_LIT   = 9   // text never checked: Li
};

// 1.4    dj_parse_man_format
//------------------------------------------------------------------------------
// dj_parse_man_format
//   enum: what a page is written as.
enum dj_parse_man_format
{
    D_PARSE_MAN_FORMAT_MDOC = 1,  // mdoc(7)
    D_PARSE_MAN_FORMAT_MAN  = 2,  // man(7)
    D_PARSE_MAN_FORMAT_WIKI = 3   // the wiki's Markdown: CommonMark
};

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_parse_man_help
//------------------------------------------------------------------------------
// dj_parse_man_help
//   struct: a description, read: its JSON tree, which the description owns,
// and the indices of what a page is made from in it; D_PARSE_JSON_NO_NODE
// for a member it does not have. `major` and `minor` are its format's.
struct dj_parse_man_help
{
    struct dj_parse_json_tree json;
    uint32_t                  root;
    uint32_t                  program;
    uint32_t                  version;
    uint32_t                  command;
    uint32_t                  settings;
    uint32_t                  variables;
    uint32_t                  prefixes;
    uint32_t                  exit_statuses;
    uint32_t                  djins;
    uint32_t                  reserved;
    uint32_t                  sections;
    uint16_t                  major;
    uint16_t                  minor;
};

// 2.2    dj_parse_man_page_node
//------------------------------------------------------------------------------
// dj_parse_man_page_node
//   struct: one node of a page. `text` and `info` are offsets into the page's
// text, each with `size` and `info_size` bytes and a NUL after them; a node
// with neither has both 0 with sizes 0. `span` is where it was read from,
// for a node the prose or an mdoc page gave; a node the description gave has
// its member's span.
struct dj_parse_man_page_node
{
    uint8_t              type;       // enum dj_parse_man_node
    uint8_t              kind;       // enum dj_parse_man_kind, for a CODE
    uint16_t             flags;      // D_PARSE_MAN_FLAG_*
    uint32_t             parent;
    uint32_t             first;
    uint32_t             last;
    uint32_t             next;
    uint32_t             count;
    uint32_t             start;
    uint32_t             text;
    uint32_t             size;
    uint32_t             info;
    uint32_t             info_size;
    struct dj_parse_span span;
};

// 2.3    dj_parse_man_page
//------------------------------------------------------------------------------
// dj_parse_man_page
//   struct: a page: its nodes and its text, on storage of its own; its date
// and its operating system line, as offsets into its text; and, for a page
// read from mdoc, that page's text as written. `errors` and `warnings` count
// what building it reported, sink or no sink.
struct dj_parse_man_page
{
    struct dj_parse_man_page_node* nodes;
    uint32_t                       count;
    uint32_t                       capacity;
    char*                          text;
    uint32_t                       text_used;
    uint32_t                       text_capacity;
    uint32_t                       root;
    uint32_t                       date;
    uint32_t                       date_size;
    uint32_t                       os;
    uint32_t                       os_size;
    uint32_t                       written;
    uint32_t                       written_size;
    uint32_t                       errors;
    uint32_t                       warnings;
    uint8_t                        failed;
    uint8_t                        reserved[3];
};

// 2.4    dj_parse_man_out
//------------------------------------------------------------------------------
// dj_parse_man_out
//   type: where a writer's bytes go: called with each run of them, in order.
// Returns false to stop the writer, which then fails.
typedef bool (*dj_parse_man_out)(void*       _ctx,
                                 const char* _bytes,
                                 size_t      _size);


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    The description
//------------------------------------------------------------------------------
/**
 * @brief Reads a description, as HELP_JSON.md gives it, refusing a major
 *        version the renderer does not know and a minor newer than it knows.
 *
 * @param[out]    _help    the description; released when done, read or not.
 * @param[in]     _source  the JSON, borrowed while it is read.
 * @param[in,out] _sink    where its diagnostics go; may be NULL.
 * @return true where the text is a description the renderer reads.
 */
bool
d_parse_man_help_read(
    struct dj_parse_man_help*  _help,
    const struct dj_source*    _source,
    struct dj_parse_diag_sink* _sink
);

/**
 * @brief Frees what a description holds.
 *
 * @param[in,out] _help  the description, empty after.
 */
void
d_parse_man_help_release(
    struct dj_parse_man_help* _help
);

// 3.2    The page
//------------------------------------------------------------------------------
/**
 * @brief Readies an empty page, on storage of its own.
 *
 * @param[out] _page  the page.
 * @return true, or false where the first allocation failed.
 */
bool
d_parse_man_page_init(
    struct dj_parse_man_page* _page
);

/**
 * @brief Frees what a page holds.
 *
 * @param[in,out] _page  the page, empty after.
 */
void
d_parse_man_page_release(
    struct dj_parse_man_page* _page
);

/**
 * @brief Builds a page from a description and its prose: NAME, SYNOPSIS, the
 *        option and command lists, ENVIRONMENT, EXIT STATUS and SEE ALSO
 *        from the description, every section's text from the prose, each
 *        code span read and checked as the options say.
 *
 * @param[in,out] _page     an empty page.
 * @param[in]     _help     the description.
 * @param[in]     _prose    the prose, CommonMark; NULL for none.
 * @param[in]     _options  the run's choices; NULL for the defaults.
 * @param[in,out] _sink     where its diagnostics go; may be NULL.
 * @return true where the page is whole and nothing was refused.
 */
bool
d_parse_man_page_from_help(
    struct dj_parse_man_page*          _page,
    const struct dj_parse_man_help*    _help,
    const struct dj_source*            _prose,
    const struct dj_parse_man_options* _options,
    struct dj_parse_diag_sink*         _sink
);

/**
 * @brief Builds a page from a hand-written mdoc page, keeping its text, which
 *        is its mdoc output.
 *
 * @param[in,out] _page     an empty page.
 * @param[in]     _source   the page, mdoc(7).
 * @param[in]     _options  the run's choices; NULL for the defaults.
 * @param[in,out] _sink     where its diagnostics go; may be NULL.
 * @return true where the page was read whole.
 */
bool
d_parse_man_page_from_mdoc(
    struct dj_parse_man_page*          _page,
    const struct dj_source*            _source,
    const struct dj_parse_man_options* _options,
    struct dj_parse_diag_sink*         _sink
);

// 3.3    Walking
//------------------------------------------------------------------------------
/**
 * @brief The page's node: the root.
 *
 * @param[in] _page  the page.
 * @return its index, or D_PARSE_MAN_NO_NODE for an empty page.
 */
uint32_t
d_parse_man_page_root(
    const struct dj_parse_man_page* _page
);

/**
 * @brief A node by its index.
 *
 * @param[in] _page   the page.
 * @param[in] _index  the node's index.
 * @return the node, or NULL for an index that names none.
 */
const struct dj_parse_man_page_node*
d_parse_man_page_node(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index
);

/**
 * @brief A node's text, NUL-terminated.
 *
 * @param[in]  _page   the page.
 * @param[in]  _index  the node.
 * @param[out] _size   its bytes; may be NULL.
 * @return the text; "" for a node with none, NULL for no such node.
 */
const char*
d_parse_man_page_text(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index,
    uint32_t*                       _size
);

/**
 * @brief A node's info, NUL-terminated.
 *
 * @param[in]  _page   the page.
 * @param[in]  _index  the node.
 * @param[out] _size   its bytes; may be NULL.
 * @return the info; "" for a node with none, NULL for no such node.
 */
const char*
d_parse_man_page_info(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index,
    uint32_t*                       _size
);

// 3.4    Writing
//------------------------------------------------------------------------------
/**
 * @brief Writes a page.
 *
 * @param[in] _page    the page, built whole.
 * @param[in] _format  what it is written as.
 * @param[in] _out     where the bytes go.
 * @param[in] _ctx     handed to _out.
 * @return true where every byte was taken.
 */
bool
d_parse_man_write(
    const struct dj_parse_man_page* _page,
    enum dj_parse_man_format        _format,
    dj_parse_man_out                _out,
    void*                           _ctx
);

#endif  // D_INTERNAL_PARSE_MAN

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_MAN_H
