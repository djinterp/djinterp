/*******************************************************************************
* djinterp [test]                                    test_suite_tests_contract.c
*
* test_suite.h's suite, test_contract.h and test_each.h's types: a contract's
* instances, each implementation's block of its own, contract[impl], its
* table current while the block runs; an instance's own setup and teardown;
* the current implementation outside a block and after a setup that fails;
* an instance's tests in a JSON list; and a typed test's cases' names, the
* type's, its commas ';', or the case's index where the run asks.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_contract.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen, strstr


// the contract
//------------------------------------------------------------------------------

// dj_internal_tests_counter_ops
//   struct: the interface the contract is written against: a counter that
// starts at 0 and adds.
struct dj_internal_tests_counter_ops
{
    void (*reset)(int*);
    void (*add)(int*, int);
};

static void
d_internal_tests_counter_reset(
    int* _total
)
{
    *_total = 0;

    return;
}

static void
d_internal_tests_counter_add(
    int* _total,
    int  _value
)
{
    *_total += _value;

    return;
}

static void
d_internal_tests_counter_add_twice(
    int* _total,
    int  _value
)
{
    *_total += 2 * _value;

    return;
}

// two implementations: one that holds to the contract, one that does not
static const struct dj_internal_tests_counter_ops
dj_internal_tests_counter_plain =
{
    &d_internal_tests_counter_reset,
    &d_internal_tests_counter_add
};

static const struct dj_internal_tests_counter_ops
dj_internal_tests_counter_doubled =
{
    &d_internal_tests_counter_reset,
    &d_internal_tests_counter_add_twice
};

// dj_internal_tests_contract_seen
//   variable: the implementations' names the contract's tests ran for, in
// order, separated by spaces; and the hooks' calls.
static D_TESTS_TEST_SUITE_PER_THREAD char dj_internal_tests_contract_seen[256];
static D_TESTS_TEST_SUITE_PER_THREAD int  dj_internal_tests_contract_setups;
static D_TESTS_TEST_SUITE_PER_THREAD int  dj_internal_tests_contract_downs;

// dj_internal_tests_contract_context
//   variable: the context the doubled counter's instance is given.
static int dj_internal_tests_contract_context = 0;

/**
 * @brief Notes the current implementation's name, and its table.
 *
 * @return the table.
 */
static const struct dj_internal_tests_counter_ops*
d_internal_tests_contract_note(void)
{
    const size_t at = strlen(dj_internal_tests_contract_seen);

    (void)snprintf(dj_internal_tests_contract_seen + at,
                   sizeof(dj_internal_tests_contract_seen) - at,
                   "%s ",
                   d_test_contract_name());

    return D_TEST_CONTRACT_TABLE(struct dj_internal_tests_counter_ops);
}

static bool
d_internal_tests_contract_starts(void)
{
    const struct dj_internal_tests_counter_ops* const ops =
        d_internal_tests_contract_note();
    int                                               total = 5;

    D_TEST_REQUIRE(ops != NULL);
    ops->reset(&total);
    D_TEST_EXPECT(total == 0);

    return true;
}

static bool
d_internal_tests_contract_adds(void)
{
    const struct dj_internal_tests_counter_ops* const ops =
        d_internal_tests_contract_note();
    int                                               total = 0;

    D_TEST_REQUIRE(ops != NULL);
    ops->add(&total, 3);
    ops->add(&total, 4);
    D_TEST_EXPECT(total == 7);

    return true;
}

// dj_internal_tests_counter
//   constant: the contract, its tests written once.
static const struct dj_test_case_spec dj_internal_tests_counter[] =
{
    D_TEST_CASE(d_internal_tests_contract_starts, "a reset counter is 0"),
    D_TEST_CASE(d_internal_tests_contract_adds, "it adds what it is given")
};

static bool
d_internal_tests_contract_setup(void)
{
    // the instance is current as its own setup runs
    dj_internal_tests_contract_setups +=
        (strcmp(d_test_contract_name(), "plain") == 0) ? 1 : 100;

    return true;
}

static bool
d_internal_tests_contract_teardown(void)
{
    dj_internal_tests_contract_downs +=
        (d_test_contract_table() == &dj_internal_tests_counter_plain) ? 1
                                                                       : 100;

    return true;
}

static bool
d_internal_tests_contract_refuses(void)
{
    return false;
}

// the instances: plain with hooks of its own, doubled without, and one
// whose setup fails
D_TEST_CONTRACT_IMPL_HOOKS(dj_internal_tests_counter, plain,
                           "the counter that adds",
                           &dj_internal_tests_counter_plain, NULL,
                           &d_internal_tests_contract_setup,
                           &d_internal_tests_contract_teardown);
D_TEST_CONTRACT_IMPL(dj_internal_tests_counter, doubled,
                     "the counter that adds twice",
                     &dj_internal_tests_counter_doubled,
                     &dj_internal_tests_contract_context);
