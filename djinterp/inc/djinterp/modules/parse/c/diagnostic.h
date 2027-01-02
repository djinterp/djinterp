/*******************************************************************************
* djinterp [parse]                                                  diagnostic.h
*
* The parse subframework's diagnostic channel.
*   A stage reports what it found - where, how badly, and why - into a sink
* the caller supplies. Every stage of a parsing or generation pipeline shares
* one sink, so a run produces one ordered report rather than a bool per stage
* and a message the caller cannot see.
*
*   Three properties make this usable as pipeline plumbing rather than as a
* logger. A diagnostic is a 36-byte POD holding arena OFFSETS, not pointers,
* so a sink is memcpy-able, hashable, and serialisable as a unit. A sink runs
* on caller-supplied storage, so a stage that must not allocate does not. And
* a full sink keeps TALLYING what it can no longer STORE, so "did this run
* fail" stays correct after the storage is exhausted.
*
*   A diagnostic carries its FACTS - the values its message names: a token's
* text, a count - and its text is WRITTEN FROM A TEMPLATE over them, the one
* its code's table gives (D_PARSE_CORE_CODES here, D_PARSE_EXPR_CODES in
* expr/parse.h), so the text a sink stores and the record a log writes come
* from one definition. What a diagnostic carries is chosen three ways: a
* build's knobs (D_CFG_PARSE_DIAG_TEXT, _FACTS), a run's rows of the djin
* `parse` (diag_text, diag_facts, through d_parse_register), and, for a
* streaming hook, the flags it asks with. Text is written only where a sink
* stores it or a hook asks for it.
*
*   Domains partition the code space the way an op_set partitions an opcode
* space: every emitter owns its own numbering and no two emitters can collide.
* parse owns the domains below D_PARSE_DIAG_DOMAIN_PARSEGEN; parsegen numbers
* its stages upward from there, below D_PARSE_DIAG_DOMAIN_TOOLS; djinterp's
* tools take theirs from D_PARSE_DIAG_DOMAIN_TOOLS, each one listed here so
* that this header stays the one registry; anything at or above
* D_PARSE_DIAG_DOMAIN_USER belongs to the application.
*
*   Requires: c/djinterp.h (qualifier kit) and config/parse/cfg_parse.h.
*
* HOW TO USE
* ----------
*   Initialize a sink on caller storage (d_parse_diag_sink_init, with
* d_parse_diag_sink_facts for its facts) or on the heap
* (d_parse_diag_sink_init_heap), and hand it to each stage. A stage reports
* with d_parse_diag_report, with d_parse_diag_emit_core for a core code and its
* facts, or with d_parse_diag_emit for a plain message. Read the results with
* d_parse_diag_failed, d_parse_diag_at, d_parse_diag_message and
* d_parse_diag_fact_at; set a hook with d_parse_diag_sink_hook, or a streaming
* hook with d_parse_diag_sink_stream.
*
* OPTIONS
* -------
*   A sink's filter (d_parse_diag_sink_filter); what it carries, text and facts
* (d_parse_diag_sink_carry); what a streaming hook asks for
* (D_PARSE_DIAG_STREAM_TEXT, _FACTS). The rows parse.diag_text and
* parse.diag_facts choose what a run carries (settings.h).
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_DIAG_TEXT and D_CFG_PARSE_DIAG_FACTS choose what a build holds;
* D_CFG_PARSE_DIAG_HEAP allows the heap sink; D_CFG_PARSE_DIAG_FORMAT compiles
* d_parse_diag_emitf's formatting. D_PARSE_DIAG_DEFAULT_ITEMS, _TEXT and
* _FACTS size a heap sink (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/diagnostic.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CLASSIFICATION
    --------------
    1.  Severity
         1.  dj_parse_severity
    2.  Domains
         1.  Domain identifiers
              1.  D_PARSE_DIAG_DOMAIN_CORE
              2.  D_PARSE_DIAG_DOMAIN_MACHINE
              3.  D_PARSE_DIAG_DOMAIN_PROGRAM
              4.  D_PARSE_DIAG_DOMAIN_LEX
              5.  D_PARSE_DIAG_DOMAIN_EXPR
              6.  D_PARSE_DIAG_DOMAIN_JSON
              7.  D_PARSE_DIAG_DOMAIN_COMMONMARK
              8.  D_PARSE_DIAG_DOMAIN_MDOC
              9.  D_PARSE_DIAG_DOMAIN_MAN
              10. D_PARSE_DIAG_DOMAIN_PARSEGEN
              11. D_PARSE_DIAG_DOMAIN_TOOLS
              12. D_PARSE_DIAG_DOMAIN_AWK
              13. D_PARSE_DIAG_DOMAIN_USER
    3.  Core codes
         1.  dj_parse_diag_code
         2.  D_PARSE_CORE_CODES
2.  TYPES
    -----
    1.  Source location
         1.  dj_parse_span
         2.  D_PARSE_SPAN_UNKNOWN
    2.  The diagnostic record
         1.  dj_parse_diagnostic
         2.  Diagnostic flags
              1.  D_PARSE_DIAG_FLAG_CONTINUATION
              2.  D_PARSE_DIAG_FLAG_INCOMPLETE
         3.  D_PARSE_DIAG_NO_MESSAGE
         4.  D_PARSE_DIAG_NO_FACTS
    3.  Facts
         1.  dj_parse_diag_fact_kind
         2.  dj_parse_diag_fact
         3.  dj_parse_diag_fact_entry
    4.  Reports and events
         1.  dj_parse_diag_report
         2.  dj_parse_diag_event
         3.  D_PARSE_DIAG_NOTES_MAX
    5.  The sink
         1.  dj_parse_diag_hook
         2.  dj_parse_diag_stream_fn
         3.  dj_parse_diag_sink
         4.  Sink flags
              1.  D_PARSE_DIAG_SINK_OWNS_ITEMS
              2.  D_PARSE_DIAG_SINK_OWNS_TEXT
              3.  D_PARSE_DIAG_SINK_TRUNCATED
              4.  D_PARSE_DIAG_SINK_OWNS_FACTS
         5.  What a diagnostic carries
              1.  D_PARSE_DIAG_CARRY_TEXT
              2.  D_PARSE_DIAG_CARRY_FACTS
         6.  What a streaming hook asks for
              1.  D_PARSE_DIAG_STREAM_TEXT
              2.  D_PARSE_DIAG_STREAM_FACTS
    6.  Settings
         1.  dj_parse_diag_settings
         2.  dj_parse_diag_settings_fn
3.  OPERATIONS
    ----------
    1.  Span construction
    2.  Fact construction
    3.  Sink lifetime
    4.  Emission
    5.  Inspection
    6.  Templates
    7.  Settings
    8.  Rendering
*/

#ifndef DJINTERP_C_PARSE_DIAGNOSTIC_H
#define DJINTERP_C_PARSE_DIAGNOSTIC_H 1

