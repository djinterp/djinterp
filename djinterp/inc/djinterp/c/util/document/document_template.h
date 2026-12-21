/*******************************************************************************
* djinterp [utility]                                         document_template.h
*
* A document skeleton with named holes: elements whose text carries `{key}`
* placeholders, bound to data when it is rendered, and streamed through any
* document renderer.
*   This is the C++ DDocumentTemplate, its elements and render_template
* (cpp/util/document/document_template.hpp) in C, and a suite holds the two
* to one call log for the same skeleton and data.
*   AN ELEMENT is one of the renderer's calls, a heading, a paragraph, a
* pair, a rule, space, a page break, a list or a table, or one of two more:
* a repeat, whose children are rendered once for each item of a named
* sequence, and a slot, a named hole the caller fills by rendering into it.
* An element's text, and a pair's value, are placeholder text (see
* c/text/text_placeholder.h); its style name becomes a `style` hint after
* its own hints, which a renderer with styles resolves and others drop.
*   BINDINGS answer a key with its text. Inside a repeat, and in a table's
* rows, a key `scope.field` is answered by the item's bindings with `field`,
* and every other key by the bindings outside; scopes nest. With no bindings
* at all, text is written as it stands, its placeholders and escaped braces
* untouched, as the C++'s is.
*   A table's columns are children: each one's text is its header and its
* value the placeholder text of its cell, rendered once per item of the
* table's sequence in that item's scope. A table with no sequence has a header
* and no rows.
*   A sequence or slot the caller does not know renders as nothing.
*
* HOW TO USE
* ----------
*   Start a struct dj_doc_template with d_doc_template_init; add elements to
* d_doc_template_elements with the d_doc_elements_add_ functions, and to a
* list's, a repeat's or a table's children the same way; set its frame's
* hints with d_doc_template_frame. Bind data in a struct
* dj_doc_template_context: values, such as d_doc_bindings_over_bag's, and
* the sequences and slots the skeleton names. Render with
* d_doc_render_template, and end with d_doc_template_free.
*
* OPTIONS
* -------
*   Each element's text, style, hints and the like; the bindings, sequences
* and slots of each render.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_template.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BINDINGS
    --------
    1.  dj_doc_bindings
    2.  dj_doc_sequence
    3.  dj_doc_sequence_fn
    4.  dj_doc_slot_fn
    5.  dj_doc_template_context
    6.  d_doc_bindings_over_bag
2.  ELEMENTS
    --------
    1.  dj_doc_element_kind
    2.  dj_doc_elements
    3.  dj_doc_template_element
    4.  dj_doc_template
3.  BUILDING
    --------
    1.  d_doc_template_init
    2.  d_doc_template_free
    3.  d_doc_template_elements
    4.  d_doc_template_frame
    5.  d_doc_elements_add
    6.  d_doc_elements_add_heading
    7.  d_doc_elements_add_paragraph
    8.  d_doc_elements_add_key_value
    9.  d_doc_elements_add_rule
    10. d_doc_elements_add_space
    11. d_doc_elements_add_page_break
    12. d_doc_elements_add_list
    13. d_doc_elements_add_repeat
    14. d_doc_elements_add_table
    15. d_doc_elements_add_column
    16. d_doc_elements_add_slot
4.  RENDERING
    ---------
    1.  d_doc_render_elements
    2.  d_doc_render_template
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_TEMPLATE_H
#define DJINTERP_C_UTIL_DOCUMENT_TEMPLATE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"               // framework root
#include "../../dstring.h"                // dj_string
#include "../../text/text_placeholder.h"  // dj_text_placeholder_fn
#include "./document_attributes.h"        // dj_doc_attributes
#include "./document_renderer.h"          // dj_doc_renderer
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

// forward declarations
struct dj_doc_template_element;  // 2.2's list names it before 2.3 defines it


//==============================================================================
// 1.  BINDINGS
//==============================================================================

// 1.1    dj_doc_bindings
//------------------------------------------------------------------------------
// dj_doc_bindings
//   struct: DBindingEnv: a lookup that appends a key's text, or nothing for
// a key it does not know, and what it is given. A NULL lookup is no
// bindings at all.
struct dj_doc_bindings
{
    dj_text_placeholder_fn lookup;
    void*                  context;
};

// 1.2    dj_doc_sequence
//------------------------------------------------------------------------------
// dj_doc_sequence
//   struct: DSequenceEnv: how many items a sequence has, and `at`, which
// fills an item's bindings, 1, or 0 when it failed, called for each item in
// order with `context`. A NULL `at` is a sequence of nothing.
struct dj_doc_sequence
{
    size_t  count;
    int32_t (*at)(void*                   _context,
                  size_t                  _index,
                  struct dj_doc_bindings* _item);
    void*   context;
};

// 1.3    dj_doc_sequence_fn
//------------------------------------------------------------------------------
// dj_doc_sequence_fn
//   type: DSequenceLookup: fills the sequence a name names, 1, or 0 for a
// name it does not know.
typedef int32_t (*dj_doc_sequence_fn)(void*                   _context,
                                      const char*             _name,
                                      struct dj_doc_sequence* _out);

// 1.4    dj_doc_slot_fn
//------------------------------------------------------------------------------
// dj_doc_slot_fn
//   type: DSlotFiller: renders what a slot's name names through the
// renderer; 1, also for a name it does not know, which leaves a hole, or 0
// when a call failed.
typedef int32_t (*dj_doc_slot_fn)(void*                         _context,
                                  const char*                   _name,
                                  const struct dj_doc_renderer* _renderer);

// 1.5    dj_doc_template_context
//------------------------------------------------------------------------------
// dj_doc_template_context
//   struct: DTemplateContext: the values, the sequences and the slots of a
// render, each with what it is given; NULL functions are none.
struct dj_doc_template_context
{
    struct dj_doc_bindings values;
    dj_doc_sequence_fn     sequences;
    void*                  sequences_context;
    dj_doc_slot_fn         slots;
    void*                  slots_context;
};

// 1.6    d_doc_bindings_over_bag
//------------------------------------------------------------------------------
/**
 * @brief Gives bindings over a hint bag, map_bindings' case: a key is
 *        answered by its value in the bag, and nothing when absent; it
 *        cannot fail.
 *
 * @param[in] _bag  the bag; it must outlive the bindings.
 *
 * @return the bindings.
 */
