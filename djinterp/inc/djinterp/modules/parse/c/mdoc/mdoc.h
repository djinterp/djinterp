/*******************************************************************************
* djinterp [parse.mdoc]                                                   mdoc.h
*
* A reader of mdoc(7), the semantic markup of manual pages, over roff(7)'s
* language syntax: a page read as the events its document is made of, one at
* a time, each with its span.
*   THE EVENTS. A page is read with d_parse_mdoc_next, which gives the next
* event: a node entered, a node left, or a node with nothing inside it; then
* the end of the page, or an error. The nodes are mdoc(7)'s own, as its MACRO
* SYNTAX section describes them: a block macro (.Sh, .Bl, .It, .Aq, .Ao, ...)
* is a BLOCK holding its HEAD, its BODY and, for .Ec, its TAIL; a column
* list's item holds a CELL for each column; an in-line macro (.Fl, .Ar, .Xr,
* ...) is an ELEMENT holding its words; a macro's flags (-width, -compact,
* ...) are ARGUMENTs, each holding its values. A word, and a text line, is
* TEXT. A macro called from another macro's line is a node in its place, so
* `.Op Fl a Ar file` is a block whose body holds two elements.
*   THE WHOLE PAGE FIRST. Whether a block ends, and where, depends on lines
* after it, so the first call reads the page through to its end; the events
* then walk what it read. Every input is a page: what mdoc(7) or roff(7) does
* not allow is reported as a caveat and read as their reference reader,
* mandoc(1), reads it. The errors are the reader's limits (nesting, size,
* storage).
*   BLOCKS BADLY NESTED. Where a block ends while a block inside it is still
* open (.Ao a Bo b Ac c Bc, a list's .El inside an item's display, .Bc inside
* an .Op's line), the reader keeps both scopes as mandoc does: the inner
* block, flagged BROKEN, stays open to its own end; an END node, where the
* outer block's end stands, marks where the outer block's content ends; and
* the outer block, with what lies between, closes when the inner one does. So
* events always nest: .Ao a Bo b Ac c Bc is a block Ao whose body holds a,
* then a block Bo whose body holds b, the END of Ac, and c.
*   ROFF. Comments, escapes, quoting and line continuation are read as roff(7)
* gives them. A roff request is an ELEMENT with D_PARSE_MDOC_MACRO_ROFF, its
* name as its text and its words inside it; the reader interprets none but
* .ds, .ds1, .as, .as1, .rm and .rn, whose strings \* names, and .ig and the
* macro definitions (.de, .am and their kin), whose bodies it passes over.
* Conditionals (.if, .ie, .el), tbl(7) and eqn(7) it reports and passes
* over.
*   STORAGE. The reader keeps the page's nodes and the text it decodes in
* storage of its own: chunks from the heap where D_CFG_PARSE_MDOC_HEAP allows,
* or a buffer the caller gives (d_parse_mdoc_reader_storage), which a build
* without the heap needs. What an event points to stays valid until the
* reader is released.
*   EVERYTHING HAS A SPAN. Each event carries the bytes' offset and length of
* its node, and the line and column it begins at, lines from 1, columns from 1
* counted in code points. An entering and a leaving event carry the same span,
* the whole node's: a block's runs from its macro to its closing macro's last
* byte, a word's covers its quotes. A byte-order mark at the start is passed
* over, and counts no column.
*   TEXT IS DECODED. A TEXT's text is UTF-8: special characters (\(em,
* \[uXXXX], \N'n', ...) and strings (\*q, \*(Ba, a page's own) are given as
* the characters they stand for, \e as a backslash, and a quoted word's ""
* as one quote. Escapes that print nothing (\&, \|, \c, ...) are dropped, as
* are font changes (\fB, \fP, ...), each such text flagged; a word's source,
* as written, is its span. Bytes that are not UTF-8, and U+0000, stand as
* U+FFFD, each reported.
*
* HOW TO USE
* ----------
*   Initialize a source over the page (d_source_init), then a reader over the
* source, with a sink for its diagnostics or NULL (d_parse_mdoc_reader_init).
* Call d_parse_mdoc_next until it gives D_PARSE_MDOC_EVENT_END or _ERROR, then
* release the reader (d_parse_mdoc_reader_release). For a tree, give the
* reader to d_parse_mdoc_tree_read (mdoc_tree.h).
*
* OPTIONS
* -------
*   D_PARSE_MDOC_OPT_COMMENTS gives each comment as a COMMENT event; without it
* comments are passed over. Storage the caller gives
* (d_parse_mdoc_reader_storage), and a lower limit on nesting
* (d_parse_mdoc_reader_depth).
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_MDOC_HEAP, whether the reader may take storage from the heap;
* D_CFG_PARSE_MDOC_DEPTH_MAX, the deepest a page may nest;
* d_parse_mdoc_reader_depth lowers it for one reader. 256 by default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/mdoc/mdoc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Diagnostic codes
         1.  dj_parse_mdoc_diag
         2.  D_PARSE_MDOC_CODES
    2.  Nodes and events
         1.  dj_parse_mdoc_node
         2.  dj_parse_mdoc_event_kind
         3.  Event flags
    3.  Macros and arguments
         1.  dj_parse_mdoc_macro
         2.  dj_parse_mdoc_argument
         3.  dj_parse_mdoc_class
         4.  Macro traits
    4.  Options
2.  TYPES
    -----
    1.  dj_parse_mdoc_event
    2.  dj_parse_mdoc_reader
3.  OPERATIONS
    ----------
    1.  The reader
    2.  Macros
    3.  Names
*/

