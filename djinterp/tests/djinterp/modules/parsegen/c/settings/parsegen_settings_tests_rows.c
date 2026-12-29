/*******************************************************************************
* djinterp [parsegen]                             parsegen_settings_tests_rows.c
*
* parsegen's settings suite: its fixtures, and the tests of both blocks,
* "rows" and "glr"; where the group is compiled out, the same tests, skipped.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parsegen/c/settings/parsegen_settings_tests_rows.c
* link(s):   /docs/djinterp/c/option/knob_and_option.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./parsegen_settings_tests.h"  // corresponding header

#if ( (D_INTERNAL_PARSEGEN_SETTINGS == 1)  &&                                  \
      defined(INT64_MAX) )


// D_TESTS_PARSEGEN_SETTINGS_ITEMS
//   constant: the diagnostics a fixture's sink holds.
#define D_TESTS_PARSEGEN_SETTINGS_ITEMS  64u

// D_TESTS_PARSEGEN_SETTINGS_TEXT
//   constant: the text a fixture's sink holds.
#define D_TESTS_PARSEGEN_SETTINGS_TEXT   4096u

// D_TESTS_PARSEGEN_SETTINGS_SPEC
//   constant: the fixture's spec: three symbols a rule, so `all` binarizes
// it, and a conflict, so `auto` does too.
#define D_TESTS_PARSEGEN_SETTINGS_SPEC   "s = s s s / \"x\"\n"

// D_TESTS_PARSEGEN_SETTINGS_INPUT
//   constant: the fixture's input, seven x, which the spec reads many ways.
#define D_TESTS_PARSEGEN_SETTINGS_INPUT  "xxxxxxx"

// dj_tests_parsegen_settings_fixture
//   struct: a parse's fixture: its spec's grammars and reader, the arena the
// reader and the parses live in, and a sink.
struct dj_tests_parsegen_settings_fixture
{
    struct dj_parsegen_grammar     spec;
    struct dj_parsegen_grammar     lowered;
    struct dj_parsegen_abnf_reader reader;
    struct dj_arena                arena;
    struct dj_parse_diag_sink      sink;
    struct dj_parse_diagnostic     items[D_TESTS_PARSEGEN_SETTINGS_ITEMS];
    char                           text[D_TESTS_PARSEGEN_SETTINGS_TEXT];
};


//==============================================================================
// FIXTURES
//==============================================================================

/*
d_tests_parsegen_settings_open
  Makes a registry of the test's own and registers the djin in it.
*/
bool
d_tests_parsegen_settings_open(
    struct dj_option_env_registry* _registry
)
{
    return ( (d_option_env_registry_init(_registry,
                                         "djinterp").is_ok)  &&
             (d_parsegen_register(_registry).is_ok)          );
}

/*
d_tests_parsegen_settings_close
  Takes the djin off its registry.
*/
void
d_tests_parsegen_settings_close(void)
{
    (void)d_parsegen_unregister();

    return;
}

/**
 * @brief Sets one variable of the process's environment, or removes it for
 *        NULL.
 *
 * @param[in] _name   the variable's name.
 * @param[in] _value  its value; NULL to remove it.
 */
static void
d_internal_putenv(
    const char* _name,
    const char* _value
)
{
#if defined(_WIN32)
    static char line[128] = {0};
    size_t      at        = 0u;

    // the name, as much as the line holds
    for (const char* c = _name; ( (*c) &&
                                  (at < sizeof(line) - 2u) ); ++c)
    {
        line[at++] = *c;
    }

    line[at++] = '=';

    // then the value
    for (const char* c = (_value) ? _value : "";
         ( (*c) &&
           (at < sizeof(line) - 1u) );
         ++c)
    {
        line[at++] = *c;
    }

    line[at] = '\0';
    (void)_putenv(line);
#else
    // set, or unset without a value
    if (_value)
    {
        (void)setenv(_name,
                     _value,
                     1);
    }
    else
    {
        (void)unsetenv(_name);
    }
#endif

    return;
}

/**
 * @brief A row's id in the djin as it stands.
 *
 * @param[in] _place  the row's place, d_parsegen_setting_<row>.
 * @return the id.
 */
static uint32_t
d_internal_id(
    uint32_t _place
)
{
    return D_OPTION_ENV_ID(d_parsegen_djin()->depth,
                           _place);
}

