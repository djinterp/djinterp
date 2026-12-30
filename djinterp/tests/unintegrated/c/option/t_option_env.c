/*******************************************************************************
* djinterp [option]                                               t_option_env.c
*
*   The machine environment's C harness (c/option/option_env.h): declaring,
* reading defaults, binding by value and by text, scopes, parent frames,
* scripts, getenv, writing values back as text, the two compactions, and a
* module's djin made from its tables, with a bool its build caps. A
* standalone program, as the other tests not yet in DTest are: it prints a
* line per group and one per failed check, ends with "N checks, M failed",
* and exits 0 only when nothing failed.
*
*   A model carries the bindings. d_tests_option_env_random binds, rebinds and
* unbinds random variables in random scopes of a child frame and its parent,
* by value and by text, through arenas small enough to compact over and over,
* and after every step reads every variable in every scope and holds it to a
* plain table that did the same.
*
*   The locale check runs under de_DE.UTF-8 and skips where it is not
* installed.
*
*
* requires:  C99 <--> C23
* path:      /tests/unintegrated/c/option/t_option_env.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <locale.h>   // setlocale, LC_NUMERIC
#include <stdbool.h>  // bool
#include <stdio.h>    // printf, snprintf
#include <stdlib.h>   // setenv, for a value set and empty
#include <string.h>   // memcmp, memcpy, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/dstdlib.h"               // d_setenv
#include "../../../../inc/djinterp/c/option/option_env.h"     // the environment
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"  // the report's stream
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MIN


// D_TESTS_OPTION_ENV_CHECK
//   macro: one check: counts it, and prints the expression and line on
// failure.
#define D_TESTS_OPTION_ENV_CHECK(expr)                                         \
    d_internal_option_env_check(((expr) ? 1 : 0),                              \
                                #expr,                                         \
                                __LINE__)

// D_TESTS_OPTION_ENV_STATUS
//   macro: a result's status.
#define D_TESTS_OPTION_ENV_STATUS(result)                                      \
    d_internal_option_env_status(result)

static size_t   dj_internal_option_env_checks;
static size_t   dj_internal_option_env_failures;
static uint64_t dj_internal_option_env_state = 0x2545F4914F6CDD1Du;

/**
 * @brief Counts one check, and reports it when it failed.
 *
 * @param[in] _ok          the check's outcome.
 * @param[in] _expression  the expression checked, as written.
 * @param[in] _line        its line.
 * @return whether it held.
 */
static
bool
d_internal_option_env_check(
    int         _ok,
    const char* _expression,
    int         _line
)
{
    ++dj_internal_option_env_checks;

    // a failed check is counted and named by its line
    if (_ok == 0)
    {
        ++dj_internal_option_env_failures;
        printf("    FAILED line %d: %s\n",
               _line,
               _expression);
    }

    return (_ok != 0);
}

/**
 * @brief A result's status: OK, or its error.
 *
 * @param[in] _result  the result.
 * @return the status.
 */
static
int32_t
d_internal_option_env_status(
    struct dj_option_result _result
)
{
    return d_option_result_status(&_result);
}

/**
 * @brief The next number of a repeatable random stream.
 *
 * @return the number.
 *
 * xorshift64*, from a fixed seed, so a failing run repeats.
 */
static
uint64_t
d_internal_option_env_next(void)
{
    dj_internal_option_env_state ^= dj_internal_option_env_state >> 12;
    dj_internal_option_env_state ^= dj_internal_option_env_state << 25;
    dj_internal_option_env_state ^= dj_internal_option_env_state >> 27;

    return dj_internal_option_env_state * 0x2545F4914F6CDD1Du;
}

// the harness's schema: one variable of each kind, and a second text
static const struct dj_option_env_name dj_internal_styles[] =
{
    { "text",     0 },
    { "json",     1 },
    { "markdown", 2 }
};

static const struct dj_option_env_name dj_internal_parts[] =
{
    { "none",     0x00 },
    { "language", 0x01 },
    { "compiler", 0x02 },
    { "os",       0x04 },
    { "posix",    0x08 },
    { "core",     0x07 },
    { "all",      0x0F }
};

static const struct dj_option_env_var dj_internal_schema[] =
{
    D_OPTION_ENV_BOOL("show_title",
                      1,
                      "whether the title is shown"),
    D_OPTION_ENV_INT("key_width",
                     24,
                     "the key column"),
    D_OPTION_ENV_REAL("ratio",
                      0.5,
                      "a real"),
    D_OPTION_ENV_TEXT("title",
                      "machine",
                      "the title"),
    D_OPTION_ENV_CHOICE("style",
                        dj_internal_styles,
                        0,
                        "the style"),
    D_OPTION_ENV_FLAGS("sections",
                       dj_internal_parts,
                       0x07,
                       "sections shown"),
    D_OPTION_ENV_TEXT("entry",
                      NULL,
                      "a template")
};

enum
{
    D_TESTS_SHOW_TITLE = 0,
    D_TESTS_KEY_WIDTH  = 1,
    D_TESTS_RATIO      = 2,
    D_TESTS_TITLE      = 3,
    D_TESTS_STYLE      = 4,
    D_TESTS_SECTIONS   = 5,
    D_TESTS_ENTRY      = 6,
    D_TESTS_VARS       = 7
};

static const char* const dj_internal_scopes[] = { "language", "compiler" };

D_OPTION_ENV_DECLARE(dj_tests_root_storage,
                     32,
                     16,
                     512);
D_OPTION_ENV_DECLARE(dj_tests_child_storage,
                     16,
                     0,
                     96);

/**
 * @brief A root frame over the harness's schema and scopes.
 *
 * @param[out]    _env      the frame.
 * @param[in,out] _storage  its storage.
 */
static
void
d_internal_option_env_root(
    struct dj_option_env*         _env,
    struct dj_tests_root_storage* _storage
)
{
    (void)D_OPTION_ENV_VIEW(_env,
                            *_storage);
    (void)d_option_env_declare_all(_env,
                                   dj_internal_schema,
                                   (uint32_t)(sizeof(dj_internal_schema) /
                                              sizeof(dj_internal_schema[0])));
    (void)d_option_env_set_scopes(_env,
                                  dj_internal_scopes,
                                  2u);

    return;
}

/**
 * @brief Whether a variable writes as the text expected.
 *
 * @param[in] _env       the frame.
 * @param[in] _scope     the scope.
 * @param[in] _var       the variable.
 * @param[in] _expected  the text.
 * @return 1 when it does, else 0.
 */
static
int
d_internal_option_env_text_is(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    const char*                 _expected
)
{
    char         buffer[128] = { 0 };
    const size_t length = d_option_env_format(_env,
                                              _scope,
                                              _var,
                                              buffer,
                                              sizeof(buffer));

    // a text that differs is shown beside the one expected
    if ( (length != strlen(_expected)) ||
         (strcmp(buffer,
                 _expected) != 0) )
    {
        printf("    var %u scope %u: got [%s], expected [%s]\n",
               (unsigned)_var,
               (unsigned)_scope,
               buffer,
               _expected);

        return 0;
    }

    return 1;
}

/*
d_tests_option_env_declarations
  Declaring variables: schemas, refusals and defaults.
  Tests the following:
  - a schema declares in order; names are found exactly
  - malformed declarations, duplicates and a full frame are refused
  - every default reads, a choice with its name
*/
static
void
d_tests_option_env_declarations(void)
{
    static const struct dj_option_env_name NONE[1] = { { "x", 1 } };
    static const struct dj_option_env_var  BAD[] =
    {
        D_OPTION_ENV_INT("9lives",
                         0,
                         NULL),
        D_OPTION_ENV_INT("has-dash",
                         0,
                         NULL),
        D_OPTION_ENV_INT("",
                         0,
                         NULL),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,
                         "nameless_choice",
                         NULL,
                         0u,
                         NULL,
                         0u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         NULL),
        D_OPTION_ENV_ROW(9,
                         "bad_kind",
                         NONE,
                         1u,
                         NULL,
                         0u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         NULL),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                         "bad_alias",
                         NULL,
                         0u,
                         NULL,
                         0u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         "a-b",
                         NULL,
                         NULL),
        D_OPTION_ENV_INT_RANGE("outside",
                               50,
                               0,
                               40,
                               NULL),
        D_OPTION_ENV_CHOICE("strange_choice",
                            NONE,
                            7,
                            NULL),
        D_OPTION_ENV_FLAGS("strange_flags",
                           NONE,
                           2,
                           NULL),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL,
                         "two",
                         NULL,
                         0u,
                         NULL,
                         0u,
                         NULL,
                         2,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         NULL),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                         "lost_list",
                         NULL,
                         0u,
                         NULL,
                         3u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         NULL),
        D_OPTION_ENV_INT("key_width",
                         0,
                         NULL),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                         "fresh",
                         NULL,
                         0u,
                         NULL,
                         0u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         "title",
                         NULL,
                         NULL)
    };
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_option_env_value   value = { 0 };

    printf("  declarations and defaults\n");

    d_internal_option_env_root(&env,
                               &storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_count(&env) == D_TESTS_VARS);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_find(&env,
                                               "style",
                                               5u).payload.value
                             == D_TESTS_STYLE);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_find(&env,
                                                "styl",
                                                4u).is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_find(&env,
                                                "STYLE",
                                                5u).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_find_scope(&env,
                                                     "compiler",
                                                     8u)
                             .payload.value == 2u);

    for (size_t i = 0u; i < sizeof(BAD) / sizeof(BAD[0]); ++i)
    {
        const int32_t expected = (i >= 11u)
            ? (int32_t)D_OPTION_STATUS_KEY_DUPLICATE
            : (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;

        D_TESTS_OPTION_ENV_CHECK(
            D_TESTS_OPTION_ENV_STATUS(d_option_env_declare(&env,
                                                           &BAD[i]))
            == expected);
    }

    // the defaults, each as its kind and as text
    D_TESTS_OPTION_ENV_CHECK(d_option_env_bool(&env,
                                               0u,
                                               D_TESTS_SHOW_TITLE));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 24);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_real(&env,
                                               0u,
                                               D_TESTS_RATIO)
                             == 0.5);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "machine") == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      D_TESTS_STYLE),
                                    "text") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_text(&env,
                                               0u,
                                               D_TESTS_ENTRY)
                             == NULL);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&env,
                                                2u,
                                                D_TESTS_SECTIONS,
                                                &value).is_ok)  &&
                              (value.integer == 0x07)           &&
                              (value.bound == 0)                &&
                              (value.kind == D_OPTION_ENV_KIND_FLAGS) );
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(d_option_env_get(&env,
                                                                        3u,
                                                                        0u,
                                                                        &value))
                             == (int32_t)D_OPTION_STATUS_KEY_ABSENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(d_option_env_get(&env,
                                                                        0u,
                                                                        99u,
                                                                        &value))
                             == (int32_t)D_OPTION_STATUS_KEY_ABSENT);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_kind_name(
                                        D_OPTION_ENV_KIND_FLAGS),
                                    "flags") == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_kind_name(0),
                                    "unknown")
                             == 0);

    return;
}

/*
d_tests_option_env_values
  Binding and reading each kind by value.
  Tests the following:
  - binding each kind by value, and reading it back, bound
  - a kind mismatch; a choice outside its values; flags outside their names
  - unbinding falls back to the default; unbinding twice is fine
  - every change moves the generation
*/
static
void
d_tests_option_env_values(void)
{
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_option_env_value   value = { 0 };

    printf("  binding by value\n");

    d_internal_option_env_root(&env,
                               &storage);

    const uint32_t generation = d_option_env_generation(&env);

    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_bool(&env,
                                                   0u,
                                                   D_TESTS_SHOW_TITLE,
                                                   false).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_generation(&env) != generation);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&env,
                                                  0u,
                                                  D_TESTS_KEY_WIDTH,
                                                  INT64_MIN).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_real(&env,
                                                   0u,
                                                   D_TESTS_RATIO,
                                                   -2.25).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_text(&env,
                                                   0u,
                                                   D_TESTS_TITLE,
                                                   "borrowed").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&env,
                                                  0u,
                                                  D_TESTS_STYLE,
                                                  2).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&env,
                                                  0u,
                                                  D_TESTS_SECTIONS,
                                                  0x09).is_ok);

    D_TESTS_OPTION_ENV_CHECK(!d_option_env_bool(&env,
                                                0u,
                                                D_TESTS_SHOW_TITLE));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == INT64_MIN);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_real(&env,
                                               0u,
                                               D_TESTS_RATIO)
                             == -2.25);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "borrowed") == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      D_TESTS_STYLE),
                                    "markdown") == 0);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&env,
                                                0u,
                                                D_TESTS_SECTIONS,
                                                &value).is_ok)  &&
                              (value.integer == 0x09)           &&
                              (value.bound == 1) );

    // refusals
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      D_TESTS_TITLE,
                                                      1))
        == (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_bool(&env,
                                                       0u,
                                                       D_TESTS_KEY_WIDTH,
                                                       true))
        == (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      D_TESTS_STYLE,
                                                      7))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      D_TESTS_SECTIONS,
                                                      0x10))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_text_copy(&env,
                                                            0u,
                                                            D_TESTS_RATIO,
                                                            "x",
                                                            1u))
        == (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      9u,
                                                      D_TESTS_KEY_WIDTH,
                                                      1))
        == (int32_t)D_OPTION_STATUS_KEY_ABSENT);

    // unbinding
    D_TESTS_OPTION_ENV_CHECK(d_option_env_unset(&env,
                                                0u,
                                                D_TESTS_KEY_WIDTH).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_unset(&env,
                                                0u,
                                                D_TESTS_KEY_WIDTH).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 24);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_is_bound(&env,
                                                    0u,
                                                    D_TESTS_KEY_WIDTH));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_is_bound(&env,
                                                   0u,
                                                   D_TESTS_RATIO));
    d_option_env_clear(&env);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_real(&env,
                                                 0u,
                                                 D_TESTS_RATIO)
                               == 0.5) &&
                              (env.set.count == 0u) );

    return;
}

/*
d_tests_option_env_scopes_and_frames
  Scopes, parent frames and the generation.
  Tests the following:
  - a scoped binding is seen in its scope only, ahead of the global one
  - a child sees its parent's bindings through its own; its own global
    binding comes before the parent's scoped one
  - the generation sums the chain
  - a frame with a child cannot take a parent; a cycle is refused; a
    child declares while it has room; detaching counts the child off
*/
static
void
d_tests_option_env_scopes_and_frames(void)
{
    struct dj_tests_root_storage  root_storage  = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_child_storage child_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          root = { 0 };
    struct dj_option_env          child = { 0 };

    printf("  scopes and frames\n");

    d_internal_option_env_root(&root,
                               &root_storage);
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_parent(&child,
                                                     &root).is_ok);

    // scopes, in the root
    (void)d_option_env_set_int(&root,
                               0u,
                               D_TESTS_KEY_WIDTH,
                               30);
    (void)d_option_env_set_int(&root,
                               2u,
                               D_TESTS_KEY_WIDTH,
                               40);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&root,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 30);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&root,
                                              1u,
                                              D_TESTS_KEY_WIDTH)
                             == 30);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&root,
                                              2u,
                                              D_TESTS_KEY_WIDTH)
                             == 40);

    // the child sees through, then overrides
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&child,
                                              2u,
                                              D_TESTS_KEY_WIDTH)
                             == 40);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_count(&child) == D_TESTS_VARS);

    const uint32_t generation = d_option_env_generation(&child);

    (void)d_option_env_set_int(&child,
                               0u,
                               D_TESTS_KEY_WIDTH,
                               50);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&child,
                                              2u,
                                              D_TESTS_KEY_WIDTH)
                             == 50);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&root,
                                              2u,
                                              D_TESTS_KEY_WIDTH)
                             == 40);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_generation(&child) != generation);

    const uint32_t before = d_option_env_generation(&child);

    (void)d_option_env_set_bool(&root,
                                0u,
                                D_TESTS_SHOW_TITLE,
                                false);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_generation(&child) != before);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_bool(&child,
                                                1u,
                                                D_TESTS_SHOW_TITLE));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_root(&child) == &root);

    // a frame with a child takes no parent; a cycle is refused; a child
    // with no room declares nothing
    D_TESTS_OPTION_ENV_CHECK(root.child_count == 1u);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_parent(&root,
                                                         &child))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_parent(&child,
                                                         &child))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(
        d_option_env_declare(&child,
                             &dj_internal_schema[0]).is_ok);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_declare(&child,
                                                      &dj_internal_schema[1]))
        == (int32_t)D_OPTION_STATUS_CAPACITY);
    d_option_env_detach(&child);
    D_TESTS_OPTION_ENV_CHECK( (root.child_count == 0u) &&
                              (child.depth == 0u) );

    return;
}

/**
 * @brief More of d_tests_option_env_text's checks, on its frame.
 *
 * @param[in,out] _env  the frame d_tests_option_env_text declared.
 *
 * Tests text, kept as it is and quoted with escapes; scopes, unsetting, and
 * statements that are not; flags no greedy choice of names covers; a buffer
 * too small.
 */
