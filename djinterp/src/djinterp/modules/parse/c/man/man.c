/*******************************************************************************
* djinterp [parse.man]                                                     man.c
*
* The renderer's page and description: definitions for man.h's lifetime,
* walking and description operations.
*   STORAGE. A page's nodes are one array, by index, each with its parent,
* its first and last child and the next sibling; its texts are copied into one
* arena, each with a NUL after it, the arena's first byte the NUL every empty
* text reads. Both grow through storage.h's d_parse_grow. The first failure
* is reported, as the page's storage diagnostic, and fails the page.
*   THE DESCRIPTION. Read whole into a JSON tree the description keeps, so a
* page's builder walks it by index. Only the format and the top members'
* types are checked here; each part's shape is checked as a page is built
* from it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/man/man.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/man/man.h"  // corresponding header
// std
#include <stddef.h>  // offsetof, size_t
#include <stdlib.h>  // free
#include <string.h>  // memcmp, memcpy, memset, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/json/json.h"  // the reader
#include "../../../../../../inc/djinterp/modules/parse/c/storage.h"    // d_parse_grow
#include "./man_internal.h"  // dj_internal_man_build

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 1.  THE CODE TABLE
//==============================================================================

// D_INTERNAL_MAN_MODULE_d_internal_m
//   constant: true: the token every row of the table is given.
#define D_INTERNAL_MAN_MODULE_d_internal_m  1

// D_INTERNAL_MAN_CODE_format
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_format     D_PARSE_MAN_DIAG_FORMAT
// D_INTERNAL_MAN_CODE_major
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_major      D_PARSE_MAN_DIAG_MAJOR
// D_INTERNAL_MAN_CODE_minor
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_minor      D_PARSE_MAN_DIAG_MINOR
// D_INTERNAL_MAN_CODE_shape
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_shape      D_PARSE_MAN_DIAG_SHAPE
// D_INTERNAL_MAN_CODE_refused
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_refused    D_PARSE_MAN_DIAG_REFUSED
// D_INTERNAL_MAN_CODE_outside
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_outside    D_PARSE_MAN_DIAG_OUTSIDE
// D_INTERNAL_MAN_CODE_generated
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_generated  D_PARSE_MAN_DIAG_GENERATED
// D_INTERNAL_MAN_CODE_unknown
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_unknown    D_PARSE_MAN_DIAG_UNKNOWN
// D_INTERNAL_MAN_CODE_value
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_value      D_PARSE_MAN_DIAG_VALUE
// D_INTERNAL_MAN_CODE_near
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_near       D_PARSE_MAN_DIAG_NEAR
// D_INTERNAL_MAN_CODE_ambiguous
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_ambiguous  D_PARSE_MAN_DIAG_AMBIGUOUS
// D_INTERNAL_MAN_CODE_mark
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_mark       D_PARSE_MAN_DIAG_MARK
// D_INTERNAL_MAN_CODE_reader
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_reader     D_PARSE_MAN_DIAG_READER
// D_INTERNAL_MAN_CODE_storage
//   constant: a row's name, as its constant's value.
#define D_INTERNAL_MAN_CODE_storage    D_PARSE_MAN_DIAG_STORAGE

// D_INTERNAL_MAN_CODE_HOLDS
//   macro: a row's check: it names this table's module and stands at its
// constant's value.
#define D_INTERNAL_MAN_CODE_HOLDS(_module, _number, _name, _class, _grade,    \
                                  _template, _facts)                          \
    && (D_INTERNAL_MAN_MODULE_##_module)                                      \
    && ((_number) == (int)D_INTERNAL_MAN_CODE_##_name)
// D_INTERNAL_MAN_CODE_COUNT
//   macro: a row's part of the table's count: one.
#define D_INTERNAL_MAN_CODE_COUNT(_module, _number, _name, _class, _grade,    \
                                  _template, _facts)                          \
    + 1

D_STATIC_ASSERT( (1 D_PARSE_MAN_CODES(D_INTERNAL_MAN_CODE_HOLDS,
                                      d_internal_m)),
                 "each row writes m, numbered as its constant" );
D_STATIC_ASSERT( ( (0 D_PARSE_MAN_CODES(D_INTERNAL_MAN_CODE_COUNT,
                                        d_internal_m)) ==
                   ((int)D_PARSE_MAN_DIAG_STORAGE + 1) ),
                 "the code table has a row for each code" );

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

// D_INTERNAL_MAN_PATTERN_ROW
//   macro: a row's template, as a case of the switch over its code.
#define D_INTERNAL_MAN_PATTERN_ROW(_module, _number, _name, _class, _grade,   \
                                   _template, _facts)                         \
    case (_number): return (_template);

/**
 * @brief The template a code's row of parse.man's table gives.
 *
 * @param[in] _code  the code.
 * @return the template, or NULL for a code with no row.
 */
