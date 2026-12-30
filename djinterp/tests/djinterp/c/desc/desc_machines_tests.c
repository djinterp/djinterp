/*******************************************************************************
* djinterp [desc]                                          desc_machines_tests.c
*
*   The suite of desc's machines and of describing to a stream, in DTest's C
* face. A toy type, a box of items, is described to the text machine in both
* presets, to the JSON machine in every switch, through the collecting
* machine and back, and as desc's options choose. Each test checks only what
* the build's knobs built.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_machines_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./desc_tests.h"  // corresponding header

// std
#include <errno.h>   // EILSEQ
#include <locale.h>  // setlocale, LC_NUMERIC
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // printf
#include <string.h>  // strcmp, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_machines.h"      // the machines
#include "../../../../inc/djinterp/c/desc/desc_options.h"       // the djin
#include "../../../../inc/djinterp/c/option/option_env_desc.h"  // frame facts
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"    // fixed streams
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t,
                                                       // INT64_MAX, INT64_MIN


//==============================================================================
// 1.  THE BOX
//==============================================================================

// dj_tests_box
//   struct: the toy type: a name, a ratio, and up to three items.
struct dj_tests_box
{
    const char* name;
    double      ratio;
    size_t      count;
    const char* items[3];
};

/**
 * @brief Reads one of a box's fields: the count, the name, the ratio.
 *
 * @param[in] _object  the box described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the box does not have.
 */
static
struct dj_ostream_value
d_internal_tests_box_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_tests_box* box = (const struct dj_tests_box*)_object;

    // the field, by its number
    switch (_field)
    {
        case 0u:
            return d_ostream_value_size(box->count);
        case 1u:
            return d_ostream_value_text(box->name);
        case 2u:
            return d_ostream_value_real(box->ratio);
        default:
            return d_ostream_value_none();
    }
}

// dj_internal_tests_keys
//   variable: the items' keys, by position, so a level's keys are unique.
static const char* const dj_internal_tests_keys[] = { "0", "1", "2" };

/**
 * @brief A box's contents: its items, one level down, each keyed by its
 *        position.
 *
 * @param[in]     _object  the box described.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_tests_box_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_tests_box* box     = (const struct dj_tests_box*)_object;
    int                        stopped = 0;

    // no level for the items
    if (d_desc_enter(_sink,
                     "items",
                     "items") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each item, until the sink stops
    for (size_t index = 0u;
         ( (index < box->count) &&
           (stopped == 0) );
         ++index)
    {
        stopped = d_desc_emit(_sink,
                              dj_internal_tests_keys[index],
                              NULL,
                              d_ostream_value_text(box->items[index]),
                              D_DESC_LAYER_CONTENTS,
                              0u,
                              D_DESC_TRUTH_OBSERVED);
    }

    d_desc_leave(_sink);

    return stopped;
}

/**
 * @brief A text describer that writes in two pieces, with a quote, a line
 *        break, a tab and two-byte characters, for the escaper.
 *
 * @param[in]     _object   the box described.
 * @param[in]     _put      where the words go.
 * @param[in,out] _context  the put's own state.
 * @return 1 when the put stopped it; else what the last put said.
 */