static
void
d_internal_option_env_text_more(
    struct dj_option_env* _env
)
{
    char small[6] = { 0 };

    // text, kept as it is, quoted with escapes
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(_env,
                                              "title =  two words ")
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(_env,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "two words") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(
                                 _env,
                                 "entry=\"{a};\\t\\\"b\\\"\\x41\\n\"").is_ok);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(_env,
                                                      0u,
                                                      D_TESTS_ENTRY),
                                    "{a};\t\"b\"A\n") == 0);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(_env,
                                               "entry=\"\\q\"").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(
                                 _env,
                                 "entry=\"\\\\\\'\\r|\\0hidden\"").is_ok);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(_env,
                                                      0u,
                                                      D_TESTS_ENTRY),
                                    "\\'\r|") == 0);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(_env,
                                               "entry=\"\\xZZ\"").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(_env,
                                               "entry=\"\\x4\"").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(_env,
                                               "entry=\"a\\\"").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(_env,
                                               "entry=\"open").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(_env,
                                               "entry=\"a\" b").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(_env,
                                              "key_width=\" 12 \"")
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(_env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 12);

    // scopes, unsetting, and statements that are not
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(_env,
                                              "compiler.key_width=7")
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_int(_env,
                                                2u,
                                                D_TESTS_KEY_WIDTH)
                               == 7) &&
                              (d_option_env_int(_env,
                                                1u,
                                                D_TESTS_KEY_WIDTH)
                               == 12) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(_env,
                                              " -compiler.key_width ")
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(_env,
                                              2u,
                                              D_TESTS_KEY_WIDTH)
                             == 12);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(_env,
                                                  "linker.key_width=1"))
        == (int32_t)D_OPTION_STATUS_KEY_ABSENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(_env,
                                                  "width=1"))
        == (int32_t)D_OPTION_STATUS_KEY_ABSENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(d_option_env_put(_env,
                                                                        "=1"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(_env,
                                                  "key_width 1"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(_env,
                                                  "-key_width=1"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(_env,
                                                  "key_width"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);

    // flags no greedy choice of names covers: the rest as a number
    {
        static const struct dj_option_env_name OVERLAP[] =
        {
            { "low",  0x3 },
            { "high", 0x6 }
        };
        static const struct dj_option_env_var  MASKED[] =
        {
            D_OPTION_ENV_FLAGS("masked",
                               OVERLAP,
                               0x7,
                               NULL)
        };
        struct dj_tests_root_storage other = D_OPTION_ENV_STORAGE_INIT;
        struct dj_option_env         flags = { 0 };

        (void)D_OPTION_ENV_VIEW(&flags,
                                other);
        (void)d_option_env_declare_all(&flags,
                                       MASKED,
                                       1u);
        D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&flags,
                                                               0u,
                                                               0u,
                                                               "low|0x4"));
        (void)d_option_env_put(&flags,
                               "masked=");
        D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&flags,
                                                               0u,
                                                               0u,
                                                               "0"));
    }

    // a buffer too small: truncated, terminated, the whole length returned
    D_TESTS_OPTION_ENV_CHECK(d_option_env_format(_env,
                                                 0u,
                                                 D_TESTS_TITLE,
                                                 small,
                                                 sizeof(small)) == 9u);
    D_TESTS_OPTION_ENV_CHECK(strcmp(small,
                                    "two w") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_format(_env,
                                                 0u,
                                                 D_TESTS_TITLE,
                                                 NULL,
                                                 0u) == 9u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_format(_env,
                                                 0u,
                                                 99u,
                                                 small,
                                                 sizeof(small)) == (size_t)-1);

    return;
}

/*
d_tests_option_env_text
  Reading every kind from text.
  Tests the following:
  - each kind's reader: bool words, integers in every base and at the
    extremes, reals in C's form, choices by name and by value, flags by
    names and numbers, absolute and relative
  - what each refuses
  - scoped names; "name" alone; "-name"
  - writing each back as text, and the round trip
*/
static
void
d_tests_option_env_text(void)
{
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };

    printf("  binding by text and writing as text\n");

    d_internal_option_env_root(&env,
                               &storage);

    // bools
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "show_title = OFF").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_SHOW_TITLE,
                                                           "false"));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "show_title=Yes").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_bool(&env,
                                               0u,
                                               D_TESTS_SHOW_TITLE));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "show_title=n").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "show_title").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_bool(&env,
                                               0u,
                                               D_TESTS_SHOW_TITLE));
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "show_title=maybe").is_ok);

    // integers
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "key_width=0x1F").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 31);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "key_width=-0b101").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == -5);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "key_width=0o17").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 15);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(
                                 &env,
                                 "key_width=-9223372036854775808").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(
                                 &env,
                                 0u,
                                 D_TESTS_KEY_WIDTH,
                                 "-9223372036854775808"));
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(
                                  &env,
                                  "key_width=9223372036854775808").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "key_width=12a").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "key_width=0x").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "key_width=").is_ok);

    // reals
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "ratio=1.5e2").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_real(&env,
                                               0u,
                                               D_TESTS_RATIO)
                             == 150.0);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_RATIO,
                                                           "150"));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "ratio=0.1").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_RATIO,
                                                           "0.1"));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "ratio=-inf").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "ratio=1,5").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "ratio=1e999").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "ratio=0x1p3").is_ok);

    // choices
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "style=JSON").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_STYLE,
                                                           "json"));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "style=2").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_STYLE,
                                                           "markdown"));
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "style=yaml").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "style=3").is_ok);

    // flags: absolute, relative, numbers; written greedily
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "sections=core,-os").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_SECTIONS)
                             == 0x03);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "sections=+posix").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(
                                 &env,
                                 0u,
                                 D_TESTS_SECTIONS,
                                 "language|compiler|posix"));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "sections=all -compiler").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_SECTIONS)
                             == 0x0D);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "sections=0x0F").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_SECTIONS,
                                                           "all"));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "sections=").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_SECTIONS,
                                                           "none"));
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "sections=core,bogus")
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "sections=0x10").is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "sections=core,+").is_ok);

    d_internal_option_env_text_more(&env);

    return;
}

/*
d_tests_option_env_scripts
  Running the statements of a script.
  Tests the following:
  - statements split at ';' and line breaks, comments to the line's end,
    quoted ';' and '#' kept
  - the count of statements done; the first failure stops it, with its
    offset, and what came before stays done
*/
static
void
d_tests_option_env_scripts(void)
{
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    size_t                       offset = 0u;

    printf("  scripts\n");

    d_internal_option_env_root(&env,
                               &storage);

    const struct dj_option_result done =
        d_option_env_load(&env,
                          "# a comment line\n"
                          "style=json; key_width = 30   # the key column\n"
                          "\n;;title=\"a;b\\\";#c\"\n"
                          "  -show_title\r\n"
                          "language.key_width=10",
                          &offset);

    D_TESTS_OPTION_ENV_CHECK( (done.is_ok) &&
                              (done.payload.value == 5u) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 30);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              1u,
                                              D_TESTS_KEY_WIDTH)
                             == 10);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "a;b\";#c") == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      D_TESTS_STYLE),
                                    "json") == 0);

    const struct dj_option_result failed =
        d_option_env_load(&env,
                          "key_width=40; style=bogus; key_width=50",
                          &offset);

    D_TESTS_OPTION_ENV_CHECK( (!failed.is_ok) &&
                              (offset == 14u) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 40);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_load(&env,
                                               "",
                                               NULL).payload.value
                             == 0u);

    return;
}

/*
d_tests_option_env_environment
  Importing from the environment.
  Tests the following:
  - getenv under a prefix, names upper-cased
  - a value refused is reported, and the rest still read
*/
static
void
d_tests_option_env_environment(void)
{
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };

    printf("  the process environment\n");

    d_internal_option_env_root(&env,
                               &storage);

    (void)d_setenv("DJTEST_KEY_WIDTH",
                   "33");
    (void)d_setenv("DJTEST_STYLE",
                   "markdown");
    (void)d_setenv("DJTEST_RATIO",
                   "oops");

    const struct dj_option_result result = d_option_env_import(&env,
                                                               "DJTEST_");

    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(result)
                             == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 33);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      D_TESTS_STYLE),
                                    "markdown") == 0);

    (void)d_unsetenv("DJTEST_RATIO");

    const struct dj_option_result clean = d_option_env_import(&env,
                                                              "DJTEST_");

    D_TESTS_OPTION_ENV_CHECK( (clean.is_ok) &&
                              (clean.payload.value == 2u) );

    return;
}

/*
d_tests_option_env_locale
  Reals under a locale whose decimal point is not '.'.
  Tests the following:
  - under a locale whose decimal point is ',', reals are still read and
    written in C's form, and the locale's own form is refused
*/
static
void
d_tests_option_env_locale(void)
{
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };

    printf("  reals under de_DE.UTF-8\n");

    // without the locale installed there is nothing to test
    if (setlocale(LC_NUMERIC,
                  "de_DE.UTF-8") == NULL)
    {
        printf("    (skipped: the locale is not installed)\n");

        return;
    }

    d_internal_option_env_root(&env,
                               &storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "ratio=2.75").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_real(&env,
                                               0u,
                                               D_TESTS_RATIO)
                             == 2.75);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_text_is(&env,
                                                           0u,
                                                           D_TESTS_RATIO,
                                                           "2.75"));
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&env,
                                               "ratio=2,75").is_ok);
    (void)setlocale(LC_NUMERIC,
                    "C");

    return;
}

#if (D_CFG_OPTION_THREADSAFE == 0)

/*
d_tests_option_env_arena
  The text arena and its compaction.
  Tests the following:
  - rebinding text over and over compacts the arena instead of filling it
  - a copy whose source is another binding's text survives the compaction
    its own allocation runs
  - text no compaction can make room for is BUFFER_TOO_SMALL, and the
    binding it would have replaced is kept
*/
static
void
d_tests_option_env_arena(void)
{
    struct dj_tests_root_storage  root_storage  = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_child_storage child_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          root = { 0 };
    struct dj_option_env          child = { 0 };
    char                          text[64] = { 0 };
    char                          big[200] = { 0 };

    printf("  the text arena\n");

    d_internal_option_env_root(&root,
                               &root_storage);
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    (void)d_option_env_set_parent(&child,
                                  &root);

    // 96 bytes of arena, rebound 500 times
    for (int i = 0; i < 500; ++i)
    {
        const int length = snprintf(text,
                                    sizeof(text),
                                    "title number %d",
                                    i);

        D_TESTS_OPTION_ENV_CHECK(d_option_env_set_text_copy(&child,
                                                            0u,
                                                            D_TESTS_TITLE,
                                                            text,
                                                            (size_t)length)
                                 .is_ok);
    }

    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "title number 499") == 0);

    // a copy of a copy, from inside the arena, near full
    (void)d_option_env_set_text_copy(&child,
                                     1u,
                                     D_TESTS_ENTRY,
                                     "0123456789012345678901234567890123456",
                                     37u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_text_copy(
                                 &child,
                                 2u,
                                 D_TESTS_ENTRY,
                                 d_option_env_text(&child,
                                                   1u,
                                                   D_TESTS_ENTRY) + 10,
                                 27u).is_ok);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      2u,
                                                      D_TESTS_ENTRY),
                                    "012345678901234567890123456") == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "title number 499") == 0);

    // a copy whose source moves in the compaction its own room needs
    d_option_env_clear(&child);
    (void)d_option_env_put(&child,
                           "title=AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA");
    (void)d_option_env_put(&child,
                           "language.entry="
                           "BBBBBCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC");
    (void)d_option_env_put(&child,
                           "title=short_one");
    D_TESTS_OPTION_ENV_CHECK(child.text_used == 92u);

    const uint32_t generation = d_option_env_generation(&child);

    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_text_copy(
                                 &child,
                                 2u,
                                 D_TESTS_ENTRY,
                                 d_option_env_text(&child,
                                                   1u,
                                                   D_TESTS_ENTRY) + 5,
                                 35u).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_generation(&child) != generation);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      2u,
                                                      D_TESTS_ENTRY),
                                    "CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC")
                             == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      1u,
                                                      D_TESTS_ENTRY),
                                    "BBBBBCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC")
                             == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "short_one") == 0);

    // a source that died with its binding is refused, not read
    const char* const dead = d_option_env_text(&child,
                                               2u,
                                               D_TESTS_ENTRY);

    (void)d_option_env_unset(&child,
                             2u,
                             D_TESTS_ENTRY);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_text_copy(&child,
                                                            0u,
                                                            D_TESTS_TITLE,
                                                            dead,
                                                            35u))
        == (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL);

    // too big even compacted
    memset(big,
           'x',
           sizeof(big));
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_text_copy(&child,
                                                            0u,
                                                            D_TESTS_TITLE,
                                                            big,
                                                            sizeof(big)))
        == (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "short_one") == 0);

    return;
}

#else

/*
d_tests_option_env_arena
  The text arena under D_CFG_OPTION_THREADSAFE 1 or 2, where a reader may
  hold any text a frame gives it: nothing in the arena moves.
  Tests the following:
  - rebinding appends: a pointer read before a rebinding still reads the
    text it was given
  - once the arena is full, text is refused with BUFFER_TOO_SMALL, and the
    binding it would have replaced is kept
  - a clear does not rewind the arena: a pointer read before it still reads
    its text, and the full arena still refuses
  - d_option_env_init starts the arena again
*/
static
void
d_tests_option_env_arena(void)
{
    struct dj_tests_root_storage  root_storage  = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_child_storage child_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          root = { 0 };
    struct dj_option_env          child = { 0 };
    struct dj_option_result       bound = { 0 };
    char                          text[64] = { 0 };
    const char*                   first = NULL;
    int                           refused = 0;

    printf("  the text arena, under a lock\n");

    d_internal_option_env_root(&root,
                               &root_storage);
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    (void)d_option_env_set_parent(&child,
                                  &root);

    // the first title, and what a reader holds of it
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_text_copy(&child,
                                                        0u,
                                                        D_TESTS_TITLE,
                                                        "title number 0",
                                                        14u).is_ok);
    first = d_option_env_text(&child,
                              0u,
                              D_TESTS_TITLE);
    D_TESTS_OPTION_ENV_CHECK( (first != NULL) &&
                              (strcmp(first,
                                      "title number 0") == 0) );

    // 96 bytes of arena: rebound until it is full
    for (int i = 1; (i < 500) && (refused == 0); ++i)
    {
        const int length = snprintf(text,
                                    sizeof(text),
                                    "title number %d",
                                    i);

        bound = d_option_env_set_text_copy(&child,
                                           0u,
                                           D_TESTS_TITLE,
                                           text,
                                           (size_t)length);

        // refused: the arena is full
        if (!bound.is_ok)
        {
            refused = i;
            D_TESTS_OPTION_ENV_CHECK(bound.payload.error ==
                                     (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL);
        }
    }

    D_TESTS_OPTION_ENV_CHECK(refused > 1);
    D_TESTS_OPTION_ENV_CHECK(strcmp(first,
                                    "title number 0") == 0);
    (void)snprintf(text,
                   sizeof(text),
                   "title number %d",
                   refused - 1);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&child,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    text) == 0);

    // a clear leaves the arena as it is
    d_option_env_clear(&child);
    D_TESTS_OPTION_ENV_CHECK(strcmp(first,
                                    "title number 0") == 0);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_set_text_copy(&child,
                                                         0u,
                                                         D_TESTS_TITLE,
                                                         text,
                                                         strlen(text)).is_ok);

    // init starts the arena again
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    (void)d_option_env_set_parent(&child,
                                  &root);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_text_copy(&child,
                                                        0u,
                                                        D_TESTS_TITLE,
                                                        text,
                                                        strlen(text)).is_ok);

    return;
}

#endif  // D_CFG_OPTION_THREADSAFE == 0

// dj_tests_option_env_slot
//   struct: one binding in the model - whether it is bound, and to what.
struct dj_tests_option_env_slot
{
    int     bound;
    int64_t integer;
    double  real;
    char    text[48];
};

// D_TESTS_SOURCES
//   constant: the sources a binding has, PROGRAM to OVERRIDE, and one more
// for the model's index 0, which DEFAULT holds and nothing binds.
#define D_TESTS_SOURCES  6

D_OPTION_ENV_DECLARE(dj_tests_random_root_storage,
                     48,
                     16,
                     512);
D_OPTION_ENV_DECLARE(dj_tests_random_child_storage,
                     24,
                     0,
                     96);

/**
 * @brief What the model says a variable reads as in a scope.
 *
 * @param[in]  _model   the model: frame, scope, variable and source.
 * @param[in]  _scope   the scope.
 * @param[in]  _var     the variable.
 * @param[out] _source  the source of the slot found.
 * @return the slot in force, or null when nothing binds it and the default
 *         holds.
 *
 * The highest source first; in it the child before the parent, and in each the
 * scoped binding before the global one.
 */
static
const struct dj_tests_option_env_slot*
d_internal_option_env_expect(
    struct dj_tests_option_env_slot _model[2][3][D_TESTS_VARS][D_TESTS_SOURCES],
    uint32_t                        _scope,
    uint32_t                        _var,
    int*                            _source
)
{
    // the highest source first
    for (int source = D_TESTS_SOURCES - 1; source >= 1; --source)
    {
        // in each source, the child before the parent
        for (int frame = 0; frame < 2; ++frame)
        {
            // in each frame, the scoped binding before the global one
            if ( (_scope != 0u) &&
                 (_model[frame][_scope][_var][source].bound != 0) )
            {
                *_source = source;

                return &_model[frame][_scope][_var][source];
            }

            // then the global one
            if (_model[frame][0][_var][source].bound != 0)
            {
                *_source = source;

                return &_model[frame][0][_var][source];
            }
        }
    }

    *_source = 0;

    return NULL;
}

/**
 * @brief One binding from a source, by the variable's own route.
 *
 * @param[in,out] _frame   the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _source  the source.
 * @param[in]     _roll    the random number the value comes from.
 * @param[out]    _next    the model's slot, as the binding would leave it.
 * @return the binding's result.
 *
 * A statement for key_width, a copy for text, a value for the rest.
 */
static
struct dj_option_result
d_internal_option_env_random_bind(
    struct dj_option_env*            _frame,
    uint32_t                         _scope,
    uint32_t                         _var,
    int32_t                          _source,
    uint64_t                         _roll,
    struct dj_tests_option_env_slot* _next
)
{
    struct dj_option_env_value value = { 0 };
    char                       statement[96] = { 0 };
    const char* const          scope = (_scope == 0u)
                                           ? ""
                                           : dj_internal_scopes[_scope - 1u];
    const char* const          dot   = (_scope == 0u) ? "" : ".";

    memset(&value,
           0,
           sizeof(value));
    value.kind = dj_internal_schema[_var].kind;

    switch (_var)
    {
        case D_TESTS_KEY_WIDTH:
            _next->integer = (int64_t)(_roll % 1000u);
            snprintf(statement,
                     sizeof(statement),
                     "%s%skey_width=%d",
                     scope,
                     dot,
                     (int)_next->integer);

            return d_option_env_put_from(_frame,
                                         statement,
                                         _source);
        case D_TESTS_TITLE:
        case D_TESTS_ENTRY:
        {
            const int length = snprintf(_next->text,
                                        sizeof(_next->text),
                                        "%u-%.*s",
                                        (unsigned)(_roll % 997u),
                                        (int)(_roll % 20u),
                                        "abcdefghijklmnopqrstuvwxyz");

            snprintf(statement,
                     sizeof(statement),
                     "%s%s%s",
                     scope,
                     dot,
                     dj_internal_schema[_var].name);

            return d_option_env_assign_from(_frame,
                                            statement,
                                            strlen(statement),
                                            _next->text,
                                            (size_t)length,
                                            _source);
        }
        case D_TESTS_RATIO:
            _next->real = (double)(_roll % 100u) / 4.0;
            value.real  = _next->real;
            break;
        case D_TESTS_STYLE:
            _next->integer = (int64_t)(_roll % 3u);
            value.integer  = _next->integer;
            break;
        case D_TESTS_SECTIONS:
            _next->integer = (int64_t)(_roll % 16u);
            value.integer  = _next->integer;
            break;
        default:
            _next->integer = (int64_t)(_roll % 2u);
            value.integer  = _next->integer;
            break;
    }

    return d_option_env_set_value(_frame,
                                  _scope,
                                  _var,
                                  _source,
                                  &value);
}

