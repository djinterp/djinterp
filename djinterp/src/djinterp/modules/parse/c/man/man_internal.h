/*******************************************************************************
* djinterp [parse.man]                                            man_internal.h
*
* What the renderer's sources share and no caller sees: the page's storage,
* its reports, the description's lookups and the build's state.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/man/man_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_INTERNAL_MAN_KNOWN_MAJOR
    2.  D_INTERNAL_MAN_KNOWN_MINOR
2.  TYPES
    -----
    1.  dj_internal_man_build
3.  OPERATIONS
    ----------
    1.  The page's storage
    2.  Reports
    3.  The description
    4.  Code spans
*/

#ifndef DJINTERP_C_PARSE_MAN_INTERNAL_H
#define DJINTERP_C_PARSE_MAN_INTERNAL_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/man/man.h"  // the page

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_INTERNAL_MAN_KNOWN_MAJOR
//------------------------------------------------------------------------------
// D_INTERNAL_MAN_KNOWN_MAJOR
//   constant: the description's major version the renderer reads.
#define D_INTERNAL_MAN_KNOWN_MAJOR  1u

// 1.2    D_INTERNAL_MAN_KNOWN_MINOR
//------------------------------------------------------------------------------
// D_INTERNAL_MAN_KNOWN_MINOR
//   constant: the newest minor of that major the renderer knows; every minor
// adds a member, so a newer one waits until the renderer learns it.
#define D_INTERNAL_MAN_KNOWN_MINOR  0u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_internal_man_build
//------------------------------------------------------------------------------
// dj_internal_man_build
//   struct: a page being built from a description: the page, the
// description and the command the page is of, the run's choices and the
// sink.
struct dj_internal_man_build
{
    struct dj_parse_man_page*          page;
    const struct dj_parse_man_help*    help;
    const struct dj_parse_man_options* options;
    struct dj_parse_diag_sink*         sink;
    uint32_t                           command;
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    The page's storage
//------------------------------------------------------------------------------
/**
 * @brief Adds a node under a parent, as its last child.
 *
 * @param[in,out] _page    the page.
 * @param[in]     _parent  the parent; D_PARSE_MAN_NO_NODE for the root.
 * @param[in]     _type    enum dj_parse_man_node.
 * @param[in]     _span    where it was read from.
 * @param[in,out] _sink    where a full storage is reported; may be NULL.
 * @return the node's index, or D_PARSE_MAN_NO_NODE where the storage is
 *         full.
 */
uint32_t
d_internal_man_add(
    struct dj_parse_man_page*  _page,
    uint32_t                   _parent,
    uint8_t                    _type,
    struct dj_parse_span       _span,
    struct dj_parse_diag_sink* _sink
);

/**
 * @brief Copies bytes into the page's text, with a NUL after them.
 *
 * @param[in,out] _page   the page.
 * @param[in]     _bytes  the bytes; may be NULL with 0.
 * @param[in]     _size   their count.
 * @param[in,out] _sink   where a full storage is reported; may be NULL.
 * @param[out]    _at     their offset; 0 for none.
 * @return true, or false where the storage is full.
 */
bool
d_internal_man_copy(
    struct dj_parse_man_page*  _page,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink,
    uint32_t*                  _at
);

/**
 * @brief Gives a node its text.
 *
 * @param[in,out] _page   the page.
 * @param[in]     _node   the node; D_PARSE_MAN_NO_NODE does nothing.
 * @param[in]     _bytes  the text.
 * @param[in]     _size   its bytes.
 * @param[in,out] _sink   where a full storage is reported; may be NULL.
 * @return true, or false where the storage is full.
 */
bool
d_internal_man_text(
    struct dj_parse_man_page*  _page,
    uint32_t                   _node,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink
);

/**
 * @brief Gives a node its info.
 *
 * @param[in,out] _page   the page.
 * @param[in]     _node   the node; D_PARSE_MAN_NO_NODE does nothing.
 * @param[in]     _bytes  the info.
 * @param[in]     _size   its bytes.
 * @param[in,out] _sink   where a full storage is reported; may be NULL.
 * @return true, or false where the storage is full.
 */
bool
d_internal_man_info(
    struct dj_parse_man_page*  _page,
    uint32_t                   _node,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink
);

/**
 * @brief Adds a node with its text, as d_internal_man_add and
 *        d_internal_man_text.
 *
 * @param[in,out] _page    the page.
 * @param[in]     _parent  the parent.
 * @param[in]     _type    enum dj_parse_man_node.
 * @param[in]     _bytes   the text.
 * @param[in]     _size    its bytes.
 * @param[in]     _span    where it was read from.
 * @param[in,out] _sink    where a full storage is reported; may be NULL.
 * @return the node's index, or D_PARSE_MAN_NO_NODE where the storage is
 *         full.
 */
uint32_t
d_internal_man_add_text(
    struct dj_parse_man_page*  _page,
    uint32_t                   _parent,
    uint8_t                    _type,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_span       _span,
    struct dj_parse_diag_sink* _sink
);

/**
 * @brief Adds bytes to the end of a node's text, so a text read in pieces
 *        stands whole: a literal block read a line at a time.
 *
 * @param[in,out] _page   the page.
 * @param[in]     _node   the node.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 * @param[in,out] _sink   where a full storage is reported; may be NULL.
 * @return true, or false where the storage is full.
 */
bool
d_internal_man_extend(
    struct dj_parse_man_page*  _page,
    uint32_t                   _node,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink
);

/**
 * @brief Moves a node, with its children, to be its parent's last child, so
 *        that sections can be put in their order once the prose is read.
 *
 * @param[in,out] _page  the page.
 * @param[in]     _node  a child of the page's node.
 */
void
d_internal_man_to_last(
    struct dj_parse_man_page* _page,
    uint32_t                  _node
);

// 3.2    Reports
//------------------------------------------------------------------------------
/**
 * @brief Counts a diagnostic on the page, and reports it where there is a
 *        sink, with its row's template.
 *
 * @param[in,out] _page      the page.
 * @param[in,out] _sink      the sink; may be NULL.
 * @param[in]     _severity  a dj_parse_severity value.
 * @param[in]     _code      enum dj_parse_man_diag.
 * @param[in]     _span      where.
 * @param[in]     _facts     its facts; may be NULL with 0.
 * @param[in]     _count     how many.
 */
void
d_internal_man_report(
    struct dj_parse_man_page*        _page,
    struct dj_parse_diag_sink*       _sink,
    int                              _severity,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _count
);

// 3.3    The description
//------------------------------------------------------------------------------
/**
 * @brief An object's member.
 *
 * @param[in] _help    the description.
 * @param[in] _object  the object; D_PARSE_JSON_NO_NODE finds nothing.
 * @param[in] _name    the member's name, NUL-terminated.
 * @return the member's value, or D_PARSE_JSON_NO_NODE.
 */
uint32_t
d_internal_man_member(
    const struct dj_parse_man_help* _help,
    uint32_t                        _object,
    const char*                     _name
);

/**
 * @brief A string's text.
 *
 * @param[in]  _help  the description.
 * @param[in]  _node  the value; D_PARSE_JSON_NO_NODE gives NULL.
 * @param[out] _size  its bytes; may be NULL.
 * @return the text, or NULL where the value is no string.
 */
const char*
d_internal_man_string(
    const struct dj_parse_man_help* _help,
    uint32_t                        _node,
    uint32_t*                       _size
);

/**
 * @brief A member's string, as d_internal_man_member and
 *        d_internal_man_string.
 *
 * @param[in]  _help    the description.
 * @param[in]  _object  the object.
 * @param[in]  _name    the member's name.
 * @param[out] _size    its bytes; may be NULL.
 * @return the text, or NULL where there is no such string.
 */
const char*
d_internal_man_member_string(
    const struct dj_parse_man_help* _help,
    uint32_t                        _object,
    const char*                     _name,
    uint32_t*                       _size
);

/**
 * @brief Whether a member is true.
 *
 * @param[in] _help    the description.
 * @param[in] _object  the object.
 * @param[in] _name    the member's name.
 * @return true where the member is there and is true.
 */
bool
d_internal_man_member_true(
    const struct dj_parse_man_help* _help,
    uint32_t                        _object,
    const char*                     _name
);

/**
 * @brief A value's node, for its kind, children and span.
 *
 * @param[in] _help  the description.
 * @param[in] _node  the value.
 * @return the node, or NULL for none.
 */
const struct dj_parse_json_node*
d_internal_man_json(
    const struct dj_parse_man_help* _help,
    uint32_t                        _node
);

// 3.4    Code spans
//------------------------------------------------------------------------------
/**
 * @brief The kind a mark's word names: "opt", "set", "env", "cmd", "file",
 *        "arg", "djin", "val" or "lit".
 *
 * @param[in]  _text  the word, between "{." and "}".
 * @param[in]  _size  its bytes.
 * @param[out] _kind  enum dj_parse_man_kind, where it names one.
 * @return true where it names a kind.
 */
bool
d_internal_man_mark(
    const char* _text,
    uint32_t    _size,
    uint8_t*    _kind
);

/**
 * @brief A code span's kind, read as the run's span modes say and checked
 *        against the description, reporting what it names wrongly.
 *
 * @param[in,out] _build   the build.
 * @param[in]     _text    the span.
 * @param[in]     _size    its bytes.
 * @param[in]     _marked  whether a mark follows it.
 * @param[in]     _mark    the mark's kind, where one does.
 * @param[in]     _span    where it is.
 * @return enum dj_parse_man_kind.
 */
uint8_t
d_internal_man_span_kind(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    bool                          _marked,
    uint8_t                       _mark,
    struct dj_parse_span          _span
);

#endif  // D_INTERNAL_PARSE_MAN


#endif  // DJINTERP_C_PARSE_MAN_INTERNAL_H
