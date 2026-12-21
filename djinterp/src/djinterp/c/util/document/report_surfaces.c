/*******************************************************************************
* djinterp [utility]                                           report_surfaces.c
*
* DReportDocument's calls over the layout cursor, and report_grammar's
* keywords as static tables.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/report_surfaces.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/document/report_surfaces.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Opens and closes a construct with no children.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _op      the construct.
 * @param[in]     _bag     its bag, or NULL.
 *
 * @return 1, or 0 as the cursor's calls.
 */
static int32_t
d_internal_report_closed(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
)
{
    if (!d_layout_cursor_open(_cursor,
                              _op,
                              _bag))
    {
        return 0;
    }

    return d_layout_cursor_close(_cursor);
}

// dj_internal_report_blocks
//   constant: report_grammar's block keywords, in its order.
static const struct dj_layout_block_word dj_internal_report_blocks[] =
{
    { "cover",     D_REPORT_OP_COVER     },
    { "clearpage", D_REPORT_OP_CLEARPAGE },
    { "toc",       D_REPORT_OP_TOC       },
    { "section",   D_REPORT_OP_SECTION   }
};

// dj_internal_report_leaves
//   constant: report_grammar's leaf keywords, in its order.
static const struct dj_layout_leaf_word dj_internal_report_leaves[] =
{
    { "content", D_LAYOUT_ATOM_BODY_REF },
    { "table",   D_LAYOUT_ATOM_BODY_REF }
};

// dj_internal_report_grammar
//   constant: the grammar over them, rooted at the body.
static const struct dj_layout_grammar dj_internal_report_grammar =
{
    dj_internal_report_blocks,
    sizeof(dj_internal_report_blocks) / sizeof(dj_internal_report_blocks[0]),
    dj_internal_report_leaves,
    sizeof(dj_internal_report_leaves) / sizeof(dj_internal_report_leaves[0]),
    D_REPORT_OP_BODY,
    "title"
};


//==============================================================================
// 2.  THE CURSOR
//==============================================================================

/*
d_report_cursor_init
  The body is the root.
*/
int32_t
d_report_cursor_init(
    struct dj_layout_cursor* _cursor
)
{
    return d_layout_cursor_init(_cursor,
                                D_REPORT_OP_BODY,
                                NULL);
}

/*
d_report_cursor_cover
  Opened with its fields and closed.
*/
int32_t
d_report_cursor_cover(
    struct dj_layout_cursor*        _cursor,
    const struct dj_doc_attributes* _fields
)
{
    return d_internal_report_closed(_cursor,
                                    D_REPORT_OP_COVER,
                                    _fields);
}

/*
d_report_cursor_clearpage
  Opened and closed.
*/
int32_t
d_report_cursor_clearpage(
    struct dj_layout_cursor* _cursor
)
{
    return d_internal_report_closed(_cursor,
                                    D_REPORT_OP_CLEARPAGE,
                                    NULL);
}

/*
d_report_cursor_toc
  Opened and closed.
*/
int32_t
d_report_cursor_toc(
    struct dj_layout_cursor* _cursor
)
{
    return d_internal_report_closed(_cursor,
                                    D_REPORT_OP_TOC,
                                    NULL);
}

/*
d_report_cursor_open_section
  Its bag holds its title.
*/
int32_t
d_report_cursor_open_section(
    struct dj_layout_cursor* _cursor,
    const char*              _title
)
{
    struct dj_doc_attributes bag    = D_DOC_ATTRIBUTES_INIT;
    int32_t                  opened = 0;

    if (!d_doc_attributes_set(&bag,
                              "title",
                              (_title != NULL) ? _title
                                               : ""))
    {
        if (_cursor != NULL)
        {
            _cursor->failed = 1;
        }

        return 0;
    }

    opened = d_layout_cursor_open(_cursor,
                                  D_REPORT_OP_SECTION,
                                  &bag);
    d_doc_attributes_free(&bag);

    return opened;
}

/*
d_report_cursor_close_section
  The cursor's close.
*/
int32_t
d_report_cursor_close_section(
    struct dj_layout_cursor* _cursor
)
{
    return d_layout_cursor_close(_cursor);
}

/*
d_report_cursor_content
  A body reference.
*/
int32_t
d_report_cursor_content(
    struct dj_layout_cursor* _cursor,
    const char*              _name
)
{
    return d_layout_cursor_leaf(_cursor,
                                D_LAYOUT_ATOM_BODY_REF,
                                _name,
                                NULL);
}

/*
d_report_cursor_table
  A body reference, as content.
*/
int32_t
d_report_cursor_table(
    struct dj_layout_cursor* _cursor,
    const char*              _name
)
{
    return d_layout_cursor_leaf(_cursor,
                                D_LAYOUT_ATOM_BODY_REF,
                                _name,
                                NULL);
}


//==============================================================================
// 3.  THE TEXT
//==============================================================================

/*
d_report_grammar
  The static grammar.
*/
const struct dj_layout_grammar*
d_report_grammar(
    void
)
{
    return &dj_internal_report_grammar;
}