/**
 * @brief Whether the settings in force are the knobs' values.
 *
 * @param[in] _settings  the settings in force.
 * @return true where every one is its knob's.
 */
static bool
d_internal_knobs(
    const struct dj_parsegen_parse_settings* _settings
)
{
    return ( (_settings->binarize_from ==
              (uint32_t)D_CFG_PARSEGEN_GLR_BINARIZE_FROM)       &&
             (_settings->max_stack_nodes ==
              (uint32_t)D_PARSEGEN_PARSE_DEFAULT_NODES)         &&
             (_settings->max_forest_nodes ==
              (uint32_t)D_PARSEGEN_PARSE_DEFAULT_FOREST)        &&
             (_settings->max_empty_values ==
              (uint32_t)D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES)  &&
             (_settings->max_partials ==
              (uint32_t)D_PARSEGEN_PARSE_DEFAULT_PARTIALS)      &&
             (_settings->warnings == 1u)                        );
}

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/**
 * @brief Opens a parse's fixture: the spec read and made a reader, an arena
 *        and a sink.
 *
 * @param[out] _fixture  the fixture.
 * @return true on success.
 */
static bool
d_internal_fixture_open(
    struct dj_tests_parsegen_settings_fixture* _fixture
)
{
    const struct dj_arena_config config = d_arena_config_default();
    const char* const            spec   = D_TESTS_PARSEGEN_SETTINGS_SPEC;

    memset(_fixture,
           0,
           sizeof(*_fixture));
    d_parse_diag_sink_init(&_fixture->sink,
                           _fixture->items,
                           D_TESTS_PARSEGEN_SETTINGS_ITEMS,
                           _fixture->text,
                           D_TESTS_PARSEGEN_SETTINGS_TEXT);

    // the arena and the two grammars
    if ( (d_arena_init(&_fixture->arena,
                       &config) != D_MEM_OK)      ||
         (d_parsegen_grammar_init_heap(&_fixture->spec,
                                       0u,
                                       0u) != 0)  ||
         (d_parsegen_grammar_init_heap(&_fixture->lowered,
                                       0u,
                                       0u) != 0)  )
    {
        return false;
    }

    return ( (d_parsegen_abnf_read(&_fixture->spec,
                                   spec,
                                   strlen(spec),
                                   "spec",
                                   NULL,
                                   NULL) == 0)          &&
             (d_parsegen_abnf_finish(&_fixture->spec,
                                     NULL,
                                     &_fixture->arena,
                                     NULL) == 0)        &&
             (d_parsegen_abnf_reader_build(&_fixture->spec,
                                           &_fixture->lowered,
                                           NULL,
                                           0u,
                                           NULL,
                                           0u,
                                           &_fixture->arena,
                                           &_fixture->reader,
                                           NULL) == 0)  );
}

/**
 * @brief Closes a parse's fixture.
 *
 * @param[in,out] _fixture  the fixture.
 */
static void
d_internal_fixture_close(
    struct dj_tests_parsegen_settings_fixture* _fixture
)
{
    d_parsegen_grammar_release(&_fixture->spec);
    d_parsegen_grammar_release(&_fixture->lowered);
    d_arena_release(&_fixture->arena);

    return;
}

/**
 * @brief Parses the fixture's input, its sink emptied first.
 *
 * @param[in,out] _fixture  the fixture.
 * @param[in]     _options  the options; may be NULL.
 * @param[out]    _forest   receives the forest.
 * @return true where the parse ran.
 */
static bool
d_internal_parse(
    struct dj_tests_parsegen_settings_fixture* _fixture,
    const struct dj_parsegen_parse_options*    _options,
    struct dj_parsegen_forest*                 _forest
)
{
    d_parse_diag_sink_reset(&_fixture->sink);

    return (d_parsegen_parse_bytes(_fixture->reader.tables,
                                   D_TESTS_PARSEGEN_SETTINGS_INPUT,
                                   strlen(D_TESTS_PARSEGEN_SETTINGS_INPUT),
                                   _options,
                                   &_fixture->arena,
                                   _forest,
                                   &_fixture->sink) == 0);
}

/**
 * @brief How many warnings of a cap far from its stock value a sink holds.
 *
 * @param[in] _sink  the sink.
 * @return the count.
 */
