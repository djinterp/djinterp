/*******************************************************************************
* djinterp [utility]                                                title_page.c
*
* The cover page: its parts, held as copies, and rendering, which follows
* DTitlePage::render call for call.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/title_page.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/title_page.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Replaces a held string with a copy of another, or with nothing for
 *        NULL or "".
 *
 * @param[in,out] _held  the held string.
 * @param[in]     _text  the new one.
 *
 * @return 1, or 0 when memory could not be had, and the held string is as it
 *         was.
 */
static int32_t
d_internal_doc_title_hold(
    char**      _held,
    const char* _text
)
{
    char*  copy   = NULL;
    size_t length = 0u;

    if ( (_text != NULL) &&
         (_text[0] != '\0') )
    {
        length = strlen(_text);
        copy   = (char*)malloc(length + 1u);

        if (copy == NULL)
        {
            return 0;
        }

        memcpy(copy,
               _text,
               length + 1u);
    }

    free(*_held);
    *_held = copy;

    return 1;
}

/**
 * @brief Tells whether a held string has text; it cannot fail.
 *
 * @param[in] _text  the held string.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_doc_title_has(
    const char* _text
)
{
    return ( (_text != NULL) &&
             (_text[0] != '\0') ) ? 1 : 0;
}

/**
 * @brief Fills a bag with centring and, when it has text, a style name.
 *
 * @param[out] _bag    the bag, empty.
 * @param[in]  _style  the style name, or NULL.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_title_centred(
    struct dj_doc_attributes* _bag,
    const char*               _style
)
{
    if (!d_doc_attributes_set(_bag,
                              D_DOC_ATTR_ALIGN,
                              "center"))
    {
        return 0;
    }

    return (d_internal_doc_title_has(_style))
               ? d_doc_attributes_set(_bag,
                                      D_DOC_ATTR_STYLE,
                                      _style)
               : 1;
}

/**
 * @brief Writes the banner, between its two spaces.
 *
 * @param[in] _page      the cover.
 * @param[in] _renderer  the renderer.
 * @param[in] _bag       the banner's bag.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_title_banner(
    const struct dj_doc_title_page* _page,
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _bag
)
{
    return ( (d_doc_render_vertical_space(_renderer,
                                          D_DOC_TITLE_PAGE_BANNER_GAP,
                                          NULL))  &&
             (d_doc_render_paragraph(_renderer,
                                     _page->banner,
                                     strlen(_page->banner),
                                     _bag))       &&
             (d_doc_render_vertical_space(_renderer,
                                          D_DOC_TITLE_PAGE_BANNER_GAP,
                                          NULL)) ) ? 1 : 0;
}

/**
 * @brief Writes the field block: the author, the date, then the added
 *        fields.
 *
 * @param[in] _page      the cover.
 * @param[in] _renderer  the renderer.
 * @param[in] _bag       the fields' bag.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_title_fields(
    const struct dj_doc_title_page* _page,
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _bag
)
{
    size_t i = 0u;

    if ( (d_internal_doc_title_has(_page->author)) &&
         (!d_doc_render_key_value(_renderer,
                                  "Author",
                                  6u,
                                  _page->author,
                                  strlen(_page->author),
                                  _bag)) )
    {
        return 0;
    }

    if ( (d_internal_doc_title_has(_page->date)) &&
         (!d_doc_render_key_value(_renderer,
                                  "Date",
                                  4u,
                                  _page->date,
                                  strlen(_page->date),
                                  _bag)) )
    {
        return 0;
    }

    for (i = 0u; i < _page->field_count; ++i)
    {
        if (!d_doc_render_key_value(_renderer,
                                    _page->fields[i].label,
                                    strlen(_page->fields[i].label),
                                    _page->fields[i].value,
                                    strlen(_page->fields[i].value),
                                    _bag))
        {
            return 0;
        }
    }

    return 1;
}


//==============================================================================
// 2.  BUILDING
//==============================================================================

/*
d_doc_title_page_init
  DTitlePage().
*/
void
d_doc_title_page_init(
    struct dj_doc_title_page* _page
)
{
    if (_page == NULL)
    {
        return;
    }

    memset(_page,
           0,
           sizeof(*_page));
    _page->top_gap    = D_DOC_TITLE_PAGE_TOP_GAP;
    _page->page_break = 1;

    return;
}

