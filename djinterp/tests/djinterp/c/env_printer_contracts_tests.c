/*******************************************************************************
* djinterp [core]                                  env_printer_contracts_tests.c
*
*   The environment printer's contracts, in DTest's C face. env_printer.h: a
* printer made alone and in a parent, which reads the parent's bindings and
* binds its own; a chain as deep as a frame may be, and one deeper refused;
* a printer reset to its defaults with its hooks and declarations kept, and
* released, once and again; its variables' ids; a program's own variables
* declared, refused by name and by room; variables set, scoped and refused;
* statements, scripts and the environment; templates kept, refused and given
* back to the style; a print that only writes, with null arguments refused,
* a filter asked before the item's place is known, and a field hook that
* writes a program's own variable or stops the print; the dump, bound and
* with defaults; the last error; every style's template; and the one-call
* print, which prints nothing for a script that fails.
* env_printer_options.h: the djin, registered once, refused while a printer
* is made in it.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name.
*
*
* requires:  C17
* path:      /tests/djinterp/c/env_printer_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./env_printer_contracts_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stdio.h>    // printf, snprintf
#include <string.h>   // memcpy, memset, strcmp, strlen, strstr
// djinterp
#include "../../../inc/djinterp/env/env_printer.h"               // under test
#include "../../../inc/djinterp/c/option/option_env_registry.h"  // registries

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// dj_internal_epc_build
//   variable: the fixed report's build section's entries.
static const struct dj_env_entry dj_internal_epc_build[] =
{
    { "type",  "Build Type", "Debug", 0L, D_ENV_VALUE_TEXT,    0 },
    { "debug", "Debug",      NULL,    1L, D_ENV_VALUE_BOOLEAN, 0 }
};

// dj_internal_epc_sections
//   variable: the fixed report: a section of entries, and one of a note.
static const struct dj_env_section dj_internal_epc_sections[] =
{
    { "build", "Build", NULL,
      dj_internal_epc_build, 2u, NULL, 0u, D_ENV_SECTION_BUILD, 0 },
    { "posix", "POSIX", "not POSIX",
      NULL, 0u, NULL, 0u, D_ENV_SECTION_POSIX, 0 }
};

// dj_internal_epc_report
//   variable: the fixed report, so what a print writes does not depend on
// the build.
static const struct dj_env_report dj_internal_epc_report =
{
    dj_internal_epc_sections,
    2u
};

// dj_internal_epc_own
//   variable: a program's own variables: one to print, and names a field
// and a printer variable have.
static const struct dj_option_env_var dj_internal_epc_own[] =
{
    D_OPTION_ENV_TEXT("marker",
                      "=>",
                      "a program's own"),
    D_OPTION_ENV_TEXT("label",
                      NULL,
                      "a field's name"),
    D_OPTION_ENV_TEXT("title",
                      NULL,
                      "a printer variable's name")
};

// D_TESTS_EPC_ROOM
//   constant: variables a printer has room for past its own.
#define D_TESTS_EPC_ROOM                                                       \
    ((size_t)D_CFG_ENV_PRINTER_VARIABLES - (size_t)D_ENV_PRINTER_VARS)

// dj_tests_epc_out
//   struct: a print's destination: a fixed stream over a buffer.
struct dj_tests_epc_out
{
    char                    text[4096];
    struct dj_ostream       os;
    struct dj_ostream_fixed fixed;
    int32_t                 printed;
};

static struct dj_tests_epc_out dj_internal_epc_out;

// dj_tests_epc_hooks
//   struct: what the hooks are told to do, and what they saw.
struct dj_tests_epc_hooks
{
    int32_t  show;       // the filter's answer
    int32_t  asked;      // the filter's calls
    int32_t  placed;     // its calls that saw an item's place
    int32_t  stop;       // the field hook stops the print
    uint32_t own;        // the field the hook writes
    int32_t  own_seen;   // the hook was asked for it
};

static struct dj_tests_epc_hooks dj_internal_epc_hooks;

/**
 * @brief Prints the fixed report, into dj_internal_epc_out.
 *
 * @param[in,out] _printer  the printer.
 * @return what d_env_printer_print returned.
 */
static
int32_t
d_internal_epc_run(
    struct dj_env_printer* _printer
)
{
    memset(dj_internal_epc_out.text,
           0,
           sizeof(dj_internal_epc_out.text));
    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    dj_internal_epc_out.printed = d_env_printer_print(_printer,
                                                      &dj_internal_epc_out.os,
                                                      &dj_internal_epc_report);
    (void)d_ostream_flush(&dj_internal_epc_out.os);

    return dj_internal_epc_out.printed;
}

/**
 * @brief Whether the last print holds a text; prints both when not.
 *
 * @param[in] _part  the text.
 * @return true when it does.
 */