static
const char*
d_internal_man_pattern(
    uint16_t _code
)
{
    // each code's row gives its template
    switch (_code)
    {
        D_PARSE_MAN_CODES(D_INTERNAL_MAN_PATTERN_ROW,
                          d_internal_m)
        default:
            return NULL;
    }
}

#else

/**
 * @brief With no text carried, no template is kept, so every code has none.
 *
 * @param[in] _code  the code.
 * @return NULL.
 */
static
const char*
d_internal_man_pattern(
    uint16_t _code
)
{
    // no text is carried, so no template is kept
    (void)_code;

    return NULL;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT


//==============================================================================
// 2.  STORAGE AND REPORTS
//==============================================================================

/*
d_internal_man_report
  Counts a diagnostic, and reports it where there is a sink.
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
)
{
    struct dj_parse_diag_report report = { 0 };

    // count what the page reports, whatever the sink keeps
    if (_severity >= (int)D_PARSE_SEVERITY_ERROR)
    {
        _page->errors += 1u;
    }
    else if (_severity == (int)D_PARSE_SEVERITY_WARNING)
    {
        _page->warnings += 1u;
    }

    // nothing more to do without a sink
    if (_sink == NULL)
    {
        return;
    }

    report.severity   = (uint8_t)_severity;
    report.domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_MAN;
    report.code       = _code;
    report.span       = _span;
    report.pattern    = d_internal_man_pattern(_code);
    report.facts      = _facts;
    report.fact_count = (_facts != NULL) ? _count : (uint16_t)0u;

    (void)d_parse_diag_report(_sink,
                              &report,
                              1u);

    return;
}

/**
 * @brief Fails a page whose storage is full, reporting it the first time.
 *
 * @param[in,out] _page  the page.
 * @param[in,out] _sink  the sink; may be NULL.
 * @param[in]     _what  the storage that is full.
 * @return false.
 */
static
bool
d_internal_man_full(
    struct dj_parse_man_page*  _page,
    struct dj_parse_diag_sink* _sink,
    const char*                _what
)
{
    // once failed, the page has said so
    if (_page->failed == 0u)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what",
                                   _what,
                                   (uint32_t)strlen(_what));

        _page->failed = 1u;
        d_internal_man_report(_page,
                              _sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_STORAGE,
                              d_parse_span_unknown(),
                              &fact,
                              1u);
    }

    return false;
}

/*
d_internal_man_add
  A node, zeroed but for its type, span and links, as its parent's last child.
*/
uint32_t
d_internal_man_add(
    struct dj_parse_man_page*  _page,
    uint32_t                   _parent,
    uint8_t                    _type,
    struct dj_parse_span       _span,
    struct dj_parse_diag_sink* _sink
)
{
    uint32_t                       capacity = _page->capacity;
    struct dj_parse_man_page_node* nodes    = NULL;
    struct dj_parse_man_page_node* node     = NULL;
    uint32_t                       index    = _page->count;

    // a failed page takes nothing more
    if (_page->failed != 0u)
    {
        return D_PARSE_MAN_NO_NODE;
    }

    nodes = (struct dj_parse_man_page_node*)d_parse_grow(
                _page->nodes,
                &capacity,
                index + 1u,
                (uint32_t)sizeof(struct dj_parse_man_page_node),
                1);

    // the array could not grow
    if (nodes == NULL)
    {
        (void)d_internal_man_full(_page,
                                  _sink,
                                  "nodes");

        return D_PARSE_MAN_NO_NODE;
    }

    _page->nodes    = nodes;
    _page->capacity = capacity;
    _page->count    = index + 1u;
    node            = &nodes[index];
    memset(node,
           0,
           sizeof(*node));
    node->type   = _type;
    node->parent = _parent;
    node->first  = D_PARSE_MAN_NO_NODE;
    node->last   = D_PARSE_MAN_NO_NODE;
    node->next   = D_PARSE_MAN_NO_NODE;
    node->span   = _span;

    // the first node is the page's, under nothing
    if (_parent == D_PARSE_MAN_NO_NODE)
    {
        _page->root = index;

        return index;
    }

    // after the parent's last child, or as its first
    if (nodes[_parent].last != D_PARSE_MAN_NO_NODE)
    {
        nodes[nodes[_parent].last].next = index;
    }
    else
    {
        nodes[_parent].first = index;
    }

    nodes[_parent].last   = index;
    nodes[_parent].count += 1u;

    return index;
}