/*
d_doc_title_page_free
  Each part and each field.
*/
void
d_doc_title_page_free(
    struct dj_doc_title_page* _page
)
{
    size_t i = 0u;

    if (_page == NULL)
    {
        return;
    }

    free(_page->title);
    free(_page->subtitle);
    free(_page->author);
    free(_page->date);
    free(_page->banner);
    free(_page->banner_style);

    for (i = 0u; i < _page->field_count; ++i)
    {
        free(_page->fields[i].label);
        free(_page->fields[i].value);
    }

    free(_page->fields);
    d_doc_title_page_init(_page);

    return;
}

/*
d_doc_title_page_set_title
  DTitlePage::set_title.
*/
int32_t
d_doc_title_page_set_title(
    struct dj_doc_title_page* _page,
    const char*               _title
)
{
    return (_page != NULL) ? d_internal_doc_title_hold(&_page->title,
                                                       _title)
                           : 0;
}

/*
d_doc_title_page_set_subtitle
  DTitlePage::set_subtitle.
*/
int32_t
d_doc_title_page_set_subtitle(
    struct dj_doc_title_page* _page,
    const char*               _subtitle
)
{
    return (_page != NULL) ? d_internal_doc_title_hold(&_page->subtitle,
                                                       _subtitle)
                           : 0;
}

/*
d_doc_title_page_set_author
  DTitlePage::set_author.
*/
int32_t
d_doc_title_page_set_author(
    struct dj_doc_title_page* _page,
    const char*               _author
)
{
    return (_page != NULL) ? d_internal_doc_title_hold(&_page->author,
                                                       _author)
                           : 0;
}

/*
d_doc_title_page_set_date
  DTitlePage::set_date.
*/
int32_t
d_doc_title_page_set_date(
    struct dj_doc_title_page* _page,
    const char*               _date
)
{
    return (_page != NULL) ? d_internal_doc_title_hold(&_page->date,
                                                       _date)
                           : 0;
}

/*
d_doc_title_page_set_banner
  DTitlePage::set_banner: the style is copied first, and the banner only once
the style is held, so a failure changes neither.
*/
int32_t
d_doc_title_page_set_banner(
    struct dj_doc_title_page* _page,
    const char*               _banner,
    const char*               _style
)
{
    char* style = NULL;

    if (_page == NULL)
    {
        return 0;
    }

    if (!d_internal_doc_title_hold(&style,
                                   _style))
    {
        return 0;
    }

    if (!d_internal_doc_title_hold(&_page->banner,
                                   _banner))
    {
        free(style);

        return 0;
    }

    free(_page->banner_style);
    _page->banner_style = style;

    return 1;
}

/*
d_doc_title_page_add_field
  DTitlePage::add_field.
*/
int32_t
d_doc_title_page_add_field(
    struct dj_doc_title_page* _page,
    const char*               _label,
    const char*               _value
)
{
    struct dj_doc_title_field* grown    = NULL;
    size_t                     capacity = 0u;
    size_t                     ll       = 0u;
    size_t                     vl       = 0u;
    char*                      label    = NULL;
    char*                      value    = NULL;

    if ( (_page == NULL)   ||
         (_label == NULL)  ||
         (_value == NULL) )
    {
        return 0;
    }

    ll    = strlen(_label);
    vl    = strlen(_value);
    label = (char*)malloc(ll + 1u);
    value = (char*)malloc(vl + 1u);

    if ( (label == NULL) ||
         (value == NULL) )
    {
        free(label);
        free(value);

        return 0;
    }

    memcpy(label,
           _label,
           ll + 1u);
    memcpy(value,
           _value,
           vl + 1u);

    if (_page->field_count == _page->field_capacity)
    {
        capacity = (_page->field_capacity == 0u) ? 8u
                                                 : (_page->field_capacity * 2u);
        grown    = (struct dj_doc_title_field*)realloc(
            _page->fields,
            capacity * sizeof(*grown));

        if (grown == NULL)
        {
            free(label);
            free(value);

            return 0;
        }

        _page->fields         = grown;
        _page->field_capacity = capacity;
    }

    _page->fields[_page->field_count].label = label;
    _page->fields[_page->field_count].value = value;
    ++_page->field_count;

    return 1;
}

/*
d_doc_title_page_set_top_gap
  DTitlePage::set_top_gap.
*/
void
d_doc_title_page_set_top_gap(
    struct dj_doc_title_page* _page,
    double                    _amount
)
{
    _page->top_gap = _amount;

    return;
}

