/*******************************************************************************
* djinterp [utility]                                          layout_interpret.h
*
* The interpreter for a layout tree: how one becomes a rendered document,
* driving a document renderer.
*   This is the C++ layout_interpret.hpp (cpp/util/document/layout/) in C,
* and a suite holds the two to one call log for the same tree. As there, two
* levels meet and stay apart: a construct's STRUCTURAL lowering, "a section
* gives a heading then its children; a clearpage breaks the page", is the
* dialect's, in its signature; how a heading looks in PDF or HTML is the
* renderer's.
*   THE SIGNATURE is a dialect's table of descriptors, one per construct: the
* fewest children it expects, whether it starts a page, whether it is in the
* outline, whether it is numbered, its keyword, and its lowering. A construct
* with no descriptor, or no lowering, renders its children in order.
*   THE PIPELINE (d_layout_render_document): number the tree, collect its
* outline, then emit it between the document's begin and end.
*   NUMBERING is top-down: in each run of siblings, a numbered construct takes
* the next number, `1`, `2`, or under a numbered parent `1.1`, `1.2`, and its
* bag takes `number`, `level` (its depth, 1 outermost) and `anchor`
* (`sec-` and the number); a construct that is not numbered passes its
* parent's number and depth to its children, whose count starts afresh.
*   THE OUTLINE lists every construct the signature puts in it, in document
* order, with its number, title and anchor (empty when absent) and its level.
*   EMITTING. The C++ folds the tree to a deferred action, so a parent can
* open before its children and close after them; here a lowering is given
* its children as a handle, and emits them, or one of them, when it chooses.
* A leaf is a paragraph with the leaf's hints: a body reference's content as
* the resolver renders it, or `[unresolved: name]` when it does not know the
* name; a metadata reference's value, or an empty one; a literal's text.
*
* HOW TO USE
* ----------
*   A dialect gives a struct dj_layout_signature over its descriptors (see
* report_dialect.h). Render a tree with d_layout_render_document, giving a
* resolver for its body references and a metadata bag; or run the passes
* yourself with d_layout_renumber, d_layout_outline and d_layout_emit.
*
* OPTIONS
* -------
*   The signature, the resolver and the metadata of each render.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/layout/layout_interpret.h
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OUTLINE
    -----------
    1.  dj_layout_outline_entry
    2.  dj_layout_outline
    3.  d_layout_outline_free
2.  THE CONTEXT
    -----------
    1.  dj_layout_resolve_fn
    2.  dj_layout_render_ctx
    3.  dj_layout_children
    4.  d_layout_children_count
    5.  d_layout_emit_child
    6.  d_layout_emit_children
3.  THE SIGNATURE
    -------------
    1.  dj_layout_lower_fn
    2.  dj_layout_descriptor
    3.  dj_layout_signature
    4.  d_layout_signature_describe
    5.  d_layout_parse_level
4.  THE PASSES
    ----------
    1.  d_layout_renumber
    2.  d_layout_outline
    3.  d_layout_emit
    4.  d_layout_render_document
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_LAYOUT_INTERPRET_H
#define DJINTERP_C_UTIL_DOCUMENT_LAYOUT_INTERPRET_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../djinterp.h"       // framework root
#include "../document_attributes.h"  // dj_doc_attributes
#include "../document_renderer.h"    // dj_doc_renderer
#include "./layout.h"                // dj_layout_node, dj_layout_atom
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t


D_EXTERN_C_BEGIN

// forward declarations
struct dj_layout_signature;  // defined in 3; 2's children point at one


//==============================================================================
// 1.  THE OUTLINE
//==============================================================================

// 1.1    dj_layout_outline_entry
//------------------------------------------------------------------------------
// dj_layout_outline_entry
//   struct: DOutlineEntry: a construct's number, title and anchor, each
// owned and never NULL, and its nesting level, 1 outermost.
struct dj_layout_outline_entry
{
    char*  number;
    char*  title;
    char*  anchor;
    size_t level;
};

// 1.2    dj_layout_outline
//------------------------------------------------------------------------------
// dj_layout_outline
//   struct: the entries in document order, how many there are, and how many
// there is room for. A zeroed outline is an empty one.
struct dj_layout_outline
{
    struct dj_layout_outline_entry* entries;
    size_t                          count;
    size_t                          capacity;
};

// 1.3    d_layout_outline_free
//------------------------------------------------------------------------------
/**
 * @brief Releases an outline's entries, and zeroes it; it cannot fail.
 *
 * @param[in,out] _outline  the outline, or NULL.
 */
