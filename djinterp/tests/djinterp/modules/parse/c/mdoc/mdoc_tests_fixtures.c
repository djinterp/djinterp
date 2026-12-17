/*******************************************************************************
* djinterp [parse.mdoc]                                    mdoc_tests_fixtures.c
*
* The mdoc suite's fixtures: a run that reads a page's events, a trace of
* them and of the diagnostics they come with, the checks that every page's
* events keep the reader's promises, and the walk that holds a tree to its
* events.
*
*
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_fixtures.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.15
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header
// std
#include <stdio.h>  // snprintf


//==============================================================================
// 1.  RUNS
//==============================================================================

/*
d_tests_mdoc_storage
  A slot's static buffer, given to a reader where the build lets it take
nothing from the heap.
*/
void
d_tests_mdoc_storage(
    struct dj_parse_mdoc_reader* _reader,
    unsigned                     _slot
)
{
#if (D_INTERNAL_PARSE_MDOC_HEAP == 0)
    // dj_tests_mdoc_buffers
    //   variable: three readers' storage, a slot each.
    static uint64_t dj_tests_mdoc_buffers[3][D_TESTS_MDOC_STORAGE / 8u];

    d_parse_mdoc_reader_storage(_reader,
                                dj_tests_mdoc_buffers[_slot % 3u],
                                (uint32_t)D_TESTS_MDOC_STORAGE);
#else
    // the heap serves
    (void)_reader;
    (void)_slot;
#endif

    return;
}

/*
d_tests_mdoc_datum
  A file of the data, by name.
*/
const struct dj_tests_mdoc_datum*
d_tests_mdoc_datum(
    const char* _name
)
{
    // each file of the data
    for (size_t i = 0u; i < d_tests_mdoc_data_count; ++i)
    {
        // this one
        if (strcmp(d_tests_mdoc_data[i].name,
                   _name) == 0)
        {
            return &d_tests_mdoc_data[i];
        }
    }

    return NULL;
}

/*
d_tests_mdoc_open
  The run zeroed, its source, its sink where asked for, and its reader.
*/
void
d_tests_mdoc_open(
    struct dj_tests_mdoc_run* _run,
    const char*               _text,
    size_t                    _size,
    bool                      _sink,
    unsigned                  _options
)
{
    memset(_run,
           0,
           sizeof(*_run));
    d_source_init(&_run->source,
                  _text,
                  _size,
                  "t.1");

    // the sink, its facts' text beside it
    if (_sink)
    {
        d_parse_diag_sink_init(&_run->sink,
                               _run->items,
                               D_TESTS_MDOC_DIAGS,
                               _run->text,
                               (uint32_t)sizeof(_run->text));
        d_parse_diag_sink_facts(&_run->sink,
                                _run->facts,
                                (uint32_t)sizeof(_run->facts));
    }

    d_parse_mdoc_reader_init(&_run->reader,
                             &_run->source,
                             _sink ? &_run->sink : NULL,
                             _options);

    return;
}

/*
d_tests_mdoc_read
  A text's every event, with a sink for its diagnostics.
*/
bool
d_tests_mdoc_read(
    struct dj_tests_mdoc_run* _run,
    const char*               _text,
    size_t                    _size,
    unsigned                  _options
)
{
    d_tests_mdoc_open(_run,
                      _text,
                      _size,
                      true,
                      _options);
    d_tests_mdoc_storage(&_run->reader,
                         0u);

    // each event kept, to the end or an error
    for (;;)
    {
        // filled before it is read
        struct dj_parse_mdoc_event event = {0};

        _run->last = d_parse_mdoc_next(&_run->reader,
                                       &event);

        // the end, or an error
        if ( (_run->last == (int)D_PARSE_MDOC_EVENT_END) ||
             (_run->last == (int)D_PARSE_MDOC_EVENT_ERROR) )
        {
            break;
        }

        // more events than the run holds
        if (_run->count >= D_TESTS_MDOC_EVENTS)
        {
            return false;
        }

        _run->events[_run->count++] = event;
    }

    return (_run->last == (int)D_PARSE_MDOC_EVENT_END);
}

