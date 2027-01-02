/*******************************************************************************
* djinterp [desc]                                    desc_core_contracts_tests.c
*
*   desc's core contracts, in DTest's C face. desc_facts.h: a sink set up to
* want everything, or nothing without a machine; wants, by layer, importance
* and a stop; emit, text and their stops; enter and leave, their limit and
* theirs; run and run_text, the machine's end called whenever its begin was.
* desc_machines.h: the text machine's state and its line's path, sixteen
* levels deep; the JSON machine's state, its shape, its bare form, and
* levels past its limit, which stop the sink and leave the JSON whole;
* collecting, its room and what it drops, and replay, which closes each
* level; a put onto a stream; an output's refusals; and d_desc_write's and
* d_desc_write_with's. desc_units.h: the prose's refusals and stop; the
* buffer, its cut and its NUL; facts' refusals and their "type" first; and
* declaring a type, with the options' ranges.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name. Each test checks only
* what the build's knobs built.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_core_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./desc_core_contracts_tests.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcmp, memset, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_facts.h"       // tested
#include "../../../../inc/djinterp/c/desc/desc_machines.h"    // tested
#include "../../../../inc/djinterp/c/desc/desc_options.h"     // the djin
#include "../../../../inc/djinterp/c/desc/desc_units.h"       // tested
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"  // fixed streams
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// 1.1    A recording machine
//------------------------------------------------------------------------------

// dj_tests_dcc_rec
//   struct: what a recording machine saw: its operations, in order, as words;
// how many returned a verdict, and which says stop; the ends; the last fact.
struct dj_tests_dcc_rec
{
    char                log[512];
    size_t              used;
    uint32_t            ops;      // operations that returned a verdict
    uint32_t            stop_at;  // the one that says stop; 0 for none
    uint32_t            ends;
    struct dj_desc_fact last;
};

/**
 * @brief Clears a record, and sets the operation that says stop.
 *
 * @param[out] _rec      the record.
 * @param[in]  _stop_at  the operation, counted from 1, that says stop; 0 for
 *                       none.
 * @return the record, as a machine's context.
 */
static
void*
d_internal_dcc_rec_init(
    struct dj_tests_dcc_rec* _rec,
    uint32_t                 _stop_at
)
{
    memset(_rec,
           0,
           sizeof(*_rec));
    _rec->stop_at = _stop_at;

    return _rec;
}

/**
 * @brief Adds a word to the record's log, and a space after it.
 *
 * @param[in,out] _rec   the record.
 * @param[in]     _text  the word.
 */
static
void
d_internal_dcc_note(
    struct dj_tests_dcc_rec* _rec,
    const char*              _text
)
{
    const size_t size = strlen(_text);

    // what fits, and the space
    if ((_rec->used + size + 2u) < sizeof(_rec->log))
    {
        memcpy(_rec->log + _rec->used,
               _text,
               size);
        _rec->used                += size;
        _rec->log[_rec->used]      = ' ';
        _rec->log[_rec->used + 1u] = '\0';
        ++_rec->used;
    }

    return;
}

/**
 * @brief Adds an operation's word: its letter, a key where it has one, and
 *        its depth, as "F:key@1".
 *
 * @param[in,out] _rec     the record.
 * @param[in]     _letter  the operation's letter.
 * @param[in]     _key     its key, or null.
 * @param[in]     _depth   its depth, 0 to 99.
 */
static
void
d_internal_dcc_note_op(
    struct dj_tests_dcc_rec* _rec,
    char                     _letter,
    const char*              _key,
    uint32_t                 _depth
)
{
    char   word[64] = { 0 };
    size_t at       = 0u;

    word[at++] = _letter;

    // the key, as far as it fits
    if (_key != NULL)
    {
        word[at++] = ':';

        for (size_t index = 0u;
             ( (_key[index] != '\0') &&
               (at < 56u) );
             ++index)
        {
            word[at++] = _key[index];
        }
    }

    word[at++] = '@';

    // the depth's digits
    if (_depth >= 10u)
    {
        word[at++] = (char)('0' + ((_depth / 10u) % 10u));
    }

    word[at] = (char)('0' + (_depth % 10u));
    d_internal_dcc_note(_rec,
                        word);

    return;
}

/**
 * @brief Counts a verdict, and gives the one asked for.
 *
 * @param[in,out] _rec  the record.
 * @return 1 at the operation that says stop; else 0.
 */
static
int
d_internal_dcc_verdict(
    struct dj_tests_dcc_rec* _rec
)
{
    ++_rec->ops;

    return ( (_rec->stop_at != 0u) &&
             (_rec->ops == _rec->stop_at) ) ? 1 : 0;
}

/**
 * @brief The recording machine's begin.
 *
 * @param[in,out] _context  the record.
 * @return the verdict.
 */
static
int
d_internal_dcc_begin(
    void* _context
)
{
    struct dj_tests_dcc_rec* const rec = (struct dj_tests_dcc_rec*)_context;

    d_internal_dcc_note(rec,
                        "B");

    return d_internal_dcc_verdict(rec);
}

/**
 * @brief The recording machine's fact: its key and depth, and the fact kept.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _fact     the fact.
 * @return the verdict.
 */
static
int
d_internal_dcc_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_tests_dcc_rec* const rec = (struct dj_tests_dcc_rec*)_context;

    rec->last = *_fact;
    d_internal_dcc_note_op(rec,
                           'F',
                           _fact->key,
                           _fact->depth);

    return d_internal_dcc_verdict(rec);
}

/**
 * @brief The recording machine's enter: the level's key and depth.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _key      the level's key.
 * @param[in]     _label    its label, unused.
 * @param[in]     _depth    its depth.
 * @return the verdict.
 */
static
int
d_internal_dcc_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    struct dj_tests_dcc_rec* const rec = (struct dj_tests_dcc_rec*)_context;

    (void)_label;
    d_internal_dcc_note_op(rec,
                           'E',
                           _key,
                           _depth);

    return d_internal_dcc_verdict(rec);
}

/**
 * @brief The recording machine's enter_list: the list's key and depth.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _key      the list's key.
 * @param[in]     _label    its label, unused.
 * @param[in]     _depth    its depth.
 * @return the verdict.
 */
static
int
d_internal_dcc_enter_list(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    struct dj_tests_dcc_rec* const rec = (struct dj_tests_dcc_rec*)_context;

    (void)_label;
    d_internal_dcc_note_op(rec,
                           'I',
                           _key,
                           _depth);

    return d_internal_dcc_verdict(rec);
}

/**
 * @brief The recording machine's leave: the depth returned to.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _depth    the depth returned to.
 * @return the verdict.
 */
static
int
d_internal_dcc_leave(
    void*    _context,
    uint32_t _depth
)
{
    struct dj_tests_dcc_rec* const rec = (struct dj_tests_dcc_rec*)_context;

    d_internal_dcc_note_op(rec,
                           'L',
                           NULL,
                           _depth);

    return d_internal_dcc_verdict(rec);
}

/**
 * @brief The recording machine's text: "T" and the words, as given.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _text     the words.
 * @param[in]     _size     their length, at most 40 bytes kept.
 * @return the verdict.
 */
static
int
d_internal_dcc_text(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_tests_dcc_rec* const rec =
        (struct dj_tests_dcc_rec*)_context;
    char                           word[48] = { 0 };

    word[0] = 'T';
    memcpy(word + 1,
           _text,
           (_size < 40u) ? _size : 40u);
    d_internal_dcc_note(rec,
                        word);

    return d_internal_dcc_verdict(rec);
}

/**
 * @brief The recording machine's end, counted.
 *
 * @param[in,out] _context  the record.
 */
static
void
d_internal_dcc_end(
    void* _context
)
{
    struct dj_tests_dcc_rec* const rec = (struct dj_tests_dcc_rec*)_context;

    d_internal_dcc_note(rec,
                        "Z");
    ++rec->ends;

    return;
}

