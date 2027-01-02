/*******************************************************************************
* djinterp [parse.expr]                                             expr_tests.h
*
* Expression core v2's C suite in DTest's C face (modules/test/c/
* test_suite.h): the term, the signature, the parser, the renderer, folds
* and walks, the scanner and the scratch, and the diagnostics parse reports,
* each through the C API alone.
*   Two faces, chosen by DTEST_SPEC_MODE as in every C suite: the section
* translation units see the core and the fixtures; the runner, which
* defines DTEST_SPEC_MODE first, sees the tests and the spec provider,
* d_tests_parse_expr_spec().
*   Four languages are built on the core in the fixtures, each a table and
* nothing more: math's, the command language's, an awk-like one's and
* dawk's (the review of 11-05). Every case of the design's tables is a case
* here, with the term it must give.
*   The module's setup installs the settings the tests are written against
* (d_parse_expr_settings_from), so what a test leaves 0 is the same whatever
* the build's knobs; one test, d_tests_expr_settings, takes them off, and
* holds the settings in force to the knobs.
*
* TABLE OF CONTENTS
* =================
* 1.  FIXTURES
*     --------
*     1.  Token classes and operators
*     2.  Lexer flags
*     3.  Records
*     4.  The fixtures' functions
*     5.  Reasons to skip
* 2.  TESTS
*     -----
*     1.  The settings
*     2.  The tests
* 3.  SPEC
*     ----
*     1.  The provider
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/expr/expr_tests.h
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_PARSE_EXPR_TESTS_H
#define DJINTERP_TESTS_C_PARSE_EXPR_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*, specs
#ifndef DTEST_SPEC_MODE
    // std
    #include <stdbool.h>  // bool, true, false
    #include <stddef.h>   // size_t, NULL
    #include <stdio.h>    // snprintf
    #include <string.h>   // memset, strcmp, strlen, strncmp
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parse/c/expr/expr.h"  // the core
    // re_std
    #include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
#endif  // DTEST_SPEC_MODE


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURES
//==============================================================================
// the fixtures are the section units' alone: the runner sees only the
// tests and the spec.
#ifndef DTEST_SPEC_MODE

// 1.1    Token classes and operators
//------------------------------------------------------------------------------
// dj_tests_expr_class
//   enum: the classes the fixtures' languages give their tokens.
enum dj_tests_expr_class
{
    C_NUM = 1, C_NAME, C_PLUS, C_MINUS, C_STAR, C_SLASH, C_CARET, C_BANG,
    C_QUOTE, C_EQ, C_NE, C_LT, C_LE, C_GT, C_GE, C_AND, C_OR, C_NOT, C_MOD,
    C_LP, C_RP, C_LB, C_RB, C_BAR, C_COMMA, C_SEMI, C_EQEQ, C_PIPE, C_OPTION,
    C_STRING, C_QMARK, C_COLON, C_IF, C_THEN, C_ELSE, C_INC, C_TILDE,
    C_DOLLAR, C_ANDAND, C_OROR, C_NOMATCH, C_MATCH, C_DEC, C_PERCENT, C_IN,
    C_GETLINE, C_APPEND, C_DIVEQ
};

// dj_tests_expr_op
//   enum: the operators the fixtures' signatures define, named as the cases'
// terms write them.
enum dj_tests_expr_op
{
    O_ADD = 1, O_SUB, O_MUL, O_DIV, O_MOD, O_POW, O_NEG, O_POS, O_FACT,
    O_TRANS, O_EQ, O_NE, O_LT, O_LE, O_GT, O_GE, O_AND, O_OR, O_NOT, O_CALL,
    O_INDEX, O_VECTOR, O_MATRIX, O_ROW, O_GROUP, O_ABS, O_SEQ, O_PIPE,
    O_EQEQ, O_CMD, O_CONCAT, O_COND, O_IF, O_PREINC, O_POSTINC, O_MATCH,
    O_ASSIGN, O_IN, O_NOMATCH, O_PIPEGET, O_GETLINE, O_FIELD, O_PREDEC,
    O_POSTDEC, O_GETFILE, O_COUNT
};

// 1.2    Lexer flags
//------------------------------------------------------------------------------
// lexer flags
//   constant: OPTIONS: `-l` and `--all` are options, the command language's;
// DAWK: dawk's punctuation is read too.
// D_TESTS_EXPR_LEX_OPTIONS
//   constant: `-l` and `--all` are read as options, the command language's.
#define D_TESTS_EXPR_LEX_OPTIONS    0x01u
// D_TESTS_EXPR_LEX_DAWK
//   constant: dawk's punctuation is read too.
#define D_TESTS_EXPR_LEX_DAWK       0x02u

// 1.3    Records
//------------------------------------------------------------------------------
// dj_tests_expr_text
//   struct: a buffer an s-expression is written into.
struct dj_tests_expr_text
{
    char   out[512];
    size_t length;
};

// dj_tests_expr_run
//   struct: one parse and what it found, over storage of its own.
struct dj_tests_expr_run
{
    struct dj_parse_expr_token   tokens[4096];
    struct dj_parse_diagnostic   items[32];
    char                         text[4096];
    char                         facts[4096];
    struct dj_parse_diag_sink    sink;
    struct dj_parse_expr_term    term;
    struct dj_parse_expr_result  result;
    struct dj_parse_expr_options options;
    int                          status;
};

// dj_tests_expr_case
//   struct: a text and the term it must read as.
struct dj_tests_expr_case
{
    const char* text;
    const char* term;
};

// dj_tests_expr_error
//   struct: a text, the error it must give, where, and how many errors.
struct dj_tests_expr_error
{
    const char* text;
    uint16_t    code;
    uint32_t    offset;
    uint32_t    length;
    uint32_t    errors;
};

// 1.4    The fixtures' functions
//------------------------------------------------------------------------------
// defined in expr_tests_fixtures.c; each is described there.
bool
d_tests_expr_expect(
    bool        _held,
    const char* _what,
    int         _line
);

uint32_t
d_tests_expr_atom_value(
    const char* _text,
    size_t      _length
);

uint32_t
d_tests_expr_random(
    uint32_t* _state,
    uint32_t  _below
);

uint32_t
d_tests_expr_gen(
    struct dj_parse_expr_term* _t,
    uint32_t*                  _rng,
    uint32_t                   _depth
);

/**
 * @brief The whole text into tokens, each marked where a space came before it.
 *
 * @param[in]  _text   the text, terminated.
 * @param[in]  _lexer  D_TESTS_EXPR_LEX_* bits.
 * @param[out] _out    receives the tokens.
 * @param[in]  _max    the room in `_out`.
 * @return how many tokens, or -1 at a byte nothing begins with or past the
 *         room.
 */