// std
#include <stddef.h>  // size_t
#include <string.h>  // memset, for the units that took it from here
// djinterp
#include "../../../c/djinterp.h"    // framework root
#include "../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_DIAG_* knobs
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint8_t,
                                                   // uint16_t, int32_t


//==============================================================================
// 1.  CLASSIFICATION
//==============================================================================
// what a diagnostic is, who emitted it, and which of that emitter's conditions
// it reports. The three together are the stable identity of a message; the
// text is for humans and may be reworded freely.

// 1.1    Severity
//------------------------------------------------------------------------------
// 1.1.1
// dj_parse_severity
//   enum: how badly a diagnostic bears on the run. Ordered, so a sink filters
// with a single comparison and a caller asks "anything at or above error?".
// ERROR means the stage's output is unusable; FATAL additionally means the
// pipeline cannot continue far enough to find more.
enum dj_parse_severity
{
    D_PARSE_SEVERITY_NOTE    = 0,
    D_PARSE_SEVERITY_WARNING = 1,
    D_PARSE_SEVERITY_ERROR   = 2,
    D_PARSE_SEVERITY_FATAL   = 3,
    D_PARSE_SEVERITY_COUNT   = 4
};

// 1.2    Domains
//------------------------------------------------------------------------------
// 1.2.1
// Domain identifiers

// 1.2.1.1
// D_PARSE_DIAG_DOMAIN_CORE
//   constant: diagnostics emitted by the diagnostic facility itself.
#define D_PARSE_DIAG_DOMAIN_CORE        0u

// 1.2.1.2
// D_PARSE_DIAG_DOMAIN_MACHINE
//   constant: diagnostics emitted by the execution substrate (machine.h).
#define D_PARSE_DIAG_DOMAIN_MACHINE     1u

// 1.2.1.3
// D_PARSE_DIAG_DOMAIN_PROGRAM
//   constant: diagnostics emitted while verifying or reading a program
// (program.h).
#define D_PARSE_DIAG_DOMAIN_PROGRAM     2u

// 1.2.1.4
// D_PARSE_DIAG_DOMAIN_LEX
//   constant: diagnostics emitted by the C and C++ scanner and literal decoder
// (lex/lex_scan.h, lex/lex_literal.h). Codes are enum dj_lex_error.
#define D_PARSE_DIAG_DOMAIN_LEX         3u

// 1.2.1.5
// D_PARSE_DIAG_DOMAIN_EXPR
//   constant: diagnostics emitted by expression core v2 (expr/signature.h,
// expr/parse.h). Codes are enum dj_parse_expr_diag.
#define D_PARSE_DIAG_DOMAIN_EXPR        4u

// 1.2.1.6
// D_PARSE_DIAG_DOMAIN_JSON
//   constant: diagnostics emitted by the JSON reader and its tree
// (json/json.h, json/json_tree.h). Codes are enum dj_parse_json_diag.
#define D_PARSE_DIAG_DOMAIN_JSON        5u

// 1.2.1.7
// D_PARSE_DIAG_DOMAIN_COMMONMARK
//   constant: diagnostics emitted by the CommonMark reader and its tree
// (commonmark/commonmark.h, commonmark/commonmark_tree.h). Codes are enum
// dj_parse_commonmark_diag.
#define D_PARSE_DIAG_DOMAIN_COMMONMARK  6u

// 1.2.1.8
// D_PARSE_DIAG_DOMAIN_MDOC
//   constant: diagnostics emitted by the mdoc reader and its tree
// (mdoc/mdoc.h, mdoc/mdoc_tree.h). Codes are enum dj_parse_mdoc_diag.
#define D_PARSE_DIAG_DOMAIN_MDOC        7u

// 1.2.1.9
// D_PARSE_DIAG_DOMAIN_MAN
//   constant: diagnostics emitted by the man-page renderer (man/man.h).
// Codes are enum dj_parse_man_diag.
#define D_PARSE_DIAG_DOMAIN_MAN         8u

// 1.2.1.10
// D_PARSE_DIAG_DOMAIN_PARSEGEN
//   constant: the first domain reserved for the generator subsystem. parsegen
// numbers its frontends, families, passes, and backends upward from here,
// below D_PARSE_DIAG_DOMAIN_TOOLS.
#define D_PARSE_DIAG_DOMAIN_PARSEGEN    64u

// 1.2.1.11
// D_PARSE_DIAG_DOMAIN_TOOLS
//   constant: the first domain reserved for djinterp's tools. A tool takes
// the domains it needs upward from here, below D_PARSE_DIAG_DOMAIN_USER, and
// each is listed after this one; a domain once listed is never reassigned.
#define D_PARSE_DIAG_DOMAIN_TOOLS       512u

// 1.2.1.12
// D_PARSE_DIAG_DOMAIN_AWK
//   constant: diagnostics emitted by dawk's scanner (tools/dawk). Codes are
// enum dj_awk_scan_diag (dscan.h).
#define D_PARSE_DIAG_DOMAIN_AWK         512u

// 1.2.1.13
// D_PARSE_DIAG_DOMAIN_USER
//   constant: the first domain djinterp will never claim. Application code
// numbers its own emitters upward from here.
#define D_PARSE_DIAG_DOMAIN_USER        1024u

// 1.3    Core codes
//------------------------------------------------------------------------------
// 1.3.1
// dj_parse_diag_code
//   enum: the conditions D_PARSE_DIAG_DOMAIN_CORE and _MACHINE report. Every
// other domain numbers its own codes from zero; a code is meaningful only
// alongside the domain that emitted it.
enum dj_parse_diag_code
{
    D_PARSE_DIAG_TRUNCATED     = 0,
    D_PARSE_DIAG_STEP_LIMIT    = 1,
    D_PARSE_DIAG_UNKNOWN_OP    = 2,
    D_PARSE_DIAG_BAD_ARGUMENT  = 3,
    D_PARSE_DIAG_OUT_OF_MEMORY = 4,
    D_PARSE_DIAG_FAMILY_MISMATCH = 5,
    D_PARSE_DIAG_BAD_TARGET      = 6,
    D_PARSE_DIAG_BAD_OPERAND     = 7,
    D_PARSE_DIAG_BAD_FORMAT      = 8,
    D_PARSE_DIAG_CAPACITY        = 9
};

