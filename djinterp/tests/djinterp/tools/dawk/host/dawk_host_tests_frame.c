/*******************************************************************************
* djinterp [tools]                                       dawk_host_tests_frame.c
*
* The dawk host suite's variables and frame: d_awk_interp_set_variable, and
* the awk frame with d_awk_frame_apply, which gives a run its rows through it.
* Every frame test leaves the frame unbound, a root, and in no registry.
*
*
* requires:  C17
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_frame.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header

// std
#include <string.h>  // strcmp
// djinterp
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // reg


// D_TESTS_DAWK_SEPARATORS
//   constant: a program that prints the four separators, bracketed.
#define D_TESTS_DAWK_SEPARATORS \
    "BEGIN { printf \"[%s][%s][%s][%s]\", FS, OFS, RS, ORS }"

// dj_tests_dawk_child_storage
//   struct: a child frame's storage: bindings, and no declarations.
D_OPTION_ENV_DECLARE(dj_tests_dawk_child_storage, 16u, 0u, 64u);

// dj_tests_dawk_other_storage
//   struct: a root frame's storage, with one declaration.
D_OPTION_ENV_DECLARE(dj_tests_dawk_other_storage, 8u, 1u, 32u);

/**
 * @brief Opens a run of _source with the frame's values given to it.
 *
 * @param[out] _run     receives the run.
 * @param[in]  _source  the program's source.
 * @return true when the run is ready; false otherwise.
 */
static
bool
d_tests_dawk_frame_open(
    struct dj_tests_dawk_run* _run,
    const char*               _source
)
{
    // no interpreter, no frame
    if (!d_tests_dawk_open(_run,
                           _source))
    {
        return false;
    }

    if (!d_awk_frame_apply(NULL,
                           D_OPTION_ENV_GLOBAL,
                           _run->interp))
    {
        d_tests_dawk_close(_run);

        return false;
    }

    return true;
}

/**
 * @brief The awk frame's row's value in force, globally.
 *
 * @param[in] _row  the row.
 * @return the value; NULL when the row holds none.
 */
static
const char*
d_tests_dawk_frame_text(
    uint32_t _row
)
{
    const struct dj_option_env* const frame = d_awk_frame();

    return d_option_env_text(frame,
                             D_OPTION_ENV_GLOBAL,
                             D_OPTION_ENV_ID(frame->depth,
                                             _row));
}


//==============================================================================
// VARIABLES
//==============================================================================

/*
d_tests_dawk_variable_as_given
  A value given as it stands.
  Tests the following:
  - a backslash and the letter after it stay two bytes, where an assignment
    operand's become one
  - NUL bytes are kept, and counted by length()
  - no bytes, given as NULL, is the empty value
*/
bool
d_tests_dawk_variable_as_given(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"%d:%s|%d|%d|%d\", "
                                     "length(v), v, length(w), length(z), "
                                     "length(e) }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "v",
                                             "a\\tb",
                                             4u));
    D_TEST_REQUIRE(d_awk_interp_assign(run.interp,
                                       "w=a\\tb"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "z",
                                             "a\0b",
                                             3u));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "e",
                                             NULL,
                                             0u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "4:a\\tb|3|3|0"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_variable_numeric
  The numeric string rule, as for input.
  Tests the following:
  - "10" compares with 9 as a number, and equals 10.0
  - "abc" compares as text