/*
d_tests_mdoc_close
  The run's reader released.
*/
void
d_tests_mdoc_close(
    struct dj_tests_mdoc_run* _run
)
{
    d_parse_mdoc_reader_release(&_run->reader);

    return;
}

/*
d_tests_mdoc_find
  The first event from a place on that enters or stands for a node of a type
and a macro.
*/
size_t
d_tests_mdoc_find(
    const struct dj_tests_mdoc_run* _run,
    size_t                          _from,
    int                             _node,
    int                             _macro
)
{
    // each event from the place on
    for (size_t i = _from; i < _run->count; ++i)
    {
        const struct dj_parse_mdoc_event* e = &_run->events[i];

        // the node, entered or whole
        if ( (e->node == (uint8_t)_node)                          &&
             (e->macro == (uint16_t)_macro)                       &&
             (e->kind != (uint8_t)D_PARSE_MDOC_EVENT_EXIT) )
        {
            return i;
        }
    }

    return _run->count;
}

/*
d_tests_mdoc_word
  The first text event whose text is the one given.
*/
const struct dj_parse_mdoc_event*
d_tests_mdoc_word(
    const struct dj_tests_mdoc_run* _run,
    const char*                     _text
)
{
    const size_t size = strlen(_text);

    // each event
    for (size_t i = 0u; i < _run->count; ++i)
    {
        const struct dj_parse_mdoc_event* e = &_run->events[i];

        // a text of these bytes
        if ( (e->node == (uint8_t)D_PARSE_MDOC_NODE_TEXT) &&
             (e->size == size)                            &&
             (memcmp(e->text,
                     _text,
                     size) == 0) )
        {
            return e;
        }
    }

    return NULL;
}


//==============================================================================
// 2.  TRACES
//==============================================================================

// dj_tests_mdoc_out
//   struct: text written into a caller's buffer, and whether it fit.
struct dj_tests_mdoc_out
{
    char*  data;
    size_t size;
    size_t capacity;
    bool   full;
};

// dj_internal_flag_letters
//   constant: each flag's letter in a trace, the flags' order.
static const char dj_internal_flag_letters[] = "LN()|EQDFRIUBXT";

/**
 * @brief Appends bytes and a NUL, or marks the output full.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _data  the bytes.
 * @param[in]     _size  their count.
 */