static
int
d_internal_tests_box_words(
    const void* _object,
    fn_desc_put _put,
    void*       _context
)
{
    (void)_object;

    // a writer that says stop
    if (_put(_context,
             "He said \"hi\"",
             12u) != 0)
    {
        return 1;
    }

    return _put(_context,
                "\n\tthen \xC3\xA9t\xC3\xA9.",
                13u);
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_tests_box_noun[] =
    { D_DESC_T("box"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_tests_box_items[] =
    { D_DESC_F(0u), D_DESC_T(" item"), D_DESC_PL, D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_tests_box_ratio[] =
    { D_DESC_T("Its ratio is "), D_DESC_F(2u), D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_tests_box_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_tests_box_noun),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                0u,
                dj_internal_tests_box_items),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                0u,
                dj_internal_tests_box_ratio),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_tests_box_fields[] =
{
    D_DESC_FIELD("count",
                 "items",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("name",
                 "name",
                 D_DESC_LAYER_IDENTITY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("ratio", "ratio", D_DESC_LAYER_COST, 1u, D_DESC_TRUTH_BUILD)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_desc_type_dj_tests_box
//   constant: the box's description.
static const struct dj_desc_type dj_desc_type_dj_tests_box =
{
    "box",
    "box",
    D_DESC_UNITS_TABLE(dj_internal_tests_box_units),
    D_DESC_FIELDS_TABLE(dj_internal_tests_box_fields),
    NULL,
    d_internal_tests_box_read,
    d_internal_tests_box_contents
};

// D_TESTS_DESC_DEFAULTS
//   constant: 1 when this build's knobs that choose what describe writes are
// their defaults, so its output is the one expected.
#define D_TESTS_DESC_DEFAULTS                                                  \
    ( (D_CFG_DESC_ENABLED)                &&                                   \
      (D_CFG_DESC_UNITS)                  &&                                   \
      (D_CFG_DESC_FACTS)                  &&                                   \
      (D_CFG_DESC_RING_MAX == 3)          &&                                   \
      (D_CFG_DESC_LAYERS_BUILT == 0x1FF)  &&                                   \
      (D_CFG_DESC_LAYERS == 0x1FF)        &&                                   \
      (D_CFG_DESC_ARTICLES)               &&                                   \
      (D_CFG_DESC_RING == 1)              &&                                   \
      (D_CFG_DESC_STYLE == 0)             &&                                   \
      (D_CFG_DESC_FORM == 0)              &&                                   \
      (D_CFG_DESC_FORMAT == 0)            &&                                   \
      (D_CFG_DESC_TEXT_PRESET == 0)       &&                                   \
      (D_CFG_DESC_MACHINES == 0x7)        &&                                   \
      (D_CFG_DESC_JSON_INTEGERS == 0)     &&                                   \
      (D_CFG_DESC_JSON_NONFINITE == 0) )

// D_TESTS_BOX_FACTS
//   constant: 1 when this build derives the box's facts as the expected
// outputs have them: every field, every layer, and its contents.
#define D_TESTS_BOX_FACTS                                                      \
    ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )

// D_TESTS_BOX_REPORT
//   constant: the box's facts as the text machine's report writes them.
#define D_TESTS_BOX_REPORT                                                     \
    "type                box\n"                                                \
    "items               2\n"                                                  \
    "name                crate a\n"                                            \
    "ratio               0.5\n"                                                \
    "items:\n"                                                                 \
    "  0                 nail\n"                                               \
    "  1                 screw \"x\"\n"

// D_TESTS_BOX_LINE
//   constant: the box's facts as the text machine's line writes them.
#define D_TESTS_BOX_LINE                                                       \
    "type=box count=2 name=\"crate a\" ratio=0.5 items.0=nail "                \
    "items.1=\"screw \\\"x\\\"\"\n"

// D_TESTS_BOX_JSON
//   constant: the box's facts as the JSON machine writes them.
#define D_TESTS_BOX_JSON                                                       \
    "{\"type\":\"box\",\"count\":2,\"name\":\"crate a\","                      \
    "\"ratio\":0.5,\"items\":{\"0\":\"nail\",\"1\":\"screw \\\"x\\\"\"}}"

/**
 * @brief Fills a box of two items.
 *
 * @param[out] _box  the box.
 */
static
void
d_internal_tests_box_fill(
    struct dj_tests_box* _box
)
{
    _box->name     = "crate a";
    _box->ratio    = 0.5;
    _box->count    = 2u;
    _box->items[0] = "nail";
    _box->items[1] = "screw \"x\"";
    _box->items[2] = NULL;

    return;
}

// dj_tests_out
//   struct: a fixed stream over a buffer, read once flushed.
struct dj_tests_out
{
    char                    text[1024];
    struct dj_ostream       os;
    struct dj_ostream_fixed fixed;
};

/**
 * @brief Sets an output up empty: a fixed stream over its buffer.
 *
 * @param[out] _out  the output.
 * @return the output's stream.
 */
static
struct dj_ostream*
d_internal_tests_out_init(
    struct dj_tests_out* _out
)
{
    (void)d_ostream_init_fixed(&_out->os,
                               &_out->fixed,
                               _out->text,
                               sizeof(_out->text),
                               1);

    return &_out->os;
}

/**
 * @brief Whether what was written is the text expected.
 *
 * @param[in,out] _out       the output, flushed first.
 * @param[in]     _expected  the text expected.
 * @return 1 when it is; else 0.
 */
static
int
d_internal_tests_out_is(
    struct dj_tests_out* _out,
    const char*          _expected
)
{
    (void)d_ostream_flush(&_out->os);

    // the text expected
    if (strcmp(_out->text,
               _expected) == 0)
    {
        return 1;
    }

    printf("      wrote:    [%s]\n      expected: [%s]\n",
           _out->text,
           _expected);

    return 0;
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_desc_machines_text
  The text machine's report and line.
  Tests the following:
  - the report: a line per fact, the label padded, a level per indent, the
    switches for keys and truths
  - the line: key=value pairs, a nested key dotted, text quoted where it
    must be, by the stream's JSON escaper, and a line break when asked
  - a text describer's pieces: as written in a report, one quoted value in
    a line
*/
static
void
d_tests_desc_machines_text(
    struct dj_test_suite* _suite
)
{
#if ( (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)) &&                            \
      (D_TESTS_BOX_FACTS) )
    struct dj_tests_box       box = { 0 };
    struct dj_tests_out       out = { 0 };
    struct dj_desc_text_state state = { 0 };
    struct dj_desc_sink       sink = { 0 };

    (void)d_test_suite_test(_suite,
                            "the text machine: report and line");
    d_internal_tests_box_fill(&box);

    d_desc_text_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_TEXT_REPORT,
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_text_machine(),
                     &state);
    D_TEST_CHECK(_suite,
                 d_desc_run_facts(&sink,
                                  &dj_desc_type_dj_tests_box,
                                  &box) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_BOX_REPORT));

    d_desc_text_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_TEXT_REPORT,
                     D_DESC_TEXT_SHOW_KEYS | D_DESC_TEXT_SHOW_TRUTH);
    state.key_width = 0u;
    d_desc_sink_init(&sink,
                     d_desc_text_machine(),
                     &state);
    (void)d_desc_run_facts(&sink,
                           &dj_desc_type_dj_tests_box,
                           &box);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(
                     &out,
                     "type: box (guaranteed)\ncount: 2 (observed)\n"
                     "name: crate a (observed)\nratio: 0.5 (build)\nitems:\n"
                     "  0: nail (observed)\n  1: screw \"x\" (observed)\n"));

    d_desc_text_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_TEXT_LINE,
                     D_DESC_TEXT_NEWLINE);
    d_desc_sink_init(&sink,
                     d_desc_text_machine(),
                     &state);
    (void)d_desc_run_facts(&sink,
                           &dj_desc_type_dj_tests_box,
                           &box);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_BOX_LINE));

#if D_CFG_DESC_TEXT
    d_desc_text_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_TEXT_LINE,
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_text_machine(),
                     &state);
    (void)d_desc_run_text(&sink,
                          d_internal_tests_box_words,
                          &box);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(
            &out,
            "text=\"He said \\\"hi\\\"\\n\\tthen \xC3\xA9t\xC3\xA9.\""));

    d_desc_text_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_TEXT_REPORT,
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_text_machine(),
                     &state);
    (void)d_desc_run_text(&sink,
                          d_internal_tests_box_words,
                          &box);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(&out,
                                "He said \"hi\"\n\tthen \xC3\xA9t\xC3\xA9.\n"));
#endif
#else
    (void)_suite;
    (void)d_internal_tests_box_words;
    (void)d_internal_tests_box_fill;
    (void)d_internal_tests_out_is;
#endif

    return;
}