#ifndef DJINTERP_C_PARSE_MDOC_H
#define DJINTERP_C_PARSE_MDOC_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_CFG_PARSE_MDOC_DEPTH_MAX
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
// dj_parse_mdoc_diag
//   enum: the conditions D_PARSE_DIAG_DOMAIN_MDOC reports. Append-only, as
// every domain's codes are; a code means something only beside its domain.
// Only TOO_DEEP, TOO_LARGE and STORAGE stop the reader; each other is a
// caveat or a note on a page read through.
enum dj_parse_mdoc_diag
{
    D_PARSE_MDOC_DIAG_UTF8        = 0,   // bytes that are not UTF-8
    D_PARSE_MDOC_DIAG_NUL         = 1,   // U+0000, read as U+FFFD
    D_PARSE_MDOC_DIAG_TOO_DEEP    = 2,   // past the nesting limit
    D_PARSE_MDOC_DIAG_TOO_LARGE   = 3,   // a page past 4 GiB
    D_PARSE_MDOC_DIAG_STORAGE     = 4,   // the reader's storage is full
    D_PARSE_MDOC_DIAG_UNKNOWN     = 5,   // a macro no language knows
    D_PARSE_MDOC_DIAG_ESCAPE      = 6,   // an escape roff does not have
    D_PARSE_MDOC_DIAG_UNSUPPORTED = 7,   // roff the reader does not run
    D_PARSE_MDOC_DIAG_STRAY       = 8,   // a closing macro, nothing open
    D_PARSE_MDOC_DIAG_UNCLOSED    = 9,   // an explicit block never closed
    D_PARSE_MDOC_DIAG_BROKEN      = 10,  // a block ended, one inside it open
    D_PARSE_MDOC_DIAG_MISPLACED   = 11,  // a macro where it cannot stand
    D_PARSE_MDOC_DIAG_DEFAULTED   = 12,  // a required argument missing
    D_PARSE_MDOC_DIAG_IGNORED     = 13,  // words a macro does not take
    D_PARSE_MDOC_DIAG_QUOTE       = 14,  // a quote never closed
    D_PARSE_MDOC_DIAG_BLANK       = 15,  // a blank line, read as .sp
    D_PARSE_MDOC_DIAG_UNDEFINED   = 16,  // a string the page never defined
    D_PARSE_MDOC_DIAG_OUTSIDE     = 17,  // a list's content outside its items
    D_PARSE_MDOC_DIAG_OPENED      = 18,  // note: where a block opened
    D_PARSE_MDOC_DIAG_EMPTY       = 19   // a macro of words given none
};

