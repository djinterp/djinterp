/*******************************************************************************
* djinterp [test]                                          register_tests_main.c
*
* The checks of test_register.h's suite, in a main of its own: the program
* registers tests in C and C++ files (register_tests_a.c, _b.c, _c.cpp) and
* one by hand, then reads them back, lists them, runs them and runs a part
* of them, and checks each against what the files say.
*   Its checks are plain: each that fails says so on stderr and the program
* ends 1, so the run it checks is the only DTest run in it. The program's
* name is its module's for the file that names none, and argv[0] gives it,
* so the expected paths are built from it.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/test/c/register/register_tests_main.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <stdio.h>   // fprintf, snprintf, remove
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strstr
// djinterp
#include "./register_tests.h"  // d_tests_register_log


// D_TESTS_REGISTER_DIR
//   constant: where the inner runs write.
#if defined(D_TEST_OUTPUT_DIR)
    #define D_TESTS_REGISTER_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_REGISTER_DIR "."
#endif  // D_TEST_OUTPUT_DIR

// dj_internal_tests_register_failures
//   variable: how many checks failed.
static int dj_internal_tests_register_failures = 0;

// a check: says where it failed, and counts it
#define D_INTERNAL_TESTS_REGISTER_CHECK(_expr)                                 \
    d_internal_tests_register_check((_expr), #_expr, __LINE__)

static void
d_internal_tests_register_check(
    bool        _ok,
    const char* _text,
    int         _line
)
{
    if (!_ok)
    {
        fprintf(stderr,
                "FAIL register_tests_main.c:%d: %s\n",
                _line,
                _text);
        dj_internal_tests_register_failures++;
    }

    return;
}

// the test handed over by hand, in a module of its own, last by its name
static bool
d_internal_tests_register_extra(void)
{
    return d_tests_register_ran(8);
}

static struct dj_test_registration dj_internal_tests_register_extra =
{
    "\"zz_extra\"", "hand", "twice", "handed over twice, run once",
    &d_internal_tests_register_extra, 0u, "register_tests_main.c", 1, NULL,
    NULL, NULL, NULL
};

/**
 * @brief Whether the log holds these numbers, in this order, and no others.
 */
static bool
d_internal_tests_register_ran(
    const int* _numbers,
    size_t     _count
)
{
    const int*   logged = NULL;
    const size_t count  = d_tests_register_log(&logged);
    bool         same   = (count == _count);

    for (size_t i = 0u; ( (same) && (i < _count) ); i++)
    {
        same = (logged[i] == _numbers[i]);
    }

    return same;
}

/**
 * @brief Reads a file whole, a NUL after it.
 */
static char*
d_internal_tests_register_read(
    const char* _path
)
{
    FILE*  file   = NULL;
    char*  text   = NULL;
    size_t length = 0u;

#if defined(_MSC_VER)
    if (fopen_s(&file,
                _path,
                "rb") != 0)
    {
        file = NULL;
    }
#else
    file = fopen(_path,
                 "rb");
#endif  // _MSC_VER

    if (!file)
    {
        return NULL;
    }

    text = (char*)malloc(65536u);

    if (text)
    {
        length       = fread(text,
                             1u,
                             65535u,
                             file);
        text[length] = '\0';
    }

    fclose(file);

    return text;
}

/**
 * @brief The helpers that name a program and a module.
 */
static void
d_internal_tests_register_names(void)
{
    char out[64] = {0};

    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_program_name("/a/b/prog.exe", out, sizeof(out)),
               "prog") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_program_name("C:\\x\\y.z.exe", out, sizeof(out)),
               "y.z") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_program_name(".hidden", out, sizeof(out)),
               ".hidden") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_program_name("dir/", out, sizeof(out)),
               "tests") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_program_name(NULL, out, sizeof(out)),
               "tests") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_program_name("abcdefgh", out, 4u),
               "abc") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_registered_module("D_TEST_MODULE", "p", out,
                                        sizeof(out)),
               "p") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_registered_module("D_TEST_MODULE", NULL, out,
                                        sizeof(out)),
               "D_TEST_MODULE") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_registered_module("\"quoted\"", "p", out,
                                        sizeof(out)),
               "quoted") == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        strcmp(d_test_registered_module("plain", "p", out, sizeof(out)),
               "plain") == 0);

    return;
}