*/
bool
d_tests_dawk_variable_numeric(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { print (n < 9), (n == 10.0), "
                                     "(s < 9) }"));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "n",
                                             "10",
                                             2u));
    D_TEST_REQUIRE(d_awk_interp_set_variable(run.interp,
                                             "s",
                                             "abc",
                                             3u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "0 1 0\n"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_variable_refused
  What d_awk_interp_set_variable refuses.
  Tests the following:
  - no run, no name, an empty name, one starting with a digit, and one with
    a byte after it that cannot stand in a name, "=" among them
  - no bytes for a length
  - nothing assigned by any of them
*/
bool
d_tests_dawk_variable_refused(void)
{
    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"[%s]\", a }"));
    D_TEST_EXPECT(!d_awk_interp_set_variable(NULL,
                                             "a",
                                             "x",
                                             1u));
    D_TEST_EXPECT(!d_awk_interp_set_variable(run.interp,
                                             NULL,
                                             "x",
                                             1u));
    D_TEST_EXPECT(!d_awk_interp_set_variable(run.interp,
                                             "",
                                             "x",
                                             1u));
    D_TEST_EXPECT(!d_awk_interp_set_variable(run.interp,
                                             "1a",
                                             "x",
                                             1u));
    D_TEST_EXPECT(!d_awk_interp_set_variable(run.interp,
                                             "a=b",
                                             "x",
                                             1u));
    D_TEST_EXPECT(!d_awk_interp_set_variable(run.interp,
                                             "a b",
                                             "x",
                                             1u));
    D_TEST_EXPECT(!d_awk_interp_set_variable(run.interp,
                                             "a",
                                             NULL,
                                             1u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[]"));
    d_tests_dawk_close(&run);

    return true;
}


//==============================================================================
// THE FRAME
//==============================================================================

/*
d_tests_dawk_frame_declared
  The frame as it is declared.
  Tests the following:
  - it is named awk, a root, and declares four variables
  - each row's name, kind and default, in dj_awk_frame_row's order, and no
    knob
  - d_awk_frame gives the same frame each time
*/
bool
d_tests_dawk_frame_declared(void)
{
    static const char* const    names[D_AWK_FRAME_ROWS] =
        { "fs", "ofs", "rs", "ors" };
    static const char* const    texts[D_AWK_FRAME_ROWS] =
        { " ", " ", "\n", "\n" };
    struct dj_option_env* const frame                   = d_awk_frame();
    uint32_t                    row                     = 0u;
    bool                        rows                    = true;

    D_TEST_REQUIRE(frame != NULL);
    D_TEST_EXPECT(frame == d_awk_frame());
    D_TEST_EXPECT( (frame->name != NULL) &&
                   (strcmp(frame->name,
                           "awk") == 0) );
    D_TEST_EXPECT(frame->parent == NULL);
    D_TEST_EXPECT(d_option_env_var_count(frame) == 4u);

    // every row of the frame
    for (row = 0u; row < (uint32_t)D_AWK_FRAME_ROWS; ++row)
    {
        const struct dj_option_env_var* const var =
            d_option_env_var_at(frame,
                                D_OPTION_ENV_ID(frame->depth,
                                                row));

        rows = ( (rows)                                 &&
                 (var != NULL)                          &&
                 (strcmp(var->name,
                         names[row]) == 0)              &&
                 (var->kind == D_OPTION_ENV_KIND_TEXT)  &&
                 (var->text != NULL)                    &&
                 (strcmp(var->text,
                         texts[row]) == 0)              &&
                 (var->knob == NULL)                    &&
                 (var->help != NULL) );
    }

    D_TEST_EXPECT(rows);

    return true;
}

/*
d_tests_dawk_frame_defaults
  An unbound frame gives a run awk's own separators.
  Tests the following:
  - FS and OFS a space, RS and ORS a newline, over values set before
*/
bool
d_tests_dawk_frame_defaults(void)
{
    struct dj_tests_dawk_run run = {0};

    d_option_env_clear(d_awk_frame());
    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     D_TESTS_DAWK_SEPARATORS));
    D_TEST_REQUIRE(d_awk_interp_assign(run.interp,
                                       "FS=x"));
    D_TEST_REQUIRE(d_awk_interp_assign(run.interp,
                                       "OFS=x"));
    D_TEST_REQUIRE(d_awk_interp_assign(run.interp,
                                       "RS=x"));
    D_TEST_REQUIRE(d_awk_interp_assign(run.interp,
                                       "ORS=x"));
    D_TEST_EXPECT(d_awk_frame_apply(NULL,
                                    D_OPTION_ENV_GLOBAL,
                                    run.interp));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[ ][ ][\n][\n]"));
    d_tests_dawk_close(&run);

    return true;
}