int
d_tests_expr_lex(
    const char*                 _text,
    uint32_t                    _lexer,
    struct dj_parse_expr_token* _out,
    int                         _max
);

/**
 * @brief A subtree as an s-expression, by a walk.
 *
 * @param[in]     _term  the term.
 * @param[in]     _root  the subtree's root.
 * @param[in,out] _b     the buffer the text is written into, emptied first.
 * @return the text, in `_b`, or "<none>" for a root that names no node.
 */
const char*
d_tests_expr_sexpr(
    const struct dj_parse_expr_term* _term,
    uint32_t                         _root,
    struct dj_tests_expr_text*       _b
);

/**
 * @brief Lexes and parses a text by a signature into a run's sink.
 *
 * @param[in,out] _run    the run, whose options are used, or the defaults, and
 *                        whose sink has room for records, their text and their
 *                        facts.
 * @param[in]     _sig    the signature.
 * @param[in]     _text   the text, terminated, given to the options for
 *                        messages.
 * @param[in]     _lexer  D_TESTS_EXPR_LEX_* bits.
 * @return the parse's status, also left in the run.
 */
int
d_tests_expr_parse(
    struct dj_tests_expr_run*             _run,
    const struct dj_parse_expr_signature* _sig,
    const char*                           _text,
    uint32_t                              _lexer
);