static
void
d_internal_put(
    struct dj_tests_mdoc_out* _out,
    const char*               _data,
    size_t                    _size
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
 * @brief Appends a NUL-terminated text.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _text  the text.
 */
static
void
d_internal_puts(
    struct dj_tests_mdoc_out* _out,
    const char*               _text
)
{
    d_internal_put(_out,
                   _text,
                   strlen(_text));

    return;
}

/**
 * @brief Appends an event's macro, as ":Name", where it has one: a request's
 *        and an unknown macro's as the event's text, an argument's with its
 *        flag after a hyphen.
 *
 * @param[in,out] _out  the output.
 * @param[in]     _e    the event.
 */
static
void
d_internal_put_macro(
    struct dj_tests_mdoc_out*         _out,
    const struct dj_parse_mdoc_event* _e
)
{
    // a node with no macro
    if (_e->macro == (uint16_t)D_PARSE_MDOC_MACRO_NONE)
    {
        return;
    }

    d_internal_puts(_out,
                    ":");

    // a request and an unknown macro are named by their text
    if ( ( (_e->macro == (uint16_t)D_PARSE_MDOC_MACRO_ROFF) ||
           (_e->macro == (uint16_t)D_PARSE_MDOC_MACRO_UNKNOWN) ) &&
         (_e->node != (uint8_t)D_PARSE_MDOC_NODE_ARGUMENT) )
    {
        d_internal_put(_out,
                       _e->text,
                       _e->size);
    }
    else
    {
        d_internal_puts(_out,
                        d_parse_mdoc_macro_name(_e->macro));
    }

    // an argument's flag
    if (_e->node == (uint8_t)D_PARSE_MDOC_NODE_ARGUMENT)
    {
        d_internal_puts(_out,
                        "-");
        d_internal_puts(_out,
                        d_parse_mdoc_argument_name(_e->argument));
    }

    return;
}

/**
 * @brief Appends an event's flags that a mask selects, as letters in braces;
 *        nothing where it has none of them.
 *
 * @param[in,out] _out    the output.
 * @param[in]     _flags  the event's flags.
 * @param[in]     _mask   the flags written.
 */
static
void
d_internal_put_flags(
    struct dj_tests_mdoc_out* _out,
    uint32_t                  _flags,
    uint32_t                  _mask
)
{
    const uint32_t flags = _flags & _mask;

    // none of the flags asked for
    if (flags == 0u)
    {
        return;
    }

    d_internal_puts(_out,
                    "{");

    // each flag in its order
    for (uint32_t i = 0u;
         i < (uint32_t)(sizeof(dj_internal_flag_letters) - 1u);
         ++i)
    {
        // this one is set
        if ((flags & (1u << i)) != 0u)
        {
            d_internal_put(_out,
                           &dj_internal_flag_letters[i],
                           1u);
        }
    }

    d_internal_puts(_out,
                    "}");

    return;
}

/*
d_tests_mdoc_trace
  Each event as "+node:Macro", "-node", or "node'text'", with the flags
asked for.
*/
bool
d_tests_mdoc_trace(
    const char* _text,
    unsigned    _options,
    uint32_t    _flags,
    char*       _out,
    size_t      _capacity
)
{
    static struct dj_tests_mdoc_run run;
    struct dj_tests_mdoc_out        out = { _out, 0u, _capacity, false };

    _out[0] = '\0';
    const bool ok = d_tests_mdoc_read(&run,
                                      _text,
                                      strlen(_text),
                                      _options);

    // each event
    for (size_t i = 0u; i < run.count; ++i)
    {
        const struct dj_parse_mdoc_event* e = &run.events[i];

        // a space between events
        if (i > 0u)
        {
            d_internal_puts(&out,
                            " ");
        }

        // + entering, - leaving; a leaf with its text
        if (e->kind == (uint8_t)D_PARSE_MDOC_EVENT_ENTER)
        {
            d_internal_puts(&out,
                            "+");
            d_internal_puts(&out,
                            d_parse_mdoc_node_name(e->node));
            d_internal_put_macro(&out,
                                 e);
        }
        else if (e->kind == (uint8_t)D_PARSE_MDOC_EVENT_EXIT)
        {
            d_internal_puts(&out,
                            "-");
            d_internal_puts(&out,
                            d_parse_mdoc_node_name(e->node));
        }
        else
        {
            d_internal_puts(&out,
                            d_parse_mdoc_node_name(e->node));
            d_internal_puts(&out,
                            "'");
            d_internal_put(&out,
                           e->text,
                           e->size);
            d_internal_puts(&out,
                            "'");
        }

        // the flags asked for, an exit's never
        if (e->kind != (uint8_t)D_PARSE_MDOC_EVENT_EXIT)
        {
            d_internal_put_flags(&out,
                                 e->flags,
                                 _flags);
        }
    }

    d_tests_mdoc_close(&run);

    return ( (ok) &&
             (!out.full) );
}

// D_INTERNAL_MD_CODE_NAME
//   macro: one code's case, its name as the code table writes it.
#define D_INTERNAL_MD_CODE_NAME(_m, _number, _name, _category, _grade,         \
                                _template, _facts)                            \
    case _number:                                                             \
        return #_name;

/**
 * @brief A diagnostic code's name, as D_PARSE_MDOC_CODES writes it.
 *
 * @param[in] _code  the code.
 * @return its name; "?" for a code the table does not hold.
 */
static
const char*
d_internal_code_name(
    uint16_t _code
)
{
    // the table's codes
    switch (_code)
    {
        D_PARSE_MDOC_CODES(D_INTERNAL_MD_CODE_NAME,
                           0)
        default:
            break;
    }

    return "?";
}

