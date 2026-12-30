/*******************************************************************************
* djinterp [utility]                                  markup_document_renderer.c
*
* The XML and HTML renderer, which follows DMarkupDocumentRenderer step for
* step: the same elements, attributes, declarations and line breaks, in the
* same order.
*   The C++ copies a hint bag to add the hints it sets itself (a heading's
* level, a list's `ordered`, a cell's inherited alignment). Attributes are
* spelled in a fixed order of keys, never the bag's, so here those hints sit
* in a small table read before the bag, and nothing is copied.
*   A call stops writing at its first failure to get memory, and says so; the
* document then ends partway through that call, as the C++'s would where its
* allocation threw.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/markup_document_renderer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/markup_document_renderer.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // snprintf
#include <stdlib.h>   // malloc, realloc, free
#include <string.h>   // memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // d_doc_attributes_has
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write
#include "../../text/xml_internal.h"  // d_internal_xml_letter
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: STORAGE AND TEXT
//==============================================================================

// D_INTERNAL_DOC_MU_OVERRIDES
//   constant: the most hints a call sets over its bag.
#define D_INTERNAL_DOC_MU_OVERRIDES  2u

// D_INTERNAL_DOC_MU_NUMBER
//   constant: room for a number spelled in full, with "pt" after it.
#define D_INTERNAL_DOC_MU_NUMBER  48u

// dj_internal_doc_mu_hints
//   struct: a call's hints: the hints the renderer sets, read first, over the
// caller's bag, which may be NULL.
struct dj_internal_doc_mu_hints
{
    const struct dj_doc_attributes* bag;
    const char*                     keys[D_INTERNAL_DOC_MU_OVERRIDES];
    const char*                     values[D_INTERNAL_DOC_MU_OVERRIDES];
    size_t                          count;
};

// dj_internal_doc_mu_vocabulary
//   the standard hints, in the order the XML spelling writes them.
static const char* const dj_internal_doc_mu_vocabulary[] =
{
    D_DOC_ATTR_STYLE,
    D_DOC_ATTR_ALIGN,
    D_DOC_ATTR_FONT,
    D_DOC_ATTR_SIZE,
    D_DOC_ATTR_BOLD,
    D_DOC_ATTR_ITALIC,
    D_DOC_ATTR_COLOR,
    D_DOC_ATTR_BACKGROUND,
    D_DOC_ATTR_WIDTH,
    D_DOC_ATTR_WRAP,
    D_DOC_ATTR_INDENT,
    D_DOC_ATTR_LOCATOR,
    D_DOC_ATTR_COLSPAN,
    D_DOC_ATTR_ROWSPAN,
    "level",
    "ordered",
    "amount",
    "title"
};

/**
 * @brief Makes room for one more element at the end of an array, doubling
 *        it from 8 when full; a failure to get memory fails the call.
 *
 * @param[in,out] _mu        the markup renderer.
 * @param[in,out] _array     the address of the array's pointer, of any
 *                           type.
 * @param[in,out] _capacity  its capacity, in elements.
 * @param[in]     _count     how many it holds.
 * @param[in]     _size      an element's size.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_room(
    struct dj_doc_markup_renderer* _mu,
    void*                          _array,
    size_t*                        _capacity,
    size_t                         _count,
    size_t                         _size
)
{
    size_t capacity = 0u;
    void*  array    = NULL;
    void*  grown    = NULL;

    if (_count < *_capacity)
    {
        return 1;
    }

    capacity = (*_capacity == 0u) ? 8u : (*_capacity * 2u);
    memcpy(&array,
           _array,
           sizeof(array));
    grown = realloc(array,
                    capacity * _size);

    if (grown == NULL)
    {
        _mu->call_failed = 1;
        _mu->failed      = 1;

        return 0;
    }

    memcpy(_array,
           &grown,
           sizeof(grown));
    *_capacity = capacity;

    return 1;
}

/**
 * @brief Reads a profile's NULL elements as none, and NULL extra keys as no
 *        keys; it cannot fail.
 *
 * @param[in,out] _profile  the renderer's copy of the profile.
 */
static void
d_internal_doc_mu_settle(
    struct dj_doc_markup_profile* _profile
)
{
    const char** const elements[] =
    {
        &_profile->root_element,
        &_profile->heading_element,
        &_profile->paragraph_element,
        &_profile->kv_element,
        &_profile->kv_key_element,
        &_profile->kv_value_element,
        &_profile->rule_element,
        &_profile->space_element,
        &_profile->page_break_element,
        &_profile->list_ordered_element,
        &_profile->list_unordered_element,
        &_profile->list_item_element,
        &_profile->table_element,
        &_profile->table_head_element,
        &_profile->table_body_element,
        &_profile->row_element,
        &_profile->header_cell_element,
        &_profile->cell_element
    };
    size_t i = 0u;

    for (i = 0u; i < (sizeof(elements) / sizeof(elements[0])); ++i)
    {
        if (*elements[i] == NULL)
        {
            *elements[i] = "";
        }
    }

    if (_profile->extra_attribute_keys == NULL)
    {
        _profile->extra_attribute_count = 0u;
    }

    return;
}

/**
 * @brief Appends bytes to a string, unless the call has failed; a failure to
 *        get memory fails the call.
 *
 * @param[in,out] _mu      the markup renderer.
 * @param[in,out] _out     the string, the document or the scratch.
 * @param[in]     _text    the bytes.
 * @param[in]     _length  how many.
 */
static void
d_internal_doc_mu_put(
    struct dj_doc_markup_renderer* _mu,
    struct dj_string*              _out,
    const char*                    _text,
    size_t                         _length
)
{
    if ( (_mu->call_failed) ||
         (_length == 0u) )
    {
        return;
    }

    if (!d_string_append_buffer(_out,
                                _text,
                                _length))
    {
        _mu->call_failed = 1;
        _mu->failed      = 1;
    }

    return;
}

/**
 * @brief Appends a C string to the document.
 *
 * @param[in,out] _mu    the markup renderer.
 * @param[in]     _text  the string.
 */
static void
d_internal_doc_mu_out(
    struct dj_doc_markup_renderer* _mu,
    const char*                    _text
)
{
    d_internal_doc_mu_put(_mu,
                          &_mu->out,
                          _text,
                          strlen(_text));

    return;
}

/**
 * @brief Gives a character's entity under an escape; it cannot fail.
 *
 * @param[in]  _escape  the escape.
 * @param[in]  _text    the text; its first character is the one asked about.
 * @param[in]  _left    its length, at least 1.
 * @param[in]  _value   whether it goes into an attribute's value.
 * @param[out] _taken   receives how many of its bytes that is.
 *
 * @return the entity, or NULL for a character written as it is.
 */