/**
 * @brief A mixfix descriptor of two parts, zeroed but for them.
 *
 * @param[in] _lead            the descriptor's lead.
 * @param[in] _open            the first part's token class.
 * @param[in] _open_spelling   its spelling.
 * @param[in] _close           the second part's token class.
 * @param[in] _close_spelling  its spelling.
 * @return the descriptor.
 */
struct dj_parse_expr_mixfix
d_tests_expr_mixfix_of(
    uint8_t     _lead,
    uint32_t    _open,
    const char* _open_spelling,
    uint32_t    _close,
    const char* _close_spelling
);

void
d_tests_expr_list_of(
    struct dj_parse_expr_mixfix* _m,
    uint16_t                     _min,
    uint16_t                     _max
);

bool
d_tests_expr_math(
    struct dj_parse_expr_signature* _s,
    bool                            _implied
);

bool
d_tests_expr_cli(
    struct dj_parse_expr_signature* _s
);

bool
d_tests_expr_awk(
    struct dj_parse_expr_signature* _s
);

bool
d_tests_expr_dawk_list(
    void*                            _ctx,
    const struct dj_parse_expr_term* _term,
    uint32_t                         _node,
    struct dj_parse_diag_sink*       _sink
);

bool
d_tests_expr_dawk_custom(
    struct dj_parse_expr_signature* _s,
    uint32_t                        _class,
    uint8_t                         _position,
    uint16_t                        _flags,
    uint32_t                        _op,
    dj_parse_expr_custom_fn         _hook
);

bool
d_tests_expr_dawk(
    struct dj_parse_expr_signature* _s
);

bool
d_tests_expr_cases(
    const struct dj_parse_expr_signature* _sig,
    const struct dj_tests_expr_case*      _cases,
    size_t                                _count,
    uint32_t                              _lexer,
    uint32_t                              _mode
);

bool
d_tests_expr_errors(
    const struct dj_parse_expr_signature* _sig,
    const struct dj_tests_expr_error*     _cases,
    size_t                                _count,
    uint8_t                               _order
);

#if (D_INTERNAL_PARSE_EXPR_RENDER == 1)
bool
d_tests_expr_atom_name(
    void*                            _ctx,
    const struct dj_parse_expr_term* _term,
    uint32_t                         _node,
    dj_parse_expr_write_fn           _write,
    void*                            _write_ctx
);
#endif  // D_INTERNAL_PARSE_EXPR_RENDER

// 1.5    Reasons to skip
//------------------------------------------------------------------------------
// skip reasons
//   constant: what a test that needs a part compiled out says it skipped for.
// D_TESTS_EXPR_NO_HEAP
//   constant: the skip reason when the term's and the signature's heap is
// compiled out.
#define D_TESTS_EXPR_NO_HEAP                                                  \
    "the term's and the signature's heap is compiled out "                    \
    "(D_CFG_PARSE_EXPR_HEAP is 0)"
// D_TESTS_EXPR_NO_RENDER
//   constant: the skip reason when the heap or the renderer is compiled out.
#define D_TESTS_EXPR_NO_RENDER                                                \
    "the heap or the renderer is compiled out "                               \
    "(D_CFG_PARSE_EXPR_HEAP or D_CFG_PARSE_EXPR_RENDER is 0)"
// D_TESTS_EXPR_NO_TEXT
//   constant: the skip reason when a diagnostic's text is compiled out.
#define D_TESTS_EXPR_NO_TEXT                                                  \
    "diagnostics carry no text in this build (D_CFG_PARSE_DIAG_TEXT is 0)"
// D_TESTS_EXPR_NO_FACTS
//   constant: the skip reason when a diagnostic's facts are compiled out.
#define D_TESTS_EXPR_NO_FACTS                                                 \
    "diagnostics carry no facts in this build (D_CFG_PARSE_DIAG_FACTS is 0)"