static
bool
d_internal_epc_has(
    const char* _part
)
{
    if (strstr(dj_internal_epc_out.text,
               _part) != NULL)
    {
        return true;
    }

    printf("      wrote:   [%s]\n      lacking: [%s]\n",
           dj_internal_epc_out.text,
           _part);

    return false;
}

/**
 * @brief A variable's text, globally or in a scope, by its name.
 *
 * @param[in] _printer  the printer.
 * @param[in] _scope    the scope's name; null for the global scope.
 * @param[in] _name     the variable's name.
 * @return the text; null where there is none.
 */
static
const char*
d_internal_epc_text(
    struct dj_env_printer* _printer,
    const char*            _scope,
    const char*            _name
)
{
    struct dj_option_env*   env   = d_env_printer_env(_printer);
    struct dj_option_result var   = d_option_env_find(env,
                                                      _name,
                                                      strlen(_name));
    struct dj_option_result scope = (_scope != NULL)
                                        ? d_option_env_find_scope(
                                              env,
                                              _scope,
                                              strlen(_scope))
                                        : d_option_ok(D_OPTION_ENV_GLOBAL);

    return ( (var.is_ok) &&
             (scope.is_ok) )
               ? d_option_env_text(env,
                                   (uint32_t)scope.payload.value,
                                   (uint32_t)var.payload.value)
               : NULL;
}

/**
 * @brief A variable's integer, globally or in a scope, by its name.
 *
 * @param[in] _printer  the printer.
 * @param[in] _scope    the scope's name; null for the global scope.
 * @param[in] _name     the variable's name.
 * @return the integer; -1 where there is none.
 */
static
int64_t
d_internal_epc_int(
    struct dj_env_printer* _printer,
    const char*            _scope,
    const char*            _name
)
{
    struct dj_option_env*   env   = d_env_printer_env(_printer);
    struct dj_option_result var   = d_option_env_find(env,
                                                      _name,
                                                      strlen(_name));
    struct dj_option_result scope = (_scope != NULL)
                                        ? d_option_env_find_scope(
                                              env,
                                              _scope,
                                              strlen(_scope))
                                        : d_option_ok(D_OPTION_ENV_GLOBAL);

    return ( (var.is_ok) &&
             (scope.is_ok) )
               ? d_option_env_int(env,
                                  (uint32_t)scope.payload.value,
                                  (uint32_t)var.payload.value)
               : -1;
}

/**
 * @brief The suite's filter: shows as told, and counts calls that saw an
 *        item's place, which the header says is not yet known.
 *
 * @param[in] _context  unused.
 * @param[in] _item     the item.
 * @return as told.
 */
static
int32_t
d_internal_epc_filter(
    void*                     _context,
    const struct dj_env_item* _item
)
{
    (void)_context;
    ++dj_internal_epc_hooks.asked;

    if ( (_item->index != 0u)          ||
         (_item->count != 0u)          ||
         (_item->section_index != 0u)  ||
         (_item->section_count != 0u)  ||
         (_item->width != 0u) )
    {
        ++dj_internal_epc_hooks.placed;
    }

    return dj_internal_epc_hooks.show;
}

/**
 * @brief The suite's field hook: writes the program's own variable, or stops
 *        the print, as told.
 *
 * @param[in]  _context  unused.
 * @param[in]  _item     the item; unused.
 * @param[in]  _field    the field.
 * @param[out] _value    its value.
 * @return 1 when it wrote it, 0 to leave it, -1 to stop.
 */
static
int32_t
d_internal_epc_field(
    void*                     _context,
    const struct dj_env_item* _item,
    uint32_t                  _field,
    struct dj_ostream_value*  _value
)
{
    (void)_context;
    (void)_item;

    if (dj_internal_epc_hooks.stop != 0)
    {
        return -1;
    }

    if (_field == dj_internal_epc_hooks.own)
    {
        ++dj_internal_epc_hooks.own_seen;
        *_value = d_ostream_value_text("computed");

        return 1;
    }

    return 0;
}

/**
 * @brief A destination that keeps a count of the bytes it was given.
 *
 * @param[in,out] _context  the count, a size_t.
 * @param[in]     _data     the bytes; unused.
 * @param[in]     _size     their count.
 * @return the bytes taken: all.
 */