static const char*
d_internal_doc_mu_entity(
    int32_t     _escape,
    const char* _text,
    size_t      _left,
    bool        _value,
    size_t*     _taken
)
{
    *_taken = 1u;

    if (_escape == (int32_t)D_DOC_MARKUP_ESCAPE_NONE)
    {
        return NULL;
    }

    switch (_text[0])
    {
        case '&':
            return "&amp;";

        case '<':
            return "&lt;";

        case '>':
            return "&gt;";

        case '"':
            return "&quot;";

        case '\'':
            return (_escape == (int32_t)D_DOC_MARKUP_ESCAPE_HTML)
                       ? "&#39;"
                       : "&apos;";

        default:
            break;
    }

    // HTML reads the rest as it is written
    return (_escape == (int32_t)D_DOC_MARKUP_ESCAPE_XML)
               ? d_internal_xml_letter(_text,
                                       _left,
                                       _value,
                                       _taken)
               : NULL;
}

/**
 * @brief Appends text escaped: each run of plain characters as it is, each
 *        other character as its entity.
 *
 * @param[in,out] _mu      the markup renderer.
 * @param[in,out] _out     the string.
 * @param[in]     _text    the text; NULL for none.
 * @param[in]     _length  its length.
 * @param[in]     _value   whether it goes into an attribute's value.
 */
static void
d_internal_doc_mu_escape(
    struct dj_doc_markup_renderer* _mu,
    struct dj_string*              _out,
    const char*                    _text,
    size_t                         _length,
    bool                           _value
)
{
    size_t start = 0u;
    size_t taken = 1u;

    if (_text == NULL)
    {
        return;
    }

    for (size_t i = 0u; i < _length; i += taken)
    {
        const char* const entity = d_internal_doc_mu_entity(_mu->escape,
                                                            _text + i,
                                                            _length - i,
                                                            _value,
                                                            &taken);

        if (entity != NULL)
        {
            d_internal_doc_mu_put(_mu,
                                  _out,
                                  _text + start,
                                  i - start);
            d_internal_doc_mu_put(_mu,
                                  _out,
                                  entity,
                                  strlen(entity));
            start = i + taken;
        }
    }

    d_internal_doc_mu_put(_mu,
                          _out,
                          _text + start,
                          _length - start);

    return;
}

/**
 * @brief Appends a C string escaped to the document.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _text   the string.
 * @param[in]     _value  whether it goes into an attribute's value.
 */
static void
d_internal_doc_mu_escape_z(
    struct dj_doc_markup_renderer* _mu,
    const char*                    _text,
    bool                           _value
)
{
    d_internal_doc_mu_escape(_mu,
                             &_mu->out,
                             _text,
                             strlen(_text),
                             _value);

    return;
}

/**
 * @brief Spells a number as the C++'s stream does by default, six
 *        significant digits, with a suffix; it cannot fail.
 *
 * @param[out] _buffer  room for D_INTERNAL_DOC_MU_NUMBER bytes.
 * @param[in]  _value   the number.
 * @param[in]  _suffix  what follows it, such as "pt", or "".
 *
 * @return `_buffer`.
 */
static const char*
d_internal_doc_mu_number(
    char*       _buffer,
    double      _value,
    const char* _suffix
)
{
    (void)snprintf(_buffer,
                   D_INTERNAL_DOC_MU_NUMBER,
                   "%g%s",
                   _value,
                   _suffix);

    return _buffer;
}


//==============================================================================
// 2.  INTERNAL: HINTS
//==============================================================================

/**
 * @brief Gives a call's hints over a bag, with none set by the renderer; it
 *        cannot fail.
 *
 * @param[in] _bag  the bag, or NULL.
 *
 * @return the hints.
 */
static struct dj_internal_doc_mu_hints
d_internal_doc_mu_hints_of(
    const struct dj_doc_attributes* _bag
)
{
    struct dj_internal_doc_mu_hints hints;  // filled before it is read

    memset(&hints,
           0,
           sizeof(hints));
    hints.bag = _bag;

    return hints;
}

/**
 * @brief Sets a hint over the bag; a key already set is replaced.
 *
 * @param[in,out] _hints  the hints.
 * @param[in]     _key    the key.
 * @param[in]     _value  the value; it must outlive the hints.
 */
static void
d_internal_doc_mu_set(
    struct dj_internal_doc_mu_hints* _hints,
    const char*                      _key,
    const char*                      _value
)
{
    size_t i = 0u;

    for (i = 0u; i < _hints->count; ++i)
    {
        if (strcmp(_hints->keys[i],
                   _key) == 0)
        {
            _hints->values[i] = _value;

            return;
        }
    }

    if (_hints->count < D_INTERNAL_DOC_MU_OVERRIDES)
    {
        _hints->keys[_hints->count]   = _key;
        _hints->values[_hints->count] = _value;
        ++_hints->count;
    }

    return;
}

/**
 * @brief Finds a hint, the renderer's before the bag's; it cannot fail.
 *
 * @param[in] _hints  the hints.
 * @param[in] _key    the key.
 *
 * @return its value, or NULL when neither binds it.
 */
static const char*
d_internal_doc_mu_find(
    const struct dj_internal_doc_mu_hints* _hints,
    const char*                            _key
)
{
    size_t i = 0u;

    for (i = 0u; i < _hints->count; ++i)
    {
        if (strcmp(_hints->keys[i],
                   _key) == 0)
        {
            return _hints->values[i];
        }
    }

    if (!d_doc_attributes_has(_hints->bag,
                              _key))
    {
        return NULL;
    }

    return d_doc_attributes_value_or(_hints->bag,
                                     _key,
                                     "");
}

/**
 * @brief Reads a hint as attr_or does with an empty fallback; it cannot
 *        fail.
 *
 * @param[in] _hints  the hints.
 * @param[in] _key    the key.
 *
 * @return its value, or "" when none binds it.
 */
static const char*
d_internal_doc_mu_or(
    const struct dj_internal_doc_mu_hints* _hints,
    const char*                            _key
)
{
    const char* value = d_internal_doc_mu_find(_hints,
                                               _key);

    return (value != NULL) ? value : "";
}


//==============================================================================
// 3.  INTERNAL: SPELLING HINTS
//==============================================================================

/**
 * @brief Appends ` key="value"`, the value escaped, when a hint is bound.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _hints  the hints.
 * @param[in]     _key    the key.
 */
static void
d_internal_doc_mu_attribute(
    struct dj_doc_markup_renderer*         _mu,
    const struct dj_internal_doc_mu_hints* _hints,
    const char*                            _key
)
{
    const char* value = d_internal_doc_mu_find(_hints,
                                               _key);

    if (value == NULL)
    {
        return;
    }

    d_internal_doc_mu_out(_mu,
                          " ");
    d_internal_doc_mu_out(_mu,
                          _key);
    d_internal_doc_mu_out(_mu,
                          "=\"");
    d_internal_doc_mu_escape_z(_mu,
                               value,
                               true);
    d_internal_doc_mu_out(_mu,
                          "\"");

    return;
}

