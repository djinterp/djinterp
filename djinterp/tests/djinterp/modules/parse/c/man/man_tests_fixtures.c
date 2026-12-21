/*******************************************************************************
* djinterp [parse.man]                                      man_tests_fixtures.c
*
* The man suite's fixtures: the data by name, a page made from a description
* and its prose or read from mdoc, its diagnostics as one line, a form
* written into a buffer, and a model's dump, which holds two models to each
* other.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/man/man_tests_fixtures.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./man_tests.h"  // corresponding header
// std
#include <stdio.h>  // snprintf


//==============================================================================
// 1.  RUNS
//==============================================================================

// dj_internal_names
//   table: each code's name, by its value, as D_PARSE_MAN_CODES gives it.
static const char* const dj_internal_names[] =
{
// D_TESTS_MAN_NAME_ROW
//   macro: a code's row, as its name's string.
#define D_TESTS_MAN_NAME_ROW(_m, _number, _name, _class, _grade, _template,    \
                             _facts)                                          \
    #_name,
    D_PARSE_MAN_CODES(D_TESTS_MAN_NAME_ROW, man)
#undef D_TESTS_MAN_NAME_ROW
};

/*
d_tests_man_datum
  A file of the data, by name.
*/
const struct dj_tests_man_datum*
d_tests_man_datum(
    const char* _name
)
{
    size_t i = 0u;

    for (i = 0u; i < dj_tests_man_data_count; ++i)
    {
        if (strcmp(dj_tests_man_data[i].name,
                   _name) == 0)
        {
            return &dj_tests_man_data[i];
        }
    }

    return NULL;
}

/**
 * @brief Readies a run's sink and page, empty.
 *
 * @param[out] _run  the run.
 */
static
void
d_internal_open(
    struct dj_tests_man_run* _run
)
{
    memset(_run,
           0,
           sizeof(*_run));
    d_parse_diag_sink_init(&_run->sink,
                           _run->items,
                           D_TESTS_MAN_DIAGS,
                           _run->text,
                           D_TESTS_MAN_TEXT);
    d_parse_diag_sink_facts(&_run->sink,
                            _run->facts,
                            D_TESTS_MAN_TEXT);
    (void)d_parse_man_page_init(&_run->page);

    return;
}

/*
d_tests_man_make
  The description read, then the page built from it and the prose.
*/
void
d_tests_man_make(
    struct dj_tests_man_run* _run,
    const char*              _description,
    const char*              _prose,
    unsigned                 _spans
)
{
    struct dj_parse_man_options options = {0};

    d_internal_open(_run);
    d_parse_man_options_init(&options);
    options.spans = _spans;
    options.date  = D_TESTS_MAN_DATE;
    d_source_init(&_run->description,
                  _description,
                  strlen(_description),
                  "djinterp.help.json");
    _run->description.id = 1u;

    // the prose, where there is one
    if (_prose != NULL)
    {
        d_source_init(&_run->prose,
                      _prose,
                      strlen(_prose),
                      "djinterp.md");
        _run->prose.id = 2u;
    }

    _run->read = d_parse_man_help_read(&_run->help,
                                       &_run->description,
                                       &_run->sink);

    if (_run->read)
    {
        _run->built = d_parse_man_page_from_help(&_run->page,
                                                 &_run->help,
                                                 (_prose != NULL)
                                                 ? &_run->prose
                                                 : NULL,
                                                 &options,
                                                 &_run->sink);
    }

    return;
}

/*
d_tests_man_djinterp
  djinterp's description, from the data.
*/
void
d_tests_man_djinterp(
    struct dj_tests_man_run* _run,
    const char*              _prose,
    unsigned                 _spans
)
{
    const struct dj_tests_man_datum* help =
        d_tests_man_datum("djinterp.help.json");

    d_tests_man_make(_run,
                     (help != NULL) ? (const char*)help->bytes : "",
                     _prose,
                     _spans);

    return;
}

/*
d_tests_man_mdoc
  The page read from its mdoc.
*/
void
d_tests_man_mdoc(
    struct dj_tests_man_run* _run,
    const char*              _text
)
{
    struct dj_parse_man_options options = {0};

    d_internal_open(_run);
    d_parse_man_options_init(&options);
    options.date = D_TESTS_MAN_DATE;
    d_source_init(&_run->description,
                  _text,
                  strlen(_text),
                  "page.1");
    _run->description.id = 1u;
    _run->read           = true;
    _run->built          = d_parse_man_page_from_mdoc(&_run->page,
                                                      &_run->description,
                                                      &options,
                                                      &_run->sink);

    return;
}