// 1.3.2
// D_PARSE_CORE_CODES
//   x-macro: parse.core's code table, one row per code above, in the log's form
// (log.h section 2.4), as expr/parse.h's D_PARSE_EXPR_CODES is for parse.expr.
// A row is X(m, number, name, class, grade, template, facts): the module's
// token, as the table is given it; the code's value; its name under parse.core;
// its class in the shared vocabulary and its grade, as tokens; the template its
// message is written from; and the facts that template may name. The codes are
// reported in the core, machine and program domains alike, so a reader keys on
// the code. The table needs no header: it is text until expanded. diagnostic.c
// holds each row's name and number to the enum at compile time.
//   d_parse_diag_emit_core reports a code in its row's template and the facts
// it is given; a row whose facts may be left out reads well without them,
// `known` holding where the numbers beside it are given, since a number may be
// 0. Where an emitter gives words of its own rather than a template, as a
// family does through d_parse_machine_fail, a sink stores those words, and the
// log writes the row's template with the emitter's words as the fact
// `message`.
#define D_PARSE_CORE_CODES(X, m)                                                                                                                                                                                                                                                           \
    X(m, 0, truncated,       FORMAT_TRUNCATED,   REJECTED, "the input ends before it is complete", ())                                                                                                                                                                                     \
    X(m, 1, step_limit,      RESOURCE_BUDGET,    FAILED,   "the run passed its step limit{?limit} of {limit}{/}", (limit))                                                                                                                                                                 \
    X(m, 2, unknown_op,      LOOKUP_NOT_FOUND,   REJECTED, "no operator is registered for {?known}opcode {op}, at {?step}step {step}{:}pc {pc}{/}{:}an opcode{/}", (op, step, pc, known))                                                                                                  \
    X(m, 3, bad_argument,    ARGUMENT_INVALID,   REJECTED, "an argument is not valid", ())                                                                                                                                                                                                 \
    X(m, 4, out_of_memory,   RESOURCE_MEMORY,    FAILED,   "out of memory{?what} for the {what}{/}", (what))                                                                                                                                                                               \
    X(m, 5, family_mismatch, TYPE_MISMATCH,      REJECTED, "the program is written for {?known}operator family {family}, and the registry reads family {reads}{:}another operator family{/}", (family, reads, known))                                                                      \
    X(m, 6, bad_target,      POSITION_RANGE,     REJECTED, "{?operand}operand {operand} of pc {pc} branches to {target}, which is outside the program{:}{?entry}the entry point, {entry}, is outside the program{:}a target lies outside the program{/}{/}", (operand, pc, target, entry)) \
    X(m, 7, bad_operand,     LOOKUP_NOT_FOUND,   REJECTED, "{?operand}operand {operand} of pc {pc} is {value}, which names no {wants}{:}an operand names nothing the program holds{/}", (operand, pc, value, wants))                                                                       \
    X(m, 8, bad_format,      FORMAT_UNSUPPORTED, REJECTED, "{?needed}the buffer holds {size} bytes of the {needed} its program takes{:}{?fault}pool entry {entry} is {fault}{:}the buffer is not a program of a known format{/}{/}", (size, needed, entry, fault))                         \
    X(m, 9, capacity,        RESOURCE_BUDGET,    FAILED,   "{?no_heap}a {what} is read into the heap, which this build leaves out{:}{?what}the {what}'s{:}the{/} storage is full{/}", (what, no_heap))


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Source location
//------------------------------------------------------------------------------
// 2.1.1
// dj_parse_span
//   struct: a half-open byte range within one source, optionally carrying the
// line and column that range begins at. `source` identifies which text, so a
// pipeline reading several inputs - an included grammar, a chained stage's
// output - reports against the right one. Line and column are optional
// because computing them costs a scan the emitter may not want to pay;
// zero means "not computed", which is unambiguous as both are 1-based.
struct dj_parse_span
{
    uint32_t source;
    uint32_t offset;
    uint32_t length;
    uint32_t line;
    uint32_t column;
};

// 2.1.2
// D_PARSE_SPAN_UNKNOWN
//   macro: brace initialiser for a span that points nowhere, for a diagnostic
// about a whole input rather than a place in it.
#define D_PARSE_SPAN_UNKNOWN            { 0u, 0u, 0u, 0u, 0u }

// 2.2    The diagnostic record
//------------------------------------------------------------------------------
// 2.2.1
// dj_parse_diagnostic
//   struct: one reported condition. `message` is a byte OFFSET into the owning
// sink's text arena, and `facts` one into its facts arena, of `fact_count`
// entries (2.3.3), rather than pointers, which is what keeps the record a
// position-independent POD: an array of these plus its arenas copies,
// hashes, and serialises with no fix-up. Read the text with
// d_parse_diag_message and the facts with d_parse_diag_fact_at.
struct dj_parse_diagnostic
{
    uint8_t              severity;
    uint8_t              flags;
    uint16_t             domain;
    uint16_t             code;
    uint16_t             fact_count;
    struct dj_parse_span span;
    uint32_t             message;
    uint32_t             facts;
};

// the layout a sink's readers and writers rely on, at every level
D_STATIC_ASSERT(sizeof(struct dj_parse_diagnostic) == 36u,
                "dj_parse_diagnostic must stay nine 32-bit words");

// 2.2.2
// Diagnostic flags

// 2.2.2.1
// D_PARSE_DIAG_FLAG_CONTINUATION
//   constant: this diagnostic elaborates the one before it - the "note:
// declared here" that follows an error - rather than standing alone. A
// renderer indents it; a caller counting problems skips it.
#define D_PARSE_DIAG_FLAG_CONTINUATION  0x01u

// 2.2.2.2
// D_PARSE_DIAG_FLAG_INCOMPLETE
//   constant: the text ended before what this diagnostic reports could
// close - an open bracket, string or block, or no value at all yet - so more
// text may make it valid. A caller reading a stream or a REPL's lines reads
// on and tries again; any other caller treats it as the error it is.
#define D_PARSE_DIAG_FLAG_INCOMPLETE    0x02u

// 2.2.3
// D_PARSE_DIAG_NO_MESSAGE
//   constant: the `message` value meaning no text was stored, either because
// none was given or because the arena was full.
#define D_PARSE_DIAG_NO_MESSAGE         0xFFFFFFFFu

// 2.2.4
// D_PARSE_DIAG_NO_FACTS
//   constant: the `facts` value meaning no facts were stored, because none
// were given, none are carried, or the facts arena was full.
#define D_PARSE_DIAG_NO_FACTS           0xFFFFFFFFu

// 2.3    Facts
//------------------------------------------------------------------------------
// 2.3.1
// dj_parse_diag_fact_kind
//   enum: what a fact's value is. A template's field writes TEXT as its
// bytes, an INTEGER in decimal, a FLAG as true or false, and NONE as nothing;
// a template's test {?name} holds for text not empty, an integer not zero, a
// true flag, and never for NONE - as the template language has it
// (text/ostream_template.h), so a log writes a record's text as a sink does.
enum dj_parse_diag_fact_kind
{
    D_PARSE_DIAG_FACT_NONE    = 0,
    D_PARSE_DIAG_FACT_TEXT    = 1,
    D_PARSE_DIAG_FACT_INTEGER = 2,
    D_PARSE_DIAG_FACT_FLAG    = 3
};