// 1.1.2
// D_PARSE_MDOC_CODES
//   x-macro: parse.mdoc's code table, one row per code above, in the log's form
// (log.h section 2.4), as commonmark.h's D_PARSE_COMMONMARK_CODES is for
// parse.commonmark. A row is X(m, number, name, class, grade, template, facts):
// the module's token, as the table is given it; the code's value; its name
// under parse.mdoc; its class in the shared vocabulary and its grade, as
// tokens; the template its message is written from; and the facts that template
// may name. Every record carries its span besides.
//   The facts: `limit`, the nesting limit; `what`, the storage that is full,
// or what a macro lacks or does not take; `name`, a macro's name as written;
// `escape`, an escape as written; `effect`, what the reader does instead;
// `end`, what closed a block; `inner`, the outermost block left open inside
// one that ended, whose end that one waits for; `where`, where a macro stood;
// `taken`, the default the reader takes; for UNDEFINED, `name` is the string's
// name. OPENED is a note, over the line of the macro that opened a block,
// `name` that block's: it follows UNCLOSED and BROKEN. UNCLOSED at the page's
// end is flagged D_PARSE_DIAG_FLAG_INCOMPLETE, since more text may close the
// block. The table needs no header: it is text until expanded. mdoc.c holds
// each row's name and number to the enum at compile time.
#define D_PARSE_MDOC_CODES(X, m)                                                                                                                         \
    X(m, 0,  utf8,        FORMAT_MALFORMED,      CAVEAT,   "the bytes here are not UTF-8; U+FFFD stands in their place", ())                             \
    X(m, 1,  nul,         VALUE_RANGE,           CAVEAT,   "the page holds U+0000, which U+FFFD replaces", ())                                           \
    X(m, 2,  too_deep,    QUANTITY_DEPTH,        REJECTED, "the page nests deeper than {limit}", (limit))                                                \
    X(m, 3,  too_large,   QUANTITY_SIZE,         REJECTED, "the page is larger than the 4 GiB a span can reach", ())                                     \
    X(m, 4,  storage,     RESOURCE_BUDGET,       FAILED,   "the reader's storage for {what} is full", (what))                                            \
    X(m, 5,  unknown,     LOOKUP_NOT_FOUND,      CAVEAT,   "{name} is neither an mdoc macro nor a roff request; its line is kept as an element", (name)) \
    X(m, 6,  escape,      FORMAT_MALFORMED,      CAVEAT,   "{escape} is no escape roff has; U+FFFD stands in its place", (escape))                       \
    X(m, 7,  unsupported, OPERATION_UNSUPPORTED, CAVEAT,   "{name} is not interpreted: {effect}", (name, effect))                                        \
    X(m, 8,  stray,       SYNTAX_UNBALANCED,     CAVEAT,   "{name} closes no open block; it is dropped", (name))                                         \
    X(m, 9,  unclosed,    SYNTAX_UNBALANCED,     CAVEAT,   "{name} is not closed before {end}", (name, end))                                             \
    X(m, 10, broken,      SYNTAX_UNBALANCED,     CAVEAT,   "{name} ends its block while {inner} inside it is open; it ends with {inner}", (name, inner)) \
    X(m, 11, misplaced,   CONSTRAINT_VIOLATED,   CAVEAT,   "{name} cannot stand {where}; its line is dropped", (name, where))                            \
    X(m, 12, defaulted,   SYNTAX_MISSING,        CAVEAT,   "{name} has no {what}; {taken} is taken", (name, what, taken))                                \
    X(m, 13, ignored,     CONSTRAINT_VIOLATED,   CAVEAT,   "{name} takes no {what}; they are kept as read", (name, what))                                \
    X(m, 14, quote,       SYNTAX_UNBALANCED,     CAVEAT,   "a quoted argument runs to the end of its line", ())                                          \
    X(m, 15, blank,       CONSTRAINT_VIOLATED,   NOTE,     "a blank line outside a literal context reads as .sp", ())                                    \
    X(m, 16, undefined,   LOOKUP_NOT_FOUND,      CAVEAT,   "the string {name} is not defined; it reads as empty", (name))                                \
    X(m, 17, outside,     CONSTRAINT_VIOLATED,   CAVEAT,   "{name} stands in a list outside its items; it is kept there", (name))                        \
    X(m, 18, opened,      SYNTAX_UNBALANCED,     NOTE,     "{name} opens here", (name))                                                                  \
    X(m, 19, empty,       SYNTAX_MISSING,        CAVEAT,   "{name} takes at least one word and has none; it is kept", (name))

// 1.2    Nodes and events
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_mdoc_node
//   enum: what a node is, as mdoc(7)'s MACRO SYNTAX has it. A BLOCK is a
// block macro's whole; its HEAD holds what its line gives it where its class
// has one (.Sh's title, .It's head in a tag list, .Bf's font, .Fo's name,
// .Eo's opening delimiter), its BODY the rest, and its TAIL .Ec's closing
// delimiter. A column list's .It holds, in its BODY, a CELL for each column,
// begun by .Ta or a tab. An ELEMENT is an in-line macro or a roff request; an
// ARGUMENT, a macro's flag; TEXT, a word or a text line; a COMMENT, a
// comment, under D_PARSE_MDOC_OPT_COMMENTS alone. An END marks where a
// block's content ends inside a block it broke, its macro the one that ended
// it (.Ac, .El, or a partial-implicit block's own, such as .Op, at its
// line's end); for .Ec it holds the closing delimiter its TAIL would.
enum dj_parse_mdoc_node
{
    D_PARSE_MDOC_NODE_NONE     = 0,
    D_PARSE_MDOC_NODE_DOCUMENT = 1,
    D_PARSE_MDOC_NODE_BLOCK    = 2,
    D_PARSE_MDOC_NODE_HEAD     = 3,
    D_PARSE_MDOC_NODE_BODY     = 4,
    D_PARSE_MDOC_NODE_TAIL     = 5,
    D_PARSE_MDOC_NODE_CELL     = 6,
    D_PARSE_MDOC_NODE_ELEMENT  = 7,
    D_PARSE_MDOC_NODE_ARGUMENT = 8,
    D_PARSE_MDOC_NODE_TEXT     = 9,
    D_PARSE_MDOC_NODE_COMMENT  = 10,
    D_PARSE_MDOC_NODE_END      = 11
};

// 1.2.2
// dj_parse_mdoc_event_kind
//   enum: what an event is. ENTER and EXIT come in pairs around a node's
// children: the document, a block, a head, a body, a tail, a cell, an
// element, an argument and an end, each even with no children. LEAF is a
// node that has none
// by its kind: text and a comment. END comes once, after the document's
// EXIT; ERROR comes once an error is reported, and at every call after.
enum dj_parse_mdoc_event_kind
{
    D_PARSE_MDOC_EVENT_NONE  = 0,  // nothing read yet
    D_PARSE_MDOC_EVENT_ENTER = 1,  // a node, before its children
    D_PARSE_MDOC_EVENT_EXIT  = 2,  // the same node, after them
    D_PARSE_MDOC_EVENT_LEAF  = 3,  // a node with no children
    D_PARSE_MDOC_EVENT_END   = 4,  // the page is read
    D_PARSE_MDOC_EVENT_ERROR = 5   // a limit stopped the reader
};

