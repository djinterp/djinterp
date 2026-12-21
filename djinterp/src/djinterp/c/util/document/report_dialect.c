/*******************************************************************************
* djinterp [utility]                                            report_dialect.c
*
* The report's lowerings, as report_dialect.hpp's: the same calls, texts and
* hints; and its signature, a table that lasts the program.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/report_dialect.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/document/report_dialect.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../inc/djinterp/c/util/document/title_page.h"  // dj_doc_title_page
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Writes a numbered line: the number, two spaces and the title, or
 *        the title alone when there is no number, after an indent.
 *
 * @param[out] _line    the line, appended to.
 * @param[in]  _indent  how many spaces lead it.
 * @param[in]  _number  the number, or "".
 * @param[in]  _title   the title.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_report_line(
    struct dj_string* _line,
    size_t            _indent,
    const char*       _number,
    const char*       _title
)
{
    size_t i = 0u;

    for (i = 0u; i < _indent; ++i)
    {
        if (!d_string_append_buffer(_line,
                                    " ",
                                    1u))
        {
            return 0;
        }
    }

    if (_number[0] != '\0')
    {
        if (!d_string_append_buffer(_line,
                                    _number,
                                    strlen(_number)))
        {
            return 0;
        }

        if (!d_string_append_buffer(_line,
                                    "  ",
                                    2u))
        {
            return 0;
        }
    }

    return d_string_append_buffer(_line,
                                  _title,
                                  strlen(_title)) ? 1 : 0;
}

/**
 * @brief Gives a cover's field: the cover's value, else the metadata's,
 *        else "".
 *
 * @param[in] _bag   the cover's bag.
 * @param[in] _ctx   the context, whose metadata may be NULL.
 * @param[in] _key   the field.
 *
 * @return the value, owned by a bag, or "".
 */
static const char*
d_internal_report_field(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_render_ctx* _ctx,
    const char*                        _key
)
{
    const char* fallback = "";

    if (_ctx != NULL)
    {
        fallback = d_doc_attributes_value_or(_ctx->metadata,
                                             _key,
                                             "");
    }

    return d_doc_attributes_value_or(_bag,
                                     _key,
                                     fallback);
}

/**
 * @brief Sets a title page's field when its value is not empty, as the
 *        C++'s cover does.
 *
 * @param[in,out] _page   the page.
 * @param[in]     _set    the setter.
 * @param[in]     _value  the value.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_report_set(
    struct dj_doc_title_page* _page,
    int32_t                   (*_set)(struct dj_doc_title_page*,
                                      const char*),
    const char*               _value
)
{
    if (_value[0] == '\0')
    {
        return 1;
    }

    return _set(_page,
                _value);
}

// dj_internal_report_descriptors
//   constant: the report's constructs, as make_report_signature defines
// them.
static const struct dj_layout_descriptor dj_internal_report_descriptors[] =
{
    {
        D_REPORT_OP_BODY, 0u, 0, 0, 0, "body",
        NULL
    },
    {
        D_REPORT_OP_COVER, 0u, 0, 0, 0, "cover",
        &d_report_cover_lower
    },
    {
        D_REPORT_OP_CLEARPAGE, 0u, 1, 0, 0, "clearpage",
        &d_report_clearpage_lower
    },
    {
        D_REPORT_OP_TOC, 0u, 0, 0, 0, "toc",
        &d_report_toc_lower
    },
    {
        D_REPORT_OP_SECTION, 0u, 0, 1, 1, "section",
        &d_report_section_lower
    }
};

// dj_internal_report_signature
//   constant: the signature over them.
static const struct dj_layout_signature dj_internal_report_signature =
{
    dj_internal_report_descriptors,
    sizeof(dj_internal_report_descriptors) /
        sizeof(dj_internal_report_descriptors[0])
};


//==============================================================================
// 2.  THE CONSTRUCTS
//==============================================================================

/*
d_report_section_lower
  The heading's level is the numbered `level`; its text and hints as the
C++'s.
*/
int32_t
d_report_section_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
)
{
    struct dj_doc_attributes heading = D_DOC_ATTRIBUTES_INIT;
    struct dj_string         text    = { 0 };  // filled
    const char*              anchor  = NULL;
    size_t                   level   = 0u;
    int32_t                  done    = 0;

    (void)_ctx;

    anchor = d_doc_attributes_value_or(_bag,
                                       "anchor",
                                       "");
    level  = d_layout_parse_level(d_doc_attributes_value_or(_bag,
                                                            "level",
                                                            ""));
    done   = d_doc_attributes_set(&heading,
                                  D_DOC_ATTR_STYLE,
                                  "section.heading");

    if ( (done) &&
         (anchor[0] != '\0') )
    {
        done = d_doc_attributes_set(&heading,
                                    D_DOC_ATTR_LOCATOR,
                                    anchor);
    }

    if (done)
    {
        done = d_internal_report_line(&text,
                                      0u,
                                      d_doc_attributes_value_or(_bag,
                                                                "number",
                                                                ""),
                                      d_doc_attributes_value_or(_bag,
                                                                "title",
                                                                ""));
    }

    if (done)
    {
        done = d_doc_render_heading(_renderer,
                                    level,
                                    (text.text != NULL) ? text.text
                                                        : "",
                                    text.size,
                                    &heading);
    }

    d_string_free_contents(&text);
    d_doc_attributes_free(&heading);

    if (!done)
    {
        return 0;
    }

    return d_layout_emit_children(_children,
                                  _renderer);
}

/*
d_report_clearpage_lower
  The break alone.
*/
int32_t
d_report_clearpage_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
)
{
    (void)_bag;
    (void)_children;
    (void)_ctx;

    return d_doc_render_page_break(_renderer);
}