// 2.3.2
// dj_parse_diag_fact
//   struct: one named value. As an emitter gives it, the name and the text
// are borrowed for the call; as d_parse_diag_fact_at reads it back, they
// point into the sink's facts arena, where each ends in a NUL. An integer is
// a magnitude, `high` and `low`, and a sign, so the struct is the same in C
// and every C++, whether or not a build can spell a 64-bit type.
struct dj_parse_diag_fact
{
    const char* name;      // its name, as its row's facts list it
    const char* text;      // TEXT: the bytes; need not end in a NUL
    uint32_t    size;      // TEXT: their count
    uint32_t    low;       // INTEGER: magnitude, bits 0-31; FLAG: 0 or 1
    uint32_t    high;      // INTEGER: magnitude, bits 32-63
    uint8_t     kind;      // enum dj_parse_diag_fact_kind
    uint8_t     negative;  // INTEGER: 1 when below zero
    uint16_t    reserved;  // 0
};

// 2.3.3
// dj_parse_diag_fact_entry
//   struct: a stored fact, as the facts arena holds it: each field an offset
// or a value, so the arena is position-independent as the records are. The
// arena holds a record's entries one after another, then each name and each
// text, NUL-terminated. Entries are written and read with memcpy, so the
// arena needs no alignment. Read facts with d_parse_diag_fact_at.
struct dj_parse_diag_fact_entry
{
    uint32_t name;      // the name's offset in the facts arena
    uint32_t value;     // TEXT: the bytes' offset; INTEGER: low; FLAG: 0, 1
    uint32_t extra;     // TEXT: their count; INTEGER: high
    uint8_t  kind;      // enum dj_parse_diag_fact_kind
    uint8_t  negative;  // INTEGER: 1 when below zero
    uint16_t reserved;  // 0
};

D_STATIC_ASSERT(sizeof(struct dj_parse_diag_fact_entry) == 16u,
                "dj_parse_diag_fact_entry must stay four 32-bit words");

// 2.4    Reports and events
//------------------------------------------------------------------------------
// 2.4.1
// dj_parse_diag_report
//   struct: one diagnostic as an emitter gives it to d_parse_diag_report:
// its classification and span, its facts, and either a template its text is
// written from (`pattern`, its code's row's) or words of its own (`message`).
// A pattern wins where both are given. Everything is borrowed for the call.
struct dj_parse_diag_report
{
    uint8_t                          severity;    // dj_parse_severity
    uint8_t                          flags;       // D_PARSE_DIAG_FLAG_*
    uint16_t                         domain;
    uint16_t                         code;
    uint16_t                         fact_count;
    struct dj_parse_span             span;
    const char*                      pattern;     // a template; may be NULL
    const char*                      message;     // literal; may be NULL
    const struct dj_parse_diag_fact* facts;       // may be NULL with 0
};

// 2.4.2
// dj_parse_diag_event
//   struct: one diagnostic, with the notes that continue it, as a streaming
// hook is given it. `record` is the record the sink made, stored or not. Its
// text is given where the hook asked for it (D_PARSE_DIAG_STREAM_TEXT) and
// it is carried; a diagnostic without a pattern is also given its words
// wherever text is carried, since they are all it says. Its facts are given
// where the hook asked for them and they are carried. `pattern` is its
// template, or NULL. Everything is borrowed for the hook's call.
struct dj_parse_diag_event
{
    const struct dj_parse_diagnostic* record;
    const char*                       pattern;
    const char*                       text;        // NULL where not given
    size_t                            text_size;
    const struct dj_parse_diag_fact*  facts;       // NULL where not given
    uint32_t                          fact_count;
    uint32_t                          note_count;
    const struct dj_parse_diag_event* notes;       // NULL with 0
};

// 2.4.3
// D_PARSE_DIAG_NOTES_MAX
//   constant: the most notes a streaming hook is given with one diagnostic.
// A report's notes past it are tallied, stored and given to the per-record
// hook, but not streamed.
#define D_PARSE_DIAG_NOTES_MAX          8u

// 2.5    The sink
//------------------------------------------------------------------------------
// dj_parse_diag_sink (forward)
//   struct: declared ahead of the hooks so the tag they name is the file's
// tag and not one scoped to their prototypes.
struct dj_parse_diag_sink;

// 2.5.1
// dj_parse_diag_hook
//   type: called once per accepted diagnostic, after storage is attempted, so
// a caller that wants diagnostics streamed rather than collected sees every
// one even after the sink fills. Must not emit into the same sink.
typedef void (*dj_parse_diag_hook)(void*                             _ctx,
                                   const struct dj_parse_diag_sink*  _sink,
                                   const struct dj_parse_diagnostic* _diag);

// 2.5.2
// dj_parse_diag_stream_fn
//   type: a streaming hook: called once per accepted diagnostic, with its
// notes, its facts and its text as it asked (d_parse_diag_sink_stream), after
// every per-record hook call for them. Must not emit into the same sink.
typedef void (*dj_parse_diag_stream_fn)(
    void*                             _ctx,
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diag_event* _event);

// 2.5.3
// dj_parse_diag_sink
//   struct: the collection point. Records land in `items`, their text in the
// `text` arena and their facts in the `facts` arena, each of which may be
// caller-supplied, heap-allocated, or absent. `tally` counts every ACCEPTED
// diagnostic whether or not it was stored, so d_parse_diag_failed answers
// correctly even for a sink with no storage at all - which is the cheapest
// useful configuration: a pure pass/fail counter that allocates nothing and
// stores nothing. `carry` says what its diagnostics carry (2.5.5), and
// `stream_flags` what its streaming hook asks for (2.5.6).
//   Public-payload layout: the sink IS the protocol the stages share, so its
// members are unprefixed and directly readable.
struct dj_parse_diag_sink
{
    struct dj_parse_diagnostic* items;
    uint32_t                    count;
    uint32_t                    capacity;
    char*                       text;
    uint32_t                    text_used;
    uint32_t                    text_capacity;
    uint32_t                    tally[D_PARSE_SEVERITY_COUNT];
    uint32_t                    dropped;
    uint8_t                     min_severity;
    uint8_t                     flags;
    uint8_t                     carry;
    uint8_t                     stream_flags;
    dj_parse_diag_hook          hook;
    void*                       hook_ctx;
    char*                       facts;
    uint32_t                    facts_used;
    uint32_t                    facts_capacity;
    dj_parse_diag_stream_fn     stream;
    void*                       stream_ctx;
};

// 2.5.4
// Sink flags

// 2.5.4.1
// D_PARSE_DIAG_SINK_OWNS_ITEMS
//   constant: the record array was allocated by the sink and is freed by
// d_parse_diag_sink_release.
#define D_PARSE_DIAG_SINK_OWNS_ITEMS    0x01u

// 2.5.4.2
// D_PARSE_DIAG_SINK_OWNS_TEXT
//   constant: the message arena was allocated by the sink.
#define D_PARSE_DIAG_SINK_OWNS_TEXT     0x02u