/*
d_tests_man_close
  The description and the page freed.
*/
void
d_tests_man_close(
    struct dj_tests_man_run* _run
)
{
    d_parse_man_help_release(&_run->help);
    d_parse_man_page_release(&_run->page);

    return;
}

/*
d_tests_man_diags
  Each diagnostic as line:column:code.
*/
void
d_tests_man_diags(
    const struct dj_tests_man_run* _run,
    char*                          _out,
    size_t                         _capacity
)
{
    size_t   used = 0u;
    uint32_t i    = 0u;

    _out[0] = '\0';

    for (i = 0u; i < _run->sink.count; ++i)
    {
        const struct dj_parse_diagnostic* diag  = d_parse_diag_at(&_run->sink,
                                                                  i);
        const size_t                      room  = _capacity - used;
        int                               wrote = 0;

        if (diag == NULL)
        {
            continue;
        }

        wrote = snprintf(_out + used,
                         room,
                         "%s%u:%u:%s",
                         (used != 0u) ? " " : "",
                         (unsigned)diag->span.line,
                         (unsigned)diag->span.column,
                         ( (diag->domain == D_PARSE_DIAG_DOMAIN_MAN) &&
                           (diag->code <
                            sizeof(dj_internal_names) /
                            sizeof(dj_internal_names[0])) )
                         ? dj_internal_names[diag->code]
                         : "other");

        // the line is full
        if ( (wrote < 0) ||
             ((size_t)wrote >= room) )
        {
            break;
        }

        used += (size_t)wrote;
    }

    return;
}

/*
d_tests_man_diags_are
  The run's line held to the one wanted.
*/
bool
d_tests_man_diags_are(
    const struct dj_tests_man_run* _run,
    const char*                    _diags
)
{
    char line[1024];  // filled before it is read

    d_tests_man_diags(_run,
                      line,
                      sizeof(line));

    // what they are, where they are not those wanted
    if (strcmp(line,
               _diags) != 0)
    {
        D_TEST_NOTE("diagnostics: \"%s\", not \"%s\"",
                    line,
                    _diags);

        return false;
    }

    return true;
}


//==============================================================================
// 2.  FORMS
//==============================================================================

/**
 * @brief Takes a form's bytes into the buffer it is written to.
 *
 * @param[in,out] _ctx    the buffer.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 * @return true, or false where the buffer is full.
 */
static
bool
d_internal_take(
    void*       _ctx,
    const char* _bytes,
    size_t      _size
)
{
    struct dj_tests_man_out* out = (struct dj_tests_man_out*)_ctx;

    // no room, and room for its NUL kept
    if (out->used + _size >= D_TESTS_MAN_OUT)
    {
        out->full = true;

        return false;
    }

    memcpy(out->bytes + out->used,
           _bytes,
           _size);
    out->used += _size;

    return true;
}

/*
d_tests_man_write
  The form written whole into the buffer.
*/
bool
d_tests_man_write(
    const struct dj_parse_man_page* _page,
    enum dj_parse_man_format        _format,
    struct dj_tests_man_out*        _out
)
{
    bool ok = false;

    _out->used = 0u;
    _out->full = false;
    ok         = d_parse_man_write(_page,
                                   _format,
                                   d_internal_take,
                                   _out);
    _out->bytes[_out->used] = '\0';

    return ( (ok) &&
             (!_out->full) );
}


//==============================================================================
// 3.  DUMPS
//==============================================================================

// dj_internal_letters
//   constant: each node type's letter, by its value; TEXT and SOFTBREAK, which
// a dump writes as text, have none.
static const char dj_internal_letters[] = "?PSspliTthqLY_cebkx_rnoa";

// dj_internal_classes
//   constant: each code span kind's class, by its value: the mdoc macro it is
// written with, as a digit, so that two kinds one macro writes are one -
// plain and literal Li, a setting and a djin Va, a command and a value Cm.
static const char dj_internal_classes[] = "0123456240";