// 1.2.3
// Event flags
//   constant: what more an event's node is. LINE: it begins its input line,
// a line's macro or a text line, where a macro called from a line does not.
// NOSPACE: no space comes before it, after .Ns, .Pf or .Ap, after \c, after an
// opening delimiter, before a closing one, and under .Sm off. The three DELIM
// flags: a word that is one delimiter, as mdoc(7)'s Delimiters has them,
// quoted or not. EOS: a word or a text line that ends a sentence, as roff(7)'s
// Sentence Spacing has it. QUOTED: a word that was quoted. DECODED: a text
// whose bytes differ from its source's; FONT: one whose source held a font
// change; REPLACED: one in which U+FFFD stands for what could not be read.
// IMPLIED: a node the page does not write but mdoc(7) reads into it, an .It a
// legacy column list implies, the .sp a blank line stands for. UNCLOSED: an
// explicit block its closing macro never closed; BROKEN: a block that stayed
// open past the end of a block around it. LITERAL: a text line in a literal
// display or after .nf, its spaces as written. TAB: a cell a tab began, not
// .Ta.
// D_PARSE_MDOC_FLAG_LINE
//   constant: the node begins its input line.
#define D_PARSE_MDOC_FLAG_LINE          0x00000001u
// D_PARSE_MDOC_FLAG_NOSPACE
//   constant: no space comes before the node.
#define D_PARSE_MDOC_FLAG_NOSPACE       0x00000002u
// D_PARSE_MDOC_FLAG_DELIM_OPEN
//   constant: a word that is an opening delimiter, ( or [.
#define D_PARSE_MDOC_FLAG_DELIM_OPEN    0x00000004u
// D_PARSE_MDOC_FLAG_DELIM_CLOSE
//   constant: a word that is a closing delimiter, . , : ; ) ] ? or !.
#define D_PARSE_MDOC_FLAG_DELIM_CLOSE   0x00000008u
// D_PARSE_MDOC_FLAG_DELIM_MIDDLE
//   constant: a word that is the middle delimiter, | or \*(Ba.
#define D_PARSE_MDOC_FLAG_DELIM_MIDDLE  0x00000010u
// D_PARSE_MDOC_FLAG_EOS
//   constant: a word or a text line that ends a sentence.
#define D_PARSE_MDOC_FLAG_EOS           0x00000020u
// D_PARSE_MDOC_FLAG_QUOTED
//   constant: a word written in double quotes.
#define D_PARSE_MDOC_FLAG_QUOTED        0x00000040u
// D_PARSE_MDOC_FLAG_DECODED
//   constant: text whose bytes differ from its source's.
#define D_PARSE_MDOC_FLAG_DECODED       0x00000080u
// D_PARSE_MDOC_FLAG_FONT
//   constant: text whose source held a font change, dropped from it.
#define D_PARSE_MDOC_FLAG_FONT          0x00000100u
// D_PARSE_MDOC_FLAG_REPLACED
//   constant: text in which U+FFFD stands for what could not be read.
#define D_PARSE_MDOC_FLAG_REPLACED      0x00000200u
// D_PARSE_MDOC_FLAG_IMPLIED
//   constant: a node mdoc(7) reads into the page, which it does not write.
#define D_PARSE_MDOC_FLAG_IMPLIED       0x00000400u
// D_PARSE_MDOC_FLAG_UNCLOSED
//   constant: an explicit block its closing macro never closed.
#define D_PARSE_MDOC_FLAG_UNCLOSED      0x00000800u
// D_PARSE_MDOC_FLAG_BROKEN
//   constant: a block open past the end of a block around it.
#define D_PARSE_MDOC_FLAG_BROKEN        0x00001000u
// D_PARSE_MDOC_FLAG_LITERAL
//   constant: a text line in a literal context, its spaces as written.
#define D_PARSE_MDOC_FLAG_LITERAL       0x00002000u
// D_PARSE_MDOC_FLAG_TAB
//   constant: a column list's cell begun by a tab.
#define D_PARSE_MDOC_FLAG_TAB           0x00004000u

