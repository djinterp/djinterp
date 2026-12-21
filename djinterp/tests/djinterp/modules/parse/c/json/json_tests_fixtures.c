/*******************************************************************************
* djinterp [parse.json]                                    json_tests_fixtures.c
*
* The JSON reader's suite, its fixtures: a text opened over a reader with a
* sink on the run's own storage, read to its end, and its events and
* diagnostics held to what they must be.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/json/json_tests_fixtures.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


/*
d_tests_json_open
  Opens a text: its source, a sink on the run's storage carrying text and
facts, and a reader with the options given and, if asked, the run's
scratch.
*/
void
d_tests_json_open(
    struct dj_tests_json_run* _run,
    const char*               _text,
    size_t                    _size,
    unsigned                  _options,
    bool                      _scratch
)
{
    memset(_run,
           0,
           sizeof(*_run));
    d_source_init(&_run->source,
                  _text,
                  _size,
                  "t.json");
    d_parse_diag_sink_init(&_run->sink,
                           _run->items,
                           D_TESTS_JSON_DIAGS,
                           _run->text,
                           (uint32_t)sizeof(_run->text));
    d_parse_diag_sink_facts(&_run->sink,
                            _run->facts,
                            (uint32_t)sizeof(_run->facts));
    d_parse_json_reader_init(&_run->reader,
                             &_run->source,
                             &_run->sink,
                             _options);

    // the scratch, where the test decodes escaped strings
    if (_scratch)
    {
        d_parse_json_reader_scratch(&_run->reader,
                                    _run->scratch,
                                    D_TESTS_JSON_SCRATCH);
    }

    return;
}

/*
d_tests_json_read_all
  Reads events until END or ERROR, or until the run holds no more; gives
how many it read.
*/
size_t
d_tests_json_read_all(
    struct dj_tests_json_run* _run
)
{
    // every event, as many as the run holds
    while (_run->count < D_TESTS_JSON_EVENTS)
    {
        const int kind = d_parse_json_next(&_run->reader,
                                           &_run->events[_run->count]);

        _run->count += 1u;

        // the end, or the first error, stops the read
        if ( (kind == (int)D_PARSE_JSON_EVENT_END) ||
             (kind == (int)D_PARSE_JSON_EVENT_ERROR) )
        {
            break;
        }
    }

    return _run->count;
}

/*
d_tests_json_read
  Opens a NUL-terminated text with the scratch and reads it all; true where
it ended in END.
*/
bool
d_tests_json_read(
    struct dj_tests_json_run* _run,
    const char*               _text,
    unsigned                  _options
)
{
    d_tests_json_open(_run,
                      _text,
                      strlen(_text),
                      _options,
                      true);
    (void)d_tests_json_read_all(_run);

    return (d_tests_json_last(_run) == (int)D_PARSE_JSON_EVENT_END);
}

/*
d_tests_json_last
  The kind of the last event read, or NONE where none was.
*/
int
d_tests_json_last(
    const struct dj_tests_json_run* _run
)
{
    return (_run->count == 0u)
           ? (int)D_PARSE_JSON_EVENT_NONE
           : (int)_run->events[_run->count - 1u].kind;
}

/*
d_tests_json_diag_is
  Whether the sink's diagnostic at `_index` is in the JSON domain, of the
code and severity given, beginning at the line and column given.
*/
bool
d_tests_json_diag_is(
    const struct dj_tests_json_run* _run,
    uint32_t                        _index,
    uint16_t                        _code,
    int                             _severity,
    uint32_t                        _line,
    uint32_t                        _column
)
{
    const struct dj_parse_diagnostic* d = d_parse_diag_at(&_run->sink,
                                                          _index);

    return ( (d != NULL)                                        &&
             (d->domain == (uint16_t)D_PARSE_DIAG_DOMAIN_JSON)  &&
             (d->code == _code)                                 &&
             ((int)d->severity == _severity)                    &&
             (d->span.line == _line)                            &&
             (d->span.column == _column) );
}

/*
d_tests_json_message_is
  Whether the sink's diagnostic at `_index` reads as `_message`, where the
build carries text; true where it carries none.
*/
bool
d_tests_json_message_is(
    const struct dj_tests_json_run* _run,
    uint32_t                        _index,
    const char*                     _message
)
{
#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)
    const struct dj_parse_diagnostic* d = d_parse_diag_at(&_run->sink,
                                                          _index);

    // no such diagnostic
    if (d == NULL)
    {
        return false;
    }

    const char* text = d_parse_diag_message(&_run->sink,
                                            d);

    return ( (text != NULL) &&
             (strcmp(text,
                     _message) == 0) );
#else
    (void)_run;
    (void)_index;
    (void)_message;

    return true;
#endif  // D_INTERNAL_PARSE_DIAG_TEXT
}

/*
d_tests_json_event_is
  Whether the event at `_index` is of the kind and depth given and, where
`_text` is not NULL, has that text.
*/
bool
d_tests_json_event_is(
    const struct dj_tests_json_run* _run,
    size_t                          _index,
    int                             _kind,
    uint32_t                        _depth,
    const char*                     _text
)
{
    // no such event
    if (_index >= _run->count)
    {
        return false;
    }

    const struct dj_parse_json_event* e = &_run->events[_index];

    // the kind and depth must match
    if ( ((int)e->kind != _kind) ||
         (e->depth != _depth) )
    {
        return false;
    }

    // no text to compare
    if (_text == NULL)
    {
        return true;
    }

    return ( (e->text != NULL)           &&
             (e->size == strlen(_text))  &&
             (memcmp(e->text,
                     _text,
                     e->size) == 0) );
}

/*
d_tests_json_span_is
  Whether a span is the one given.
*/
bool
d_tests_json_span_is(
    const struct dj_parse_span* _span,
    uint32_t                    _offset,
    uint32_t                    _length,
    uint32_t                    _line,
    uint32_t                    _column
)
{
    return ( (_span->offset == _offset)  &&
             (_span->length == _length)  &&
             (_span->line == _line)      &&
             (_span->column == _column) );
}