/*
d_tests_mdoc_diags
  Each diagnostic stored, notes among them, as "line:column:code".
*/
bool
d_tests_mdoc_diags(
    const char* _text,
    char*       _out,
    size_t      _capacity
)
{
    static struct dj_tests_mdoc_run run;
    struct dj_tests_mdoc_out        out     = { _out, 0u, _capacity, false };
    char                            one[64] = {0};

    _out[0] = '\0';
    (void)d_tests_mdoc_read(&run,
                            _text,
                            strlen(_text),
                            D_PARSE_MDOC_OPT_NONE);

    // each diagnostic stored
    for (uint32_t i = 0u; i < run.sink.count; ++i)
    {
        const struct dj_parse_diagnostic* d = &run.items[i];

        (void)snprintf(one,
                       sizeof(one),
                       "%s%u:%u:%s",
                       (i > 0u) ? " " : "",
                       (unsigned)d->span.line,
                       (unsigned)d->span.column,
                       d_internal_code_name(d->code));
        d_internal_puts(&out,
                        one);
    }

    const bool kept = (run.sink.dropped == 0u);

    d_tests_mdoc_close(&run);

    return ( (kept) &&
             (!out.full) );
}

/*
d_tests_mdoc_reads_as
  The trace and the diagnostics, each against what is wanted; each that
differs noted.
*/
bool
d_tests_mdoc_reads_as(
    const char* _text,
    uint32_t    _flags,
    const char* _trace,
    const char* _diags
)
{
    static char trace[D_TESTS_MDOC_TRACE];
    static char diags[1024];
    const bool  traced = ( (d_tests_mdoc_trace(_text,
                                               D_PARSE_MDOC_OPT_NONE,
                                               _flags,
                                               trace,
                                               sizeof(trace))) &&
                           (strcmp(trace,
                                   _trace) == 0) );
    const bool  said   = ( (d_tests_mdoc_diags(_text,
                                               diags,
                                               sizeof(diags))) &&
                           (strcmp(diags,
                                   _diags) == 0) );

    // a trace that differs, noted
    if (!traced)
    {
        D_TEST_NOTE("traced as: %s",
                    trace);
    }

    // diagnostics that differ, noted
    if (!said)
    {
        D_TEST_NOTE("said: %s",
                    diags);
    }

    return ( (traced) &&
             (said) );
}


//==============================================================================
// 3.  PROMISES
//==============================================================================

// D_INTERNAL_OPEN_MAX
//   constant: the most nodes the promises' check holds open.
#define D_INTERNAL_OPEN_MAX  1024u

/**
 * @brief Whether a span lies in a text of a size, its line and column from 1.
 *
 * @param[in] _span  the span.
 * @param[in] _size  the text's bytes.
 * @return true where it does.
 */
static
bool
d_internal_span_in(
    const struct dj_parse_span* _span,
    size_t                      _size
)
{
    return ( (_span->offset <= _size)                         &&
             (_span->length <= _size - _span->offset)         &&
             (_span->line >= 1u)                              &&
             (_span->column >= 1u) );
}

/**
 * @brief Whether one event keeps the promises against the nodes open before
 *        it, which it then opens or closes.
 *
 * @param[in]     _e      the event.
 * @param[in,out] _open   the open nodes' types, outermost first.
 * @param[in,out] _count  how many are open.
 * @param[in]     _size   the text's bytes.
 * @return true where it does.
 */
static
bool
d_internal_event_keeps(
    const struct dj_parse_mdoc_event* _e,
    uint8_t*                          _open,
    uint32_t*                         _count,
    size_t                            _size
)
{
    // a span outside the text
    if (!d_internal_span_in(&_e->span,
                            _size))
    {
        return false;
    }

    // entering: at the depth of the nodes open, and one more open
    if (_e->kind == (uint8_t)D_PARSE_MDOC_EVENT_ENTER)
    {
        // a depth not the open nodes', or too many open to hold
        if ( (_e->depth != *_count) ||
             (*_count >= D_INTERNAL_OPEN_MAX) )
        {
            return false;
        }

        _open[(*_count)++] = _e->node;

        return true;
    }

    // leaving: the innermost open node, at its depth
    if (_e->kind == (uint8_t)D_PARSE_MDOC_EVENT_EXIT)
    {
        // nothing open, or another node
        if ( (*_count == 0u) ||
             (_open[*_count - 1u] != _e->node) )
        {
            return false;
        }

        *_count -= 1u;

        return (_e->depth == *_count);
    }

    // a leaf: text or a comment, inside the document
    return ( (_e->kind == (uint8_t)D_PARSE_MDOC_EVENT_LEAF)        &&
             ( (_e->node == (uint8_t)D_PARSE_MDOC_NODE_TEXT) ||
               (_e->node == (uint8_t)D_PARSE_MDOC_NODE_COMMENT) )  &&
             (*_count > 0u)                                        &&
             (_e->depth == *_count) );
}

