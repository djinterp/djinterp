/*******************************************************************************
* djinterp [parse]                                                  diagnostic.c
*
*   Definitions for the non-inline declarations in diagnostic.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/diagnostic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // corresponding header
// std
#include <stdio.h>   // printf, snprintf, vsnprintf
#include <string.h>  // memset, memcpy, strlen, strcspn, strncmp
#if (D_INTERNAL_PARSE_DIAG_FORMAT == 1)
#include <stdarg.h>  // va_list, va_start, va_end
#endif  // D_INTERNAL_PARSE_DIAG_FORMAT
#if (D_INTERNAL_PARSE_HEAP == 1)
#include <stdlib.h>  // malloc, free
#endif  // D_INTERNAL_PARSE_HEAP
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul


//==============================================================================
// 1.  THE CORE TABLE, HELD TO THE ENUM
//==============================================================================
// the table is expanded with a token of its own for m, so a row that writes a
// module of its own in place of m does not compile; each row's name names its
// constant, and each row's number must be that constant's value

// D_INTERNAL_DIAG_MODULE_d_internal_m
//   macro: 1 for the one module a core row may name, the table's own token for
// m.
#define D_INTERNAL_DIAG_MODULE_d_internal_m    1
// D_INTERNAL_DIAG_CODE_<name>
//   macro: the core code constant a row's name names, so that a
// row's number is held to its constant.
#define D_INTERNAL_DIAG_CODE_truncated         D_PARSE_DIAG_TRUNCATED
#define D_INTERNAL_DIAG_CODE_step_limit        D_PARSE_DIAG_STEP_LIMIT
#define D_INTERNAL_DIAG_CODE_unknown_op        D_PARSE_DIAG_UNKNOWN_OP
#define D_INTERNAL_DIAG_CODE_bad_argument      D_PARSE_DIAG_BAD_ARGUMENT
#define D_INTERNAL_DIAG_CODE_out_of_memory     D_PARSE_DIAG_OUT_OF_MEMORY
#define D_INTERNAL_DIAG_CODE_family_mismatch   D_PARSE_DIAG_FAMILY_MISMATCH
#define D_INTERNAL_DIAG_CODE_bad_target        D_PARSE_DIAG_BAD_TARGET
#define D_INTERNAL_DIAG_CODE_bad_operand       D_PARSE_DIAG_BAD_OPERAND
#define D_INTERNAL_DIAG_CODE_bad_format        D_PARSE_DIAG_BAD_FORMAT
#define D_INTERNAL_DIAG_CODE_capacity          D_PARSE_DIAG_CAPACITY

// D_INTERNAL_DIAG_CODE_HOLDS
//   macro: a row's check: it names this table's module and stands at its
// constant's value.
#define D_INTERNAL_DIAG_CODE_HOLDS(_module, _number, _name, _class, _grade,   \
                                   _template, _facts)                         \
    && (D_INTERNAL_DIAG_MODULE_##_module)                                     \
    && ((_number) == (int)D_INTERNAL_DIAG_CODE_##_name)
// D_INTERNAL_DIAG_CODE_COUNT
//   macro: a row's part of the table's count: one.
#define D_INTERNAL_DIAG_CODE_COUNT(_module, _number, _name, _class, _grade,   \
                                   _template, _facts)                         \
    + 1

D_STATIC_ASSERT( (1 D_PARSE_CORE_CODES(D_INTERNAL_DIAG_CODE_HOLDS,
                                       d_internal_m)),
                 "each row writes m, numbered as its constant" );
D_STATIC_ASSERT( ( (0 D_PARSE_CORE_CODES(D_INTERNAL_DIAG_CODE_COUNT,
                                         d_internal_m)) ==
                   ((int)D_PARSE_DIAG_CAPACITY + 1) ),
                 "the core table has a row for each code" );


//==============================================================================
// 2.  INTERNALS
//==============================================================================

// D_INTERNAL_PARSE_DIAG_DEPTH
//   constant: the deepest a template's blocks may nest.
#define D_INTERNAL_PARSE_DIAG_DEPTH  8u

// dj_internal_parse_diag_reader
//   variable: the reader of the run's switches, or NULL for the knobs'.
static dj_parse_diag_settings_fn dj_internal_parse_diag_reader = NULL;

/**
 * @brief What the build lets a diagnostic carry, as D_PARSE_DIAG_CARRY_* bits.
 *
 * @return D_PARSE_DIAG_CARRY_TEXT and D_PARSE_DIAG_CARRY_FACTS, each where the
 *         build has it.
 */
static uint8_t
d_internal_parse_diag_built(void)
{
    return (uint8_t)( ((D_INTERNAL_PARSE_DIAG_TEXT == 1)
                       ? D_PARSE_DIAG_CARRY_TEXT  : 0u) |
                      ((D_INTERNAL_PARSE_DIAG_FACTS == 1)
                       ? D_PARSE_DIAG_CARRY_FACTS : 0u) );
}

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

/**
 * @brief Whether a fact holds, as a template's test reads it: text not empty,
 *        an integer not zero, a true flag; never a fact with no value, nor none
 *        at all.
 *
 * @param[in] _fact  the fact; may be NULL.
 * @return true when it holds, false otherwise.
 */
static bool
d_internal_parse_diag_value_true(
    const struct dj_parse_diag_fact* _fact
)
{
    // no fact never holds
    if (!_fact)
    {
        return false;
    }

    // each kind's own sense of holding
    switch (_fact->kind)
    {
        case D_PARSE_DIAG_FACT_TEXT:
            return (_fact->size != 0u);
        case D_PARSE_DIAG_FACT_INTEGER:
            return ((_fact->low | _fact->high) != 0u);
        case D_PARSE_DIAG_FACT_FLAG:
            return (_fact->low != 0u);
        default:
            return false;
    }
}

/**
 * @brief The fact of a name among the given ones, or NULL.
 *
 * @param[in] _facts   the facts given; may be NULL when `_count` is 0.
 * @param[in] _count   how many.
 * @param[in] _name    the name, not terminated.
 * @param[in] _length  its length.
 * @return the first fact of that name, or NULL when none has it.
 */