/*
d_tests_desc_machines_json
  The JSON machine, compact and pretty, and its switches.
  Tests the following:
  - compact JSON, a level an object, every key and value by the stream
  - pretty, with integers as strings and a closing line break
  - non-finite reals as strings when asked, else null
  - a text describer's pieces as one string, escaped by the stream
  - bare members, for a caller's own object; levels a stopped describer
    left open are closed
*/
static
void
d_tests_desc_machines_json(
    struct dj_test_suite* _suite
)
{
#if ( (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)) &&                            \
      (D_TESTS_BOX_FACTS) )
    struct dj_tests_box       box = { 0 };
    struct dj_tests_out       out = { 0 };
    struct dj_desc_json_state state = { 0 };
    struct dj_desc_sink       sink = { 0 };
    double                    zero = 0.0;

    (void)d_test_suite_test(_suite,
                            "the JSON machine");
    d_internal_tests_box_fill(&box);

    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    D_TEST_CHECK(_suite,
                 d_desc_run_facts(&sink,
                                  &dj_desc_type_dj_tests_box,
                                  &box) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_BOX_JSON));

    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_JSON_PRETTY | D_DESC_JSON_INTEGER_STRINGS |
                     D_DESC_JSON_NEWLINE);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_run_facts(&sink,
                           &dj_desc_type_dj_tests_box,
                           &box);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(
            &out,
            "{\n  \"type\": \"box\",\n  \"count\": \"2\",\n"
            "  \"name\": \"crate a\",\n  \"ratio\": 0.5,\n  \"items\": {\n"
            "    \"0\": \"nail\",\n    \"1\": \"screw \\\"x\\\"\"\n  }\n}\n"));

    // non-finite reals: strings when asked, else null
    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_JSON_NONFINITE_STRINGS);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_json_machine()->begin(&state);
    (void)d_desc_emit(&sink,
                      "a",
                      NULL,
                      d_ostream_value_real(zero / zero),
                      0u,
                      0u,
                      0u);
    (void)d_desc_emit(&sink,
                      "b",
                      NULL,
                      d_ostream_value_real(-1.0 / zero),
                      0u,
                      0u,
                      0u);
    (void)d_desc_emit(&sink,
                      "c",
                      NULL,
                      d_ostream_value_real(1.5),
                      0u,
                      0u,
                      0u);
    d_desc_json_machine()->end(&state);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(
                     &out,
                     "{\"a\":\"NaN\",\"b\":\"-Infinity\",\"c\":1.5}"));
    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_json_machine()->begin(&state);
    (void)d_desc_emit(&sink,
                      "a",
                      NULL,
                      d_ostream_value_real(zero / zero),
                      0u,
                      0u,
                      0u);
    d_desc_json_machine()->end(&state);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "{\"a\":null}"));

#if D_CFG_DESC_TEXT
    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_run_text(&sink,
                          d_internal_tests_box_words,
                          &box);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(
            &out,
            "{\"text\":\"He said \\\"hi\\\"\\n\\tthen \xC3\xA9t\xC3\xA9.\"}"));
#endif

    // bare, and a level left open
    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_JSON_BARE);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_json_machine()->begin(&state);
    (void)d_desc_emit(&sink,
                      "k",
                      NULL,
                      d_ostream_value_long(-3L),
                      0u,
                      0u,
                      0u);
    D_TEST_CHECK(_suite,
                 d_desc_enter(&sink,
                              "inner",
                              NULL) == 1);
    (void)d_desc_emit(&sink,
                      "t",
                      NULL,
                      d_ostream_value_bool(1),
                      0u,
                      0u,
                      0u);
    d_desc_json_machine()->end(&state);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "\"k\":-3,\"inner\":{\"t\":true}"));
#else
    (void)_suite;
#endif

    return;
}

// the counting machine, for the collecting machine's test alone
#if ( (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT))  &&                        \
      (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON))     &&                        \
      (D_TESTS_BOX_FACTS) )

/**
 * @brief The counting machine's enter: one more level open.
 *
 * @param[in,out] _context  the count, an int.
 * @param[in]     _key      the level's key.
 * @param[in]     _label    the level's label, or null.
 * @param[in]     _depth    the level's depth.
 * @return 0, always.
 */
static
int
d_internal_tests_count_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    (void)_key;
    (void)_label;
    (void)_depth;
    ++*(int*)_context;

    return 0;
}

/**
 * @brief The counting machine's leave: one level fewer open.
 *
 * @param[in,out] _context  the count, an int.
 * @param[in]     _depth    the depth left to.
 * @return 0, always.
 */
static
int
d_internal_tests_count_leave(
    void*    _context,
    uint32_t _depth
)
{
    (void)_depth;
    --*(int*)_context;

    return 0;
}

#endif

/*
d_tests_desc_machines_collect
  The collecting machine, and replaying what it kept.
  Tests the following:
  - collected facts and levels, replayed, write what the describer would
  - past the array's room facts are counted, not kept, and what was kept
    still replays whole
*/
static
void
d_tests_desc_machines_collect(
    struct dj_test_suite* _suite
)
{
#if ( (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT))  &&                        \
      (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON))     &&                        \
      (D_TESTS_BOX_FACTS) )
    struct dj_tests_box          box = { 0 };
    struct dj_tests_out          out = { 0 };
    struct dj_desc_json_state    json = { 0 };
    struct dj_desc_collect_state state = { 0 };
    struct dj_desc_item          items[8] = { 0 };
    struct dj_desc_sink          sink = { 0 };

    (void)d_test_suite_test(_suite,
                            "the collecting machine and replay");
    d_internal_tests_box_fill(&box);

    d_desc_collect_init(&state,
                        items,
                        8u);
    d_desc_sink_init(&sink,
                     d_desc_collect_machine(),
                     &state);
    D_TEST_CHECK(_suite,
                 d_desc_facts(&dj_desc_type_dj_tests_box,
                              &box,
                              &sink) == 0);
    D_TEST_CHECK(_suite,
                 ( (state.count == 7u)                  &&
                   (state.dropped == 0u)                &&
                   (items[5].kind == D_DESC_ITEM_FACT)  &&
                   (items[4].kind == D_DESC_ITEM_ENTER) ));

    d_desc_json_init(&json,
                     d_internal_tests_out_init(&out),
                     0u);
    (void)d_desc_json_machine()->begin(&json);
    D_TEST_CHECK(_suite,
                 d_desc_replay(&state,
                               d_desc_json_machine(),
                               &json) == 0);
    d_desc_json_machine()->end(&json);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_BOX_JSON));

    // three kept: type, count, name; the ratio and both items counted
    d_desc_collect_init(&state,
                        items,
                        3u);
    d_desc_sink_init(&sink,
                     d_desc_collect_machine(),
                     &state);
    (void)d_desc_facts(&dj_desc_type_dj_tests_box,
                       &box,
                       &sink);
    D_TEST_CHECK(_suite,
                 ( (state.count == 3u) &&
                   (state.dropped == 3u) ));
    d_desc_json_init(&json,
                     d_internal_tests_out_init(&out),
                     0u);
    (void)d_desc_json_machine()->begin(&json);
    (void)d_desc_replay(&state,
                        d_desc_json_machine(),
                        &json);
    d_desc_json_machine()->end(&json);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(
                     &out,
                     "{\"type\":\"box\",\"count\":2,\"name\":\"crate a\"}"));

    // every level opened is closed, the last at the end
    {
        static const struct dj_desc_machine counting =
        {
            NULL, NULL, d_internal_tests_count_enter,
            d_internal_tests_count_leave, NULL, NULL, NULL
        };
        int levels = 0;

        d_desc_collect_init(&state,
                            items,
                            8u);
        d_desc_sink_init(&sink,
                         d_desc_collect_machine(),
                         &state);
        (void)d_desc_facts(&dj_desc_type_dj_tests_box,
                           &box,
                           &sink);
        D_TEST_CHECK(_suite,
                     ( (d_desc_replay(&state,
                                      &counting,
                                      &levels) ==
                        0) &&
                       (levels == 0) ));
    }

    // nothing to give, and nothing to give it to
    d_desc_collect_init(&state,
                        NULL,
                        4u);
    D_TEST_CHECK(_suite,
                 ( (state.capacity == 0u) &&
                   (d_desc_replay(&state,
                                  NULL,
                                  NULL) == 0) ));
