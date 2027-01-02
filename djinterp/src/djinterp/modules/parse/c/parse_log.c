/*******************************************************************************
* djinterp [parse]                                                   parse_log.c
*
* Parse's six tables of codes, defined, their registration, and the
* subscriber that writes parse's diagnostics as the log's records.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/parse_log.c
* link(s):   /docs/djinterp/c/log/log_design.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parse/c/parse_log.h"  // corresponding header

#if ( (D_INTERNAL_PARSE_LOG == 1) && RE_STD_HAS_INT64 )

// std
#include <stddef.h>  // NULL


//==============================================================================
// 1.  THE TABLES
//==============================================================================

// 1.1    Defined
//------------------------------------------------------------------------------
// D_LOG_TEXT
//   macro: a code's text where parse's own knob builds the names, templates
// and facts, and NULL where it does not, as log.h's section 2.4 has a module
// with one do.
#undef D_LOG_TEXT
#if D_CFG_PARSE_LOG_CODES
    #define D_LOG_TEXT(text)  (text)
#else
    #define D_LOG_TEXT(text)  NULL
#endif

D_LOG_CODES_DEFINE(parse_expr,
                   "parse.expr",
                   D_PARSE_EXPR_CODES)
D_LOG_CODES_DEFINE(parse_core,
                   "parse.core",
                   D_PARSE_CORE_CODES)
D_LOG_CODES_DEFINE(parse_json,
                   "parse.json",
                   D_PARSE_JSON_CODES)
D_LOG_CODES_DEFINE(parse_commonmark,
                   "parse.commonmark",
                   D_PARSE_COMMONMARK_CODES)
D_LOG_CODES_DEFINE(parse_mdoc,
                   "parse.mdoc",
                   D_PARSE_MDOC_CODES)
D_LOG_CODES_DEFINE(parse_man,
                   "parse.man",
                   D_PARSE_MAN_CODES)

// 1.2    Registering
//------------------------------------------------------------------------------
/*
d_parse_log_add
  d_log_module_add, for each table.
*/
int
d_parse_log_add(void)
{
    const int expr = d_log_module_add(&dj_log_module_parse_expr);
    const int core = d_log_module_add(&dj_log_module_parse_core);
    const int json = d_log_module_add(&dj_log_module_parse_json);
    const int mark = d_log_module_add(&dj_log_module_parse_commonmark);
    const int mdoc = d_log_module_add(&dj_log_module_parse_mdoc);
    const int man  = d_log_module_add(&dj_log_module_parse_man);

    return ( (expr == 0)  &&
             (core == 0)  &&
             (json == 0)  &&
             (mark == 0)  &&
             (mdoc == 0)  &&
             (man == 0) ) ? 0 : -1;
}

// 1.3    Finding a diagnostic's code
//------------------------------------------------------------------------------
/*
d_parse_log_code
  A table's row, by its place: each table numbers its rows from 0, in
order, which parse.c and diagnostic.c hold at compile time; the number is
checked here too.
*/
const struct dj_msg_code*
d_parse_log_code(
    uint16_t _domain,
    uint16_t _code
)
{
    const struct dj_msg_module* module = NULL;

    // each domain's table
    switch (_domain)
    {
        case D_PARSE_DIAG_DOMAIN_EXPR:
            module = &dj_log_module_parse_expr;
            break;
        case D_PARSE_DIAG_DOMAIN_CORE:
        case D_PARSE_DIAG_DOMAIN_MACHINE:
        case D_PARSE_DIAG_DOMAIN_PROGRAM:
            module = &dj_log_module_parse_core;
            break;
        case D_PARSE_DIAG_DOMAIN_JSON:
            module = &dj_log_module_parse_json;
            break;
        case D_PARSE_DIAG_DOMAIN_COMMONMARK:
            module = &dj_log_module_parse_commonmark;
            break;
        case D_PARSE_DIAG_DOMAIN_MDOC:
            module = &dj_log_module_parse_mdoc;
            break;
        case D_PARSE_DIAG_DOMAIN_MAN:
            module = &dj_log_module_parse_man;
            break;
        default:
            return NULL;
    }

    // a code past the table, or a table out of order
    if ( ((size_t)_code >= module->count) ||
         (module->codes[_code]->number != (int32_t)_code) )
    {
        return NULL;
    }

    return module->codes[_code];
}


//==============================================================================
// 2.  THE SUBSCRIBER
//==============================================================================

// 2.1    Attaching
//------------------------------------------------------------------------------
/*
d_parse_log_attach
  Asks d_parse_diag_settings, so an installed reader can turn the log off at run
time, and touches nothing when it is off.
*/
int
d_parse_log_attach(
    struct dj_parse_diag_sink* _sink
)
{
    // no sink to attach to
    if (!_sink)
    {
        return -1;
    }

    struct dj_parse_diag_settings settings = {0};

    d_parse_diag_settings(&settings);

    // off for the run: nothing attached, no facts gathered for the log
    if (settings.log == 0u)
    {
        return 0;
    }

    // the tables registered first
    if (d_parse_log_add() != 0)
    {
        return -1;
    }

    (void)d_parse_diag_sink_stream(_sink,
                                   d_parse_log_event,
                                   NULL,
                                   D_PARSE_DIAG_STREAM_FACTS);

    return 1;
}