/*
d_tests_dawk_frame_bound
  Bound rows reach a run.
  Tests the following:
  - fs splits, ofs joins, rs separates and ors ends the records
  - rs bound empty gives paragraphs
  - an assign after the rows wins over them
*/
bool
d_tests_dawk_frame_bound(void)
{
    struct dj_option_env* const frame = d_awk_frame();
    struct dj_tests_dawk_run    run   = {0};

    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "fs=:").is_ok);
    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "ofs=-").is_ok);
    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "rs=;").is_ok);
    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "ors=|").is_ok);
    D_TEST_REQUIRE(d_tests_dawk_frame_open(&run,
                                           "{ $1 = $1; print }"));
    D_TEST_REQUIRE(d_awk_interp_add_text(run.interp,
                                         "t",
                                         "a:b;c:d",
                                         7u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "a-b|c-d|"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "rs=").is_ok);
    D_TEST_REQUIRE(d_tests_dawk_frame_open(&run,
                                           "{ printf \"[%s]\", $0 }"));
    D_TEST_REQUIRE(d_awk_interp_add_text(run.interp,
                                         "t",
                                         "a\nb\n\nc\n",
                                         7u));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[a\nb][c]"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_tests_dawk_frame_open(&run,
                                           D_TESTS_DAWK_SEPARATORS));
    D_TEST_REQUIRE(d_awk_interp_assign(run.interp,
                                       "FS=,"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[,][-][][|]"));
    d_tests_dawk_close(&run);

    d_option_env_clear(frame);

    return true;
}

/*
d_tests_dawk_frame_as_given
  A row's text is the variable's value as it stands.
  Tests the following:
  - ofs=\t, unquoted, is a backslash and a t: two bytes, not a tab
  - ofs="\t", quoted, the statement's own escape decoded once, is a tab
*/
bool
d_tests_dawk_frame_as_given(void)
{
    struct dj_option_env* const frame = d_awk_frame();
    struct dj_tests_dawk_run    run   = {0};

    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "ofs=\\t").is_ok);
    D_TEST_REQUIRE(d_tests_dawk_frame_open(&run,
                                           "BEGIN { $0 = \"a b\"; $1 = $1; "
                                           "print }"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "a\\tb\n"));
    d_tests_dawk_close(&run);

    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "ofs=\"\\t\"").is_ok);
    D_TEST_REQUIRE(d_tests_dawk_frame_open(&run,
                                           "BEGIN { $0 = \"a b\"; $1 = $1; "
                                           "print }"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "a\tb\n"));
    d_tests_dawk_close(&run);

    d_option_env_clear(frame);

    return true;
}

/*
d_tests_dawk_frame_once
  The rows are given once, and only that way.
  Tests the following:
  - a row bound after the run was given its values changes nothing in it
  - the program's FS assignment leaves the row as it was
*/
bool
d_tests_dawk_frame_once(void)
{
    struct dj_option_env* const frame = d_awk_frame();
    struct dj_tests_dawk_run    run   = {0};
    const char*                 fs    = NULL;

    D_TEST_REQUIRE(d_tests_dawk_frame_open(&run,
                                           "BEGIN { printf \"[%s]\", FS; "
                                           "FS = \":\" }"));
    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "fs=,").is_ok);
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[ ]"));
    d_tests_dawk_close(&run);

    fs = d_tests_dawk_frame_text(D_AWK_FRAME_FS);
    D_TEST_EXPECT( (fs != NULL) &&
                   (strcmp(fs,
                           ",") == 0) );

    d_option_env_clear(frame);

    return true;
}