/**
 * @brief The records, read back in the run's order.
 */
static void
d_internal_tests_register_records(
    const char* _program
)
{
    size_t                        count    = 0u;
    struct dj_test_registration** records  =
        d_test_registered(D_INTERNAL_TEST_SECTION_BEGIN,
                          D_INTERNAL_TEST_SECTION_END,
                          _program,
                          &count);
    static const char* const      blocks[] = { "alpha", "delta", "gamma",
                                               "alpha", "alpha", "alpha",
                                               "beta", "counted[first]",
                                               "typed", "hand" };
    static const char* const      names[]  = { "b_first", "fails_when_asked",
                                               "slow_enough", "a_two",
                                               "a_one", "c_cpp", "b_one",
                                               "first", "sized", "twice" };
    const size_t                  typed    =
        (d_tests_register_typed() != 0u) ? 1u : 0u;
    const size_t                  expected = 9u + typed;

    D_INTERNAL_TESTS_REGISTER_CHECK(count == expected);

    // each record's block and name, the typed test's only where it is built
    for (size_t i = 0u; ( (records) && (i < count) && (i < expected) ); i++)
    {
        const size_t at = ( (i >= 8u) && (!typed) ) ? (i + 1u) : i;

        D_INTERNAL_TESTS_REGISTER_CHECK(strcmp(records[i]->block,
                                               blocks[at]) == 0);
        D_INTERNAL_TESTS_REGISTER_CHECK(strcmp(records[i]->name,
                                               names[at]) == 0);
    }

    if ( (records) &&
         (count == expected) )
    {
        // the contract's instance: a block of its own, its tests its own
        D_INTERNAL_TESTS_REGISTER_CHECK(records[7]->fn == NULL);
        D_INTERNAL_TESTS_REGISTER_CHECK( (records[7]->contract != NULL) &&
                                         (records[7]->contract->count ==
                                          2u) );
        D_INTERNAL_TESTS_REGISTER_CHECK(records[2]->timeout_ms == 5000u);
        D_INTERNAL_TESTS_REGISTER_CHECK(records[0]->timeout_ms == 0u);
        D_INTERNAL_TESTS_REGISTER_CHECK(
            strcmp(records[0]->module, "D_TEST_MODULE") == 0);
        D_INTERNAL_TESTS_REGISTER_CHECK(
            strcmp(records[3]->module, "registered") == 0);
        D_INTERNAL_TESTS_REGISTER_CHECK(records[3]->line <
                                        records[4]->line);
        D_INTERNAL_TESTS_REGISTER_CHECK(
            strcmp(records[4]->descriptor,
                   "the second in block alpha, by its line") == 0);
    }

    free(records);

    return;
}