/**
 * @brief One random change to one frame, from one source, made to the model
 *        too when the frame took it.
 *
 * @param[in,out] _frames  the parent and the child.
 * @param[in,out] _model   the model.
 * @return 1 for a refusal other than for want of room, else 0.
 *
 * A frame may refuse for want of room - the child has fewer bindings and less
 * arena than the model can ask of it - and only for that.
 */
static
size_t
d_internal_option_env_random_step(
    struct dj_option_env*           _frames[2],
    struct dj_tests_option_env_slot _model[2][3][D_TESTS_VARS][D_TESTS_SOURCES]
)
{
    const int      frame  = (int)(d_internal_option_env_next() % 2u);
    const uint32_t scope  = (uint32_t)(d_internal_option_env_next() % 3u);
    const uint32_t var    = (uint32_t)(d_internal_option_env_next() %
                                       D_TESTS_VARS);
    const int32_t  source = 1 + (int32_t)(d_internal_option_env_next() %
                                          (D_TESTS_SOURCES - 1u));
    struct dj_tests_option_env_slot* const slot =
        &_model[frame][scope][var][source];
    const uint64_t                         roll = d_internal_option_env_next();
    struct dj_tests_option_env_slot        next = *slot;

    // a quarter of the time, unbind this source; now and then, every one
    if ((roll % 4u) == 0u)
    {
        (void)d_option_env_unset_from(_frames[frame],
                                      scope,
                                      var,
                                      source);
        slot->bound = 0;

        return 0u;
    }

    // now and then, unbind every source at once
    if ((roll % 23u) == 1u)
    {
        (void)d_option_env_unset(_frames[frame],
                                 scope,
                                 var);

        // the model forgets every source's binding too
        for (int s = 0; s < D_TESTS_SOURCES; ++s)
        {
            _model[frame][scope][var][s].bound = 0;
        }

        return 0u;
    }

    const struct dj_option_result result =
        d_internal_option_env_random_bind(_frames[frame],
                                          scope,
                                          var,
                                          source,
                                          roll,
                                          &next);

    // a binding the frame took, the model takes too
    if (result.is_ok)
    {
        next.bound = 1;
        *slot      = next;

        return 0u;
    }

    return ( (result.payload.error ==
              (int32_t)D_OPTION_STATUS_CAPACITY)        ||
             (result.payload.error ==
              (int32_t)D_OPTION_STATUS_VALUE_CAPACITY)  ||
             (result.payload.error ==
              (int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL) ) ? 0u : 1u;
}

/**
 * @brief Every variable in every scope, read through the child, against the
 *        model: its value, whether it is bound, and its source.
 *
 * @param[in] _child  the child frame.
 * @param[in] _model  the model: frame, scope, variable and source.
 * @return how many reads disagreed.
 */
static
size_t
d_internal_option_env_random_verify(
    const struct dj_option_env*     _child,
    struct dj_tests_option_env_slot _model[2][3][D_TESTS_VARS][D_TESTS_SOURCES]
)
{
    size_t wrong = 0u;

    // every variable in every scope, read through the child
    for (uint32_t scope = 0u; scope < 3u; ++scope)
    {
        for (uint32_t var = 0u; var < D_TESTS_VARS; ++var)
        {
            int                                          source   = 0;
            const struct dj_tests_option_env_slot* const expected =
                d_internal_option_env_expect(_model,
                                             scope,
                                             var,
                                             &source);
            const struct dj_option_env_var* const        decl =
                &dj_internal_schema[var];
            struct dj_option_env_value                   value = { 0 };
            int                                          ok = 0;

            (void)d_option_env_get(_child,
                                   scope,
                                   var,
                                   &value);

            switch (decl->kind)
            {
                case D_OPTION_ENV_KIND_REAL:
                    ok = (value.real == ((expected != NULL) ? expected->real
                                                            : decl->real));
                    break;
                case D_OPTION_ENV_KIND_TEXT:
                {
                    const char* const want = (expected != NULL)
                                                 ? expected->text
                                                 : decl->text;

                    ok = ( (want == NULL)
                               ? (value.text == NULL)
                               : ( (value.text != NULL) &&
                                   (strcmp(value.text,
                                           want) == 0) ) );
                    break;
                }
                default:
                    ok = (value.integer == ((expected != NULL)
                                                ? expected->integer
                                                : decl->integer));
                    break;
            }

            // a read that differs from the model in its value, binding or
            // source
            if ( (ok == 0)                                      ||
                 (value.bound != ((expected != NULL) ? 1 : 0))  ||
                 (value.source != (int32_t)source) )
            {
                ++wrong;
            }
        }
    }

    return wrong;
}

/*
d_tests_option_env_random
  Random binds, rebinds and unbinds against a model.
  Tests the following:
  - 20000 random binds, rebinds and unbinds from every source over a parent
    and a child, with arenas and value blocks small enough to compact many
    times, each followed by a full read - value, bound, source - against
    the model
*/
static
void
d_tests_option_env_random(void)
{
    static struct dj_tests_option_env_slot
                                         model[2][3][D_TESTS_VARS]
                                              [D_TESTS_SOURCES];
    struct dj_tests_random_root_storage  root_storage  =
                                             D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_random_child_storage child_storage =
                                             D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env                 root = { 0 };
    struct dj_option_env                 child = { 0 };
    struct dj_option_env*                frames[2] = { 0 };
    size_t                               wrong   = 0u;
    size_t                               first   = 0u;
    size_t                               refused = 0u;

    printf("  random bindings from every source against a model\n");

    (void)D_OPTION_ENV_VIEW(&root,
                            root_storage);
    (void)d_option_env_declare_all(&root,
                                   dj_internal_schema,
                                   (uint32_t)(sizeof(dj_internal_schema) /
                                              sizeof(dj_internal_schema[0])));
    (void)d_option_env_set_scopes(&root,
                                  dj_internal_scopes,
                                  2u);
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    (void)d_option_env_set_parent(&child,
                                  &root);
    frames[0] = &child;
    frames[1] = &root;
    memset(model,
           0,
           sizeof(model));

    // random changes, each followed by a read of everything
    for (size_t i = 0u; i < 20000u; ++i)
    {
        refused += d_internal_option_env_random_step(frames,
                                                     model);

        const size_t errors = d_internal_option_env_random_verify(&child,
                                                                  model);

        // the first step that went wrong is kept, to report
        if ( (errors != 0u) &&
             (wrong == 0u) )
        {
            first = i;
        }

        wrong += errors;
    }

    // wrong reads are shown, with the first step that made one
    if (wrong != 0u)
    {
        printf("    %lu wrong reads, the first at step %lu\n",
               (unsigned long)wrong,
               (unsigned long)first);
    }

    D_TESTS_OPTION_ENV_CHECK(wrong == 0u);
    D_TESTS_OPTION_ENV_CHECK(refused == 0u);
    D_TESTS_OPTION_ENV_CHECK(child.set.count <= 24u);

    return;
}

/**
 * @brief More of d_tests_option_env_sources's checks, on its frames.
 *
 * @param[in,out] _root   the root frame.
 * @param[in,out] _child  its child.
 * @param[in,out] _value  scratch for the values read.
 *
 * Tests that in one frame and one source the scoped binding holds, and across
 * frames of one source the inner frame's unscoped one before the outer's
 * scoped one; that unset takes every source's binding in the frame and nothing
 * else; that DEFAULT and a source past OVERRIDE are refused; the sources'
 * names.
 */
static
void
d_internal_option_env_sources_unset(
    struct dj_option_env*       _root,
    struct dj_option_env*       _child,
    struct dj_option_env_value* _value
)
{
    // in one frame and one source, the scoped binding; across frames of one
    // source, the inner frame's unscoped one before the outer's scoped one
    (void)d_option_env_set_int(_root,
                               1u,
                               D_TESTS_SECTIONS,
                               0x01);
    (void)d_option_env_set_int(_root,
                               0u,
                               D_TESTS_SECTIONS,
                               0x02);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(_child,
                                              1u,
                                              D_TESTS_SECTIONS)
                             == 0x01);
    (void)d_option_env_set_int(_child,
                               0u,
                               D_TESTS_SECTIONS,
                               0x04);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(_child,
                                              1u,
                                              D_TESTS_SECTIONS)
                             == 0x04);

    // unset takes every source's binding in the frame, and nothing else
    (void)d_option_env_unset(_root,
                             0u,
                             D_TESTS_KEY_WIDTH);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(_child,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 50);
    (void)d_option_env_unset(_child,
                             0u,
                             D_TESTS_KEY_WIDTH);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(_child,
                                                0u,
                                                D_TESTS_KEY_WIDTH,
                                                _value).is_ok)  &&
                              (_value->integer == 24)           &&
                              (_value->bound == 0)              &&
                              (_value->source ==
                               D_OPTION_ENV_SOURCE_DEFAULT)     &&
                              (_value->depth == D_OPTION_ENV_NONE) );

    // what no binding can come from
    _value->kind    = D_OPTION_ENV_KIND_INT;
    _value->integer = 1;
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_value(
                                     _child,
                                     0u,
                                     D_TESTS_KEY_WIDTH,
                                     D_OPTION_ENV_SOURCE_DEFAULT,
                                     _value))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put_from(_child,
                                                       "key_width=1",
                                                       D_OPTION_ENV_SOURCES))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_source_name(
                                        D_OPTION_ENV_SOURCE_COMMAND_LINE),
                                    "command line") == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_source_name(9),
                                    "unknown")
                             == 0);

    return;
}

/*
d_tests_option_env_sources
  Sources' standing, and removing a source's binding.
  Tests the following:
  - the source of the highest standing holds, whatever order the sources
    were applied in; among equals the inner frame, and in a frame the
    scoped binding
  - a source's binding removed gives back the next one's; unset removes
    every source's; DEFAULT and a source past OVERRIDE are refused
  - the value says its source and the binding frame's depth; the layers
    list every binding in the order they would take over
*/
static
void
d_tests_option_env_sources(void)
{
    struct dj_tests_root_storage  root_storage  = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_child_storage child_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          root = { 0 };
    struct dj_option_env          child = { 0 };
    struct dj_option_env_value    value = { 0 };
    struct dj_option_env_layer    layers[8] = { 0 };

    printf("  sources and standing\n");

    d_internal_option_env_root(&root,
                               &root_storage);
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    (void)d_option_env_set_parent(&child,
                                  &root);

    // the command line first, the environment and a file after: it holds
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put_from(
                                 &root,
                                 "key_width=10",
                                 D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put_from(
                                 &root,
                                 "key_width=20",
                                 D_OPTION_ENV_SOURCE_ENVIRONMENT).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put_from(
                                 &root,
                                 "key_width=30",
                                 D_OPTION_ENV_SOURCE_FILE).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&root,
                                                  0u,
                                                  D_TESTS_KEY_WIDTH,
                                                  40)
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&child,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 10);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_source(&child,
                                                 0u,
                                                 D_TESTS_KEY_WIDTH)
                             == D_OPTION_ENV_SOURCE_COMMAND_LINE);

    // the child's program binding does not beat the parent's command line
    (void)d_option_env_set_int(&child,
                               0u,
                               D_TESTS_KEY_WIDTH,
                               50);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&child,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 10);

    // an override beats it; removing the override gives it back
    (void)d_option_env_put_from(&child,
                                "key_width=60",
                                D_OPTION_ENV_SOURCE_OVERRIDE);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&child,
                                                0u,
                                                D_TESTS_KEY_WIDTH,
                                                &value).is_ok)  &&
                              (value.integer == 60)             &&
                              (value.source ==
                               D_OPTION_ENV_SOURCE_OVERRIDE)    &&
                              (value.depth == 1u) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put_from(
                                 &child,
                                 "-key_width",
                                 D_OPTION_ENV_SOURCE_OVERRIDE).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&child,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 10);

    // the layers, the one in force first, the default last
    D_TESTS_OPTION_ENV_CHECK(d_option_env_layers(&child,
                                                 0u,
                                                 D_TESTS_KEY_WIDTH,
                                                 layers,
                                                 8u) == 6u);
    D_TESTS_OPTION_ENV_CHECK( (layers[0].shown == 1)             &&
                              (layers[0].value.integer == 10)    &&
                              (layers[1].value.source ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT)  &&
                              (layers[2].value.source ==
                               D_OPTION_ENV_SOURCE_FILE)         &&
                              (layers[3].frame == &child)        &&
                              (layers[3].value.integer == 50)    &&
                              (layers[4].frame == &root)         &&
                              (layers[4].value.integer == 40)    &&
                              (layers[4].shown == 0)             &&
                              (layers[4].knob == NULL) );
    D_TESTS_OPTION_ENV_CHECK( (layers[5].frame == &root)                    &&
                              (layers[5].value.integer == 24)               &&
                              (layers[5].value.source ==
                               D_OPTION_ENV_SOURCE_DEFAULT)                 &&
                              (layers[5].value.bound == 0)                  &&
                              (layers[5].value.depth == D_OPTION_ENV_NONE)  &&
                              (layers[5].scope == D_OPTION_ENV_GLOBAL)      &&
                              (layers[5].shown == 0)                        &&
                              (layers[5].knob == NULL) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_layers(&child,
                                                 0u,
                                                 D_TESTS_KEY_WIDTH,
                                                 layers,
                                                 2u) == 6u);
    D_TESTS_OPTION_ENV_CHECK(layers[1].value.integer == 20);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_layers(&child,
                                                 0u,
                                                 99u,
                                                 NULL,
                                                 0u)
                             == (size_t)-1);

    // the command line's removed: the environment's holds
    (void)d_option_env_unset_from(&root,
                                  0u,
                                  D_TESTS_KEY_WIDTH,
                                  D_OPTION_ENV_SOURCE_COMMAND_LINE);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&child,
                                              0u,
                                              D_TESTS_KEY_WIDTH)
                             == 20);

    d_internal_option_env_sources_unset(&root,
                                        &child,
                                        &value);

    return;
}

/*
d_tests_option_env_deepest
  The depth limit of a chain of frames.
  Tests the following:
  - the deepest chain allowed, and one frame past it
*/
static
void
d_tests_option_env_deepest(void)
{
    D_OPTION_ENV_DECLARE(dj_tests_link_storage,
                         1,
                         0,
                         0);
    static struct dj_tests_link_storage links[D_OPTION_ENV_DEPTH_MAX + 2u];
    static struct dj_option_env         chain[D_OPTION_ENV_DEPTH_MAX + 2u];
    const uint32_t                      past = D_OPTION_ENV_DEPTH_MAX + 1u;

    for (uint32_t i = 0u; i <= past; ++i)
    {
        (void)D_OPTION_ENV_VIEW(&chain[i],
                                links[i]);

        // a chain as deep as allowed; the last frame is left a root
        if ( (i > 0u) &&
             (i < past) )
        {
            (void)d_option_env_set_parent(&chain[i],
                                          &chain[i - 1u]);
        }
    }

    D_TESTS_OPTION_ENV_CHECK(chain[D_OPTION_ENV_DEPTH_MAX].depth ==
                             D_OPTION_ENV_DEPTH_MAX);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_parent(
                                     &chain[past],
                                     &chain[D_OPTION_ENV_DEPTH_MAX]))
        == (int32_t)D_OPTION_STATUS_CAPACITY);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_root(&chain[D_OPTION_ENV_DEPTH_MAX])
                             == &chain[0]);

    return;
}

/*
d_tests_option_env_layered
  Variables and scopes a child frame declares.
  Tests the following:
  - a child declares variables and scopes of its own: their ids carry its
    depth, the root's are plain indices, and a name is found innermost
    first, an inner declaration hiding an outer one
  - the k-th visible variable, root first, and back; the declaring frame
  - a frame with declarations re-parented: its ids move with its depth, its
    bindings go, and its generation passes any it had
  - a frame's own name may lead a name it resolves
*/
static
void
d_tests_option_env_layered(void)
{
    static const struct dj_option_env_var MINE[] =
    {
        D_OPTION_ENV_INT("depth_only",
                         7,
                         "the child's own"),
        D_OPTION_ENV_TEXT("title",
                          "inner",
                          "hides the root's")
    };
    static const char* const              PARTS[] = { "phase" };
    D_OPTION_ENV_DECLARE(dj_tests_layer_storage,
                         16,
                         4,
                         64);
    struct dj_tests_root_storage  root_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_layer_storage mine_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          root = { 0 };
    struct dj_option_env          mine = { 0 };

    printf("  frames that declare\n");

    d_internal_option_env_root(&root,
                               &root_storage);
    (void)D_OPTION_ENV_VIEW(&mine,
                            mine_storage);
    (void)d_option_env_set_parent(&mine,
                                  &root);

    const struct dj_option_result first = d_option_env_declare_all(&mine,
                                                                   MINE,
                                                                   2u);
    const uint32_t depth_only = first.payload.value;
    const uint32_t title      = depth_only + 1u;

    D_TESTS_OPTION_ENV_CHECK( (first.is_ok) &&
                              (depth_only == (1u << 20)) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_scopes(&mine,
                                                     PARTS,
                                                     1u)
                             .payload.value == ((1u << 20) | 1u));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_find(&mine,
                                               "title",
                                               5u)
                             .payload.value == title);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_find(&root,
                                               "title",
                                               5u)
                             .payload.value == D_TESTS_TITLE);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&mine,
                                                      0u,
                                                      title),
                                    "inner") == 0);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&mine,
                                                      0u,
                                                      D_TESTS_TITLE),
                                    "machine") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&root,
                                              0u,
                                              depth_only) == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&mine,
                                              "phase.depth_only=8").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&mine,
                                              (1u << 20) | 1u,
                                              depth_only) == 8);
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_scope_name(&mine,
                                                            (1u << 20) | 1u),
                                    "phase") == 0);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_put(&root,
                                               "phase.key_width=1").is_ok);

    // the visible variables, root first
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_count(&mine) ==
                             D_TESTS_VARS + 2u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_id(&mine,
                                                 0u) == 0u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_id(&mine,
                                                 D_TESTS_VARS)
                             == depth_only);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_id(&mine,
                                                 D_TESTS_VARS + 2u)
                             == D_OPTION_ENV_NONE);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_index(&mine,
                                                    title)
                             == D_TESTS_VARS + 1u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_index(&root,
                                                    title)
                             == D_OPTION_ENV_NONE);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_frame(&mine,
                                                    title) == &mine);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_frame(&mine,
                                                    D_TESTS_STYLE)
                             == &root);

    // a frame's own name leads its names
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_set_name(&mine,
                                                    "no.dots").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_name(&mine,
                                                   "djin").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&mine,
                                              "djin.depth_only=9").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&mine,
                                              "djin.language.key_width=3")
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_int(&mine,
                                                0u,
                                                depth_only) == 9) &&
                              (d_option_env_int(&mine,
                                                1u,
                                                D_TESTS_KEY_WIDTH)
                               == 3) );

    // re-parented: its own ids move with its depth, its bindings go
    const uint32_t before = d_option_env_generation(&mine);

    d_option_env_detach(&mine);
    D_TESTS_OPTION_ENV_CHECK( (mine.depth == 0u) &&
                              (mine.set.count == 0u) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_generation(&mine) > before);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_find(&mine,
                                               "depth_only",
                                               10u)
                             .payload.value == 0u);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_find(&mine,
                                                "style",
                                                5u).is_ok);

    d_tests_option_env_deepest();

    return;
}