#else
    (void)_suite;
#endif

    return;
}

/**
 * @brief Emits an integer, wanted by any sink that wants contents.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _key    the key.
 * @param[in]     _value  the integer.
 */
static
void
d_internal_tests_lists_put(
    struct dj_desc_sink* _sink,
    const char*          _key,
    long                 _value
)
{
    (void)d_desc_emit(_sink,
                      _key,
                      NULL,
                      d_ostream_value_long(_value),
                      D_DESC_LAYER_CONTENTS,
                      0u,
                      D_DESC_TRUTH_OBSERVED);

    return;
}

/**
 * @brief A describer of lists: of facts, of levels, of lists and of nothing,
 *        with a fact before and after them.
 *
 * @param[in]     _object  unused; a describer takes one.
 * @param[in,out] _sink    the sink.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_tests_lists(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    (void)_object;
    d_internal_tests_lists_put(_sink, "n", 1L);

    if (d_desc_enter_list(_sink, "ages", "ages") != 0)
    {
        d_internal_tests_lists_put(_sink, "age", 7L);
        d_internal_tests_lists_put(_sink, "age", 9L);
        d_desc_leave(_sink);
    }

    // levels, as items; then a level of its own, no list
    if (d_desc_enter_list(_sink, "points", NULL) != 0)
    {
        for (long index = 1L; index <= 2L; ++index)
        {
            if (d_desc_enter(_sink, "point", NULL) != 0)
            {
                d_internal_tests_lists_put(_sink, "x", index);
                d_desc_leave(_sink);
            }
        }

        d_desc_leave(_sink);
    }

    if (d_desc_enter(_sink, "origin", NULL) != 0)
    {
        d_internal_tests_lists_put(_sink, "x", 0L);
        d_desc_leave(_sink);
    }

    // nothing; then lists, as items
    if (d_desc_enter_list(_sink, "none", NULL) != 0)
    {
        d_desc_leave(_sink);
    }

    if (d_desc_enter_list(_sink, "grid", NULL) != 0)
    {
        for (long row = 1L; row <= 2L; ++row)
        {
            if (d_desc_enter_list(_sink, "row", NULL) != 0)
            {
                d_internal_tests_lists_put(_sink, "cell", row);
                d_internal_tests_lists_put(_sink, "cell", row * 10L);
                d_desc_leave(_sink);
            }
        }

        d_desc_leave(_sink);
    }

    d_internal_tests_lists_put(_sink, "last", 2L);

    return (_sink->stopped != 0u) ? 1 : 0;
}

// D_TESTS_LISTS_JSON
//   constant: d_internal_tests_lists as the JSON machine writes it.
#define D_TESTS_LISTS_JSON                                                     \
    "{\"n\":1,\"ages\":[7,9],\"points\":[{\"x\":1},{\"x\":2}],"                 \
    "\"origin\":{\"x\":0},\"none\":[],\"grid\":[[1,10],[2,20]],\"last\":2}"

/*
d_tests_desc_machines_lists
  A list, through each machine.
  Tests the following:
  - the JSON machine writes an array: values, objects or arrays, in order
    and without keys; compact and pretty; and a level beside one is an
    object still
  - one left open is closed as an array, and a text in one is its item
  - collected and replayed, it is a list still; to a machine without
    enter_list, a level
  - the text machine writes each item under its key, as in any level
*/
static
void
d_tests_desc_machines_lists(
    struct dj_test_suite* _suite
)
{
#if ( (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT))  &&                        \
      (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON))     &&                        \
      (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)) )
    struct dj_tests_out          out       = { 0 };
    struct dj_desc_json_state    json      = { 0 };
    struct dj_desc_text_state    text      = { 0 };
    struct dj_desc_collect_state state     = { 0 };
    struct dj_desc_item          items[32] = { 0 };
    struct dj_desc_sink          sink      = { 0 };

    (void)d_test_suite_test(_suite,
                            "a list, through each machine");
    d_desc_json_init(&json, d_internal_tests_out_init(&out), 0u);
    d_desc_sink_init(&sink, d_desc_json_machine(), &json);
    (void)d_desc_run(&sink, d_internal_tests_lists, NULL);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_LISTS_JSON));

    d_desc_json_init(&json,
                     d_internal_tests_out_init(&out),
                     D_DESC_JSON_PRETTY);
    d_desc_sink_init(&sink, d_desc_json_machine(), &json);
    (void)d_desc_json_machine()->begin(&json);
    (void)d_desc_enter_list(&sink, "ages", NULL);
    d_internal_tests_lists_put(&sink, "age", 7L);
    (void)d_desc_enter(&sink, "point", NULL);
    d_internal_tests_lists_put(&sink, "x", 1L);
    d_desc_leave(&sink);
    d_desc_leave(&sink);
    d_desc_json_machine()->end(&json);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(
                     &out,
                     "{\n  \"ages\": [\n    7,\n    {\n      \"x\": 1\n    }\n"
                     "  ]\n}"));

    // left open, with a text as an item
    d_desc_json_init(&json, d_internal_tests_out_init(&out), 0u);
    d_desc_sink_init(&sink, d_desc_json_machine(), &json);
    (void)d_desc_json_machine()->begin(&json);
    (void)d_desc_enter_list(&sink, "words", NULL);
    (void)d_desc_enter(&sink, "word", NULL);
    d_desc_leave(&sink);
#if D_CFG_DESC_TEXT
    (void)d_desc_text(&sink, "hi", 2u);
    (void)d_desc_text(&sink, "!", 1u);
    d_desc_json_machine()->end(&json);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "{\"words\":[{},\"hi!\"]}"));