// dj_internal_dcc_machine
//   variable: the recording machine, every operation present.
static const struct dj_desc_machine dj_internal_dcc_machine =
{
    d_internal_dcc_begin,
    d_internal_dcc_fact,
    d_internal_dcc_enter,
    d_internal_dcc_leave,
    d_internal_dcc_text,
    d_internal_dcc_end,
    d_internal_dcc_enter_list
};

// dj_internal_dcc_no_text
//   variable: the recording machine without a text operation, so text
// arrives as a fact, and without a list's, so a list opens as a level.
static const struct dj_desc_machine dj_internal_dcc_no_text =
{
    d_internal_dcc_begin,
    d_internal_dcc_fact,
    d_internal_dcc_enter,
    d_internal_dcc_leave,
    NULL,
    d_internal_dcc_end,
    NULL
};

// dj_internal_dcc_no_ops
//   variable: a machine with no operations at all.
static const struct dj_desc_machine dj_internal_dcc_no_ops =
{
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

// 1.2    Streams
//------------------------------------------------------------------------------

// dj_tests_dcc_out
//   struct: a fixed stream over a buffer, for what a machine writes.
struct dj_tests_dcc_out
{
    char                    text[4096];
    struct dj_ostream       os;
    struct dj_ostream_fixed fixed;
};

/**
 * @brief Opens a fixed stream over the output's buffer, emptied.
 *
 * @param[out] _out  the output.
 * @return its stream.
 */
static
struct dj_ostream*
d_internal_dcc_out_init(
    struct dj_tests_dcc_out* _out
)
{
    memset(_out->text,
           0,
           sizeof(_out->text));
    (void)d_ostream_init_fixed(&_out->os,
                               &_out->fixed,
                               _out->text,
                               sizeof(_out->text),
                               0);

    return &_out->os;
}

/**
 * @brief Closes the output's stream, and gives what it holds as a string.
 *
 * @param[in,out] _out  the output.
 * @return the text written.
 */
static
const char*
d_internal_dcc_out_text(
    struct dj_tests_dcc_out* _out
)
{
    size_t length = 0u;

    (void)d_ostream_close(&_out->os);
    length = d_ostream_fixed_length(&_out->fixed);

    // the text ends where the stream did, or at the buffer's last byte
    _out->text[(length < sizeof(_out->text)) ? length
                                             : (sizeof(_out->text) - 1u)] =
        '\0';

    return _out->text;
}

// 1.3    Describers
//------------------------------------------------------------------------------

/**
 * @brief A fact describer that nests: at each level a fact "k" and a level
 *        "in", as deep as the object says or the sink lets it, then "leaf",
 *        then each level it opened closed.
 *
 * @param[in]     _object  the levels wanted, an unsigned.
 * @param[in,out] _sink    the sink.
 * @return 1 once the sink has stopped; else 0.
 */
static
int
d_internal_dcc_nest(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const unsigned levels  = *(const unsigned*)_object;
    unsigned       entered = 0u;

    // a fact and a level at each depth, while the sink lets one open
    while (entered < levels)
    {
        // a stopped sink ends it
        if (d_desc_emit(_sink,
                        "k",
                        NULL,
                        d_ostream_value_size((size_t)entered),
                        D_DESC_LAYER_STATE,
                        0u,
                        D_DESC_TRUTH_OBSERVED) != 0)
        {
            return 1;
        }

        // no level: the describing stops going down
        if (d_desc_enter(_sink,
                         "in",
                         NULL) == 0)
        {
            break;
        }

        ++entered;
    }

    (void)d_desc_emit(_sink,
                      "leaf",
                      NULL,
                      d_ostream_value_bool(1),
                      D_DESC_LAYER_STATE,
                      0u,
                      D_DESC_TRUTH_OBSERVED);

    // each level opened, closed
    while (entered > 0u)
    {
        d_desc_leave(_sink);
        --entered;
    }

    return (_sink->stopped != 0u) ? 1 : 0;
}

// dj_internal_dcc_calls
//   variable: how many times d_internal_dcc_count has run.
static unsigned dj_internal_dcc_calls;

/**
 * @brief A fact describer that counts its calls, and emits nothing.
 *
 * @param[in]     _object  unused.
 * @param[in,out] _sink    unused.
 * @return 0.
 */
static
int
d_internal_dcc_count(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    (void)_object;
    (void)_sink;
    ++dj_internal_dcc_calls;

    return 0;
}

/**
 * @brief A text describer that puts each of the object's pieces in turn.
 *
 * @param[in]     _object   the pieces, a null-ended array of strings.
 * @param[in]     _put      where the words go.
 * @param[in,out] _context  the put's own state.
 * @return 1 once a put has asked to stop; else 0.
 */
static
int
d_internal_dcc_pieces(
    const void* _object,
    fn_desc_put _put,
    void*       _context
)
{
    const char* const* pieces = (const char* const*)_object;

    // each piece, until a put says stop
    for (size_t index = 0u; pieces[index] != NULL; ++index)
    {
        if (_put(_context,
                 pieces[index],
                 strlen(pieces[index])) != 0)
        {
            return 1;
        }
    }

    return 0;
}

#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_UNITS)    &&                                                 \
      D_DESC_BUILT(NAME, TYPE) )
/**
 * @brief A put that counts its calls and asks to stop at the first.
 *
 * @param[in,out] _context  the count, an unsigned.
 * @param[in]     _text     the words, unused.
 * @param[in]     _size     their length, unused.
 * @return 1.
 */
static
int
d_internal_dcc_put_stop(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    (void)_text;
    (void)_size;
    ++*(unsigned*)_context;

    return 1;
}

#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS && D_DESC_BUILT(NAME, TYPE)

// 1.4    A box
//------------------------------------------------------------------------------

/**
 * @brief Reads the box's one field, its count.
 *
 * @param[in] _object  the box, an unsigned.
 * @param[in] _field   the field's index.
 * @return the count; none for any other field.
 */
static
struct dj_ostream_value
d_internal_dcc_box_read(
    const void* _object,
    uint32_t    _field
)
{
    return (_field == 0u)
               ? d_ostream_value_size((size_t)*(const unsigned*)_object)
               : d_ostream_value_none();
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
// dj_internal_dcc_box_noun
//   variable: the box's noun, its one unit's words.
static const struct dj_desc_op dj_internal_dcc_box_noun[] =
    { D_DESC_T("box"), D_DESC_END };

// dj_internal_dcc_box_units
//   variable: the box's units: its noun, at every ring.
static const struct dj_desc_unit dj_internal_dcc_box_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_dcc_box_noun)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// dj_internal_dcc_box_fields
//   variable: the box's field list: its count.
static const struct dj_desc_field dj_internal_dcc_box_fields[] =
{
    D_DESC_FIELD("count",
                 "items",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_internal_dcc_box
//   variable: the box's description.
static const struct dj_desc_type dj_internal_dcc_box =
{
    "dcc_box",
    "box",
    D_DESC_UNITS_TABLE(dj_internal_dcc_box_units),
    D_DESC_FIELDS_TABLE(dj_internal_dcc_box_fields),
    NULL,
    d_internal_dcc_box_read,
    NULL
};

#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_UNITS)    &&                                                 \
      D_DESC_BUILT(NAME, TYPE) )
// dj_internal_dcc_etui_noun
//   variable: a case's noun, "\u00e9tui", whose first character is two
// bytes.
static const struct dj_desc_op dj_internal_dcc_etui_noun[] =
    { D_DESC_T("\xC3\xA9tui"), D_DESC_END };

// dj_internal_dcc_etui_units
//   variable: the case's units: its noun, at every ring.
static const struct dj_desc_unit dj_internal_dcc_etui_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_dcc_etui_noun)
};

// dj_internal_dcc_etui
//   variable: the case's description: units alone.
static const struct dj_desc_type dj_internal_dcc_etui =
{
    "dcc_etui",
    "\xC3\xA9tui",
    D_DESC_UNITS_TABLE(dj_internal_dcc_etui_units),
    NULL,
    0u,
    NULL,
    NULL,
    NULL
};