// 1.3    Macros and arguments
//------------------------------------------------------------------------------
// 1.3.1
// dj_parse_mdoc_macro
//   enum: a node's macro: each of mdoc(7)'s, in the byte order of their
// names; ROFF for every roff(7) request, its name the event's text; UNKNOWN
// for any other name, also the event's text. d_parse_mdoc_macro_name gives a
// macro's name back. Append-only after D_PARSE_MDOC_MACRO_XR.
enum dj_parse_mdoc_macro
{
    D_PARSE_MDOC_MACRO_NONE      = 0,    // none: the document, text
    D_PARSE_MDOC_MACRO_ROFF      = 1,    // a roff(7) request
    D_PARSE_MDOC_MACRO_UNKNOWN   = 2,    // a name no language knows
    D_PARSE_MDOC_MACRO_PERCENT_A = 3,    // %A
    D_PARSE_MDOC_MACRO_PERCENT_B = 4,    // %B
    D_PARSE_MDOC_MACRO_PERCENT_C = 5,    // %C
    D_PARSE_MDOC_MACRO_PERCENT_D = 6,    // %D
    D_PARSE_MDOC_MACRO_PERCENT_I = 7,    // %I
    D_PARSE_MDOC_MACRO_PERCENT_J = 8,    // %J
    D_PARSE_MDOC_MACRO_PERCENT_N = 9,    // %N
    D_PARSE_MDOC_MACRO_PERCENT_O = 10,   // %O
    D_PARSE_MDOC_MACRO_PERCENT_P = 11,   // %P
    D_PARSE_MDOC_MACRO_PERCENT_Q = 12,   // %Q
    D_PARSE_MDOC_MACRO_PERCENT_R = 13,   // %R
    D_PARSE_MDOC_MACRO_PERCENT_T = 14,   // %T
    D_PARSE_MDOC_MACRO_PERCENT_U = 15,   // %U
    D_PARSE_MDOC_MACRO_PERCENT_V = 16,   // %V
    D_PARSE_MDOC_MACRO_AC        = 17,   // Ac
    D_PARSE_MDOC_MACRO_AD        = 18,   // Ad
    D_PARSE_MDOC_MACRO_AN        = 19,   // An
    D_PARSE_MDOC_MACRO_AO        = 20,   // Ao
    D_PARSE_MDOC_MACRO_AP        = 21,   // Ap
    D_PARSE_MDOC_MACRO_AQ        = 22,   // Aq
    D_PARSE_MDOC_MACRO_AR        = 23,   // Ar
    D_PARSE_MDOC_MACRO_AT        = 24,   // At
    D_PARSE_MDOC_MACRO_BC        = 25,   // Bc
    D_PARSE_MDOC_MACRO_BD        = 26,   // Bd
    D_PARSE_MDOC_MACRO_BF        = 27,   // Bf
    D_PARSE_MDOC_MACRO_BK        = 28,   // Bk
    D_PARSE_MDOC_MACRO_BL        = 29,   // Bl
    D_PARSE_MDOC_MACRO_BO        = 30,   // Bo
    D_PARSE_MDOC_MACRO_BQ        = 31,   // Bq
    D_PARSE_MDOC_MACRO_BRC       = 32,   // Brc
    D_PARSE_MDOC_MACRO_BRO       = 33,   // Bro
    D_PARSE_MDOC_MACRO_BRQ       = 34,   // Brq
    D_PARSE_MDOC_MACRO_BSX       = 35,   // Bsx
    D_PARSE_MDOC_MACRO_BT        = 36,   // Bt
    D_PARSE_MDOC_MACRO_BX        = 37,   // Bx
    D_PARSE_MDOC_MACRO_CD        = 38,   // Cd
    D_PARSE_MDOC_MACRO_CM        = 39,   // Cm
    D_PARSE_MDOC_MACRO_D1        = 40,   // D1
    D_PARSE_MDOC_MACRO_DB        = 41,   // Db
    D_PARSE_MDOC_MACRO_DC        = 42,   // Dc
    D_PARSE_MDOC_MACRO_DD        = 43,   // Dd
    D_PARSE_MDOC_MACRO_DL        = 44,   // Dl
    D_PARSE_MDOC_MACRO_DO        = 45,   // Do
    D_PARSE_MDOC_MACRO_DQ        = 46,   // Dq
    D_PARSE_MDOC_MACRO_DT        = 47,   // Dt
    D_PARSE_MDOC_MACRO_DV        = 48,   // Dv
    D_PARSE_MDOC_MACRO_DX        = 49,   // Dx
    D_PARSE_MDOC_MACRO_EC        = 50,   // Ec
    D_PARSE_MDOC_MACRO_ED        = 51,   // Ed
    D_PARSE_MDOC_MACRO_EF        = 52,   // Ef
    D_PARSE_MDOC_MACRO_EK        = 53,   // Ek
    D_PARSE_MDOC_MACRO_EL        = 54,   // El
    D_PARSE_MDOC_MACRO_EM        = 55,   // Em
    D_PARSE_MDOC_MACRO_EN        = 56,   // En
    D_PARSE_MDOC_MACRO_EO        = 57,   // Eo
    D_PARSE_MDOC_MACRO_ER        = 58,   // Er
    D_PARSE_MDOC_MACRO_ES        = 59,   // Es
    D_PARSE_MDOC_MACRO_EV        = 60,   // Ev
    D_PARSE_MDOC_MACRO_EX        = 61,   // Ex
    D_PARSE_MDOC_MACRO_FA        = 62,   // Fa
    D_PARSE_MDOC_MACRO_FC        = 63,   // Fc
    D_PARSE_MDOC_MACRO_FD        = 64,   // Fd
    D_PARSE_MDOC_MACRO_FL        = 65,   // Fl
    D_PARSE_MDOC_MACRO_FN        = 66,   // Fn
    D_PARSE_MDOC_MACRO_FO        = 67,   // Fo
    D_PARSE_MDOC_MACRO_FR        = 68,   // Fr
    D_PARSE_MDOC_MACRO_FT        = 69,   // Ft
    D_PARSE_MDOC_MACRO_FX        = 70,   // Fx
    D_PARSE_MDOC_MACRO_HF        = 71,   // Hf
    D_PARSE_MDOC_MACRO_IC        = 72,   // Ic
    D_PARSE_MDOC_MACRO_IN        = 73,   // In
    D_PARSE_MDOC_MACRO_IT        = 74,   // It
    D_PARSE_MDOC_MACRO_LB        = 75,   // Lb
    D_PARSE_MDOC_MACRO_LI        = 76,   // Li
    D_PARSE_MDOC_MACRO_LK        = 77,   // Lk
    D_PARSE_MDOC_MACRO_LP        = 78,   // Lp
    D_PARSE_MDOC_MACRO_MS        = 79,   // Ms
    D_PARSE_MDOC_MACRO_MT        = 80,   // Mt
    D_PARSE_MDOC_MACRO_ND        = 81,   // Nd
    D_PARSE_MDOC_MACRO_NM        = 82,   // Nm
    D_PARSE_MDOC_MACRO_NO        = 83,   // No
    D_PARSE_MDOC_MACRO_NS        = 84,   // Ns
    D_PARSE_MDOC_MACRO_NX        = 85,   // Nx
    D_PARSE_MDOC_MACRO_OC        = 86,   // Oc
    D_PARSE_MDOC_MACRO_OO        = 87,   // Oo
    D_PARSE_MDOC_MACRO_OP        = 88,   // Op
    D_PARSE_MDOC_MACRO_OS        = 89,   // Os
    D_PARSE_MDOC_MACRO_OT        = 90,   // Ot
    D_PARSE_MDOC_MACRO_OX        = 91,   // Ox
    D_PARSE_MDOC_MACRO_PA        = 92,   // Pa
    D_PARSE_MDOC_MACRO_PC        = 93,   // Pc
    D_PARSE_MDOC_MACRO_PF        = 94,   // Pf
    D_PARSE_MDOC_MACRO_PO        = 95,   // Po
    D_PARSE_MDOC_MACRO_PP        = 96,   // Pp
    D_PARSE_MDOC_MACRO_PQ        = 97,   // Pq
    D_PARSE_MDOC_MACRO_QC        = 98,   // Qc
    D_PARSE_MDOC_MACRO_QL        = 99,   // Ql
    D_PARSE_MDOC_MACRO_QO        = 100,  // Qo
    D_PARSE_MDOC_MACRO_QQ        = 101,  // Qq
    D_PARSE_MDOC_MACRO_RE        = 102,  // Re
    D_PARSE_MDOC_MACRO_RS        = 103,  // Rs
    D_PARSE_MDOC_MACRO_RV        = 104,  // Rv
    D_PARSE_MDOC_MACRO_SC        = 105,  // Sc
    D_PARSE_MDOC_MACRO_SH        = 106,  // Sh
    D_PARSE_MDOC_MACRO_SM        = 107,  // Sm
    D_PARSE_MDOC_MACRO_SO        = 108,  // So
    D_PARSE_MDOC_MACRO_SQ        = 109,  // Sq
    D_PARSE_MDOC_MACRO_SS        = 110,  // Ss
    D_PARSE_MDOC_MACRO_ST        = 111,  // St
    D_PARSE_MDOC_MACRO_SX        = 112,  // Sx
    D_PARSE_MDOC_MACRO_SY        = 113,  // Sy
    D_PARSE_MDOC_MACRO_TA        = 114,  // Ta
    D_PARSE_MDOC_MACRO_TG        = 115,  // Tg
    D_PARSE_MDOC_MACRO_TN        = 116,  // Tn
    D_PARSE_MDOC_MACRO_UD        = 117,  // Ud
    D_PARSE_MDOC_MACRO_UX        = 118,  // Ux
    D_PARSE_MDOC_MACRO_VA        = 119,  // Va
    D_PARSE_MDOC_MACRO_VT        = 120,  // Vt
    D_PARSE_MDOC_MACRO_XC        = 121,  // Xc
    D_PARSE_MDOC_MACRO_XO        = 122,  // Xo
    D_PARSE_MDOC_MACRO_XR        = 123   // Xr
};