/*
d_report_toc_lower
  An entry's indent is two spaces a level below the first.
*/
int32_t
d_report_toc_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
)
{
    const struct dj_layout_outline_entry* entry = NULL;
    struct dj_doc_attributes              hints = D_DOC_ATTRIBUTES_INIT;
    struct dj_string                      line  = { 0 };  // filled
    size_t                                count = 0u;
    size_t                                i     = 0u;
    int32_t                               done  = 0;

    (void)_bag;
    (void)_children;

    done = d_doc_attributes_set(&hints,
                                D_DOC_ATTR_STYLE,
                                "toc.title");

    if (done)
    {
        done = d_doc_render_heading(_renderer,
                                    1u,
                                    "Contents",
                                    8u,
                                    &hints);
    }

    if ( (_ctx != NULL) &&
         (_ctx->outline != NULL) )
    {
        count = _ctx->outline->count;
    }

    for (i = 0u; i < count; ++i)
    {
        if (!done)
        {
            break;
        }

        entry = &_ctx->outline->entries[i];
        d_doc_attributes_free(&hints);
        d_string_clear(&line);

        if (entry->anchor[0] != '\0')
        {
            done = d_doc_attributes_set(&hints,
                                        D_DOC_ATTR_LOCATOR,
                                        entry->anchor);
        }

        if (done)
        {
            done = d_internal_report_line(
                &line,
                (entry->level > 0u) ? ((entry->level - 1u) * 2u)
                                    : 0u,
                entry->number,
                entry->title);
        }

        if (done)
        {
            done = d_doc_render_paragraph(_renderer,
                                          (line.text != NULL) ? line.text
                                                              : "",
                                          line.size,
                                          &hints);
        }
    }

    d_string_free_contents(&line);
    d_doc_attributes_free(&hints);

    return done;
}

/*
d_report_cover_lower
  Each field is set only when it is not empty.
*/
int32_t
d_report_cover_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
)
{
    struct dj_doc_title_page page = { 0 };  // filled
    int32_t                  done = 0;

    (void)_children;

    d_doc_title_page_init(&page);
    done = d_internal_report_set(&page,
                                 &d_doc_title_page_set_title,
                                 d_internal_report_field(_bag,
                                                         _ctx,
                                                         "title"));

    if (done)
    {
        done = d_internal_report_set(&page,
                                     &d_doc_title_page_set_subtitle,
                                     d_internal_report_field(_bag,
                                                             _ctx,
                                                             "subtitle"));
    }

    if (done)
    {
        done = d_internal_report_set(&page,
                                     &d_doc_title_page_set_author,
                                     d_internal_report_field(_bag,
                                                             _ctx,
                                                             "author"));
    }

    if (done)
    {
        done = d_internal_report_set(&page,
                                     &d_doc_title_page_set_date,
                                     d_internal_report_field(_bag,
                                                             _ctx,
                                                             "date"));
    }

    if (done)
    {
        d_doc_title_page_set_page_break(&page,
                                        0);
        done = d_doc_title_page_render(&page,
                                       _renderer);
    }

    d_doc_title_page_free(&page);

    return done;
}

/*
d_report_signature
  The static table.
*/
const struct dj_layout_signature*
d_report_signature(
    void
)
{
    return &dj_internal_report_signature;
}


//==============================================================================
// 3.  BUILDING
//==============================================================================

/*
d_report_body_init
  A body branch.
*/
int32_t
d_report_body_init(
    struct dj_layout_node* _node
)
{
    return d_layout_node_init_branch(_node,
                                     D_REPORT_OP_BODY,
                                     NULL);
}

/*
d_report_add_cover
  A cover branch of the fields.
*/
struct dj_layout_node*
d_report_add_cover(
    struct dj_layout_node*          _parent,
    const struct dj_doc_attributes* _fields
)
{
    return d_layout_add_branch(_parent,
                               D_REPORT_OP_COVER,
                               _fields);
}

/*
d_report_add_clearpage
  A clearpage branch.
*/
struct dj_layout_node*
d_report_add_clearpage(
    struct dj_layout_node* _parent
)
{
    return d_layout_add_branch(_parent,
                               D_REPORT_OP_CLEARPAGE,
                               NULL);
}

/*
d_report_add_toc
  A toc branch.
*/
struct dj_layout_node*
d_report_add_toc(
    struct dj_layout_node* _parent
)
{
    return d_layout_add_branch(_parent,
                               D_REPORT_OP_TOC,
                               NULL);
}

/*
d_report_add_section
  A section branch whose bag holds its title.
*/
struct dj_layout_node*
d_report_add_section(
    struct dj_layout_node* _parent,
    const char*            _title
)
{
    struct dj_doc_attributes bag     = D_DOC_ATTRIBUTES_INIT;
    struct dj_layout_node*   section = NULL;

    if (d_doc_attributes_set(&bag,
                             "title",
                             (_title != NULL) ? _title
                                              : ""))
    {
        section = d_layout_add_branch(_parent,
                                      D_REPORT_OP_SECTION,
                                      &bag);
    }

    d_doc_attributes_free(&bag);

    return section;
}

/*
d_report_add_content
  A body reference.
*/
struct dj_layout_node*
d_report_add_content(
    struct dj_layout_node* _parent,
    const char*            _name
)
{
    return d_layout_add_leaf(_parent,
                             D_LAYOUT_ATOM_BODY_REF,
                             _name,
                             NULL);
}

/*
d_report_add_table
  A body reference, as content.
*/
struct dj_layout_node*
d_report_add_table(
    struct dj_layout_node* _parent,
    const char*            _name
)
{
    return d_layout_add_leaf(_parent,
                             D_LAYOUT_ATOM_BODY_REF,
                             _name,
                             NULL);
}