// dj_tests_dcc_whole
//   struct: a buffer, and whether a piece put into it began inside a
// character.
struct dj_tests_dcc_whole
{
    struct dj_desc_buffer buffer;
    int                   cut;
};

/**
 * @brief A put into a buffer that notes a piece beginning with a UTF-8
 *        continuation byte: a character cut between two pieces.
 *
 * @param[in,out] _context  a struct dj_tests_dcc_whole.
 * @param[in]     _text     the words.
 * @param[in]     _size     their length.
 * @return what d_desc_put_buffer says.
 */
static
int
d_internal_dcc_put_whole(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_tests_dcc_whole* const whole =
        (struct dj_tests_dcc_whole*)_context;

    // a piece that begins inside a character
    if ( (_size != 0u) &&
         ((((unsigned char)_text[0]) & 0xC0u) == 0x80u) )
    {
        whole->cut = 1;
    }

    return d_desc_put_buffer(&whole->buffer,
                             _text,
                             _size);
}

/**
 * @brief A text describer that says the case, its name ring, with a capital.
 *
 * @param[in]     _object   the case, unused but passed on.
 * @param[in]     _put      where the words go.
 * @param[in,out] _context  the put's own state.
 * @return what d_desc_units_say says.
 */
static
int
d_internal_dcc_say_etui(
    const void* _object,
    fn_desc_put _put,
    void*       _context
)
{
    return d_desc_units_say(&dj_internal_dcc_etui,
                            _object,
                            D_DESC_RING_NAME,
                            D_DESC_LAYERS_ALL,
                            D_DESC_CAPITAL,
                            _put,
                            _context);
}
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS && D_DESC_BUILT(NAME, TYPE)


//==============================================================================
// 2.  SINKS (desc_facts.h)
//==============================================================================

/*
d_tests_dcc_sink
  desc_facts.h 3.2: setting a sink up, and what it wants.
  Tests the following:
  - a sink with a machine wants every layer and importance, eight levels
    deep, at depth 0, not stopped, its reserved field 0
  - a sink with no machine wants nothing
  - wants refuses a layer past the last, an importance past the sink's, a
    layer outside its mask, and anything once stopped
*/
static
void
d_tests_dcc_sink(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dcc_rec rec;
    struct dj_desc_sink     sink;
    int                     every = 1;

    (void)d_test_suite_test(_suite,
                            "setting a sink up");
    (void)d_test_suite_describe(_suite,
                                "sink_init and wants, desc_facts.h 3.2");

    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (sink.machine == &dj_internal_dcc_machine)  &&
                   (sink.context == &rec)                      &&
                   (sink.layers == D_DESC_LAYERS_ALL)          &&
                   (sink.depth == 0u)                          &&
                   (sink.max_depth == 8u)                      &&
                   (sink.importance == 3u)                     &&
                   (sink.stopped == 0u)                        &&
                   (sink.reserved == 0u) ));

    // every layer and importance wanted
    for (uint32_t layer = 0u; layer < (uint32_t)D_DESC_LAYER_COUNT; ++layer)
    {
        for (uint32_t importance = 0u; importance <= 3u; ++importance)
        {
            every = ( (every != 0) &&
                      (d_desc_wants(&sink,
                                    layer,
                                    importance) == 1) ) ? 1 : 0;
        }
    }

    D_TEST_CHECK(_suite,
                 every == 1);
    D_TEST_CHECK(_suite,
                 ( (d_desc_wants(&sink,
                                 (uint32_t)D_DESC_LAYER_COUNT,
                                 0u) == 0) &&
                   (d_desc_wants(&sink,
                                 0u,
                                 4u) == 0) ));

    // a narrower importance, and a narrower mask
    sink.importance = 1u;
    sink.layers     = D_DESC_LAYERS_ALL &
                      ~((uint32_t)1u << (uint32_t)D_DESC_LAYER_COST);
    D_TEST_CHECK(_suite,
                 ( (d_desc_wants(&sink,
                                 (uint32_t)D_DESC_LAYER_STATE,
                                 1u) == 1)  &&
                   (d_desc_wants(&sink,
                                 (uint32_t)D_DESC_LAYER_STATE,
                                 2u) == 0)  &&
                   (d_desc_wants(&sink,
                                 (uint32_t)D_DESC_LAYER_COST,
                                 0u) == 0) ));

    // nothing, once stopped
    sink.stopped = 1u;
    D_TEST_CHECK(_suite,
                 d_desc_wants(&sink,
                              (uint32_t)D_DESC_LAYER_STATE,
                              0u) == 0);

    // no machine: nothing wanted
    d_desc_sink_init(&sink,
                     NULL,
                     NULL);
    D_TEST_CHECK(_suite,
                 ( (sink.machine == NULL)  &&
                   (sink.layers == 0u)     &&
                   (d_desc_wants(&sink,
                                 (uint32_t)D_DESC_LAYER_IDENTITY,
                                 0u) == 0) ));

    return;
}

/*
d_tests_dcc_emit
  desc_facts.h 3.3: emitting a fact, and words.
  Tests the following:
  - emit gives a wanted fact to the machine, every field as given, at the
    sink's depth, and returns 0
  - an unwanted fact never reaches the machine, and returns 0
  - a machine with no fact operation drops it, and emit returns 0
  - a machine that says stop stops the sink: 1, then 1 without a call
  - text goes to a text operation, not as a fact; without one, as one fact,
    "text", the intent layer's headline; unwanted, to neither
  - a text operation that says stop stops the sink
*/
static
void
d_tests_dcc_emit(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dcc_rec rec;
    struct dj_desc_sink     sink;
    uint32_t                ops = 0u;

    (void)d_test_suite_test(_suite,
                            "emitting");
    (void)d_test_suite_describe(_suite,
                                "emit and text, desc_facts.h 3.3");

    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    sink.depth = 2u;
    D_TEST_CHECK(_suite,
                 d_desc_emit(&sink,
                             "count",
                             "items",
                             d_ostream_value_size(7u),
                             (uint32_t)D_DESC_LAYER_STATE,
                             2u,
                             (uint32_t)D_DESC_TRUTH_BUILD) == 0);
    D_TEST_CHECK(_suite,
                 ( (rec.ops == 1u)                                   &&
                   (strcmp(rec.last.key, "count") == 0)              &&
                   (strcmp(rec.last.label, "items") == 0)            &&
                   (rec.last.value.kind ==
                    (int32_t)D_OSTREAM_VALUE_INTEGER)                &&
                   (rec.last.value.low == 7u)                        &&
                   (rec.last.depth == 2u)                            &&
                   (rec.last.layer == (uint16_t)D_DESC_LAYER_STATE)  &&
                   (rec.last.importance == 2u)                       &&
                   (rec.last.truth == (uint8_t)D_DESC_TRUTH_BUILD) ));

    // unwanted: never reaches the machine
    sink.layers = 0u;
    D_TEST_CHECK(_suite,
                 ( (d_desc_emit(&sink,
                                "count",
                                NULL,
                                d_ostream_value_size(1u),
                                (uint32_t)D_DESC_LAYER_STATE,
                                0u,
                                (uint32_t)D_DESC_TRUTH_OBSERVED) == 0) &&
                   (rec.ops == 1u) ));

    // no fact operation: dropped
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_no_ops,
                     NULL);
    D_TEST_CHECK(_suite,
                 d_desc_emit(&sink,
                             "count",
                             NULL,
                             d_ostream_value_size(1u),
                             (uint32_t)D_DESC_LAYER_STATE,
                             0u,
                             (uint32_t)D_DESC_TRUTH_OBSERVED) == 0);

    // a machine that says stop at its first fact
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             1u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_emit(&sink,
                                "a",
                                NULL,
                                d_ostream_value_bool(1),
                                (uint32_t)D_DESC_LAYER_STATE,
                                0u,
                                (uint32_t)D_DESC_TRUTH_OBSERVED) == 1) &&
                   (sink.stopped == 1u) ));
    ops = rec.ops;
    D_TEST_CHECK(_suite,
                 ( (d_desc_emit(&sink,
                                "b",
                                NULL,
                                d_ostream_value_bool(1),
                                (uint32_t)D_DESC_LAYER_STATE,
                                0u,
                                (uint32_t)D_DESC_TRUTH_OBSERVED) == 1) &&
                   (rec.ops == ops) ));

    // words to a text operation
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_text(&sink,
                                "hi",
                                2u) == 0) &&
                   (strcmp(rec.log, "Thi ") == 0) ));

    // words with no text operation: one fact, "text"
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_no_text,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_text(&sink,
                                "hi there",
                                2u) == 0)                                  &&
                   (strcmp(rec.last.key, "text") == 0)                     &&
                   (rec.last.label == NULL)                                &&
                   (rec.last.value.kind == (int32_t)D_OSTREAM_VALUE_TEXT)  &&
                   (rec.last.value.size == 2u)                             &&
                   (memcmp(rec.last.value.text, "hi", 2u) == 0)            &&
                   (rec.last.layer == (uint16_t)D_DESC_LAYER_INTENT)       &&
                   (rec.last.importance == 0u) ));

    // the intent layer unwanted: to neither
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    sink.layers = D_DESC_LAYERS_ALL &
                  ~((uint32_t)1u << (uint32_t)D_DESC_LAYER_INTENT);
    D_TEST_CHECK(_suite,
                 ( (d_desc_text(&sink,
                                "hi",
                                2u) == 0) &&
                   (rec.ops == 0u) ));

    // a text operation that says stop
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             1u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_text(&sink,
                                "hi",
                                2u) == 1) &&
                   (sink.stopped == 1u) ));

    return;
}