/**
 * @brief The XML spelling: each standard hint, then the renderer's own, then
 *        the profile's extra keys, as attributes of their own names.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _hints  the hints.
 */
static void
d_internal_doc_mu_plain_attributes(
    struct dj_doc_markup_renderer*         _mu,
    const struct dj_internal_doc_mu_hints* _hints
)
{
    size_t i = 0u;

    for (i = 0u;
         i < (sizeof(dj_internal_doc_mu_vocabulary) /
              sizeof(dj_internal_doc_mu_vocabulary[0]));
         ++i)
    {
        d_internal_doc_mu_attribute(_mu,
                                    _hints,
                                    dj_internal_doc_mu_vocabulary[i]);
    }

    for (i = 0u; i < _mu->profile.extra_attribute_count; ++i)
    {
        if (_mu->profile.extra_attribute_keys[i] != NULL)
        {
            d_internal_doc_mu_attribute(_mu,
                                        _hints,
                                        _mu->profile.extra_attribute_keys[i]);
        }
    }

    return;
}

/**
 * @brief Appends ` name="value"`, the value escaped, when a hint has a value
 *        that is not empty.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _hints  the hints.
 * @param[in]     _key    the hint.
 * @param[in]     _name   the attribute it becomes.
 */
static void
d_internal_doc_mu_html_attribute(
    struct dj_doc_markup_renderer*         _mu,
    const struct dj_internal_doc_mu_hints* _hints,
    const char*                            _key,
    const char*                            _name
)
{
    const char* value = d_internal_doc_mu_or(_hints,
                                             _key);

    if (value[0] == '\0')
    {
        return;
    }

    d_internal_doc_mu_out(_mu,
                          " ");
    d_internal_doc_mu_out(_mu,
                          _name);
    d_internal_doc_mu_out(_mu,
                          "=\"");
    d_internal_doc_mu_escape_z(_mu,
                               value,
                               true);
    d_internal_doc_mu_out(_mu,
                          "\"");

    return;
}

/**
 * @brief Adds `property: value;` to the declarations in the scratch, a space
 *        before it when there are some already.
 *
 * @param[in,out] _mu        the markup renderer.
 * @param[in]     _property  the property.
 * @param[in]     _value     its value.
 * @param[in]     _suffix    what follows the value, such as "pt", or "".
 */
static void
d_internal_doc_mu_declare(
    struct dj_doc_markup_renderer* _mu,
    const char*                    _property,
    const char*                    _value,
    const char*                    _suffix
)
{
    if (_mu->scratch.size != 0u)
    {
        d_internal_doc_mu_put(_mu,
                              &_mu->scratch,
                              " ",
                              1u);
    }

    d_internal_doc_mu_put(_mu,
                          &_mu->scratch,
                          _property,
                          strlen(_property));
    d_internal_doc_mu_put(_mu,
                          &_mu->scratch,
                          ": ",
                          2u);
    d_internal_doc_mu_put(_mu,
                          &_mu->scratch,
                          _value,
                          strlen(_value));
    d_internal_doc_mu_put(_mu,
                          &_mu->scratch,
                          _suffix,
                          strlen(_suffix));
    d_internal_doc_mu_put(_mu,
                          &_mu->scratch,
                          ";",
                          1u);

    return;
}

/**
 * @brief Declares a property when a hint has a value that is not empty.
 *
 * @param[in,out] _mu        the markup renderer.
 * @param[in]     _hints     the hints.
 * @param[in]     _key       the hint.
 * @param[in]     _property  the property it becomes.
 * @param[in]     _suffix    what follows the value, such as "pt", or "".
 */
static void
d_internal_doc_mu_declare_hint(
    struct dj_doc_markup_renderer*         _mu,
    const struct dj_internal_doc_mu_hints* _hints,
    const char*                            _key,
    const char*                            _property,
    const char*                            _suffix
)
{
    const char* value = d_internal_doc_mu_or(_hints,
                                             _key);

    if (value[0] != '\0')
    {
        d_internal_doc_mu_declare(_mu,
                                  _property,
                                  value,
                                  _suffix);
    }

    return;
}

/**
 * @brief The HTML spelling: `style` as a class, `locator` as an id, the
 *        spans as themselves, and the presentation hints as one inline
 *        declaration, escaped whole.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _hints  the hints.
 */
static void
d_internal_doc_mu_css_attributes(
    struct dj_doc_markup_renderer*         _mu,
    const struct dj_internal_doc_mu_hints* _hints
)
{
    d_internal_doc_mu_html_attribute(_mu,
                                     _hints,
                                     D_DOC_ATTR_STYLE,
                                     "class");
    d_internal_doc_mu_html_attribute(_mu,
                                     _hints,
                                     D_DOC_ATTR_LOCATOR,
                                     "id");
    d_internal_doc_mu_html_attribute(_mu, _hints, D_DOC_ATTR_COLSPAN,
                                     "colspan");
    d_internal_doc_mu_html_attribute(_mu, _hints, D_DOC_ATTR_ROWSPAN,
                                     "rowspan");

    d_string_clear(&_mu->scratch);
    d_internal_doc_mu_declare_hint(_mu, _hints, D_DOC_ATTR_ALIGN,
                                   "text-align", "");
    d_internal_doc_mu_declare_hint(_mu, _hints, D_DOC_ATTR_COLOR,
                                   "color", "");
    d_internal_doc_mu_declare_hint(_mu, _hints, D_DOC_ATTR_BACKGROUND,
                                   "background-color", "");
    d_internal_doc_mu_declare_hint(_mu, _hints, D_DOC_ATTR_FONT,
                                   "font-family", "");
    d_internal_doc_mu_declare_hint(_mu, _hints, D_DOC_ATTR_SIZE,
                                   "font-size", "pt");
    d_internal_doc_mu_declare_hint(_mu, _hints, D_DOC_ATTR_WIDTH,
                                   "width", "");

    // the face flags are spelled only when set
    if (d_doc_attributes_flag(_hints->bag,
                              D_DOC_ATTR_BOLD,
                              0))
    {
        d_internal_doc_mu_declare(_mu,
                                  "font-weight",
                                  "bold",
                                  "");
    }

    if (d_doc_attributes_flag(_hints->bag,
                              D_DOC_ATTR_ITALIC,
                              0))
    {
        d_internal_doc_mu_declare(_mu,
                                  "font-style",
                                  "italic",
                                  "");
    }

    d_internal_doc_mu_declare_hint(_mu, _hints, D_DOC_MARKUP_ATTR_HEIGHT,
                                   "height", "");

    // a page break has no element; the property is the convention
    if (strcmp(d_internal_doc_mu_or(_hints,
                                    D_DOC_ATTR_STYLE),
               "page-break") == 0)
    {
        d_internal_doc_mu_declare(_mu,
                                  "page-break-after",
                                  "always",
                                  "");
    }

    if (_mu->scratch.size != 0u)
    {
        d_internal_doc_mu_out(_mu,
                              " style=\"");
        d_internal_doc_mu_escape(_mu,
                                 &_mu->out,
                                 _mu->scratch.text,
                                 _mu->scratch.size,
                                 true);
        d_internal_doc_mu_out(_mu,
                              "\"");
    }

    return;
}