void
d_layout_outline_free(
    struct dj_layout_outline* _outline
);


//==============================================================================
// 2.  THE CONTEXT
//==============================================================================

// 2.1    dj_layout_resolve_fn
//------------------------------------------------------------------------------
// dj_layout_resolve_fn
//   type: DContentResolver: renders the content a body reference names
// through the renderer and sets `_found` to 1, or sets it to 0 and renders
// nothing for a name it does not know; 1, or 0 when a call failed.
typedef int32_t (*dj_layout_resolve_fn)(void*                         _context,
                                        const struct dj_layout_atom*  _ref,
                                        const struct dj_doc_renderer* _renderer,
                                        int32_t*                      _found);

// 2.2    dj_layout_render_ctx
//------------------------------------------------------------------------------
// dj_layout_render_ctx
//   struct: DRenderCtx: the resolver and what it is given, or NULL for none,
// which leaves every body reference unresolved; the metadata, or NULL for
// none; the outline the toc reads, or NULL for none; and the heading level
// of a top section, 1 as the C++'s is, which no lowering here reads.
struct dj_layout_render_ctx
{
    dj_layout_resolve_fn            body;
    void*                           body_context;
    const struct dj_doc_attributes* metadata;
    const struct dj_layout_outline* outline;
    size_t                          base_level;
};

// 2.3    dj_layout_children
//------------------------------------------------------------------------------
// dj_layout_children
//   struct: a lowering's children, ready to emit: the nodes, the signature
// and the context they are emitted with. A lowering reads it; it does not
// make one.
struct dj_layout_children
{
    const struct dj_layout_nodes*      nodes;
    const struct dj_layout_signature*  signature;
    const struct dj_layout_render_ctx* ctx;
};

// 2.4    d_layout_children_count
//------------------------------------------------------------------------------
/**
 * @brief How many children a lowering was given; it cannot fail.
 *
 * @param[in] _children  the children, or NULL.
 *
 * @return the count.
 */
size_t
d_layout_children_count(
    const struct dj_layout_children* _children
);

// 2.5    d_layout_emit_child
//------------------------------------------------------------------------------
/**
 * @brief Emits one child, and everything under it, through a renderer.
 *
 * @param[in] _children  the children.
 * @param[in] _index     which one.
 * @param[in] _renderer  the renderer, which need not be the lowering's.
 *
 * @return 1, or 0 when a pointer is null, the index is out of range, or a
 *         call, the resolver or a lowering failed.
 */
int32_t
d_layout_emit_child(
    const struct dj_layout_children* _children,
    size_t                           _index,
    const struct dj_doc_renderer*    _renderer
);

// 2.6    d_layout_emit_children
//------------------------------------------------------------------------------
/**
 * @brief Emits every child in order, stopping at the first that fails.
 *
 * @param[in] _children  the children.
 * @param[in] _renderer  the renderer.
 *
 * @return as d_layout_emit_child.
 */
int32_t
d_layout_emit_children(
    const struct dj_layout_children* _children,
    const struct dj_doc_renderer*    _renderer
);


//==============================================================================
// 3.  THE SIGNATURE
//==============================================================================

// 3.1    dj_layout_lower_fn
//------------------------------------------------------------------------------
// dj_layout_lower_fn
//   type: layout_lowering: renders a construct, its parameters in its bag,
// through the renderer, emitting its children where it chooses; 1, or 0
// when a call failed.
typedef int32_t (*dj_layout_lower_fn)(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx);

// 3.2    dj_layout_descriptor
//------------------------------------------------------------------------------
// dj_layout_descriptor
//   struct: DLayoutDescriptor, with the construct it describes, which the
// C++ keeps as the signature's key: the fewest children it expects; whether
// it starts a page, which is advisory; whether it is in the outline;
// whether it is numbered; its keyword; and its lowering, or NULL for its
// children in order.
struct dj_layout_descriptor
{
    int32_t            op;
    uint32_t           min_arity;
    int32_t            starts_new_page;
    int32_t            in_outline;
    int32_t            numbered;
    const char*        spelling;
    dj_layout_lower_fn lower;
};

