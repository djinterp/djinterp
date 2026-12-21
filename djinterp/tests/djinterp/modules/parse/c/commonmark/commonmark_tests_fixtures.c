/*******************************************************************************
* djinterp [parse.commonmark]                        commonmark_tests_fixtures.c
*
* The CommonMark suite's fixtures: a run that reads a text's events, a trace
* of them, an HTML renderer over them as the specification's examples are
* written (the reference renderer's way: a tight item's paragraph bare, an
* image's alt its children's text, a destination percent-encoded where it
* must be), and the walk that holds a tree to its events.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_fixtures.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header
// std
#include <stdio.h>  // snprintf


//==============================================================================
// 1.  RUNS
//==============================================================================

/*
d_tests_commonmark_storage
  A slot's static buffer, given to a reader where the build lets it take
nothing from the heap.
*/
void
d_tests_commonmark_storage(
    struct dj_parse_commonmark_reader* _reader,
    unsigned                           _slot
)
{
#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 0)
    // dj_tests_commonmark_buffers
    //   variable: three readers' storage, a slot each.
    static uint64_t dj_tests_commonmark_buffers[3][D_TESTS_COMMONMARK_STORAGE /
                                                   8u];

    d_parse_commonmark_reader_storage(_reader,
                                      dj_tests_commonmark_buffers[_slot % 3u],
                                      (uint32_t)D_TESTS_COMMONMARK_STORAGE);
#else
    // the heap serves
    (void)_reader;
    (void)_slot;
#endif

    return;
}

/*
d_tests_commonmark_datum
  A file of the data, by name.
*/
const struct dj_tests_commonmark_datum*
d_tests_commonmark_datum(
    const char* _name
)
{
    // each file of the data
    for (size_t i = 0u; i < d_tests_commonmark_data_count; ++i)
    {
        // this one
        if (strcmp(d_tests_commonmark_data[i].name,
                   _name) == 0)
        {
            return &d_tests_commonmark_data[i];
        }
    }

    return NULL;
}

/*
d_tests_commonmark_open
  The run zeroed, its source, its sink where asked for, and its reader.
*/
void
d_tests_commonmark_open(
    struct dj_tests_commonmark_run* _run,
    const char*                     _text,
    size_t                          _size,
    bool                            _sink
)
{
    memset(_run,
           0,
           sizeof(*_run));
    d_source_init(&_run->source,
                  _text,
                  _size,
                  "t.md");

    // the sink, its facts' text beside it
    if (_sink)
    {
        d_parse_diag_sink_init(&_run->sink,
                               _run->items,
                               D_TESTS_COMMONMARK_DIAGS,
                               _run->text,
                               (uint32_t)sizeof(_run->text));
        d_parse_diag_sink_facts(&_run->sink,
                                _run->facts,
                                (uint32_t)sizeof(_run->facts));
    }

    d_parse_commonmark_reader_init(&_run->reader,
                                   &_run->source,
                                   _sink ? &_run->sink : NULL,
                                   0u);

    return;
}

/*
d_tests_commonmark_read
  A text's every event, with a sink for its diagnostics.
*/
bool
d_tests_commonmark_read(
    struct dj_tests_commonmark_run* _run,
    const char*                     _text,
    size_t                          _size
)
{
    d_tests_commonmark_open(_run,
                            _text,
                            _size,
                            true);
    d_tests_commonmark_storage(&_run->reader,
                               0u);

    // each event kept, to the end or an error
    for (;;)
    {
        // filled before it is read
        struct dj_parse_commonmark_event event = {0};

        _run->last = d_parse_commonmark_next(&_run->reader,
                                             &event);

        // the end, or an error
        if ( (_run->last == (int)D_PARSE_COMMONMARK_EVENT_END) ||
             (_run->last == (int)D_PARSE_COMMONMARK_EVENT_ERROR) )
        {
            break;
        }

        // more events than the run holds
        if (_run->count >= D_TESTS_COMMONMARK_EVENTS)
        {
            return false;
        }

        _run->events[_run->count++] = event;
    }

    return (_run->last == (int)D_PARSE_COMMONMARK_EVENT_END);
}