/**
 * @brief Spells a call's hints as the profile says, inside a tag.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _hints  the hints.
 */
static void
d_internal_doc_mu_attributes(
    struct dj_doc_markup_renderer*         _mu,
    const struct dj_internal_doc_mu_hints* _hints
)
{
    if (_mu->profile.use_css_style)
    {
        d_internal_doc_mu_css_attributes(_mu,
                                         _hints);
    }
    else
    {
        d_internal_doc_mu_plain_attributes(_mu,
                                           _hints);
    }

    return;
}


//==============================================================================
// 4.  INTERNAL: ELEMENTS
//==============================================================================

/**
 * @brief Indents to the depth, two spaces a level, when the profile is
 *        pretty.
 *
 * @param[in,out] _mu  the markup renderer.
 */
static void
d_internal_doc_mu_indent(
    struct dj_doc_markup_renderer* _mu
)
{
    size_t i = 0u;

    if (!_mu->profile.pretty)
    {
        return;
    }

    for (i = 0u; i < _mu->depth; ++i)
    {
        d_internal_doc_mu_put(_mu,
                              &_mu->out,
                              "  ",
                              2u);
    }

    return;
}

/**
 * @brief Ends a line, when the profile is pretty.
 *
 * @param[in,out] _mu  the markup renderer.
 */
static void
d_internal_doc_mu_newline(
    struct dj_doc_markup_renderer* _mu
)
{
    if (_mu->profile.pretty)
    {
        d_internal_doc_mu_out(_mu,
                              "\n");
    }

    return;
}

/**
 * @brief Writes `<name hints>`.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _name   the element.
 * @param[in]     _hints  its hints.
 */
static void
d_internal_doc_mu_open_tag(
    struct dj_doc_markup_renderer*         _mu,
    const char*                            _name,
    const struct dj_internal_doc_mu_hints* _hints
)
{
    d_internal_doc_mu_out(_mu,
                          "<");
    d_internal_doc_mu_out(_mu,
                          _name);
    d_internal_doc_mu_attributes(_mu,
                                 _hints);
    d_internal_doc_mu_out(_mu,
                          ">");

    return;
}

/**
 * @brief Writes `</name>`.
 *
 * @param[in,out] _mu    the markup renderer.
 * @param[in]     _name  the element.
 */
static void
d_internal_doc_mu_close_tag(
    struct dj_doc_markup_renderer* _mu,
    const char*                    _name
)
{
    d_internal_doc_mu_out(_mu,
                          "</");
    d_internal_doc_mu_out(_mu,
                          _name);
    d_internal_doc_mu_out(_mu,
                          ">");

    return;
}

/**
 * @brief Moves an open list item off its first line, so that what nests in
 *        it is indented beneath it; nothing unless an item is still on its
 *        first line.
 *
 * @param[in,out] _mu  the markup renderer.
 */
static void
d_internal_doc_mu_break_item_line(
    struct dj_doc_markup_renderer* _mu
)
{
    if (_mu->item_inline)
    {
        d_internal_doc_mu_newline(_mu);
        ++_mu->depth;
        _mu->item_inline = 0;
    }

    return;
}

/**
 * @brief Closes the item open in the innermost list, if one is: on its first
 *        line when nothing nested in it, else on a line of its own at its
 *        indent.
 *
 * @param[in,out] _mu  the markup renderer.
 */
static void
d_internal_doc_mu_close_open_item(
    struct dj_doc_markup_renderer* _mu
)
{
    struct dj_doc_markup_level* level = NULL;

    if (_mu->list_count == 0u)
    {
        return;
    }

    level = &_mu->lists[_mu->list_count - 1u];

    if (!level->item_open)
    {
        return;
    }

    if (_mu->item_inline)
    {
        d_internal_doc_mu_close_tag(_mu,
                                    _mu->profile.list_item_element);
        _mu->item_inline = 0;
        d_internal_doc_mu_newline(_mu);
    }
    else
    {
        if (_mu->depth > 0u)
        {
            --_mu->depth;
        }

        d_internal_doc_mu_indent(_mu);
        d_internal_doc_mu_close_tag(_mu,
                                    _mu->profile.list_item_element);
        d_internal_doc_mu_newline(_mu);
    }

    level->item_open = 0;

    return;
}

/**
 * @brief Writes an opening tag on a line of its own and goes a level in;
 *        nothing for an element the dialect lacks.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _name   the element.
 * @param[in]     _hints  its hints.
 */
static void
d_internal_doc_mu_open_element(
    struct dj_doc_markup_renderer*         _mu,
    const char*                            _name,
    const struct dj_internal_doc_mu_hints* _hints
)
{
    if (_name[0] == '\0')
    {
        return;
    }

    d_internal_doc_mu_break_item_line(_mu);
    d_internal_doc_mu_indent(_mu);
    d_internal_doc_mu_open_tag(_mu,
                               _name,
                               _hints);
    d_internal_doc_mu_newline(_mu);
    ++_mu->depth;

    return;
}

/**
 * @brief Comes a level out, never below the top, and writes a closing tag
 *        on a line of its own; nothing for an element the dialect lacks.
 *
 * @param[in,out] _mu    the markup renderer.
 * @param[in]     _name  the element.
 */
static void
d_internal_doc_mu_close_element(
    struct dj_doc_markup_renderer* _mu,
    const char*                    _name
)
{
    if (_name[0] == '\0')
    {
        return;
    }

    if (_mu->depth > 0u)
    {
        --_mu->depth;
    }

    d_internal_doc_mu_indent(_mu);
    d_internal_doc_mu_close_tag(_mu,
                                _name);
    d_internal_doc_mu_newline(_mu);

    return;
}

/**
 * @brief Writes `<name>text</name>`, the text escaped, with no line of its
 *        own; the text alone for an element the dialect lacks.
 *
 * @param[in,out] _mu      the markup renderer.
 * @param[in]     _name    the element.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 */