static
size_t
d_internal_epc_count(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    (void)_data;
    *(size_t*)_context += _size;

    return _size;
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_epc_making
  Making a printer, alone and in a parent.
  Tests the following:
  - init and init_in refuse a null printer; init_in with a null parent
    makes one as init does, and both print the same
  - env is the frame, null for a null printer
  - var_id gives each printer variable an id, all distinct, and NONE for a
    variable that is none
  - a printer made in another reads its variables, so the parent's binding
    is its default, and binds what is its alone
  - released, a printer made in a parent prints only its failure; released
    again, or null, nothing happens
*/
static
void
d_tests_epc_making(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer alone;
    static struct dj_env_printer plain;
    static struct dj_env_printer child;
    static char                  first[4096];
    bool                         distinct = true;
    bool                         some     = true;

    (void)d_test_suite_test(_suite,
                            "making a printer");
    (void)d_test_suite_describe(_suite,
                                "alone or in a parent; its ids; released");

    D_TEST_CHECK(_suite,
                 d_env_printer_init(NULL) == 0);
    D_TEST_CHECK(_suite,
                 d_env_printer_init_in(NULL,
                                       NULL) == 0);
    D_TEST_CHECK(_suite,
                 d_env_printer_init(&alone) == 1);
    D_TEST_CHECK(_suite,
                 d_env_printer_init_in(&plain,
                                       NULL) == 1);
    D_TEST_CHECK(_suite,
                 d_env_printer_env(NULL) == NULL);
    D_TEST_CHECK(_suite,
                 d_env_printer_env(&alone) == &alone.env);

    // both print the same
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&alone) == 1);
    memcpy(first,
           dj_internal_epc_out.text,
           sizeof(first));
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&plain) == 1);
    D_TEST_CHECK(_suite,
                 strcmp(first, dj_internal_epc_out.text) == 0);

    // each variable an id, none twice
    for (int32_t v = 0; v < (int32_t)D_ENV_PRINTER_VARS; ++v)
    {
        const uint32_t id = d_env_printer_var_id(&alone, v);

        some = some && (id != D_OPTION_ENV_NONE);

        for (int32_t w = 0; w < v; ++w)
        {
            distinct = distinct && (d_env_printer_var_id(&alone, w) != id);
        }
    }

    D_TEST_CHECK(_suite,
                 some);
    D_TEST_CHECK(_suite,
                 distinct);
    D_TEST_CHECK(_suite,
                 d_env_printer_var_id(&alone, -1) == D_OPTION_ENV_NONE);
    D_TEST_CHECK(_suite,
                 d_env_printer_var_id(&alone,
                                      (int32_t)D_ENV_PRINTER_VARS) ==
                 D_OPTION_ENV_NONE);

    // in a parent: its variables, its bindings as defaults, its own apart
    D_TEST_CHECK(_suite,
                 d_env_printer_put(&alone, "title=Parent").is_ok);
    D_TEST_CHECK(_suite,
                 d_env_printer_init_in(&child,
                                       d_env_printer_env(&alone)) == 1);
    D_TEST_CHECK(_suite,
                 d_env_printer_var_id(&child, D_ENV_PRINTER_TITLE) ==
                 d_env_printer_var_id(&alone, D_ENV_PRINTER_TITLE));
    D_TEST_CHECK(_suite,
                 ( (d_internal_epc_text(&child, NULL, "title") != NULL)  &&
                   (strcmp(d_internal_epc_text(&child, NULL, "title"),
                           "Parent") == 0) ));
    D_TEST_CHECK(_suite,
                 d_env_printer_put(&child, "title=Child").is_ok);
    D_TEST_CHECK(_suite,
                 strcmp(d_internal_epc_text(&alone, NULL, "title"),
                        "Parent") == 0);
    D_TEST_CHECK(_suite,
                 strcmp(d_internal_epc_text(&child, NULL, "title"),
                        "Child") == 0);

    // released: its failure only, and again nothing
    d_env_printer_release(&child);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&child) == 0);
    D_TEST_CHECK(_suite,
                 d_ostream_status(&dj_internal_epc_out.os) ==
                 D_OSTREAM_INVALID);
    d_env_printer_release(&child);
    d_env_printer_release(NULL);
    d_env_printer_release(&alone);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&alone) == 1);

    return;
}

/*
d_tests_epc_depth
  A chain of printers.
  Tests the following:
  - a printer may be made under D_OPTION_ENV_DEPTH_MAX ancestors, each
    reading the root's variables, and one more is refused
*/
static
void
d_tests_epc_depth(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer chain[D_OPTION_ENV_DEPTH_MAX + 2u];
    size_t                       made  = 1u;
    bool                         reads = true;

    (void)d_test_suite_test(_suite,
                            "a chain's depth");
    (void)d_test_suite_describe(_suite,
                                "255 ancestors, and no more");

    D_TEST_CHECK(_suite,
                 d_env_printer_init(&chain[0]) == 1);

    // each under the last, as deep as a frame may be
    while ( (made <= (size_t)D_OPTION_ENV_DEPTH_MAX) &&
            (d_env_printer_init_in(&chain[made],
                                   d_env_printer_env(&chain[made - 1u])) == 1) )
    {
        reads = reads && (d_env_printer_var_id(&chain[made],
                                               D_ENV_PRINTER_STYLE) ==
                          d_env_printer_var_id(&chain[0],
                                               D_ENV_PRINTER_STYLE));
        ++made;
    }

    D_TEST_CHECK(_suite,
                 made == (size_t)D_OPTION_ENV_DEPTH_MAX + 1u);
    D_TEST_CHECK(_suite,
                 reads);
    D_TEST_CHECK(_suite,
                 d_env_printer_init_in(&chain[made],
                                       d_env_printer_env(&chain[made - 1u]))
                 == 0);

    // the deepest prints
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&chain[made - 1u]) == 1);

    while (made > 1u)
    {
        --made;
        d_env_printer_release(&chain[made]);
    }

    return;
}