/*
d_tests_commonmark_close
  The run's reader released.
*/
void
d_tests_commonmark_close(
    struct dj_tests_commonmark_run* _run
)
{
    d_parse_commonmark_reader_release(&_run->reader);

    return;
}

/*
d_tests_commonmark_event_is
  An event's kind, node and span.
*/
bool
d_tests_commonmark_event_is(
    const struct dj_tests_commonmark_run* _run,
    size_t                                _at,
    int                                   _kind,
    int                                   _node,
    uint32_t                              _line,
    uint32_t                              _column,
    uint32_t                              _length
)
{
    // no such event
    if (_at >= _run->count)
    {
        return false;
    }

    const struct dj_parse_commonmark_event* e = &_run->events[_at];

    return ( (e->kind == (uint8_t)_kind)  &&
             (e->node == (uint8_t)_node)  &&
             (e->span.line == _line)      &&
             (e->span.column == _column)  &&
             (e->span.length == _length) );
}

/*
d_tests_commonmark_find
  The first event that enters or stands for a node.
*/
const struct dj_parse_commonmark_event*
d_tests_commonmark_find(
    const struct dj_tests_commonmark_run* _run,
    int                                   _node
)
{
    // each event
    for (size_t i = 0u; i < _run->count; ++i)
    {
        // the node, entered or whole
        if ( (_run->events[i].node == (uint8_t)_node) &&
             (_run->events[i].kind != (uint8_t)D_PARSE_COMMONMARK_EVENT_EXIT) )
        {
            return &_run->events[i];
        }
    }

    return NULL;
}

/**
 * @brief Copies one line of an example, its U+2192s as tabs, its CR before
 *        its LF dropped, and its LF.
 *
 * @param[out]    _out       the copy's place.
 * @param[in,out] _size      the bytes copied so far.
 * @param[in]     _line      the line.
 * @param[in]     _length    its bytes, its LF not among them.
 * @return false where the line does not fit.
 */
static
bool
d_internal_example_line(
    char*       _out,
    size_t*     _size,
    const char* _line,
    size_t      _length
)
{
    // a CR a checkout added before the LF
    if ( (_length > 0u) &&
         (_line[_length - 1u] == '\r') )
    {
        --_length;
    }

    // each byte
    for (size_t i = 0u; i < _length; ++i)
    {
        // no room for it and its LF
        if (*_size + 2u > D_TESTS_COMMONMARK_EXAMPLE)
        {
            return false;
        }

        // U+2192, the specification's tab
        if ( (i + 2u < _length) &&
             (memcmp(_line + i,
                     "\xE2\x86\x92",
                     3u) == 0) )
        {
            _out[(*_size)++] = '\t';
            i               += 2u;
        }
        else
        {
            _out[(*_size)++] = _line[i];
        }
    }

    _out[(*_size)++] = '\n';
    _out[*_size]     = '\0';

    return true;
}

/*
d_tests_commonmark_example_next
  Lines read to an opening fence, then to the ".", then to the closing
fence.
*/
bool
d_tests_commonmark_example_next(
    const char**                        _at,
    const char*                         _end,
    struct dj_tests_commonmark_example* _example
)
{
    // fence
    //   constant: the specification's fence, 32 backticks.
    static const char fence[] = "````````````````````````````````";
    const char*       line    = *_at;
    int               part    = 0;

    _example->text_size = 0u;
    _example->html_size = 0u;
    _example->text[0]   = '\0';
    _example->html[0]   = '\0';

    // each line of the specification
    while (line < _end)
    {
        const char* const lf     = (const char*)memchr(line,
                                                       '\n',
                                                       (size_t)(_end - line));
        const char* const eol    = (lf != NULL) ? lf : _end;
        const size_t      length = (size_t)(eol - line);
        const bool        fenced = ( (length >= 32u) &&
                                     (memcmp(line,
                                             fence,
                                             32u) == 0) );

        _example->lines += 1u;

        // the opening fence names an example; the closing one ends it
        if ( (part == 0)      &&
             (fenced)         &&
             (length >= 40u)  &&
             (memcmp(line + 32u,
                     " example",
                     8u) == 0) )
        {
            part              = 1;
            _example->number += 1u;
            _example->line    = _example->lines;
        }
        else if ( (part == 2) &&
                  (fenced) )
        {
            *_at = (eol < _end) ? (eol + 1) : _end;

            return true;
        }
        else if ( (part == 1)       &&
                  (line[0] == '.')  &&
                  ( (length == 1u) ||
                    ( (length == 2u) &&
                      (line[1] == '\r') ) ) )
        {
            part = 2;
        }
        else if ( (part != 0) &&
                  (!d_internal_example_line(
                       (part == 1) ? _example->text : _example->html,
                       (part == 1) ? &_example->text_size
                                   : &_example->html_size,
                       line,
                       length)) )
        {
            return false;
        }

        line = (eol < _end) ? (eol + 1) : _end;
    }

    *_at = _end;

    return false;
}