static void
d_internal_doc_mu_inline_element(
    struct dj_doc_markup_renderer* _mu,
    const char*                    _name,
    const char*                    _text,
    size_t                         _length
)
{
    if (_name[0] != '\0')
    {
        d_internal_doc_mu_out(_mu,
                              "<");
        d_internal_doc_mu_out(_mu,
                              _name);
        d_internal_doc_mu_out(_mu,
                              ">");
    }

    d_internal_doc_mu_escape(_mu,
                             &_mu->out,
                             _text,
                             _length,
                             false);

    if (_name[0] != '\0')
    {
        d_internal_doc_mu_close_tag(_mu,
                                    _name);
    }

    return;
}

/**
 * @brief Writes one whole element on one line, `<name hints>text</name>`,
 *        the text escaped; with a key, the text is "key: value". Nothing for
 *        an element the dialect lacks.
 *
 * @param[in,out] _mu          the markup renderer.
 * @param[in]     _name        the element.
 * @param[in]     _key         the key, or NULL for none.
 * @param[in]     _key_length  its length.
 * @param[in]     _text        the text.
 * @param[in]     _length      its length.
 * @param[in]     _hints       its hints.
 */
static void
d_internal_doc_mu_block(
    struct dj_doc_markup_renderer*         _mu,
    const char*                            _name,
    const char*                            _key,
    size_t                                 _key_length,
    const char*                            _text,
    size_t                                 _length,
    const struct dj_internal_doc_mu_hints* _hints
)
{
    if (_name[0] == '\0')
    {
        return;
    }

    d_internal_doc_mu_break_item_line(_mu);
    d_internal_doc_mu_indent(_mu);
    d_internal_doc_mu_open_tag(_mu,
                               _name,
                               _hints);

    if (_key != NULL)
    {
        d_internal_doc_mu_escape(_mu,
                                 &_mu->out,
                                 _key,
                                 _key_length,
                                 false);
        d_internal_doc_mu_out(_mu,
                              ": ");
    }

    d_internal_doc_mu_escape(_mu,
                             &_mu->out,
                             _text,
                             _length,
                             false);
    d_internal_doc_mu_close_tag(_mu,
                                _name);
    d_internal_doc_mu_newline(_mu);

    return;
}

/**
 * @brief Writes a childless element: self-closed where the profile says,
 *        else left open for an HTML void element, else closed at once, as an
 *        empty <div> must be. Nothing for an element the dialect lacks.
 *
 * @param[in,out] _mu       the markup renderer.
 * @param[in]     _name     the element.
 * @param[in]     _hints    its hints.
 * @param[in]     _is_void  non-zero for an HTML void element, such as hr.
 */
static void
d_internal_doc_mu_void(
    struct dj_doc_markup_renderer*         _mu,
    const char*                            _name,
    const struct dj_internal_doc_mu_hints* _hints,
    int32_t                                _is_void
)
{
    if (_name[0] == '\0')
    {
        return;
    }

    d_internal_doc_mu_break_item_line(_mu);
    d_internal_doc_mu_indent(_mu);
    d_internal_doc_mu_out(_mu,
                          "<");
    d_internal_doc_mu_out(_mu,
                          _name);
    d_internal_doc_mu_attributes(_mu,
                                 _hints);

    if (_mu->profile.self_close_void)
    {
        d_internal_doc_mu_out(_mu,
                              "/>");
    }
    else
    {
        d_internal_doc_mu_out(_mu,
                              ">");

        if (!_is_void)
        {
            d_internal_doc_mu_close_tag(_mu,
                                        _name);
        }
    }

    d_internal_doc_mu_newline(_mu);

    return;
}

/**
 * @brief Closes the table's header row and head, if they are open.
 *
 * @param[in,out] _mu  the markup renderer.
 */
static void
d_internal_doc_mu_close_head(
    struct dj_doc_markup_renderer* _mu
)
{
    if (!_mu->in_head)
    {
        return;
    }

    d_internal_doc_mu_close_element(_mu,
                                    _mu->profile.row_element);
    d_internal_doc_mu_close_element(_mu,
                                    _mu->profile.table_head_element);
    _mu->in_head = 0;

    return;
}

/**
 * @brief Forgets the table's column alignments; it cannot fail.
 *
 * @param[in,out] _mu  the markup renderer.
 */
static void
d_internal_doc_mu_clear_columns(
    struct dj_doc_markup_renderer* _mu
)
{
    size_t c = 0u;

    for (c = 0u; c < _mu->columns; ++c)
    {
        free(_mu->aligns[c]);
        _mu->aligns[c] = NULL;
    }

    _mu->columns    = 0u;
    _mu->cell_index = 0u;

    return;
}

/**
 * @brief Keeps a column's alignment for its cells, a copy, or NULL for none.
 *
 * @param[in,out] _mu     the markup renderer.
 * @param[in]     _align  the column's `align`, "" for none.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_keep_align(
    struct dj_doc_markup_renderer* _mu,
    const char*                    _align
)
{
    const size_t length = strlen(_align);
    char*        copy   = NULL;

    if (!d_internal_doc_mu_room(_mu,
                                &_mu->aligns,
                                &_mu->columns_capacity,
                                _mu->columns,
                                sizeof(*_mu->aligns)))
    {
        return 0;
    }

    if (length != 0u)
    {
        copy = (char*)malloc(length + 1u);

        if (copy == NULL)
        {
            _mu->call_failed = 1;
            _mu->failed      = 1;

            return 0;
        }

        memcpy(copy,
               _align,
               length + 1u);
    }

    _mu->aligns[_mu->columns] = copy;
    ++_mu->columns;

    return 1;
}

/**
 * @brief Starts a call: its failure so far forgotten; it cannot fail.
 *
 * @param[in,out] _context  the markup renderer.
 *
 * @return the markup renderer.
 */
static struct dj_doc_markup_renderer*
d_internal_doc_mu_begin(
    void* _context
)
{
    struct dj_doc_markup_renderer* mu =
        (struct dj_doc_markup_renderer*)_context;

    mu->call_failed = 0;

    return mu;
}

/**
 * @brief Ends a call; it cannot fail.
 *
 * @param[in] _mu  the markup renderer.
 *
 * @return 1, or 0 when the call failed.
 */
static int32_t
d_internal_doc_mu_end(
    const struct dj_doc_markup_renderer* _mu
)
{
    return _mu->call_failed ? 0 : 1;
}


//==============================================================================
// 5.  INTERNAL: SLOTS
//==============================================================================