/*
d_tests_epc_reset
  Resetting.
  Tests the following:
  - every binding of the printer's frame goes; the hooks and the
    declarations are kept
  - a printer made in a parent reads the parent's bindings again
  - null is ignored
*/
static
void
d_tests_epc_reset(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer parent;
    static struct dj_env_printer child;

    (void)d_test_suite_test(_suite,
                            "resetting");
    (void)d_test_suite_describe(_suite,
                                "bindings go; hooks and declarations stay");

    (void)d_env_printer_init(&parent);
    D_TEST_CHECK(_suite,
                 d_env_printer_declare(&parent,
                                       &dj_internal_epc_own[0]).is_ok);
    D_TEST_CHECK(_suite,
                 d_env_printer_load(&parent,
                                    "style=keyvalue; title=Bound; marker=+",
                                    NULL).is_ok);
    memset(&dj_internal_epc_hooks,
           0,
           sizeof(dj_internal_epc_hooks));
    dj_internal_epc_hooks.show = 0;
    d_env_printer_set_filter(&parent,
                             d_internal_epc_filter,
                             NULL);
    d_env_printer_reset(&parent);
    d_env_printer_reset(NULL);

    D_TEST_CHECK(_suite,
                 strcmp(d_internal_epc_text(&parent, NULL, "title"),
                        "Bound") != 0);
    D_TEST_CHECK(_suite,
                 ( (d_internal_epc_text(&parent, NULL, "marker") != NULL)  &&
                   (strcmp(d_internal_epc_text(&parent, NULL, "marker"),
                           "=>") == 0) ));

    // the filter, kept, still hides every item
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&parent) == 1);
    D_TEST_CHECK(_suite,
                 dj_internal_epc_hooks.asked > 0);
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_epc_out.text, "Debug") == NULL);
    d_env_printer_set_filter(&parent,
                             NULL,
                             NULL);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&parent) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("Debug"));

    // in a parent: the parent's binding again
    D_TEST_CHECK(_suite,
                 d_env_printer_put(&parent, "title=Above").is_ok);
    (void)d_env_printer_init_in(&child,
                                d_env_printer_env(&parent));
    D_TEST_CHECK(_suite,
                 d_env_printer_put(&child, "title=Mine").is_ok);
    d_env_printer_reset(&child);
    D_TEST_CHECK(_suite,
                 strcmp(d_internal_epc_text(&child, NULL, "title"),
                        "Above") == 0);
    d_env_printer_release(&child);

    return;
}