//==============================================================================
// 2.  OUTPUT
//==============================================================================

// dj_tests_commonmark_out
//   struct: text written into a caller's buffer, and whether it fit.
struct dj_tests_commonmark_out
{
    char*  data;
    size_t size;
    size_t capacity;
    bool   full;
};

/**
 * @brief Appends bytes to an output, NUL-terminated; marks it full where they
 *        do not fit.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _data  the bytes.
 * @param[in]     _size  their count.
 */
static
void
d_internal_put(
    struct dj_tests_commonmark_out* _out,
    const char*                     _data,
    size_t                          _size
)
{
    // no room for the bytes and the NUL
    if (_out->size + _size + 1u > _out->capacity)
    {
        _out->full = true;

        return;
    }

    memcpy(_out->data + _out->size,
           _data,
           _size);
    _out->size             += _size;
    _out->data[_out->size]  = '\0';

    return;
}

/**
 * @brief Appends a string to an output.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _text  the string.
 */
static
void
d_internal_puts(
    struct dj_tests_commonmark_out* _out,
    const char*                     _text
)
{
    d_internal_put(_out,
                   _text,
                   strlen(_text));

    return;
}

/**
 * @brief A line feed, unless the output is empty or already ends with one.
 *
 * @param[in,out] _out  the output.
 */
static
void
d_internal_cr(
    struct dj_tests_commonmark_out* _out
)
{
    // a line feed, unless one ends the output
    if ( (_out->size > 0u) &&
         (_out->data[_out->size - 1u] != '\n') )
    {
        d_internal_put(_out,
                       "\n",
                       1u);
    }

    return;
}

/**
 * @brief The entity HTML writes for a character it escapes.
 *
 * @param[in] _c  the character.
 * @return the entity for &, <, > and "; NULL for every other.
 */
static
const char*
d_internal_entity(
    char _c
)
{
    // the characters HTML escapes
    switch (_c)
    {
        case '&':
            return "&amp;";
        case '<':
            return "&lt;";
        case '>':
            return "&gt;";
        case '"':
            return "&quot;";
        default:
            return NULL;
    }
}