/*
d_internal_man_copy
  Bytes into the arena, after what it holds, with a NUL after them.
*/
bool
d_internal_man_copy(
    struct dj_parse_man_page*  _page,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink,
    uint32_t*                  _at
)
{
    uint32_t capacity = _page->text_capacity;
    char*    text     = NULL;

    *_at = 0u;

    // nothing to copy reads as the arena's first byte, the empty text
    if (_size == 0u)
    {
        return (_page->failed == 0u);
    }

    // a failed page takes nothing more
    if (_page->failed != 0u)
    {
        return false;
    }

    // a size the arena's offsets cannot reach
    if (_size > 0xFFFFFFFEu - _page->text_used)
    {
        return d_internal_man_full(_page,
                                   _sink,
                                   "text");
    }

    text = (char*)d_parse_grow(_page->text,
                               &capacity,
                               _page->text_used + _size + 1u,
                               1u,
                               1);

    // the arena could not grow
    if (text == NULL)
    {
        return d_internal_man_full(_page,
                                   _sink,
                                   "text");
    }

    _page->text          = text;
    _page->text_capacity = capacity;
    memcpy(text + _page->text_used,
           _bytes,
           (size_t)_size);
    text[_page->text_used + _size] = '\0';
    *_at                           = _page->text_used;
    _page->text_used              += _size + 1u;

    return true;
}

/*
d_internal_man_text
  The bytes copied, and the node's text set to them.
*/
bool
d_internal_man_text(
    struct dj_parse_man_page*  _page,
    uint32_t                   _node,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink
)
{
    uint32_t at = 0u;

    // no node takes no text
    if (_node == D_PARSE_MAN_NO_NODE)
    {
        return false;
    }

    // the copy failed the page
    if (!d_internal_man_copy(_page,
                             _bytes,
                             _size,
                             _sink,
                             &at))
    {
        return false;
    }

    _page->nodes[_node].text = at;
    _page->nodes[_node].size = _size;

    return true;
}

/*
d_internal_man_extend
  The bytes after the node's text. A text that ends the arena grows where it
stands, over its NUL; any other is copied to the end first, with the bytes
after it.
*/
bool
d_internal_man_extend(
    struct dj_parse_man_page*  _page,
    uint32_t                   _node,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink
)
{
    struct dj_parse_man_page_node* node = NULL;
    uint32_t                       at   = 0u;

    // no node, or a failed page, takes nothing
    if ( (_node == D_PARSE_MAN_NO_NODE) ||
         (_page->failed != 0u) )
    {
        return false;
    }

    node = &_page->nodes[_node];

    // nothing to add, or no text yet: the bytes are the text
    if (_size == 0u)
    {
        return true;
    }

    if (node->size == 0u)
    {
        return d_internal_man_text(_page,
                                   _node,
                                   _bytes,
                                   _size,
                                   _sink);
    }

    // a text before others: copied to the end, where it can grow
    if (node->text + node->size + 1u != _page->text_used)
    {
        const uint32_t from = node->text;
        const uint32_t size = node->size;
        uint32_t       done = 0u;
        char           piece[64];  // filled before it is read

        at = _page->text_used;

        // the arena may move as it grows, so the text is read from its
        // offset a piece at a time
        while (done < size)
        {
            const uint32_t step  = ( (size - done) <
                                     (uint32_t)sizeof(piece) )
                                   ? (size - done)
                                   : (uint32_t)sizeof(piece);
            uint32_t       where = 0u;

            memcpy(piece,
                   _page->text + from + done,
                   (size_t)step);

            // each piece after the last, over its NUL
            if (done != 0u)
            {
                _page->text_used -= 1u;
            }

            if (!d_internal_man_copy(_page,
                                     piece,
                                     step,
                                     _sink,
                                     &where))
            {
                return false;
            }

            done += step;
        }

        node       = &_page->nodes[_node];
        node->text = at;
    }

    // over the text's NUL
    _page->text_used -= 1u;

    if (!d_internal_man_copy(_page,
                             _bytes,
                             _size,
                             _sink,
                             &at))
    {
        return false;
    }

    node        = &_page->nodes[_node];
    node->size += _size;

    return true;
}