/*
d_parse_log_detach
  Compares the sink's hook with d_parse_log_event, so another subscriber's hook
is left alone.
*/
void
d_parse_log_detach(
    struct dj_parse_diag_sink* _sink
)
{
    // only the log's own hook is taken off
    if ( (_sink) &&
         (_sink->stream == d_parse_log_event) )
    {
        (void)d_parse_diag_sink_stream(_sink,
                                       NULL,
                                       NULL,
                                       0u);
    }

    return;
}

// 2.2    The hook
//------------------------------------------------------------------------------
// dj_internal_parse_log_keys
//   constant: the keys of a diagnostic's notes, in order, one for each note
// an event can carry; a writer that has arrays writes none of them.
static const char* const dj_internal_parse_log_keys[] =
{
    "0", "1", "2", "3", "4", "5", "6", "7"
};

D_STATIC_ASSERT( ( sizeof(dj_internal_parse_log_keys) /
                   sizeof(dj_internal_parse_log_keys[0]) ) >=
                 D_PARSE_DIAG_NOTES_MAX,
                 "dj_internal_parse_log_keys needs a key for each note an "
                 "event can carry (D_PARSE_DIAG_NOTES_MAX)" );

/**
 * @brief One fact of a record, on the state layer, observed.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _key    the fact's name.
 * @param[in]     _value  its value.
 * @return what d_desc_emit returns: 0 to go on, a fact unwanted included; 1
 *         once the sink has stopped.
 */
static int
d_internal_parse_log_put(
    struct dj_desc_sink*    _sink,
    const char*             _key,
    struct dj_ostream_value _value
)
{
    return d_desc_emit(_sink,
                       _key,
                       NULL,
                       _value,
                       (uint32_t)D_DESC_LAYER_STATE,
                       0u,
                       (uint32_t)D_DESC_TRUTH_OBSERVED);
}

/**
 * @brief A span's facts, flat: its offset and length, its line and column where
 *        they were computed, and its source where it is not the primary.
 *
 * @param[in,out] _sink  the sink.
 * @param[in]     _span  the span.
 */
static void
d_internal_parse_log_span(
    struct dj_desc_sink*        _sink,
    const struct dj_parse_span* _span
)
{
    (void)d_internal_parse_log_put(_sink,
                                   "offset",
                                   d_ostream_value_ulong(
                                       (unsigned long)_span->offset));
    (void)d_internal_parse_log_put(_sink,
                                   "length",
                                   d_ostream_value_ulong(
                                       (unsigned long)_span->length));

    // 0 means not computed: absent, not zero
    if (_span->line > 0u)
    {
        (void)d_internal_parse_log_put(_sink,
                                       "line",
                                       d_ostream_value_ulong(
                                           (unsigned long)_span->line));
        (void)d_internal_parse_log_put(_sink,
                                       "column",
                                       d_ostream_value_ulong(
                                           (unsigned long)_span->column));
    }

    // the source, where the span has one
    if (_span->source != 0u)
    {
        (void)d_internal_parse_log_put(_sink,
                                       "source",
                                       d_ostream_value_ulong(
                                           (unsigned long)_span->source));
    }

    return;
}

/**
 * @brief A diagnostic's own facts, each by its name; a fact with no value is
 *        left out, as a template's field writes nothing for it.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _event  the diagnostic.
 */
static void
d_internal_parse_log_facts(
    struct dj_desc_sink*              _sink,
    const struct dj_parse_diag_event* _event
)
{
    // each fact, as a field of its type
    for (uint32_t i = 0u; i < _event->fact_count; ++i)
    {
        const struct dj_parse_diag_fact* const f     = &_event->facts[i];
        struct dj_ostream_value                value = d_ostream_value_none();

        // each kind's value
        switch (f->kind)
        {
            case D_PARSE_DIAG_FACT_TEXT:
                value = d_ostream_value_text_n(f->text,
                                               (size_t)f->size);
                break;
            case D_PARSE_DIAG_FACT_INTEGER:
                value.kind     = D_OSTREAM_VALUE_INTEGER;
                value.low      = f->low;
                value.high     = f->high;
                value.negative = ( (f->negative != 0u) &&
                                   ((f->low | f->high) != 0u) ) ? 1 : 0;
                break;
            case D_PARSE_DIAG_FACT_FLAG:
                value = d_ostream_value_bool((f->low != 0u) ? 1 : 0);
                break;
            default:
                continue;
        }

        // a named fact, written
        if ( (f->name) &&
             (d_internal_parse_log_put(_sink,
                                       f->name,
                                       value) != 0) )
        {
            return;
        }
    }

    return;
}