/*
d_tests_epc_declare
  A program's own variables.
  Tests the following:
  - a null printer, declaration or name is INVALID_ARGUMENT
  - a name a field has, or a printer variable has, is KEY_DUPLICATE
  - the first is field D_ENV_FIELDS plus D_ENV_PRINTER_VARS, each next one
    more, and a template names it
  - past D_CFG_ENV_PRINTER_VARIABLES of them, CAPACITY
*/
static
void
d_tests_epc_declare(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer     printer;
    static struct dj_option_env_var  many[D_CFG_ENV_PRINTER_VARIABLES];
    static char                      names[D_CFG_ENV_PRINTER_VARIABLES][8];
    struct dj_option_env_var         unnamed = dj_internal_epc_own[0];
    struct dj_option_result          result;
    size_t                           taken   = 0u;

    unnamed.name = NULL;
    (void)d_test_suite_test(_suite,
                            "declaring");
    (void)d_test_suite_describe(_suite,
                                "by name and by room; the field it is");

    (void)d_env_printer_init(&printer);
    result = d_env_printer_declare(NULL, &dj_internal_epc_own[0]);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_declare(&printer, NULL);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_declare(&printer, &unnamed);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_declare(&printer, &dj_internal_epc_own[1]);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    result = d_env_printer_declare(&printer, &dj_internal_epc_own[2]);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);

    // the first: its field, named by a template
    result = d_env_printer_declare(&printer, &dj_internal_epc_own[0]);
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (result.payload.value ==
                    (uint32_t)(D_ENV_FIELDS + D_ENV_PRINTER_VARS)) ));
    D_TEST_CHECK(_suite,
                 d_env_printer_load(&printer,
                                    "style=text; sections=build; show_title=0;"
                                    "entry=\"{marker}{name};\"",
                                    NULL).is_ok);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("=>type;=>debug;"));
    D_TEST_CHECK(_suite,
                 d_env_printer_put(&printer, "marker=@").is_ok);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("@type;@debug;"));

    // each next one more, to the room, then CAPACITY
    taken = 1u;

    for (size_t i = 0u; i < (size_t)D_CFG_ENV_PRINTER_VARIABLES; ++i)
    {
        (void)snprintf(names[i],
                       sizeof(names[i]),
                       "own%u",
                       (unsigned)i);
        many[i]      = dj_internal_epc_own[0];
        many[i].name = names[i];
    }

    for (size_t i = 0u; taken < D_TESTS_EPC_ROOM; ++i)
    {
        result = d_env_printer_declare(&printer, &many[i]);

        if ( (!result.is_ok) ||
             (result.payload.value !=
              (uint32_t)(D_ENV_FIELDS + D_ENV_PRINTER_VARS + taken)) )
        {
            break;
        }

        ++taken;
    }

    D_TEST_CHECK(_suite,
                 taken == D_TESTS_EPC_ROOM);
    result = d_env_printer_declare(&printer, &many[taken]);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_CAPACITY);

    return;
}

/*
d_tests_epc_setting
  Setting variables.
  Tests the following:
  - set refuses a null printer or name; sets from text, globally and in a
    section's scope; a name that is none fails as option_env's assign does
  - a template that does not compile is made, reported as INVALID_ARGUMENT
    with the last error saying which, and printing refuses until mended
  - put, load and import refuse a null printer; load says where a failing
    statement starts; import with a prefix nothing has sets nothing
*/
static
void
d_tests_epc_setting(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer printer;
    struct dj_option_result      result;
    size_t                       offset = 0u;

    (void)d_test_suite_test(_suite,
                            "setting");
    (void)d_test_suite_describe(_suite,
                                "by name, statement, script, environment");

    (void)d_env_printer_init(&printer);
    result = d_env_printer_set(NULL, "title", "x");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_set(&printer, NULL, "x");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TEST_CHECK(_suite,
                 d_env_printer_set(&printer, "key_width", "30").is_ok);
    D_TEST_CHECK(_suite,
                 d_env_printer_set(&printer, "build.key_width", "12").is_ok);
    D_TEST_CHECK(_suite,
                 d_internal_epc_int(&printer, NULL, "key_width") == 30);
    D_TEST_CHECK(_suite,
                 d_internal_epc_int(&printer, "build", "key_width") == 12);
    D_TEST_CHECK(_suite,
                 d_internal_epc_int(&printer, "posix", "key_width") == 30);
    result = d_env_printer_set(&printer, "nonesuch", "1");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_KEY_ABSENT);

    // a template that does not compile: made, reported, printing refused
    D_TEST_CHECK(_suite,
                 d_env_printer_set(&printer, "style", "text").is_ok);
    result = d_env_printer_set(&printer, "entry", "{nonesuch}");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TEST_CHECK(_suite,
                 ( (d_env_printer_last_error(&printer)->part ==
                    D_ENV_TEMPLATE_ENTRY)                          &&
                   (d_env_printer_last_error(&printer)->status !=
                    D_OSTREAM_TEMPLATE_OK) ));
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 0);
    D_TEST_CHECK(_suite,
                 d_ostream_status(&dj_internal_epc_out.os) ==
                 D_OSTREAM_INVALID);
    D_TEST_CHECK(_suite,
                 d_env_printer_set(&printer, "entry", "{name}\n").is_ok);
    D_TEST_CHECK(_suite,
                 d_env_printer_last_error(&printer)->status ==
                 D_OSTREAM_TEMPLATE_OK);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("type\ndebug\n"));

    // statements, scripts, the environment
    result = d_env_printer_put(NULL, "title=x");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_load(NULL, "title=x", NULL);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_import(NULL, D_ENV_PRINTER_ENV_PREFIX);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_load(&printer,
                                "title=a; nonesuch=1",
                                &offset);
    D_TEST_CHECK(_suite,
                 ( (!result.is_ok) &&
                   (offset == 9u) ));
    D_TEST_CHECK(_suite,
                 d_env_printer_import(&printer,
                                      "DJINTERP_TESTS_EPC_NONE_").is_ok);
    D_TEST_CHECK(_suite,
                 strcmp(d_internal_epc_text(&printer, NULL, "title"),
                        "a") == 0);

    return;
}