// 2.5.4.3
// D_PARSE_DIAG_SINK_TRUNCATED
//   constant: at least one accepted diagnostic could not be stored, or at
// least one message or one record's facts did not fit its arena. The tallies
// remain exact.
#define D_PARSE_DIAG_SINK_TRUNCATED     0x04u

// 2.5.4.4
// D_PARSE_DIAG_SINK_OWNS_FACTS
//   constant: the facts arena was allocated by the sink.
#define D_PARSE_DIAG_SINK_OWNS_FACTS    0x08u

// 2.5.5
// What a diagnostic carries
//   constant: what a sink's diagnostics carry: their text, their facts. A
// sink starts with what the run's settings say (d_parse_diag_settings), of
// what the build has (D_CFG_PARSE_DIAG_TEXT, _FACTS); d_parse_diag_sink_carry
// changes it for that sink.

// 2.5.5.1
// D_PARSE_DIAG_CARRY_TEXT
//   constant: a sink's diagnostics carry their text.
#define D_PARSE_DIAG_CARRY_TEXT         0x01u

// 2.5.5.2
// D_PARSE_DIAG_CARRY_FACTS
//   constant: a sink's diagnostics carry their facts.
#define D_PARSE_DIAG_CARRY_FACTS        0x02u

// 2.5.6
// What a streaming hook asks for
//   constant: what a streaming hook asks to be given: each diagnostic's text,
// written for it where the sink does not store it; each diagnostic's facts.
// They are the carry bits' values, and a hook is given only what the sink's
// diagnostics carry.

// 2.5.6.1
// D_PARSE_DIAG_STREAM_TEXT
//   constant: a streaming hook asks for each diagnostic's text.
#define D_PARSE_DIAG_STREAM_TEXT        D_PARSE_DIAG_CARRY_TEXT

// 2.5.6.2
// D_PARSE_DIAG_STREAM_FACTS
//   constant: a streaming hook asks for each diagnostic's facts.
#define D_PARSE_DIAG_STREAM_FACTS       D_PARSE_DIAG_CARRY_FACTS

// 2.6    Settings
//------------------------------------------------------------------------------
// 2.6.1
// dj_parse_diag_settings
//   struct: the run's switches for parse's diagnostics, each 0 or 1: whether
// they carry their text, whether they carry their facts, and whether parse's
// log unit writes them (parse_log.h). In force: the djin `parse`'s rows
// diag_text, diag_facts and log once d_parse_register has run, and the knobs
// otherwise; a switch whose facility the build lacks reads 0.
struct dj_parse_diag_settings
{
    uint8_t text;
    uint8_t facts;
    uint8_t log;
    uint8_t reserved;
};

// 2.6.2
// dj_parse_diag_settings_fn
//   type: a reader of the run's switches, which d_parse_register installs
// (settings.h); it fills every member.
typedef void (*dj_parse_diag_settings_fn)(
    struct dj_parse_diag_settings* _settings);


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 3.1    Span construction
//------------------------------------------------------------------------------
/**
 * @brief Builds a span over a byte range of the primary source, with no line
 *        or column resolved.
 *
 * @param[in] _offset  byte offset of the first character in the range.
 * @param[in] _length  length of the range in bytes; 0 denotes a point.
 * @return the span.
 */
D_INLINE
struct dj_parse_span
d_parse_span_make(
    uint32_t _offset,
    uint32_t _length
)
{
    const struct dj_parse_span span = { 0u, _offset, _length, 0u, 0u };

    return span;
}

/**
 * @brief Builds a fully described span.
 *
 * @param[in] _source  identifier of the text the range belongs to; 0 is the
 *                     primary.
 * @param[in] _offset  byte offset of the first character in the range.
 * @param[in] _length  length of the range in bytes.
 * @param[in] _line    1-based line of the first character; 0 if not computed.
 * @param[in] _column  1-based column of the first character; 0 if not computed.
 * @return the span.
 */
D_INLINE
struct dj_parse_span
d_parse_span_located(
    uint32_t _source,
    uint32_t _offset,
    uint32_t _length,
    uint32_t _line,
    uint32_t _column
)
{
    const struct dj_parse_span span =
        { _source, _offset, _length, _line, _column };

    return span;
}

/**
 * @brief Builds a span that points nowhere, for a diagnostic about an input as
 *        a whole rather than a place within it.
 *
 * @return the span.
 */
D_INLINE
struct dj_parse_span
d_parse_span_unknown(void)
{
    const struct dj_parse_span span = D_PARSE_SPAN_UNKNOWN;

    return span;
}

// 3.2    Fact construction
//------------------------------------------------------------------------------
//   none of these can fail. The name and the text are borrowed until the
// report is made.

/**
 * @brief A fact with no value: a field writes nothing, and a test of it fails.
 *
 * @param[in] _name  the fact's name.
 * @return the fact.
 */
D_INLINE
struct dj_parse_diag_fact
d_parse_diag_fact_none(
    const char* _name
)
{
    // every member zero but the name, which a C++ build sees as each one set
    const struct dj_parse_diag_fact fact =
        { _name, NULL, 0u, 0u, 0u, 0u, 0u, 0u };

    return fact;
}

/**
 * @brief A fact whose value is text of a known length.
 *
 * @param[in] _name  the fact's name.
 * @param[in] _text  the bytes; NULL makes a fact with no value.
 * @param[in] _size  how many.
 * @return the fact.
 */
D_INLINE
struct dj_parse_diag_fact
d_parse_diag_fact_text(
    const char* _name,
    const char* _text,
    uint32_t    _size
)
{
    struct dj_parse_diag_fact fact = d_parse_diag_fact_none(_name);

    // a null pointer has no text to borrow
    if (_text != NULL)
    {
        fact.text = _text;
        fact.size = _size;
        fact.kind = (uint8_t)D_PARSE_DIAG_FACT_TEXT;
    }

    return fact;
}

/**
 * @brief A fact whose value is an unsigned integer.
 *
 * @param[in] _name   the fact's name.
 * @param[in] _value  the value.
 * @return the fact.
 */
D_INLINE
struct dj_parse_diag_fact
d_parse_diag_fact_unsigned(
    const char*   _name,
    unsigned long _value
)
{
    struct dj_parse_diag_fact fact = d_parse_diag_fact_none(_name);

    // two shifts of 16, so a 32-bit unsigned long shifts to 0, never too far
    fact.kind = (uint8_t)D_PARSE_DIAG_FACT_INTEGER;
    fact.low  = (uint32_t)(_value & 0xFFFFFFFFul);
    fact.high = (uint32_t)(((_value >> 16) >> 16) & 0xFFFFFFFFul);

    return fact;
}

/**
 * @brief A fact whose value is a signed integer.
 *
 * @param[in] _name   the fact's name.
 * @param[in] _value  the value.
 * @return the fact.
 */