/*
d_tests_dawk_frame_child
  A frame under awk.
  Tests the following:
  - its own binding of fs is the run's FS; the rows it does not bind are
    awk's
  - awk's own value of fs is left as it was
  - let go of, awk has no child again
*/
bool
d_tests_dawk_frame_child(void)
{
    static struct dj_tests_dawk_child_storage storage;
    struct dj_option_env* const               frame = d_awk_frame();
    struct dj_option_env                      child = {0};
    struct dj_tests_dawk_run                  run   = {0};
    const char*                               fs    = NULL;

    D_TEST_REQUIRE(D_OPTION_ENV_VIEW(&child,
                                     storage).is_ok);
    D_TEST_REQUIRE(d_option_env_set_parent(&child,
                                           frame).is_ok);
    D_TEST_REQUIRE(d_option_env_put(&child,
                                    "fs=:").is_ok);
    D_TEST_REQUIRE(d_option_env_put(frame,
                                    "ofs=-").is_ok);

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     D_TESTS_DAWK_SEPARATORS));
    D_TEST_EXPECT(d_awk_frame_apply(&child,
                                    D_OPTION_ENV_GLOBAL,
                                    run.interp));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[:][-][\n][\n]"));
    d_tests_dawk_close(&run);

    fs = d_tests_dawk_frame_text(D_AWK_FRAME_FS);
    D_TEST_EXPECT( (fs != NULL) &&
                   (strcmp(fs,
                           " ") == 0) );

    d_option_env_detach(&child);
    D_TEST_EXPECT(frame->child_count == 0u);
    d_option_env_clear(frame);

    return true;
}

/*
d_tests_dawk_frame_registry
  The frame in a registry, as d_djin_register puts it.
  Tests the following:
  - it registers under its name, and is found by it
  - awk.fs, a full name, binds its row; awk.none binds nothing
  - the run is given the bound value at the frame's new depth
  - taken off the list, the frame is a root again
*/
bool
d_tests_dawk_frame_registry(void)
{
    static struct dj_option_env_registry registry;
    struct dj_option_env* const          frame = d_awk_frame();
    struct dj_tests_dawk_run             run   = {0};

    D_TEST_REQUIRE(d_option_env_registry_init(&registry,
                                              "test").is_ok);
    D_TEST_REQUIRE(d_option_env_registry_add(&registry,
                                             frame).is_ok);
    D_TEST_EXPECT(d_option_env_registry_find(&registry,
                                             "awk",
                                             3u) == frame);
    D_TEST_EXPECT(frame->depth == 1u);
    D_TEST_EXPECT(d_option_env_registry_put(&registry,
                                            "awk.fs=:",
                                            D_OPTION_ENV_SOURCE_COMMAND_LINE)
                      .is_ok);
    D_TEST_EXPECT(!d_option_env_registry_put(&registry,
                                             "awk.none=:",
                                             D_OPTION_ENV_SOURCE_COMMAND_LINE)
                       .is_ok);

    D_TEST_REQUIRE(d_tests_dawk_frame_open(&run,
                                           D_TESTS_DAWK_SEPARATORS));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[:][ ][\n][\n]"));
    d_tests_dawk_close(&run);

    D_TEST_EXPECT(d_option_env_registry_remove(&registry,
                                               frame).is_ok);
    D_TEST_EXPECT( (frame->parent == NULL) &&
                   (frame->depth == 0u) );
    d_option_env_clear(frame);

    return true;
}

/*
d_tests_dawk_frame_refused
  What d_awk_frame_apply refuses.
  Tests the following:
  - no run
  - a frame not under awk, though it declares a row named fs
  - a scope the frame cannot see
*/
bool
d_tests_dawk_frame_refused(void)
{
    static const struct dj_option_env_var     row     =
        D_OPTION_ENV_TEXT("fs",
                          ":",
                          "another frame's fs");
    static struct dj_tests_dawk_other_storage storage;
    struct dj_option_env                      other   = {0};
    struct dj_tests_dawk_run                  run     = {0};

    D_TEST_REQUIRE(D_OPTION_ENV_VIEW(&other,
                                     storage).is_ok);
    D_TEST_REQUIRE(d_option_env_declare(&other,
                                        &row).is_ok);

    D_TEST_EXPECT(!d_awk_frame_apply(NULL,
                                     D_OPTION_ENV_GLOBAL,
                                     NULL));

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { printf \"[%s]\", FS }"));
    D_TEST_EXPECT(!d_awk_frame_apply(&other,
                                     D_OPTION_ENV_GLOBAL,
                                     run.interp));
    D_TEST_EXPECT(!d_awk_frame_apply(NULL,
                                     1u,
                                     run.interp));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == 0);
    D_TEST_EXPECT(d_tests_dawk_wrote(&run,
                                     "[ ]"));
    d_tests_dawk_close(&run);

    return true;
}