#else
    d_desc_json_machine()->end(&json);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "{\"words\":[{}]}"));
#endif  // D_CFG_DESC_TEXT

    // collected, then given to JSON
    d_desc_collect_init(&state, items, 32u);
    d_desc_sink_init(&sink, d_desc_collect_machine(), &state);
    (void)d_desc_run(&sink, d_internal_tests_lists, NULL);
    d_desc_json_init(&json, d_internal_tests_out_init(&out), 0u);
    (void)d_desc_json_machine()->begin(&json);
    D_TEST_CHECK(_suite,
                 ( (state.dropped == 0u)                &&
                   (items[1].kind == D_DESC_ITEM_LIST)  &&
                   (d_desc_replay(&state,
                                  d_desc_json_machine(),
                                  &json) == 0) ));
    d_desc_json_machine()->end(&json);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_LISTS_JSON));

    // to the text machine, each item under its key, and so when replayed
    d_desc_text_init(&text,
                     d_internal_tests_out_init(&out),
                     D_DESC_TEXT_LINE,
                     0u);
    d_desc_sink_init(&sink, d_desc_text_machine(), &text);
    (void)d_desc_run(&sink, d_internal_tests_lists, NULL);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(
                     &out,
                     "n=1 ages.age=7 ages.age=9 points.point.x=1 "
                     "points.point.x=2 origin.x=0 grid.row.cell=1 "
                     "grid.row.cell=10 grid.row.cell=2 grid.row.cell=20 "
                     "last=2"));
    d_desc_text_init(&text,
                     d_internal_tests_out_init(&out),
                     D_DESC_TEXT_LINE,
                     0u);
    (void)d_desc_text_machine()->begin(&text);
    (void)d_desc_replay(&state,
                        d_desc_text_machine(),
                        &text);
    d_desc_text_machine()->end(&text);
    D_TEST_CHECK(_suite,
                 ( (strstr(out.text, "ages.age=7 ages.age=9") != NULL) &&
                   (strstr(out.text, "grid.row.cell=20 last=2") != NULL) ));
#else
    (void)d_test_suite_skip(_suite,
                            "a machine it needs is not built");
#endif

    return;
}

/*
d_tests_desc_machines_options
  describe's options, and the writes they steer.
  Tests the following:
  - describe's four options default to their knobs
  - d_desc_write writes prose by default, facts when the style says, and in
    the format a type's own scope chooses
  - d_desc_write_with runs the describer desc.form chooses, or the other
  - a number in prose is in the C form under a locale with a decimal comma
*/
static
void
d_tests_desc_machines_options(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_box box = { 0 };
    struct dj_tests_out out = { 0 };

    (void)d_test_suite_test(_suite,
                            "describing as the options say");
    d_internal_tests_box_fill(&box);

    D_TEST_CHECK(
        _suite,
        ( (d_desc_option_style(NULL) == (uint32_t)D_CFG_DESC_STYLE)    &&
          (d_desc_option_form(NULL) == (uint32_t)D_CFG_DESC_FORM)      &&
          (d_desc_option_format(NULL) == (uint32_t)D_CFG_DESC_FORMAT)  &&
          (d_desc_option_text(NULL) == (uint32_t)D_CFG_DESC_TEXT_PRESET) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_write(NULL,
                                 &dj_desc_type_dj_tests_box,
                                 &box,
                                 0u) == -1) &&
                   (d_desc_write(d_internal_tests_out_init(&out),
                                 NULL,
                                 &box,
                                 0u) == -1) ));

#if ( (D_TESTS_DESC_DEFAULTS)  &&                                              \
      (D_DESC_OPTIONS_BUILT)   &&                                              \
      (D_TESTS_BOX_FACTS) )
    D_TEST_CHECK(_suite,
                 d_desc_write(d_internal_tests_out_init(&out),
                              &dj_desc_type_dj_tests_box,
                              &box,
                              D_DESC_CHOICE_OPTION) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "A box with 2 items\n"));
    D_TEST_CHECK(_suite,
                 d_desc_write(d_internal_tests_out_init(&out),
                              &dj_desc_type_dj_tests_box,
                              &box,
                              D_DESC_STYLE_FACTS) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_BOX_REPORT));

#if (D_CFG_DESC_SCOPES >= 2)
    // the box's own scope: JSON, as facts
    D_TEST_CHECK(_suite,
                 d_desc_declare(&dj_desc_type_dj_tests_box) == 0);
    D_TEST_CHECK(_suite,
                 ( (d_option_env_put(d_desc_djin(),
                                     "box.format=json").is_ok) &&
                   (d_option_env_put(d_desc_djin(),
                                     "box.style=facts").is_ok) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_option_format(&dj_desc_type_dj_tests_box) ==
                    D_DESC_FORMAT_JSON) &&
                   (d_desc_option_format(NULL) ==
                    D_DESC_FORMAT_TEXT) ));
    (void)d_desc_write(d_internal_tests_out_init(&out),
                       &dj_desc_type_dj_tests_box,
                       &box,
                       D_DESC_CHOICE_OPTION);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         D_TESTS_BOX_JSON "\n"));
#endif
    D_TEST_CHECK(_suite,
                 !d_option_env_put(d_desc_djin(),
                                   "format=yaml").is_ok);

    // the form: facts by default, text when asked, the other when absent
    (void)d_desc_write_with(d_internal_tests_out_init(&out),
                            NULL,
                            d_internal_tests_box_contents,
                            d_internal_tests_box_words,
                            &box);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "items:\n  0                 nail\n"
                                         "  1                 screw \"x\"\n"));
#if D_CFG_DESC_TEXT
    D_TEST_CHECK(_suite,
                 d_option_env_put(d_desc_djin(),
                                  "form=text").is_ok);
    (void)d_desc_write_with(d_internal_tests_out_init(&out),
                            NULL,
                            d_internal_tests_box_contents,
                            d_internal_tests_box_words,
                            &box);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(&out,
                                "He said \"hi\"\n\tthen \xC3\xA9t\xC3\xA9.\n"));
    (void)d_desc_write_with(d_internal_tests_out_init(&out),
                            NULL,
                            d_internal_tests_box_contents,
                            NULL,
                            &box);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "items:\n  0                 nail\n"
                                         "  1                 screw \"x\"\n"));
#else
    D_TEST_CHECK(_suite,
                 !d_option_env_put(d_desc_djin(),
                                   "form=text").is_ok);