// dj_internal_formats
//   constant: the rows test's choice's names.
static const struct dj_option_env_name dj_internal_formats[] =
{
    { "text", 0 },
    { "json", 1 }
};

// dj_internal_later
//   constant: the rows test's values ruled but not built.
static const struct dj_option_env_name dj_internal_later[] =
{
    { "yaml", 2 },
    { "toml", 8 }
};

// dj_internal_bits
//   constant: the rows test's flag's names.
static const struct dj_option_env_name dj_internal_bits[] =
{
    { "a", 1 },
    { "b", 2 }
};

/*
d_tests_option_env_rows
  Rows: ranges, aliases, unbuilt values and knobs.
  Tests the following:
  - an INT's range, by value and by text, at its ends and past them
  - an alias finds the variable, binds it, and is read from getenv when the
    name is not set
  - a value ruled but not built is refused by name - a choice's, a flag's
    - and by value, as POLICY_REJECTED, where an unknown one is
    INVALID_ARGUMENT
  - a row whose default is a knob names the knob, and reads as the default
*/
static
void
d_tests_option_env_rows(void)
{
// D_TESTS_KNOB_WIDTH
//   constant: a knob a row's default names, for the rows below.
#define D_TESTS_KNOB_WIDTH 33
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT_RANGE("depth",
                               5,
                               1,
                               9,
                               "between 1 and 9"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                         "columns",
                         NULL,
                         0u,
                         NULL,
                         0u,
                         NULL,
                         80,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         "width",
                         NULL,
                         "renamed from width"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,
                         "format",
                         dj_internal_formats,
                         2u,
                         dj_internal_later,
                         1u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         "yaml is ruled, not built"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_FLAGS,
                         "bits",
                         dj_internal_bits,
                         2u,
                         dj_internal_later,
                         2u,
                         NULL,
                         1,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         "toml's bit is ruled, not built"),
        D_OPTION_ENV_INT_KNOB("knob_width",
                              D_TESTS_KNOB_WIDTH,
                              "from a knob")
    };
#undef D_TESTS_KNOB_WIDTH
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_option_env_value   value = { 0 };

    printf("  rows: ranges, aliases, unbuilt values, knobs\n");

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      ROWS,
                                                      5u).is_ok);

    // the range
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&env,
                                                  0u,
                                                  0u,
                                                  9).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&env,
                                                  0u,
                                                  0u,
                                                  1).is_ok);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      0u,
                                                      10))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "depth=0"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              0u) == 1);

    // the alias
    D_TESTS_OPTION_ENV_CHECK(d_option_env_find(&env,
                                               "width",
                                               5u)
                             .payload.value == 1u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "width=100").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              1u) == 100);
    (void)d_setenv("DJROWS_WIDTH",
                   "120");
    D_TESTS_OPTION_ENV_CHECK(d_option_env_import(&env,
                                                 "DJROWS_")
                             .payload.value == 1u);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&env,
                                                0u,
                                                1u,
                                                &value).is_ok)  &&
                              (value.integer == 120)            &&
                              (value.source ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT) );

    // ruled, not built: refused by name and by value, unlike the unknown
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "format=YAML"))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      2u,
                                                      2))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "format=xml"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "format=json").is_ok);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "bits=a,toml"))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      3u,
                                                      8))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      3u,
                                                      16))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "bits=a|b").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              3u) == 3);

    // the knob: its value is the default, its name is kept
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&env,
                                                0u,
                                                4u,
                                                &value).is_ok)  &&
                              (value.integer == 33)             &&
                              (value.source == D_OPTION_ENV_SOURCE_DEFAULT) );
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_var_at(&env,
                                                        4u)->knob,
                                    "D_TESTS_KNOB_WIDTH") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_var_at(&env,
                                                 0u)->knob == NULL);

    return;
}

// dj_internal_depths
//   constant: an int's named value, outside its range, as parse's depth
// guard has it.
static const struct dj_option_env_name dj_internal_depths[] =
{
    { "unbounded", (int64_t)0xFFFFFFFFu }
};

// dj_internal_never
//   constant: an int's value ruled but not built.
static const struct dj_option_env_name dj_internal_never[] =
{
    { "auto", -1 }
};

// D_TESTS_KNOB_DEPTH
//   constant: a knob for parse's depth guard, the named rows' default.
#define D_TESTS_KNOB_DEPTH     1000

// D_TESTS_KNOB_UNBOUNDED
//   constant: a knob for a value with no bound.
#define D_TESTS_KNOB_UNBOUNDED 0xFFFFFFFFu

// dj_internal_named_rows, dj_internal_named_bad
//   constants: the rows the named-value tests declare - parse's depth
// guard, one whose knob is the name, one with an unbuilt name - and two rows
// that cannot be declared.
static const struct dj_option_env_var dj_internal_named_rows[] =
{
    D_OPTION_ENV_INT_RANGE_KNOB_NAMED("max_depth",
                                      D_TESTS_KNOB_DEPTH,
                                      1,
                                      65535,
                                      dj_internal_depths,
                                      "or unbounded"),
    D_OPTION_ENV_INT_RANGE_KNOB_NAMED("open_depth",
                                      D_TESTS_KNOB_UNBOUNDED,
                                      1,
                                      65535,
                                      dj_internal_depths,
                                      "a knob that is a name"),
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                     "ruled_depth",
                     dj_internal_depths,
                     1u,
                     dj_internal_never,
                     1u,
                     NULL,
                     5,
                     1,
                     9,
                     0.0,
                     NULL,
                     NULL,
                     "auto is ruled, not built")
};
#undef D_TESTS_KNOB_DEPTH
#undef D_TESTS_KNOB_UNBOUNDED

static const struct dj_option_env_var dj_internal_named_bad[] =
{
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                     "no_names",
                     NULL,
                     1u,
                     NULL,
                     0u,
                     NULL,
                     5,
                     1,
                     9,
                     0.0,
                     NULL,
                     NULL,
                     NULL),
    D_OPTION_ENV_INT_RANGE_NAMED("outside",
                                 0,
                                 1,
                                 9,
                                 dj_internal_depths,
                                 NULL)
};

/*
d_tests_option_env_named_ints
  An INT's named values.
  Tests the following:
  - an INT's named value is read by name, in any case, or by its number,
    outside the range, from text and by value
  - it is written back by its name, and d_option_env_text gives it; a value
    with no name has no text and is written as a number
  - the range still holds for every other value
*/
static
void
d_tests_option_env_named_ints(void)
{
    const int64_t                unbounded = (int64_t)0xFFFFFFFFu;
    struct dj_tests_root_storage storage   = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    char                         text[32] = { 0 };

    printf("  named int values: text and values\n");

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      dj_internal_named_rows,
                                                      3u).is_ok);

    // the default, then the name, in any case, written back by name
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              0u) == 1000);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_text(&env,
                                               0u,
                                               0u) == NULL);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "max_depth=UnBounded")
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              0u) == unbounded);
    (void)d_option_env_format(&env,
                              0u,
                              0u,
                              text,
                              sizeof(text));
    D_TESTS_OPTION_ENV_CHECK(strcmp(text,
                                    "unbounded") == 0);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_text(&env,
                                                 0u,
                                                 0u) != NULL) &&
                              (strcmp(d_option_env_text(&env,
                                                        0u,
                                                        0u),
                                      "unbounded") == 0) );

    // the range holds for every other value; the name's number is taken
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "max_depth=65535").is_ok);
    (void)d_option_env_format(&env,
                              0u,
                              0u,
                              text,
                              sizeof(text));
    D_TESTS_OPTION_ENV_CHECK(strcmp(text,
                                    "65535") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_text(&env,
                                               0u,
                                               0u) == NULL);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "max_depth=65536"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "max_depth=0"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "max_depth=unbound"))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "max_depth=4294967295")
                             .is_ok);
    (void)d_option_env_format(&env,
                              0u,
                              0u,
                              text,
                              sizeof(text));
    D_TESTS_OPTION_ENV_CHECK(strcmp(text,
                                    "unbounded") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&env,
                                                  0u,
                                                  0u,
                                                  12).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_int(&env,
                                                  0u,
                                                  0u,
                                                  unbounded)
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      0u,
                                                      70000))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);

    return;
}

/*
d_tests_option_env_named_rules
  Named values from the environment, knobs and unbuilt names.
  Tests the following:
  - a named value read from the environment holds over the program's
    binding, and carries its name
  - a knob may be the named value, and the row's default reads as it
  - an INT's unbuilt name is refused by name and by value
  - a row naming no array of names, or with a default it does not accept,
    is not declared
*/
static
void
d_tests_option_env_named_rules(void)
{
    const int64_t                unbounded = (int64_t)0xFFFFFFFFu;
    struct dj_tests_root_storage storage   = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_option_env_value   value = { 0 };
    char                         text[32] = { 0 };

    printf("  named int values: sources, knobs, rules\n");

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      dj_internal_named_rows,
                                                      3u).is_ok);

    // from the environment, over the program's binding
    (void)d_setenv("DJNAMED_MAX_DEPTH",
                   "unbounded");
    (void)d_option_env_set_int(&env,
                               0u,
                               0u,
                               12);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_import(&env,
                                                 "DJNAMED_")
                             .payload.value == 1u);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&env,
                                                0u,
                                                0u,
                                                &value).is_ok)  &&
                              (value.integer == unbounded)      &&
                              (value.text != NULL)              &&
                              (strcmp(value.text,
                                      "unbounded") == 0)        &&
                              (value.source ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT) );

    // a knob that is the name: the default reads as it, and keeps the knob
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&env,
                                                0u,
                                                1u,
                                                &value).is_ok)  &&
                              (value.integer == unbounded)      &&
                              (value.source == D_OPTION_ENV_SOURCE_DEFAULT) );
    (void)d_option_env_format(&env,
                              0u,
                              1u,
                              text,
                              sizeof(text));
    D_TESTS_OPTION_ENV_CHECK(strcmp(text,
                                    "unbounded") == 0);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_var_at(&env,
                                                   1u) != NULL) &&
                              (strcmp(d_option_env_var_at(&env,
                                                          1u)->knob,
                                      "D_TESTS_KNOB_UNBOUNDED") == 0) );

    // ruled, not built: refused by name and by value, unlike the unknown
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put(&env,
                                                  "ruled_depth=AUTO"))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      2u,
                                                      -1))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_int(&env,
                                                      0u,
                                                      2u,
                                                      -2))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&env,
                                              "ruled_depth=unbounded")
                             .is_ok);

    // rows that cannot be declared
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_declare(&env,
                                                   &dj_internal_named_bad[0])
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_declare(&env,
                                                   &dj_internal_named_bad[1])
                             .is_ok);

    return;
}

// dj_internal_trip_rows
//   constant: a row of every kind, for writing what loads back.
static const struct dj_option_env_var dj_internal_trip_rows[] =
{
    D_OPTION_ENV_BOOL("flag",
                      0,
                      NULL),
    D_OPTION_ENV_INT("count",
                     0,
                     NULL),
    D_OPTION_ENV_INT_RANGE_NAMED("depth",
                                 1,
                                 1,
                                 9,
                                 dj_internal_depths,
                                 NULL),
    D_OPTION_ENV_REAL("ratio",
                      0.0,
                      NULL),
    D_OPTION_ENV_TEXT("title",
                      NULL,
                      NULL),
    D_OPTION_ENV_CHOICE("format",
                        dj_internal_formats,
                        0,
                        NULL),
    D_OPTION_ENV_FLAGS("bits",
                       dj_internal_bits,
                       0,
                       NULL)
};

/**
 * @brief Writes a variable as d_option_env_format_quoted does, loads the
 *        statement into a second frame as a script, and says whether the same
 *        value came back.
 *
 * @param[in]     _from  the frame written from.
 * @param[in,out] _to    the frame loaded into.
 * @param[in]     _var   the variable.
 * @return whether it came back: a real's bits, a text's bytes, the others'
 *         integers.
 */
static
bool
d_internal_option_env_trip(
    const struct dj_option_env* _from,
    struct dj_option_env*       _to,
    uint32_t                    _var
)
{
    char                       statement[160] = { 0 };
    struct dj_option_env_value want = { 0 };
    struct dj_option_env_value got = { 0 };
    const char* const          name = d_option_env_var_at(_from,
                                                          _var)->name;
    const size_t               size = strlen(name);
    const size_t               room = sizeof(statement) - size - 1u;

    memcpy(statement,
           name,
           size);
    statement[size] = '=';

    if ( (d_option_env_format_quoted(_from,
                                     0u,
                                     _var,
                                     statement + size + 1u,
                                     room) >= room)  ||
         (!d_option_env_load(_to,
                             statement,
                             NULL).is_ok)            ||
         (!d_option_env_get(_from,
                            0u,
                            _var,
                            &want).is_ok)            ||
         (!d_option_env_get(_to,
                            0u,
                            _var,
                            &got).is_ok) )
    {
        return false;
    }

    switch (want.kind)
    {
        case D_OPTION_ENV_KIND_REAL:
            return (memcmp(&want.real,
                           &got.real,
                           sizeof(double)) == 0);
        case D_OPTION_ENV_KIND_TEXT:
            return ( (want.text != NULL)  &&
                     (got.text != NULL)   &&
                     (strcmp(want.text,
                             got.text) == 0) );
        default:
            return (want.integer == got.integer);
    }
}

/*
d_tests_option_env_round_trip
  Writing and loading back every kind but TEXT.
  Tests the following:
  - what d_option_env_format_quoted writes loads back as the same value for
    every kind but TEXT: a bool, an int at both ends of int64_t, a named
    int, reals to the last bit, a choice, flags, and flags of none
*/
static
void
d_tests_option_env_round_trip(void)
{
    static const double REALS[] = { 0.1, -2.5e-300, 1e300,
                                    123456789.123456789, -0.0 };
    struct dj_tests_root_storage from_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_root_storage to_storage   = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         from = { 0 };
    struct dj_option_env         to = { 0 };

    printf("  writing what loads back: every kind\n");

    (void)D_OPTION_ENV_VIEW(&from,
                            from_storage);
    (void)D_OPTION_ENV_VIEW(&to,
                            to_storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&from,
                                                      dj_internal_trip_rows,
                                                      7u).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&to,
                                                      dj_internal_trip_rows,
                                                      7u).is_ok);

    (void)d_option_env_set_bool(&from,
                                0u,
                                0u,
                                true);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        0u));
    (void)d_option_env_set_int(&from,
                               0u,
                               1u,
                               INT64_MIN);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        1u));
    (void)d_option_env_set_int(&from,
                               0u,
                               1u,
                               INT64_MAX);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        1u));
    (void)d_option_env_put(&from,
                           "depth=unbounded");
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        2u));
    (void)d_option_env_set_int(&from,
                               0u,
                               2u,
                               7);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        2u));

    // each real goes out and comes back with its bits
    for (size_t i = 0u; i < sizeof(REALS) / sizeof(REALS[0]); ++i)
    {
        (void)d_option_env_set_real(&from,
                                    0u,
                                    3u,
                                    REALS[i]);
        D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                            &to,
                                                            3u));
    }

    (void)d_option_env_put(&from,
                           "format=json");
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        5u));
    (void)d_option_env_put(&from,
                           "bits=a|b");
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        6u));
    (void)d_option_env_set_int(&from,
                               0u,
                               6u,
                               0);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                        &to,
                                                        6u));

    return;
}

/*
d_tests_option_env_round_trip_text
  Writing and loading back text of every shape.
  Tests the following:
  - text loads back as it was whatever it holds: spaces inside or at an end,
    nothing, '#', ';', quotes, backslashes, line breaks, tabs, a control
    character, bytes past ASCII, a leading '=' or '-'
  - quotes only where they are needed: plain text, and text with a space
    inside, are written as d_option_env_format writes them
  - a null text writes nothing; a statement may have space around its '='
*/
static
void
d_tests_option_env_round_trip_text(void)
{
    static const char* const TEXTS[] =
    {
        "plain",       "two words",  " leading",      "trailing ", "",
        "a # b",       "a; b",       "say \"hi\"",    "back\\slash",
        "line\nbreak", "tab\tin",    "\x01" "ctl",    "\xC3\xBC" "ber",
        "=equals",     "-dash"
    };
    struct dj_tests_root_storage from_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_root_storage to_storage   = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         from = { 0 };
    struct dj_option_env         to = { 0 };
    char                         text[64] = { 0 };

    printf("  writing what loads back: text\n");

    (void)D_OPTION_ENV_VIEW(&from,
                            from_storage);
    (void)D_OPTION_ENV_VIEW(&to,
                            to_storage);
    (void)d_option_env_declare_all(&from,
                                   dj_internal_trip_rows,
                                   7u);
    (void)d_option_env_declare_all(&to,
                                   dj_internal_trip_rows,
                                   7u);

    // each text goes out quoted and comes back with its bytes
    for (size_t i = 0u; i < sizeof(TEXTS) / sizeof(TEXTS[0]); ++i)
    {
        (void)d_option_env_set_text(&from,
                                    0u,
                                    4u,
                                    TEXTS[i]);
        D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_trip(&from,
                                                            &to,
                                                            4u));
    }

    // quotes only where they are needed
    (void)d_option_env_set_text(&from,
                                0u,
                                4u,
                                "two words");
    (void)d_option_env_format_quoted(&from,
                                     0u,
                                     4u,
                                     text,
                                     sizeof(text));
    D_TESTS_OPTION_ENV_CHECK(strcmp(text,
                                    "two words") == 0);
    (void)d_option_env_set_text(&from,
                                0u,
                                4u,
                                "say \"hi\"\n");
    (void)d_option_env_format_quoted(&from,
                                     0u,
                                     4u,
                                     text,
                                     sizeof(text));
    D_TESTS_OPTION_ENV_CHECK(strcmp(text,
                                    "\"say \\\"hi\\\"\\n\"") == 0);
    (void)d_option_env_format(&from,
                              0u,
                              4u,
                              text,
                              sizeof(text));
    D_TESTS_OPTION_ENV_CHECK(strcmp(text,
                                    "say \"hi\"\n") == 0);

    // a null text writes nothing; space around '='
    (void)d_option_env_unset(&from,
                             0u,
                             4u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_format_quoted(&from,
                                                        0u,
                                                        4u,
                                                        text,
                                                        sizeof(text)) == 0u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_load(&to,
                                               "title = \" padded \"",
                                               NULL).is_ok);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_text(&to,
                                                 0u,
                                                 4u) != NULL) &&
                              (strcmp(d_option_env_text(&to,
                                                        0u,
                                                        4u),
                                      " padded ") == 0) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_load(&to,
                                               "count = 5",
                                               NULL).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&to,
                                              0u,
                                              1u) == 5);

    return;
}