/*
d_tests_epc_templates
  Templates, set by part.
  Tests the following:
  - a null printer, or a part that is none, is INVALID_ARGUMENT
  - a template kept gives the template variable's index; one that does not
    compile is refused, and the one before it kept
  - null gives the part the style's template again
*/
static
void
d_tests_epc_templates(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer printer;
    static char                  styled[4096];
    struct dj_option_result      result;

    (void)d_test_suite_test(_suite,
                            "templates");
    (void)d_test_suite_describe(_suite,
                                "kept, refused, and the style's again");

    (void)d_env_printer_init(&printer);
    (void)d_env_printer_load(&printer,
                             "sections=build; show_title=0",
                             NULL);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    memcpy(styled,
           dj_internal_epc_out.text,
           sizeof(styled));

    result = d_env_printer_set_template(NULL,
                                        D_ENV_TEMPLATE_ENTRY,
                                        "{name}");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_set_template(&printer, -1, "{name}");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    result = d_env_printer_set_template(&printer,
                                        D_ENV_TEMPLATE_COUNT,
                                        "{name}");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);

    // kept: the variable's index
    result = d_env_printer_set_template(&printer,
                                        D_ENV_TEMPLATE_ENTRY,
                                        "<{name}>");
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (result.payload.value ==
                    d_env_printer_var_id(&printer, D_ENV_PRINTER_ENTRY)) ));
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("<type>"));

    // refused: the one before kept
    result = d_env_printer_set_template(&printer,
                                        D_ENV_TEMPLATE_ENTRY,
                                        "<{nonesuch}>");
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("<type>"));

    // null: the style's again
    D_TEST_CHECK(_suite,
                 d_env_printer_set_template(&printer,
                                            D_ENV_TEMPLATE_ENTRY,
                                            NULL).is_ok);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 strcmp(dj_internal_epc_out.text, styled) == 0);

    return;
}

/*
d_tests_epc_printing
  Printing.
  Tests the following:
  - a null stream returns 0; a null printer or report returns 0 and is
    recorded as D_OSTREAM_INVALID
  - a print writes only: a buffered destination is given nothing until the
    stream is flushed
  - the filter is asked before an item's place is known, and an item it
    refuses does not show
  - the field hook writes a program's own variable, by its field number;
    one that stops the print returns 0, recorded as D_OSTREAM_INVALID
*/
static
void
d_tests_epc_printing(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer printer;
    static unsigned char         buffer[4096];
    struct dj_ostream            os;
    size_t                       given  = 0u;
    struct dj_pack_sink          sink   = { d_internal_epc_count, &given };
    struct dj_option_result      result;

    (void)d_test_suite_test(_suite,
                            "printing");
    (void)d_test_suite_describe(_suite,
                                "writes only; filter and field hooks");

    (void)d_env_printer_init(&printer);
    D_TEST_CHECK(_suite,
                 d_env_printer_print(&printer,
                                     NULL,
                                     &dj_internal_epc_report) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(NULL) == 0);
    D_TEST_CHECK(_suite,
                 d_ostream_status(&dj_internal_epc_out.os) ==
                 D_OSTREAM_INVALID);
    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    D_TEST_CHECK(_suite,
                 d_env_printer_print(&printer,
                                     &dj_internal_epc_out.os,
                                     NULL) == 0);
    D_TEST_CHECK(_suite,
                 d_ostream_status(&dj_internal_epc_out.os) ==
                 D_OSTREAM_INVALID);

    // writes only: nothing reaches the destination before a flush
    memset(&os,
           0,
           sizeof(os));
    D_TEST_CHECK(_suite,
                 ( (d_ostream_init(&os, sink, NULL, 0) == 1)            &&
                   (d_ostream_set_buffer(&os, buffer, sizeof(buffer)) == 1) ));
    D_TEST_CHECK(_suite,
                 d_env_printer_print(&printer,
                                     &os,
                                     &dj_internal_epc_report) == 1);
    D_TEST_CHECK(_suite,
                 given == 0u);
    (void)d_ostream_flush(&os);
    D_TEST_CHECK(_suite,
                 given > 0u);
    (void)d_ostream_close(&os);

    // the filter: asked before the place is known; what it refuses hides
    memset(&dj_internal_epc_hooks,
           0,
           sizeof(dj_internal_epc_hooks));
    dj_internal_epc_hooks.show = 0;
    d_env_printer_set_filter(&printer,
                             d_internal_epc_filter,
                             NULL);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 dj_internal_epc_hooks.asked > 0);
    D_TEST_CHECK(_suite,
                 dj_internal_epc_hooks.placed == 0);
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_epc_out.text, "Debug") == NULL);
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_epc_out.text, "not POSIX") == NULL);
    d_env_printer_set_filter(&printer,
                             NULL,
                             NULL);

    // the field hook: a program's own variable, computed
    result = d_env_printer_declare(&printer, &dj_internal_epc_own[0]);
    D_TEST_CHECK(_suite,
                 result.is_ok);
    dj_internal_epc_hooks.own = (uint32_t)result.payload.value;
    d_env_printer_set_field(&printer,
                            d_internal_epc_field,
                            NULL);
    D_TEST_CHECK(_suite,
                 d_env_printer_load(&printer,
                                    "style=text; sections=build; show_title=0;"
                                    "entry=\"{marker}:{name};\"",
                                    NULL).is_ok);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 dj_internal_epc_hooks.own_seen > 0);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("computed:type;computed:debug;"));

    // a hook that stops the print
    dj_internal_epc_hooks.stop = 1;
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 0);
    D_TEST_CHECK(_suite,
                 d_ostream_status(&dj_internal_epc_out.os) ==
                 D_OSTREAM_INVALID);
    dj_internal_epc_hooks.stop = 0;
    d_env_printer_set_field(&printer,
                            NULL,
                            NULL);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("=>:type;"));

    return;
}