/*
d_tests_dcc_nest
  desc_facts.h 3.3: opening and closing levels.
  Tests the following:
  - enter opens a level, the machine told its key at the depth of the facts
    that name it, and returns 1; leave closes it, the machine told the
    depth returned to
  - enter refuses, with no call, when contents are unwanted and at the
    sink's limit; leave at depth 0 does nothing
  - a machine that says stop on entering stops the sink, and enter returns
    0 with the depth unchanged; on leaving, it stops the sink
*/
static
void
d_tests_dcc_nest(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dcc_rec rec;
    struct dj_desc_sink     sink;

    (void)d_test_suite_test(_suite,
                            "nesting");
    (void)d_test_suite_describe(_suite,
                                "enter and leave, desc_facts.h 3.3");

    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    sink.max_depth = 2u;
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter(&sink,
                                 "a",
                                 "the a") == 1)  &&
                   (d_desc_enter(&sink,
                                 "b",
                                 NULL) == 1)     &&
                   (sink.depth == 2u) ));

    // the limit: refused, with no call
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter(&sink,
                                 "c",
                                 NULL) == 0)  &&
                   (sink.depth == 2u)         &&
                   (sink.stopped == 0u)       &&
                   (rec.ops == 2u) ));

    d_desc_leave(&sink);
    d_desc_leave(&sink);
    D_TEST_CHECK(_suite,
                 ( (sink.depth == 0u) &&
                   (strcmp(rec.log, "E:a@0 E:b@1 L@1 L@0 ") == 0) ));

    // no level open: nothing
    d_desc_leave(&sink);
    D_TEST_CHECK(_suite,
                 ( (sink.depth == 0u) &&
                   (rec.ops == 4u) ));

    // contents unwanted: refused, with no call
    sink.layers = D_DESC_LAYERS_ALL &
                  ~((uint32_t)1u << (uint32_t)D_DESC_LAYER_CONTENTS);
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter(&sink,
                                 "a",
                                 NULL) == 0) &&
                   (rec.ops == 4u) ));

    // a machine that says stop on entering
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             1u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter(&sink,
                                 "a",
                                 NULL) == 0)  &&
                   (sink.depth == 0u)         &&
                   (sink.stopped == 1u) ));

    // a machine that says stop on leaving
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             2u));
    D_TEST_CHECK(_suite,
                 d_desc_enter(&sink,
                              "a",
                              NULL) == 1);
    d_desc_leave(&sink);
    D_TEST_CHECK(_suite,
                 ( (sink.depth == 0u) &&
                   (sink.stopped == 1u) ));

    return;
}

/*
d_tests_dcc_list
  desc_facts.h 3.3: opening a list.
  Tests the following:
  - a list opens with the machine's enter_list, told its key and depth, and
    leave closes it; with enter, where the machine has no enter_list; and
    with no call, where it has neither, or there is no machine
  - it is refused as a level is: contents unwanted, or the sink's limit;
    and a machine that says stop stops the sink
*/
static
void
d_tests_dcc_list(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dcc_rec rec;
    struct dj_desc_sink     sink;

    (void)d_test_suite_test(_suite,
                            "a list");
    (void)d_test_suite_describe(_suite,
                                "enter_list, desc_facts.h 3.3");

    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    sink.max_depth = 2u;
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter_list(&sink,
                                      "a",
                                      "the a") == 1)  &&
                   (d_desc_enter_list(&sink,
                                      "b",
                                      NULL) == 1)     &&
                   (d_desc_enter_list(&sink,
                                      "c",
                                      NULL) == 0)     &&
                   (sink.depth == 2u) ));
    d_desc_leave(&sink);
    d_desc_leave(&sink);
    D_TEST_CHECK(_suite,
                 ( (sink.depth == 0u) &&
                   (strcmp(rec.log, "I:a@0 I:b@1 L@1 L@0 ") == 0) ));

    // contents unwanted: refused, with no call
    sink.layers = D_DESC_LAYERS_ALL &
                  ~((uint32_t)1u << (uint32_t)D_DESC_LAYER_CONTENTS);
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter_list(&sink,
                                      "a",
                                      NULL) == 0) &&
                   (rec.ops == 4u) ));

    // no enter_list: enter
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_no_text,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter_list(&sink,
                                      "a",
                                      NULL) == 1) &&
                   (strcmp(rec.log, "E:a@0 ") == 0) ));

    // neither operation: open, with no call
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_no_ops,
                     NULL);
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter_list(&sink,
                                      "a",
                                      NULL) == 1) &&
                   (sink.depth == 1u) ));

    // a machine that says stop
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             1u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_enter_list(&sink,
                                      "a",
                                      NULL) == 0)  &&
                   (sink.depth == 0u)              &&
                   (sink.stopped == 1u) ));

    return;
}

/*
d_tests_dcc_run
  desc_facts.h 3.4: running a describer.
  Tests the following:
  - run gives the machine its begin, the describer's facts and levels, then
    its end, and returns 0
  - a sink with no machine runs nothing, and returns 0
  - a begin that says stop skips the describer, still ends, and returns 1
  - a describer the machine stops returns 1, and the end is still called
  - run_text gives the words to the text operation, or as a fact without
    one
*/
static
void
d_tests_dcc_run(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dcc_rec rec;
    struct dj_desc_sink     sink;
    unsigned                levels  = 2u;
    const char* const       words[] = { "one", "two", NULL };

    (void)d_test_suite_test(_suite,
                            "running a describer");
    (void)d_test_suite_describe(_suite,
                                "run and run_text, desc_facts.h 3.4");

    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_run(&sink,
                               d_internal_dcc_nest,
                               &levels) == 0) &&
                   (strcmp(rec.log,
                           "B F:k@0 E:in@0 F:k@1 E:in@1 F:leaf@2 L@1 L@0 Z ")
                    == 0) ));

    // no machine: nothing runs
    d_desc_sink_init(&sink,
                     NULL,
                     NULL);
    dj_internal_dcc_calls = 0u;
    D_TEST_CHECK(_suite,
                 ( (d_desc_run(&sink,
                               d_internal_dcc_count,
                               NULL) == 0) &&
                   (dj_internal_dcc_calls == 0u) ));

    // a begin that says stop: no describer, an end
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             1u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_run(&sink,
                               d_internal_dcc_count,
                               NULL) == 1)        &&
                   (dj_internal_dcc_calls == 0u)  &&
                   (rec.ends == 1u) ));

    // the machine stops the describer at its second fact
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             4u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_run(&sink,
                               d_internal_dcc_nest,
                               &levels) == 1) &&
                   (rec.ends == 1u) ));

    // a text describer's words, to the text operation
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_run_text(&sink,
                                    d_internal_dcc_pieces,
                                    words) == 0) &&
                   (strcmp(rec.log, "B Tone Ttwo Z ") == 0) ));

    // and as facts, with no text operation
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_no_text,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_run_text(&sink,
                                    d_internal_dcc_pieces,
                                    words) == 0) &&
                   (strcmp(rec.log, "B F:text@0 F:text@0 Z ") == 0) ));

    // no machine: nothing runs
    d_desc_sink_init(&sink,
                     NULL,
                     NULL);
    D_TEST_CHECK(_suite,
                 d_desc_run_text(&sink,
                                 d_internal_dcc_pieces,
                                 words) == 0);

    return;
}