/**
 * @brief Appends text with &, <, > and " escaped for HTML.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _text  the text.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_escape(
    struct dj_tests_commonmark_out* _out,
    const char*                     _text,
    size_t                          _size
)
{
    // each byte
    for (size_t i = 0u; i < _size; ++i)
    {
        const char* const entity = d_internal_entity(_text[i]);

        // an entity for a character HTML escapes; any other as it is
        if (entity != NULL)
        {
            d_internal_puts(_out,
                            entity);
        }
        else
        {
            d_internal_put(_out,
                           _text + i,
                           1u);
        }
    }

    return;
}

/**
 * @brief Appends a destination as an href: the reference renderer's safe
 *        characters as they are, & and ' as entities, the rest %XX.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _text  the destination.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_href(
    struct dj_tests_commonmark_out* _out,
    const char*                     _text,
    size_t                          _size
)
{
    // hex
    //   constant: the digits of a %XX escape.
    static const char hex[] = "0123456789ABCDEF";

    // each byte
    for (size_t i = 0u; i < _size; ++i)
    {
        const unsigned char c = (unsigned char)_text[i];

        // the characters that stand as they are
        if ( ( (c >= 'a') &&
               (c <= 'z') )  ||
             ( (c >= 'A') &&
               (c <= 'Z') )  ||
             ( (c >= '0') &&
               (c <= '9') )  ||
             ( (c != 0u) &&
               (strchr("-_.+!*(),%#@?=;:/$~",
                       c) != NULL) ) )
        {
            d_internal_put(_out,
                           _text + i,
                           1u);
        }
        else if (c == '&')
        {
            d_internal_puts(_out,
                            "&amp;");
        }
        else if (c == '\'')
        {
            d_internal_puts(_out,
                            "&#x27;");
        }
        else
        {
            const char code[3] = { '%', hex[c >> 4], hex[c & 15u] };

            d_internal_put(_out,
                           code,
                           3u);
        }
    }

    return;
}

/*
d_tests_commonmark_trace
  Each event as "+node", "-node", or "node" and its text.
*/
bool
d_tests_commonmark_trace(
    const char* _text,
    char*       _out,
    size_t      _capacity
)
{
    static struct dj_tests_commonmark_run run;
    struct dj_tests_commonmark_out        out =
        { _out, 0u, _capacity, false };

    _out[0] = '\0';
    const bool ok = d_tests_commonmark_read(&run,
                                            _text,
                                            strlen(_text));

    // each event
    for (size_t i = 0u; i < run.count; ++i)
    {
        const struct dj_parse_commonmark_event* e = &run.events[i];

        // a space between events
        if (i > 0u)
        {
            d_internal_puts(&out,
                            " ");
        }

        // + entering, - leaving
        if (e->kind == (uint8_t)D_PARSE_COMMONMARK_EVENT_ENTER)
        {
            d_internal_puts(&out,
                            "+");
        }
        else if (e->kind == (uint8_t)D_PARSE_COMMONMARK_EVENT_EXIT)
        {
            d_internal_puts(&out,
                            "-");
        }

        d_internal_puts(&out,
                        d_parse_commonmark_node_name(e->node));

        // a leaf's text
        if ( (e->kind == (uint8_t)D_PARSE_COMMONMARK_EVENT_LEAF) &&
             (e->text != NULL) )
        {
            d_internal_puts(&out,
                            "'");
            d_internal_put(&out,
                           e->text,
                           e->size);
            d_internal_puts(&out,
                            "'");
        }
    }

    d_tests_commonmark_close(&run);

    return ( (ok) &&
             (!out.full) );
}

/**
 * @brief Renders one block's event as HTML.
 *
 * @param[in,out] _out    the output.
 * @param[in]     _e      the event.
 * @param[in]     _bare   whether a paragraph's tags are left out, as a tight
 *                        item's are.
 */
