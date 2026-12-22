/*******************************************************************************
* djinterp [parse.expr]                                                 render.h
*
* Expression core v2: the renderer, a term written back as text.
*   Brackets go where reading the text back would group otherwise, and
* nowhere else: the renderer asks, for each child, the parser's own rule -
* would the operator after the child, or the child's own operator, group
* otherwise than the term says - so that what it writes reads back as the
* same term. A chain is written as the chain, `a < b <= c`; a flattened run
* with its operator between each operand; a juxtaposed node with its
* operator's spelling, which for an operator spelled "" is a space.
*   Text goes out through a write function, which a stream takes, or
* into a buffer. Nothing recurses: a task stack of the renderer's own holds
* what is still to be written.
*
* HOW TO USE
* ----------
*   d_parse_expr_render writes a term through a write function;
* d_parse_expr_render_buffer writes it into a buffer. Both write brackets only
* where reading the text back would group otherwise.
*
* OPTIONS
* -------
*   dj_parse_expr_render_options, in render_options.h, which this header
* includes: the atom writer for the leaves, the source text they point into,
* the spelling of a hole, and the flags.
*
* CONFIGURATION
* -------------
*   Built only with D_CFG_PARSE_EXPR_RENDER on (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/expr/render.h
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.04
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Rendering
*/

#ifndef DJINTERP_C_PARSE_EXPR_RENDER_H
#define DJINTERP_C_PARSE_EXPR_RENDER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_EXPR_RENDER
#include "./signature.h"               // dj_parse_expr_signature
#include "./term.h"                    // dj_parse_expr_term
#include "./render_options.h"          // dj_parse_expr_render_options
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t

#if (D_INTERNAL_PARSE_EXPR_RENDER == 1)


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 1.1    Rendering
//------------------------------------------------------------------------------
/**
 * @brief Writes a subtree as text.
 *
 * @param[in] _signature  the sealed signature the term was read by.
 * @param[in] _term       the term.
 * @param[in] _root       the subtree's root.
 * @param[in] _options    how; may be NULL for the defaults.
 * @param[in] _write      where the text goes.
 * @param[in] _write_ctx  its context.
 * @return true when the whole text was written; false where an argument is
 *         wrong, an operator is not in the signature, a write or the atom
 *         writer failed, or the task stack could not grow.
 */
bool
d_parse_expr_render(
    const struct dj_parse_expr_signature*      _signature,
    const struct dj_parse_expr_term*           _term,
    uint32_t                                   _root,
    const struct dj_parse_expr_render_options* _options,
    dj_parse_expr_write_fn                     _write,
    void*                                      _write_ctx
);

/**
 * @brief Writes a subtree as text into a buffer, as snprintf writes.
 *
 * @param[in]  _signature  the sealed signature the term was read by.
 * @param[in]  _term       the term.
 * @param[in]  _root       the subtree's root.
 * @param[in]  _options    how; may be NULL for the defaults.
 * @param[out] _out        the buffer; may be NULL with a size 0.
 * @param[in]  _size       its size; the text is cut to fit, NUL-terminated
 *                         where the size is not 0.
 * @return the whole text's length, without its NUL, or (size_t)-1 where it
 *         could not be rendered.
 */
size_t
d_parse_expr_render_buffer(
    const struct dj_parse_expr_signature*      _signature,
    const struct dj_parse_expr_term*           _term,
    uint32_t                                   _root,
    const struct dj_parse_expr_render_options* _options,
    char*                                      _out,
    size_t                                     _size
);

D_EXTERN_C_END

#endif  // D_INTERNAL_PARSE_EXPR_RENDER


#endif  // DJINTERP_C_PARSE_EXPR_RENDER_H