/*
d_tests_epc_dump
  The dump.
  Tests the following:
  - with nothing bound and no defaults, no setting is written
  - a bound variable is written as "name = value", a scoped one as
    "section.name = value", each with its help as a comment
  - with defaults, an unbound variable is written too, commented out
  - it returns as d_ostream_write does: 1 when the stream took it
*/
static
void
d_tests_epc_dump(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer printer;

    (void)d_test_suite_test(_suite,
                            "the dump");
    (void)d_test_suite_describe(_suite,
                                "bound, scoped, and with defaults");

    (void)d_env_printer_init(&printer);
    (void)d_internal_epc_run(&printer);
    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    memset(dj_internal_epc_out.text,
           0,
           sizeof(dj_internal_epc_out.text));
    D_TEST_CHECK(_suite,
                 d_env_printer_dump(&printer,
                                    &dj_internal_epc_out.os,
                                    0) == 1);
    (void)d_ostream_flush(&dj_internal_epc_out.os);
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_epc_out.text, " = ") == NULL);

    D_TEST_CHECK(_suite,
                 d_env_printer_load(&printer,
                                    "title=Mine; build.show_title=0",
                                    NULL).is_ok);
    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    memset(dj_internal_epc_out.text,
           0,
           sizeof(dj_internal_epc_out.text));
    D_TEST_CHECK(_suite,
                 d_env_printer_dump(&printer,
                                    &dj_internal_epc_out.os,
                                    0) == 1);
    (void)d_ostream_flush(&dj_internal_epc_out.os);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("title = "));
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("Mine"));
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("build.show_title = "));
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("#"));
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_epc_out.text, "key_width") == NULL);

    // with defaults: the unbound too, commented out
    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    memset(dj_internal_epc_out.text,
           0,
           sizeof(dj_internal_epc_out.text));
    D_TEST_CHECK(_suite,
                 d_env_printer_dump(&printer,
                                    &dj_internal_epc_out.os,
                                    1) == 1);
    (void)d_ostream_flush(&dj_internal_epc_out.os);
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("key_width = "));
    D_TEST_CHECK(_suite,
                 d_internal_epc_has("title = "));

    return;
}

/*
d_tests_epc_errors_styles
  The last error, and the styles' templates.
  Tests the following:
  - last_error is null for a null printer, and OK once the program compiled
  - every style has a template for every part; a style or part that is
    none has none
*/
static
void
d_tests_epc_errors_styles(
    struct dj_test_suite* _suite
)
{
    static struct dj_env_printer printer;
    bool                         every = true;

    (void)d_test_suite_test(_suite,
                            "errors and styles");
    (void)d_test_suite_describe(_suite,
                                "the last error; each style's templates");

    (void)d_env_printer_init(&printer);
    D_TEST_CHECK(_suite,
                 d_env_printer_last_error(NULL) == NULL);
    D_TEST_CHECK(_suite,
                 d_internal_epc_run(&printer) == 1);
    D_TEST_CHECK(_suite,
                 d_env_printer_last_error(&printer)->status ==
                 D_OSTREAM_TEMPLATE_OK);

    for (int32_t s = 0; s < (int32_t)D_ENV_STYLE_COUNT; ++s)
    {
        for (int32_t p = 0; p < (int32_t)D_ENV_TEMPLATE_COUNT; ++p)
        {
            every = every && (d_env_style_template(s, p) != NULL);
        }
    }

    D_TEST_CHECK(_suite,
                 every);
    D_TEST_CHECK(_suite,
                 d_env_style_template(-1, D_ENV_TEMPLATE_ENTRY) == NULL);
    D_TEST_CHECK(_suite,
                 d_env_style_template(D_ENV_STYLE_COUNT,
                                      D_ENV_TEMPLATE_ENTRY) == NULL);
    D_TEST_CHECK(_suite,
                 d_env_style_template(D_ENV_STYLE_TEXT, -1) == NULL);
    D_TEST_CHECK(_suite,
                 d_env_style_template(D_ENV_STYLE_TEXT,
                                      D_ENV_TEMPLATE_COUNT) == NULL);

    return;
}