/**
 * @brief The begin_document slot: XML's declaration, HTML's shell with the
 *        `title` hint as its title, then the root element, each as the
 *        profile has it.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _attrs    the document's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_begin_document(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);

    if (mu->profile.emit_xml_declaration)
    {
        d_internal_doc_mu_out(mu,
                              "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    }

    if (mu->profile.emit_html_shell)
    {
        d_internal_doc_mu_out(mu,
                              "<!DOCTYPE html>\n<html>\n<head>\n");
        d_internal_doc_mu_out(mu,
                              "<meta charset=\"utf-8\">\n");
        d_internal_doc_mu_out(mu,
                              "<title>");
        d_internal_doc_mu_escape_z(mu,
                                   d_internal_doc_mu_or(&hints,
                                                        "title"),
                                   false);
        d_internal_doc_mu_out(mu,
                              "</title>\n</head>\n<body>\n");
        mu->open_shell = 1;
        mu->depth      = 1u;
    }

    if (mu->profile.root_element[0] != '\0')
    {
        d_internal_doc_mu_open_element(mu,
                                       mu->profile.root_element,
                                       &hints);
        mu->open_root = 1;
    }

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The end_document slot: the root, then the shell, closed.
 *
 * @param[in,out] _context  the markup renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_end_document(
    void* _context
)
{
    struct dj_doc_markup_renderer* mu = d_internal_doc_mu_begin(_context);

    if (mu->open_root)
    {
        d_internal_doc_mu_close_element(mu,
                                        mu->profile.root_element);
        mu->open_root = 0;
    }

    if (mu->open_shell)
    {
        mu->depth = 0u;
        d_internal_doc_mu_out(mu,
                              "</body>\n</html>\n");
        mu->open_shell = 0;
    }

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The heading slot: h1 to h6 by the level clamped, or the
 *        profile's heading element with the level as an attribute.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _level    the depth.
 * @param[in]     _text     the title.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_heading(
    void*                           _context,
    size_t                          _level,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);
    // filled before it is read
    char                           name[D_INTERNAL_DOC_MU_NUMBER];
    const size_t level = (_level < 1u) ? 1u : ( (_level > 6u) ? 6u : _level );

    if (mu->profile.heading_element[0] == '\0')
    {
        (void)snprintf(name,
                       sizeof(name),
                       "h%zu",
                       level);
        d_internal_doc_mu_block(mu,
                                name,
                                NULL,
                                0u,
                                _text,
                                _length,
                                &hints);
    }
    else
    {
        (void)snprintf(name,
                       sizeof(name),
                       "%zu",
                       _level);
        d_internal_doc_mu_set(&hints,
                              "level",
                              name);
        d_internal_doc_mu_block(mu,
                                mu->profile.heading_element,
                                NULL,
                                0u,
                                _text,
                                _length,
                                &hints);
    }

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The paragraph slot, and write_line: the paragraph element.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_paragraph(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);

    d_internal_doc_mu_block(mu,
                            mu->profile.paragraph_element,
                            NULL,
                            0u,
                            _text,
                            _length,
                            &hints);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The key_value slot: one paragraph "key: value" where the dialect
 *        has no pair element; else the pair, its key and value wrapped, with
 *        ": " between them under CSS.
 *
 * @param[in,out] _context       the markup renderer.
 * @param[in]     _key           the key.
 * @param[in]     _key_length    its length.
 * @param[in]     _value         the value.
 * @param[in]     _value_length  its length.
 * @param[in]     _attrs         the pair's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_key_value(
    void*                           _context,
    const char*                     _key,
    size_t                          _key_length,
    const char*                     _value,
    size_t                          _value_length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);

    if (mu->profile.kv_element[0] == '\0')
    {
        d_internal_doc_mu_block(mu,
                                mu->profile.paragraph_element,
                                (_key != NULL) ? _key : "",
                                _key_length,
                                _value,
                                _value_length,
                                &hints);

        return d_internal_doc_mu_end(mu);
    }

    // as the C++'s: no break for an item still on its first line
    d_internal_doc_mu_indent(mu);
    d_internal_doc_mu_open_tag(mu,
                               mu->profile.kv_element,
                               &hints);
    d_internal_doc_mu_inline_element(mu,
                                     mu->profile.kv_key_element,
                                     _key,
                                     _key_length);

    if (mu->profile.use_css_style)
    {
        d_internal_doc_mu_out(mu,
                              ": ");
    }

    d_internal_doc_mu_inline_element(mu,
                                     mu->profile.kv_value_element,
                                     _value,
                                     _value_length);
    d_internal_doc_mu_close_tag(mu,
                                mu->profile.kv_element);
    d_internal_doc_mu_newline(mu);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The rule slot: the rule element, an HTML void element.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_rule(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);

    d_internal_doc_mu_void(mu,
                           mu->profile.rule_element,
                           &hints,
                           1);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The vertical_space slot: the space element, carrying the amount as
 *        a CSS height with the class "vspace", or as an `amount` attribute.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _amount   the space, in points.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_space(
    void*                           _context,
    double                          _amount,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer*  mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);
    // filled before it is read
    char                            amount[D_INTERNAL_DOC_MU_NUMBER];

    if (mu->profile.space_element[0] == '\0')
    {
        return 1;
    }

    if (mu->profile.use_css_style)
    {
        d_internal_doc_mu_set(&hints,
                              D_DOC_ATTR_STYLE,
                              "vspace");
        d_internal_doc_mu_set(&hints,
                              D_DOC_MARKUP_ATTR_HEIGHT,
                              d_internal_doc_mu_number(amount,
                                                       _amount,
                                                       "pt"));
    }
    else
    {
        d_internal_doc_mu_set(&hints,
                              "amount",
                              d_internal_doc_mu_number(amount,
                                                       _amount,
                                                       ""));
    }

    d_internal_doc_mu_void(mu,
                           mu->profile.space_element,
                           &hints,
                           0);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The page_break slot: the page break element, with the class
 *        "page-break" and its CSS under CSS.
 *
 * @param[in,out] _context  the markup renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_page_break(
    void* _context
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(NULL);

    if (mu->profile.page_break_element[0] == '\0')
    {
        return 1;
    }

    if (mu->profile.use_css_style)
    {
        d_internal_doc_mu_set(&hints,
                              D_DOC_ATTR_STYLE,
                              "page-break");
    }

    d_internal_doc_mu_void(mu,
                           mu->profile.page_break_element,
                           &hints,
                           0);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The begin_list slot: a level for the list, then its element, with
 *        `ordered` where one element serves both kinds. An enclosing item is
 *        left open, as a nested list belongs inside it.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _ordered  non-zero for a numbered list.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_begin_list(
    void*                           _context,
    int32_t                         _ordered,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);
    const char* const element = _ordered
                                    ? mu->profile.list_ordered_element
                                    : mu->profile.list_unordered_element;

    if (strcmp(mu->profile.list_ordered_element,
               mu->profile.list_unordered_element) == 0)
    {
        d_internal_doc_mu_set(&hints,
                              "ordered",
                              _ordered ? "true" : "false");
    }

    if (!d_internal_doc_mu_room(mu,
                                &mu->lists,
                                &mu->list_capacity,
                                mu->list_count,
                                sizeof(*mu->lists)))
    {
        return 0;
    }

    mu->lists[mu->list_count].element   = element;
    mu->lists[mu->list_count].item_open = 0;
    ++mu->list_count;
    d_internal_doc_mu_open_element(mu,
                                   element,
                                   &hints);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The list_item slot: a paragraph outside any list; else the last
 *        item closed and this one opened, left open until the next call
 *        shows whether a list nests in it.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _text     the item.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_list_item(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);

    if (mu->list_count == 0u)
    {
        d_internal_doc_mu_block(mu,
                                mu->profile.paragraph_element,
                                NULL,
                                0u,
                                _text,
                                _length,
                                &hints);

        return d_internal_doc_mu_end(mu);
    }

    d_internal_doc_mu_close_open_item(mu);
    d_internal_doc_mu_break_item_line(mu);
    d_internal_doc_mu_indent(mu);
    d_internal_doc_mu_open_tag(mu,
                               mu->profile.list_item_element,
                               &hints);
    d_internal_doc_mu_escape(mu,
                             &mu->out,
                             _text,
                             _length,
                             false);
    mu->lists[mu->list_count - 1u].item_open = 1;
    mu->item_inline                          = 1;

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The end_list slot: the innermost list's item, then the list,
 *        closed; nothing outside any list.
 *
 * @param[in,out] _context  the markup renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_end_list(
    void* _context
)
{
    struct dj_doc_markup_renderer* mu = d_internal_doc_mu_begin(_context);

    if (mu->list_count == 0u)
    {
        return 1;
    }

    d_internal_doc_mu_close_open_item(mu);
    --mu->list_count;
    d_internal_doc_mu_close_element(mu,
                                    mu->lists[mu->list_count].element);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The begin_table slot: the last table's columns forgotten, then the
 *        table element.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _attrs    the table's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_begin_table(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);

    d_internal_doc_mu_clear_columns(mu);
    mu->in_head = 0;
    mu->in_body = 0;
    d_internal_doc_mu_open_element(mu,
                                   mu->profile.table_element,
                                   &hints);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The table_column slot: the column's `align` kept for its cells; the
 *        head and its row opened by the first column; then the header cell.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _header   the column's header.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    the column's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_table_column(
    void*                           _context,
    const char*                     _header,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);
    struct dj_internal_doc_mu_hints none  = d_internal_doc_mu_hints_of(NULL);

    if (!d_internal_doc_mu_keep_align(mu,
                                      d_internal_doc_mu_or(&hints,
                                                           D_DOC_ATTR_ALIGN)))
    {
        return 0;
    }

    if (!mu->in_head)
    {
        d_internal_doc_mu_open_element(mu,
                                       mu->profile.table_head_element,
                                       &none);
        d_internal_doc_mu_open_element(mu,
                                       mu->profile.row_element,
                                       &none);
        mu->in_head = 1;
    }

    d_internal_doc_mu_block(mu,
                            mu->profile.header_cell_element,
                            NULL,
                            0u,
                            _header,
                            _length,
                            &hints);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The begin_row slot: the head closed and the body opened by the
 *        first row, then the row element.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _attrs    the row's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_begin_row(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);
    struct dj_internal_doc_mu_hints none  = d_internal_doc_mu_hints_of(NULL);

    d_internal_doc_mu_close_head(mu);

    if (!mu->in_body)
    {
        d_internal_doc_mu_open_element(mu,
                                       mu->profile.table_body_element,
                                       &none);
        mu->in_body = 1;
    }

    mu->cell_index = 0u;
    d_internal_doc_mu_open_element(mu,
                                   mu->profile.row_element,
                                   &hints);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The cell slot: the cell element, its column's `align` set over a
 *        bag without one.
 *
 * @param[in,out] _context  the markup renderer.
 * @param[in]     _text     the cell's text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    the cell's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_cell(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markup_renderer* mu    = d_internal_doc_mu_begin(_context);
    struct dj_internal_doc_mu_hints hints = d_internal_doc_mu_hints_of(_attrs);

    if ( (!d_doc_attributes_has(_attrs,
                                D_DOC_ATTR_ALIGN))  &&
         (mu->cell_index < mu->columns)             &&
         (mu->aligns[mu->cell_index] != NULL) )
    {
        d_internal_doc_mu_set(&hints,
                              D_DOC_ATTR_ALIGN,
                              mu->aligns[mu->cell_index]);
    }

    ++mu->cell_index;
    d_internal_doc_mu_block(mu,
                            mu->profile.cell_element,
                            NULL,
                            0u,
                            _text,
                            _length,
                            &hints);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The end_row slot: the row element closed.
 *
 * @param[in,out] _context  the markup renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_end_row(
    void* _context
)
{
    struct dj_doc_markup_renderer* mu = d_internal_doc_mu_begin(_context);

    d_internal_doc_mu_close_element(mu,
                                    mu->profile.row_element);

    return d_internal_doc_mu_end(mu);
}

/**
 * @brief The end_table slot: a head with no rows closed, the body closed,
 *        then the table; its columns forgotten.
 *
 * @param[in,out] _context  the markup renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_mu_end_table(
    void* _context
)
{
    struct dj_doc_markup_renderer* mu = d_internal_doc_mu_begin(_context);

    d_internal_doc_mu_close_head(mu);

    if (mu->in_body)
    {
        d_internal_doc_mu_close_element(mu,
                                        mu->profile.table_body_element);
        mu->in_body = 0;
    }

    d_internal_doc_mu_close_element(mu,
                                    mu->profile.table_element);
    d_internal_doc_mu_clear_columns(mu);

    return d_internal_doc_mu_end(mu);
}


//==============================================================================
// 6.  PROFILES
//==============================================================================

/*
d_doc_markup_profile_xml
  DMarkupProfile's default: the XML profile.
*/
struct dj_doc_markup_profile
d_doc_markup_profile_xml(void)
{
    struct dj_doc_markup_profile profile;  // filled before it is read

    memset(&profile,
           0,
           sizeof(profile));
    profile.emit_xml_declaration   = 1;
    profile.emit_html_shell        = 0;
    profile.root_element           = "document";
    profile.heading_element        = "heading";
    profile.paragraph_element      = "paragraph";
    profile.kv_element             = "entry";
    profile.kv_key_element         = "key";
    profile.kv_value_element       = "value";
    profile.rule_element           = "rule";
    profile.space_element          = "space";
    profile.page_break_element     = "page-break";
    profile.list_ordered_element   = "list";
    profile.list_unordered_element = "list";
    profile.list_item_element      = "item";
    profile.table_element          = "table";
    profile.table_head_element     = "columns";
    profile.table_body_element     = "rows";
    profile.row_element            = "row";
    profile.header_cell_element    = "column";
    profile.cell_element           = "cell";
    profile.use_css_style          = 0;
    profile.self_close_void        = 1;
    profile.pretty                 = 1;
    profile.extra_attribute_keys   = NULL;
    profile.extra_attribute_count  = 0u;

    return profile;
}