static
void
d_internal_html_block(
    struct dj_tests_commonmark_out*         _out,
    const struct dj_parse_commonmark_event* _e,
    bool                                    _bare
)
{
    const bool enter = (_e->kind == (uint8_t)D_PARSE_COMMONMARK_EVENT_ENTER);
    // filled before it is read
    char tag[32] = {0};

    // each block's tags
    switch (_e->node)
    {
        case D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE:
            d_internal_cr(_out);
            d_internal_puts(_out,
                            enter ? "<blockquote>\n"
                                  : "</blockquote>\n");
            break;
        case D_PARSE_COMMONMARK_NODE_LIST:
            // leaving: the list's closing tag
            if (!enter)
            {
                d_internal_puts(
                    _out,
                    ((_e->flags & D_PARSE_COMMONMARK_FLAG_ORDERED) != 0u)
                    ? "</ol>\n" : "</ul>\n");
                break;
            }

            d_internal_cr(_out);

            // a bullet list, an ordered one not from 1, or one from 1
            if ((_e->flags & D_PARSE_COMMONMARK_FLAG_ORDERED) == 0u)
            {
                d_internal_puts(_out,
                                "<ul>\n");
            }
            else if (_e->start != 1u)
            {
                (void)snprintf(tag,
                               sizeof(tag),
                               "<ol start=\"%u\">\n",
                               (unsigned)_e->start);
                d_internal_puts(_out,
                                tag);
            }
            else
            {
                d_internal_puts(_out,
                                "<ol>\n");
            }

            break;
        case D_PARSE_COMMONMARK_NODE_ITEM:
            // a line feed before the item
            if (enter)
            {
                d_internal_cr(_out);
            }

            d_internal_puts(_out,
                            enter ? "<li>" : "</li>\n");
            break;
        case D_PARSE_COMMONMARK_NODE_HEADING:
            // a line feed before the heading
            if (enter)
            {
                d_internal_cr(_out);
            }

            (void)snprintf(tag,
                           sizeof(tag),
                           enter ? "<h%u>" : "</h%u>\n",
                           (unsigned)_e->level);
            d_internal_puts(_out,
                            tag);
            break;
        case D_PARSE_COMMONMARK_NODE_CODE_BLOCK:
            d_internal_cr(_out);
            d_internal_puts(_out,
                            "<pre><code");

            // the info string's first word names the language
            if (_e->info_size > 0u)
            {
                size_t n = 0u;

                // the info string's first word
                while ( (n < _e->info_size)   &&
                        (_e->info[n] != ' ')  &&
                        (_e->info[n] != '\t') )
                {
                    n += 1u;
                }

                d_internal_puts(_out,
                                " class=\"language-");
                d_internal_escape(_out,
                                  _e->info,
                                  n);
                d_internal_puts(_out,
                                "\"");
            }

            d_internal_puts(_out,
                            ">");
            d_internal_escape(_out,
                              _e->text,
                              _e->size);
            d_internal_puts(_out,
                            "</code></pre>\n");
            break;
        case D_PARSE_COMMONMARK_NODE_HTML_BLOCK:
            d_internal_cr(_out);
            d_internal_put(_out,
                           _e->text,
                           _e->size);
            d_internal_cr(_out);
            break;
        case D_PARSE_COMMONMARK_NODE_THEMATIC_BREAK:
            d_internal_cr(_out);
            d_internal_puts(_out,
                            "<hr />\n");
            break;
        case D_PARSE_COMMONMARK_NODE_PARAGRAPH:
            // a tight item's paragraph has no tags
            if (_bare)
            {
                break;
            }

            // a line feed before the paragraph
            if (enter)
            {
                d_internal_cr(_out);
            }

            d_internal_puts(_out,
                            enter ? "<p>" : "</p>\n");
            break;
        default:
            break;
    }

    return;
}

/**
 * @brief Renders one inline's event as HTML; inside an image, as its alt
 *        text: only text, its breaks as spaces.
 *
 * @param[in,out] _out    the output.
 * @param[in]     _e      the event.
 * @param[in,out] _plain  how many images are open around it.
 */