static const struct dj_parse_diag_fact*
d_internal_parse_diag_lookup(
    const struct dj_parse_diag_fact* _facts,
    uint32_t                         _count,
    const char*                      _name,
    size_t                           _length
)
{
    // the first fact of the name, if any
    for (uint32_t i = 0u;
         ( (_facts) &&
           (i < _count) );
         ++i)
    {
        const char* const name = (_facts[i].name) ? _facts[i].name : "";

        // the name must match whole, not as a prefix
        if ( (strlen(name) == _length) &&
             (strncmp(name,
                      _name,
                      _length) == 0) )
        {
            return &_facts[i];
        }
    }

    return NULL;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT

/**
 * @brief Whether a facts list, as a table writes it ("(a, b)"), holds a name.
 *
 * @param[in] _facts   the list.
 * @param[in] _name    the name, not terminated.
 * @param[in] _length  its length.
 * @return true when the list holds the name, false otherwise.
 */
static bool
d_internal_parse_diag_listed(
    const char* _facts,
    const char* _name,
    size_t      _length
)
{
    const char* at = _facts;

    // walk the list's names, split at its punctuation and blanks
    while ( (at) &&
            (*at != '\0') )
    {
        const size_t run = strcspn(at,
                                   "(), \t");

        // a name of the same length and bytes is listed
        if ( (run == _length)  &&
             (run > 0u)        &&
             (strncmp(at,
                      _name,
                      _length) == 0) )
        {
            return true;
        }

        at += (run > 0u) ? run : 1u;
    }

    return false;
}

// dj_internal_parse_diag_tag
//   struct: one brace construct of a template, as it was read: its kind
// ('=' a field, '?' and '^' a test, ':' the other branch, '/' a block's end,
// '{' and '}' an escaped brace, 0 none), its name, and where it ends.
struct dj_internal_parse_diag_tag
{
    char        kind;
    const char* name;
    size_t      length;
    size_t      end;
    bool        plain;
};

/**
 * @brief Reads the construct a template has at a brace: `{{`, `}}`, `{?name}`,
 *        `{^name}`, `{:}`, `{/}`, `{/name}` or `{name}`.
 *
 * @note `plain` is false where a field has a specification or a conversion
 *       after its name (`{name:spec}`, `{name!conv}`), which the template
 *       language has and parse's writer does not; such a field is written as
 *       `{name}` is.
 *
 * @param[in] _pattern  the template.
 * @param[in] _at       the offset of the brace.
 * @return the construct.
 */
static struct dj_internal_parse_diag_tag
d_internal_parse_diag_tag_at(
    const char* _pattern,
    size_t      _at
)
{
    struct dj_internal_parse_diag_tag tag = {0};
    const char* const                 p   = _pattern + _at;

    tag.kind   = 0;
    tag.name   = NULL;
    tag.length = 0u;
    tag.end    = _at + 1u;
    tag.plain  = true;

    // escaped braces
    if ( (p[0] == '{') &&
         (p[1] == '{') )
    {
        tag.kind = '{';
        tag.end  = _at + 2u;

        return tag;
    }

    // a lone or doubled close brace
    if (p[0] == '}')
    {
        tag.kind = '}';
        tag.end  = _at + ( (p[1] == '}') ? 2u : 1u );

        return tag;
    }

    {
        const char* const close = strchr(p,
                                         '}');
        const char*       name  = p + 1;

        // an unclosed brace is text
        if (!close)
        {
            return tag;
        }

        tag.end = _at + (size_t)(close - p) + 1u;

        // a block's open, else, or close, or a field
        if ( (*name == '?')  ||
             (*name == '^')  ||
             (*name == ':')  ||
             (*name == '/') )
        {
            tag.kind = *name;
            ++name;
        }
        else
        {
            tag.kind = '=';
        }

        tag.name   = name;
        tag.length = strcspn(name,
                             ":!}");

        // a field's specification or conversion is not parse's
        if (name + tag.length != close)
        {
            tag.plain = ( (tag.kind == ':') &&
                          (name == close) );
        }
    }

    return tag;
}


//==============================================================================
// 3.  SINKS
//==============================================================================

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

/**
 * @brief Copies a message into the sink's arena and returns the offset it
 *        landed at.
 *
 * @param[out] _sink     the sink whose arena receives the text.
 * @param[in]  _message  the text to copy; may be NULL.
 * @return the byte offset of the stored copy, or D_PARSE_DIAG_NO_MESSAGE when
 *         there was no message or no room for it.
 *
 * A message that does not fit is dropped rather than truncated: a half sentence
 * reads as a bug in the emitter, and the record itself survives either way.
 */
static uint32_t
d_internal_store_message(
    struct dj_parse_diag_sink* _sink,
    const char*                _message
)
{
    // nothing to store, and nowhere to store it, are the same answer
    if ( (!_message)     ||
         (!_sink->text)  ||
         (_sink->text_capacity == 0u) )
    {
        return D_PARSE_DIAG_NO_MESSAGE;
    }

    const size_t length = strlen(_message);
    const size_t needed = length + 1u;
    const size_t free_bytes = (size_t)(_sink->text_capacity - _sink->text_used);

    // mark the sink truncated rather than storing a partial message
    if (needed > free_bytes)
    {
        _sink->flags |= D_PARSE_DIAG_SINK_TRUNCATED;

        return D_PARSE_DIAG_NO_MESSAGE;
    }

    const uint32_t offset = _sink->text_used;

    memcpy(_sink->text + offset,
           _message,
           needed);
    _sink->text_used = offset + (uint32_t)needed;

    return offset;
}

/**
 * @brief Stores a report's text, written from its pattern or copied from its
 *        message, where the sink's diagnostics carry text and it has an arena.
 *
 * @param[in,out] _sink    the sink.
 * @param[in]     _report  the report.
 * @return the offset of the stored text, or D_PARSE_DIAG_NO_MESSAGE.
 *
 * As for a message, text that does not fit is dropped whole, and the sink is
 * marked truncated.
 */
static uint32_t
d_internal_store_text(
    struct dj_parse_diag_sink*         _sink,
    const struct dj_parse_diag_report* _report
)
{
    // nothing is stored when text is not carried or there is nowhere to keep it
    if ( ((_sink->carry & D_PARSE_DIAG_CARRY_TEXT) == 0u)  ||
         (!_sink->text)                                    ||
         (_sink->text_capacity == 0u) )
    {
        return D_PARSE_DIAG_NO_MESSAGE;
    }

    // written in place, from the template, and kept only if it all fit
    if (_report->pattern)
    {
        const uint32_t offset     = _sink->text_used;
        const size_t   free_bytes =
            (size_t)(_sink->text_capacity - _sink->text_used);
        const size_t   length     = d_parse_diag_write(_report->pattern,
                                                       _report->facts,
                                                       _report->fact_count,
                                                       _sink->text + offset,
                                                       free_bytes);

        // a message that does not fit whole is not kept at all
        if (length + 1u > free_bytes)
        {
            _sink->flags |= D_PARSE_DIAG_SINK_TRUNCATED;

            return D_PARSE_DIAG_NO_MESSAGE;
        }

        _sink->text_used = offset + (uint32_t)(length + 1u);

        return offset;
    }

    return d_internal_store_message(_sink,
                                    _report->message);
}

#else

/**
 * @brief Stores nothing: a build without diagnostic text keeps no report's
 *        text.
 *
 * @param[in,out] _sink    the sink.
 * @param[in]     _report  the report.
 * @return D_PARSE_DIAG_NO_MESSAGE.
 */
static uint32_t
d_internal_store_text(
    struct dj_parse_diag_sink*         _sink,
    const struct dj_parse_diag_report* _report
)
{
    (void)_sink;
    (void)_report;

    return D_PARSE_DIAG_NO_MESSAGE;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT

/**
 * @brief The bytes a report's facts need in a facts arena: their entries,
 * then each name and each text with its NUL.
 *
 * @param[in]  _report  the report, which has facts.
 * @param[out] _need    receives the bytes.
 * @retval true   when the count fits a size_t.
 * @retval false  when it does not.
 */
static bool
d_internal_facts_need(
    const struct dj_parse_diag_report* _report,
    size_t*                            _need
)
{
    const uint32_t count = (uint32_t)_report->fact_count;
    size_t         need  = (size_t)count *
                           sizeof(struct dj_parse_diag_fact_entry);
    bool           over  = false;

    // the room: entries, then names and texts, each with its NUL
    for (uint32_t i = 0u; i < count; ++i)
    {
        const struct dj_parse_diag_fact* const f    = &_report->facts[i];
        const char* const                      name = (f->name) ? f->name : "";

        over = ( (over) ||
                 (d_ckd_add(&need,
                            need,
                            strlen(name) + 1u)) );

        // a text fact's bytes follow its name
        if (f->kind == (uint8_t)D_PARSE_DIAG_FACT_TEXT)
        {
            over = ( (over) ||
                     (d_ckd_add(&need,
                                need,
                                (size_t)f->size + 1u)) );
        }
    }

    *_need = need;

    return !over;
}

/**
 * @brief Copies one fact's name and text into a sink's facts arena, and
 * fills its entry.
 *
 * @param[in,out] _sink   the sink, whose arena has room for the fact.
 * @param[in]     _fact   the fact.
 * @param[in]     _at     the arena offset the fact's name goes to.
 * @param[out]    _entry  receives the fact's entry.
 * @return the arena offset past what was written.
 */
static uint32_t
d_internal_store_fact(
    struct dj_parse_diag_sink*       _sink,
    const struct dj_parse_diag_fact* _fact,
    uint32_t                         _at,
    struct dj_parse_diag_fact_entry* _entry
)
{
    const char* const name = (_fact->name) ? _fact->name : "";
    const size_t      size = strlen(name) + 1u;
    uint32_t          at   = _at;

    // the entry is stored as bytes, so its padding is zeroed too
    memset(_entry,
           0,
           sizeof(*_entry));
    _entry->name     = at;
    _entry->kind     = _fact->kind;
    _entry->negative = _fact->negative;
    memcpy(_sink->facts + at,
           name,
           size);
    at += (uint32_t)size;

    // each kind's value: an offset to its text, or the number itself
    switch (_fact->kind)
    {
        case D_PARSE_DIAG_FACT_TEXT:
            _entry->value = at;
            _entry->extra = _fact->size;

            // an empty text is its NUL alone
            if (_fact->size > 0u)
            {
                memcpy(_sink->facts + at,
                       _fact->text,
                       (size_t)_fact->size);
            }

            _sink->facts[at + _fact->size] = '\0';
            at += _fact->size + 1u;
            break;
        case D_PARSE_DIAG_FACT_INTEGER:
            _entry->value = _fact->low;
            _entry->extra = _fact->high;
            break;
        case D_PARSE_DIAG_FACT_FLAG:
            _entry->value = (_fact->low != 0u) ? 1u : 0u;
            break;
        default:
            _entry->kind = (uint8_t)D_PARSE_DIAG_FACT_NONE;
            break;
    }

    return at;
}

/**
 * @brief Stores a report's facts in the sink's facts arena, where its
 * diagnostics carry facts and it has one.
 *
 * @param[in,out] _sink    the sink.
 * @param[in]     _report  the report.
 * @param[out]    _stored  receives how many were stored.
 * @return the offset of the first entry, or D_PARSE_DIAG_NO_FACTS.
 *
 * A record's facts are stored whole or not at all; where they do not fit, the
 * sink is marked truncated.
 */
static uint32_t
d_internal_store_facts(
    struct dj_parse_diag_sink*         _sink,
    const struct dj_parse_diag_report* _report,
    uint16_t*                          _stored
)
{
    *_stored = 0u;

    // nothing to store, or nowhere to store it
    if ( ((_sink->carry & D_PARSE_DIAG_CARRY_FACTS) == 0u)  ||
         (!_sink->facts)                                    ||
         (_sink->facts_capacity == 0u)                      ||
         (!_report->facts)                                  ||
         (_report->fact_count == 0u) )
    {
        return D_PARSE_DIAG_NO_FACTS;
    }

    size_t need = 0u;

    // whole or not at all
    if ( (!d_internal_facts_need(_report,
                                 &need)) ||
         (need > (size_t)(_sink->facts_capacity - _sink->facts_used)) )
    {
        _sink->flags |= D_PARSE_DIAG_SINK_TRUNCATED;

        return D_PARSE_DIAG_NO_FACTS;
    }

    const uint32_t count = (uint32_t)_report->fact_count;
    const uint32_t base  = _sink->facts_used;
    uint32_t       at    = base + count *
                           (uint32_t)sizeof(struct dj_parse_diag_fact_entry);

    // each fact's bytes after the entries, and its entry in its place
    for (uint32_t i = 0u; i < count; ++i)
    {
        struct dj_parse_diag_fact_entry entry = {0};

        at = d_internal_store_fact(_sink,
                                   &_report->facts[i],
                                   at,
                                   &entry);
        memcpy(_sink->facts + base +
                   i * (uint32_t)sizeof(struct dj_parse_diag_fact_entry),
               &entry,
               sizeof(entry));
    }

    _sink->facts_used = at;
    *_stored          = (uint16_t)count;

    return base;
}

/*
d_parse_diag_sink_init
  Both storage arguments are optional and independent. A sink with no record
array still tallies every accepted diagnostic, which is the cheapest useful
configuration: a pass/fail counter that allocates nothing.
*/
void
d_parse_diag_sink_init(
    struct dj_parse_diag_sink*  _sink,
    struct dj_parse_diagnostic* _items,
    uint32_t                    _item_count,
    char*                       _text,
    uint32_t                    _text_bytes
)
{
    // nothing to initialize
    if (!_sink)
    {
        return;
    }

    struct dj_parse_diag_settings settings = {0};

    memset(_sink,
           0,
           sizeof(*_sink));
    d_parse_diag_settings(&settings);

    _sink->items         = _items;
    _sink->capacity      = (_items != NULL) ? _item_count : 0u;
    _sink->text          = _text;
    _sink->text_capacity = (_text != NULL) ? _text_bytes : 0u;
    _sink->min_severity  = (uint8_t)D_PARSE_SEVERITY_NOTE;
    _sink->carry         = (uint8_t)( ((settings.text != 0u)
                                       ? D_PARSE_DIAG_CARRY_TEXT  : 0u) |
                                      ((settings.facts != 0u)
                                       ? D_PARSE_DIAG_CARRY_FACTS : 0u) );

    return;
}

#if (D_INTERNAL_PARSE_DIAG_HEAP == 1)

#if (D_INTERNAL_PARSE_DIAG_FACTS == 1)

/**
 * @brief Allocates a heap sink's facts arena.
 *
 * @param[out] _facts  receives the arena, D_PARSE_DIAG_DEFAULT_FACTS bytes,
 *                     or NULL.
 * @return true when the arena was had; false when the allocation failed.
 */
static bool
d_internal_alloc_facts(
    char** _facts
)
{
    *_facts = (char*)malloc((size_t)D_PARSE_DIAG_DEFAULT_FACTS);

    return (*_facts != NULL);
}

#else

/**
 * @brief Allocates nothing: a build without facts gives a heap sink no facts
 *        arena.
 *
 * @param[out] _facts  receives NULL.
 * @return true.
 */
static bool
d_internal_alloc_facts(
    char** _facts
)
{
    *_facts = NULL;

    return true;
}

#endif  // D_INTERNAL_PARSE_DIAG_FACTS

/*
d_parse_diag_sink_init_heap
  Starts from d_parse_diag_sink_init with no storage, so a failed allocation
leaves an empty sink that still tallies. Zero counts take
D_PARSE_DIAG_DEFAULT_ITEMS and D_PARSE_DIAG_DEFAULT_TEXT; the fact arena,
allocated only where D_INTERNAL_PARSE_DIAG_FACTS is 1, is always
D_PARSE_DIAG_DEFAULT_FACTS bytes. Each allocation that fails frees the ones
before it.
*/
int
d_parse_diag_sink_init_heap(
    struct dj_parse_diag_sink* _sink,
    uint32_t                   _item_count,
    uint32_t                   _text_bytes
)
{
    // nothing to initialize
    if (!_sink)
    {
        return -1;
    }

    d_parse_diag_sink_init(_sink,
                           NULL,
                           0u,
                           NULL,
                           0u);

    const uint32_t items = (_item_count > 0u)
                           ? _item_count
                           : (uint32_t)D_PARSE_DIAG_DEFAULT_ITEMS;
    const uint32_t bytes = (_text_bytes > 0u)
                           ? _text_bytes
                           : (uint32_t)D_PARSE_DIAG_DEFAULT_TEXT;

    size_t record_bytes = 0u;

    // refuse a size that does not fit in a size_t
    if (d_ckd_mul(&record_bytes,
                  (size_t)items,
                  sizeof(struct dj_parse_diagnostic)))
    {
        return -1;
    }

    struct dj_parse_diagnostic* records =
        (struct dj_parse_diagnostic*)malloc(record_bytes);

    // check if the record allocation was successful
    if (!records)
    {
        return -1;
    }

    char* arena = (char*)malloc((size_t)bytes);

    // check if the arena allocation was successful
    if (!arena)
    {
        free(records);

        return -1;
    }

    char* facts = NULL;

    // the facts arena, where the build carries facts
    if (!d_internal_alloc_facts(&facts))
    {
        free(arena);
        free(records);

        return -1;
    }

    _sink->items          = records;
    _sink->capacity       = items;
    _sink->text           = arena;
    _sink->text_capacity  = bytes;
    _sink->facts          = facts;
    _sink->facts_capacity = (facts != NULL)
                            ? (uint32_t)D_PARSE_DIAG_DEFAULT_FACTS
                            : 0u;
    _sink->flags          = (uint8_t)( D_PARSE_DIAG_SINK_OWNS_ITEMS |
                                       D_PARSE_DIAG_SINK_OWNS_TEXT  |
                                       ( (facts != NULL)
                                         ? D_PARSE_DIAG_SINK_OWNS_FACTS
                                         : 0u ) );

    return 0;
}

#endif  // D_INTERNAL_PARSE_DIAG_HEAP

/*
d_parse_diag_sink_hook
  Stores the callback and its context as given. The report path tests the
callback for NULL before each call, so passing NULL switches it off.
*/
void
d_parse_diag_sink_hook(
    struct dj_parse_diag_sink* _sink,
    dj_parse_diag_hook         _hook,
    void*                      _ctx
)
{
    // nothing to install the hook in
    if (!_sink)
    {
        return;
    }

    _sink->hook     = _hook;
    _sink->hook_ctx = _ctx;

    return;
}

/*
d_parse_diag_sink_facts
  Call it before the first diagnostic: facts stored in the arena it replaces are
no longer readable. A sink keeps no facts, where its build or its run carries
none, whatever room it has.
*/
void
d_parse_diag_sink_facts(
    struct dj_parse_diag_sink* _sink,
    char*                      _facts,
    uint32_t                   _facts_bytes
)
{
    // nothing to set
    if (!_sink)
    {
        return;
    }

#if (D_INTERNAL_PARSE_DIAG_HEAP == 1)
    // free only what this sink allocated
    if ( (_sink->facts != NULL) &&
         ((_sink->flags & D_PARSE_DIAG_SINK_OWNS_FACTS) != 0u) )
    {
        free(_sink->facts);
    }
#endif  // D_INTERNAL_PARSE_DIAG_HEAP

    _sink->facts          = _facts;
    _sink->facts_used     = 0u;
    _sink->facts_capacity = (_facts != NULL) ? _facts_bytes : 0u;
    _sink->flags          = (uint8_t)(_sink->flags &
                                      ~D_PARSE_DIAG_SINK_OWNS_FACTS);

    return;
}

/*
d_parse_diag_sink_carry
  Masks the request with what the build compiled in, so a sink never claims a
part that is not there. The masked value is returned even for a NULL sink, which
lets a caller ask the build what it has.
*/
uint8_t
d_parse_diag_sink_carry(
    struct dj_parse_diag_sink* _sink,
    uint8_t                    _carry
)
{
    const uint8_t carry = (uint8_t)(_carry & d_internal_parse_diag_built());

    // a sink takes the masked request; the build's answer comes back either way
    if (_sink)
    {
        _sink->carry = carry;
    }

    return carry;
}

/*
d_parse_diag_sink_stream
  The context and the flags are kept only with a hook, so clearing the hook
clears both. The flags are cut to TEXT and FACTS, and the return is those masked
again by what the sink carries: what the hook will actually be given.
*/
uint8_t
d_parse_diag_sink_stream(
    struct dj_parse_diag_sink* _sink,
    dj_parse_diag_stream_fn    _stream,
    void*                      _ctx,
    uint8_t                    _flags
)
{
    // nothing to install the hook in
    if (!_sink)
    {
        return 0u;
    }

    _sink->stream       = _stream;
    _sink->stream_ctx   = (_stream != NULL) ? _ctx : NULL;
    _sink->stream_flags = (_stream != NULL)
                          ? (uint8_t)(_flags & (D_PARSE_DIAG_STREAM_TEXT |
                                                D_PARSE_DIAG_STREAM_FACTS))
                          : 0u;

    return (uint8_t)(_sink->stream_flags & _sink->carry);
}

/*
d_parse_diag_sink_filter
  Filtered diagnostics are neither stored nor tallied, so raising the filter
above ERROR would make d_parse_diag_failed lie; the value is clamped to keep
that impossible.
*/
void
d_parse_diag_sink_filter(
    struct dj_parse_diag_sink* _sink,
    int                        _minimum
)
{
    // nothing to set
    if (!_sink)
    {
        return;
    }

    int level = _minimum;

    // clamp below, so a negative value cannot disable the enum ordering
    if (level < (int)D_PARSE_SEVERITY_NOTE)
    {
        level = (int)D_PARSE_SEVERITY_NOTE;
    }

    // clamp above, so errors and fatals are always accepted and always counted
    if (level > (int)D_PARSE_SEVERITY_ERROR)
    {
        level = (int)D_PARSE_SEVERITY_ERROR;
    }

    _sink->min_severity = (uint8_t)level;

    return;
}

/*
d_parse_diag_sink_reset
  Zeroes the count, the two arena cursors, the drop counter and the tally, and
clears only the TRUNCATED flag, so the ownership flags and every setting
survive.
*/
void
d_parse_diag_sink_reset(
    struct dj_parse_diag_sink* _sink
)
{
    // nothing to reset
    if (!_sink)
    {
        return;
    }

    _sink->count      = 0u;
    _sink->text_used  = 0u;
    _sink->facts_used = 0u;
    _sink->dropped    = 0u;
    _sink->flags      = (uint8_t)(_sink->flags & ~D_PARSE_DIAG_SINK_TRUNCATED);

    memset(_sink->tally,
           0,
           sizeof(_sink->tally));

    return;
}

/*
d_parse_diag_sink_release
  Safe on a zeroed sink, on one over caller storage, and on one already
released.
*/
void
d_parse_diag_sink_release(
    struct dj_parse_diag_sink* _sink
)
{
    // nothing to release
    if (!_sink)
    {
        return;
    }

#if (D_INTERNAL_PARSE_DIAG_HEAP == 1)
    // free only what this sink allocated; caller storage is never touched
    if ( (_sink->items != NULL) &&
         ((_sink->flags & D_PARSE_DIAG_SINK_OWNS_ITEMS) != 0u) )
    {
        free(_sink->items);
    }

    // free only the text the sink allocated
    if ( (_sink->text != NULL) &&
         ((_sink->flags & D_PARSE_DIAG_SINK_OWNS_TEXT) != 0u) )
    {
        free(_sink->text);
    }

    // free only the facts the sink allocated
    if ( (_sink->facts != NULL) &&
         ((_sink->flags & D_PARSE_DIAG_SINK_OWNS_FACTS) != 0u) )
    {
        free(_sink->facts);
    }
#endif  // D_INTERNAL_PARSE_DIAG_HEAP

    memset(_sink,
           0,
           sizeof(*_sink));

    return;
}

/**
 * @brief Accepts one report: tallies it, stores it with its text and facts
 *        where there is room, and hands the record to the per-record hook.
 *
 * @param[in,out] _sink    the sink.
 * @param[in]     _report  the report, its severity checked.
 * @param[in]     _note    whether it continues the one before it.
 * @param[out]    _record  receives the record as the sink made it.
 */
static void
d_internal_accept(
    struct dj_parse_diag_sink*         _sink,
    const struct dj_parse_diag_report* _report,
    bool                               _note,
    struct dj_parse_diagnostic*        _record
)
{
    uint16_t stored = 0u;

    _sink->tally[_report->severity]++;

    memset(_record,
           0,
           sizeof(*_record));

    _record->severity = _report->severity;
    _record->flags    = (uint8_t)( _report->flags |
                                   ( (_note)
                                     ? D_PARSE_DIAG_FLAG_CONTINUATION
                                     : 0u ) );
    _record->domain   = _report->domain;
    _record->code     = _report->code;
    _record->span     = _report->span;
    _record->message  = D_PARSE_DIAG_NO_MESSAGE;
    _record->facts    = D_PARSE_DIAG_NO_FACTS;

    // store the text and the facts first, so the hooks see a resolvable
    // record
    if (_sink->count < _sink->capacity)
    {
        _record->message    = d_internal_store_text(_sink,
                                                    _report);
        _record->facts      = d_internal_store_facts(_sink,
                                                     _report,
                                                     &stored);
        _record->fact_count = stored;

        _sink->items[_sink->count] = *_record;
        _sink->count++;
    }
    else
    {
        _sink->dropped++;
        _sink->flags |= D_PARSE_DIAG_SINK_TRUNCATED;
    }

    // to the per-record hook whether or not there was room to store it
    if (_sink->hook)
    {
        _sink->hook(_sink->hook_ctx,
                    _sink,
                    _record);
    }

    return;
}

/**
 * @brief Fills a streaming hook's event for one record: its text and its facts
 *        as the hook asked, of what the sink's diagnostics carry.
 *
 * @param[in]     _sink     the sink.
 * @param[in]     _report   the report the record was made from.
 * @param[in]     _record   the record, kept for the hook's call.
 * @param[out]    _event    the event to fill.
 * @param[in,out] _written  the stack's room for text written for the hook.
 * @param[in,out] _used     how much of it is used; advanced past what is
 *                          written here.
 */
static void
d_internal_event(
    const struct dj_parse_diag_sink*   _sink,
    const struct dj_parse_diag_report* _report,
    const struct dj_parse_diagnostic*  _record,
    struct dj_parse_diag_event*        _event,
    char*                              _written,
    size_t*                            _used
)
{
    const uint8_t wanted = (uint8_t)(_sink->stream_flags & _sink->carry);

    memset(_event,
           0,
           sizeof(*_event));
    _event->record  = _record;
    _event->pattern = _report->pattern;

    // the words, where the sink carries text
    if ((_sink->carry & D_PARSE_DIAG_CARRY_TEXT) != 0u)
    {
        // a diagnostic with no template has only its own words
        if (!_report->pattern)
        {
            // words of its own are all it says
            _event->text      = _report->message;
            _event->text_size = (_report->message)
                                ? strlen(_report->message)
                                : 0u;
        }
        else if ((wanted & D_PARSE_DIAG_STREAM_TEXT) != 0u)
        {
            // the stored message, where there is one
            if (_record->message != D_PARSE_DIAG_NO_MESSAGE)
            {
                _event->text      = _sink->text + _record->message;
                _event->text_size = strlen(_event->text);
            }
#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)
            else if (*_used < (size_t)D_PARSE_DIAG_MESSAGE_MAX)
            {
                const size_t room   = (size_t)D_PARSE_DIAG_MESSAGE_MAX -
                                      *_used;
                const size_t length = d_parse_diag_write(_report->pattern,
                                                         _report->facts,
                                                         _report->fact_count,
                                                         _written + *_used,
                                                         room);

                _event->text      = _written + *_used;
                _event->text_size = (length < room) ? length : room - 1u;
                *_used           += _event->text_size + 1u;
            }
#else
            (void)_written;
            (void)_used;
#endif  // D_INTERNAL_PARSE_DIAG_TEXT
        }
    }

    // the facts, where the hook asked for them and there are some
    if ( ((wanted & D_PARSE_DIAG_STREAM_FACTS) != 0u)  &&
         (_report->facts)                              &&
         (_report->fact_count > 0u) )
    {
        _event->facts      = _report->facts;
        _event->fact_count = (uint32_t)_report->fact_count;
    }

    return;
}

/*
d_parse_diag_report
  Acceptance and storage are separate outcomes. A sink that is full still
tallies, so a caller's later d_parse_diag_failed stays correct; the record is
counted in `dropped` and the sink is marked truncated.
  Text is written from a report's pattern only where it is stored, or where the
streaming hook asked for it; for the hook, a text the sink does not store is
written on the stack, in D_PARSE_DIAG_MESSAGE_MAX bytes for a diagnostic and its
notes together.
*/
int
d_parse_diag_report(
    struct dj_parse_diag_sink*         _sink,
    const struct dj_parse_diag_report* _reports,
    uint32_t                           _count
)
{
    // reject a missing sink, no reports, or a severity outside the enum
    if ( (!_sink)        ||
         (!_reports)     ||
         (_count == 0u)  ||
         (_reports[0].severity >= (uint8_t)D_PARSE_SEVERITY_COUNT) )
    {
        return -1;
    }

    // apply the sink's filter before anything is counted
    if (_reports[0].severity < _sink->min_severity)
    {
        return -1;
    }

    struct dj_parse_diagnostic records[1u + D_PARSE_DIAG_NOTES_MAX] = {0};
    struct dj_parse_diag_event events[1u + D_PARSE_DIAG_NOTES_MAX] = {0};
    char                       written[D_PARSE_DIAG_MESSAGE_MAX] = {0};
    size_t                     used     = 0u;
    uint32_t                   streamed = 0u;

    // accept each report in turn, the diagnostic, then its notes
    for (uint32_t i = 0u; i < _count; ++i)
    {
        struct dj_parse_diagnostic record = {0};

        // a note passes the same filter its diagnostic did
        if ( (_reports[i].severity >= (uint8_t)D_PARSE_SEVERITY_COUNT) ||
             (_reports[i].severity < _sink->min_severity) )
        {
            continue;
        }

        d_internal_accept(_sink,
                          &_reports[i],
                          (i > 0u),
                          &record);

        // kept for the streaming hook, with what it asked for
        if ( (_sink->stream) &&
             (streamed < 1u + D_PARSE_DIAG_NOTES_MAX) )
        {
            records[streamed] = record;
            d_internal_event(_sink,
                             &_reports[i],
                             &records[streamed],
                             &events[streamed],
                             written,
                             &used);
            ++streamed;
        }
    }

    // the diagnostic, with its notes, after every per-record call
    if ( (_sink->stream) &&
         (streamed > 0u) )
    {
        events[0].note_count = streamed - 1u;
        events[0].notes      = (streamed > 1u) ? &events[1] : NULL;

        _sink->stream(_sink->stream_ctx,
                      _sink,
                      &events[0]);
    }

    return 0;
}

/*
d_parse_diag_emit_flagged
  Rejects a severity outside the enum, then fills a zeroed dj_parse_diag_report
and hands it to d_parse_diag_report as a report of one, with no notes.
*/
int
d_parse_diag_emit_flagged(
    struct dj_parse_diag_sink* _sink,
    int                        _severity,
    uint16_t                   _domain,
    uint16_t                   _code,
    uint8_t                    _flags,
    struct dj_parse_span       _span,
    const char*                _message
)
{
    // reject a severity outside the enum before it is narrowed
    if ( (_severity < 0) ||
         (_severity >= (int)D_PARSE_SEVERITY_COUNT) )
    {
        return -1;
    }

    struct dj_parse_diag_report report = {0};

    memset(&report,
           0,
           sizeof(report));

    report.severity = (uint8_t)_severity;
    report.flags    = _flags;
    report.domain   = _domain;
    report.code     = _code;
    report.span     = _span;
    report.message  = _message;

    return d_parse_diag_report(_sink,
                               &report,
                               1u);
}

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

// D_INTERNAL_DIAG_PATTERN_ROW
//   macro: a row's template, as a case of the switch over its code, so that two
// rows of one number do not compile.
#define D_INTERNAL_DIAG_PATTERN_ROW(_module, _number, _name, _class, _grade,  \
                                    _template, _facts)                        \
    case (_number): return (_template);

/*
d_parse_diag_core_pattern
  The table itself, as a switch.
*/
const char*
d_parse_diag_core_pattern(
    uint16_t _code
)
{
    switch (_code)
    {
        D_PARSE_CORE_CODES(D_INTERNAL_DIAG_PATTERN_ROW,
                           d_internal_m)
        default:
            return NULL;
    }
}

#else

/*
d_parse_diag_core_pattern
  No text is carried, so no template is kept.
*/
const char*
d_parse_diag_core_pattern(
    uint16_t _code
)
{
    (void)_code;

    return NULL;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT

/*
d_parse_diag_emit_core
  Rejects a severity outside the enum, then fills a zeroed dj_parse_diag_report
with the code's own template and hands it to d_parse_diag_report as a report of
one, with no notes.
*/
int
d_parse_diag_emit_core(
    struct dj_parse_diag_sink*       _sink,
    int                              _severity,
    uint16_t                         _domain,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count
)
{
    // reject a severity outside the enum before it is narrowed
    if ( (_severity < 0) ||
         (_severity >= (int)D_PARSE_SEVERITY_COUNT) )
    {
        return -1;
    }

    struct dj_parse_diag_report report = {0};

    memset(&report,
           0,
           sizeof(report));

    report.severity   = (uint8_t)_severity;
    report.domain     = _domain;
    report.code       = _code;
    report.fact_count = _fact_count;
    report.span       = _span;
    report.pattern    = d_parse_diag_core_pattern(_code);
    report.facts      = _facts;

    return d_parse_diag_report(_sink,
                               &report,
                               1u);
}

/*
d_parse_diag_emit
  d_parse_diag_emit_flagged with no flags.
*/
int
d_parse_diag_emit(
    struct dj_parse_diag_sink* _sink,
    int                        _severity,
    uint16_t                   _domain,
    uint16_t                   _code,
    struct dj_parse_span       _span,
    const char*                _message
)
{
    return d_parse_diag_emit_flagged(_sink,
                                     _severity,
                                     _domain,
                                     _code,
                                     0u,
                                     _span,
                                     _message);
}

#if (D_INTERNAL_PARSE_DIAG_FORMAT == 1)

/*
d_parse_diag_emitf
  Formatting happens on the stack into a D_PARSE_DIAG_MESSAGE_MAX buffer; a
longer message is truncated there, which is the one place truncation is
preferred to loss because the caller asked for interpolation.
*/
int
d_parse_diag_emitf(
    struct dj_parse_diag_sink* _sink,
    int                        _severity,
    uint16_t                   _domain,
    uint16_t                   _code,
    struct dj_parse_span       _span,
    const char*                _format,
    ...
)
{
    // a formatted call with no format is just an unformatted one, and so is
    // any where no text is carried
    if ( (!_format) ||
         (D_INTERNAL_PARSE_DIAG_TEXT == 0) )
    {
        return d_parse_diag_emit(_sink,
                                 _severity,
                                 _domain,
                                 _code,
                                 _span,
                                 NULL);
    }

    char buffer[D_PARSE_DIAG_MESSAGE_MAX] = {0};

    va_list args;

    va_start(args,
             _format);
    (void)vsnprintf(buffer,
                    sizeof(buffer),
                    _format,
                    args);
    va_end(args);

    buffer[sizeof(buffer) - 1u] = '\0';

    return d_parse_diag_emit(_sink,
                             _severity,
                             _domain,
                             _code,
                             _span,
                             buffer);
}

#endif  // D_INTERNAL_PARSE_DIAG_FORMAT

/*
d_parse_diag_find
  A condition is its domain AND its code: codes are numbered from zero within
each domain, so the same code in two domains is two different conditions, and
matching on the code alone would find the wrong one. Only stored records are
searched; a diagnostic dropped by a full sink is still tallied but cannot be
found, which is the same distinction d_parse_diag_truncated reports.
*/
int32_t
d_parse_diag_find(
    const struct dj_parse_diag_sink* _sink,
    uint16_t                         _domain,
    uint16_t                         _code,
    uint32_t                         _from
)
{
    // nothing to search
    if ( (!_sink) ||
         (!_sink->items) )
    {
        return -1;
    }

    // compare the pair, never the code alone
    for (uint32_t index = _from; index < _sink->count; index++)
    {
        // the first stored record of the domain and code
        if ( (_sink->items[index].domain == _domain) &&
             (_sink->items[index].code == _code)     )
        {
            return (int32_t)index;
        }
    }

    return -1;
}

/*
d_parse_diag_fact_at
  Every arena offset taken from the entry is checked against facts_used before
use, and the entry's own end through d_ckd_add, so a damaged or foreign record
reads as no fact rather than out of bounds. The entry is copied out with memcpy,
so the arena needs no alignment.
*/
int
d_parse_diag_fact_at(
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag,
    uint32_t                          _index,
    struct dj_parse_diag_fact*        _out
)
{
    const size_t stride = sizeof(struct dj_parse_diag_fact_entry);
    size_t       end    = 0u;

    // reject what the record does not hold, or an offset past the arena's use
    if ( (!_sink)                                     ||
         (!_diag)                                     ||
         (!_sink->facts)                              ||
         (_diag->facts == D_PARSE_DIAG_NO_FACTS)      ||
         (_index >= (uint32_t)_diag->fact_count)      ||
         (d_ckd_add(&end,
                    (size_t)_diag->facts,
                    ((size_t)_index + 1u) * stride))  ||
         (end > (size_t)_sink->facts_used) )
    {
        return 0;
    }

    struct dj_parse_diag_fact_entry entry = {0};

    memcpy(&entry,
           _sink->facts + _diag->facts + (size_t)_index * stride,
           stride);

    // an entry whose offsets fall outside the arena reads as no fact
    if ( (entry.name >= _sink->facts_used) ||
         ( (entry.kind == (uint8_t)D_PARSE_DIAG_FACT_TEXT) &&
           ( (entry.value > _sink->facts_used) ||
             (entry.extra > _sink->facts_used - entry.value) ) ) )
    {
        return 0;
    }

    // the fact, where the caller asked for it
    if (_out)
    {
        memset(_out,
               0,
               sizeof(*_out));
        _out->name     = _sink->facts + entry.name;
        _out->kind     = entry.kind;
        _out->negative = entry.negative;

        // each kind's value: its text, its number, or its flag
        switch (entry.kind)
        {
            case D_PARSE_DIAG_FACT_TEXT:
                _out->text = _sink->facts + entry.value;
                _out->size = entry.extra;
                break;
            case D_PARSE_DIAG_FACT_INTEGER:
                _out->low  = entry.value;
                _out->high = entry.extra;
                break;
            case D_PARSE_DIAG_FACT_FLAG:
                _out->low  = entry.value;
                break;
            default:
                break;
        }
    }

    return 1;
}

/*
d_parse_diag_fact_find
  A linear walk through d_parse_diag_fact_at comparing names with strcmp; the
first match wins.
*/
int32_t
d_parse_diag_fact_find(
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag,
    const char*                       _name,
    struct dj_parse_diag_fact*        _out
)
{
    // refuse a missing name or record
    if ( (!_name) ||
         (!_diag) )
    {
        return -1;
    }

    struct dj_parse_diag_fact fact = {0};

    // look through the record's facts in order
    for (uint32_t i = 0u; i < (uint32_t)_diag->fact_count; ++i)
    {
        // the first fact of the name
        if ( (d_parse_diag_fact_at(_sink,
                                   _diag,
                                   i,
                                   &fact) == 1) &&
             (strcmp(fact.name,
                     _name) == 0) )
        {
            // the fact, where the caller asked for it
            if (_out)
            {
                *_out = fact;
            }

            return (int32_t)i;
        }
    }

    return -1;
}


//==============================================================================
// 4.  TEMPLATES
//==============================================================================

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

// dj_internal_parse_diag_out
//   struct: a buffer written as snprintf writes one: what does not fit is
// counted, and the text always ends in a NUL where there is room for one.
struct dj_internal_parse_diag_out
{
    char*  out;
    size_t size;
    size_t length;
};

/**
 * @brief Writes bytes to a buffer, counting all of them.
 *
 * @param[in,out] _o      the buffer and its count.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _count  how many.
 */
static void
d_internal_parse_diag_put(
    struct dj_internal_parse_diag_out* _o,
    const char*                        _bytes,
    size_t                             _count
)
{
    // copy what fits, keeping the last byte for the terminator
    if ( (_o->size > 0u) &&
         (_o->length < _o->size - 1u) )
    {
        const size_t room = _o->size - 1u - _o->length;
        const size_t n    = (_count < room) ? _count : room;

        // nothing to copy for no bytes
        if (n > 0u)
        {
            memcpy(_o->out + _o->length,
                   _bytes,
                   n);
        }
    }

    _o->length += _count;

    return;
}

/**
 * @brief Writes a fact's value as a template's field does: text as its bytes,
 *        an integer in decimal, a flag as true or false, and nothing for none.
 *
 * @param[in,out] _o     the buffer and its count.
 * @param[in]     _fact  the fact; may be NULL, which writes nothing.
 */
static void
d_internal_parse_diag_put_value(
    struct dj_internal_parse_diag_out* _o,
    const struct dj_parse_diag_fact*   _fact
)
{
    // no fact writes nothing
    if (!_fact)
    {
        return;
    }

    // each kind written its own way
    switch (_fact->kind)
    {
        case D_PARSE_DIAG_FACT_TEXT:
            // a text fact without its text writes nothing
            if (_fact->text)
            {
                d_internal_parse_diag_put(_o,
                                          _fact->text,
                                          (size_t)_fact->size);
            }

            break;
        case D_PARSE_DIAG_FACT_INTEGER:
        {
            // four 16-bit limbs, most significant first, divided by ten
            // until none is left: no 64-bit type needed
            uint32_t limb[4] = {0};
            char     digits[24] = {0};
            size_t   n = 0u;

            limb[0] = _fact->high >> 16;
            limb[1] = _fact->high & 0xFFFFu;
            limb[2] = _fact->low >> 16;
            limb[3] = _fact->low & 0xFFFFu;

            // divide the limbs by ten until nothing is left, a digit at a time
            do
            {
                uint32_t rest = 0u;

                // one long division by ten, most significant limb first
                for (size_t k = 0u; k < 4u; ++k)
                {
                    const uint32_t part = (rest << 16) | limb[k];

                    limb[k] = part / 10u;
                    rest    = part % 10u;
                }

                digits[n++] = (char)('0' + (int)rest);
            }
            while ((limb[0] | limb[1] | limb[2] | limb[3]) != 0u);

            // a minus sign, but never before zero
            if ( (_fact->negative != 0u) &&
                 ((_fact->low | _fact->high) != 0u) )
            {
                d_internal_parse_diag_put(_o,
                                          "-",
                                          1u);
            }

            // the digits, most significant first
            while (n > 0u)
            {
                --n;
                d_internal_parse_diag_put(_o,
                                          &digits[n],
                                          1u);
            }

            break;
        }
        case D_PARSE_DIAG_FACT_FLAG:
            // a flag as true or false
            if (_fact->low != 0u)
            {
                d_internal_parse_diag_put(_o,
                                          "true",
                                          4u);
            }
            else
            {
                d_internal_parse_diag_put(_o,
                                          "false",
                                          5u);
            }

            break;
        default:
            break;
    }

    return;
}

// dj_internal_parse_diag_blocks
//   struct: a template's open blocks as it is written: for each, whether
// what encloses it is shown, whether its fact holds as its test asks, and
// whether its other branch has begun.
struct dj_internal_parse_diag_blocks
{
    bool     shown[D_INTERNAL_PARSE_DIAG_DEPTH + 1u];
    bool     holds[D_INTERNAL_PARSE_DIAG_DEPTH + 1u];
    bool     other[D_INTERNAL_PARSE_DIAG_DEPTH + 1u];
    uint32_t depth;
};

/**
 * @brief Whether text at the blocks' depth is shown: everything enclosing it
 *        is, and it is in the branch its block's test chose.
 *
 * @param[in] _b  the blocks open.
 * @return true when the text is shown, false otherwise.
 */
static bool
d_internal_parse_diag_visible(
    const struct dj_internal_parse_diag_blocks* _b
)
{
    return ( (_b->shown[_b->depth]) &&
             (_b->holds[_b->depth] != _b->other[_b->depth]) );
}

/**
 * @brief Writes one brace construct of a template, or opens, turns or closes a
 *        block by it.
 *
 * @param[in,out] _o           the buffer and its count.
 * @param[in,out] _b           the blocks open, which the construct may open,
 *                             turn or close.
 * @param[in]     _pattern     the template.
 * @param[in]     _at          the offset of the brace.
 * @param[in]     _tag         the construct read there.
 * @param[in]     _facts       the facts given; may be NULL when `_fact_count`
 *                             is 0.
 * @param[in]     _fact_count  how many.
 */
static void
d_internal_parse_diag_construct(
    struct dj_internal_parse_diag_out*       _o,
    struct dj_internal_parse_diag_blocks*    _b,
    const char*                              _pattern,
    size_t                                   _at,
    const struct dj_internal_parse_diag_tag* _tag,
    const struct dj_parse_diag_fact*         _facts,
    uint32_t                                 _fact_count
)
{
    const bool                       visible =
        d_internal_parse_diag_visible(_b);
    const struct dj_parse_diag_fact* fact    =
        (_tag->name)
        ? d_internal_parse_diag_lookup(_facts,
                                       _fact_count,
                                       _tag->name,
                                       _tag->length)
        : NULL;

    // each construct: a brace, a field, a block's open, else, or close
    switch (_tag->kind)
    {
        case '{':
        case '}':
            // an escaped brace, where the text is shown
            if (visible)
            {
                d_internal_parse_diag_put(_o,
                                          (_tag->kind == '{') ? "{" : "}",
                                          1u);
            }

            break;
        case '=':
            // a field's value, where the text is shown
            if (visible)
            {
                d_internal_parse_diag_put_value(_o,
                                                fact);
            }

            break;
        case '?':
        case '^':
            // a block opens while the depth allows; past it, the tag is text
            if (_b->depth < D_INTERNAL_PARSE_DIAG_DEPTH)
            {
                const bool test = d_internal_parse_diag_value_true(fact);

                ++_b->depth;
                _b->shown[_b->depth] = visible;
                _b->holds[_b->depth] = (_tag->kind == '?') ? test : !test;
                _b->other[_b->depth] = false;
            }
            else if (visible)
            {
                d_internal_parse_diag_put(_o,
                                          _pattern + _at,
                                          _tag->end - _at);
            }

            break;
        case ':':
            // an else turns the innermost block around
            if (_b->depth > 0u)
            {
                _b->other[_b->depth] = true;
            }

            break;
        case '/':
            // a close ends the innermost block
            if (_b->depth > 0u)
            {
                --_b->depth;
            }

            break;
        default:
            // an unclosed brace is text
            if (visible)
            {
                d_internal_parse_diag_put(_o,
                                          _pattern + _at,
                                          1u);
            }

            break;
    }

    return;
}

/*
d_parse_diag_write
  The template language's text and blocks, as text/ostream_template.h has them:
text is copied; {name} writes the fact's value; {?name}...{/} is shown where the
fact holds and {^name}...{/} where it does not, {:} starting the other branch,
and a block may be closed as {/name}; {{ and }} are braces. A field's
specification or conversion ({name:spec}, {name!conv}) is not parse's: the field
is written as {name} is, and d_parse_diag_template_check refuses it. A name with
no fact given writes nothing and does not hold. Blocks nest
D_INTERNAL_PARSE_DIAG_DEPTH deep; deeper ones are written as text.
*/
size_t
d_parse_diag_write(
    const char*                      _pattern,
    const struct dj_parse_diag_fact* _facts,
    uint32_t                         _fact_count,
    char*                            _out,
    size_t                           _size
)
{
    struct dj_internal_parse_diag_out    o = {0};
    struct dj_internal_parse_diag_blocks blocks = {0};
    size_t                               at = 0u;

    o.out    = _out;
    o.size   = _size;
    o.length = 0u;

    memset(&blocks,
           0,
           sizeof(blocks));
    blocks.shown[0] = true;
    blocks.holds[0] = true;

    // the text between constructs, and each construct
    while ( (_pattern) &&
            (_pattern[at] != '\0') )
    {
        const size_t run = strcspn(_pattern + at,
                                   "{}");

        // text up to the next brace
        if (run > 0u)
        {
            // only what the open blocks show
            if (d_internal_parse_diag_visible(&blocks))
            {
                d_internal_parse_diag_put(&o,
                                          _pattern + at,
                                          run);
            }

            at += run;

            continue;
        }

        {
            const struct dj_internal_parse_diag_tag tag =
                d_internal_parse_diag_tag_at(_pattern,
                                             at);

            d_internal_parse_diag_construct(&o,
                                            &blocks,
                                            _pattern,
                                            at,
                                            &tag,
                                            _facts,
                                            _fact_count);
            at = tag.end;
        }
    }

    // terminate the text, cut where the room ran out
    if (_size > 0u)
    {
        _out[(o.length < _size) ? o.length : _size - 1u] = '\0';
    }

    return o.length;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT

// dj_internal_parse_diag_check
//   struct: the blocks a template check has open: each one's name, and
// whether its {:} was seen.
struct dj_internal_parse_diag_check
{
    const char* names[D_INTERNAL_PARSE_DIAG_DEPTH + 1u];
    size_t      lengths[D_INTERNAL_PARSE_DIAG_DEPTH + 1u];
    bool        other[D_INTERNAL_PARSE_DIAG_DEPTH + 1u];
    uint32_t    depth;
};

/**
 * @brief Whether one construct of a template is one the log writes, and
 * the blocks open after it.
 *
 * @param[in]     _tag    the construct.
 * @param[in]     _next   the byte after the construct's first brace.
 * @param[in]     _facts  the template's facts, as a code table lists them.
 * @param[in,out] _check  the blocks open before the construct, then after.
 * @retval true   when d_parse_diag_write has the construct.
 * @retval false  when it does not.
 */
static bool
d_internal_parse_diag_check_tag(
    const struct dj_internal_parse_diag_tag* _tag,
    char                                     _next,
    const char*                              _facts,
    struct dj_internal_parse_diag_check*     _check
)
{
    const uint32_t depth = _check->depth;
    bool           ok    = _tag->plain;

    // each construct's own rule
    switch (_tag->kind)
    {
        case '{':
            break;
        case '}':
            // a lone close is no construct
            ok = (_next == '}');
            break;
        case '=':
            ok = ( (ok)                 &&
                   (_tag->length > 0u)  &&
                   (d_internal_parse_diag_listed(_facts,
                                                 _tag->name,
                                                 _tag->length)) );
            break;
        case '?':
        case '^':
            ok = ( (ok)                                   &&
                   (depth < D_INTERNAL_PARSE_DIAG_DEPTH)  &&
                   (_tag->length > 0u)                    &&
                   (d_internal_parse_diag_listed(_facts,
                                                 _tag->name,
                                                 _tag->length)) );

            // the block opens, its {:} not yet seen
            if (ok)
            {
                _check->depth               = depth + 1u;
                _check->names[depth + 1u]   = _tag->name;
                _check->lengths[depth + 1u] = _tag->length;
                _check->other[depth + 1u]   = false;
            }

            break;
        case ':':
            ok = ( (ok)                  &&
                   (_tag->length == 0u)  &&
                   (depth > 0u)          &&
                   (!_check->other[depth]) );

            // one {:} a block
            if (ok)
            {
                _check->other[depth] = true;
            }

            break;
        case '/':
            ok = ( (ok)          &&
                   (depth > 0u)  &&
                   ( (_tag->length == 0u) ||
                     ( (_tag->length == _check->lengths[depth]) &&
                       (strncmp(_tag->name,
                                _check->names[depth],
                                _tag->length) == 0) ) ) );

            // the innermost block closes
            if (ok)
            {
                _check->depth = depth - 1u;
            }

            break;
        default:
            ok = false;
            break;
    }

    return ok;
}

/*
d_parse_diag_template_check
  Skips plain text with strcspn and hands each brace to
d_internal_parse_diag_check_tag, which keeps the open blocks in a
dj_internal_parse_diag_check. The offset of the first tag that fails is
returned; a pattern that ends with a block still open returns its length.
*/
int32_t
d_parse_diag_template_check(
    const char* _pattern,
    const char* _facts
)
{
    // no template is refused at its start
    if (!_pattern)
    {
        return 0;
    }

    struct dj_internal_parse_diag_check check = {0};
    size_t                              at    = 0u;

    // each run of text, skipped, and each construct, checked
    while (_pattern[at] != '\0')
    {
        const size_t run = strcspn(_pattern + at,
                                   "{}");

        // text up to the next brace
        if (run > 0u)
        {
            at += run;

            continue;
        }

        const struct dj_internal_parse_diag_tag tag =
            d_internal_parse_diag_tag_at(_pattern,
                                         at);

        // a construct the log does not write
        if (!d_internal_parse_diag_check_tag(&tag,
                                             _pattern[at + 1u],
                                             _facts,
                                             &check))
        {
            return (int32_t)at;
        }

        at = tag.end;
    }

    return (check.depth == 0u) ? -1 : (int32_t)at;
}


//==============================================================================
// 5.  SETTINGS
//==============================================================================

/*
d_parse_diag_settings_from
  One store into the file-scope reader pointer that d_parse_diag_settings
consults. The store is not synchronised, so it belongs at start-up, before any
parsing.
*/
void
d_parse_diag_settings_from(
    dj_parse_diag_settings_fn _reader
)
{
    dj_internal_parse_diag_reader = _reader;

    return;
}

/*
d_parse_diag_settings
  Seeds each switch from its knob, lets the installed reader change them, then
ANDs each with its knob again, so a reader can turn off what the build has but
never turn on what it lacks.
*/
void
d_parse_diag_settings(
    struct dj_parse_diag_settings* _settings
)
{
    // nothing to fill
    if (!_settings)
    {
        return;
    }

    _settings->text     = (uint8_t)D_INTERNAL_PARSE_DIAG_TEXT;
    _settings->facts    = (uint8_t)D_INTERNAL_PARSE_DIAG_FACTS;
    _settings->log      = (uint8_t)D_INTERNAL_PARSE_LOG;
    _settings->reserved = 0u;

    // the reader's word, where one is installed
    if (dj_internal_parse_diag_reader)
    {
        dj_internal_parse_diag_reader(_settings);
    }

    // a switch reads on only where the build has its facility
    _settings->text  = (uint8_t)( (_settings->text != 0u) &&
                                  (D_INTERNAL_PARSE_DIAG_TEXT == 1) );
    _settings->facts = (uint8_t)( (_settings->facts != 0u) &&
                                  (D_INTERNAL_PARSE_DIAG_FACTS == 1) );
    _settings->log   = (uint8_t)( (_settings->log != 0u) &&
                                  (D_INTERNAL_PARSE_LOG == 1) );

    return;
}


//==============================================================================
// 6.  RENDERING
//==============================================================================

/*
d_parse_severity_name
  A static table indexed by severity; anything out of range gives "?".
*/
const char*
d_parse_severity_name(
    int _severity
)
{
    // a severity outside the enum has no name
    if ( (_severity < 0) ||
         (_severity >= (int)D_PARSE_SEVERITY_COUNT) )
    {
        return "?";
    }

    static const char* const names[D_PARSE_SEVERITY_COUNT] =
    {
        "note", "warning", "error", "fatal"
    };

    return names[_severity];
}

/*
d_parse_diag_format
  The form is `line:column: severity: message [domain/code]`, with the position
omitted when the span carries none. A caller wanting another layout reads the
record's fields directly; this is the default, not the only one.
*/
size_t
d_parse_diag_format(
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag,
    char*                             _out,
    size_t                            _size
)
{
    // no diagnostic, nothing written
    if (!_diag)
    {
        return 0u;
    }

    const char* const severity = d_parse_severity_name((int)_diag->severity);
    const char* const message  = d_parse_diag_message(_sink,
                                                      _diag);

    int written = 0;

    // a span with a resolved line prints a position; one without does not
    if (_diag->span.line > 0u)
    {
        written = snprintf(_out,
                           _size,
                           "%u:%u: %s: %s [%u/%u]",
                           (unsigned)_diag->span.line,
                           (unsigned)_diag->span.column,
                           severity,
                           message,
                           (unsigned)_diag->domain,
                           (unsigned)_diag->code);
    }
    else
    {
        written = snprintf(_out,
                           _size,
                           "%s: %s [%u/%u]",
                           severity,
                           message,
                           (unsigned)_diag->domain,
                           (unsigned)_diag->code);
    }

    return (written < 0) ? 0u : (size_t)written;
}

/*
d_parse_diag_print
  Formats each record into one stack buffer of D_PARSE_DIAG_MESSAGE_MAX bytes,
so a longer line is cut. Continuation records are indented two spaces under the
diagnostic they extend.
*/
void
d_parse_diag_print(
    const struct dj_parse_diag_sink* _sink
)
{
    // nothing to print
    if (!_sink)
    {
        return;
    }

    char line[D_PARSE_DIAG_MESSAGE_MAX] = {0};

    // render every record the sink managed to store
    for (uint32_t index = 0u; index < _sink->count; index++)
    {
        const struct dj_parse_diagnostic* const diag = d_parse_diag_at(_sink,
                                                                       index);

        (void)d_parse_diag_format(_sink,
                                  diag,
                                  line,
                                  sizeof(line));

        printf("%s%s\n",
               ((diag->flags & D_PARSE_DIAG_FLAG_CONTINUATION) != 0u)
               ? "  "
               : "",
               line);
    }

    // say so when the report is incomplete, rather than letting it read as one
    if (_sink->dropped > 0u)
    {
        printf("... and %u more not stored\n",
               (unsigned)_sink->dropped);
    }

    return;
}