/*
d_doc_markup_profile_html
  html_markup_profile.
*/
struct dj_doc_markup_profile
d_doc_markup_profile_html(void)
{
    struct dj_doc_markup_profile profile = d_doc_markup_profile_xml();

    profile.emit_xml_declaration   = 0;
    profile.emit_html_shell        = 1;
    profile.root_element           = "";
    profile.heading_element        = "";
    profile.paragraph_element      = "p";
    profile.kv_element             = "p";
    profile.kv_key_element         = "strong";
    profile.kv_value_element       = "span";
    profile.rule_element           = "hr";
    profile.space_element          = "div";
    profile.page_break_element     = "div";
    profile.list_ordered_element   = "ol";
    profile.list_unordered_element = "ul";
    profile.list_item_element      = "li";
    profile.table_element          = "table";
    profile.table_head_element     = "thead";
    profile.table_body_element     = "tbody";
    profile.row_element            = "tr";
    profile.header_cell_element    = "th";
    profile.cell_element           = "td";
    profile.use_css_style          = 1;
    profile.self_close_void        = 0;
    profile.pretty                 = 1;

    return profile;
}

/*
d_doc_markup_profile_for
  DMarkupProfileFor: HTML's for HTML's escape, XML's otherwise.
*/
struct dj_doc_markup_profile
d_doc_markup_profile_for(
    int32_t _escape
)
{
    return (_escape == (int32_t)D_DOC_MARKUP_ESCAPE_HTML)
               ? d_doc_markup_profile_html()
               : d_doc_markup_profile_xml();
}