// 3.3    dj_layout_signature
//------------------------------------------------------------------------------
// dj_layout_signature
//   struct: DLayoutSignature: a dialect's descriptors, borrowed, and how many
// there are.
struct dj_layout_signature
{
    const struct dj_layout_descriptor* entries;
    size_t                             count;
};

// 3.4    d_layout_signature_describe
//------------------------------------------------------------------------------
/**
 * @brief describe: the first descriptor of a construct; it cannot fail.
 *
 * @param[in] _signature  the signature, or NULL for none.
 * @param[in] _op         the construct.
 *
 * @return the descriptor, or NULL when there is none.
 */
const struct dj_layout_descriptor*
d_layout_signature_describe(
    const struct dj_layout_signature* _signature,
    int32_t                           _op
);

// 3.5    d_layout_parse_level
//------------------------------------------------------------------------------
/**
 * @brief parse_level: a `level` hint's leading decimal digits as a number,
 *        which wraps as the C++'s size_t does; 1 for none, or for 0; it
 *        cannot fail.
 *
 * @param[in] _token  the hint, or NULL.
 *
 * @return the level.
 */
size_t
d_layout_parse_level(
    const char* _token
);


//==============================================================================
// 4.  THE PASSES
//==============================================================================

// 4.1    d_layout_renumber
//------------------------------------------------------------------------------
/**
 * @brief renumber: copies a tree, writing `number`, `level` and `anchor`
 *        into each numbered construct's bag, as the C++'s does.
 *
 * @param[in]  _doc        the tree.
 * @param[in]  _signature  the dialect's signature.
 * @param[out] _out        the numbered copy.
 *
 * @return 1, or 0 when a pointer is null or memory could not be had, in
 *         which case the copy is zeroed.
 */
int32_t
d_layout_renumber(
    const struct dj_layout_node*      _doc,
    const struct dj_layout_signature* _signature,
    struct dj_layout_node*            _out
);

// 4.2    d_layout_outline
//------------------------------------------------------------------------------
/**
 * @brief outline: the entries of the constructs the signature puts in the
 *        outline, in document order.
 *
 * @param[in]  _doc        the tree, numbered or not.
 * @param[in]  _signature  the dialect's signature.
 * @param[out] _out        the outline.
 *
 * @return 1, or 0 when a pointer is null or memory could not be had, in
 *         which case the outline is zeroed.
 */
int32_t
d_layout_outline(
    const struct dj_layout_node*      _doc,
    const struct dj_layout_signature* _signature,
    struct dj_layout_outline*         _out
);

// 4.3    d_layout_emit
//------------------------------------------------------------------------------
/**
 * @brief emit, run: renders a tree through a renderer, each construct by
 *        its lowering and each leaf as a paragraph.
 *
 * @param[in] _doc        the tree.
 * @param[in] _signature  the dialect's signature, or NULL for none.
 * @param[in] _ctx        the resolver, metadata and outline, or NULL for
 *                        none.
 * @param[in] _renderer   the renderer.
 *
 * @return 1, or 0 when a pointer is null, memory could not be had, or a
 *         call, the resolver or a lowering failed; emission stops there.
 */
int32_t
d_layout_emit(
    const struct dj_layout_node*       _doc,
    const struct dj_layout_signature*  _signature,
    const struct dj_layout_render_ctx* _ctx,
    const struct dj_doc_renderer*      _renderer
);

// 4.4    d_layout_render_document
//------------------------------------------------------------------------------
/**
 * @brief render_document: numbers a tree, collects its outline and emits
 *        it, between the document's begin, with no hints, and its end.
 *
 * @param[in] _doc           the tree.
 * @param[in] _signature     the dialect's signature.
 * @param[in] _body          the resolver, or NULL for none.
 * @param[in] _body_context  what the resolver is given.
 * @param[in] _metadata      the metadata, or NULL for none.
 * @param[in] _renderer      the renderer.
 *
 * @return 1, or 0 when a pointer is null, memory could not be had, or a
 *         call, the resolver or a lowering failed.
 */
int32_t
d_layout_render_document(
    const struct dj_layout_node*      _doc,
    const struct dj_layout_signature* _signature,
    dj_layout_resolve_fn              _body,
    void*                             _body_context,
    const struct dj_doc_attributes*   _metadata,
    const struct dj_doc_renderer*     _renderer
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_LAYOUT_INTERPRET_H