// D_PARSE_MDOC_MACRO_COUNT
//   constant: one past the last macro.
#define D_PARSE_MDOC_MACRO_COUNT  124u

// 1.3.2
// dj_parse_mdoc_argument
//   enum: an ARGUMENT's flag, the macro's word after its hyphen: .An's split
// and nosplit; .Bd's display types, offset and compact; .Bf's fonts; .Bk's
// words; .Bl's list types, width, offset and compact; .Ex's and .Rv's std.
// -offset and -width take one value, -column the words up to the next flag,
// the others none.
enum dj_parse_mdoc_argument
{
    D_PARSE_MDOC_ARG_NONE     = 0,
    D_PARSE_MDOC_ARG_BULLET   = 1,
    D_PARSE_MDOC_ARG_CENTERED = 2,
    D_PARSE_MDOC_ARG_COLUMN   = 3,
    D_PARSE_MDOC_ARG_COMPACT  = 4,
    D_PARSE_MDOC_ARG_DASH     = 5,
    D_PARSE_MDOC_ARG_DIAG     = 6,
    D_PARSE_MDOC_ARG_EMPHASIS = 7,
    D_PARSE_MDOC_ARG_ENUM     = 8,
    D_PARSE_MDOC_ARG_FILLED   = 9,
    D_PARSE_MDOC_ARG_HANG     = 10,
    D_PARSE_MDOC_ARG_HYPHEN   = 11,
    D_PARSE_MDOC_ARG_INSET    = 12,
    D_PARSE_MDOC_ARG_ITEM     = 13,
    D_PARSE_MDOC_ARG_LITERAL  = 14,
    D_PARSE_MDOC_ARG_NOSPLIT  = 15,
    D_PARSE_MDOC_ARG_OFFSET   = 16,
    D_PARSE_MDOC_ARG_OHANG    = 17,
    D_PARSE_MDOC_ARG_RAGGED   = 18,
    D_PARSE_MDOC_ARG_SPLIT    = 19,
    D_PARSE_MDOC_ARG_STD      = 20,
    D_PARSE_MDOC_ARG_SYMBOLIC = 21,
    D_PARSE_MDOC_ARG_TAG      = 22,
    D_PARSE_MDOC_ARG_UNFILLED = 23,
    D_PARSE_MDOC_ARG_WIDTH    = 24,
    D_PARSE_MDOC_ARG_WORDS    = 25
};