// dj_internal_refusing_rows, dj_internal_refusing_bad
//   constants: a row that refuses the environment, as the kit's plugin search
// does when D_CFG_CLI_PLUGIN_VARIABLE is 0; one that refuses a file and the
// command line; and two rows that refuse what no row may.
static const struct dj_option_env_var dj_internal_refusing_rows[] =
{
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
                              "where code loads",
                              D_OPTION_ENV_REFUSES(
                                  D_OPTION_ENV_SOURCE_ENVIRONMENT)),
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_BOOL,
                              "strict",
                              NULL,
                              0u,
                              NULL,
                              0u,
                              NULL,
                              1,
                              INT64_MIN,
                              INT64_MAX,
                              0.0,
                              NULL,
                              NULL,
                              NULL,
                              D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_FILE) |
                              D_OPTION_ENV_REFUSES(
                                  D_OPTION_ENV_SOURCE_COMMAND_LINE))
};

static const struct dj_option_env_var dj_internal_refusing_bad[] =
{
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_INT,
                              "no_default",
                              NULL,
                              0u,
                              NULL,
                              0u,
                              NULL,
                              0,
                              INT64_MIN,
                              INT64_MAX,
                              0.0,
                              NULL,
                              NULL,
                              NULL,
                              D_OPTION_ENV_REFUSES(
                                  D_OPTION_ENV_SOURCE_DEFAULT)),
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_INT,
                              "no_source",
                              NULL,
                              0u,
                              NULL,
                              0u,
                              NULL,
                              0,
                              INT64_MIN,
                              INT64_MAX,
                              0.0,
                              NULL,
                              NULL,
                              NULL,
                              D_OPTION_ENV_REFUSES(6))
};

/*
d_tests_option_env_refused
  The sources a row refuses.
  Tests the following:
  - a source a row refuses fails by name, with POLICY_REJECTED, from the
    environment, a file, a statement and the command line alike, and leaves
    the value as it was
  - every other source still binds, an override among them
  - import reports the refusal, and reads the rest
  - a row that refuses DEFAULT, or a source past OVERRIDE, is not declared
*/
static
void
d_tests_option_env_refused(void)
{
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };

    printf("  sources a row refuses\n");

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      dj_internal_refusing_rows,
                                                      2u).is_ok);

    // the environment is refused, and import says so, reading the rest
    (void)d_setenv("DJREFUSE_PLUGIN_SEARCH",
                   "/tmp/elsewhere");
    (void)d_setenv("DJREFUSE_STRICT",
                   "false");
    struct dj_option_result result = d_option_env_import(&env,
                                                         "DJREFUSE_");
    D_TESTS_OPTION_ENV_CHECK( (!result.is_ok) &&
                              (result.payload.error ==
                               (int32_t)D_OPTION_STATUS_POLICY_REJECTED) );
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      0u),
                                    "/usr/lib") == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_source(&env,
                                                 0u,
                                                 0u) ==
                             D_OPTION_ENV_SOURCE_DEFAULT);
    D_TESTS_OPTION_ENV_CHECK( (!d_option_env_bool(&env,
                                                  0u,
                                                  1u)) &&
                              (d_option_env_source(&env,
                                                   0u,
                                                   1u) ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT) );

    // every other source binds plugin_search
    D_TESTS_OPTION_ENV_CHECK(d_option_env_load_from(&env,
                                                    "plugin_search=/opt/f",
                                                    D_OPTION_ENV_SOURCE_FILE,
                                                    NULL).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put_from(
                                 &env,
                                 "plugin_search=/c",
                                 D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok);
    D_TESTS_OPTION_ENV_CHECK( (strcmp(d_option_env_text(&env,
                                                        0u,
                                                        0u),
                                      "/c") == 0) &&
                              (d_option_env_source(&env,
                                                   0u,
                                                   0u) ==
                               D_OPTION_ENV_SOURCE_COMMAND_LINE) );

    // strict refuses a file and the command line, by name, value untouched
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_load_from(
                                     &env,
                                     "strict=true",
                                     D_OPTION_ENV_SOURCE_FILE,
                                     NULL))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_put_from(
                                     &env,
                                     "strict=true",
                                     D_OPTION_ENV_SOURCE_COMMAND_LINE))
        == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_bool(&env,
                                                0u,
                                                1u));
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put_from(
                                 &env,
                                 "strict=true",
                                 D_OPTION_ENV_SOURCE_OVERRIDE).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_bool(&env,
                                               0u,
                                               1u));

    // what no row may refuse
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_declare(&env,
                                                   &dj_internal_refusing_bad[0])
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(!d_option_env_declare(&env,
                                                   &dj_internal_refusing_bad[1])
                             .is_ok);

    return;
}

/*
d_tests_option_env_suggestions
  Suggestions for a mistyped name.
  Tests the following:
  - did you mean: a swap, a letter missing, one too many, one wrong, case;
    an alias; a scope's name when the scope is the part that fails
  - nothing for a name too far from every one, or a short name two away
*/
static
void
d_tests_option_env_suggestions(void)
{
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };

    printf("  did you mean\n");

    d_internal_option_env_root(&env,
                               &storage);

    const char* hint = d_option_env_suggest(&env,
                                            "stlye",
                                            5u);
    D_TESTS_OPTION_ENV_CHECK( (hint != NULL) &&
                              (strcmp(hint,
                                      "style") == 0) );
    hint = d_option_env_suggest(&env,
                                "key_with",
                                8u);
    D_TESTS_OPTION_ENV_CHECK( (hint != NULL) &&
                              (strcmp(hint,
                                      "key_width") == 0) );
    hint = d_option_env_suggest(&env,
                                "sectionss",
                                9u);
    D_TESTS_OPTION_ENV_CHECK( (hint != NULL) &&
                              (strcmp(hint,
                                      "sections") == 0) );
    hint = d_option_env_suggest(&env,
                                "RATIO",
                                5u);
    D_TESTS_OPTION_ENV_CHECK( (hint != NULL) &&
                              (strcmp(hint,
                                      "ratio") == 0) );
    hint = d_option_env_suggest(&env,
                                "compilr.title",
                                13u);
    D_TESTS_OPTION_ENV_CHECK( (hint != NULL) &&
                              (strcmp(hint,
                                      "compiler") == 0) );
    hint = d_option_env_suggest(&env,
                                "compiler.titel",
                                14u);
    D_TESTS_OPTION_ENV_CHECK( (hint != NULL) &&
                              (strcmp(hint,
                                      "title") == 0) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_suggest(&env,
                                                  "completely",
                                                  10u)
                             == NULL);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_suggest(&env,
                                                  "xy",
                                                  2u) == NULL);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_suggest(NULL,
                                                  "style",
                                                  5u) == NULL);

    return;
}

/*
d_tests_option_env_parts
  The parts that the calls above stand on, each by itself.
  Tests the following:
  - a name, counted, to its variable and scope; a name or a scope that no
    frame has is KEY_ABSENT
  - the distance suggestions are made by: case ignored, a swap one, a counted
    text, 63 characters measured and 64 not, and nothing at all far away
  - a scope is bound where any frame of the chain binds something in it
  - an assignment and a counted statement, each from its source; -name takes
    away its source's binding alone
  - where a statement ends: at ';', a line break or '#', none of them inside
    quotes, past an escaped quote, and at the text's end
  - an id's depth and place
*/
static
void
d_tests_option_env_parts(void)
{
    static const char             script[] =
        "a=\"x;y\\\";#\" ;b=1#c\nd=\"open;";
    struct dj_tests_root_storage  storage   = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_child_storage below     = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          env       = { 0 };
    struct dj_option_env          child     = { 0 };
    struct dj_option_env_value    value     = { 0 };
    uint32_t                      scope     = 9u;
    char                          name[65]  = { 0 };

    printf("  the parts\n");

    d_internal_option_env_root(&env,
                               &storage);
    (void)D_OPTION_ENV_VIEW(&child,
                            below);
    (void)d_option_env_set_parent(&child,
                                  &env);

    // names
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_resolve(&env,
                                                    "titles",
                                                    5u,
                                                    &scope).payload.value ==
                               D_TESTS_TITLE) &&
                              (scope == D_OPTION_ENV_GLOBAL) );
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_resolve(&child,
                                                    "compiler.style",
                                                    14u,
                                                    &scope).payload.value ==
                               D_TESTS_STYLE) &&
                              (scope == 2u) );
    D_TESTS_OPTION_ENV_CHECK( (D_TESTS_OPTION_ENV_STATUS(
                                   d_option_env_resolve(&env,
                                                        "compiler.nope",
                                                        13u,
                                                        &scope)) ==
                               (int32_t)D_OPTION_STATUS_KEY_ABSENT)  &&
                              (D_TESTS_OPTION_ENV_STATUS(
                                   d_option_env_resolve(&env,
                                                        "nope.style",
                                                        10u,
                                                        &scope)) ==
                               (int32_t)D_OPTION_STATUS_KEY_ABSENT)  &&
                              (D_TESTS_OPTION_ENV_STATUS(
                                   d_option_env_resolve(&env,
                                                        "",
                                                        0u,
                                                        &scope)) ==
                               (int32_t)D_OPTION_STATUS_KEY_ABSENT) );

    // distances
    memset(name,
           'n',
           64u);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_distance("style", "STLYE",
                                                     5u) == 1u)  &&
                              (d_option_env_distance("abc", "abcxyz",
                                                     3u) == 0u)  &&
                              (d_option_env_distance("abc", "ab",
                                                     2u) == 1u)  &&
                              (d_option_env_distance("", "",
                                                     0u) == 0u) );
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_distance(name, "n",
                                                     1u) == 9u)   &&
                              (d_option_env_distance(name + 1, name,
                                                     63u) == 0u)  &&
                              (d_option_env_distance(name + 1, name,
                                                     64u) == 9u)  &&
                              (d_option_env_distance(NULL, "n",
                                                     1u) == 9u) );

    // a scope with something in it
    D_TESTS_OPTION_ENV_CHECK( (!d_option_env_scope_is_bound(&env, 1u)) &&
                              (!d_option_env_scope_is_bound(&child, 1u)) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_assign(&env,
                                                 "language.style!",
                                                 14u,
                                                 "jsonx",
                                                 4u).is_ok);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_scope_is_bound(&env, 1u))    &&
                              (d_option_env_scope_is_bound(&child, 1u))  &&
                              (!d_option_env_scope_is_bound(&child, 2u)) );
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_get(&env,
                                                1u,
                                                D_TESTS_STYLE,
                                                &value).is_ok)  &&
                              (value.integer == 1)              &&
                              (value.source ==
                               (int32_t)D_OPTION_ENV_SOURCE_PROGRAM) );
    D_TESTS_OPTION_ENV_CHECK( (!d_option_env_assign(&env,
                                                    "language.style",
                                                    14u,
                                                    "bogus",
                                                    5u).is_ok) &&
                              (d_internal_option_env_text_is(&env,
                                                             1u,
                                                             D_TESTS_STYLE,
                                                             "json")) );

    // a counted statement, from two sources
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_put_n_from(
                                   &env,
                                   "key_width = 77;key_width=1",
                                   14u,
                                   D_OPTION_ENV_SOURCE_FILE).is_ok) &&
                              (d_option_env_put_n_from(
                                   &env,
                                   "key_width=88",
                                   12u,
                                   D_OPTION_ENV_SOURCE_PROGRAM).is_ok) );
    (void)d_option_env_get(&env,
                           0u,
                           D_TESTS_KEY_WIDTH,
                           &value);
    D_TESTS_OPTION_ENV_CHECK( (value.integer == 77) &&
                              (value.source ==
                               (int32_t)D_OPTION_ENV_SOURCE_FILE) );
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_put_n_from(
                                   &env,
                                   "-key_width",
                                   10u,
                                   D_OPTION_ENV_SOURCE_FILE).is_ok) &&
                              (d_option_env_int(&env,
                                                0u,
                                                D_TESTS_KEY_WIDTH) == 88) );

    // where each statement of the script ends
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_statement_end(script,
                                                          0u) == 12u)   &&
                              (script[12] == ';')                       &&
                              (d_option_env_statement_end(script,
                                                          13u) == 16u)  &&
                              (script[16] == '#')                       &&
                              (d_option_env_statement_end(script,
                                                          17u) == 18u)  &&
                              (script[18] == '\n')                      &&
                              (d_option_env_statement_end(script,
                                                          19u) ==
                               (sizeof(script) - 1u))                   &&
                              (d_option_env_statement_end(script,
                                                          12u) == 12u) );

    // an id, there and back
    D_TESTS_OPTION_ENV_CHECK( (D_OPTION_ENV_ID_DEPTH(
                                   D_OPTION_ENV_ID(255u,
                                                   5u)) == 255u)  &&
                              (D_OPTION_ENV_ID_INDEX(
                                   D_OPTION_ENV_ID(255u,
                                                   5u)) == 5u)    &&
                              (D_OPTION_ENV_ID_INDEX(
                                   D_OPTION_ENV_ID(0u,
                                                   0xFFFFFu)) ==
                               0xFFFFFu)                          &&
                              (D_OPTION_ENV_ID(0u,
                                               3u) == 3u) );

    return;
}

/*
d_tests_option_env_knob_rows
  Rows whose defaults are knobs, of the kinds with a range or names.
  Tests the following:
  - an int in a range, a choice and flags each read their knob's value, name
    the knob, and hold what is bound to the row's range or names
*/
static
void
d_tests_option_env_knob_rows(void)
{
// D_TESTS_KNOB_DEPTH, D_TESTS_KNOB_STYLE, D_TESTS_KNOB_PARTS
//   constant: knobs the rows below take their defaults from.
#define D_TESTS_KNOB_DEPTH 4
#define D_TESTS_KNOB_STYLE 2
#define D_TESTS_KNOB_PARTS 0x03
    static const struct dj_option_env_var rows[] =
    {
        D_OPTION_ENV_INT_RANGE_KNOB("depth",
                                    D_TESTS_KNOB_DEPTH,
                                    1,
                                    9,
                                    "between 1 and 9"),
        D_OPTION_ENV_CHOICE_KNOB("style",
                                 dj_internal_styles,
                                 D_TESTS_KNOB_STYLE,
                                 "the style"),
        D_OPTION_ENV_FLAGS_KNOB("sections",
                                dj_internal_parts,
                                D_TESTS_KNOB_PARTS,
                                "sections shown")
    };
#undef D_TESTS_KNOB_DEPTH
#undef D_TESTS_KNOB_STYLE
#undef D_TESTS_KNOB_PARTS
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env     = { 0 };

    printf("  rows with knobs\n");

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    (void)d_option_env_declare_all(&env,
                                   rows,
                                   3u);
    D_TESTS_OPTION_ENV_CHECK( (strcmp(rows[0].knob,
                                      "D_TESTS_KNOB_DEPTH") == 0)  &&
                              (strcmp(rows[1].knob,
                                      "D_TESTS_KNOB_STYLE") == 0)  &&
                              (strcmp(rows[2].knob,
                                      "D_TESTS_KNOB_PARTS") == 0) );
    D_TESTS_OPTION_ENV_CHECK( (d_internal_option_env_text_is(&env,
                                                             0u,
                                                             0u,
                                                             "4"))         &&
                              (d_internal_option_env_text_is(&env,
                                                             0u,
                                                             1u,
                                                             "markdown"))  &&
                              (d_internal_option_env_text_is(
                                   &env,
                                   0u,
                                   2u,
                                   "language|compiler")) );
    D_TESTS_OPTION_ENV_CHECK( (!d_option_env_put(&env, "depth=10").is_ok)  &&
                              (d_option_env_put(&env, "depth=9").is_ok)    &&
                              (!d_option_env_put(&env,
                                                 "style=yaml").is_ok)      &&
                              (d_option_env_put(&env,
                                                "style=json").is_ok)       &&
                              (!d_option_env_put(&env,
                                                 "sections=me").is_ok)     &&
                              (d_option_env_put(&env,
                                                "sections=os").is_ok) );

    return;
}

/*
d_tests_option_env_hot_path
  The read cache and the generation.
  Tests the following:
  - a cache reads once, and again only when the chain's generation moves:
    a change in the frame or in its parent
  - a variable that does not exist caches as kind 0
*/
static
void
d_tests_option_env_hot_path(void)
{
    struct dj_tests_root_storage  root_storage  = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_child_storage child_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          root = { 0 };
    struct dj_option_env          child = { 0 };
    struct dj_option_env_cache    cache   = D_OPTION_ENV_CACHE_INIT;
    struct dj_option_env_cache    missing = D_OPTION_ENV_CACHE_INIT;

    printf("  reading on a hot path\n");

    d_internal_option_env_root(&root,
                               &root_storage);
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    (void)d_option_env_set_parent(&child,
                                  &root);

    D_TESTS_OPTION_ENV_CHECK(d_option_env_cached(&child,
                                                 0u,
                                                 D_TESTS_KEY_WIDTH,
                                                 &cache)
                             ->integer == 24);

    // the cache is what is read, until the generation moves
    cache.value.integer = 999;
    D_TESTS_OPTION_ENV_CHECK(d_option_env_cached(&child,
                                                 0u,
                                                 D_TESTS_KEY_WIDTH,
                                                 &cache)
                             ->integer == 999);
    (void)d_option_env_set_int(&root,
                               0u,
                               D_TESTS_KEY_WIDTH,
                               31);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_cached(&child,
                                                 0u,
                                                 D_TESTS_KEY_WIDTH,
                                                 &cache)
                             ->integer == 31);
    (void)d_option_env_set_int(&child,
                               0u,
                               D_TESTS_KEY_WIDTH,
                               32);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_cached(&child,
                                                 0u,
                                                 D_TESTS_KEY_WIDTH,
                                                 &cache)
                             ->integer == 32);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_cached(&child,
                                                 0u,
                                                 99u,
                                                 &missing)
                             ->kind == 0);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_cached(&child,
                                                 0u,
                                                 0u,
                                                 NULL)
                             == NULL);

    return;
}

/*
d_tests_option_env_default_layer
  The default as a setting's last layer.
  Tests the following:
  - a variable nothing binds has one layer: the default, in force, from its
    declaring frame, naming its knob
  - bound, the default is the last layer, still naming its knob, and the
    binding is the one in force
  - with no room the default is still counted
*/
static
void
d_tests_option_env_default_layer(void)
{
// D_TESTS_LAYER_KNOB
//   constant: the knob the layer's default names.
#define D_TESTS_LAYER_KNOB 17
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT_KNOB("knob_width",
                              D_TESTS_LAYER_KNOB,
                              "from a knob"),
        D_OPTION_ENV_CHOICE("format",
                            dj_internal_formats,
                            1,
                            "a choice")
    };