//==============================================================================
// 3.  MACHINES (desc_machines.h)
//==============================================================================

/*
d_tests_dcc_text_machine
  desc_machines.h 2: the text machine.
  Tests the following:
  - init sets the stream, the preset (the report for any but the line),
    the switches, and an empty path; nothing open, nothing written
  - on one line, a fact deeper than D_DESC_TEXT_PATH_MAX levels carries the
    first sixteen levels' keys
*/
static
void
d_tests_dcc_text_machine(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the text machine");
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)
    struct dj_tests_dcc_out   out;
    struct dj_desc_text_state state;
    struct dj_desc_sink       sink;
    unsigned                  levels = 20u;
    int                       empty  = 1;
    const char*               text   = NULL;
    const char*               leaf   = NULL;
    size_t                    count  = 0u;

    (void)d_test_suite_describe(_suite,
                                "text_init, and the line's path");
    D_TEST_CHECK(_suite,
                 d_desc_text_machine() != NULL);

    d_desc_text_init(&state,
                     d_internal_dcc_out_init(&out),
                     7u,
                     D_DESC_TEXT_SHOW_KEYS);

    // the path, empty
    for (uint32_t level = 0u; level < D_DESC_TEXT_PATH_MAX; ++level)
    {
        empty = ( (empty != 0) &&
                  (state.path[level] == NULL) ) ? 1 : 0;
    }

    D_TEST_CHECK(_suite,
                 ( (state.os == &out.os)                   &&
                   (state.preset == D_DESC_TEXT_REPORT)    &&
                   (state.flags == D_DESC_TEXT_SHOW_KEYS)  &&
                   (state.depth == 0u)                     &&
                   (state.written == 0u)                   &&
                   (state.open == 0u)                      &&
                   (empty == 1) ));
    (void)d_internal_dcc_out_text(&out);

    // twenty levels on one line: the first sixteen keys carried
    d_desc_text_init(&state,
                     d_internal_dcc_out_init(&out),
                     D_DESC_TEXT_LINE,
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_text_machine(),
                     &state);
    sink.max_depth = 32u;
    D_TEST_CHECK(_suite,
                 d_desc_run(&sink,
                            d_internal_dcc_nest,
                            &levels) == 0);
    text = d_internal_dcc_out_text(&out);
    leaf = strstr(text,
                  "leaf=");

    // the in. before the leaf's name, back to the space before it
    while ( (leaf != NULL)        &&
            (leaf >= (text + 3))  &&
            (memcmp(leaf - 3, "in.", 3u) == 0) )
    {
        ++count;
        leaf -= 3;
    }

    D_TEST_CHECK(_suite,
                 count == (size_t)D_DESC_TEXT_PATH_MAX);
#else
    (void)d_test_suite_skip(_suite,
                            "the text machine is not built");
#endif

    return;
}

/*
d_tests_dcc_json_machine
  desc_machines.h 3: the JSON machine.
  Tests the following:
  - init sets the stream and the switches, no shape, no level open, the
    outermost empty, no text open
  - a shape is written first, as "format"; under D_DESC_JSON_BARE neither
    it nor the braces are
  - levels past the machine's limit stop the sink, and the JSON it wrote is
    whole: its braces balance
*/
static
void
d_tests_dcc_json_machine(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the JSON machine");
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)
    struct dj_tests_dcc_out   out;
    struct dj_desc_json_state state;
    struct dj_desc_sink       sink;
    unsigned                  levels  = 1u;
    unsigned                  deep    = 70u;
    long                      balance = 0;
    const char*               text    = NULL;

    (void)d_test_suite_describe(_suite,
                                "json_init, the shape, bare, the limit");
    D_TEST_CHECK(_suite,
                 d_desc_json_machine() != NULL);

    d_desc_json_init(&state,
                     d_internal_dcc_out_init(&out),
                     D_DESC_JSON_PRETTY);
    D_TEST_CHECK(_suite,
                 ( (state.os == &out.os)                &&
                   (state.shape == NULL)                &&
                   (state.flags == D_DESC_JSON_PRETTY)  &&
                   (state.depth == 0u)                  &&
                   (state.empty == 1u)                  &&
                   (state.text == 0u) ));
    (void)d_internal_dcc_out_text(&out);

    // a shape, first
    d_desc_json_init(&state,
                     d_internal_dcc_out_init(&out),
                     0u);
    d_desc_json_shape(&state,
                      "dcc/1.0");
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_run(&sink,
                     d_internal_dcc_nest,
                     &levels);
    D_TEST_CHECK(_suite,
                 strncmp(d_internal_dcc_out_text(&out),
                         "{\"format\":\"dcc/1.0\",\"k\":0,",
                         26u) == 0);

    // bare: neither the shape nor the braces
    d_desc_json_init(&state,
                     d_internal_dcc_out_init(&out),
                     D_DESC_JSON_BARE);
    d_desc_json_shape(&state,
                      "dcc/1.0");
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_run(&sink,
                     d_internal_dcc_nest,
                     &levels);
    D_TEST_CHECK(_suite,
                 strcmp(d_internal_dcc_out_text(&out),
                        "\"k\":0,\"in\":{\"leaf\":true}") == 0);

    // past the limit: the sink stopped, the JSON whole
    d_desc_json_init(&state,
                     d_internal_dcc_out_init(&out),
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    sink.max_depth = 100u;
    D_TEST_CHECK(_suite,
                 d_desc_run(&sink,
                            d_internal_dcc_nest,
                            &deep) == 1);
    text = d_internal_dcc_out_text(&out);

    for (size_t index = 0u; text[index] != '\0'; ++index)
    {
        balance += (text[index] == '{') ? 1
                 : (text[index] == '}') ? -1
                                        : 0;
    }

    D_TEST_CHECK(_suite,
                 ( (balance == 0)    &&
                   (text[0] == '{')  &&
                   (text[strlen(text) - 1u] == '}') ));
#else
    (void)d_test_suite_skip(_suite,
                            "the JSON machine is not built");
#endif

    return;
}