/*
d_internal_man_info
  The bytes copied, and the node's info set to them.
*/
bool
d_internal_man_info(
    struct dj_parse_man_page*  _page,
    uint32_t                   _node,
    const char*                _bytes,
    uint32_t                   _size,
    struct dj_parse_diag_sink* _sink
)
{
    uint32_t at = 0u;

    // no node takes no info
    if (_node == D_PARSE_MAN_NO_NODE)
    {
        return false;
    }

    // the copy failed the page
    if (!d_internal_man_copy(_page,
                             _bytes,
                             _size,
                             _sink,
                             &at))
    {
        return false;
    }

    _page->nodes[_node].info      = at;
    _page->nodes[_node].info_size = _size;

    return true;
}

/*
d_internal_man_add_text
  A node added, then its text set.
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
)
{
    const uint32_t node = d_internal_man_add(_page,
                                             _parent,
                                             _type,
                                             _span,
                                             _sink);

    // the node, or its text, failed the page
    if ( (node == D_PARSE_MAN_NO_NODE) ||
         (!d_internal_man_text(_page,
                               node,
                               _bytes,
                               _size,
                               _sink)) )
    {
        return D_PARSE_MAN_NO_NODE;
    }

    return node;
}

/*
d_internal_man_to_last
  The node unlinked from among its siblings and linked again after the last.
*/
void
d_internal_man_to_last(
    struct dj_parse_man_page* _page,
    uint32_t                  _node
)
{
    struct dj_parse_man_page_node* nodes  = _page->nodes;
    const uint32_t                 parent = nodes[_node].parent;
    uint32_t                       before = D_PARSE_MAN_NO_NODE;
    uint32_t                       at     = nodes[parent].first;

    // already last
    if (nodes[parent].last == _node)
    {
        return;
    }

    // the sibling before it, if any
    while ( (at != D_PARSE_MAN_NO_NODE) &&
            (at != _node) )
    {
        before = at;
        at     = nodes[at].next;
    }

    // out of the chain, then in again at its end
    if (before == D_PARSE_MAN_NO_NODE)
    {
        nodes[parent].first = nodes[_node].next;
    }
    else
    {
        nodes[before].next = nodes[_node].next;
    }

    nodes[nodes[parent].last].next = _node;
    nodes[_node].next              = D_PARSE_MAN_NO_NODE;
    nodes[parent].last             = _node;

    return;
}


//==============================================================================
// 3.  THE DESCRIPTION
//==============================================================================

/*
d_internal_man_json
  The tree's node.
*/
const struct dj_parse_json_node*
d_internal_man_json(
    const struct dj_parse_man_help* _help,
    uint32_t                        _node
)
{
    return d_parse_json_tree_node(&_help->json,
                                  _node);
}

/*
d_internal_man_member
  The tree's lookup, by a NUL-terminated name.
*/
uint32_t
d_internal_man_member(
    const struct dj_parse_man_help* _help,
    uint32_t                        _object,
    const char*                     _name
)
{
    const struct dj_parse_json_node* node = d_internal_man_json(_help,
                                                                _object);

    // only an object has members
    if ( (node == NULL) ||
         (node->kind != (uint8_t)D_PARSE_JSON_OBJECT) )
    {
        return D_PARSE_JSON_NO_NODE;
    }

    return d_parse_json_tree_member(&_help->json,
                                    _object,
                                    _name,
                                    (uint32_t)strlen(_name));
}

/*
d_internal_man_string
  A string's text, or NULL for any other value.
*/
const char*
d_internal_man_string(
    const struct dj_parse_man_help* _help,
    uint32_t                        _node,
    uint32_t*                       _size
)
{
    const struct dj_parse_json_node* node = d_internal_man_json(_help,
                                                                _node);

    // only a string has text here
    if ( (node == NULL) ||
         (node->kind != (uint8_t)D_PARSE_JSON_STRING) )
    {
        return NULL;
    }

    return d_parse_json_tree_text(&_help->json,
                                  _node,
                                  _size);
}