#endif
    D_TEST_CHECK(_suite,
                 d_desc_write_with(d_internal_tests_out_init(&out),
                                   NULL,
                                   NULL,
                                   NULL,
                                   &box) == -1);

    // prose's numbers in the C form, whatever the locale
    D_TEST_CHECK(_suite,
                 d_option_env_put(d_desc_djin(),
                                  "ring=detailed").is_ok);

    // a locale with a decimal comma, where the system has it
    if (setlocale(LC_NUMERIC,
                  "de_DE.UTF-8") != NULL)
    {
        (void)d_desc_write(d_internal_tests_out_init(&out),
                           &dj_desc_type_dj_tests_box,
                           &box,
                           D_DESC_STYLE_UNITS);
        D_TEST_CHECK(
            _suite,
            d_internal_tests_out_is(&out,
                                    "A box with 2 items. Its ratio is 0.5.\n"));
        (void)setlocale(LC_NUMERIC,
                        "C");
    }
    else
    {
        (void)d_test_suite_note(_suite,
                                "de_DE.UTF-8 is not installed: the "
                                "locale check did not run");
    }

    d_option_env_clear(d_desc_djin());
#endif

    return;
}

/*
d_tests_desc_machines_shape
  A JSON output's shape, and the options' JSON switches.
  Tests the following:
  - a JSON machine given a shape writes it first, as "format"; bare members,
    and text, have no shape member
  - d_desc_write_shaped names the shape where desc.format is JSON
  - desc.json_integers and desc.json_nonfinite add their switches to an
    output, as log.json_integers and log.json_nonfinite do to the log's
*/
static
void
d_tests_desc_machines_shape(
    struct dj_test_suite* _suite
)
{
#if ( (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)) &&                            \
      (D_TESTS_BOX_FACTS) )
    struct dj_tests_box       box = { 0 };
    struct dj_tests_out       out = { 0 };
    struct dj_desc_json_state state = { 0 };
    struct dj_desc_sink       sink = { 0 };
    struct dj_desc_output     output = { 0 };

    (void)d_test_suite_test(_suite,
                            "a JSON shape, and JSON's options");
    d_internal_tests_box_fill(&box);

    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     0u);
    d_desc_json_shape(&state,
                      "t.box/1");
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_run_facts(&sink,
                           &dj_desc_type_dj_tests_box,
                           &box);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(
            &out,
            "{\"format\":\"t.box/1\",\"type\":\"box\",\"count\":2,"
            "\"name\":\"crate a\",\"ratio\":0.5,\"items\":{\"0\":\"nail\","
            "\"1\":\"screw \\\"x\\\"\"}}"));

    // bare: the caller writes the object, and any shape with it
    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     D_DESC_JSON_BARE);
    d_desc_json_shape(&state,
                      "t.box/1");
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_json_machine()->begin(&state);
    (void)d_desc_emit(&sink,
                      "a",
                      NULL,
                      d_ostream_value_int64(1),
                      0u,
                      0u,
                      0u);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(&out,
                                         "\"a\":1"));

#if ( (D_TESTS_DESC_DEFAULTS) &&                                               \
      (D_DESC_OPTIONS_BUILT) )
    // text has no shape member
    D_TEST_CHECK(_suite,
                 d_desc_output_init(&output,
                                    d_internal_tests_out_init(&out),
                                    NULL,
                                    D_DESC_FORMAT_TEXT,
                                    0u)
                 == 0);
    d_desc_output_shape(&output,
                        "t.box/1");
    D_TEST_CHECK(_suite,
                 output.format == D_DESC_FORMAT_TEXT);

    // the options' switches, and the shape through d_desc_write_shaped
    D_TEST_CHECK(_suite,
                 ( (d_option_env_put(d_desc_djin(),
                                     "format=json").is_ok) &&
                   (d_option_env_put(d_desc_djin(),
                                     "json_integers=string").is_ok) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_option_json_integers(NULL) == 1u) &&
                   (d_desc_option_json_nonfinite(NULL) == 0u) ));
    D_TEST_CHECK(_suite,
                 d_desc_write_shaped(d_internal_tests_out_init(&out),
                                     NULL,
                                     d_internal_tests_box_contents,
                                     NULL,
                                     &box,
                                     "t.box/1") == 0);
    D_TEST_CHECK(_suite,
                 d_internal_tests_out_is(
                     &out,
                     "{\"format\":\"t.box/1\",\"items\":{\"0\":\"nail\","
                     "\"1\":\"screw \\\"x\\\"\"}}\n"));
    D_TEST_CHECK(_suite,
                 ( (d_option_env_put(d_desc_djin(),
                                     "json_nonfinite=string").is_ok) &&
                   (!d_option_env_put(d_desc_djin(),
                                      "json_nonfinite=zero").is_ok) ));
    D_TEST_CHECK(_suite,
                 d_desc_output_init(&output,
                                    d_internal_tests_out_init(&out),
                                    NULL,
                                    D_DESC_CHOICE_OPTION,
                                    0u)
                 == 0);
    D_TEST_CHECK(_suite,
                 output.as.json.flags ==
                 (D_DESC_JSON_INTEGER_STRINGS |
                  D_DESC_JSON_NONFINITE_STRINGS));
    d_option_env_clear(d_desc_djin());
#else
    (void)output;
#endif
#else
    (void)d_test_suite_skip(_suite,
                            "the JSON machine is not built");
#endif

    return;
}

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)
/**
 * @brief Writes one member, a text with an invalid byte, through the JSON
 *        machine with these switches.
 *
 * @param[out] _out     the output written to.
 * @param[out] _state   the JSON machine's state.
 * @param[in]  _flags   the JSON machine's switches, beside D_DESC_JSON_BARE.
 * @param[in]  _stream  the stream's own choice for invalid UTF-8.
 * @return the output's stream, flushed.
 */
static
struct dj_ostream*
d_internal_tests_desc_machines_utf8_fact(
    struct dj_tests_out*       _out,
    struct dj_desc_json_state* _state,
    uint32_t                   _flags,
    int32_t                    _stream
)
{
    struct dj_desc_sink sink = { 0 };
    struct dj_ostream*  os = d_internal_tests_out_init(_out);

    (void)d_ostream_set_utf8(os,
                             _stream);
    d_desc_json_init(_state,
                     os,
                     D_DESC_JSON_BARE | _flags);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     _state);
    (void)d_desc_json_machine()->begin(_state);
    (void)d_desc_emit(&sink,
                      "a",
                      NULL,
                      d_ostream_value_text("x\xFFy"),
                      0u,
                      0u,
                      0u);
    (void)d_ostream_flush(os);

    return os;
}
#endif  // D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)