/*
d_tests_dcc_pieces
  desc_machines.h 2-3: a text whose pieces cut its characters.
  Tests the following:
  - the JSON machine and the line write a character cut between two pieces,
    or among three, whole: two bytes cut one and one, four cut one and
    three, three and one, and one, one and two; under
    D_DESC_JSON_UTF8_REFUSE the stream stays well
  - a character the text never finishes is written as it is when the text
    closes: one U+FFFD under D_DESC_JSON_UTF8_REPLACE, a failed stream
    under D_DESC_JSON_UTF8_REFUSE
*/
static
void
d_tests_dcc_pieces(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "pieces that cut characters");
#if ( D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)  &&                             \
      D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)  &&                             \
      (D_CFG_DESC_TEXT) )
    static const char* const two[]   = { "caf", "\xC3", "\xA9!", NULL };
    static const char* const four[]  = { "a\xF0", "\x9F\x98\x80" "b",
                                         "\xF0\x9F\x98", "\x80", NULL };
    static const char* const three[] = { "\xE2", "\x82", "\xAC", NULL };
    static const char* const never[] = { "ab\xE2\x82", NULL };
    struct dj_tests_dcc_out   out;
    struct dj_desc_json_state json;
    struct dj_desc_text_state line;
    struct dj_desc_sink       sink;
    int                       well = 0;

    (void)d_test_suite_describe(_suite,
                                "the JSON machine's and the line's carry");

    // two bytes, cut one and one
    d_desc_json_init(&json,
                     d_internal_dcc_out_init(&out),
                     D_DESC_JSON_UTF8_REFUSE);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &json);
    (void)d_desc_run_text(&sink,
                          d_internal_dcc_pieces,
                          two);
    well = d_ostream_is_ok(&out.os);
    D_TEST_CHECK(_suite,
                 ( (well != 0) &&
                   (strcmp(d_internal_dcc_out_text(&out),
                           "{\"text\":\"caf\xC3\xA9!\"}") == 0) ));

    // four bytes, cut one and three, then three and one
    d_desc_json_init(&json,
                     d_internal_dcc_out_init(&out),
                     D_DESC_JSON_UTF8_REFUSE);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &json);
    (void)d_desc_run_text(&sink,
                          d_internal_dcc_pieces,
                          four);
    well = d_ostream_is_ok(&out.os);
    D_TEST_CHECK(_suite,
                 ( (well != 0) &&
                   (strcmp(d_internal_dcc_out_text(&out),
                           "{\"text\":\"a\xF0\x9F\x98\x80"
                           "b\xF0\x9F\x98\x80\"}") == 0) ));

    // three bytes among three pieces, on one line
    d_desc_text_init(&line,
                     d_internal_dcc_out_init(&out),
                     D_DESC_TEXT_LINE,
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_text_machine(),
                     &line);
    (void)d_desc_run_text(&sink,
                          d_internal_dcc_pieces,
                          three);
    D_TEST_CHECK(_suite,
                 strstr(d_internal_dcc_out_text(&out),
                        "\"\xE2\x82\xAC\"") != NULL);

    // never finished: one replacement, or a refusal
    d_desc_json_init(&json,
                     d_internal_dcc_out_init(&out),
                     D_DESC_JSON_UTF8_REPLACE);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &json);
    (void)d_desc_run_text(&sink,
                          d_internal_dcc_pieces,
                          never);
    D_TEST_CHECK(_suite,
                 strcmp(d_internal_dcc_out_text(&out),
                        "{\"text\":\"ab\xEF\xBF\xBD\"}") == 0);
    d_desc_json_init(&json,
                     d_internal_dcc_out_init(&out),
                     D_DESC_JSON_UTF8_REFUSE);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &json);
    (void)d_desc_run_text(&sink,
                          d_internal_dcc_pieces,
                          never);
    well = d_ostream_is_ok(&out.os);
    (void)d_internal_dcc_out_text(&out);
    D_TEST_CHECK(_suite,
                 well == 0);
#else
    (void)d_test_suite_skip(_suite,
                            "the JSON and text machines' text is not built");
#endif

    return;
}

/*
d_tests_dcc_collect
  desc_machines.h 4: collecting, and replaying.
  Tests the following:
  - init over no items has no room
  - facts and levels are kept in order while there is room; a fact that
    does not fit is counted as dropped, a level that does not is not kept
  - replay gives the items to a machine in order, each level closed where
    the depth falls back and at the end, no begin and no end, and returns 0
  - a machine that says stop ends the replay with 1
  - no state, or no machine, replays nothing
*/
static
void
d_tests_dcc_collect(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "collecting and replaying");
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)
    struct dj_desc_item           items[3];
    struct dj_desc_collect_state  state;
    struct dj_desc_sink           sink;
    struct dj_tests_dcc_rec       rec;
    unsigned                      levels = 3u;

    (void)d_test_suite_describe(_suite,
                                "collect_init, the room, replay");
    D_TEST_CHECK(_suite,
                 d_desc_collect_machine() != NULL);

    d_desc_collect_init(&state,
                        NULL,
                        5u);
    D_TEST_CHECK(_suite,
                 ( (state.capacity == 0u)  &&
                   (state.count == 0u)     &&
                   (state.dropped == 0u) ));

    // three kept: k@0, in@0, k@1; then the level in@1 not kept, and the
    // facts k@2 and leaf@3 dropped
    d_desc_collect_init(&state,
                        items,
                        3u);
    d_desc_sink_init(&sink,
                     d_desc_collect_machine(),
                     &state);
    (void)d_desc_run(&sink,
                     d_internal_dcc_nest,
                     &levels);
    D_TEST_CHECK(_suite,
                 ( (state.count == 3u)                     &&
                   (state.dropped == 2u)                   &&
                   (items[0].kind == D_DESC_ITEM_FACT)     &&
                   (items[1].kind == D_DESC_ITEM_ENTER)    &&
                   (strcmp(items[1].fact.key, "in") == 0)  &&
                   (items[1].fact.value.kind ==
                    (int32_t)D_OSTREAM_VALUE_NONE)         &&
                   (items[2].kind == D_DESC_ITEM_FACT)     &&
                   (items[2].fact.depth == 1u) ));

    // replayed: the level closed at the end; no begin, no end
    D_TEST_CHECK(_suite,
                 ( (d_desc_replay(&state,
                                  &dj_internal_dcc_machine,
                                  d_internal_dcc_rec_init(&rec,
                                                          0u)) == 0)  &&
                   (strcmp(rec.log, "F:k@0 E:in@0 F:k@1 L@0 ") == 0)  &&
                   (rec.ends == 0u) ));

    // a machine that says stop at the level
    D_TEST_CHECK(_suite,
                 d_desc_replay(&state,
                               &dj_internal_dcc_machine,
                               d_internal_dcc_rec_init(&rec,
                                                       2u)) == 1);

    // nothing to replay, or nothing to replay to
    D_TEST_CHECK(_suite,
                 ( (d_desc_replay(NULL,
                                  &dj_internal_dcc_machine,
                                  &rec) == 0) &&
                   (d_desc_replay(&state,
                                  NULL,
                                  &rec) == 0) ));
#else
    (void)d_test_suite_skip(_suite,
                            "the collecting machine is not built");
#endif

    return;
}

/*
d_tests_dcc_output
  desc_machines.h 5.1-5.2: a put onto a stream, and an output.
  Tests the following:
  - put_ostream writes the words and returns 0 while the stream is well; 1
    once it has failed
  - output_init refuses a null output or stream with -1
  - output_init with the text format sets the sink up on the text machine,
    with desc.layers
  - a format with no machine, the collecting one's number or one past the
    formats, is refused with -1, the sink taking nothing
  - output_shape on a text output writes nothing
*/
static
void
d_tests_dcc_output(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dcc_out out;
    struct dj_desc_output   output;
    struct dj_ostream*      os = NULL;

    (void)d_test_suite_test(_suite,
                            "describing to a stream");
    (void)d_test_suite_describe(_suite,
                                "put_ostream, output_init, output_shape");

    os = d_internal_dcc_out_init(&out);
    D_TEST_CHECK(_suite,
                 d_desc_put_ostream(os,
                                    "abc",
                                    3u) == 0);
    (void)d_ostream_fail(os,
                         (int32_t)D_OSTREAM_FAILED,
                         0);
    D_TEST_CHECK(_suite,
                 d_desc_put_ostream(os,
                                    "def",
                                    3u) == 1);
    (void)d_internal_dcc_out_text(&out);
    D_TEST_CHECK(_suite,
                 strncmp(out.text,
                         "abc",
                         3u) == 0);

    // refusals
    os = d_internal_dcc_out_init(&out);
    D_TEST_CHECK(_suite,
                 ( (d_desc_output_init(NULL,
                                       os,
                                       NULL,
                                       D_DESC_FORMAT_TEXT,
                                       0u) == -1) &&
                   (d_desc_output_init(&output,
                                       NULL,
                                       NULL,
                                       D_DESC_FORMAT_TEXT,
                                       0u) == -1) ));

    // a format with no machine: the sink takes nothing
    memset(&output,
           0xA5,
           sizeof(output));
    D_TEST_CHECK(_suite,
                 ( (d_desc_output_init(&output,
                                       os,
                                       NULL,
                                       D_DESC_FORMAT_COLLECT,
                                       0u) == -1)  &&
                   (output.sink.machine == NULL)   &&
                   (output.sink.layers == 0u)      &&
                   (d_desc_output_init(&output,
                                       os,
                                       NULL,
                                       7u,
                                       0u) == -1) ));

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)
    D_TEST_CHECK(_suite,
                 ( (d_desc_output_init(&output,
                                       os,
                                       NULL,
                                       D_DESC_FORMAT_TEXT,
                                       0u) == 0)                   &&
                   (output.sink.machine == d_desc_text_machine())  &&
                   (output.sink.context == &output.as.text)        &&
                   (output.sink.layers == d_desc_option_layers())  &&
                   (output.format == D_DESC_FORMAT_TEXT) ));

    // no shape for text
    d_desc_output_shape(&output,
                        "dcc/1.0");
    D_TEST_CHECK(_suite,
                 out.text[0] == '\0');