#undef D_TESTS_LAYER_KNOB
    struct dj_tests_root_storage  root_storage  = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_child_storage child_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          root = { 0 };
    struct dj_option_env          child = { 0 };
    struct dj_option_env_layer    layers[4] = { 0 };

    printf("  the default's layer\n");

    (void)D_OPTION_ENV_VIEW(&root,
                            root_storage);
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&root,
                                                      ROWS,
                                                      2u).is_ok);
    (void)d_option_env_set_parent(&child,
                                  &root);

    // nothing binds it: one layer, the default, in force
    D_TESTS_OPTION_ENV_CHECK(d_option_env_layers(&child,
                                                 0u,
                                                 0u,
                                                 layers,
                                                 4u)
                             == 1u);
    D_TESTS_OPTION_ENV_CHECK( (layers[0].shown == 1)           &&
                              (layers[0].frame == &root)       &&
                              (layers[0].value.integer == 17)  &&
                              (layers[0].value.source ==
                               D_OPTION_ENV_SOURCE_DEFAULT)    &&
                              (layers[0].value.bound == 0)     &&
                              (layers[0].knob != NULL)         &&
                              (strcmp(layers[0].knob,
                                      "D_TESTS_LAYER_KNOB") == 0) );

    // a choice's default carries its name
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_layers(&child,
                                                   0u,
                                                   1u,
                                                   layers,
                                                   4u) == 1u)  &&
                              (layers[0].value.text != NULL)   &&
                              (strcmp(layers[0].value.text,
                                      "json") == 0)            &&
                              (layers[0].knob == NULL) );

    // bound in the child: the binding first, the default last
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(&child,
                                              "knob_width=5").is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_layers(&child,
                                                 0u,
                                                 0u,
                                                 layers,
                                                 4u)
                             == 2u);
    D_TESTS_OPTION_ENV_CHECK( (layers[0].shown == 1)          &&
                              (layers[0].frame == &child)     &&
                              (layers[0].value.integer == 5)  &&
                              (layers[0].knob == NULL)        &&
                              (layers[1].shown == 0)          &&
                              (layers[1].frame == &root)      &&
                              (layers[1].value.source ==
                               D_OPTION_ENV_SOURCE_DEFAULT)   &&
                              (layers[1].knob != NULL) );

    // no room: counted all the same
    D_TESTS_OPTION_ENV_CHECK(d_option_env_layers(&child,
                                                 0u,
                                                 0u,
                                                 NULL,
                                                 0u)
                             == 2u);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_layers(&child,
                                                   0u,
                                                   0u,
                                                   layers,
                                                   1u) == 2u) &&
                              (layers[0].value.integer == 5) );

    return;
}

// dj_tests_reports
//   struct: what a report heard: how many, and the last one's record.
struct dj_tests_reports
{
    unsigned                    count;
    char                        name[64];
    char                        value[64];
    char                        setting[64];
    int32_t                     status;
    int32_t                     reason;
    int32_t                     source;
    uint32_t                    size;
    uint32_t                    var;
    const struct dj_option_env* frame;
};

/**
 * @brief A report hook that keeps the last failure's record.
 *
 * @param[out] _context  the record kept.
 * @param[in]  _report   the failure.
 */
static
void
d_internal_option_env_report(
    void*                              _context,
    const struct dj_option_env_report* _report
)
{
    struct dj_tests_reports* const heard = (struct dj_tests_reports*)_context;

    ++heard->count;
    (void)snprintf(heard->name,
                   sizeof(heard->name),
                   "%s",
                   _report->variable);
    (void)snprintf(heard->value,
                   sizeof(heard->value),
                   "%s",
                   _report->value);
    (void)snprintf(heard->setting,
                   sizeof(heard->setting),
                   "%s",
                   _report->setting);
    heard->status = _report->result.is_ok ? 0 : _report->result.payload.error;
    heard->reason = _report->reason;
    heard->source = _report->source;
    heard->size   = _report->size;
    heard->var    = _report->var;
    heard->frame  = _report->frame;

    return;
}

/*
d_tests_option_env_import_each
  Importing with a report of each failure.
  Tests the following:
  - each variable that fails is reported under the name read, with its text
    and status, and the rest are still bound
  - a variable read by its alias is reported by the alias's name
  - the result is import's: the first failure; a null report is import
*/
static
void
d_tests_option_env_import_each(void)
{
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT_RANGE("depth",
                               5,
                               1,
                               9,
                               "between 1 and 9"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                         "columns",
                         NULL,
                         0u,
                         NULL,
                         0u,
                         NULL,
                         80,
                         1,
                         200,
                         0.0,
                         "width",
                         NULL,
                         "renamed from width"),
        D_OPTION_ENV_CHOICE("format",
                            dj_internal_formats,
                            0,
                            "a choice")
    };
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_tests_reports      heard = { 0 };

    printf("  import, reporting each failure\n");

    memset(&heard,
           0,
           sizeof(heard));
    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      ROWS,
                                                      3u).is_ok);

    (void)d_setenv("DJEACH_DEPTH",
                   "12");
    (void)d_setenv("DJEACH_WIDTH",
                   "900");
    (void)d_setenv("DJEACH_FORMAT",
                   "json");

    struct dj_option_result result =
        d_option_env_import_each(&env,
                                 "DJEACH_",
                                 d_internal_option_env_report,
                                 &heard);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(result)
                             == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(heard.count == 2u);
    D_TESTS_OPTION_ENV_CHECK( (strcmp(heard.name,
                                      "DJEACH_WIDTH") == 0)  &&
                              (strcmp(heard.value,
                                      "900") == 0)           &&
                              (heard.status ==
                               (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT) );
    // the record: the setting by its name, where, from where, and why
    D_TESTS_OPTION_ENV_CHECK( (strcmp(heard.setting,
                                      "columns") == 0)           &&
                              (heard.frame == &env)              &&
                              (heard.var == 1u)                  &&
                              (heard.size ==
                               (uint32_t)sizeof(struct dj_option_env_report))
                                                                 &&
                              (heard.source ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT)  &&
                              (heard.reason ==
                               (int32_t)D_OPTION_ENV_REASON_RANGE) );
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_int(&env,
                                                0u,
                                                2u) == 1) &&
                              (d_option_env_source(&env,
                                                   0u,
                                                   2u) ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_source(&env,
                                                 0u,
                                                 0u) ==
                             D_OPTION_ENV_SOURCE_DEFAULT);

    // a null report is import
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_import_each(&env,
                                                          "DJEACH_",
                                                          NULL,
                                                          NULL))
        == D_TESTS_OPTION_ENV_STATUS(d_option_env_import(&env,
                                                         "DJEACH_")));

    (void)d_unsetenv("DJEACH_DEPTH");
    (void)d_unsetenv("DJEACH_WIDTH");
    (void)d_unsetenv("DJEACH_FORMAT");
    memset(&heard,
           0,
           sizeof(heard));
    result = d_option_env_import_each(&env,
                                      "DJEACH_",
                                      d_internal_option_env_report,
                                      &heard);
    D_TESTS_OPTION_ENV_CHECK( (result.is_ok)                &&
                              (result.payload.value == 0u)  &&
                              (heard.count == 0u) );

    return;
}

/**
 * @brief Checks one setting, then binds the same on a second frame, and asks
 *        that both answer alike.
 *
 * @param[in,out] _checked  the frame checked.
 * @param[in,out] _bound    the frame bound.
 * @param[in]     _name     the setting's name.
 * @param[in]     _value    its text.
 * @param[in]     _source   the source.
 * @param[in]     _written  the text the check should write; null to skip that
 *                          comparison.
 * @return 1 when they agree - the check binds nothing, and answers as binding
 *         does - else 0.
 */
static
int
d_internal_option_env_check_case(
    struct dj_option_env* _checked,
    struct dj_option_env* _bound,
    const char*           _name,
    const char*           _value,
    int32_t               _source,
    const char*           _written
)
{
    char                    buffer[32] = { 0 };
    struct dj_option_result checked = { 0 };
    const uint64_t          before  = d_option_env_generation(_checked);
    const size_t            length  = d_option_env_check_from(_checked,
                                                              _name,
                                                              strlen(_name),
                                                              _value,
                                                              strlen(_value),
                                                              _source,
                                                              buffer,
                                                              sizeof(buffer),
                                                              &checked,
                                                              NULL);
    const struct dj_option_result bound =
        d_option_env_assign_from(_bound,
                                 _name,
                                 strlen(_name),
                                 _value,
                                 strlen(_value),
                                 _source);
    int agree = ( (checked.is_ok == bound.is_ok) &&
                  (d_option_env_generation(_checked) == before) );

    if (checked.is_ok)
    {
        agree = ( (agree)                                         &&
                  (checked.payload.value == bound.payload.value)  &&
                  (length == strlen(buffer))                      &&
                  ( (_written == NULL) ||
                    (strcmp(buffer,
                            _written) == 0) ) );
    }
    else
    {
        agree = ( (agree)                                         &&
                  (checked.payload.error == bound.payload.error)  &&
                  (length == (size_t)-1)                          &&
                  (buffer[0] == '\0') );
    }

    // where the check and the binding differ, both are shown
    if (!agree)
    {
        printf("    check and bind differ: %s=%s from %d (%s)\n",
               _name,
               _value,
               (int)_source,
               buffer);
    }

    return agree;
}

/**
 * @brief More of d_tests_option_env_checking's checks, on its frame.
 *
 * @param[in,out] _checked  the frame d_tests_option_env_checking declared.
 *
 * Tests each refusal's status - a range, an unbuilt name, a refused source, an
 * unknown name - and that nothing is bound; that a buffer too small is
 * counted, cut and terminated, none at all counted, and a null buffer with
 * room refused.
 */
static
void
d_internal_option_env_checking_more(
    struct dj_option_env* _checked
)
{
    struct dj_option_result result = { 0 };
    char                    small[4] = { 0 };
    const int32_t           file = D_OPTION_ENV_SOURCE_FILE;
    struct dj_option_env*   checked = _checked;

    // the statuses themselves
    (void)d_option_env_check_from(checked,
                                  "depth",
                                  5u,
                                  "10",
                                  2u,
                                  file,
                                  NULL,
                                  0u,
                                  &result,
                                  NULL);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(result)
                             == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    (void)d_option_env_check_from(checked,
                                  "format",
                                  6u,
                                  "yaml",
                                  4u,
                                  file,
                                  NULL,
                                  0u,
                                  &result,
                                  NULL);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(result)
                             == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    (void)d_option_env_check_from(checked,
                                  "plugin_search",
                                  13u,
                                  "/x",
                                  2u,
                                  file,
                                  NULL,
                                  0u,
                                  &result,
                                  NULL);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(result)
                             == (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    (void)d_option_env_check_from(checked,
                                  "nothing",
                                  7u,
                                  "1",
                                  1u,
                                  file,
                                  NULL,
                                  0u,
                                  &result,
                                  NULL);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(result)
                             == (int32_t)D_OPTION_STATUS_KEY_ABSENT);

    // nothing was bound in the checked frame
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_source(checked,
                                                   0u,
                                                   0u) ==
                               D_OPTION_ENV_SOURCE_DEFAULT) &&
                              (d_option_env_int(checked,
                                                0u,
                                                0u) == 5) );

    // too small: counted, cut, terminated; no buffer at all is counted too
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_check_from(checked,
                                                       "title",
                                                       5u,
                                                       "abcdef",
                                                       6u,
                                                       file,
                                                       small,
                                                       sizeof(small),
                                                       &result,
                                                       NULL) == 6u)  &&
                              (result.is_ok)                         &&
                              (strcmp(small,
                                      "abc") == 0) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_check_from(checked,
                                                     "title",
                                                     5u,
                                                     "abcdef",
                                                     6u,
                                                     file,
                                                     NULL,
                                                     0u,
                                                     NULL,
                                                     NULL)
                             == 6u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_check_from(checked,
                                                     "title",
                                                     5u,
                                                     "abcdef",
                                                     6u,
                                                     file,
                                                     NULL,
                                                     4u,
                                                     &result,
                                                     NULL)
                             == (size_t)-1);

    return;
}

/*
d_tests_option_env_scoped_import
  Importing a scope's settings from scoped names.
  Tests the following:
  - with D_CFG_OPTION_ENV_SCOPED_IMPORT, a scope's settings are read from
    one name per scope and variable, made as an unscoped name is
    (DJSCOPED_SHELF_DEPTH for shelf.depth), and bound in that scope; a
    failure is reported under the setting's full name; without it, only
    unscoped names are read
  - two pairs that would make one name are refused when the second is
    declared, as a scope or as a variable: a scope's name and a variable's
    against another variable's name or alias, and two scopes against each
    other; the frame is as it was
*/
static
void
d_tests_option_env_scoped_import(void)
{
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT_RANGE("depth",
                               5,
                               1,
                               9,
                               "between 1 and 9"),
        D_OPTION_ENV_TEXT("title",
                          "plain",
                          "the title")
    };
    static const struct dj_option_env_var CLASH[] =
    {
        D_OPTION_ENV_INT("ring",
                         1,
                         "a ring"),
        D_OPTION_ENV_INT("shelf_ring",
                         2,
                         "the shelf's ring, unscoped"),
        D_OPTION_ENV_INT("b_ring",
                         3,
                         "a ring in b"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,
                         "other",
                         NULL,
                         0u,
                         NULL,
                         0u,
                         NULL,
                         0,
                         0,
                         9,
                         0.0,
                         "shelf_level",
                         NULL,
                         "its alias a scoped name"),
        D_OPTION_ENV_INT("level",
                         4,
                         "a level")
    };
    static const char* const SCOPES[]  = { "shelf", "cart" };
    static const char* const SHELF[]   = { "shelf" };
    static const char* const NESTED[]  = { "a", "a_b" };
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_root_storage other   = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_option_env         clash = { 0 };
    struct dj_tests_reports      heard = { 0 };

    printf("  a scope's settings from the environment\n");

    memset(&heard,
           0,
           sizeof(heard));
    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      ROWS,
                                                      2u).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_scopes(&env,
                                                     SCOPES,
                                                     2u).is_ok);
    uint32_t shelf = d_option_env_find_scope(&env,
                                             "shelf",
                                             5u).payload.value;
    uint32_t cart = d_option_env_find_scope(&env,
                                            "cart",
                                            4u).payload.value;

    (void)d_setenv("DJSCOPED_DEPTH",
                   "3");
    (void)d_setenv("DJSCOPED_SHELF_DEPTH",
                   "7");
    (void)d_setenv("DJSCOPED_CART_TITLE",
                   "trolley");
    (void)d_setenv("DJSCOPED_CART_DEPTH",
                   "12");

    struct dj_option_result result =
        d_option_env_import_each(&env,
                                 "DJSCOPED_",
                                 d_internal_option_env_report,
                                 &heard);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              D_OPTION_ENV_GLOBAL,
                                              0u)
                             == 3);

#if D_CFG_OPTION_ENV_SCOPED_IMPORT
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(result)
                             == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_int(&env,
                                                shelf,
                                                0u) == 7) &&
                              (d_option_env_source(&env,
                                                   shelf,
                                                   0u) ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT) );
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      cart,
                                                      1u),
                                    "trolley") == 0);
    // cart.depth was refused: it reads the global value, and says why
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              cart,
                                              0u) == 3);
    D_TESTS_OPTION_ENV_CHECK( (heard.count == 1u)          &&
                              (strcmp(heard.name,
                                      "DJSCOPED_CART_DEPTH")
                               == 0)                       &&
                              (strcmp(heard.setting,
                                      "cart.depth") == 0)  &&
                              (heard.reason ==
                               (int32_t)D_OPTION_ENV_REASON_RANGE) );
#else
    D_TESTS_OPTION_ENV_CHECK( (result.is_ok)                &&
                              (result.payload.value == 1u)  &&
                              (heard.count == 0u) );
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_int(&env,
                                                shelf,
                                                0u) == 3) &&
                              (strcmp(d_option_env_text(&env,
                                                        cart,
                                                        1u),
                                      "plain") == 0) );
#endif  // D_CFG_OPTION_ENV_SCOPED_IMPORT

    (void)d_unsetenv("DJSCOPED_DEPTH");
    (void)d_unsetenv("DJSCOPED_SHELF_DEPTH");
    (void)d_unsetenv("DJSCOPED_CART_TITLE");
    (void)d_unsetenv("DJSCOPED_CART_DEPTH");

    // one name for two settings: refused, whichever is declared second
    (void)D_OPTION_ENV_VIEW(&clash,
                            other);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&clash,
                                                      CLASH,
                                                      2u)
                             .is_ok);

#if D_CFG_OPTION_ENV_SCOPED_IMPORT
    // shelf.ring and shelf_ring
    D_TESTS_OPTION_ENV_CHECK( (D_TESTS_OPTION_ENV_STATUS(
                                   d_option_env_set_scopes(&clash,
                                                           SHELF,
                                                           1u))
                               == (int32_t)D_OPTION_STATUS_KEY_DUPLICATE) &&
                              (clash.scope_count == 0u) );

    // the scope first: the variable is refused, and the frame keeps two
    (void)D_OPTION_ENV_VIEW(&clash,
                            other);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare(&clash,
                                                  &CLASH[0]).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_scopes(&clash,
                                                     SHELF,
                                                     1u)
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK( (D_TESTS_OPTION_ENV_STATUS(
                                   d_option_env_declare(&clash,
                                                        &CLASH[1]))
                               == (int32_t)D_OPTION_STATUS_KEY_DUPLICATE) &&
                              (clash.var_count == 1u) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare(&clash,
                                                  &CLASH[4]).is_ok);

    // an alias: shelf.level and other's alias shelf_level
    D_TESTS_OPTION_ENV_CHECK( (D_TESTS_OPTION_ENV_STATUS(
                                   d_option_env_declare(&clash,
                                                        &CLASH[3]))
                               == (int32_t)D_OPTION_STATUS_KEY_DUPLICATE) &&
                              (clash.var_count == 2u) );

    // two scopes: a.b_ring and a_b.ring
    (void)D_OPTION_ENV_VIEW(&clash,
                            other);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_declare(&clash,
                                                    &CLASH[0])
                               .is_ok) &&
                              (d_option_env_declare(&clash,
                                                    &CLASH[2])
                               .is_ok) );
    D_TESTS_OPTION_ENV_CHECK( (D_TESTS_OPTION_ENV_STATUS(
                                   d_option_env_set_scopes(&clash,
                                                           NESTED,
                                                           2u))
                               == (int32_t)D_OPTION_STATUS_KEY_DUPLICATE) &&
                              (clash.scope_count == 0u) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_scopes(&clash,
                                                     NESTED,
                                                     1u)
                             .is_ok);