//==============================================================================
// 7.  THE RENDERER
//==============================================================================

/*
d_doc_markup_renderer_init
  init_profile with the escape's profile.
*/
int32_t
d_doc_markup_renderer_init(
    struct dj_doc_markup_renderer* _markup,
    struct dj_doc_renderer*        _renderer,
    int32_t                        _escape
)
{
    const struct dj_doc_markup_profile profile =
        d_doc_markup_profile_for(_escape);

    return d_doc_markup_renderer_init_profile(_markup,
                                              _renderer,
                                              _escape,
                                              &profile);
}

/*
d_doc_markup_renderer_init_profile
  The slots DMarkupDocumentRenderer overrides; write_line is a paragraph.
*/
int32_t
d_doc_markup_renderer_init_profile(
    struct dj_doc_markup_renderer*      _markup,
    struct dj_doc_renderer*             _renderer,
    int32_t                             _escape,
    const struct dj_doc_markup_profile* _profile
)
{
    if ( (_markup == NULL)    ||
         (_renderer == NULL)  ||
         (_profile == NULL)   ||
         (_escape < 0)        ||
         (_escape >= (int32_t)D_DOC_MARKUP_ESCAPE_COUNT) )
    {
        return 0;
    }

    memset(_markup,
           0,
           sizeof(*_markup));
    memset(_renderer,
           0,
           sizeof(*_renderer));
    _markup->profile = *_profile;
    _markup->escape  = _escape;
    d_internal_doc_mu_settle(&_markup->profile);

    _renderer->size           = sizeof(*_renderer);
    _renderer->context        = _markup;
    _renderer->write_line     = d_internal_doc_mu_paragraph;
    _renderer->begin_document = d_internal_doc_mu_begin_document;
    _renderer->end_document   = d_internal_doc_mu_end_document;
    _renderer->heading        = d_internal_doc_mu_heading;
    _renderer->paragraph      = d_internal_doc_mu_paragraph;
    _renderer->key_value      = d_internal_doc_mu_key_value;
    _renderer->rule           = d_internal_doc_mu_rule;
    _renderer->vertical_space = d_internal_doc_mu_space;
    _renderer->page_break     = d_internal_doc_mu_page_break;
    _renderer->begin_list     = d_internal_doc_mu_begin_list;
    _renderer->list_item      = d_internal_doc_mu_list_item;
    _renderer->end_list       = d_internal_doc_mu_end_list;
    _renderer->begin_table    = d_internal_doc_mu_begin_table;
    _renderer->table_column   = d_internal_doc_mu_table_column;
    _renderer->begin_row      = d_internal_doc_mu_begin_row;
    _renderer->cell           = d_internal_doc_mu_cell;
    _renderer->end_row        = d_internal_doc_mu_end_row;
    _renderer->end_table      = d_internal_doc_mu_end_table;

    return 1;
}

/*
d_doc_markup_renderer_free
  The columns, the lists, then the strings.
*/
void
d_doc_markup_renderer_free(
    struct dj_doc_markup_renderer* _markup
)
{
    if (_markup == NULL)
    {
        return;
    }

    d_internal_doc_mu_clear_columns(_markup);
    free(_markup->aligns);
    free(_markup->lists);
    d_string_free_contents(&_markup->out);
    d_string_free_contents(&_markup->scratch);
    memset(_markup,
           0,
           sizeof(*_markup));

    return;
}

/*
d_doc_markup_renderer_clear
  DMarkupDocumentRenderer::clear, which also forgets a failure.
*/
void
d_doc_markup_renderer_clear(
    struct dj_doc_markup_renderer* _markup
)
{
    d_internal_doc_mu_clear_columns(_markup);
    d_string_clear(&_markup->out);
    d_string_clear(&_markup->scratch);
    _markup->depth       = 0u;
    _markup->list_count  = 0u;
    _markup->item_inline = 0;
    _markup->in_head     = 0;
    _markup->in_body     = 0;
    _markup->open_root   = 0;
    _markup->open_shell  = 0;
    _markup->call_failed = 0;
    _markup->failed      = 0;

    return;
}

/*
d_doc_markup_renderer_text
  DMarkupDocumentRenderer::str.
*/
const char*
d_doc_markup_renderer_text(
    const struct dj_doc_markup_renderer* _markup,
    size_t*                              _length
)
{
    if (_length != NULL)
    {
        *_length = _markup->out.size;
    }

    return (_markup->out.text != NULL) ? _markup->out.text : "";
}

/*
d_doc_markup_renderer_failed
  Whether a call has failed since the last clear.
*/
int32_t
d_doc_markup_renderer_failed(
    const struct dj_doc_markup_renderer* _markup
)
{
    return _markup->failed;
}

/*
d_doc_markup_renderer_write_to
  DMarkupDocumentRenderer::write_to.
*/
int32_t
d_doc_markup_renderer_write_to(
    const struct dj_doc_markup_renderer* _markup,
    struct dj_ostream*                   _os
)
{
    if ( (_markup == NULL) ||
         (_os == NULL) )
    {
        return 0;
    }

    if (_markup->out.size == 0u)
    {
        return 1;
    }

    return d_ostream_write(_os,
                           _markup->out.text,
                           _markup->out.size) ? 1 : 0;
}