struct dj_doc_bindings
d_doc_bindings_over_bag(
    const struct dj_doc_attributes* _bag
);


//==============================================================================
// 2.  ELEMENTS
//==============================================================================

// 2.1    dj_doc_element_kind
//------------------------------------------------------------------------------
// dj_doc_element_kind
//   enum: what an element renders. Values are DElementKind's.
enum dj_doc_element_kind
{
    D_DOC_ELEMENT_HEADING    = 0,
    D_DOC_ELEMENT_PARAGRAPH  = 1,
    D_DOC_ELEMENT_KEY_VALUE  = 2,
    D_DOC_ELEMENT_RULE       = 3,
    D_DOC_ELEMENT_SPACE      = 4,
    D_DOC_ELEMENT_PAGE_BREAK = 5,
    D_DOC_ELEMENT_LIST       = 6,
    D_DOC_ELEMENT_TABLE      = 7,
    D_DOC_ELEMENT_REPEAT     = 8,
    D_DOC_ELEMENT_SLOT       = 9
};

// 2.2    dj_doc_elements
//------------------------------------------------------------------------------
// dj_doc_elements
//   struct: elements in order, each allocated alone, so that a pointer to
// one stays good as others are added. Its members are its own.
struct dj_doc_elements
{
    struct dj_doc_template_element** items;
    size_t                           count;
    size_t                           capacity;
};

// 2.3    dj_doc_template_element
//------------------------------------------------------------------------------
// dj_doc_template_element
//   struct: DTemplateElement: its kind; its text and a pair's value, which
// are placeholder text; its style name; a heading's level; space's amount, in
// points; whether a list is numbered; the sequence a repeat or table reads,
// and the scope its items' fields are named under; hints given with every
// call it makes, which are not placeholder text; and its children: a list's
// items, a repeat's body, a table's columns. A NULL string is empty. Its
// members are its own.
struct dj_doc_template_element
{
    int32_t                  kind;
    char*                    text;
    char*                    secondary;
    char*                    style;
    size_t                   level;
    double                   amount;
    int32_t                  ordered;
    char*                    sequence;
    char*                    scope;
    struct dj_doc_attributes attrs;
    struct dj_doc_elements   children;
};