#endif
    (void)d_internal_dcc_out_text(&out);

    return;
}

/*
d_tests_dcc_write
  desc_machines.h 5.4: describing as the options say.
  Tests the following:
  - write refuses a null stream, type or object with -1
  - write_with and write_shaped refuse a null stream, or two null
    describers, with -1
  - write_with never chooses a null describer: the other runs
*/
static
void
d_tests_dcc_write(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dcc_out out;
    struct dj_ostream*      os      = NULL;
    unsigned                box     = 3u;
    const char* const       words[] = { "said", NULL };

    (void)d_test_suite_test(_suite,
                            "writing");
    (void)d_test_suite_describe(_suite,
                                "write, write_with, write_shaped refusals");

    os = d_internal_dcc_out_init(&out);
    D_TEST_CHECK(_suite,
                 ( (d_desc_write(NULL,
                                 &dj_internal_dcc_box,
                                 &box,
                                 D_DESC_CHOICE_OPTION) == -1)  &&
                   (d_desc_write(os,
                                 NULL,
                                 &box,
                                 D_DESC_CHOICE_OPTION) == -1)  &&
                   (d_desc_write(os,
                                 &dj_internal_dcc_box,
                                 NULL,
                                 D_DESC_CHOICE_OPTION) == -1) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_write_with(NULL,
                                      NULL,
                                      d_internal_dcc_nest,
                                      NULL,
                                      &box) == -1)  &&
                   (d_desc_write_with(os,
                                      NULL,
                                      NULL,
                                      NULL,
                                      &box) == -1)  &&
                   (d_desc_write_shaped(os,
                                        NULL,
                                        NULL,
                                        NULL,
                                        &box,
                                        "dcc/1.0") == -1) ));
    D_TEST_CHECK(_suite,
                 out.text[0] == '\0');
    (void)d_internal_dcc_out_text(&out);

#if ( D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)  &&                             \
      D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)  &&                             \
      (D_CFG_DESC_TEXT) )
    // no fact describer: the text one runs, whatever desc.form says; its
    // words show on the intent layer (bit 3), where desc.layers holds it
    os = d_internal_dcc_out_init(&out);
    D_TEST_CHECK(_suite,
                 d_desc_write_with(os,
                                   NULL,
                                   NULL,
                                   d_internal_dcc_pieces,
                                   words) == 0);
#if ((D_CFG_DESC_LAYERS >> 3) & 1)
    D_TEST_CHECK(_suite,
                 strstr(d_internal_dcc_out_text(&out),
                        "said") != NULL);
#else
    D_TEST_CHECK(_suite,
                 strstr(d_internal_dcc_out_text(&out),
                        "said") == NULL);
#endif  // (D_CFG_DESC_LAYERS >> 3) & 1
#else
    (void)words;
#endif

    return;
}


//==============================================================================
// 4.  PROSE, THE BUFFER AND FACTS (desc_units.h)
//==============================================================================

/*
d_tests_dcc_units
  desc_units.h 3.1: prose.
  Tests the following:
  - units_say refuses a null type, object or put with -1
  - a put that asks to stop ends the prose with 1, after one call
  - D_DESC_CAPITAL begins the sentence with a capital, and leaves a first
    character past ASCII whole: no piece begins inside a character, and
    the JSON machine, refusing invalid UTF-8, writes it as it is
*/
static
void
d_tests_dcc_units(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "prose");
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_UNITS)    &&                                                 \
      D_DESC_BUILT(NAME, TYPE) )
    char                  text[32];
    struct dj_desc_buffer     buffer;
    struct dj_tests_dcc_whole whole;
    unsigned                  box   = 3u;
    unsigned                  calls = 0u;

    (void)d_test_suite_describe(_suite,
                                "units_say's refusals, stop and capital");
    d_desc_buffer_init(&buffer,
                       text,
                       sizeof(text));
    D_TEST_CHECK(_suite,
                 ( (d_desc_units_say(NULL,
                                     &box,
                                     D_DESC_RING_NAME,
                                     D_DESC_LAYERS_ALL,
                                     0u,
                                     d_desc_put_buffer,
                                     &buffer) == -1)  &&
                   (d_desc_units_say(&dj_internal_dcc_box,
                                     NULL,
                                     D_DESC_RING_NAME,
                                     D_DESC_LAYERS_ALL,
                                     0u,
                                     d_desc_put_buffer,
                                     &buffer) == -1)  &&
                   (d_desc_units_say(&dj_internal_dcc_box,
                                     &box,
                                     D_DESC_RING_NAME,
                                     D_DESC_LAYERS_ALL,
                                     0u,
                                     NULL,
                                     &buffer) == -1) ));

    // a put that says stop at once
    D_TEST_CHECK(_suite,
                 ( (d_desc_units_say(&dj_internal_dcc_box,
                                     &box,
                                     D_DESC_RING_NAME,
                                     D_DESC_LAYERS_ALL,
                                     0u,
                                     d_internal_dcc_put_stop,
                                     &calls) == 1) &&
                   (calls == 1u) ));

    // a capital
    D_TEST_CHECK(_suite,
                 ( (d_desc_units_say(&dj_internal_dcc_box,
                                     &box,
                                     D_DESC_RING_NAME,
                                     D_DESC_LAYERS_ALL,
                                     D_DESC_CAPITAL,
                                     d_desc_put_buffer,
                                     &buffer) == 0) &&
                   (strcmp(text, "Box") == 0) ));

    // a first character past ASCII: whole, in one piece
    whole.cut = 0;
    d_desc_buffer_init(&whole.buffer,
                       text,
                       sizeof(text));
    D_TEST_CHECK(_suite,
                 ( (d_internal_dcc_say_etui(&box,
                                            d_internal_dcc_put_whole,
                                            &whole) == 0)  &&
                   (whole.cut == 0)                        &&
                   (strcmp(text, "\xC3\xA9tui") == 0) ));

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)
    {
        struct dj_tests_dcc_out   out;
        struct dj_desc_json_state state;
        struct dj_desc_sink       sink;
        int                       well = 0;

        // through the JSON machine, refusing invalid UTF-8
        d_desc_json_init(&state,
                         d_internal_dcc_out_init(&out),
                         D_DESC_JSON_UTF8_REFUSE);
        d_desc_sink_init(&sink,
                         d_desc_json_machine(),
                         &state);
        (void)d_desc_run_text(&sink,
                              d_internal_dcc_say_etui,
                              &box);
        well = d_ostream_is_ok(&out.os);
        D_TEST_CHECK(_suite,
                     ( (well != 0) &&
                       (strstr(d_internal_dcc_out_text(&out),
                               "\"\xC3\xA9tui\"") != NULL) ));
    }