/*
d_internal_man_member_string
  The member's value's text.
*/
const char*
d_internal_man_member_string(
    const struct dj_parse_man_help* _help,
    uint32_t                        _object,
    const char*                     _name,
    uint32_t*                       _size
)
{
    return d_internal_man_string(_help,
                                 d_internal_man_member(_help,
                                                       _object,
                                                       _name),
                                 _size);
}

/*
d_internal_man_member_true
  The member's value is JSON's true.
*/
bool
d_internal_man_member_true(
    const struct dj_parse_man_help* _help,
    uint32_t                        _object,
    const char*                     _name
)
{
    const struct dj_parse_json_node* node =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _object,
                                                  _name));

    return ( (node != NULL) &&
             (node->kind == (uint8_t)D_PARSE_JSON_TRUE) );
}

/**
 * @brief Reports a description's member that is not of its shape.
 *
 * @param[in,out] _help  the description, whose member it is.
 * @param[in,out] _sink  the sink; may be NULL.
 * @param[in]     _node  the member's value, for its span; may be none.
 * @param[in]     _what  the member's name.
 */
static
void
d_internal_man_help_shape(
    struct dj_parse_man_help*  _help,
    struct dj_parse_diag_sink* _sink,
    uint32_t                   _node,
    const char*                _what
)
{
    const struct dj_parse_json_node* node   = d_internal_man_json(_help,
                                                                  _node);
    struct dj_parse_diag_report      report = { 0 };
    const struct dj_parse_diag_fact  fact   =
        d_parse_diag_fact_text("what",
                               _what,
                               (uint32_t)strlen(_what));

    // nothing to report into
    if (_sink == NULL)
    {
        return;
    }

    report.severity   = (uint8_t)D_PARSE_SEVERITY_ERROR;
    report.domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_MAN;
    report.code       = (uint16_t)D_PARSE_MAN_DIAG_SHAPE;
    report.span       = (node != NULL) ? node->span : d_parse_span_unknown();
    report.pattern    = d_internal_man_pattern(report.code);
    report.facts      = &fact;
    report.fact_count = 1u;

    (void)d_parse_diag_report(_sink,
                              &report,
                              1u);

    return;
}

/**
 * @brief Reports a description's format the renderer does not read.
 *
 * @param[in,out] _sink  the sink; may be NULL.
 * @param[in]     _code  enum dj_parse_man_diag: FORMAT, MAJOR or MINOR.
 * @param[in]     _span  the format's span.
 * @param[in]     _what  the format as written; may be NULL.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_man_help_format(
    struct dj_parse_diag_sink* _sink,
    uint16_t                   _code,
    struct dj_parse_span       _span,
    const char*                _what,
    uint32_t                   _size
)
{
    struct dj_parse_diag_report report = { 0 };
    const struct dj_parse_diag_fact facts[2] =
    {
        d_parse_diag_fact_text("what",
                               _what,
                               _size),
        d_parse_diag_fact_text("have",
                               "djinterp.help/1.0",
                               17u)
    };

    // nothing to report into
    if (_sink == NULL)
    {
        return;
    }

    report.severity   = (uint8_t)D_PARSE_SEVERITY_ERROR;
    report.domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_MAN;
    report.code       = _code;
    report.span       = _span;
    report.pattern    = d_internal_man_pattern(_code);
    report.facts      = facts;
    report.fact_count = (_code == (uint16_t)D_PARSE_MAN_DIAG_FORMAT)
                        ? (uint16_t)0u
                        : (uint16_t)2u;

    (void)d_parse_diag_report(_sink,
                              &report,
                              1u);

    return;
}

/**
 * @brief Reads a decimal number of a version, up to a dot or the end.
 *
 * @param[in]     _text  the version's text.
 * @param[in]     _size  its bytes.
 * @param[in,out] _at    where the number starts; where it stopped, after.
 * @param[out]    _out   the number.
 * @return true where one to four digits were read.
 */
static
bool
d_internal_man_version_part(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _at,
    uint16_t*   _out
)
{
    const uint32_t start = *_at;
    uint32_t       value = 0u;

    // the digits, at most four of them
    while ( (*_at < _size)        &&
            (_text[*_at] >= '0')  &&
            (_text[*_at] <= '9')  &&
            (*_at - start < 4u) )
    {
        value = (value * 10u) + (uint32_t)(_text[*_at] - '0');
        *_at += 1u;
    }

    *_out = (uint16_t)value;

    return ( (*_at > start) &&
             ( (*_at == _size) ||
               (_text[*_at] == '.') ) );
}