// dj_internal_dump
//   struct: a dump being written: its place, its room, what is used, the text
// held until a node or the end of a node's children, and whether the next
// text begins a node's children.
struct dj_internal_dump
{
    char*  out;
    size_t capacity;
    size_t used;
    char   held[4096];
    size_t size;
    bool   fresh;
    bool   fits;
};

/**
 * @brief Writes bytes to a dump.
 *
 * @param[in,out] _dump   the dump.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 */
static
void
d_internal_put(
    struct dj_internal_dump* _dump,
    const char*              _bytes,
    size_t                   _size
)
{
    // no room
    if (_dump->used + _size >= _dump->capacity)
    {
        _dump->fits = false;

        return;
    }

    memcpy(_dump->out + _dump->used,
           _bytes,
           _size);
    _dump->used += _size;

    return;
}

/**
 * @brief Holds text, its runs of spaces and line ends one space, none at
 *        the start of a node's children.
 *
 * @param[in,out] _dump  the dump.
 * @param[in]     _text  the text.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_hold(
    struct dj_internal_dump* _dump,
    const char*              _text,
    size_t                   _size
)
{
    size_t i = 0u;

    for (i = 0u; i < _size; ++i)
    {
        const bool space = ( (_text[i] == ' ')   ||
                             (_text[i] == '\n')  ||
                             (_text[i] == '\t') );

        // a space after a space, or first
        if ( (space) &&
             ( ( (_dump->size == 0u) &&
                 (_dump->fresh) ) ||
               ( (_dump->size != 0u) &&
                 (_dump->held[_dump->size - 1u] == ' ') ) ) )
        {
            continue;
        }

        if (_dump->size + 1u >= sizeof(_dump->held))
        {
            _dump->fits = false;

            return;
        }

        _dump->held[_dump->size] = space ? ' ' : _text[i];
        _dump->size             += 1u;
    }

    return;
}

/**
 * @brief Writes the held text, quoted, a space at its end dropped where the
 *        node's children end.
 *
 * @param[in,out] _dump  the dump.
 * @param[in]     _end   whether the node's children end here.
 */
static
void
d_internal_flush(
    struct dj_internal_dump* _dump,
    bool                     _end
)
{
    if ( (_end)               &&
         (_dump->size != 0u)  &&
         (_dump->held[_dump->size - 1u] == ' ') )
    {
        _dump->size -= 1u;
    }

    if (_dump->size != 0u)
    {
        d_internal_put(_dump,
                       "\"",
                       1u);
        d_internal_put(_dump,
                       _dump->held,
                       _dump->size);
        d_internal_put(_dump,
                       "\"",
                       1u);
    }

    _dump->size  = 0u;
    _dump->fresh = false;

    return;
}

/**
 * @brief Writes a node and its children.
 *
 * @param[in,out] _dump   the dump.
 * @param[in]     _page   the page.
 * @param[in]     _index  the node.
 */