#endif
#else
    (void)d_test_suite_skip(_suite,
                            "the name ring's type units are not built");
#endif

    return;
}

/*
d_tests_dcc_buffer
  desc_units.h 3.2: describing into a buffer.
  Tests the following:
  - init over no storage has no room, and writes nothing
  - init over storage leaves an empty text
  - a put that fits appends, keeps the NUL, and returns 0
  - a put that does not fit is cut to the room, the NUL kept, truncated
    set, and returns 1; and every put after it returns 1
  - with no room, a put returns 1 and writes nothing
  - a cut never falls inside a UTF-8 character: it backs off to the
    character's start
*/
static
void
d_tests_dcc_buffer(
    struct dj_test_suite* _suite
)
{
    char                  text[8];
    struct dj_desc_buffer buffer;

    (void)d_test_suite_test(_suite,
                            "the buffer");
    (void)d_test_suite_describe(_suite,
                                "buffer_init and put_buffer");

    d_desc_buffer_init(&buffer,
                       NULL,
                       0u);
    D_TEST_CHECK(_suite,
                 ( (buffer.data == NULL)    &&
                   (buffer.capacity == 0u)  &&
                   (buffer.size == 0u)      &&
                   (buffer.truncated == 0u) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_put_buffer(&buffer,
                                      "ab",
                                      2u) == 1)  &&
                   (buffer.size == 0u)           &&
                   (buffer.truncated == 1u) ));

    memset(text,
           'x',
           sizeof(text));
    d_desc_buffer_init(&buffer,
                       text,
                       sizeof(text));
    D_TEST_CHECK(_suite,
                 text[0] == '\0');

    // what fits
    D_TEST_CHECK(_suite,
                 ( (d_desc_put_buffer(&buffer,
                                      "abc",
                                      3u) == 0)  &&
                   (buffer.size == 3u)           &&
                   (strcmp(text, "abc") == 0) ));

    // what does not: cut to the room, the NUL kept
    D_TEST_CHECK(_suite,
                 ( (d_desc_put_buffer(&buffer,
                                      "defghij",
                                      7u) == 1)  &&
                   (buffer.size == 7u)           &&
                   (buffer.truncated == 1u)      &&
                   (strcmp(text, "abcdefg") == 0) ));

    // and after it, every put
    D_TEST_CHECK(_suite,
                 ( (d_desc_put_buffer(&buffer,
                                      "",
                                      0u) == 1) &&
                   (buffer.size == 7u) ));

    // room for "caf" and half of the e: the cut at the e's start
    d_desc_buffer_init(&buffer,
                       text,
                       5u);
    D_TEST_CHECK(_suite,
                 ( (d_desc_put_buffer(&buffer,
                                      "caf\xC3\xA9",
                                      5u) == 1)  &&
                   (buffer.size == 3u)           &&
                   (strcmp(text, "caf") == 0) ));

    return;
}

/*
d_tests_dcc_facts
  desc_units.h 3.3: facts from a field list.
  Tests the following:
  - facts refuses a null type, object or sink with -1
  - the first fact is "type", the type's noun; each field follows
  - run_facts runs nothing for a sink with no machine, and returns 0
*/
static
void
d_tests_dcc_facts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "facts");
#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
    struct dj_tests_dcc_rec rec;
    struct dj_desc_sink     sink;
    unsigned                box = 3u;

    (void)d_test_suite_describe(_suite,
                                "facts' refusals, \"type\" first, run_facts");
    d_desc_sink_init(&sink,
                     &dj_internal_dcc_machine,
                     d_internal_dcc_rec_init(&rec,
                                             0u));
    D_TEST_CHECK(_suite,
                 ( (d_desc_facts(NULL,
                                 &box,
                                 &sink) == -1)  &&
                   (d_desc_facts(&dj_internal_dcc_box,
                                 NULL,
                                 &sink) == -1)  &&
                   (d_desc_facts(&dj_internal_dcc_box,
                                 &box,
                                 NULL) == -1) ));

    D_TEST_CHECK(_suite,
                 ( (d_desc_facts(&dj_internal_dcc_box,
                                 &box,
                                 &sink) == 0)                     &&
                   (strcmp(rec.log, "F:type@0 F:count@0 ") == 0)  &&
                   (rec.last.value.low == 3u) ));

    // no machine: nothing
    d_desc_sink_init(&sink,
                     NULL,
                     NULL);
    D_TEST_CHECK(_suite,
                 d_desc_run_facts(&sink,
                                  &dj_internal_dcc_box,
                                  &box) == 0);
#else
    (void)d_test_suite_skip(_suite,
                            "facts are not built");
#endif

    return;
}

/*
d_tests_dcc_options
  desc_units.h 4, desc_machines.h 5.3: declaring a type, and the options.
  Tests the following:
  - declare refuses a null type, a null name, and a name that is no
    identifier, with -1; declares an identifier, and again, with 0
  - each option, for no type and for a declared one, is one of its choices
*/
static
void
d_tests_dcc_options(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_type unnamed = dj_internal_dcc_box;
    struct dj_desc_type spaced  = dj_internal_dcc_box;
    struct dj_desc_type digit   = dj_internal_dcc_box;
    int                 within  = 1;

    (void)d_test_suite_test(_suite,
                            "declaring, and the options");
    (void)d_test_suite_describe(_suite,
                                "declare's refusals; each option's range");

    unnamed.name = NULL;
    spaced.name  = "dcc box";
    digit.name   = "9box";

#if D_DESC_OPTIONS_BUILT
    D_TEST_CHECK(_suite,
                 ( (d_desc_declare(NULL) == -1)      &&
                   (d_desc_declare(&unnamed) == -1)  &&
                   (d_desc_declare(&spaced) == -1)   &&
                   (d_desc_declare(&digit) == -1) ));
#else
    (void)unnamed;
    (void)spaced;
    (void)digit;
#endif
    D_TEST_CHECK(_suite,
                 ( (d_desc_declare(&dj_internal_dcc_box) == 0) &&
                   (d_desc_declare(&dj_internal_dcc_box) == 0) ));

    // each option one of its choices, for no type and for the box
    for (int pass = 0; pass < 2; ++pass)
    {
        const struct dj_desc_type* type = (pass == 0) ? NULL
                                                      : &dj_internal_dcc_box;

        within = ( (within != 0)                               &&
                   (d_desc_option_style(type) <= 1u)           &&
                   (d_desc_option_form(type) <= 1u)            &&
                   (d_desc_option_format(type) <= 1u)          &&
                   (d_desc_option_text(type) <= 1u)            &&
                   (d_desc_option_json_integers(type) <= 1u)   &&
                   (d_desc_option_json_nonfinite(type) <= 1u)  &&
                   (d_desc_option_json_utf8(type) <= 2u)       &&
                   (d_desc_option_ring(type) <
                    (uint32_t)D_DESC_RING_COUNT) ) ? 1 : 0;
    }

    D_TEST_CHECK(_suite,
                 ( (within == 1) &&
                   ((d_desc_option_layers() & ~D_DESC_LAYERS_ALL) == 0u) ));

    return;
}

/*
d_tests_desc_core_contracts
  The section: desc's module, the core's block, each part of the three
headers a test.
*/
void
d_tests_desc_core_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "desc");
    (void)d_test_suite_block(_suite,
                             "the core's contracts");

    d_tests_dcc_sink(_suite);
    d_tests_dcc_emit(_suite);
    d_tests_dcc_nest(_suite);
    d_tests_dcc_list(_suite);
    d_tests_dcc_run(_suite);
    d_tests_dcc_text_machine(_suite);
    d_tests_dcc_json_machine(_suite);
    d_tests_dcc_pieces(_suite);
    d_tests_dcc_collect(_suite);
    d_tests_dcc_output(_suite);
    d_tests_dcc_write(_suite);
    d_tests_dcc_units(_suite);
    d_tests_dcc_buffer(_suite);
    d_tests_dcc_facts(_suite);
    d_tests_dcc_options(_suite);

    return;
}