// 1.3.3
// dj_parse_mdoc_class
//   enum: a macro's class, as mdoc(7)'s MACRO SYNTAX gives it, which decides
// its nodes: a FULL_EXPLICIT or PARTIAL_EXPLICIT block ends at its closing
// macro, a FULL_IMPLICIT one at the next macro that ends it, a
// PARTIAL_IMPLICIT one at the end of its line; an IN_LINE macro is an
// element; .Ta is SPECIAL; a CLOSE macro ends an explicit block. .Nm and .Vt
// are IN_LINE but begin a block where they begin a SYNOPSIS line. A roff
// request is IN_LINE.
enum dj_parse_mdoc_class
{
    D_PARSE_MDOC_CLASS_NONE             = 0,
    D_PARSE_MDOC_CLASS_FULL_EXPLICIT    = 1,
    D_PARSE_MDOC_CLASS_FULL_IMPLICIT    = 2,
    D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT = 3,
    D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT = 4,
    D_PARSE_MDOC_CLASS_SPECIAL          = 5,
    D_PARSE_MDOC_CLASS_IN_LINE          = 6,
    D_PARSE_MDOC_CLASS_CLOSE            = 7
};

// 1.3.4
// Macro traits
//   constant: what d_parse_mdoc_macro_traits gives beside a macro's class,
// in its low byte. CALLABLE: the macro may be called from another macro's
// line; PARSED: its own line may call others, as mdoc(7)'s tables have them.
// D_PARSE_MDOC_TRAIT_CLASS
//   constant: the bits that hold the class, enum dj_parse_mdoc_class.
#define D_PARSE_MDOC_TRAIT_CLASS     0x000000FFu
// D_PARSE_MDOC_TRAIT_CALLABLE
//   constant: the macro may be called from another macro's line.
#define D_PARSE_MDOC_TRAIT_CALLABLE  0x00000100u
// D_PARSE_MDOC_TRAIT_PARSED
//   constant: the macro's line may call other macros.
#define D_PARSE_MDOC_TRAIT_PARSED    0x00000200u

// 1.4    Options
//------------------------------------------------------------------------------
// D_PARSE_MDOC_OPT_NONE
//   constant: no reader option.
#define D_PARSE_MDOC_OPT_NONE      0x0000u
// D_PARSE_MDOC_OPT_COMMENTS
//   constant: give each comment as a COMMENT event.
#define D_PARSE_MDOC_OPT_COMMENTS  0x0001u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_parse_mdoc_event
//------------------------------------------------------------------------------
// dj_parse_mdoc_event
//   struct: one event. `depth` is how many nodes are open around it, 0 for
// the document. `macro`: a BLOCK's, HEAD's, BODY's, TAIL's, CELL's, ELEMENT's
// and ARGUMENT's macro, D_PARSE_MDOC_MACRO_NONE for the rest. `argument`: an
// ARGUMENT's flag. `text` and `size`: a TEXT's text, decoded; a COMMENT's,
// as written; a node's macro name as written for the others but the document
// (.Sh's "Sh", a request's "br", an unknown "Xy") and an ARGUMENT's flag
// ("width"). NULL and 0 where a node has none.
struct dj_parse_mdoc_event
{
    uint8_t              kind;       // enum dj_parse_mdoc_event_kind
    uint8_t              node;       // enum dj_parse_mdoc_node
    uint8_t              argument;   // enum dj_parse_mdoc_argument
    uint8_t              reserved;   // 0
    uint16_t             macro;      // enum dj_parse_mdoc_macro
    uint16_t             reserved2;  // 0
    uint32_t             flags;      // D_PARSE_MDOC_FLAG_*
    uint32_t             depth;
    struct dj_parse_span span;
    const char*          text;
    uint32_t             size;
};