/**
 * @brief Reads a description's format: "djinterp.help/", MAJOR, a dot,
 *        MINOR, and nothing after.
 *
 * @param[in]  _text   the format's text; NULL for none.
 * @param[in]  _size   its bytes.
 * @param[out] _major  the major version.
 * @param[out] _minor  the minor version.
 * @return true where the text is the help's format.
 */
static
bool
d_internal_man_version_read(
    const char* _text,
    uint32_t    _size,
    uint16_t*   _major,
    uint16_t*   _minor
)
{
    static const char prefix[] = "djinterp.help/";
    uint32_t          at       = (uint32_t)sizeof(prefix) - 1u;

    // no format, or not the help's
    if ( (_text == NULL)  ||
         (_size <= at)    ||
         (memcmp(_text,
                 prefix,
                 (size_t)at) != 0) )
    {
        return false;
    }

    // MAJOR, a dot, MINOR, and nothing after
    if ( (!d_internal_man_version_part(_text,
                                       _size,
                                       &at,
                                       _major)) ||
         (at == _size) )
    {
        return false;
    }

    at += 1u;

    // the minor ends the text
    return ( (d_internal_man_version_part(_text,
                                          _size,
                                          &at,
                                          _minor)) &&
             (at == _size) );
}

/**
 * @brief Checks a description's format: "djinterp.help/MAJOR.MINOR", of the
 *        major the renderer reads and a minor no newer than it knows.
 *
 * @param[in,out] _help  the description, whose version is set.
 * @param[in,out] _sink  the sink; may be NULL.
 * @return true where the renderer reads it.
 */
static
bool
d_internal_man_help_version(
    struct dj_parse_man_help*  _help,
    struct dj_parse_diag_sink* _sink
)
{
    const uint32_t                   node =
        d_internal_man_member(_help,
                              _help->root,
                              "format");
    const struct dj_parse_json_node* json = d_internal_man_json(_help,
                                                                node);
    uint32_t                         size = 0u;
    const char*                      text = d_internal_man_string(_help,
                                                                  node,
                                                                  &size);
    const struct dj_parse_json_node* root = d_internal_man_json(_help,
                                                                _help->root);
    const struct dj_parse_span       span =
        (json != NULL) ? json->span
                       : ( (root != NULL) ? root->span
                                          : d_parse_span_unknown() );

    // the help's format, and its version
    if (!d_internal_man_version_read(text,
                                     size,
                                     &_help->major,
                                     &_help->minor))
    {
        d_internal_man_help_format(_sink,
                                   (uint16_t)D_PARSE_MAN_DIAG_FORMAT,
                                   span,
                                   text,
                                   size);

        return false;
    }

    // a major the renderer does not read: a shape it cannot trust
    if (_help->major != (uint16_t)D_INTERNAL_MAN_KNOWN_MAJOR)
    {
        d_internal_man_help_format(_sink,
                                   (uint16_t)D_PARSE_MAN_DIAG_MAJOR,
                                   span,
                                   text,
                                   size);

        return false;
    }

    // a newer minor adds a member the renderer has not learnt
    if (_help->minor > (uint16_t)D_INTERNAL_MAN_KNOWN_MINOR)
    {
        d_internal_man_help_format(_sink,
                                   (uint16_t)D_PARSE_MAN_DIAG_MINOR,
                                   span,
                                   text,
                                   size);

        return false;
    }

    return true;
}

// dj_internal_man_top
//   struct: a description's top member: its name, the kind it must be,
// whether it must be there, and where in dj_parse_man_help its index goes.
struct dj_internal_man_top
{
    const char* name;
    uint8_t     kind;
    uint8_t     required;
    size_t      offset;
};