D_TEST_CONTRACT_IMPL_HOOKS(dj_internal_tests_counter, refused,
                           "the counter whose setup fails",
                           &dj_internal_tests_counter_plain, NULL,
                           &d_internal_tests_contract_refuses, NULL);

static const struct dj_test_block_spec dj_internal_tests_contract_blocks[] =
{
    D_TEST_CONTRACT_BLOCK(dj_internal_tests_counter, plain),
    D_TEST_CONTRACT_BLOCK(dj_internal_tests_counter, doubled)
};

static const struct dj_test_module_spec dj_internal_tests_contract_module =
{
    "m", "two counters", dj_internal_tests_contract_blocks, 2u, NULL, NULL,
    NULL
};

static const struct dj_test_block_spec dj_internal_tests_refused_blocks[] =
{
    D_TEST_CONTRACT_BLOCK(dj_internal_tests_counter, refused)
};

static const struct dj_test_module_spec dj_internal_tests_refused_module =
{
    "r", "a counter whose setup fails", dj_internal_tests_refused_blocks, 1u,
    NULL, NULL, NULL
};

/**
 * @brief Runs a module with flags, the report to a file in the leaf's output
 *        directory, and gives back what it wrote.
 *
 * @param[in]  _module  the module.
 * @param[in]  _flag    one more flag; `NULL` for none.
 * @param[out] _code    receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_contract_run(
    const struct dj_test_module_spec* _module,
    const char*                       _flag,
    int*                              _code
)
{
    const struct dj_test_module_spec* modules[1] = { _module };
    char                              path[512]   = {0};
    char                              output[600] = {0};
    char*                             argv[6]     = {NULL};
    int                               argc        = 0;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_contract.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = "--tests";

    // the caller's flag
    if (_flag)
    {
        argv[argc++] = (char*)_flag;
    }

    dj_internal_tests_contract_seen[0] = '\0';
    dj_internal_tests_contract_setups  = 0;
    dj_internal_tests_contract_downs   = 0;
    *_code = d_test_run_modules(argc,
                                argv,
                                "contract",
                                modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

// the tests
//------------------------------------------------------------------------------

/*
d_tests_test_suite_contract_blocks
  A contract's instances in a module.
  Tests the following:
  - each implementation runs every test of the contract, in a block of its
    own, contract[impl], that its descriptor describes
  - each test finds its implementation's table and name
  - the implementation that breaks the contract fails, in its block alone
  - an instance's own setup and teardown run once, while it is current
  - no implementation is current after the run
*/
bool
d_tests_test_suite_contract_blocks(void)
{
    int         code = 0;
    char* const text = d_internal_tests_contract_run(
                           &dj_internal_tests_contract_module,
                           NULL,
                           &code);

    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "  block dj_internal_tests_counter[plain]\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "  block dj_internal_tests_counter[doubled]\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "tests:   4 (3 passed, 1 failed, 0 skipped)"));
    D_TEST_EXPECT(strcmp(dj_internal_tests_contract_seen,
                         "plain plain doubled doubled ") == 0);
    D_TEST_EXPECT(dj_internal_tests_contract_setups == 1);
    D_TEST_EXPECT(dj_internal_tests_contract_downs == 1);
    D_TEST_EXPECT(d_test_contract_current() == NULL);
    free(text);

    return true;
}