/*
d_tests_desc_machines_utf8
  Invalid UTF-8 through the JSON machine.
  Tests the following:
  - a value's invalid UTF-8 as the JSON machine's switch says: U+FFFD for
    D_DESC_JSON_UTF8_REPLACE; the stream failed with EILSEQ for _REFUSE;
    with neither, as the stream says
  - a describer's words, written in pieces, the same way: a refusal of a
    piece fails the stream instead of leaving the piece out
  - desc.json_utf8 adds its switch to an output (the log's decision 52)
*/
static
void
d_tests_desc_machines_utf8(
    struct dj_test_suite* _suite
)
{
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)
    struct dj_tests_out       out = { 0 };
    struct dj_desc_json_state state = { 0 };
    struct dj_desc_output     output = { 0 };

    (void)d_test_suite_test(_suite,
                            "invalid UTF-8 in JSON: desc.json_utf8");

    // the machine's own switch wins over the stream's
    struct dj_ostream* os =
        d_internal_tests_desc_machines_utf8_fact(&out,
                                                 &state,
                                                 D_DESC_JSON_UTF8_REPLACE,
                                                 D_OSTREAM_UTF8_REFUSE);
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_out_is(&out,
                                            "\"a\":\"x\xEF\xBF\xBDy\"")) &&
                   (d_ostream_is_ok(os)) ));
    os = d_internal_tests_desc_machines_utf8_fact(&out,
                                                  &state,
                                                  D_DESC_JSON_UTF8_REFUSE,
                                                  D_OSTREAM_UTF8_REPLACE);
    D_TEST_CHECK(_suite,
                 ( (d_ostream_status(os) == (int32_t)D_OSTREAM_INVALID) &&
                   (d_ostream_last_errno(os) == EILSEQ) ));

    // with neither, the stream's
    os = d_internal_tests_desc_machines_utf8_fact(&out,
                                                  &state,
                                                  0u,
                                                  D_OSTREAM_UTF8_REPLACE);
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_out_is(&out,
                                            "\"a\":\"x\xEF\xBF\xBDy\"")) &&
                   (d_ostream_is_ok(os)) ));
    os = d_internal_tests_desc_machines_utf8_fact(&out,
                                                  &state,
                                                  0u,
                                                  D_OSTREAM_UTF8_REFUSE);
    D_TEST_CHECK(_suite,
                 d_ostream_is_ok(os) == 0);

#if D_CFG_DESC_TEXT
    // words in pieces: replaced, or a refusal that fails the stream
    os = d_internal_tests_out_init(&out);
    d_desc_json_init(&state,
                     os,
                     D_DESC_JSON_BARE | D_DESC_JSON_UTF8_REPLACE);
    (void)d_desc_json_machine()->begin(&state);
    (void)d_desc_json_machine()->text(&state,
                                      "x\xFFy",
                                      3u);
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_out_is(&out,
                                            "\"text\":\"x\xEF\xBF\xBDy")) &&
                   (d_ostream_is_ok(os)) ));
    os = d_internal_tests_out_init(&out);
    (void)d_ostream_set_utf8(os,
                             D_OSTREAM_UTF8_REFUSE);
    d_desc_json_init(&state,
                     os,
                     D_DESC_JSON_BARE);
    (void)d_desc_json_machine()->begin(&state);
    D_TEST_CHECK(_suite,
                 ( (d_desc_json_machine()->text(&state,
                                                "x\xFFy",
                                                3u) != 0) &&
                   (d_ostream_last_errno(os) == EILSEQ) ));
#endif

#if ( (D_TESTS_DESC_DEFAULTS) &&                                               \
      (D_DESC_OPTIONS_BUILT) )
    D_TEST_CHECK(_suite,
                 d_desc_option_json_utf8(NULL) ==
                 (uint32_t)D_CFG_DESC_JSON_UTF8);
    D_TEST_CHECK(_suite,
                 ( (d_option_env_put(d_desc_djin(),
                                     "format=json").is_ok)       &&
                   (d_option_env_put(d_desc_djin(),
                                     "json_utf8=refuse").is_ok)  &&
                   (!d_option_env_put(d_desc_djin(),
                                      "json_utf8=escape").is_ok) ));
    D_TEST_CHECK(_suite,
                 d_desc_output_init(&output,
                                    d_internal_tests_out_init(&out),
                                    NULL,
                                    D_DESC_CHOICE_OPTION,
                                    0u)
                 == 0);
    D_TEST_CHECK(_suite,
                 output.as.json.flags == D_DESC_JSON_UTF8_REFUSE);
    D_TEST_CHECK(_suite,
                 d_option_env_put(d_desc_djin(),
                                  "json_utf8=replace").is_ok);
    D_TEST_CHECK(_suite,
                 d_desc_output_init(&output,
                                    d_internal_tests_out_init(&out),
                                    NULL,
                                    D_DESC_CHOICE_OPTION,
                                    0u)
                 == 0);
    D_TEST_CHECK(_suite,
                 output.as.json.flags == D_DESC_JSON_UTF8_REPLACE);
    d_option_env_clear(d_desc_djin());
#else
    (void)output;
#endif
#else
    (void)d_test_suite_skip(_suite,
                            "the JSON machine is not built");
#endif

    return;
}