#else
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_scopes(&clash,
                                                     SHELF,
                                                     1u)
                             .is_ok);
    (void)NESTED;
#endif  // D_CFG_OPTION_ENV_SCOPED_IMPORT

    return;
}

// dj_tests_fake_env
//   struct: an environment of the test's own: names and values in pairs,
// and how many times it was asked.
struct dj_tests_fake_env
{
    const char* const* pairs;
    unsigned           count;
    unsigned           asked;
};

/**
 * @brief A reader over the fake environment, keeping fn_option_env_getenv's
 *        contract.
 *
 * @param[in]  _context  the fake environment.
 * @param[in]  _name     the variable's name.
 * @param[out] _value    its value.
 * @param[in]  _size     the buffer's room.
 * @param[out] _length   the value's length.
 * @return 1 when it is set, 0 when it is not, -1 when the buffer is too small
 *         (the length still given).
 */
static
int32_t
d_internal_option_env_fake(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
)
{
    struct dj_tests_fake_env* const fake =
        (struct dj_tests_fake_env*)_context;

    ++fake->asked;

    // the environment's pairs, a name then its value
    for (unsigned i = 0u; i < fake->count; ++i)
    {
        // the name asked for
        if (strcmp(fake->pairs[2u * i],
                   _name) == 0)
        {
            const size_t size = strlen(fake->pairs[2u * i + 1u]);

            *_length = size;

            // a value too long for the buffer is refused, as the contract has
            // it
            if (size >= _size)
            {
                return -1;
            }

            memcpy(_value,
                   fake->pairs[2u * i + 1u],
                   size + 1u);

            return 1;
        }
    }

    return 0;
}

// a frame beneath, with room for a variable of its own
D_OPTION_ENV_DECLARE(dj_tests_reader_child_storage,
                     16,
                     4,
                     96);

/*
d_tests_option_env_reader
  The frame's reader in place of getenv.
  Tests the following:
  - an import asks the frame's reader, not getenv; a frame beneath asks
    its parent's; null gives the frame back to the build's reader
  - a set, empty value is bound as empty; an unset one is not bound
  - a value as long as D_CFG_OPTION_ENV_VALUE_MAX, its NUL aside, is
    refused whole, for room, and reported by its length
  - the stock reader copies the environment's text, empty included, says
    unset, and gives the length a value needs when the room is too small;
    a name no variable can have is unset; a room too small, or a variable
    unset, is left as it was
*/
static
void
d_tests_option_env_reader(void)
{
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT("depth",
                         5,
                         "a depth"),
        D_OPTION_ENV_TEXT("title",
                          "plain",
                          "the title")
    };
    static const struct dj_option_env_var CHILD[] =
    {
        D_OPTION_ENV_INT("width",
                         1,
                         "the child's own")
    };
    static char                  longest[D_CFG_OPTION_ENV_VALUE_MAX + 1u];
    const char*                  pairs[8] = { 0 };
    struct dj_tests_fake_env     fake = { 0 };
    struct dj_tests_root_storage         storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_reader_child_storage child_storage =
                                             D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_option_env         child = { 0 };
    struct dj_tests_reports      heard = { 0 };
    char                         buffer[8] = { 0 };
    char                         expected[48] = { 0 };
    size_t                       length = 0u;

    printf("  a reader of the program's own for the environment\n");

    memset(longest,
           'x',
           sizeof(longest) - 1u);
    longest[sizeof(longest) - 1u] = '\0';
    pairs[0] = "DJFAKE_DEPTH";  pairs[1] = "8";
    pairs[2] = "DJFAKE_TITLE";  pairs[3] = "";
    pairs[4] = "DJFAKE_WIDTH";  pairs[5] = "5";
    pairs[6] = "DJLONG_TITLE";  pairs[7] = longest;
    fake.pairs = pairs;
    fake.count = 4u;
    fake.asked = 0u;

    (void)d_setenv("DJFAKE_DEPTH",
                   "2");

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      ROWS,
                                                      2u).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_getenv(&env,
                                                     d_internal_option_env_fake,
                                                     &fake).is_ok);
    struct dj_option_result result = d_option_env_import(&env,
                                                         "DJFAKE_");
    D_TESTS_OPTION_ENV_CHECK( (result.is_ok)                &&
                              (result.payload.value == 2u)  &&
                              (fake.asked != 0u) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              0u) == 8);
    D_TESTS_OPTION_ENV_CHECK( (strcmp(d_option_env_text(&env,
                                                        0u,
                                                        1u),
                                      "")
                               == 0) &&
                              (d_option_env_source(&env,
                                                   0u,
                                                   1u) ==
                               D_OPTION_ENV_SOURCE_ENVIRONMENT) );

    // a frame beneath asks its parent's reader
    (void)D_OPTION_ENV_VIEW(&child,
                            child_storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_parent(&child,
                                                     &env).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&child,
                                                      CHILD,
                                                      1u)
                             .is_ok);
    (void)d_option_env_import(&child,
                              "DJFAKE_");
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&child,
                                              0u,
                                              d_option_env_find(&child,
                                                                "width",
                                                                5u)
                                                  .payload.value) == 5);

    // too long to hold: refused whole, and said by its length
    memset(&heard,
           0,
           sizeof(heard));
    result = d_option_env_import_each(&env,
                                      "DJLONG_",
                                      d_internal_option_env_report,
                                      &heard);
    (void)snprintf(expected,
                   sizeof(expected),
                   "(%lu bytes)",
                   (unsigned long)(sizeof(longest) - 1u));
    D_TESTS_OPTION_ENV_CHECK( (D_TESTS_OPTION_ENV_STATUS(result) ==
                               (int32_t)D_OPTION_STATUS_CAPACITY)  &&
                              (heard.count == 1u)                  &&
                              (strcmp(heard.value,
                                      expected) == 0)              &&
                              (strcmp(heard.setting,
                                      "title") == 0)               &&
                              (heard.reason ==
                               (int32_t)D_OPTION_ENV_REASON_ROOM) );
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_text(&env,
                                                      0u,
                                                      1u),
                                    "")
                             == 0);

    // given back: the build's reader, getenv
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_getenv(&env,
                                                     NULL,
                                                     NULL)
                             .is_ok);
    (void)d_option_env_import(&env,
                              "DJFAKE_");
    D_TESTS_OPTION_ENV_CHECK(d_option_env_int(&env,
                                              0u,
                                              0u) == 2);
    D_TESTS_OPTION_ENV_CHECK(D_TESTS_OPTION_ENV_STATUS(
                                 d_option_env_set_getenv(
                                     NULL,
                                     d_internal_option_env_fake,
                                     &fake))
        == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);

    // the stock reader
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_getenv_c(NULL,
                                                     "DJFAKE_DEPTH",
                                                     buffer,
                                                     sizeof(buffer),
                                                     &length) == 1)  &&
                              (strcmp(buffer,
                                      "2") == 0)                     &&
                              (length == 1u) );
    memcpy(buffer,
           "kept",
           5u);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_getenv_c(NULL,
                                                     "DJFAKE_DEPTH",
                                                     buffer,
                                                     1u,
                                                     &length)
                               == -1)         &&
                              (length == 1u)  &&
                              (strcmp(buffer,
                                      "kept") == 0) );
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_getenv_c(NULL,
                                                     "DJFAKE_DEPTH",
                                                     NULL,
                                                     sizeof(buffer),
                                                     &length) == -1) &&
                              (length == 1u) );
    length = 9u;
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_getenv_c(NULL,
                                                     "DJFAKE_NONE",
                                                     buffer,
                                                     sizeof(buffer),
                                                     &length) == 0)  &&
                              (length == 0u)                         &&
                              (strcmp(buffer,
                                      "kept") == 0)                  &&
                              (d_option_env_getenv_c(NULL,
                                                     NULL,
                                                     buffer,
                                                     sizeof(buffer),
                                                     &length) == 0)  &&
                              (d_option_env_getenv_c(NULL,
                                                     "",
                                                     buffer,
                                                     sizeof(buffer),
                                                     &length) == 0)  &&
                              (d_option_env_getenv_c(NULL,
                                                     "DJFAKE=DEPTH",
                                                     buffer,
                                                     sizeof(buffer),
                                                     &length) == 0)  &&
                              (strcmp(buffer,
                                      "kept") == 0) );

    // set and empty is set; empty removes it on Windows, so not there
#if !defined(_WIN32)
    D_TESTS_OPTION_ENV_CHECK(setenv("DJFAKE_EMPTY",
                                    "",
                                    1) == 0);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_getenv_c(NULL,
                                                     "DJFAKE_EMPTY",
                                                     buffer,
                                                     sizeof(buffer),
                                                     &length) == 1)  &&
                              (length == 0u)                         &&
                              (buffer[0] == '\0') );
    (void)d_unsetenv("DJFAKE_EMPTY");
#endif

    (void)d_unsetenv("DJFAKE_DEPTH");

    return;
}

/*
d_tests_option_env_checking
  Checking a value without binding it.
  Tests the following:
  - a value is checked as binding it would be - range, choices, unbuilt
    names, refused sources, unknown names, text a kind does not read - and
    every answer matches what binding the same gives
  - the value is written as format_quoted writes it, a name for a number
    that has one, quotes where text needs them
  - nothing is bound: the generation does not move
  - a buffer too small is counted, as snprintf counts
*/
static
void
d_tests_option_env_checking(void)
{
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT_RANGE("depth",
                               5,
                               1,
                               9,
                               "between 1 and 9"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,
                         "format",
                         dj_internal_formats,
                         2u,
                         dj_internal_later,
                         1u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         "yaml is ruled, not built"),
        D_OPTION_ENV_FLAGS("bits",
                           dj_internal_bits,
                           1,
                           "two bits"),
        D_OPTION_ENV_TEXT("title",
                          "t",
                          "a text"),
        D_OPTION_ENV_REAL("ratio",
                          0.5,
                          "a real"),
        D_OPTION_ENV_BOOL("strict",
                          1,
                          "a bool"),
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
                                  D_OPTION_ENV_REFUSES(
                                      D_OPTION_ENV_SOURCE_FILE))
    };
    struct dj_tests_root_storage checked_storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_tests_root_storage bound_storage   = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         checked = { 0 };
    struct dj_option_env         bound = { 0 };
    const int32_t                file = D_OPTION_ENV_SOURCE_FILE;

    printf("  checking without binding\n");

    (void)D_OPTION_ENV_VIEW(&checked,
                            checked_storage);
    (void)D_OPTION_ENV_VIEW(&bound,
                            bound_storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&checked,
                                                      ROWS,
                                                      7u)
                             .is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&bound,
                                                      ROWS,
                                                      7u)
                             .is_ok);

    // each answer, and what is written
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "depth",
                                                              " 7 ",
                                                              file,
                                                              "7"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "depth",
                                                              "10",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "depth",
                                                              "seven",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "format",
                                                              "json",
                                                              file,
                                                              "json"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "format",
                                                              "1",
                                                              file,
                                                              "json"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "format",
                                                              "yaml",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "format",
                                                              "xml",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "bits",
                                                              "a|b",
                                                              file,
                                                              "a|b"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "bits",
                                                              "+b",
                                                              file,
                                                              "a|b"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "bits",
                                                              "toml",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "title",
                                                              "a; b ",
                                                              file,
                                                              "\"a; b \""));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "title",
                                                              "plain",
                                                              file,
                                                              "plain"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "title",
                                                              "",
                                                              file,
                                                              "\"\""));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "ratio",
                                                              "0.25",
                                                              file,
                                                              "0.25"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "ratio",
                                                              "half",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "strict",
                                                              "no",
                                                              file,
                                                              "false"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "plugin_search",
                                                              "/opt",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(
                                 &checked,
                                 &bound,
                                 "plugin_search",
                                 "/opt",
                                 D_OPTION_ENV_SOURCE_COMMAND_LINE,
                                 "/opt"));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(&checked,
                                                              &bound,
                                                              "nothing",
                                                              "1",
                                                              file,
                                                              NULL));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_check_case(
                                 &checked,
                                 &bound,
                                 "depth",
                                 "3",
                                 D_OPTION_ENV_SOURCE_DEFAULT,
                                 NULL));

    d_internal_option_env_checking_more(&checked);

    return;
}

/**
 * @brief The stock report's line for a record, written through a fixed stream.
 *
 * @param[in]  _report    the record.
 * @param[out] _line      the line.
 * @param[in]  _capacity  its room.
 * @param[in]  _expected  the line wanted.
 * @return 1 when it is _expected, else 0.
 */
static
int
d_internal_option_env_report_line(
    const struct dj_option_env_report* _report,
    char*                              _line,
    size_t                             _capacity,
    const char*                        _expected
)
{
    struct dj_ostream       os = { 0 };
    struct dj_ostream_fixed fixed = { 0 };

    _line[0] = '\0';
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               _line,
                               _capacity,
                               1);
    d_option_env_report_write(&os,
                              _report);
    (void)d_ostream_close(&os);

    return (strcmp(_line,
                   _expected) == 0) ? 1 : 0;
}

/*
d_tests_option_env_reasons
  A check's record of the rule that refused.
  Tests the following:
  - a check's record says which rule refused, finer than the status: a
    range, an unbuilt name, a refused source, an unknown name, text a kind
    does not read, a choice's names, a kind; and where it resolved: for an
    unknown name, the frame it addressed, with no variable
  - d_option_env_reason_of gives the same for binding's own status
  - d_option_env_refuses reads a row's refused sources; -1 for no such
    variable or source
  - D_OPTION_ENV_REFUSES_CALLER refuses the file, the environment and the
    command line, and takes the program and an override
  - the stock report words each refusal from its row, through the stream,
    and writes control bytes as \xNN; a frame refused names the djin its
    setting's first part asked for, "no djin named net"; a record too old
    to carry its reason, and a null one, write nothing
*/
static
void
d_tests_option_env_reasons(void)
{
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT_RANGE("depth",
                               5,
                               1,
                               9,
                               "between 1 and 9"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,
                         "format",
                         dj_internal_formats,
                         2u,
                         dj_internal_later,
                         1u,
                         NULL,
                         0,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         NULL,
                         "yaml is ruled, not built"),
        D_OPTION_ENV_REAL("ratio",
                          0.5,
                          "a real"),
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
                                  D_OPTION_ENV_REFUSES_CALLER),
        D_OPTION_ENV_BOOL("strict",
                          1,
                          "a bool")
    };
    static const struct
    {
        const char* name;
        const char* value;
        int32_t     reason;
        const char* line;
    } CASES[] =
    {
        { "depth",  "10",   D_OPTION_ENV_REASON_RANGE,
          "X=10: not from 1 to 9\n" },
        { "format", "yaml", D_OPTION_ENV_REASON_UNBUILT,
          "X=yaml: not built into this program\n" },
        { "format", "xml",  D_OPTION_ENV_REASON_CHOICE,
          "X=xml: not one of text, json\n" },
        { "ratio",  "half", D_OPTION_ENV_REASON_TEXT,
          "X=half: not a real\n" },
        { "strict", "maybe", D_OPTION_ENV_REASON_TEXT,
          "X=maybe: not a bool\n" },
        { "plugin_search", "/x", D_OPTION_ENV_REASON_SOURCE,
          "X=/x: not taken from a settings file in this program\n" },
        { "nothing", "1",   D_OPTION_ENV_REASON_NAME,
          "X=1: no such setting\n" }
    };
    struct dj_tests_root_storage storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env         env = { 0 };
    struct dj_option_env_checked record = { 0 };
    struct dj_option_env_report  report = { 0 };
    struct dj_option_result      result = { 0 };
    char                         line[128] = { 0 };

    printf("  reasons, the caller's sources, and the stock report\n");

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_declare_all(&env,
                                                      ROWS,
                                                      5u).is_ok);

    for (size_t i = 0u; i < sizeof(CASES) / sizeof(CASES[0]); ++i)
    {
        record.size = (uint32_t)sizeof(record);
        (void)d_option_env_check_from(&env,
                                      CASES[i].name,
                                      strlen(CASES[i].name),
                                      CASES[i].value,
                                      strlen(CASES[i].value),
                                      D_OPTION_ENV_SOURCE_FILE,
                                      NULL,
                                      0u,
                                      &result,
                                      &record);
        D_TESTS_OPTION_ENV_CHECK(record.reason == CASES[i].reason);

        // binding's own status reads the same reason
        if (CASES[i].reason != (int32_t)D_OPTION_ENV_REASON_NAME)
        {
            D_TESTS_OPTION_ENV_CHECK( (record.frame == &env) &&
                                      (d_option_env_reason_of(
                                           &env,
                                           record.scope,
                                           record.var,
                                           D_OPTION_ENV_SOURCE_FILE,
                                           CASES[i].value,
                                           strlen(CASES[i].value),
                                           result.payload.error) ==
                                       CASES[i].reason) );
        }
        else
        {
            D_TESTS_OPTION_ENV_CHECK( (record.frame == &env) &&
                                      (record.var == D_OPTION_ENV_NONE) );
        }

        // the stock report, worded from the row, read from a fixed stream
        report.size     = (uint32_t)sizeof(report);
        report.source   = D_OPTION_ENV_SOURCE_FILE;
        report.variable = "X";
        report.value    = CASES[i].value;
        report.setting  = CASES[i].name;
        report.frame    = record.frame;
        report.scope    = record.scope;
        report.var      = record.var;
        report.result   = result;
        report.reason   = record.reason;
        D_TESTS_OPTION_ENV_CHECK(
            d_internal_option_env_report_line(&report,
                                              line,
                                              sizeof(line),
                                              CASES[i].line));

        // a line that differs is shown beside the one expected
        if (strcmp(line,
                   CASES[i].line) != 0)
        {
            printf("    wrote:    %s    expected: %s",
                   line,
                   CASES[i].line);
        }
    }

    // a value that would steer a terminal is written harmless
    report.value  = "a\x1B]0;owned\x07";
    report.reason = (int32_t)D_OPTION_ENV_REASON_ROOM;
    D_TESTS_OPTION_ENV_CHECK(
        d_internal_option_env_report_line(&report,
                                          line,
                                          sizeof(line),
                                          "X=a\\x1B]0;owned\\x07: no room to "
                                          "bind it\n"));

    // a frame refused: the djin the setting's first part asked for
    report.value   = "5";
    report.setting = "net.timeout";
    report.frame   = NULL;
    report.var     = D_OPTION_ENV_NONE;
    report.reason  = (int32_t)D_OPTION_ENV_REASON_FRAME;
    D_TESTS_OPTION_ENV_CHECK(
        d_internal_option_env_report_line(&report,
                                          line,
                                          sizeof(line),
                                          "X=5: no djin named net\n"));
    report.setting = "timeout";
    D_TESTS_OPTION_ENV_CHECK(
        d_internal_option_env_report_line(&report,
                                          line,
                                          sizeof(line),
                                          "X=5: no such djin\n"));

    // a record too old to carry its reason writes nothing; nor does null
    report.size = (uint32_t)(sizeof(report) - 1u);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_report_line(&report,
                                                               line,
                                                               sizeof(line),
                                                               ""));
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_report_line(NULL,
                                                               line,
                                                               sizeof(line),
                                                               ""));
    report.size = (uint32_t)sizeof(report);

    // a reason read for a good status, and every reason's words
    D_TESTS_OPTION_ENV_CHECK(d_option_env_reason_of(
                                 &env,
                                 0u,
                                 0u,
                                 D_OPTION_ENV_SOURCE_FILE,
                                 "5",
                                 1u,
                                 (int32_t)D_OPTION_STATUS_OK) ==
                             (int32_t)D_OPTION_ENV_REASON_NONE);
    D_TESTS_OPTION_ENV_CHECK(
        (strcmp(d_option_env_reason_name(D_OPTION_ENV_REASON_SOURCE),
                "not taken from this source") == 0)  &&
        (strcmp(d_option_env_reason_name(D_OPTION_ENV_REASON_FRAME),
                "no such djin") == 0)                &&
        (strcmp(d_option_env_reason_name(11),
                "?") == 0)                           &&
        (strcmp(d_option_env_reason_name(42),
                "?") == 0) );

    // the caller's sources refused; the program's and a test's taken
    D_TESTS_OPTION_ENV_CHECK(
        (d_option_env_refuses(&env,
                              0u,
                              3u,
                              D_OPTION_ENV_SOURCE_FILE) == 1)          &&
        (d_option_env_refuses(&env,
                              0u,
                              3u,
                              D_OPTION_ENV_SOURCE_ENVIRONMENT) == 1)   &&
        (d_option_env_refuses(&env,
                              0u,
                              3u,
                              D_OPTION_ENV_SOURCE_COMMAND_LINE) == 1)  &&
        (d_option_env_refuses(&env,
                              0u,
                              3u,
                              D_OPTION_ENV_SOURCE_PROGRAM) == 0)       &&
        (d_option_env_refuses(&env,
                              0u,
                              3u,
                              D_OPTION_ENV_SOURCE_OVERRIDE) == 0)      &&
        (d_option_env_refuses(&env,
                              0u,
                              0u,
                              D_OPTION_ENV_SOURCE_FILE) == 0)          &&
        (d_option_env_refuses(&env,
                              0u,
                              99u,
                              D_OPTION_ENV_SOURCE_FILE) ==
         -1)                                                           &&
        (d_option_env_refuses(&env,
                              0u,
                              3u,
                              77) == -1) );
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_text(&env,
                                                   0u,
                                                   3u,
                                                   "/opt/plugins").is_ok);

    // a record too small for its members is left as it was
    record.size   = 4u;
    record.reason = -7;
    (void)d_option_env_check_from(&env,
                                  "depth",
                                  5u,
                                  "10",
                                  2u,
                                  D_OPTION_ENV_SOURCE_FILE,
                                  NULL,
                                  0u,
                                  NULL,
                                  &record);
    D_TESTS_OPTION_ENV_CHECK(record.reason == -7);

    return;
}