D_INLINE
struct dj_parse_diag_fact
d_parse_diag_fact_signed(
    const char* _name,
    long        _value
)
{
    // the magnitude is taken in unsigned arithmetic, which LONG_MIN survives
    struct dj_parse_diag_fact fact =
        d_parse_diag_fact_unsigned(_name,
                                   (_value < 0L)
                                   ? (0ul - (unsigned long)_value)
                                   : (unsigned long)_value);

    fact.negative = (uint8_t)((_value < 0L) ? 1u : 0u);

    return fact;
}

/**
 * @brief A fact whose value is true or false.
 *
 * @param[in] _name  the fact's name.
 * @param[in] _flag  nonzero for true.
 * @return the fact.
 */
D_INLINE
struct dj_parse_diag_fact
d_parse_diag_fact_flag(
    const char* _name,
    int         _flag
)
{
    struct dj_parse_diag_fact fact = d_parse_diag_fact_none(_name);

    fact.kind = (uint8_t)D_PARSE_DIAG_FACT_FLAG;
    fact.low  = (_flag != 0) ? 1u : 0u;

    return fact;
}

// 3.3    Sink lifetime
//------------------------------------------------------------------------------
/**
 * @brief Initialises a sink over caller-supplied storage, its diagnostics
 *        carrying what the run's settings say (d_parse_diag_settings), with no
 *        room for facts (d_parse_diag_sink_facts gives it some).
 *
 * @param[out]    _sink        the sink to initialise; ignored if NULL.
 * @param[in,out] _items       storage for diagnostic records; may be NULL.
 * @param[in]     _item_count  how many records _items holds.
 * @param[in,out] _text        storage for message text; may be NULL.
 * @param[in]     _text_bytes  how many bytes _text holds.
 */
void
d_parse_diag_sink_init(
    struct dj_parse_diag_sink*  _sink,
    struct dj_parse_diagnostic* _items,
    uint32_t                    _item_count,
    char*                       _text,
    uint32_t                    _text_bytes
);

#if (D_INTERNAL_PARSE_DIAG_HEAP == 1)
/**
 * @brief Initialises a sink over storage it allocates and owns.
 *
 * @param[out] _sink        the sink to initialise; ignored if NULL.
 * @param[in]  _item_count  records to reserve; 0 selects
 *                          D_PARSE_DIAG_DEFAULT_ITEMS.
 * @param[in]  _text_bytes  arena bytes to reserve; 0 selects
 *                          D_PARSE_DIAG_DEFAULT_TEXT.
 * @post on success the sink owns its blocks - the records, the text arena and,
 *       where facts are built, a facts arena of D_PARSE_DIAG_DEFAULT_FACTS
 *       bytes - and d_parse_diag_sink_release frees them; on failure the sink
 *       is left valid, empty, and owning nothing.
 * @return 0 on success; -1 if _sink is NULL or an allocation was refused.
 */
D_NODISCARD
int
d_parse_diag_sink_init_heap(
    struct dj_parse_diag_sink* _sink,
    uint32_t                   _item_count,
    uint32_t                   _text_bytes
);
#endif  // D_INTERNAL_PARSE_DIAG_HEAP

/**
 * @brief Gives a sink caller-supplied room for its diagnostics' facts,
 *        replacing any it had; a facts arena the sink allocated is freed.
 *
 * @param[in,out] _sink         the sink; ignored if NULL.
 * @param[in,out] _facts        the room; NULL leaves the sink with none.
 * @param[in]     _facts_bytes  how many bytes it holds.
 */
void
d_parse_diag_sink_facts(
    struct dj_parse_diag_sink* _sink,
    char*                      _facts,
    uint32_t                   _facts_bytes
);

/**
 * @brief Sets what a sink's diagnostics carry, of what the build has.
 *
 * @param[in,out] _sink   the sink; ignored if NULL.
 * @param[in]     _carry  D_PARSE_DIAG_CARRY_* bits.
 * @return what they will carry: _carry's bits the build has. A bit asked for
 *         and not returned is one the build lacks (D_CFG_PARSE_DIAG_TEXT,
 *         _FACTS at 0).
 */
uint8_t
d_parse_diag_sink_carry(
    struct dj_parse_diag_sink* _sink,
    uint8_t                    _carry
);

/**
 * @brief Installs the callback invoked for each accepted diagnostic.
 *
 * @param[in,out] _sink  the sink to configure; ignored if NULL.
 * @param[in]     _hook  the callback; NULL removes any installed hook.
 * @param[in,out] _ctx   passed back to the callback unchanged.
 */
void
d_parse_diag_sink_hook(
    struct dj_parse_diag_sink* _sink,
    dj_parse_diag_hook         _hook,
    void*                      _ctx
);

/**
 * @brief Installs the streaming hook, called once per accepted diagnostic with
 *        its notes, and given what it asks for of what the sink's diagnostics
 *        carry.
 *
 * @param[in,out] _sink    the sink; ignored if NULL.
 * @param[in]     _stream  the hook; NULL removes any installed.
 * @param[in,out] _ctx     passed back to the hook unchanged.
 * @param[in]     _flags   D_PARSE_DIAG_STREAM_* bits: what it asks to be given.
 * @return what it will be given: _flags's bits the sink's diagnostics carry. A
 *         bit asked for and not returned is one the build or the run leaves
 *         out.
 */
uint8_t
d_parse_diag_sink_stream(
    struct dj_parse_diag_sink* _sink,
    dj_parse_diag_stream_fn    _stream,
    void*                      _ctx,
    uint8_t                    _flags
);

/**
 * @brief Sets the lowest severity the sink accepts.
 *
 * @param[in,out] _sink     the sink to configure; ignored if NULL.
 * @param[in]     _minimum  a dj_parse_severity value, clamped to [NOTE, ERROR].
 */
void
d_parse_diag_sink_filter(
    struct dj_parse_diag_sink* _sink,
    int                        _minimum
);

/**
 * @brief Empties a sink for reuse, keeping its storage and its configuration:
 *        its filter, what it carries, and its hooks.
 *
 * @param[in,out] _sink  the sink to empty; ignored if NULL.
 */
void
d_parse_diag_sink_reset(
    struct dj_parse_diag_sink* _sink
);

/**
 * @brief Releases any storage the sink owns and leaves it empty.
 *
 * @param[in,out] _sink  the sink to release; ignored if NULL.
 */
void
d_parse_diag_sink_release(
    struct dj_parse_diag_sink* _sink
);

