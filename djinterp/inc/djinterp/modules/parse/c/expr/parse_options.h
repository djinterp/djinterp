/*******************************************************************************
* djinterp [parse.expr]                                          parse_options.h
*
* Expression core v2: the parser's options.
*   What a caller fills in and passes to d_parse_expr_parse
* (dj_parse_expr_options), with the constants its members take - the error
* orders, the limits, the option flags - and the settings an option of 0
* stands for: dj_parse_expr_settings, read by d_parse_expr_settings, from the
* reader d_parse_expr_settings_from installs or else the knobs.
*
* HOW TO USE
* ----------
*   Zero a dj_parse_expr_options, set what differs, and pass it to
* d_parse_expr_parse (parse.h, which includes this header):
*         struct dj_parse_expr_options options;
*         memset(&options, 0, sizeof(options));
*         options.flags = D_PARSE_EXPR_OPTION_STOP;
*
* OPTIONS
* -------
*   dj_parse_expr_options: the depth guard, the error allowance, the starting
* mode, the error order, the flags (the stop option among them), the source's
* id and text, a check after the grammar, and the caller's scratch
* (d_parse_expr_scratch_size). A depth, allowance or order of 0 stands for the
* setting in force: the djin `parse`'s row once d_parse_register has run
* (settings.h), else its knob.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_EXPR_MAX_DEPTH, D_CFG_PARSE_EXPR_MAX_ERRORS and
* D_CFG_PARSE_EXPR_ERROR_ORDER set the defaults (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/expr/parse_options.h
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Settings
         1.  Error orders
         2.  Limits
         3.  Option flags
2.  TYPES
    -----
    1.  Options and settings
         1.  dj_parse_expr_check_fn
         2.  dj_parse_expr_options
         3.  dj_parse_expr_settings
         4.  dj_parse_expr_settings_fn
3.  THE SETTINGS IN FORCE
    ---------------------
*/

#ifndef DJINTERP_C_PARSE_EXPR_PARSE_OPTIONS_H
#define DJINTERP_C_PARSE_EXPR_PARSE_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_CFG_PARSE_EXPR_*
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


// forward declarations
struct dj_parse_expr_term;
struct dj_parse_diag_sink;

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Settings
//------------------------------------------------------------------------------
// 1.1.1
// Error orders
//   constant: which of a parse's errors is the error. LEFTMOST: the one
// further left, ties to the first found; STRUCTURE_FIRST: the leftmost of the
// unclosed, unopened and mismatched where there is one, as math's parser
// layer orders them today. DEFAULT: the knob's.
// D_PARSE_EXPR_ORDER_DEFAULT
//   constant: the error order the knob chooses.
#define D_PARSE_EXPR_ORDER_DEFAULT          0u
// D_PARSE_EXPR_ORDER_LEFTMOST
//   constant: the error further left is the error, ties to the first found.
#define D_PARSE_EXPR_ORDER_LEFTMOST         1u
// D_PARSE_EXPR_ORDER_STRUCTURE_FIRST
//   constant: the leftmost unclosed, unopened or mismatched bracket is the
// error, where there is one.
#define D_PARSE_EXPR_ORDER_STRUCTURE_FIRST  2u

// 1.1.2
// Limits
//   constant: a `max_depth` that leaves only memory as the bound; the most
// errors a parse may be allowed, the bound of the setting for it.
// D_PARSE_EXPR_DEPTH_UNBOUNDED
//   constant: a `max_depth` that leaves only memory as the bound.
#define D_PARSE_EXPR_DEPTH_UNBOUNDED    0xFFFFFFFFu
// D_PARSE_EXPR_ERRORS_MAX
//   constant: the most errors a parse may be allowed.
#define D_PARSE_EXPR_ERRORS_MAX         0xFFFFu