static uint32_t
d_internal_extremes(
    const struct dj_parse_diag_sink* _sink
)
{
    uint32_t count = 0u;
    int32_t  at    = -1;

    // each warning, from just past the last
    do
    {
        at     = d_parse_diag_find(
                     _sink,
                     (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                     (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXTREME_OPTION,
                     (uint32_t)(at + 1));
        count += (at >= 0) ? 1u : 0u;
    } while (at >= 0);

    return count;
}

/**
 * @brief The slider a parse of the fixture runs with when it reads `_from`:
 *        1 and 2 as all, auto as all, as the spec has a conflict and a rule
 *        of three symbols, and never in a build without the walk.
 *
 * @param[in] _from  the slider read.
 * @return the slider the forest reports.
 */
static uint32_t
d_internal_resolved(
    uint32_t _from
)
{
    const uint32_t from = ( (_from < D_PARSEGEN_BINARIZE_ALL)  ||
                            (_from == D_PARSEGEN_BINARIZE_AUTO) )
                          ? D_PARSEGEN_BINARIZE_ALL : _from;

    return (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1)
           ? from : D_PARSEGEN_BINARIZE_NEVER;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP


//==============================================================================
// BLOCK "rows"
//==============================================================================

/*
d_tests_parsegen_settings_defaults
  The rows before anything binds them.
  Tests the following:
  - before the djin is registered, the settings in force are the knobs
  - the djin's rows verify
  - registered and unbound, glr_binarize_from reads its knob, from DEFAULT,
    and names the knob it is, as glr_max_forest does
  - the settings in force are still the knobs
*/
bool
d_tests_parsegen_settings_defaults(void)
{
    static struct dj_option_env_registry registry;
    struct dj_parsegen_parse_settings    before = {0};
    struct dj_parsegen_parse_settings    after  = {0};
    struct dj_option_env_value           value  = {0};

    d_parsegen_parse_settings(&before);
    D_TEST_REQUIRE(d_internal_knobs(&before));
    D_TEST_REQUIRE(d_option_env_verify(d_parsegen_djin()).is_ok);
    D_TEST_REQUIRE(d_tests_parsegen_settings_open(&registry));

    const uint32_t                  slider =
        d_internal_id((uint32_t)d_parsegen_setting_glr_binarize_from);
    const uint32_t                  forest =
        d_internal_id((uint32_t)d_parsegen_setting_glr_max_forest);
    const bool                      read   =
        d_option_env_get(d_parsegen_djin(),
                         D_OPTION_ENV_GLOBAL,
                         slider,
                         &value).is_ok;
    const struct dj_option_env_var* row    =
        d_option_env_var_at(d_parsegen_djin(),
                            slider);
    const struct dj_option_env_var* cap    =
        d_option_env_var_at(d_parsegen_djin(),
                            forest);

    d_parsegen_parse_settings(&after);
    d_tests_parsegen_settings_close();

    D_TEST_REQUIRE(read);
    D_TEST_REQUIRE(value.integer ==
                   (int64_t)D_CFG_PARSEGEN_GLR_BINARIZE_FROM);
    D_TEST_REQUIRE(value.source == D_OPTION_ENV_SOURCE_DEFAULT);
    D_TEST_REQUIRE( (row)        &&
                    (row->knob)  &&
                    (strcmp(row->knob,
                            "D_CFG_PARSEGEN_GLR_BINARIZE_FROM") == 0) );
    D_TEST_REQUIRE( (cap)        &&
                    (cap->knob)  &&
                    (strcmp(cap->knob,
                            "D_PARSEGEN_PARSE_DEFAULT_FOREST") == 0) );
    D_TEST_REQUIRE(d_internal_knobs(&after));

    return true;
}

/*
d_tests_parsegen_settings_sources
  A row bound from each source, by its full name.
  Tests the following:
  - a file's `parsegen.glr_max_forest = 1000`
  - the environment's DJINTERP_PARSEGEN_GLR_MAX_PARTIALS
  - the command line's `--parsegen.glr_binarize_from=all`
  - the settings in force follow each, and the rows unbound keep their knobs
*/
bool
d_tests_parsegen_settings_sources(void)
{
    static struct dj_option_env_registry registry;
    static char                          name[]   = "t";
    static char                          option[] =
        "--parsegen.glr_binarize_from=all";
    char* const                          argv[]   = { name, option, NULL };
    struct dj_parsegen_parse_settings    in_force = {0};
    struct dj_option_result              taken    = {0};
    size_t                               offset   = 0u;
    int                                  at       = 1;

    D_TEST_REQUIRE(d_tests_parsegen_settings_open(&registry));

    const bool file =
        d_option_env_registry_load(&registry,
                                   "parsegen.glr_max_forest = 1000\n",
                                   D_OPTION_ENV_SOURCE_FILE,
                                   &offset).is_ok;

    d_internal_putenv("DJINTERP_PARSEGEN_GLR_MAX_PARTIALS",
                      "77");

    const bool environment =
        d_option_env_registry_import(&registry,
                                     "DJINTERP_").is_ok;
    const int  command     =
        d_option_env_registry_take_option(&registry,
                                          2,
                                          argv,
                                          &at,
                                          &taken);

    d_internal_putenv("DJINTERP_PARSEGEN_GLR_MAX_PARTIALS",
                      NULL);
    d_parsegen_parse_settings(&in_force);
    d_tests_parsegen_settings_close();

    D_TEST_REQUIRE(file);
    D_TEST_REQUIRE(environment);
    D_TEST_REQUIRE(command == 1);
    D_TEST_REQUIRE(in_force.max_forest_nodes == 1000u);
    D_TEST_REQUIRE(in_force.max_partials == 77u);
    D_TEST_REQUIRE(in_force.binarize_from == D_PARSEGEN_BINARIZE_ALL);
    D_TEST_REQUIRE(in_force.max_stack_nodes ==
                   (uint32_t)D_PARSEGEN_PARSE_DEFAULT_NODES);
    D_TEST_REQUIRE(in_force.max_empty_values ==
                   (uint32_t)D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES);
    D_TEST_REQUIRE(in_force.warnings == 1u);

    return true;
}

/*
d_tests_parsegen_settings_standing
  Two sources on one row, and a forced value.
  Tests the following:
  - the command line holds over a file, whichever bound first
  - a forced value holds over both, and taking it off gives the command
    line's back
  - taking the command line's off gives the file's
*/
bool
d_tests_parsegen_settings_standing(void)
{
    static struct dj_option_env_registry registry;
    struct dj_parsegen_parse_settings    s[4]   = {{0}};
    struct dj_option_env_value           forced = {0};

    D_TEST_REQUIRE(d_tests_parsegen_settings_open(&registry));

    const uint32_t nodes =
        d_internal_id((uint32_t)d_parsegen_setting_glr_max_stack_nodes);

    memset(&forced,
           0,
           sizeof(forced));
    forced.kind    = D_OPTION_ENV_KIND_INT;
    forced.integer = 9000;

    (void)d_option_env_registry_put(&registry,
                                    "parsegen.glr_max_stack_nodes = 5000",
                                    D_OPTION_ENV_SOURCE_COMMAND_LINE);
    (void)d_option_env_registry_put(&registry,
                                    "parsegen.glr_max_stack_nodes = 3000",
                                    D_OPTION_ENV_SOURCE_FILE);
    d_parsegen_parse_settings(&s[0]);
    (void)d_option_env_set_value(d_parsegen_djin(),
                                 D_OPTION_ENV_GLOBAL,
                                 nodes,
                                 D_OPTION_ENV_SOURCE_OVERRIDE,
                                 &forced);
    d_parsegen_parse_settings(&s[1]);
    (void)d_option_env_unset_from(d_parsegen_djin(),
                                  D_OPTION_ENV_GLOBAL,
                                  nodes,
                                  D_OPTION_ENV_SOURCE_OVERRIDE);
    d_parsegen_parse_settings(&s[2]);
    (void)d_option_env_unset_from(d_parsegen_djin(),
                                  D_OPTION_ENV_GLOBAL,
                                  nodes,
                                  D_OPTION_ENV_SOURCE_COMMAND_LINE);
    d_parsegen_parse_settings(&s[3]);
    d_tests_parsegen_settings_close();

    D_TEST_REQUIRE(s[0].max_stack_nodes == 5000u);
    D_TEST_REQUIRE(s[1].max_stack_nodes == 9000u);
    D_TEST_REQUIRE(s[2].max_stack_nodes == 5000u);
    D_TEST_REQUIRE(s[3].max_stack_nodes == 3000u);

    return true;
}

/*
d_tests_parsegen_settings_named
  The slider's names, and the rows' ranges.
  Tests the following:
  - `NEVER`, in any case, is D_PARSEGEN_BINARIZE_NEVER, in force too, and
    is written back by its name; `auto` is D_PARSEGEN_BINARIZE_AUTO
  - 1 and 4294967295 are kept, the two ends of every row's range: the
    slider at 1 and glr_max_partials at 4294967295
  - 0 and 4294967296 are refused, and the row keeps its value
*/
bool
d_tests_parsegen_settings_named(void)
{
    static struct dj_option_env_registry registry;
    struct dj_parsegen_parse_settings    named     = {0};
    struct dj_parsegen_parse_settings    automatic = {0};
    struct dj_parsegen_parse_settings    ends      = {0};
    char                                 text[32]  = {0};

    D_TEST_REQUIRE(d_tests_parsegen_settings_open(&registry));

    const uint32_t                slider  =
        d_internal_id((uint32_t)d_parsegen_setting_glr_binarize_from);
    const bool                    never   =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_binarize_from = NEVER",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;
    const size_t                  written =
        d_option_env_format(d_parsegen_djin(),
                            D_OPTION_ENV_GLOBAL,
                            slider,
                            text,
                            sizeof(text));

    d_parsegen_parse_settings(&named);

    const bool                    autos   =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_binarize_from = auto",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;

    d_parsegen_parse_settings(&automatic);

    const bool                    low     =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_binarize_from = 1",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;
    const bool                    high    =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_max_partials = 4294967295",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;
    const struct dj_option_result zero    =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_max_partials = 0",
                                  D_OPTION_ENV_SOURCE_PROGRAM);
    const struct dj_option_result wide    =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_binarize_from = 4294967296",
                                  D_OPTION_ENV_SOURCE_PROGRAM);

    d_parsegen_parse_settings(&ends);
    d_tests_parsegen_settings_close();

    D_TEST_REQUIRE(never);
    D_TEST_REQUIRE( (written > 0u)  &&
                    (strcmp(text,
                            "never") == 0) );
    D_TEST_REQUIRE(named.binarize_from == D_PARSEGEN_BINARIZE_NEVER);
    D_TEST_REQUIRE(autos);
    D_TEST_REQUIRE(automatic.binarize_from == D_PARSEGEN_BINARIZE_AUTO);
    D_TEST_REQUIRE(low);
    D_TEST_REQUIRE(high);
    D_TEST_REQUIRE( (!zero.is_ok)  &&
                    (zero.payload.error ==
                     D_OPTION_STATUS_INVALID_ARGUMENT) );
    D_TEST_REQUIRE( (!wide.is_ok)  &&
                    (wide.payload.error ==
                     D_OPTION_STATUS_INVALID_ARGUMENT) );
    D_TEST_REQUIRE(ends.binarize_from == 1u);
    D_TEST_REQUIRE(ends.max_partials == 4294967295u);

    return true;
}


//==============================================================================
// BLOCK "glr"
//==============================================================================

/*
d_tests_parsegen_settings_parse
  Parses whose slider and forest cap options are 0, and parses that give
them.
  Tests the following:
  - with glr_binarize_from at all, a parse of zeroed options runs at all,
    where the build has the walk, and one asking never runs whole
  - with glr_max_forest at 5, a parse of zeroed options stops at the cap,
    and one giving the stock cap parses
*/
bool
d_tests_parsegen_settings_parse(void)
{
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
    static struct dj_option_env_registry             registry;
    static struct dj_tests_parsegen_settings_fixture fixture;
    struct dj_parsegen_parse_options                 options   = {0};
    struct dj_parsegen_forest                        forest    = {0};
    uint32_t                                         from[2]   = {0u, 0u};
    uint32_t                                         status[2] = {0u, 0u};

    D_TEST_REQUIRE(d_internal_fixture_open(&fixture));
    D_TEST_REQUIRE(d_tests_parsegen_settings_open(&registry));

    memset(&options,
           0,
           sizeof(options));
    options.flags = D_PARSEGEN_PARSE_QUIET;

    const bool all   =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_binarize_from = all",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;
    const bool first = d_internal_parse(&fixture,
                                        &options,
                                        &forest);

    from[0]               = forest.binarize_from;
    options.binarize_from = D_PARSEGEN_BINARIZE_NEVER;

    const bool second = d_internal_parse(&fixture,
                                         &options,
                                         &forest);

    from[1]               = forest.binarize_from;
    options.binarize_from = 0u;

    const bool cap   =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_max_forest = 5",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;
    const bool third = d_internal_parse(&fixture,
                                        &options,
                                        &forest);

    status[0]                = forest.status;
    options.max_forest_nodes = D_PARSEGEN_PARSE_STOCK_FOREST;

    const bool fourth = d_internal_parse(&fixture,
                                         &options,
                                         &forest);

    status[1] = forest.status;
    d_tests_parsegen_settings_close();
    d_internal_fixture_close(&fixture);

    D_TEST_REQUIRE(all);
    D_TEST_REQUIRE(first);
    D_TEST_REQUIRE(from[0] == d_internal_resolved(D_PARSEGEN_BINARIZE_ALL));
    D_TEST_REQUIRE(second);
    D_TEST_REQUIRE(from[1] == D_PARSEGEN_BINARIZE_NEVER);
    D_TEST_REQUIRE(cap);
    D_TEST_REQUIRE(third);
    D_TEST_REQUIRE(status[0] == (uint32_t)D_PARSEGEN_PARSE_LIMIT);
    D_TEST_REQUIRE(fourth);
    D_TEST_REQUIRE(status[1] == (uint32_t)D_PARSEGEN_PARSE_OK);

    return true;
#else
    D_TEST_SKIP("a grammar cannot grow in this build "
                "(D_CFG_PARSEGEN_GRAMMAR_HEAP 0)");
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
}

/*
d_tests_parsegen_settings_warnings
  A row far from its stock value, and what a parse says of it.
  Tests the following:
  - glr_max_stack_nodes at 1 is one warning as a parse of zeroed options
    starts, which runs as asked and stops at the cap
  - none where glr_warnings is off, nor where the parse's flags hold
    D_PARSEGEN_PARSE_QUIET, nor where an option in the band holds over the
    row
*/
bool
d_tests_parsegen_settings_warnings(void)
{
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
    static struct dj_option_env_registry             registry;
    static struct dj_tests_parsegen_settings_fixture fixture;
    struct dj_parsegen_parse_options                 options  = {0};
    struct dj_parsegen_forest                        forest   = {0};
    uint32_t                                         heard[4] = {0u};
    uint32_t                                         status   = 0u;

    D_TEST_REQUIRE(d_internal_fixture_open(&fixture));
    D_TEST_REQUIRE(d_tests_parsegen_settings_open(&registry));

    memset(&options,
           0,
           sizeof(options));

    const bool low   =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_max_stack_nodes = 1",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;
    const bool first = d_internal_parse(&fixture,
                                        &options,
                                        &forest);

    heard[0]      = d_internal_extremes(&fixture.sink);
    status        = forest.status;
    options.flags = D_PARSEGEN_PARSE_QUIET;

    const bool second = d_internal_parse(&fixture,
                                         &options,
                                         &forest);

    heard[1]                = d_internal_extremes(&fixture.sink);
    options.flags           = 0u;
    options.max_stack_nodes = D_PARSEGEN_PARSE_STOCK_NODES;

    const bool third = d_internal_parse(&fixture,
                                        &options,
                                        &forest);

    heard[2]                = d_internal_extremes(&fixture.sink);
    options.max_stack_nodes = 0u;

    const bool off    =
        d_option_env_registry_put(&registry,
                                  "parsegen.glr_warnings = off",
                                  D_OPTION_ENV_SOURCE_PROGRAM).is_ok;
    const bool fourth = d_internal_parse(&fixture,
                                         &options,
                                         &forest);

    heard[3] = d_internal_extremes(&fixture.sink);
    d_tests_parsegen_settings_close();
    d_internal_fixture_close(&fixture);

    D_TEST_REQUIRE(low);
    D_TEST_REQUIRE(first);
    D_TEST_REQUIRE(heard[0] == 1u);
    D_TEST_REQUIRE(status == (uint32_t)D_PARSEGEN_PARSE_LIMIT);
    D_TEST_REQUIRE(second);
    D_TEST_REQUIRE(heard[1] == 0u);
    D_TEST_REQUIRE(third);
    D_TEST_REQUIRE(heard[2] == 0u);
    D_TEST_REQUIRE(off);
    D_TEST_REQUIRE(fourth);
    D_TEST_REQUIRE(heard[3] == 0u);

    return true;
#else
    D_TEST_SKIP("a grammar cannot grow in this build "
                "(D_CFG_PARSEGEN_GRAMMAR_HEAP 0)");
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
}

/*
d_tests_parsegen_settings_unregister
  The djin taken off its registry.
  Tests the following:
  - with the slider at all and the forest cap at 5 bound, then the djin
    taken off, the settings in force are the knobs, and a parse of zeroed
    options runs at the knob's slider and parses
  - a second unregister is refused, KEY_ABSENT
*/
bool
d_tests_parsegen_settings_unregister(void)
{
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
    static struct dj_option_env_registry             registry;
    static struct dj_tests_parsegen_settings_fixture fixture;
    struct dj_parsegen_parse_options                 options  = {0};
    struct dj_parsegen_forest                        forest   = {0};
    struct dj_parsegen_parse_settings                in_force = {0};

    D_TEST_REQUIRE(d_internal_fixture_open(&fixture));
    D_TEST_REQUIRE(d_tests_parsegen_settings_open(&registry));

    memset(&options,
           0,
           sizeof(options));
    options.flags = D_PARSEGEN_PARSE_QUIET;
    (void)d_option_env_registry_put(&registry,
                                    "parsegen.glr_binarize_from = all",
                                    D_OPTION_ENV_SOURCE_PROGRAM);
    (void)d_option_env_registry_put(&registry,
                                    "parsegen.glr_max_forest = 5",
                                    D_OPTION_ENV_SOURCE_PROGRAM);

    const bool                    off    = d_parsegen_unregister().is_ok;
    const struct dj_option_result again  = d_parsegen_unregister();

    d_parsegen_parse_settings(&in_force);

    const bool                    parsed = d_internal_parse(&fixture,
                                                            &options,
                                                            &forest);

    d_internal_fixture_close(&fixture);

    D_TEST_REQUIRE(off);
    D_TEST_REQUIRE( (!again.is_ok)  &&
                    (again.payload.error == D_OPTION_STATUS_KEY_ABSENT) );
    D_TEST_REQUIRE(d_internal_knobs(&in_force));
    D_TEST_REQUIRE(parsed);
    D_TEST_REQUIRE(forest.status == (uint32_t)D_PARSEGEN_PARSE_OK);
    D_TEST_REQUIRE(forest.binarize_from ==
                   d_internal_resolved(
                       (uint32_t)D_CFG_PARSEGEN_GLR_BINARIZE_FROM));

    return true;
#else
    D_TEST_SKIP("a grammar cannot grow in this build "
                "(D_CFG_PARSEGEN_GRAMMAR_HEAP 0)");
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
}

#else

// D_TESTS_PARSEGEN_SETTINGS_WITHOUT
//   constant: the reason each test gives where the group is compiled out.
#define D_TESTS_PARSEGEN_SETTINGS_WITHOUT                                      \
    "the settings group is compiled out (D_CFG_PARSEGEN_SETTINGS 0)"

/*
d_tests_parsegen_settings_open
  The fixture, where there is no group to fix: nothing opens.
*/
bool
d_tests_parsegen_settings_open(
    struct dj_option_env_registry* _registry
)
{
    (void)_registry;

    return false;
}

/*
d_tests_parsegen_settings_close
  Nothing was opened, so nothing closes.
*/
void
d_tests_parsegen_settings_close(void)
{
    return;
}

/*
d_tests_parsegen_settings_*
  Each test, skipped, saying why.
*/
bool
d_tests_parsegen_settings_defaults(void)
{
    D_TEST_SKIP(D_TESTS_PARSEGEN_SETTINGS_WITHOUT);
}

bool
d_tests_parsegen_settings_sources(void)
{
    D_TEST_SKIP(D_TESTS_PARSEGEN_SETTINGS_WITHOUT);
}

bool
d_tests_parsegen_settings_standing(void)
{
    D_TEST_SKIP(D_TESTS_PARSEGEN_SETTINGS_WITHOUT);
}

bool
d_tests_parsegen_settings_named(void)
{
    D_TEST_SKIP(D_TESTS_PARSEGEN_SETTINGS_WITHOUT);
}

bool
d_tests_parsegen_settings_parse(void)
{
    D_TEST_SKIP(D_TESTS_PARSEGEN_SETTINGS_WITHOUT);
}

bool
d_tests_parsegen_settings_warnings(void)
{
    D_TEST_SKIP(D_TESTS_PARSEGEN_SETTINGS_WITHOUT);
}

bool
d_tests_parsegen_settings_unregister(void)
{
    D_TEST_SKIP(D_TESTS_PARSEGEN_SETTINGS_WITHOUT);
}


#endif  // D_INTERNAL_PARSEGEN_SETTINGS && INT64_MAX