// 3.4    Emission
//------------------------------------------------------------------------------
/**
 * @brief Accepts a diagnostic and the notes that continue it: tallies each,
 *        stores each where there is room, with its text and its facts as the
 *        sink's diagnostics carry them, hands each to the per-record hook, and
 *        then hands the diagnostic, with its notes, to the streaming hook.
 *
 * @param[in,out] _sink     the sink to report into; may be NULL.
 * @param[in]     _reports  the diagnostic, then its notes, each flagged a
 *                          continuation here.
 * @param[in]     _count    how many; 1 for a diagnostic with no notes.
 * @return 0 if the diagnostic was accepted; -1 if it was rejected, with its
 *         notes, because the sink was NULL, the reports were absent, or its
 *         severity was out of range or below the sink's filter.
 */
int
d_parse_diag_report(
    struct dj_parse_diag_sink*         _sink,
    const struct dj_parse_diag_report* _reports,
    uint32_t                           _count
);

/**
 * @brief Accepts a diagnostic with no flags set.
 *
 * @param[in,out] _sink      the sink to emit into; may be NULL.
 * @param[in]     _severity  a dj_parse_severity value.
 * @param[in]     _domain    the emitting stage's domain.
 * @param[in]     _code      the condition, in that domain's private code space.
 * @param[in]     _span      where in the source the condition was found.
 * @param[in]     _message   human-readable text; may be NULL.
 * @return 0 if the diagnostic was accepted; -1 otherwise.
 */
int
d_parse_diag_emit(
    struct dj_parse_diag_sink* _sink,
    int                        _severity,
    uint16_t                   _domain,
    uint16_t                   _code,
    struct dj_parse_span       _span,
    const char*                _message
);

/**
 * @brief Accepts a diagnostic with words of its own and no facts, as
 *        d_parse_diag_report does.
 *
 * @param[in,out] _sink      the sink to emit into; may be NULL.
 * @param[in]     _severity  a dj_parse_severity value.
 * @param[in]     _domain    the emitting stage's domain.
 * @param[in]     _code      the condition, in that domain's private code space.
 * @param[in]     _flags     D_PARSE_DIAG_FLAG_* bits.
 * @param[in]     _span      where in the source the condition was found.
 * @param[in]     _message   human-readable text; may be NULL, and is copied if
 *                           stored.
 * @return 0 if the diagnostic was accepted; -1 if it was rejected because the
 *         sink was NULL or the severity was below the sink's filter.
 */
int
d_parse_diag_emit_flagged(
    struct dj_parse_diag_sink* _sink,
    int                        _severity,
    uint16_t                   _domain,
    uint16_t                   _code,
    uint8_t                    _flags,
    struct dj_parse_span       _span,
    const char*                _message
);

/**
 * @brief The template a core code's row gives (D_PARSE_CORE_CODES).
 *
 * @param[in] _code  a dj_parse_diag_code value.
 * @return the template; NULL for a code with no row, and for every code where
 *         the build's diagnostics carry no text (D_CFG_PARSE_DIAG_TEXT).
 */
D_NODISCARD
const char*
d_parse_diag_core_pattern(
    uint16_t _code
);

/**
 * @brief Accepts a diagnostic of a core code, written from the code's row of
 *        D_PARSE_CORE_CODES and the facts it is given.
 *
 * @param[in,out] _sink        the sink to emit into; may be NULL.
 * @param[in]     _severity    a dj_parse_severity value.
 * @param[in]     _domain      the emitting stage's domain, of those that report
 *                             the core codes: D_PARSE_DIAG_DOMAIN_CORE,
 *                             _MACHINE or _PROGRAM.
 * @param[in]     _code        a dj_parse_diag_code value.
 * @param[in]     _span        where in the source the condition was found.
 * @param[in]     _facts       its facts, by the names its row lists; may be
 *                             NULL with 0.
 * @param[in]     _fact_count  how many.
 * @return 0 if the diagnostic was accepted; -1 otherwise.
 */
int
d_parse_diag_emit_core(
    struct dj_parse_diag_sink*       _sink,
    int                              _severity,
    uint16_t                         _domain,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count
);

#if (D_INTERNAL_PARSE_DIAG_FORMAT == 1)
/**
 * @brief Accepts a diagnostic whose message is formatted printf-style.
 *
 * @param[in,out] _sink      the sink to emit into; may be NULL.
 * @param[in]     _severity  a dj_parse_severity value.
 * @param[in]     _domain    the emitting stage's domain.
 * @param[in]     _code      the condition, in that domain's private code space.
 * @param[in]     _span      where in the source the condition was found.
 * @param[in]     _format    a printf format string; may be NULL, which emits no
 *                           message.
 * @return 0 if the diagnostic was accepted; -1 otherwise.
 */
int
d_parse_diag_emitf(
    struct dj_parse_diag_sink* _sink,
    int                        _severity,
    uint16_t                   _domain,
    uint16_t                   _code,
    struct dj_parse_span       _span,
    const char*                _format,
    ...
);
#endif  // D_INTERNAL_PARSE_DIAG_FORMAT

// 3.5    Inspection
//------------------------------------------------------------------------------
/**
 * @brief The stored diagnostic at an index.
 *
 * @param[in] _sink   the sink to read; may be NULL.
 * @param[in] _index  zero-based index into the stored records.
 * @return a pointer to the record, or NULL if the sink or the index is
 *         invalid.
 */
D_INLINE
const struct dj_parse_diagnostic*
d_parse_diag_at(
    const struct dj_parse_diag_sink* _sink,
    uint32_t                         _index
)
{
    // reject a missing sink, an unstored index, or storage that was never set
    if ( (!_sink)         ||
         (!_sink->items)  ||
         (_index >= _sink->count) )
    {
        return NULL;
    }

    return &_sink->items[_index];
}

/**
 * @brief The text of a diagnostic, resolved against the arena of the sink that
 *        holds it.
 *
 * @param[in] _sink  the sink the diagnostic was emitted into; may be NULL.
 * @param[in] _diag  the diagnostic to read; may be NULL.
 * @return the message, or the empty string when none was stored. Never NULL,
 *         so a caller may print the result unconditionally.
 */
D_INLINE
const char*
d_parse_diag_message(
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag
)
{
    // reject a missing sink, a missing record, an absent or truncated message,
    // and an offset that does not point into the live part of the arena
    if ( (!_sink)                                     ||
         (!_diag)                                     ||
         (!_sink->text)                               ||
         (_diag->message == D_PARSE_DIAG_NO_MESSAGE)  ||
         (_diag->message >= _sink->text_used) )
    {
        return "";
    }

    return _sink->text + _diag->message;
}

/**
 * @brief How many diagnostics of one severity the sink accepted, whether or
 *        not it had room to store them.
 *
 * @param[in] _sink      the sink to read; may be NULL.
 * @param[in] _severity  a dj_parse_severity value.
 * @return the count, or 0 for an invalid sink or severity.
 */
D_INLINE
uint32_t
d_parse_diag_tally(
    const struct dj_parse_diag_sink* _sink,
    int                              _severity
)
{
    // reject a missing sink or a severity outside the enum
    if ( (!_sink)         ||
         (_severity < 0)  ||
         (_severity >= D_PARSE_SEVERITY_COUNT) )
    {
        return 0u;
    }

    return _sink->tally[_severity];
}