// 2.4    dj_doc_template
//------------------------------------------------------------------------------
// dj_doc_template
//   struct: DDocumentTemplate: the skeleton's elements, and the hints the
// document's frame is opened with, which are not placeholder text. Its
// members are its own.
struct dj_doc_template
{
    struct dj_doc_elements   elements;
    struct dj_doc_attributes frame;
};


//==============================================================================
// 3.  BUILDING
//==============================================================================

// 3.1    d_doc_template_init
//------------------------------------------------------------------------------
/**
 * @brief Starts a skeleton, empty; it cannot fail.
 *
 * @param[out] _template  the skeleton.
 */
void
d_doc_template_init(
    struct dj_doc_template* _template
);

// 3.2    d_doc_template_free
//------------------------------------------------------------------------------
/**
 * @brief Releases a skeleton, every element at every depth; it cannot fail.
 *
 * @param[in,out] _template  the skeleton, or NULL.
 */
void
d_doc_template_free(
    struct dj_doc_template* _template
);

// 3.3    d_doc_template_elements
//------------------------------------------------------------------------------
/**
 * @brief Gives the skeleton's elements, to add to; it cannot fail.
 *
 * @param[in] _template  the skeleton.
 *
 * @return its elements.
 */
struct dj_doc_elements*
d_doc_template_elements(
    struct dj_doc_template* _template
);

// 3.4    d_doc_template_frame
//------------------------------------------------------------------------------
/**
 * @brief Gives the frame's hints, to set; it cannot fail.
 *
 * @param[in] _template  the skeleton.
 *
 * @return its frame's bag.
 */
struct dj_doc_attributes*
d_doc_template_frame(
    struct dj_doc_template* _template
);

// 3.5    d_doc_elements_add
//------------------------------------------------------------------------------
/**
 * @brief Appends an element of a kind with DTemplateElement's defaults:
 *        empty strings, level 1, 6 points of space, not numbered, no hints
 *        and no children.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _kind      the kind.
 *
 * @return the element, to fill, or NULL when memory could not be had or
 *         `_elements` is NULL.
 */
struct dj_doc_template_element*
d_doc_elements_add(
    struct dj_doc_elements* _elements,
    int32_t                 _kind
);