/*
main
  The names, the records, a list, a whole run, a filtered one and a
failing one.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    char              program[128] = {0};
    char              path[512]    = {0};
    char              output[600]  = {0};
    char              expected[2048] = {0};
    char*             listed       = NULL;
    static const int  every[]      = { 1, 2, 3, 4, 5, 6, 7, 9, 10, 11,
                                       11, 8 };
    static const int  untyped[]    = { 1, 2, 3, 4, 5, 6, 7, 9, 10, 8 };
    const bool        typed        = (d_tests_register_typed() != 0u);
    static const int  alpha[]      = { 4, 5, 6 };
    static const int  failing[]    = { 2 };
    char              filter[]     = "--filter=registered/alpha";
    char              delta[]      = "--filter=*/delta/*";
    char              list[]       = "--list";
    char              json[]       = "--list=json";
    char              none[]       = "--output=none";
    char*             argv[4]      = { NULL, NULL, NULL, NULL };

    (void)_argc;
    (void)d_test_program_name(_argv[0],
                              program,
                              sizeof(program));
    argv[0] = _argv[0];

    // the hand's test, handed over twice and NULL once
    d_test_register(&dj_internal_tests_register_extra);
    d_test_register(&dj_internal_tests_register_extra);
    d_test_register(NULL);

    d_internal_tests_register_names();
    d_internal_tests_register_records(program);

    // the list, in the run's order, from the program's own command line
    (void)snprintf(path,
                   sizeof(path),
                   "%s/register_tests_list.txt",
                   D_TESTS_REGISTER_DIR);
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    (void)snprintf(expected,
                   sizeof(expected),
                   "%s/alpha/b_first\n%s/delta/fails_when_asked\n"
                   "%s/gamma/slow_enough\n"
                   "registered/alpha/a_two\nregistered/alpha/a_one\n"
                   "registered/alpha/c_cpp\nregistered/beta/b_one\n"
                   "registered/counted[first]/"
                   "d_internal_tests_register_counted_one\n"
                   "registered/counted[first]/"
                   "d_internal_tests_register_counted_two\n"
                   "%s"
                   "zz_extra/hand/twice\n",
                   program,
                   program,
                   program,
                   (typed) ? "registered/typed/sized[int]\n"
                             "registered/typed/sized[double]\n"
                           : "");
    argv[1] = list;
    argv[2] = output;
    D_INTERNAL_TESTS_REGISTER_CHECK(D_TEST_RUN_REGISTERED(3, argv) == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(d_tests_register_log(NULL) == 0u);
    listed = d_internal_tests_register_read(path);
    D_INTERNAL_TESTS_REGISTER_CHECK( (listed != NULL) &&
                                     (strcmp(listed, expected) == 0) );

    if ( (listed) &&
         (strcmp(listed, expected) != 0) )
    {
        fprintf(stderr,
                "listed:\n%sexpected:\n%s",
                listed,
                expected);
    }

    free(listed);
    (void)remove(path);

    // the list as JSON: each registered test at its function's place
    argv[1] = json;
    argv[2] = output;
    D_INTERNAL_TESTS_REGISTER_CHECK(D_TEST_RUN_REGISTERED(3, argv) == 0);
    listed = d_internal_tests_register_read(path);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        (listed != NULL)                                                &&
        (strstr(listed, "\"name\": \"a_one\"") != NULL)                 &&
        (strstr(listed, "register_tests_a.c\", \"line\": ") != NULL)    &&
        (strstr(listed, "register_tests_c.cpp\", \"line\": ") != NULL)  &&
        (strstr(listed, "\"line\": null") == NULL) );
    free(listed);
    (void)remove(path);

    // every test, in that order
    argv[1] = none;
    D_INTERNAL_TESTS_REGISTER_CHECK(D_TEST_RUN_REGISTERED(2, argv) == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(
        (typed) ? d_internal_tests_register_ran(every,
                                                12u)
                : d_internal_tests_register_ran(untyped,
                                                10u));
    D_INTERNAL_TESTS_REGISTER_CHECK(d_test_contract_current() == NULL);

    // a part, by the filter
    d_tests_register_forget();
    argv[1] = none;
    argv[2] = filter;
    D_INTERNAL_TESTS_REGISTER_CHECK(D_TEST_RUN_REGISTERED(3, argv) == 0);
    D_INTERNAL_TESTS_REGISTER_CHECK(d_internal_tests_register_ran(alpha,
                                                                  3u));

    // a registered failure fails the run, as a row's does
    d_tests_register_forget();
    d_tests_register_fail(true);
    argv[2] = delta;
    D_INTERNAL_TESTS_REGISTER_CHECK(D_TEST_RUN_REGISTERED(3, argv) == 1);
    D_INTERNAL_TESTS_REGISTER_CHECK(d_internal_tests_register_ran(failing,
                                                                  1u));
    d_tests_register_fail(false);

    if (dj_internal_tests_register_failures != 0)
    {
        fprintf(stderr,
                "%d checks failed\n",
                dj_internal_tests_register_failures);

        return 1;
    }

    printf("register_tests_main: every check passed\n");

    return 0;
}