/*
d_tests_epc_one_call
  The one-call print.
  Tests the following:
  - a script that fails prints nothing, returns 0 and is recorded as
    D_OSTREAM_INVALID
  - null prints the defaults; a script is carried out first
*/
static
void
d_tests_epc_one_call(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the one-call print");
    (void)d_test_suite_describe(_suite,
                                "a failing script prints nothing");

    memset(dj_internal_epc_out.text,
           0,
           sizeof(dj_internal_epc_out.text));
    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    D_TEST_CHECK(_suite,
                 d_env_print(&dj_internal_epc_out.os, "nonesuch=1") == 0);
    D_TEST_CHECK(_suite,
                 d_ostream_status(&dj_internal_epc_out.os) ==
                 D_OSTREAM_INVALID);
    (void)d_ostream_flush(&dj_internal_epc_out.os);
    D_TEST_CHECK(_suite,
                 dj_internal_epc_out.text[0] == '\0');

    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    D_TEST_CHECK(_suite,
                 d_env_print(&dj_internal_epc_out.os, NULL) == 1);
    (void)d_ostream_flush(&dj_internal_epc_out.os);
    D_TEST_CHECK(_suite,
                 dj_internal_epc_out.text[0] != '\0');

    (void)d_ostream_init_fixed(&dj_internal_epc_out.os,
                               &dj_internal_epc_out.fixed,
                               dj_internal_epc_out.text,
                               sizeof(dj_internal_epc_out.text),
                               1);
    D_TEST_CHECK(_suite,
                 d_env_print(&dj_internal_epc_out.os,
                             "style=json; sections=build") == 1);
    (void)d_ostream_flush(&dj_internal_epc_out.os);
    D_TEST_CHECK(_suite,
                 dj_internal_epc_out.text[0] == '{');

    return;
}

/*
d_tests_epc_djin
  The djin.
  Tests the following:
  - it is never null
  - registered in a registry of the suite's own, then again, KEY_DUPLICATE;
    taken off it
  - with a printer made in it, a frame with children, registering is
    refused; released, registering is let again
*/
static
void
d_tests_epc_djin(
    struct dj_test_suite* _suite
)
{
    static struct dj_option_env_registry registry;
    static struct dj_env_printer         inside;
    struct dj_option_result              result;

    (void)d_test_suite_test(_suite,
                            "the djin");
    (void)d_test_suite_describe(_suite,
                                "registered once; refused with a child");

    D_TEST_CHECK(_suite,
                 d_env_printer_djin() != NULL);
    D_TEST_CHECK(_suite,
                 d_option_env_registry_init(&registry, "tests").is_ok);
    D_TEST_CHECK(_suite,
                 d_env_printer_register(&registry).is_ok);
    result = d_env_printer_register(&registry);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    D_TEST_CHECK(_suite,
                 d_option_env_registry_remove(&registry,
                                              d_env_printer_djin()).is_ok);

    // a frame with a child cannot become the root's
    D_TEST_CHECK(_suite,
                 d_env_printer_init_in(&inside, d_env_printer_djin()) == 1);
    D_TEST_CHECK(_suite,
                 !d_env_printer_register(&registry).is_ok);
    d_env_printer_release(&inside);
    D_TEST_CHECK(_suite,
                 d_env_printer_register(&registry).is_ok);
    D_TEST_CHECK(_suite,
                 d_option_env_registry_remove(&registry,
                                              d_env_printer_djin()).is_ok);

    return;
}

#endif  // RE_STD_HAS_INT64

/*
d_tests_env_printer_contracts
  The section: env's module, the printer's block, each part of the two
headers a test.
*/
void
d_tests_env_printer_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "env");
    (void)d_test_suite_block(_suite,
                             "the printer's contracts");

#if RE_STD_HAS_INT64
    d_tests_epc_making(_suite);
    d_tests_epc_depth(_suite);
    d_tests_epc_reset(_suite);
    d_tests_epc_declare(_suite);
    d_tests_epc_setting(_suite);
    d_tests_epc_templates(_suite);
    d_tests_epc_printing(_suite);
    d_tests_epc_dump(_suite);
    d_tests_epc_errors_styles(_suite);
    d_tests_epc_one_call(_suite);
    d_tests_epc_djin(_suite);
#endif

    return;
}