// dj_internal_man_tops
//   table: the description's top members, as HELP_JSON.md gives them, in its
// order.
static const struct dj_internal_man_top dj_internal_man_tops[] =
{
    { "program",       (uint8_t)D_PARSE_JSON_STRING, 1u,
      offsetof(struct dj_parse_man_help, program)       },
    { "version",       (uint8_t)D_PARSE_JSON_STRING, 0u,
      offsetof(struct dj_parse_man_help, version)       },
    { "command",       (uint8_t)D_PARSE_JSON_OBJECT, 1u,
      offsetof(struct dj_parse_man_help, command)       },
    { "settings",      (uint8_t)D_PARSE_JSON_ARRAY,  0u,
      offsetof(struct dj_parse_man_help, settings)      },
    { "variables",     (uint8_t)D_PARSE_JSON_ARRAY,  0u,
      offsetof(struct dj_parse_man_help, variables)     },
    { "prefixes",      (uint8_t)D_PARSE_JSON_ARRAY,  0u,
      offsetof(struct dj_parse_man_help, prefixes)      },
    { "exit_statuses", (uint8_t)D_PARSE_JSON_ARRAY,  0u,
      offsetof(struct dj_parse_man_help, exit_statuses) },
    { "djins",         (uint8_t)D_PARSE_JSON_ARRAY,  0u,
      offsetof(struct dj_parse_man_help, djins)         },
    { "reserved",      (uint8_t)D_PARSE_JSON_ARRAY,  0u,
      offsetof(struct dj_parse_man_help, reserved)      },
    { "sections",      (uint8_t)D_PARSE_JSON_ARRAY,  0u,
      offsetof(struct dj_parse_man_help, sections)      }
};

// dj_internal_man_tops_count
//   constant: how many rows dj_internal_man_tops has.
static const uint32_t dj_internal_man_tops_count =
    (uint32_t)(sizeof(dj_internal_man_tops) / sizeof(dj_internal_man_tops[0]));

/**
 * @brief Finds a top member and checks its kind, setting its index.
 *
 * @param[in,out] _help      the description.
 * @param[in,out] _sink      the sink; may be NULL.
 * @param[in]     _name      the member's name.
 * @param[in]     _kind      enum dj_parse_json_kind it must be.
 * @param[in]     _required  whether it must be there.
 * @param[out]    _out       its index, or D_PARSE_JSON_NO_NODE.
 * @return true where it is of its kind, or absent and not required.
 */
static
bool
d_internal_man_help_top(
    struct dj_parse_man_help*  _help,
    struct dj_parse_diag_sink* _sink,
    const char*                _name,
    uint8_t                    _kind,
    bool                       _required,
    uint32_t*                  _out
)
{
    const uint32_t                   node = d_internal_man_member(_help,
                                                                  _help->root,
                                                                  _name);
    const struct dj_parse_json_node* json = d_internal_man_json(_help,
                                                                node);

    *_out = D_PARSE_JSON_NO_NODE;

    // absent: an error only where it is required
    if (json == NULL)
    {
        if (_required)
        {
            d_internal_man_help_shape(_help,
                                      _sink,
                                      _help->root,
                                      _name);
        }

        return !_required;
    }

    // a null where a value may be absent reads as absent
    if ( (json->kind == (uint8_t)D_PARSE_JSON_NULL) &&
         (!_required) )
    {
        return true;
    }

    // of another kind
    if (json->kind != _kind)
    {
        d_internal_man_help_shape(_help,
                                  _sink,
                                  node,
                                  _name);

        return false;
    }

    *_out = node;

    return true;
}

/*
d_parse_man_help_read
  The text read whole into the description's tree, then its format checked
and its top members found.
*/
bool
d_parse_man_help_read(
    struct dj_parse_man_help*  _help,
    const struct dj_source*    _source,
    struct dj_parse_diag_sink* _sink
)
{
    struct dj_parse_json_reader      reader = { 0 };
    const struct dj_parse_json_node* root   = NULL;
    bool                             ok     = true;
    uint32_t                         i      = 0u;

    memset(_help,
           0,
           sizeof(*_help));
    _help->root          = D_PARSE_JSON_NO_NODE;
    _help->program       = D_PARSE_JSON_NO_NODE;
    _help->version       = D_PARSE_JSON_NO_NODE;
    _help->command       = D_PARSE_JSON_NO_NODE;
    _help->settings      = D_PARSE_JSON_NO_NODE;
    _help->variables     = D_PARSE_JSON_NO_NODE;
    _help->prefixes      = D_PARSE_JSON_NO_NODE;
    _help->exit_statuses = D_PARSE_JSON_NO_NODE;
    _help->djins         = D_PARSE_JSON_NO_NODE;
    _help->reserved      = D_PARSE_JSON_NO_NODE;
    _help->sections      = D_PARSE_JSON_NO_NODE;

    // the tree's first storage
    if (!d_parse_json_tree_init_heap(&_help->json))
    {
        return false;
    }

    d_parse_json_reader_init(&reader,
                             _source,
                             _sink,
                             D_PARSE_JSON_OPT_NONE);

    // the text is no JSON the tree could hold
    if (!d_parse_json_tree_read(&_help->json,
                                &reader))
    {
        return false;
    }

    _help->root = d_parse_json_tree_root(&_help->json);
    root        = d_internal_man_json(_help,
                                      _help->root);

    // a description is an object
    if ( (root == NULL) ||
         (root->kind != (uint8_t)D_PARSE_JSON_OBJECT) )
    {
        d_internal_man_help_shape(_help,
                                  _sink,
                                  _help->root,
                                  "description");

        return false;
    }

    // the format first: nothing else is trusted without it
    if (!d_internal_man_help_version(_help,
                                     _sink))
    {
        return false;
    }

    // each top member of its kind; a wrong one reported, then the next
    for (i = 0u; i < dj_internal_man_tops_count; ++i)
    {
        const struct dj_internal_man_top* top = &dj_internal_man_tops[i];

        ok = ( (d_internal_man_help_top(
                    _help,
                    _sink,
                    top->name,
                    top->kind,
                    (top->required != 0u),
                    (uint32_t*)((char*)_help + top->offset))) &&
               (ok) );
    }

    return ok;
}