/*
d_tests_mdoc_well_formed
  The events read one by one, each held to the promises; END after the
document's EXIT, and at the calls after.
*/
bool
d_tests_mdoc_well_formed(
    const char* _text,
    size_t      _size,
    uint32_t*   _errors,
    uint32_t*   _warnings
)
{
    // types
    //   variable: the open nodes' types.
    static uint8_t              types[D_INTERNAL_OPEN_MAX];
    struct dj_source            source = {0};
    struct dj_parse_mdoc_reader reader = {0};
    struct dj_parse_mdoc_event  e      = {0};
    uint32_t                    count  = 0u;
    bool                        ok     = true;
    bool                        first  = true;
    int                         kind   = (int)D_PARSE_MDOC_EVENT_NONE;

    d_source_init(&source,
                  _text,
                  _size,
                  "t.1");
    d_parse_mdoc_reader_init(&reader,
                             &source,
                             NULL,
                             D_PARSE_MDOC_OPT_COMMENTS);
    d_tests_mdoc_storage(&reader,
                         1u);

    // each event to the end or an error
    for (;;)
    {
        kind = d_parse_mdoc_next(&reader,
                                 &e);

        // the end, or an error
        if ( (kind == (int)D_PARSE_MDOC_EVENT_END) ||
             (kind == (int)D_PARSE_MDOC_EVENT_ERROR) )
        {
            break;
        }

        // the first event enters the document
        if ( (first) &&
             ( (e.kind != (uint8_t)D_PARSE_MDOC_EVENT_ENTER) ||
               (e.node != (uint8_t)D_PARSE_MDOC_NODE_DOCUMENT) ) )
        {
            ok = false;
        }

        first = false;
        ok    = ( (ok) &&
                  (d_internal_event_keeps(&e,
                                          types,
                                          &count,
                                          _size)) );
    }

    // the end with nothing open, and the end again after it
    ok = ( (ok)                                         &&
           (kind == (int)D_PARSE_MDOC_EVENT_END)        &&
           (count == 0u)                                &&
           (d_parse_mdoc_next(&reader,
                              &e) ==
            (int)D_PARSE_MDOC_EVENT_END)                &&
           (d_parse_mdoc_next(&reader,
                              &e) ==
            (int)D_PARSE_MDOC_EVENT_END) );

    // the counts, where asked for
    if (_errors != NULL)
    {
        *_errors = reader.errors;
    }

    // the warnings, where asked for
    if (_warnings != NULL)
    {
        *_warnings = reader.warnings;
    }

    d_parse_mdoc_reader_release(&reader);

    return ok;
}


//==============================================================================
// 4.  TREES
//==============================================================================

/**
 * @brief Whether a tree's node, by its kind, has children: all but text and
 *        comments do, even with none.
 *
 * @param[in] _n  the node.
 * @return true where it does.
 */
static
bool
d_internal_has_children(
    const struct dj_parse_mdoc_tree_node* _n
)
{
    return ( (_n->type != (uint8_t)D_PARSE_MDOC_NODE_TEXT) &&
             (_n->type != (uint8_t)D_PARSE_MDOC_NODE_COMMENT) );
}

/**
 * @brief Whether an event is a tree's node, given as a kind at a depth: its
 *        type, macro, argument, flags, span and text.
 *
 * @param[in] _e      the event.
 * @param[in] _tree   the tree.
 * @param[in] _at     the node's index.
 * @param[in] _kind   the kind the walk gives it.
 * @param[in] _depth  the depth the walk stands at.
 * @return true where it is.
 */