static
void
d_internal_html_inline(
    struct dj_tests_commonmark_out*         _out,
    const struct dj_parse_commonmark_event* _e,
    uint32_t*                               _plain
)
{
    const bool enter = (_e->kind == (uint8_t)D_PARSE_COMMONMARK_EVENT_ENTER);
    const bool exit  = (_e->kind == (uint8_t)D_PARSE_COMMONMARK_EVENT_EXIT);

    // an image's alt: its children's text, closed with its title
    if (_e->node == (uint8_t)D_PARSE_COMMONMARK_NODE_IMAGE)
    {
        // the image's tag opens at its outermost
        if ( (enter) &&
             ((*_plain)++ == 0u) )
        {
            d_internal_puts(_out,
                            "<img src=\"");
            d_internal_href(_out,
                            _e->text,
                            _e->size);
            d_internal_puts(_out,
                            "\" alt=\"");
        }
        else if ( (exit) &&
                  (--(*_plain) == 0u) )
        {
            d_internal_puts(_out,
                            "\"");

            // its title
            if (_e->info_size > 0u)
            {
                d_internal_puts(_out,
                                " title=\"");
                d_internal_escape(_out,
                                  _e->info,
                                  _e->info_size);
                d_internal_puts(_out,
                                "\"");
            }

            d_internal_puts(_out,
                            " />");
        }

        return;
    }

    // inside an image: text alone, as its alt
    if (*_plain > 0u)
    {
        // text, code and raw HTML as text
        if ( (_e->node == (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT)  ||
             (_e->node == (uint8_t)D_PARSE_COMMONMARK_NODE_CODE)  ||
             (_e->node == (uint8_t)D_PARSE_COMMONMARK_NODE_HTML_INLINE) )
        {
            d_internal_escape(_out,
                              _e->text,
                              _e->size);
        }
        else if ( (_e->node == (uint8_t)D_PARSE_COMMONMARK_NODE_SOFTBREAK) ||
                  (_e->node == (uint8_t)D_PARSE_COMMONMARK_NODE_LINEBREAK) )
        {
            d_internal_puts(_out,
                            " ");
        }

        return;
    }

    // each inline's tags
    switch (_e->node)
    {
        case D_PARSE_COMMONMARK_NODE_TEXT:
            d_internal_escape(_out,
                              _e->text,
                              _e->size);
            break;
        case D_PARSE_COMMONMARK_NODE_SOFTBREAK:
            d_internal_puts(_out,
                            "\n");
            break;
        case D_PARSE_COMMONMARK_NODE_LINEBREAK:
            d_internal_puts(_out,
                            "<br />\n");
            break;
        case D_PARSE_COMMONMARK_NODE_CODE:
            d_internal_puts(_out,
                            "<code>");
            d_internal_escape(_out,
                              _e->text,
                              _e->size);
            d_internal_puts(_out,
                            "</code>");
            break;
        case D_PARSE_COMMONMARK_NODE_HTML_INLINE:
            d_internal_put(_out,
                           _e->text,
                           _e->size);
            break;
        case D_PARSE_COMMONMARK_NODE_EMPH:
            d_internal_puts(_out,
                            enter ? "<em>" : "</em>");
            break;
        case D_PARSE_COMMONMARK_NODE_STRONG:
            d_internal_puts(_out,
                            enter ? "<strong>" : "</strong>");
            break;
        case D_PARSE_COMMONMARK_NODE_LINK:
            // leaving: the link's closing tag
            if (exit)
            {
                d_internal_puts(_out,
                                "</a>");
                break;
            }

            d_internal_puts(_out,
                            "<a href=\"");
            d_internal_href(_out,
                            _e->text,
                            _e->size);
            d_internal_puts(_out,
                            "\"");

            // its title
            if (_e->info_size > 0u)
            {
                d_internal_puts(_out,
                                " title=\"");
                d_internal_escape(_out,
                                  _e->info,
                                  _e->info_size);
                d_internal_puts(_out,
                                "\"");
            }

            d_internal_puts(_out,
                            ">");
            break;
        default:
            break;
    }

    return;
}

/*
d_tests_commonmark_html
  The events as HTML; a paragraph in a tight list's item bare.
*/
bool
d_tests_commonmark_html(
    const char* _text,
    size_t      _size,
    char*       _out,
    size_t      _capacity
)
{
    struct dj_tests_commonmark_out    out       =
        { _out, 0u, _capacity, false };
    struct dj_source                  source    = {0};
    struct dj_parse_commonmark_reader reader    = {0};
    struct dj_parse_commonmark_event  e         = {0};
    uint16_t                          open[256] = {0};
    uint32_t                          depth     = 0u;
    uint32_t                          plain     = 0u;

    _out[0] = '\0';
    d_source_init(&source,
                  _text,
                  _size,
                  "t.md");
    d_parse_commonmark_reader_init(&reader,
                                   &source,
                                   NULL,
                                   0u);
    d_tests_commonmark_storage(&reader,
                               1u);

    int kind = d_parse_commonmark_next(&reader,
                                       &e);

    // each event, to the end or an error
    while ( (kind != (int)D_PARSE_COMMONMARK_EVENT_END) &&
            (kind != (int)D_PARSE_COMMONMARK_EVENT_ERROR) )
    {
        // a block left: the one around it is the innermost open
        if (kind == (int)D_PARSE_COMMONMARK_EVENT_EXIT)
        {
            depth -= (depth > 0u) ? 1u : 0u;
        }

        // a paragraph whose parent is a tight item stands bare
        const uint16_t parent = (depth > 0u) ? open[depth - 1u] : 0u;
        const bool     bare   =
            ( ((parent >> 8) == (uint16_t)D_PARSE_COMMONMARK_NODE_ITEM) &&
              ((parent & D_PARSE_COMMONMARK_FLAG_TIGHT) != 0u) );

        // each block entered, and whether it is tight
        if ( (kind == (int)D_PARSE_COMMONMARK_EVENT_ENTER) &&
             (depth < 256u) )
        {
            open[depth++] =
                (uint16_t)((e.node << 8) |
                           (e.flags & D_PARSE_COMMONMARK_FLAG_TIGHT));
        }

        // a block outside an image; an inline, or anything inside one
        if ( (e.node < (uint8_t)D_PARSE_COMMONMARK_NODE_INLINE) &&
             (plain == 0u) )
        {
            d_internal_html_block(&out,
                                  &e,
                                  bare);
        }
        else
        {
            d_internal_html_inline(&out,
                                   &e,
                                   &plain);
        }

        kind = d_parse_commonmark_next(&reader,
                                       &e);
    }

    d_parse_commonmark_reader_release(&reader);

    return ( (kind == (int)D_PARSE_COMMONMARK_EVENT_END) &&
             (!out.full) );
}


//==============================================================================
// 3.  THE TREE
//==============================================================================

/**
 * @brief Whether an event is what a tree's node holds, as the event it was
 *        built from.
 *
 * @param[in] _e      the event.
 * @param[in] _tree   the tree.
 * @param[in] _index  the node.
 * @param[in] _kind   the event kind the walk expects.
 * @param[in] _depth  the depth the walk is at.
 * @return true where every field agrees.
 */
static
bool
d_internal_node_is(
    const struct dj_parse_commonmark_event* _e,
    const struct dj_parse_commonmark_tree*  _tree,
    uint32_t                                _index,
    int                                     _kind,
    uint32_t                                _depth
)
{
    const struct dj_parse_commonmark_tree_node* n =
        d_parse_commonmark_tree_node(_tree,
                                     _index);

    // filled by the calls below
    uint32_t          size      = 0u;
    uint32_t          info_size = 0u;
    const char* const text      = d_parse_commonmark_tree_text(_tree,
                                                               _index,
                                                               &size);
    const char* const info      = d_parse_commonmark_tree_info(_tree,
                                                               _index,
                                                               &info_size);

    return ( (_e->kind == (uint8_t)_kind)     &&
             (_e->node == n->type)            &&
             (_e->flags == n->flags)          &&
             (_e->level == n->level)          &&
             (_e->marker == n->marker)        &&
             (_e->start == n->start)          &&
             (_e->depth == _depth)            &&
             (memcmp(&_e->span,
                     &n->span,
                     sizeof(_e->span)) == 0)  &&
             (_e->size == size)               &&
             ( (size == 0u) ||
               (memcmp(_e->text,
                       text,
                       size) == 0) )          &&
             (_e->info_size == info_size)     &&
             ( (info_size == 0u) ||
               (memcmp(_e->info,
                       info,
                       info_size) == 0) ) );
}

/**
 * @brief Whether a node is one whose events enter and leave it.
 *
 * @param[in] _node  the node.
 * @return true for the document, a quote, a list, an item, a paragraph, a
 *         heading, emphasis, strong emphasis, a link, an image.
 */
static
bool
d_internal_has_children(
    const struct dj_parse_commonmark_tree_node* _node
)
{
    // the nodes that hold others
    switch (_node->type)
    {
        case D_PARSE_COMMONMARK_NODE_DOCUMENT:
        case D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE:
        case D_PARSE_COMMONMARK_NODE_LIST:
        case D_PARSE_COMMONMARK_NODE_ITEM:
        case D_PARSE_COMMONMARK_NODE_PARAGRAPH:
        case D_PARSE_COMMONMARK_NODE_HEADING:
        case D_PARSE_COMMONMARK_NODE_EMPH:
        case D_PARSE_COMMONMARK_NODE_STRONG:
        case D_PARSE_COMMONMARK_NODE_LINK:
        case D_PARSE_COMMONMARK_NODE_IMAGE:
            return true;
        default:
            return false;
    }
}

/*
d_tests_commonmark_tree_matches
  A tree walked depth first, beside a second reader's events.
*/
bool
d_tests_commonmark_tree_matches(
    const char* _text,
    size_t      _size
)
{
    // nodes, bytes
    //   variable: the tree's storage, the caller's, so that every build
    // holds a tree.
    static struct dj_parse_commonmark_tree_node nodes[8192];
    static char                                 bytes[1u << 17];
    struct dj_source                            source = {0};
    struct dj_parse_commonmark_reader           events = {0};
    struct dj_parse_commonmark_reader           built  = {0};
    struct dj_parse_commonmark_tree             tree   = {0};

    d_source_init(&source,
                  _text,
                  _size,
                  "t.md");
    d_parse_commonmark_reader_init(&events,
                                   &source,
                                   NULL,
                                   0u);
    d_parse_commonmark_reader_init(&built,
                                   &source,
                                   NULL,
                                   0u);
    d_tests_commonmark_storage(&events,
                               1u);
    d_tests_commonmark_storage(&built,
                               2u);
    d_parse_commonmark_tree_init(&tree,
                                 nodes,
                                 8192u,
                                 bytes,
                                 (uint32_t)sizeof(bytes));

    bool                             ok      =
        d_parse_commonmark_tree_read(&tree,
                                     &built);
    uint32_t                         at      =
        d_parse_commonmark_tree_root(&tree);
    uint32_t                         depth   = 0u;
    bool                             leaving = false;
    struct dj_parse_commonmark_event e       = {0};

    // each event, beside the node the walk stands at
    while ( (ok) &&
            (d_parse_commonmark_next(&events,
                                     &e) !=
             (int)D_PARSE_COMMONMARK_EVENT_END) )
    {
        const struct dj_parse_commonmark_tree_node* n =
            d_parse_commonmark_tree_node(&tree,
                                         at);

        // a walk past the tree's nodes
        if (n == NULL)
        {
            ok = false;

            break;
        }

        const int want = leaving
                         ? (int)D_PARSE_COMMONMARK_EVENT_EXIT
                         : ( d_internal_has_children(n)
                             ? (int)D_PARSE_COMMONMARK_EVENT_ENTER
                             : (int)D_PARSE_COMMONMARK_EVENT_LEAF );

        ok = d_internal_node_is(&e,
                                &tree,
                                at,
                                want,
                                depth);

        // on: into the children, or past the node to its next or its parent
        if ( (want == (int)D_PARSE_COMMONMARK_EVENT_ENTER) &&
             (n->first != D_PARSE_COMMONMARK_NO_NODE) )
        {
            at     = n->first;
            depth += 1u;
        }
        else if (want == (int)D_PARSE_COMMONMARK_EVENT_ENTER)
        {
            leaving = true;
        }
        else if (n->next != D_PARSE_COMMONMARK_NO_NODE)
        {
            at      = n->next;
            leaving = false;
        }
        else
        {
            at      = n->parent;
            leaving = true;
            depth  -= (depth > 0u) ? 1u : 0u;
        }
    }

    ok = ( (ok) &&
           (at == D_PARSE_COMMONMARK_NO_NODE) );
    d_parse_commonmark_reader_release(&events);
    d_parse_commonmark_reader_release(&built);
    d_parse_commonmark_tree_release(&tree);

    return ok;
}