/*
d_tests_desc_machines_frame
  An option frame's settings described as facts.
  Tests the following:
  - a frame's settings as facts, a level each: the value in force, its
    source, its default, its kind, its help, the sources it refuses; flags
    as a level of their names; a named int by its name
  - D_OPTION_ENV_DESC_ACCEPTS adds the range and names; _LAYERS each layer,
    the one in force marked; _SCOPES each scope's settings under its name,
    where a binding of higher standing outside the scope stays in force
  - a sink's layers choose the facts: the state layer alone is the values
  - the describer form runs through d_desc_write_with; a null argument is -1
*/
static
void
d_tests_desc_machines_frame(
    struct dj_test_suite* _suite
)
{
#if ( (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON))  &&                           \
      (D_TESTS_BOX_FACTS)                         &&                           \
      (RE_STD_HAS_INT64) )
    static const struct dj_option_env_name modes[] =
    {
        { "fast", 1 }, { "safe", 2 }
    };
    static const struct dj_option_env_name unbounded[] =
    {
        { "unbounded", -1 }
    };
    static const struct dj_option_env_var rows[] =
    {
        D_OPTION_ENV_INT_RANGE_NAMED("depth",
                                     5,
                                     1,
                                     9,
                                     unbounded,
                                     "how deep"),
        D_OPTION_ENV_FLAGS("mode",
                           modes,
                           2,
                           NULL),
        D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_TEXT,
                                  "plugin_search",
                                  NULL,
                                  0u,
                                  NULL,
                                  0u,
                                  "/usr/lib",
                                  0,
                                  INT64_MIN,
                                  INT64_MAX,
                                  0.0,
                                  NULL,
                                  NULL,
                                  NULL,
                                  D_OPTION_ENV_REFUSES_CALLER)
    };
    static const char* const scopes[] = { "inner" };
    D_OPTION_ENV_DECLARE(dj_tests_frame_storage,
                         16u,
                         3u,
                         128u);
    struct dj_tests_frame_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          env = { 0 };
    struct dj_tests_out           out = { 0 };
    struct dj_desc_json_state     state = { 0 };
    struct dj_desc_sink           sink = { 0 };

    (void)d_test_suite_test(_suite,
                            "a frame's settings as facts");
    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TEST_CHECK(_suite,
                 ( (d_option_env_declare_all(&env,
                                             rows,
                                             3u).is_ok) &&
                   (d_option_env_set_scopes(&env,
                                            scopes,
                                            1u).is_ok) ));
    D_TEST_CHECK(_suite,
                 ( (d_option_env_assign_from(&env,
                                             "depth",
                                             5u,
                                             "7",
                                             1u,
                                             D_OPTION_ENV_SOURCE_FILE)
                       .is_ok)                                 &&
                   (d_option_env_put(&env,
                                     "mode=fast|safe").is_ok)  &&
                   (d_option_env_put(&env,
                                     "inner.depth=unbounded").is_ok) ));

    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_json_machine()->begin(&state);
    D_TEST_CHECK(_suite,
                 d_option_env_describe(&env,
                                       &sink,
                                       0u) == 0);
    d_desc_json_machine()->end(&state);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(
            &out,
            "{\"depth\":{\"value\":7,\"source\":\"file\",\"default\":5,"
            "\"kind\":\"int\",\"help\":\"how deep\"},"
            "\"mode\":{\"value\":{\"fast\":true,\"safe\":true},\"source\":"
            "\"program\",\"default\":{\"safe\":true},\"kind\":\"flags\"},"
            "\"plugin_search\":{\"value\":\"/usr/lib\",\"source\":\"default\","
            "\"default\":\"/usr/lib\",\"kind\":\"text\",\"refuses\":{\"file\":"
            "true,\"environment\":true,\"command_line\":true}}}"));

    // what it accepts, its layers, and the scope's own
    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    (void)d_desc_json_machine()->begin(&state);
    D_TEST_CHECK(_suite,
                 d_option_env_describe(&env,
                                       &sink,
                                       D_OPTION_ENV_DESC_ALL) == 0);
    d_desc_json_machine()->end(&state);
    D_TEST_CHECK(_suite,
                 ( (strstr(out.text,
                           "\"minimum\":1,\"maximum\":9,\"names\":"
                           "{\"unbounded\":-1}") != NULL)  &&
                   (strstr(out.text,
                           "\"layers\":{\"0\":{\"source\":\"file\","
                           "\"value\":7,\"in_force\":true},\"1\":{\"source\":"
                           "\"default\",\"value\":5,\"in_force\":false}}")
                    != NULL)                               &&
                   (strstr(out.text,
                           "\"inner\":{\"depth\":{\"value\":7,\"source\":"
                           "\"file\"") != NULL)            &&
                   (strstr(out.text,
                           "\"1\":{\"source\":\"program\",\"value\":"
                           "\"unbounded\",\"in_force\":false}") != NULL) ));

    // the state layer alone: the values
    d_desc_json_init(&state,
                     d_internal_tests_out_init(&out),
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    sink.layers = (1u << D_DESC_LAYER_STATE) | (1u << D_DESC_LAYER_CONTENTS);
    (void)d_desc_json_machine()->begin(&state);
    (void)d_option_env_describe(&env,
                                &sink,
                                0u);
    d_desc_json_machine()->end(&state);
    D_TEST_CHECK(
        _suite,
        d_internal_tests_out_is(
            &out,
            "{\"depth\":{\"value\":7},\"mode\":{\"value\":{\"fast\":true,"
            "\"safe\":true}},\"plugin_search\":{\"value\":\"/usr/lib\"}}"));

    // the describer form, and null arguments; the options show under the
    // contents layer (bit 7), so only where the default layers hold it
    D_TEST_CHECK(_suite,
                 d_desc_write_with(d_internal_tests_out_init(&out),
                                   NULL,
                                   d_option_env_describer,
                                   NULL,
                                   &env) == 0);
#if ((D_CFG_DESC_LAYERS >> 7) & 1)
    D_TEST_CHECK(_suite,
                 strstr(out.text,
                        "depth") != NULL);
#else
    D_TEST_CHECK(_suite,
                 strstr(out.text,
                        "depth") == NULL);
#endif  // (D_CFG_DESC_LAYERS >> 7) & 1
    D_TEST_CHECK(_suite,
                 ( (d_option_env_describe(NULL,
                                          &sink,
                                          0u) == -1) &&
                   (d_option_env_describe(&env,
                                          NULL,
                                          0u) == -1) ));
#else
    (void)d_test_suite_skip(_suite,
                            "the JSON machine is not built");
#endif

    return;
}


//==============================================================================
// 3.  THE SECTION
//==============================================================================

/*
d_tests_desc_machines
  The suite's third section: the block of desc_machines.h, and its tests, in
the module d_tests_desc opened, so it runs after it.
*/
void
d_tests_desc_machines(
    struct dj_test_suite* _suite
)
{
    // in desc's module, which d_tests_desc opened
    (void)d_test_suite_block(_suite,
                             "desc_machines");

    d_tests_desc_machines_text(_suite);
    d_tests_desc_machines_json(_suite);
    d_tests_desc_machines_collect(_suite);
    d_tests_desc_machines_lists(_suite);
    d_tests_desc_machines_options(_suite);
    d_tests_desc_machines_shape(_suite);
    d_tests_desc_machines_utf8(_suite);
    d_tests_desc_machines_frame(_suite);

    return;
}