static
bool
d_internal_node_is(
    const struct dj_parse_mdoc_event* _e,
    const struct dj_parse_mdoc_tree*  _tree,
    uint32_t                          _at,
    int                               _kind,
    uint32_t                          _depth
)
{
    const struct dj_parse_mdoc_tree_node* n    =
        d_parse_mdoc_tree_node(_tree,
                               _at);
    uint32_t                              size = 0u;
    const char*                           text =
        d_parse_mdoc_tree_text(_tree,
                               _at,
                               &size);

    // no such node
    if ( (n == NULL) ||
         (text == NULL) )
    {
        return false;
    }

    return ( (_e->kind == (uint8_t)_kind)                     &&
             (_e->node == n->type)                            &&
             (_e->macro == n->macro)                          &&
             (_e->argument == n->argument)                    &&
             (_e->flags == n->flags)                          &&
             (_e->depth == _depth)                            &&
             (_e->span.offset == n->span.offset)              &&
             (_e->span.length == n->span.length)              &&
             (_e->span.line == n->span.line)                  &&
             (_e->span.column == n->span.column)              &&
             (_e->size == size)                               &&
             ( (size == 0u) ||
               (memcmp(_e->text,
                       text,
                       size) == 0) ) );
}

/*
d_tests_mdoc_tree_matches
  A tree walked depth first, beside a second reader's events.
*/
bool
d_tests_mdoc_tree_matches(
    const char* _text,
    size_t      _size
)
{
    // nodes, bytes
    //   variable: the tree's storage, the caller's, so that every build
    // holds a tree.
    static struct dj_parse_mdoc_tree_node nodes[16384];
    static char                           bytes[1u << 18];
    struct dj_source                      source = {0};
    struct dj_parse_mdoc_reader           events = {0};
    struct dj_parse_mdoc_reader           built  = {0};
    struct dj_parse_mdoc_tree             tree   = {0};

    d_source_init(&source,
                  _text,
                  _size,
                  "t.1");
    d_parse_mdoc_reader_init(&events,
                             &source,
                             NULL,
                             D_PARSE_MDOC_OPT_COMMENTS);
    d_parse_mdoc_reader_init(&built,
                             &source,
                             NULL,
                             D_PARSE_MDOC_OPT_COMMENTS);
    d_tests_mdoc_storage(&events,
                         1u);
    d_tests_mdoc_storage(&built,
                         2u);
    d_parse_mdoc_tree_init(&tree,
                           nodes,
                           16384u,
                           bytes,
                           (uint32_t)sizeof(bytes));

    bool                       ok      = d_parse_mdoc_tree_read(&tree,
                                                                &built);
    uint32_t                   at      = d_parse_mdoc_tree_root(&tree);
    uint32_t                   depth   = 0u;
    bool                       leaving = false;
    struct dj_parse_mdoc_event e       = {0};

    // each event, beside the node the walk stands at
    while ( (ok) &&
            (d_parse_mdoc_next(&events,
                               &e) !=
             (int)D_PARSE_MDOC_EVENT_END) )
    {
        const struct dj_parse_mdoc_tree_node* n =
            d_parse_mdoc_tree_node(&tree,
                                   at);

        // a walk past the tree's nodes
        if (n == NULL)
        {
            ok = false;

            break;
        }

        const int want = leaving
                         ? (int)D_PARSE_MDOC_EVENT_EXIT
                         : ( d_internal_has_children(n)
                             ? (int)D_PARSE_MDOC_EVENT_ENTER
                             : (int)D_PARSE_MDOC_EVENT_LEAF );

        ok = d_internal_node_is(&e,
                                &tree,
                                at,
                                want,
                                depth);

        // on: into the children, or past the node to its next or its parent
        if ( (want == (int)D_PARSE_MDOC_EVENT_ENTER) &&
             (n->first != D_PARSE_MDOC_NO_NODE) )
        {
            at     = n->first;
            depth += 1u;
        }
        else if (want == (int)D_PARSE_MDOC_EVENT_ENTER)
        {
            leaving = true;
        }
        else if (n->next != D_PARSE_MDOC_NO_NODE)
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
           (at == D_PARSE_MDOC_NO_NODE) );
    d_parse_mdoc_reader_release(&events);
    d_parse_mdoc_reader_release(&built);
    d_parse_mdoc_tree_release(&tree);

    return ok;
}