// D_TESTS_DJIN_CAP_OFF
//   constant: the knob of the capped bool the build leaves out.
#define D_TESTS_DJIN_CAP_OFF  0

// D_TESTS_DJIN_CAP_ON
//   constant: the knob of the capped bool the build builds.
#define D_TESTS_DJIN_CAP_ON   1

// D_TESTS_DJIN_SETTINGS
//   x-macro: a module's settings, one of each kind the room must hold and both
// capped bools, a row each: X(m, name, setting).
#define D_TESTS_DJIN_SETTINGS(X, m)                                            \
    X(m, depth, D_OPTION_ENV_INT_RANGE("depth", 3, 0, 9, "how deep"))          \
    X(m, color, D_OPTION_ENV_BOOL("color", true, "in colour"))                 \
    X(m, label, D_OPTION_ENV_TEXT("label", "plain", "a label"))                \
    X(m, capped_off,                                                           \
      D_OPTION_ENV_BOOL_CAP_KNOB("capped_off", D_TESTS_DJIN_CAP_OFF,           \
                                 "left out of the build"))                     \
    X(m, capped_on,                                                            \
      D_OPTION_ENV_BOOL_CAP_KNOB("capped_on", D_TESTS_DJIN_CAP_ON,             \
                                 "built"))

// D_TESTS_DJIN_SCOPES
//   x-macro: the test djin's two scopes, a row each: X(m, scope).
#define D_TESTS_DJIN_SCOPES(X, m)                                              \
    X(m, log)                                                                  \
    X(m, net)

// D_TESTS_DJIN_PLAIN
//   table: one setting.
#define D_TESTS_DJIN_PLAIN(X, m)                                               \
    X(m, width, D_OPTION_ENV_INT("width", 8, "columns"))

// D_TESTS_DJIN_NONE
//   table: no scope.
#define D_TESTS_DJIN_NONE(X, m)

// D_TESTS_DJIN_DOTTED
//   table: a row whose name is not an identifier.
#define D_TESTS_DJIN_DOTTED(X, m)                                              \
    X(m, dotted, D_OPTION_ENV_BOOL("a.b", false, "dotted"))

// D_TESTS_DJIN_TWICE
//   x-macro: one name twice, a row each: X(m, name, setting).
#define D_TESTS_DJIN_TWICE(X, m)                                               \
    X(m, first, D_OPTION_ENV_INT("same", 1, "first"))                          \
    X(m, second, D_OPTION_ENV_INT("same", 2, "second"))

// D_TESTS_DJIN_ODD
//   table: a capped bool whose default is its unbuilt true.
#define D_TESTS_DJIN_ODD(X, m)                                                 \
    X(m, odd,                                                                  \
      D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL, "odd", NULL, 0u,                \
                       dj_option_env_true, 1u, NULL, 1, INT64_MIN, INT64_MAX,  \
                       0.0, NULL, NULL, "true by default, true not built"))

D_OPTION_ENV_DJIN_DECLARE(tdjin,
                          D_TESTS_DJIN_SETTINGS,
                          D_TESTS_DJIN_SCOPES);
D_OPTION_ENV_DJIN_DEFINE(tdjin,
                         "tdjin",
                         D_TESTS_DJIN_SETTINGS,
                         D_TESTS_DJIN_SCOPES)
D_OPTION_ENV_DJIN_DECLARE(tplain, D_TESTS_DJIN_PLAIN, D_TESTS_DJIN_NONE);
D_OPTION_ENV_DJIN_DEFINE_TEXT(tplain,
                              "tplain",
                              D_TESTS_DJIN_PLAIN,
                              D_TESTS_DJIN_NONE,
                              0)
D_OPTION_ENV_DJIN_DECLARE(tdotted, D_TESTS_DJIN_DOTTED, D_TESTS_DJIN_NONE);
D_OPTION_ENV_DJIN_DEFINE(tdotted,
                         "tdotted",
                         D_TESTS_DJIN_DOTTED,
                         D_TESTS_DJIN_NONE)
D_OPTION_ENV_DJIN_DECLARE(ttwice, D_TESTS_DJIN_TWICE, D_TESTS_DJIN_NONE);
D_OPTION_ENV_DJIN_DEFINE(ttwice,
                         "ttwice",
                         D_TESTS_DJIN_TWICE,
                         D_TESTS_DJIN_NONE)
D_OPTION_ENV_DJIN_DECLARE(todd, D_TESTS_DJIN_ODD, D_TESTS_DJIN_NONE);
D_OPTION_ENV_DJIN_DEFINE(todd,
                         "todd",
                         D_TESTS_DJIN_ODD,
                         D_TESTS_DJIN_NONE)

// dj_tests_djin_root
//   struct: a root frame's storage, to set a djin one deeper.
D_OPTION_ENV_DECLARE(dj_tests_djin_root, 4u, 1u, 16u);

/**
 * @brief Binds every setting of the test djin from every source in every scope
 *        at once.
 *
 * @param[in,out] _env  the djin.
 * @return how many bindings were taken.
 */
static
size_t
d_internal_option_env_djin_room(
    struct dj_option_env* _env
)
{
    static const char* const values[5] =
    {
        "4", "false", "x", "false", "true"
    };
    static const char* const scopes[3] = { NULL, "log", "net" };
    char   text[64] = { 0 };
    size_t bound = 0u;

    // every scope, every source and every setting, bound at once
    for (size_t s = 0u; s < 3u; ++s)
    {
        for (int32_t source = D_OPTION_ENV_SOURCE_PROGRAM;
             source <= D_OPTION_ENV_SOURCE_OVERRIDE;
             ++source)
        {
            for (uint32_t v = 0u; v < (uint32_t)d_tdjin_settings; ++v)
            {
                (void)snprintf(text,
                               sizeof(text),
                               "%s%s%s=%s",
                               (scopes[s] != NULL) ? scopes[s] : "",
                               (scopes[s] != NULL) ? "." : "",
                               _env->vars[v]->name,
                               values[v]);
                bound += d_option_env_put_from(_env,
                                               text,
                                               source).is_ok
                             ? 1u : 0u;
            }
        }
    }

    return bound;
}

/*
d_tests_option_env_djins
  A module's djin made from its tables (option_env's decisions 96 and 100),
  and the bool its build caps.
  Tests the following:
  - the tables' places and counts, and the djin they make
  - the frame verified as declaring would; each malformed table refused
  - the defaults, through the ids
  - a scope's binding by its name, the scope beside it untouched
  - the room the tables count: every setting, source and scope at once
  - a bool the build leaves out: false taken, true refused as not built, by
    text from any source and by value; one the build has takes true
  - one deeper, under a parent, as the registry sets it: the ids follow
*/
static
void
d_tests_option_env_djins(void)
{
    struct dj_option_env* const      env = d_tdjin_djin();
    static struct dj_tests_djin_root room;
    struct dj_option_env             root = { 0 };

    printf("  djins made from tables\n");

    // the tables' places and counts, and the djin they make
    D_TESTS_OPTION_ENV_CHECK( (d_tdjin_settings == 5)           &&
                              (d_tdjin_setting_depth == 0)      &&
                              (d_tdjin_setting_capped_on == 4)  &&
                              (d_tdjin_scopes == 2)             &&
                              (d_tdjin_scope_net == 1) );
    D_TESTS_OPTION_ENV_CHECK( (strcmp(env->name,
                                      "tdjin") == 0) &&
                              (d_option_env_var_count(env) == 5u) );
    D_TESTS_OPTION_ENV_CHECK(strcmp(d_option_env_scope_name(
                                        env,
                                        D_OPTION_ENV_DJIN_SCOPE(tdjin,
                                                                net)),
                                    "net") == 0);
    D_TESTS_OPTION_ENV_CHECK(env->set.capacity ==
                             D_OPTION_ENV_DJIN_BINDINGS(5,
                                                        2));
    D_TESTS_OPTION_ENV_CHECK(env->text_capacity ==
                             (size_t)D_CFG_OPTION_ENV_DJIN_TEXT);
    D_TESTS_OPTION_ENV_CHECK( (d_tplain_scopes == 0)                &&
                              (d_tplain_djin()->scope_count == 0u)  &&
                              (d_tplain_djin()->text_capacity == 1u) );

    // verified as declaring would: each malformed table refused
    D_TESTS_OPTION_ENV_CHECK(d_option_env_verify(env).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_verify(d_tplain_djin()).is_ok);
    D_TESTS_OPTION_ENV_CHECK(
        D_TESTS_OPTION_ENV_STATUS(d_option_env_verify(d_tdotted_djin())) ==
        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(
        D_TESTS_OPTION_ENV_STATUS(d_option_env_verify(d_ttwice_djin())) ==
        (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    D_TESTS_OPTION_ENV_CHECK(
        D_TESTS_OPTION_ENV_STATUS(d_option_env_verify(d_todd_djin())) ==
        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TESTS_OPTION_ENV_CHECK(
        D_TESTS_OPTION_ENV_STATUS(d_option_env_verify(NULL)) ==
        (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);

    // the defaults, through the ids
    D_TESTS_OPTION_ENV_CHECK(
        d_option_env_int(env,
                         D_OPTION_ENV_GLOBAL,
                         D_OPTION_ENV_DJIN_VAR(tdjin,
                                               depth)) == 3);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_bool(env,
                                               D_OPTION_ENV_DJIN_SCOPE(tdjin,
                                                                       log),
                                               D_OPTION_ENV_DJIN_VAR(tdjin,
                                                                     color)));
    D_TESTS_OPTION_ENV_CHECK(
        strcmp(d_option_env_text(env,
                                 D_OPTION_ENV_GLOBAL,
                                 D_OPTION_ENV_DJIN_VAR(tdjin,
                                                       label)),
               "plain") == 0);
    D_TESTS_OPTION_ENV_CHECK( (!d_option_env_bool(
                                    env,
                                    D_OPTION_ENV_GLOBAL,
                                    D_OPTION_ENV_DJIN_VAR(tdjin,
                                                          capped_off))) &&
                              (d_option_env_bool(
                                   env,
                                   D_OPTION_ENV_GLOBAL,
                                   D_OPTION_ENV_DJIN_VAR(tdjin,
                                                         capped_on))) );

    // a scope's binding by its name, the scope beside it untouched
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(env,
                                              "log.depth=5").is_ok);
    D_TESTS_OPTION_ENV_CHECK( (d_option_env_int(
                                   env,
                                   D_OPTION_ENV_DJIN_SCOPE(tdjin,
                                                           log),
                                   D_OPTION_ENV_DJIN_VAR(tdjin,
                                                         depth)) == 5) &&
                              (d_option_env_int(
                                   env,
                                   D_OPTION_ENV_DJIN_SCOPE(tdjin,
                                                           net),
                                   D_OPTION_ENV_DJIN_VAR(tdjin,
                                                         depth)) == 3) );

    // the room the tables count: every setting, source and scope at once
    d_option_env_clear(env);
    D_TESTS_OPTION_ENV_CHECK(d_internal_option_env_djin_room(env) == 75u);
    D_TESTS_OPTION_ENV_CHECK(env->set.count == env->set.capacity);

    // a bool the build leaves out: false taken, true refused as not built,
    // by text from any source and by value; one the build has takes true
    d_option_env_clear(env);
    D_TESTS_OPTION_ENV_CHECK(
        d_option_env_put_from(env,
                              "capped_off=false",
                              D_OPTION_ENV_SOURCE_FILE).is_ok);
    D_TESTS_OPTION_ENV_CHECK(
        D_TESTS_OPTION_ENV_STATUS(
            d_option_env_put_from(env,
                                  "capped_off=true",
                                  D_OPTION_ENV_SOURCE_COMMAND_LINE)) ==
        (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(
        D_TESTS_OPTION_ENV_STATUS(
            d_option_env_put_from(env,
                                  "log.capped_off=yes",
                                  D_OPTION_ENV_SOURCE_OVERRIDE)) ==
        (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(
        d_option_env_reason_of(env,
                               D_OPTION_ENV_GLOBAL,
                               D_OPTION_ENV_DJIN_VAR(tdjin,
                                                     capped_off),
                               D_OPTION_ENV_SOURCE_COMMAND_LINE,
                               "true",
                               4u,
                               (int32_t)D_OPTION_STATUS_POLICY_REJECTED) ==
        (int32_t)D_OPTION_ENV_REASON_UNBUILT);
    D_TESTS_OPTION_ENV_CHECK(
        D_TESTS_OPTION_ENV_STATUS(
            d_option_env_set_bool(env,
                                  D_OPTION_ENV_GLOBAL,
                                  D_OPTION_ENV_DJIN_VAR(tdjin,
                                                        capped_off),
                                  true)) ==
        (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    D_TESTS_OPTION_ENV_CHECK(
        d_option_env_set_bool(env,
                              D_OPTION_ENV_GLOBAL,
                              D_OPTION_ENV_DJIN_VAR(tdjin,
                                                    capped_off),
                              false).is_ok);
    D_TESTS_OPTION_ENV_CHECK(
        !d_option_env_bool(env,
                           D_OPTION_ENV_DJIN_SCOPE(tdjin,
                                                   log),
                           D_OPTION_ENV_DJIN_VAR(tdjin,
                                                 capped_off)));
    D_TESTS_OPTION_ENV_CHECK(
        d_option_env_put_from(env,
                              "capped_on=true",
                              D_OPTION_ENV_SOURCE_FILE).is_ok);

    // one deeper, under a parent, as the registry sets it: the ids follow
    D_TESTS_OPTION_ENV_CHECK(D_OPTION_ENV_VIEW(&root,
                                               room).is_ok);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_parent(env,
                                                     &root).is_ok);
    D_TESTS_OPTION_ENV_CHECK(env->depth == 1u);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_put(env,
                                              "net.depth=7").is_ok);
    D_TESTS_OPTION_ENV_CHECK(
        d_option_env_int(env,
                         D_OPTION_ENV_DJIN_SCOPE(tdjin,
                                                 net),
                         D_OPTION_ENV_DJIN_VAR(tdjin,
                                               depth)) == 7);
    D_TESTS_OPTION_ENV_CHECK(d_option_env_set_parent(env,
                                                     NULL).is_ok);

    return;
}

/*
main
  Every group, then the count.
*/
int
main(void)
{
    printf("t_option_env\n");

    d_tests_option_env_declarations();
    d_tests_option_env_values();
    d_tests_option_env_scopes_and_frames();
    d_tests_option_env_text();
    d_tests_option_env_scripts();
    d_tests_option_env_environment();
    d_tests_option_env_locale();
    d_tests_option_env_arena();
    d_tests_option_env_sources();
    d_tests_option_env_layered();
    d_tests_option_env_rows();
    d_tests_option_env_named_ints();
    d_tests_option_env_named_rules();
    d_tests_option_env_round_trip();
    d_tests_option_env_round_trip_text();
    d_tests_option_env_refused();
    d_tests_option_env_default_layer();
    d_tests_option_env_import_each();
    d_tests_option_env_scoped_import();
    d_tests_option_env_reader();
    d_tests_option_env_checking();
    d_tests_option_env_reasons();
    d_tests_option_env_suggestions();
    d_tests_option_env_parts();
    d_tests_option_env_knob_rows();
    d_tests_option_env_hot_path();
    d_tests_option_env_djins();
    d_tests_option_env_random();

    printf("%lu checks, %lu failed\n",
           (unsigned long)dj_internal_option_env_checks,
           (unsigned long)dj_internal_option_env_failures);

    return (dj_internal_option_env_failures == 0u) ? 0 : 1;
}