// D_TESTS_EXPR_NO_SOURCE
//   constant: the skip reason when the heap, the text or the facts are compiled
// out.
#define D_TESTS_EXPR_NO_SOURCE                                                \
    "the heap, the text or the facts are compiled out "                       \
    "(D_CFG_PARSE_EXPR_HEAP, D_CFG_PARSE_DIAG_TEXT or _FACTS is 0)"

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    The settings
//------------------------------------------------------------------------------
// the module's setup and teardown, defined in expr_tests_fixtures.c.
bool
d_tests_expr_settle(void);

bool
d_tests_expr_unsettle(void);

// 2.2    The tests
//------------------------------------------------------------------------------
// one test per section of the old suite, each in its block's unit.
bool
d_tests_expr_term(void);

bool
d_tests_expr_signature(void);

bool
d_tests_expr_math_cases(void);

bool
d_tests_expr_cli_cases(void);

bool
d_tests_expr_awk_cases(void);

bool
d_tests_expr_dawk_cases(void);

bool
d_tests_expr_stop(void);

bool
d_tests_expr_subparse(void);

bool
d_tests_expr_hooks(void);

bool
d_tests_expr_report(void);

bool
d_tests_expr_diagnostics(void);

bool
d_tests_expr_code_table(void);

bool
d_tests_expr_limits(void);

bool
d_tests_expr_settings(void);

bool
d_tests_expr_roundtrip(void);

bool
d_tests_expr_fold_walk(void);

bool
d_tests_expr_locate(void);

bool
d_tests_expr_scan(void);

bool
d_tests_expr_incomplete(void);

bool
d_tests_expr_scratch(void);

bool
d_tests_expr_core_table(void);

bool
d_tests_expr_diag_write(void);

bool
d_tests_expr_diag_check(void);

bool
d_tests_expr_diag_facts(void);

bool
d_tests_expr_diag_stream(void);

bool
d_tests_expr_diag_carry(void);

bool
d_tests_expr_one_source(void);