// 3.6    d_doc_elements_add_heading
//------------------------------------------------------------------------------
/**
 * @brief tmpl_heading: a heading.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _level     its depth.
 * @param[in]     _text      its placeholder text.
 * @param[in]     _style     its style name, or NULL.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_heading(
    struct dj_doc_elements* _elements,
    size_t                  _level,
    const char*             _text,
    const char*             _style
);

// 3.7    d_doc_elements_add_paragraph
//------------------------------------------------------------------------------
/**
 * @brief tmpl_paragraph: a paragraph, or a list's item.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _text      its placeholder text.
 * @param[in]     _style     its style name, or NULL.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_paragraph(
    struct dj_doc_elements* _elements,
    const char*             _text,
    const char*             _style
);

// 3.8    d_doc_elements_add_key_value
//------------------------------------------------------------------------------
/**
 * @brief tmpl_key_value: a pair.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _key       its key's placeholder text.
 * @param[in]     _value     its value's placeholder text.
 * @param[in]     _style     its style name, or NULL.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_key_value(
    struct dj_doc_elements* _elements,
    const char*             _key,
    const char*             _value,
    const char*             _style
);

// 3.9    d_doc_elements_add_rule
//------------------------------------------------------------------------------
/**
 * @brief tmpl_rule: a rule.
 *
 * @param[in,out] _elements  the elements.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_rule(
    struct dj_doc_elements* _elements
);

// 3.10   d_doc_elements_add_space
//------------------------------------------------------------------------------
/**
 * @brief tmpl_space: vertical space.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _amount    the space, in points.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_space(
    struct dj_doc_elements* _elements,
    double                  _amount
);

// 3.11   d_doc_elements_add_page_break
//------------------------------------------------------------------------------
/**
 * @brief tmpl_page_break: a page break.
 *
 * @param[in,out] _elements  the elements.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_page_break(
    struct dj_doc_elements* _elements
);

// 3.12   d_doc_elements_add_list
//------------------------------------------------------------------------------
/**
 * @brief tmpl_list: a list, whose items are added to its children; each
 *        item's text and style are read, whatever its kind.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _ordered   non-zero for a numbered list.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_list(
    struct dj_doc_elements* _elements,
    int32_t                 _ordered
);

// 3.13   d_doc_elements_add_repeat
//------------------------------------------------------------------------------
/**
 * @brief tmpl_repeat: children, added to it, rendered once for each item of
 *        a sequence, the item's fields named `scope.field`.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _sequence  the sequence's name.
 * @param[in]     _scope     the scope, or NULL or "" for the sequence's
 *                           name.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_repeat(
    struct dj_doc_elements* _elements,
    const char*             _sequence,
    const char*             _scope
);

// 3.14   d_doc_elements_add_table
//------------------------------------------------------------------------------
/**
 * @brief tmpl_table: a table whose columns are added to its children with
 *        d_doc_elements_add_column, and whose rows are a sequence's items.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _sequence  the sequence's name, or NULL or "" for none.
 * @param[in]     _scope     the scope, or NULL or "" for the sequence's
 *                           name.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_table(
    struct dj_doc_elements* _elements,
    const char*             _sequence,
    const char*             _scope
);

// 3.15   d_doc_elements_add_column
//------------------------------------------------------------------------------
/**
 * @brief tmpl_column: one column of a table, its header and its cells'
 *        placeholder text, with its alignment as an `align` hint.
 *
 * @param[in,out] _columns  the table's children.
 * @param[in]     _header   the header's placeholder text.
 * @param[in]     _cell     each cell's placeholder text.
 * @param[in]     _align    the alignment, as an enum dj_text_align.
 * @param[in]     _style    its style name, or NULL.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_column(
    struct dj_doc_elements* _columns,
    const char*             _header,
    const char*             _cell,
    int32_t                 _align,
    const char*             _style
);

// 3.16   d_doc_elements_add_slot
//------------------------------------------------------------------------------
/**
 * @brief tmpl_slot: a named hole, which the render's slots fill.
 *
 * @param[in,out] _elements  the elements.
 * @param[in]     _name      the slot's name, not placeholder text.
 *
 * @return the element, or NULL when memory could not be had.
 */
struct dj_doc_template_element*
d_doc_elements_add_slot(
    struct dj_doc_elements* _elements,
    const char*             _name
);


//==============================================================================
// 4.  RENDERING
//==============================================================================

// 4.1    d_doc_render_elements
//------------------------------------------------------------------------------
/**
 * @brief render_elements: each element's call through the renderer, its
 *        text bound through the context; it stops at the first call that
 *        fails.
 *
 * @param[in] _elements  the elements.
 * @param[in] _context   the bindings, or NULL for none.
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when a pointer is NULL, memory could not be had, or a
 *         call, lookup or slot failed.
 */
int32_t
d_doc_render_elements(
    const struct dj_doc_elements*         _elements,
    const struct dj_doc_template_context* _context,
    const struct dj_doc_renderer*         _renderer
);

// 4.2    d_doc_render_template
//------------------------------------------------------------------------------
/**
 * @brief render_template: the frame opened with its hints, the elements,
 *        the frame closed.
 *
 * @param[in] _template  the skeleton.
 * @param[in] _context   the bindings, or NULL for none.
 * @param[in] _renderer  the renderer.
 *
 * @return as d_doc_render_elements.
 */
int32_t
d_doc_render_template(
    const struct dj_doc_template*         _template,
    const struct dj_doc_template_context* _context,
    const struct dj_doc_renderer*         _renderer
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_TEMPLATE_H