/*
d_parse_man_help_release
  The tree's storage given back.
*/
void
d_parse_man_help_release(
    struct dj_parse_man_help* _help
)
{
    d_parse_json_tree_release(&_help->json);
    memset(_help,
           0,
           sizeof(*_help));

    return;
}


//==============================================================================
// 4.  THE PAGE
//==============================================================================

/*
d_parse_man_options_init
  The knob's span modes; every other choice the description's or none.
*/
void
d_parse_man_options_init(
    struct dj_parse_man_options* _options
)
{
    memset(_options,
           0,
           sizeof(*_options));
    _options->spans   = (unsigned)D_CFG_PARSE_MAN_SPANS;
    _options->section = 1u;

    return;
}

/*
d_parse_man_page_init
  An empty page whose arena's first byte, the empty text, is written.
*/
bool
d_parse_man_page_init(
    struct dj_parse_man_page* _page
)
{
    uint32_t capacity = 256u;

    memset(_page,
           0,
           sizeof(*_page));
    _page->root = D_PARSE_MAN_NO_NODE;
    _page->text = (char*)d_parse_grow(NULL,
                                      &capacity,
                                      256u,
                                      1u,
                                      1);

    // the first allocation failed
    if (_page->text == NULL)
    {
        return false;
    }

    _page->text[0]       = '\0';
    _page->text_used     = 1u;
    _page->text_capacity = capacity;

    return true;
}

/*
d_parse_man_page_release
  The page's storage given back.
*/
void
d_parse_man_page_release(
    struct dj_parse_man_page* _page
)
{
    free(_page->nodes);
    free(_page->text);
    memset(_page,
           0,
           sizeof(*_page));
    _page->root = D_PARSE_MAN_NO_NODE;

    return;
}


//==============================================================================
// 5.  WALKING
//==============================================================================

/*
d_parse_man_page_root
  The page's node, where it has one.
*/
uint32_t
d_parse_man_page_root(
    const struct dj_parse_man_page* _page
)
{
    return (_page->count != 0u) ? _page->root : D_PARSE_MAN_NO_NODE;
}

/*
d_parse_man_page_node
  The node at an index the page holds.
*/
const struct dj_parse_man_page_node*
d_parse_man_page_node(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index
)
{
    return (_index < _page->count) ? &_page->nodes[_index] : NULL;
}

/*
d_parse_man_page_text
  The node's text in the arena.
*/
const char*
d_parse_man_page_text(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index,
    uint32_t*                       _size
)
{
    const struct dj_parse_man_page_node* node = d_parse_man_page_node(_page,
                                                                 _index);

    // no such node
    if (node == NULL)
    {
        return NULL;
    }

    // the size, where it is asked for
    if (_size != NULL)
    {
        *_size = node->size;
    }

    return _page->text + node->text;
}

/*
d_parse_man_page_info
  The node's info in the arena.
*/
const char*
d_parse_man_page_info(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index,
    uint32_t*                       _size
)
{
    const struct dj_parse_man_page_node* node = d_parse_man_page_node(_page,
                                                                 _index);

    // no such node
    if (node == NULL)
    {
        return NULL;
    }

    // the size, where it is asked for
    if (_size != NULL)
    {
        *_size = node->info_size;
    }

    return _page->text + node->info;
}


#endif  // D_INTERNAL_PARSE_MAN