// 1.1.3
// Option flags
//   constant: STOP: a token the expression cannot go on with ends it, left
// unread in the result's `next`, where it would otherwise be an error. That is
// how a statement's parser hands an expression to the core and takes back the
// `;`, the newline, the `)` of its own `if (` or the next statement's word.
// Inside an open bracket it is still an error: the bracket is never closed.
// D_PARSE_EXPR_OPTION_STOP
//   constant: a token the expression cannot go on with ends it, left unread in
// the result's `next`.
#define D_PARSE_EXPR_OPTION_STOP        0x01u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Options and settings
//------------------------------------------------------------------------------
// 2.1.1
// dj_parse_expr_check_fn
//   type: the language's check of each application as it is built. Returns
// true to keep it; false to refuse it, having reported why into the sink
// (the parser then counts it as an error).
typedef bool (*dj_parse_expr_check_fn)(
    void*                            _ctx,
    const struct dj_parse_expr_term* _term,
    uint32_t                         _node,
    struct dj_parse_diag_sink*       _sink);

// 2.1.2
// dj_parse_expr_options
//   struct: the run-time settings, each 0 for the setting in force: the
// `parse` group's row once d_parse_register has run (settings.h), and the
// knob's default otherwise (d_parse_expr_settings). `max_depth`
// is 1 to D_PARSE_EXPR_NODE_DEPTH_MAX, or D_PARSE_EXPR_DEPTH_UNBOUNDED: a
// guard between them is refused, as no node records a depth past the first.
// `max_errors` is 1 to D_PARSE_EXPR_ERRORS_MAX; more is refused. `mode` is
// the mode the parse runs in, one bit, and 1 where 0 is given: a role's
// `modes` is a set of these bits, so a hook that reads in a mode of its own
// gives another bit (2, 4, ...). `text`, where given, is the source text, for
// the messages' quotations and the default renderer; `source_id` goes into
// every span. `scratch`, where given, is `scratch_size` bytes of the
// caller's, aligned as malloc's, which the parser's stacks start in when it
// holds more than their own rooms in its frame: with the heap they grow past
// it, and without the heap a scratch of d_parse_expr_scratch_size(tokens)
// lets a parse of that many tokens finish. It must not be shared by two
// parses at once.
struct dj_parse_expr_options
{
    uint32_t               max_depth;
    uint32_t               max_errors;
    uint32_t               mode;
    uint8_t                error_order;
    uint8_t                flags;
    uint8_t                reserved[2];
    uint32_t               source_id;
    const char*            text;
    size_t                 text_length;
    dj_parse_expr_check_fn check;
    void*                  check_ctx;
    void*                  scratch;
    size_t                 scratch_size;
};

// 2.1.3
// dj_parse_expr_settings
//   struct: what an option of 0 stands for when a parse starts: the depth
// guard, the error allowance and the error order, each valid as an option's.
struct dj_parse_expr_settings
{
    uint32_t max_depth;
    uint32_t max_errors;
    uint8_t  error_order;
    uint8_t  reserved[3];
};

// 2.1.4
// dj_parse_expr_settings_fn
//   type: a reader of the settings in force, which d_parse_register installs
// (settings.h); it fills every member.
typedef void (*dj_parse_expr_settings_fn)(
    struct dj_parse_expr_settings* _settings);


//==============================================================================
// 3.  THE SETTINGS IN FORCE
//==============================================================================

/**
 * @brief The settings an option of 0 stands for, now: the reader's, once
 *        one is installed, and the knobs' otherwise.
 *
 * @param[out] _settings  the settings; may not be NULL.
 */
void
d_parse_expr_settings(
    struct dj_parse_expr_settings* _settings
);

/**
 * @brief Installs the reader an option of 0 consults; NULL goes back to the
 *        knobs.
 *
 * @note d_parse_register installs parse's group's.
 * @note Shared by every parse in the program, so it is installed before the
 *       program starts its threads, as a djin is registered (the
 *       settings' "configure, then run"); a parse never writes it.
 *
 * @param[in] _reader  the reader, or NULL.
 */
void
d_parse_expr_settings_from(
    dj_parse_expr_settings_fn _reader
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_EXPR_PARSE_OPTIONS_H