/*
d_tests_test_suite_contract_current
  The current implementation.
  Tests the following:
  - outside a contract's block: no table, no context, no instance, and ""
  - entering makes the instance's table, context and name current, and
    leaving makes none
  - a setup that fails leaves none current, and its block's tests do not
    run
  - entering NULL is refused
*/
bool
d_tests_test_suite_contract_current(void)
{
    const struct dj_test_contract_instance* const doubled =
        &D_TEST_CONTRACT_INSTANCE(dj_internal_tests_counter, doubled);
    int                                           code    = 0;
    char*                                         text    = NULL;

    D_TEST_REQUIRE(d_test_contract_current() == NULL);
    D_TEST_EXPECT(d_test_contract_table() == NULL);
    D_TEST_EXPECT(d_test_contract_context() == NULL);
    D_TEST_EXPECT(strcmp(d_test_contract_name(), "") == 0);

    // in and out
    D_TEST_REQUIRE(d_test_contract_enter(doubled));
    D_TEST_EXPECT(d_test_contract_current() == doubled);
    D_TEST_EXPECT(d_test_contract_table() ==
                  (const void*)&dj_internal_tests_counter_doubled);
    D_TEST_EXPECT(d_test_contract_context() ==
                  (void*)&dj_internal_tests_contract_context);
    D_TEST_EXPECT(strcmp(d_test_contract_name(), "doubled") == 0);
    D_TEST_EXPECT(strcmp(doubled->block,
                         "dj_internal_tests_counter[doubled]") == 0);
    D_TEST_EXPECT(doubled->count == 2u);
    D_TEST_EXPECT(d_test_contract_leave(doubled));
    D_TEST_EXPECT(d_test_contract_current() == NULL);

    // a setup that fails
    D_TEST_EXPECT(!d_test_contract_enter(
                       &D_TEST_CONTRACT_INSTANCE(dj_internal_tests_counter,
                                                 refused)));
    D_TEST_EXPECT(d_test_contract_current() == NULL);
    text = d_internal_tests_contract_run(&dj_internal_tests_refused_module,
                                         NULL,
                                         &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(dj_internal_tests_contract_seen[0] == '\0');
    D_TEST_EXPECT(d_test_contract_current() == NULL);
    free(text);

    // none at all
    D_TEST_EXPECT(!d_test_contract_enter(NULL));
    D_TEST_EXPECT(d_test_contract_leave(NULL));

    return true;
}

/*
d_tests_test_suite_contract_list
  An instance's tests in a list.
  Tests the following:
  - a list names each instance's tests under its block, each at the place
    its row was written
*/
bool
d_tests_test_suite_contract_list(void)
{
    int         code = 0;
    char* const text = d_internal_tests_contract_run(
                           &dj_internal_tests_contract_module,
                           "--list=json",
                           &code);

    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "\"path\": \"m/dj_internal_tests_counter[plain]/"
                      "d_internal_tests_contract_adds\""));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "\"block\": \"dj_internal_tests_counter[doubled]\""));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "test_suite_tests_contract.c\", \"line\": "));
    D_TEST_EXPECT(dj_internal_tests_contract_seen[0] == '\0');
    free(text);

    return true;
}

static const char*
d_internal_tests_contract_type_name(void)
{
    return "std::pair<int, long>";
}

static const char*
d_internal_tests_contract_no_name(void)
{
    return NULL;
}

static bool
d_internal_tests_contract_type_body(void)
{
    return true;
}

/*
d_tests_test_suite_contract_types
  A typed test's cases' names, and its runner.
  Tests the following:
  - a type's name, each comma written ';' and the space after it dropped
  - the index, where the run names typed cases by it, or the type has no
    name
  - a name cut to its room
  - the setting the calling thread's, given back
  - outside a typed test's case, its runner runs nothing
*/
bool
d_tests_test_suite_contract_types(void)
{
    const struct dj_test_type_case named   = {
        &d_internal_tests_contract_type_name,
        &d_internal_tests_contract_type_body };
    const struct dj_test_type_case unnamed = {
        &d_internal_tests_contract_no_name,
        &d_internal_tests_contract_type_body };
    char                           name[D_TEST_EACH_NAME_MAX] = {0};
    char                           small[8]                   = {0};
    const bool                     was     =
        d_test_each_set_type_names(true);

    D_TEST_EXPECT(d_test_each_type_name(NULL,
                                        &named,
                                        0u,
                                        name,
                                        sizeof(name)) == 19);
    D_TEST_EXPECT(strcmp(name, "std::pair<int;long>") == 0);
    D_TEST_EXPECT(d_test_each_type_name(NULL,
                                        &unnamed,
                                        0u,
                                        name,
                                        sizeof(name)) == -1);
    D_TEST_EXPECT(d_test_each_type_name(NULL,
                                        &named,
                                        0u,
                                        small,
                                        sizeof(small)) == 7);
    D_TEST_EXPECT(strcmp(small, "std::pa") == 0);

    // by index, as the run asks
    D_TEST_EXPECT(d_test_each_set_type_names(false));
    D_TEST_EXPECT(!d_test_each_type_names());
    D_TEST_EXPECT(d_test_each_type_name(NULL,
                                        &named,
                                        0u,
                                        name,
                                        sizeof(name)) == -1);
    D_TEST_EXPECT(!d_test_each_set_type_names(was));
    D_TEST_EXPECT(d_test_each_type_names() == was);

    // the runner, with no case
    D_TEST_EXPECT(!d_test_each_type_run());

    return true;
}

/*
d_tests_test_suite_contract_flags
  The flags.
  Tests the following:
  - --no-type-names and --type-names, read into the options
*/
bool
d_tests_test_suite_contract_flags(void)
{
    struct dj_test_suite_options options;
    char*                        off[] = { "tests", "--no-type-names" };
    char*                        on[]  = { "tests", "--type-names" };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.type_names ==
                  (D_INTERNAL_TEST_SUITE_TYPE_NAMES != 0));
    D_TEST_REQUIRE(d_test_suite_options_parse(&options,
                                              2,
                                              off) == 0);
    D_TEST_EXPECT(!options.type_names);
    D_TEST_REQUIRE(d_test_suite_options_parse(&options,
                                              2,
                                              on) == 0);
    D_TEST_EXPECT(options.type_names);

    return true;
}