/**
 * @brief One note's level: its words and its span.
 *
 * @note A note given in its emitter's words has them; one given as its code's
 *       template, with facts, has its words written from them by parse's own
 *       writer into `_room`, which lives until the record is written, so they
 *       are the text the sink stores, as a record's body is. A build that
 *       carries no text has no writer, and such a note's level holds its span
 *       alone.
 *
 * @param[in,out] _sink  the sink.
 * @param[in]     _key   the level's name.
 * @param[in]     _note  the note.
 * @param[in,out] _room  room for the notes' words, D_PARSE_DIAG_MESSAGE_MAX
 *                       bytes.
 * @param[in,out] _used  how much of it the notes before used, advanced past
 *                       this one's.
 */
static void
d_internal_parse_log_note(
    struct dj_desc_sink*              _sink,
    const char*                       _key,
    const struct dj_parse_diag_event* _note,
    char*                             _room,
    size_t*                           _used
)
{
    // the note's level, or nothing where the log refuses it
    if (d_desc_enter(_sink,
                     _key,
                     NULL) == 0)
    {
        return;
    }

    // the note's words, where it has them
    if (_note->text)
    {
        (void)d_internal_parse_log_put(_sink,
                                       "text",
                                       d_ostream_value_text_n(
                                           _note->text,
                                           _note->text_size));
    }
#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)
    else if ( (_note->pattern) &&
              (*_used < (size_t)D_PARSE_DIAG_MESSAGE_MAX) )
    {
        const size_t room   = (size_t)D_PARSE_DIAG_MESSAGE_MAX - *_used;
        const size_t length = d_parse_diag_write(_note->pattern,
                                                 _note->facts,
                                                 _note->fact_count,
                                                 _room + *_used,
                                                 room);
        const size_t kept   = (length < room) ? length : (room - 1u);

        (void)d_internal_parse_log_put(_sink,
                                       "text",
                                       d_ostream_value_text_n(_room + *_used,
                                                              kept));
        *_used += kept + 1u;
    }
#else
    (void)_room;
    (void)_used;
#endif  // D_INTERNAL_PARSE_DIAG_TEXT

    d_internal_parse_log_span(_sink,
                              &_note->record->span);
    d_desc_leave(_sink);

    return;
}

/*
d_parse_log_event
  Opens a record of the diagnostic's code at its grade's level - which the
log's map and log.grade_<grade> set - adds its span, its facts, its own
words where it has no template, and its notes, and writes it.
*/
void
d_parse_log_event(
    void*                             _ctx,
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diag_event* _event
)
{
    const struct dj_msg_code* code   = NULL;
    struct dj_log_record      record = {0};
    // the words written for the notes, which the record borrows until it
    // is written, in as many bytes as the sink gives a diagnostic's
    char   room[D_PARSE_DIAG_MESSAGE_MAX] = {0};
    size_t used                           = 0u;

    (void)_ctx;
    (void)_sink;

    // nothing to write
    if ( (!_event) ||
         (!_event->record) )
    {
        return;
    }

    const struct dj_parse_diagnostic* d = _event->record;

    // a note given alone belongs to a diagnostic this hook did not see
    if ((d->flags & D_PARSE_DIAG_FLAG_CONTINUATION) != 0u)
    {
        return;
    }

    code = d_parse_log_code(d->domain,
                            d->code);

    // no table's row, or a record the log does not want: nothing to build
    if ( (!code) ||
         (d_log_open(&record,
                     code,
                     0u) == 0) )
    {
        return;
    }

    struct dj_desc_sink* sink = d_log_sink(&record);

    d_internal_parse_log_span(sink,
                              &d->span);
    d_internal_parse_log_facts(sink,
                               _event);

    // words of its own are written beside its code's template
    if ( (!_event->pattern) &&
         (_event->text) )
    {
        (void)d_internal_parse_log_put(sink,
                                       "message",
                                       d_ostream_value_text_n(
                                           _event->text,
                                           _event->text_size));
    }

    // the notes, however many, as a list: one shape to read
    if ( (_event->note_count > 0u) &&
         (d_desc_enter_list(sink,
                            "notes",
                            NULL) != 0) )
    {
        // each note, as many as the event holds
        for (uint32_t i = 0u;
             ( (i < _event->note_count) &&
               (i < D_PARSE_DIAG_NOTES_MAX) );
             ++i)
        {
            d_internal_parse_log_note(sink,
                                      dj_internal_parse_log_keys[i],
                                      &_event->notes[i],
                                      room,
                                      &used);
        }

        d_desc_leave(sink);
    }

    (void)d_log_close(&record);

    return;
}


#endif  // D_INTERNAL_PARSE_LOG && RE_STD_HAS_INT64