/*
d_doc_title_page_set_page_break
  DTitlePage::set_page_break.
*/
void
d_doc_title_page_set_page_break(
    struct dj_doc_title_page* _page,
    int32_t                   _on
)
{
    _page->page_break = (_on != 0) ? 1 : 0;

    return;
}


//==============================================================================
// 3.  RENDERING
//==============================================================================

/*
d_doc_title_page_render
  DTitlePage::render. The four bags are built first, so no call is made
unless every one could be.
*/
int32_t
d_doc_title_page_render(
    const struct dj_doc_title_page* _page,
    const struct dj_doc_renderer*   _renderer
)
{
    struct dj_doc_attributes title    = D_DOC_ATTRIBUTES_INIT;
    struct dj_doc_attributes subtitle = D_DOC_ATTRIBUTES_INIT;
    struct dj_doc_attributes banner   = D_DOC_ATTRIBUTES_INIT;
    struct dj_doc_attributes field    = D_DOC_ATTRIBUTES_INIT;
    int32_t                  ok       = 0;

    if ( (_page == NULL) ||
         (!d_doc_renderer_is_valid(_renderer)) )
    {
        return 0;
    }

    ok = d_internal_doc_title_centred(&title,
                                      D_DOC_TITLE_PAGE_STYLE_TITLE)     &&
         d_internal_doc_title_centred(&subtitle,
                                      D_DOC_TITLE_PAGE_STYLE_SUBTITLE)  &&
         d_internal_doc_title_centred(&banner,
                                      _page->banner_style)              &&
         d_internal_doc_title_centred(&field,
                                      D_DOC_TITLE_PAGE_STYLE_FIELD);

    if ( (ok) &&
         (_page->top_gap > 0.0) )
    {
        ok = d_doc_render_vertical_space(_renderer,
                                         _page->top_gap,
                                         NULL);
    }

    if ( (ok) &&
         (d_internal_doc_title_has(_page->title)) )
    {
        ok = d_doc_render_heading(_renderer,
                                  1u,
                                  _page->title,
                                  strlen(_page->title),
                                  &title);
    }

    if ( (ok) &&
         (d_internal_doc_title_has(_page->subtitle)) )
    {
        ok = d_doc_render_paragraph(_renderer,
                                    _page->subtitle,
                                    strlen(_page->subtitle),
                                    &subtitle);
    }

    if ( (ok) &&
         (d_internal_doc_title_has(_page->banner)) )
    {
        ok = d_internal_doc_title_banner(_page,
                                         _renderer,
                                         &banner);
    }

    ok = ok                                                             &&
         d_internal_doc_title_fields(_page,
                                     _renderer,
                                     &field);

    if ( (ok) &&
         (_page->page_break) )
    {
        ok = d_doc_render_page_break(_renderer);
    }

    d_doc_attributes_free(&title);
    d_doc_attributes_free(&subtitle);
    d_doc_attributes_free(&banner);
    d_doc_attributes_free(&field);

    return ok ? 1 : 0;
}

/*
d_doc_title_page_render_template
  d_doc_title_page_render through the template's pointer.
*/
int32_t
d_doc_title_page_render_template(
    const void*                   _page,
    const struct dj_doc_renderer* _renderer
)
{
    return d_doc_title_page_render((const struct dj_doc_title_page*)_page,
                                  _renderer);
}

/*
d_doc_title_page_to_string
  DTitlePage::to_string, appended.
*/
int32_t
d_doc_title_page_to_string(
    const struct dj_doc_title_page* _page,
    struct dj_string*               _out
)
{
    struct dj_doc_plain_renderer plain;     // filled before it is read
    struct dj_doc_renderer       renderer;  // filled before it is read
    const char*                  text   = NULL;
    size_t                       length = 0u;
    int32_t                      ok     = 0;

    if ( (_page == NULL)  ||
         (_out == NULL)   ||
         (!d_doc_plain_renderer_init(&plain,
                                     &renderer)) )
    {
        return 0;
    }

    ok   = d_doc_title_page_render(_page,
                                   &renderer);
    text = d_doc_plain_renderer_text(&plain,
                                     &length);
    ok   = ok &&
           ( (length == 0u) ||
             (d_string_append_buffer(_out,
                                     text,
                                     length)) );
    d_doc_plain_renderer_free(&plain);

    return ok ? 1 : 0;
}