static
void
d_internal_node(
    struct dj_internal_dump*        _dump,
    const struct dj_parse_man_page* _page,
    uint32_t                        _index
)
{
    const struct dj_parse_man_page_node* node  = d_parse_man_page_node(_page,
                                                                       _index);
    uint32_t                             size  = 0u;
    const char*                          text  = d_parse_man_page_text(_page,
                                                                       _index,
                                                                       &size);
    uint32_t                             isize = 0u;
    const char*                          info  = d_parse_man_page_info(_page,
                                                                       _index,
                                                                       &isize);
    char                                 head[64];  // filled before it is read
    uint32_t                             at    = 0u;
    int                                  wrote = 0;

    // text, and a line's break, are held
    if (node->type == (uint8_t)D_PARSE_MAN_NODE_TEXT)
    {
        d_internal_hold(_dump,
                        text,
                        size);

        return;
    }

    if (node->type == (uint8_t)D_PARSE_MAN_NODE_SOFTBREAK)
    {
        d_internal_hold(_dump,
                        " ",
                        1u);

        return;
    }

    // the node: its letter, its kind, its flags but WRITTEN, an ordered
    // list's first number, its text, and its info but a literal's
    d_internal_flush(_dump,
                     false);
    wrote = snprintf(head,
                     sizeof(head),
                     "%c%u.%x%s%u",
                     (node->type < sizeof(dj_internal_letters) - 1u)
                     ? dj_internal_letters[node->type]
                     : '?',
                     (unsigned)(dj_internal_classes[node->kind % 10u] - '0'),
                     (unsigned)(node->flags &
                                (uint16_t)~D_PARSE_MAN_FLAG_WRITTEN),
                     ((node->flags & D_PARSE_MAN_FLAG_ORDERED) != 0u) ? "#"
                                                                      : "",
                     ((node->flags & D_PARSE_MAN_FLAG_ORDERED) != 0u)
                     ? (unsigned)node->start
                     : 0u);

    if (wrote > 0)
    {
        d_internal_put(_dump,
                       head,
                       ((size_t)wrote < sizeof(head)) ? (size_t)wrote
                                                      : sizeof(head) - 1u);
    }

    if (size != 0u)
    {
        d_internal_put(_dump,
                       "<",
                       1u);
        d_internal_put(_dump,
                       text,
                       size);
        d_internal_put(_dump,
                       ">",
                       1u);
    }

    if ( (isize != 0u) &&
         (node->type != (uint8_t)D_PARSE_MAN_NODE_LITERAL) )
    {
        d_internal_put(_dump,
                       "{",
                       1u);
        d_internal_put(_dump,
                       info,
                       isize);
        d_internal_put(_dump,
                       "}",
                       1u);
    }

    // its children
    if (node->first != D_PARSE_MAN_NO_NODE)
    {
        d_internal_put(_dump,
                       "[",
                       1u);
        _dump->fresh = true;

        for (at = node->first;
             at != D_PARSE_MAN_NO_NODE;
             at = d_parse_man_page_node(_page,
                                        at)->next)
        {
            d_internal_node(_dump,
                            _page,
                            at);
        }

        d_internal_flush(_dump,
                         true);
        d_internal_put(_dump,
                       "]",
                       1u);
    }

    return;
}

/*
d_tests_man_dump
  The page from its root.
*/
bool
d_tests_man_dump(
    const struct dj_parse_man_page* _page,
    char*                           _out,
    size_t                          _capacity
)
{
    static struct dj_internal_dump dump;
    const uint32_t                 root = d_parse_man_page_root(_page);

    memset(&dump,
           0,
           sizeof(dump));
    dump.out      = _out;
    dump.capacity = _capacity;
    dump.fits     = true;

    if (root != D_PARSE_MAN_NO_NODE)
    {
        d_internal_node(&dump,
                        _page,
                        root);
    }

    _out[dump.used] = '\0';

    return dump.fits;
}

/**
 * @brief The first node below a node, itself first, of a type and a text.
 *
 * @param[in] _page   the page.
 * @param[in] _index  the node.
 * @param[in] _type   enum dj_parse_man_node.
 * @param[in] _text   the text; NULL for any.
 * @return the node's index; D_PARSE_MAN_NO_NODE for none.
 */
static
uint32_t
d_internal_find(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index,
    int                             _type,
    const char*                     _text
)
{
    const struct dj_parse_man_page_node* node  = d_parse_man_page_node(_page,
                                                                       _index);
    uint32_t                             size  = 0u;
    const char*                          text  = d_parse_man_page_text(_page,
                                                                       _index,
                                                                       &size);
    uint32_t                             at    = node->first;
    uint32_t                             found = D_PARSE_MAN_NO_NODE;

    if ( (node->type == (uint8_t)_type) &&
         ( (_text == NULL) ||
           (strcmp(text,
                   _text) == 0) ) )
    {
        return _index;
    }

    while ( (at != D_PARSE_MAN_NO_NODE) &&
            (found == D_PARSE_MAN_NO_NODE) )
    {
        found = d_internal_find(_page,
                                at,
                                _type,
                                _text);
        at    = d_parse_man_page_node(_page,
                                      at)->next;
    }

    return found;
}

/*
d_tests_man_find
  From the root down.
*/
uint32_t
d_tests_man_find(
    const struct dj_parse_man_page* _page,
    int                             _type,
    const char*                     _text
)
{
    const uint32_t root = d_parse_man_page_root(_page);

    return (root != D_PARSE_MAN_NO_NODE)
           ? d_internal_find(_page,
                             root,
                             _type,
                             _text)
           : D_PARSE_MAN_NO_NODE;
}