// 2.2    dj_parse_mdoc_reader
//------------------------------------------------------------------------------
// dj_parse_mdoc_reader
//   struct: a reader: its source, its storage, the page's nodes once read,
// and where the events stand in them. Initialize it with
// d_parse_mdoc_reader_init and release it with d_parse_mdoc_reader_release;
// its members are the reader's own between calls. `errors` and `warnings`
// count what it reported, sink or no sink.
struct dj_parse_mdoc_reader
{
    const struct dj_source*    source;
    struct dj_parse_diag_sink* sink;
    void*                      chunks;           // storage chunks, newest first
    void*                      document;         // the document, once read
    void*                      strings;          // the page's own strings
    void*                      at;               // the node the events stand at
    void*                      buffer;           // storage the caller gave
    uint32_t                   buffer_capacity;
    uint32_t                   column_line;      // the last column counted:
    uint32_t                   column_offset;    // its line's start, its
    uint32_t                   column_value;     // offset, and the column
    uint32_t                   depth;
    uint32_t                   depth_max;
    uint32_t                   errors;
    uint32_t                   warnings;
    unsigned                   options;
    uint8_t                    state;
    uint8_t                    leaving;          // 1: next, leave `at`
    uint8_t                    reserved[2];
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
 * @param[in]  _source   the page, borrowed for as long as the reader reads.
 * @param[in]  _sink     where its diagnostics go; may be NULL.
 * @param[in]  _options  D_PARSE_MDOC_OPT_* bits.
 */
void
d_parse_mdoc_reader_init(
    struct dj_parse_mdoc_reader* _reader,
    const struct dj_source*      _source,
    struct dj_parse_diag_sink*   _sink,
    unsigned                     _options
);

/**
 * @brief Gives a reader the storage it keeps the page in, which it then uses
 *        alone, taking nothing from the heap.
 *
 * @note A page needs about four to eight times its size; a reader whose
 *       storage fills reports it and stops.
 *
 * @param[in,out] _reader    the reader, before its first event.
 * @param[in]     _buffer    the storage, borrowed until the reader is
 *                           released; NULL takes it away.
 * @param[in]     _capacity  its size in bytes.
 */
void
d_parse_mdoc_reader_storage(
    struct dj_parse_mdoc_reader* _reader,
    void*                        _buffer,
    uint32_t                     _capacity
);

/**
 * @brief Sets the deepest a page may nest for one reader.
 *
 * @note A limit above D_CFG_PARSE_MDOC_DEPTH_MAX, or 0, is the knob's.
 *
 * @param[in,out] _reader  the reader, before its first event.
 * @param[in]     _limit   the most nodes that may be open at once.
 */
void
d_parse_mdoc_reader_depth(
    struct dj_parse_mdoc_reader* _reader,
    uint32_t                     _limit
);

/**
 * @brief Reads the next event.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _event   the event; may be NULL to read past one.
 * @return the event's kind, enum dj_parse_mdoc_event_kind.
 */
int
d_parse_mdoc_next(
    struct dj_parse_mdoc_reader* _reader,
    struct dj_parse_mdoc_event*  _event
);

/**
 * @brief Gives back what a reader took from the heap; what its events pointed
 *        to is gone with it.
 *
 * @param[in,out] _reader  the reader; may be NULL.
 */
void
d_parse_mdoc_reader_release(
    struct dj_parse_mdoc_reader* _reader
);

// 3.2    Macros
//------------------------------------------------------------------------------
/**
 * @brief Finds an mdoc(7) macro by its name.
 *
 * @param[in] _name  the name, as a macro line writes it: "Sh", "%A", "D1".
 * @param[in] _size  its bytes.
 * @return the macro, enum dj_parse_mdoc_macro; D_PARSE_MDOC_MACRO_NONE for
 *         a name mdoc(7) does not have.
 */
int
d_parse_mdoc_macro_find(
    const char* _name,
    size_t      _size
);

/**
 * @brief A macro's class and traits, as mdoc(7)'s MACRO SYNTAX gives them.
 *
 * @param[in] _macro  the macro, enum dj_parse_mdoc_macro.
 * @return its class, enum dj_parse_mdoc_class, in the bits
 *         D_PARSE_MDOC_TRAIT_CLASS, with D_PARSE_MDOC_TRAIT_CALLABLE and
 *         D_PARSE_MDOC_TRAIT_PARSED as they apply; 0 for NONE and UNKNOWN,
 *         IN_LINE for ROFF.
 */
uint32_t
d_parse_mdoc_macro_traits(
    int _macro
);

// 3.3    Names
//------------------------------------------------------------------------------
/**
 * @brief A macro's name, as a macro line writes it.
 *
 * @param[in] _macro  the macro, enum dj_parse_mdoc_macro.
 * @return "%A", "Ac", ... "Xr"; "roff" for ROFF, "unknown" for UNKNOWN,
 *         "none" for anything else.
 */
const char*
d_parse_mdoc_macro_name(
    int _macro
);

/**
 * @brief A node's name.
 *
 * @param[in] _node  the node, enum dj_parse_mdoc_node.
 * @return "document", "block", ... "comment", "end"; "none" for anything
 *         else.
 */
const char*
d_parse_mdoc_node_name(
    int _node
);

/**
 * @brief An argument's name, as a macro line writes it after its hyphen.
 *
 * @param[in] _argument  the argument, enum dj_parse_mdoc_argument.
 * @return "bullet", "centered", ... "words"; "none" for anything else.
 */
const char*
d_parse_mdoc_argument_name(
    int _argument
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_MDOC_H