/**
 * @brief Whether anything was reported that makes the run's output unusable.
 *
 * @note This is the question a stage asks before consuming the previous
 *       stage's output, and it stays correct on a sink with no storage.
 *
 * @param[in] _sink  the sink to read; may be NULL, which reports no failure.
 * @retval 1  when any error or fatal diagnostic was accepted.
 * @retval 0  otherwise.
 */
D_INLINE
int
d_parse_diag_failed(
    const struct dj_parse_diag_sink* _sink
)
{
    if (!_sink)
    {
        return 0;
    }

    return ( (_sink->tally[D_PARSE_SEVERITY_ERROR] > 0u) ||
             (_sink->tally[D_PARSE_SEVERITY_FATAL] > 0u) )
           ? 1
           : 0;
}

/**
 * @brief Whether the sink dropped a record or a message it accepted.
 *
 * @param[in] _sink  the sink to read; may be NULL.
 * @retval 1  when storage was exhausted at some point.
 * @retval 0  otherwise.
 */
D_INLINE
int
d_parse_diag_truncated(
    const struct dj_parse_diag_sink* _sink
)
{
    if (!_sink)
    {
        return 0;
    }

    return ((_sink->flags & D_PARSE_DIAG_SINK_TRUNCATED) != 0u) ? 1 : 0;
}

/**
 * @brief The first stored diagnostic reporting a given condition.
 *
 * @param[in] _sink    the sink to search; may be NULL.
 * @param[in] _domain  the emitting stage's domain.
 * @param[in] _code    the condition, in that domain's code space.
 * @param[in] _from    the index to start searching at, so a caller can find
 *                     every match.
 * @return the index of the first match at or after _from, or -1 when there is
 *         none.
 */
int32_t
d_parse_diag_find(
    const struct dj_parse_diag_sink* _sink,
    uint16_t                         _domain,
    uint16_t                         _code,
    uint32_t                         _from
);

/**
 * @brief A stored diagnostic's fact, by its place among the record's facts.
 *
 * @param[in]  _sink   the sink the diagnostic was stored in; may be NULL.
 * @param[in]  _diag   the diagnostic; may be NULL.
 * @param[in]  _index  the fact's place, from 0.
 * @param[out] _out    receives the fact, its name and text pointing into the
 *                     sink's facts arena; may be NULL to ask only whether there
 *                     is one.
 * @return 1 when the record has a fact there; 0 otherwise, _out then untouched.
 */
int
d_parse_diag_fact_at(
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag,
    uint32_t                          _index,
    struct dj_parse_diag_fact*        _out
);

/**
 * @brief A stored diagnostic's fact, by its name.
 *
 * @param[in]  _sink  the sink the diagnostic was stored in; may be NULL.
 * @param[in]  _diag  the diagnostic; may be NULL.
 * @param[in]  _name  the fact's name; may be NULL, which finds none.
 * @param[out] _out   receives the fact, as d_parse_diag_fact_at gives it; may
 *                    be NULL.
 * @return the fact's place among the record's facts, or -1 where it has none of
 *         the name.
 */
int32_t
d_parse_diag_fact_find(
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag,
    const char*                       _name,
    struct dj_parse_diag_fact*        _out
);

// 3.6    Templates
//------------------------------------------------------------------------------
#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)
/**
 * @brief Writes a template, given its facts, into a buffer.
 *
 * @param[in]     _pattern     the template; NULL writes nothing.
 * @param[in]     _facts       its facts; may be NULL with 0.
 * @param[in]     _fact_count  how many.
 * @param[in,out] _out         the buffer; may be NULL when _size is 0.
 * @param[in]     _size        its size in bytes, including the terminator.
 * @return the length the whole text would have, excluding the terminator, as
 *         snprintf reports it - so a return of _size or more means it was cut.
 */
size_t
d_parse_diag_write(
    const char*                      _pattern,
    const struct dj_parse_diag_fact* _facts,
    uint32_t                         _fact_count,
    char*                            _out,
    size_t                           _size
);
#endif  // D_INTERNAL_PARSE_DIAG_TEXT

/**
 * @brief Whether a template is one parse writes as the log does: each construct
 *        one d_parse_diag_write has, each name among its facts, its blocks
 *        closed in order, each {/name} closing its own, one {:} a block, and
 *        none nested past D_INTERNAL_PARSE_DIAG_DEPTH.
 *
 * @param[in] _pattern  the template; NULL is refused at 0.
 * @param[in] _facts    its facts, as a code table lists them: "(token, open)";
 *                      NULL or "()" for none.
 * @return -1 when it is; otherwise the byte offset of the first construct that
 *         is not, or of the end where a block is never closed.
 */
int32_t
d_parse_diag_template_check(
    const char* _pattern,
    const char* _facts
);

// 3.7    Settings
//------------------------------------------------------------------------------
/**
 * @brief Installs the reader of the run's switches, as d_parse_register does.
 *
 * @param[in] _reader  the reader; NULL puts the switches back on their knobs.
 */
void
d_parse_diag_settings_from(
    dj_parse_diag_settings_fn _reader
);

/**
 * @brief The run's switches for parse's diagnostics: the knobs', then the
 *        reader's where one is installed, of what the build has.
 *
 * @param[out] _settings  receives them; ignored if NULL.
 */
void
d_parse_diag_settings(
    struct dj_parse_diag_settings* _settings
);

// 3.8    Rendering
//------------------------------------------------------------------------------
/**
 * @brief The lowercase display name of a severity.
 *
 * @param[in] _severity  a dj_parse_severity value.
 * @return A static string, or "?" when the value is out of range. Never NULL.
 */
const char*
d_parse_severity_name(
    int _severity
);

/**
 * @brief Renders one diagnostic as a single line, without a trailing newline.
 *
 * @param[in]  _sink  the sink holding the diagnostic's message text; may be
 *                    NULL.
 * @param[in]  _diag  the diagnostic to render; may be NULL.
 * @param[out] _out   the buffer to write into; may be NULL when _size is 0.
 * @param[in]  _size  the size of _out in bytes, including the terminator.
 * @return the number of characters the full line would occupy, excluding the
 *         terminator, as snprintf reports it - so a return of _size or more
 *         means the output was truncated.
 */
size_t
d_parse_diag_format(
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag,
    char*                             _out,
    size_t                            _size
);

/**
 * @brief Writes every stored diagnostic to stdout, one per line, followed by a
 *        note if storage was exhausted.
 *
 * @note Diagnostics and build checks only.
 *
 * @param[in] _sink  the sink to print; ignored if NULL.
 */
void
d_parse_diag_print(
    const struct dj_parse_diag_sink* _sink
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_DIAGNOSTIC_H