bool
d_tests_expr_diag_print(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// d_tests_parse_expr_term_rows
//   constant: the term block's rows.
static const struct dj_test_case_spec d_tests_parse_expr_term_rows[] =
{
    { "d_tests_expr_term",
      "the arena: leaves, applications, holes, copies, verify",
      d_tests_expr_term, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_signature",
      "signatures sealed, and each refusal",
      d_tests_expr_signature, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_expr_languages_rows
//   constant: the languages block's rows.
static const struct dj_test_case_spec d_tests_parse_expr_languages_rows[] =
{
    { "d_tests_expr_math_cases",
      "math's table: calls, indexing, bars, rows, chains",
      d_tests_expr_math_cases, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_cli_cases",
      "the command language's: comparisons, pipelines",
      d_tests_expr_cli_cases, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_awk_cases",
      "an awk-like language's: concatenation, modes",
      d_tests_expr_awk_cases, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_dawk_cases",
      "dawk's, from its review of 11-05",
      d_tests_expr_dawk_cases, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_expr_parsing_rows
//   constant: the parsing block's rows.
static const struct dj_test_case_spec d_tests_parse_expr_parsing_rows[] =
{
    { "d_tests_expr_stop",
      "the stop option and the result's next (decision 17)",
      d_tests_expr_stop, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_subparse",
      "the sub-parse and the modes of mixfix holes (decision 18)",
      d_tests_expr_subparse, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_hooks",
      "custom roles: peek and take in a mode (decision 19)",
      d_tests_expr_hooks, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_report",
      "a hook's own errors, as the parse's",
      d_tests_expr_report, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_diagnostics",
      "each error, its span, its note, its order",
      d_tests_expr_diagnostics, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_code_table",
      "parse.expr's code table, as the log reads it",
      d_tests_expr_code_table, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_limits",
      "the guards, the allowance, the check hook",
      d_tests_expr_limits, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_settings",
      "what an option of 0 stands for: the knob, or the reader's setting",
      d_tests_expr_settings, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_expr_output_rows
//   constant: the output block's rows.
static const struct dj_test_case_spec d_tests_parse_expr_output_rows[] =
{
    { "d_tests_expr_roundtrip",
      "random terms rendered and read back",
      d_tests_expr_roundtrip, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_fold_walk",
      "folds, and walks with skip and stop",
      d_tests_expr_fold_walk, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_locate",
      "a byte offset as a line and a column",
      d_tests_expr_locate, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_expr_sources_rows
//   constant: the sources block's rows.
static const struct dj_test_case_spec d_tests_parse_expr_sources_rows[] =
{
    { "d_tests_expr_scan",
      "the default scanner, and parses through it",
      d_tests_expr_scan, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_incomplete",
      "a parse waiting at the end of its input flags its errors so",
      d_tests_expr_incomplete, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_scratch",
      "the caller's scratch for the parser's stacks",
      d_tests_expr_scratch, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_expr_reporting_rows
//   constant: the reporting block's rows.
static const struct dj_test_case_spec d_tests_parse_expr_reporting_rows[] =
{
    { "d_tests_expr_core_table",
      "parse.core's code table, as the log reads it",
      d_tests_expr_core_table, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_diag_write",
      "a template written from its facts",
      d_tests_expr_diag_write, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_diag_check",
      "a template's soundness, and each refusal",
      d_tests_expr_diag_check, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_diag_facts",
      "facts stored with their record, and read back",
      d_tests_expr_diag_facts, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_diag_stream",
      "the streaming hook: each diagnostic with its notes",
      d_tests_expr_diag_stream, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_diag_carry",
      "what a sink's diagnostics carry, and the run's switches",
      d_tests_expr_diag_carry, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_one_source",
      "each message is its row's template written from its facts",
      d_tests_expr_one_source, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_expr_diag_print",
      "a sink printed to stdout, line by line",
      d_tests_expr_diag_print, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_expr_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_parse_expr_blocks[] =
{
    { "term",
      "the term and the signature",
      d_tests_parse_expr_term_rows,
      sizeof(d_tests_parse_expr_term_rows) /
          sizeof(d_tests_parse_expr_term_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "languages",
      "four languages built on the core, each a table",
      d_tests_parse_expr_languages_rows,
      sizeof(d_tests_parse_expr_languages_rows) /
          sizeof(d_tests_parse_expr_languages_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "parsing",
      "the parser: stopping, sub-parses, hooks, errors, limits",
      d_tests_parse_expr_parsing_rows,
      sizeof(d_tests_parse_expr_parsing_rows) /
          sizeof(d_tests_parse_expr_parsing_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "output",
      "rendering, folds, walks and places",
      d_tests_parse_expr_output_rows,
      sizeof(d_tests_parse_expr_output_rows) /
          sizeof(d_tests_parse_expr_output_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "sources",
      "the default scanner and the caller's scratch",
      d_tests_parse_expr_sources_rows,
      sizeof(d_tests_parse_expr_sources_rows) /
          sizeof(d_tests_parse_expr_sources_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "reporting",
      "diagnostics: their tables, templates, facts and hooks",
      d_tests_parse_expr_reporting_rows,
      sizeof(d_tests_parse_expr_reporting_rows) /
          sizeof(d_tests_parse_expr_reporting_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// d_tests_parse_expr_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parse_expr_module =
{
    "parse_expr",
    "parse/expr: expression core v2's C core",
    d_tests_parse_expr_blocks,
    sizeof(d_tests_parse_expr_blocks) / sizeof(d_tests_parse_expr_blocks[0]),
    d_tests_expr_settle,
    d_tests_expr_unsettle,
    NULL
};

/**
 * @brief The suite's provider.
 *
 * @return the suite's spec, statically allocated.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_parse_expr_spec(void)
{
    return &d_tests_parse_expr_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_PARSE_EXPR_TESTS_H
