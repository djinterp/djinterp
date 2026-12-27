/*******************************************************************************
* djinterp [option]                                   t_option_env_host_reader.c
*
*   option_env built as a host with no C environment builds it: with
* D_CFG_OPTION_ENV_GETENV_C 0 and D_CFG_OPTION_ENV_GETENV naming a reader of
* the program's own, as a wasm module names d_wasm_getenv. An import with no
* frame's reader asks the build's, with no context; a frame's own reader
* still comes first, and null gives the frame back to the build's. The
* stock reader is not built, so this program links without dstdlib.c.
*   Build, from the project's root, with no dstdlib.c:
*     cc -std=c11 -DD_CFG_OPTION_ENV_GETENV_C=0
*        -DD_CFG_OPTION_ENV_GETENV=d_tests_option_env_host_getenv
*        src/djinterp/c/option/option_env.c
*        src/djinterp/c/option/option_set_common.c
*        src/djinterp/c/option/option_common.c
*        src/djinterp/c/text/float_text.c src/djinterp/c/text/text_distance.c
*        tests/unintegrated/c/option/t_option_env_host_reader.c -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/unintegrated/c/option/t_option_env_host_reader.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

// std
#include <stdio.h>   // printf
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/option/option_env.h"  // option_env

#if D_CFG_OPTION_ENV_GETENV_C
    #error "build with D_CFG_OPTION_ENV_GETENV_C 0: 1 builds the stock reader"
#endif  // D_CFG_OPTION_ENV_GETENV_C

// D_TESTS_HOST_CHECK
//   macro: one check, counted, and named by its line when it fails.
#define D_TESTS_HOST_CHECK(expr)                                               \
    d_internal_host_check(((expr) ? 1 : 0),                                    \
                          #expr,                                               \
                          __LINE__)

static size_t dj_internal_host_checks;
static size_t dj_internal_host_failures;

// dj_tests_host_env
//   struct: an environment of the test's own: names and values in pairs,
// how many times it was asked, and whether any ask came with a context.
struct dj_tests_host_env
{
    const char* const* pairs;
    unsigned           count;
    unsigned           asked;
    unsigned           with_context;
};

// the host's environment, which the build's reader reads
static struct dj_tests_host_env dj_internal_host;

// a frame over the schema below
D_OPTION_ENV_DECLARE(dj_tests_host_storage,
                     16,
                     8,
                     128);

int32_t
d_tests_option_env_host_getenv(void*       _context,
                               const char* _name,
                               char*       _value,
                               size_t      _size,
                               size_t*     _length);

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
d_internal_host_check(
    int         _ok,
    const char* _expression,
    int         _line
)
{
    ++dj_internal_host_checks;

    // a failed check is counted and named by its line
    if (_ok == 0)
    {
        ++dj_internal_host_failures;
        printf("    FAILED line %d: %s\n",
               _line,
               _expression);
    }

    return (_ok != 0);
}

/**
 * @brief A reader over an environment of the test's own, keeping
 *        fn_option_env_getenv's contract.
 *
 * @param[in]  _env     the environment.
 * @param[in]  _name    the variable's name.
 * @param[out] _value   its value.
 * @param[in]  _size    the buffer's room.
 * @param[out] _length  the value's length.
 * @return 1 when it is set, 0 when it is not, -1 when the buffer is too small
 *         (the length still given).
 */
static
int32_t
d_internal_host_read(
    struct dj_tests_host_env* _env,
    const char*               _name,
    char*                     _value,
    size_t                    _size,
    size_t*                   _length
)
{
    ++_env->asked;

    // the environment's pairs, a name then its value
    for (unsigned i = 0u; i < _env->count; ++i)
    {
        // the name asked for
        if (strcmp(_env->pairs[2u * i],
                   _name) == 0)
        {
            const size_t size = strlen(_env->pairs[2u * i + 1u]);

            *_length = size;

            // a value too long for the buffer is refused, as the contract has
            // it
            if (size >= _size)
            {
                return -1;
            }

            memcpy(_value,
                   _env->pairs[2u * i + 1u],
                   size + 1u);

            return 1;
        }
    }

    return 0;
}

/*
d_tests_option_env_host_getenv
  The build's reader, named by D_CFG_OPTION_ENV_GETENV: the host's
environment, dj_internal_host, which an import asks with no context.
*/
int32_t
d_tests_option_env_host_getenv(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
)
{
    // the build's reader is given no context
    if (_context != NULL)
    {
        ++dj_internal_host.with_context;
    }

    return d_internal_host_read(&dj_internal_host,
                                _name,
                                _value,
                                _size,
                                _length);
}

/**
 * @brief A frame's own reader: an environment given as its context.
 *
 * @param[in]  _context  the environment.
 * @param[in]  _name     the variable's name.
 * @param[out] _value    its value.
 * @param[in]  _size     the buffer's room.
 * @param[out] _length   the value's length.
 * @return as d_internal_host_read.
 */
static
int32_t
d_internal_host_frame_getenv(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
)
{
    return d_internal_host_read((struct dj_tests_host_env*)_context,
                                _name,
                                _value,
                                _size,
                                _length);
}

/*
d_tests_host_reader
  The build's reader in a build without the stock one.
  Tests the following:
  - D_CFG_OPTION_ENV_GETENV names the program's reader
  - an import with no frame's reader asks the build's, with no context: a
    set value is bound from the environment, a set, empty one as empty,
    and an unset one is left to its default
  - a frame's own reader comes first, and the build's is not asked
  - null gives the frame back to the build's reader
*/
static
void
d_tests_host_reader(void)
{
    static const struct dj_option_env_var ROWS[] =
    {
        D_OPTION_ENV_INT("depth",
                         5,
                         "a depth"),
        D_OPTION_ENV_TEXT("title",
                          "plain",
                          "the title"),
        D_OPTION_ENV_INT("width",
                         1,
                         "a width")
    };
    static const char* const HOST[] =
    {
        "DJHOST_DEPTH", "8",
        "DJHOST_TITLE", ""
    };
    static const char* const FRAME[] =
    {
        "DJHOST_DEPTH", "3",
        "DJHOST_WIDTH", "7"
    };
    fn_option_env_getenv          named = D_CFG_OPTION_ENV_GETENV;
    struct dj_tests_host_env      own = { 0 };
    struct dj_tests_host_storage  storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env          env = { 0 };
    struct dj_option_result       result;

    printf("  the build's reader, with no stock reader built\n");

    dj_internal_host.pairs        = HOST;
    dj_internal_host.count        = 2u;
    dj_internal_host.asked        = 0u;
    dj_internal_host.with_context = 0u;
    own.pairs = FRAME;
    own.count = 2u;

    D_TESTS_HOST_CHECK(named == d_tests_option_env_host_getenv);

    (void)D_OPTION_ENV_VIEW(&env,
                            storage);
    D_TESTS_HOST_CHECK(d_option_env_declare_all(&env,
                                                ROWS,
                                                3u).is_ok);

    // no frame's reader: the build's, with no context
    result = d_option_env_import(&env,
                                 "DJHOST_");
    D_TESTS_HOST_CHECK( (result.is_ok)                &&
                        (result.payload.value == 2u) );
    D_TESTS_HOST_CHECK( (dj_internal_host.asked != 0u) &&
                        (dj_internal_host.with_context == 0u) );
    D_TESTS_HOST_CHECK( (d_option_env_int(&env,
                                          0u,
                                          0u) == 8) &&
                        (d_option_env_source(&env,
                                             0u,
                                             0u)
                         == D_OPTION_ENV_SOURCE_ENVIRONMENT) );
    D_TESTS_HOST_CHECK( (strcmp(d_option_env_text(&env,
                                                  0u,
                                                  1u),
                                "")
                         == 0) &&
                        (d_option_env_source(&env,
                                             0u,
                                             1u)
                         == D_OPTION_ENV_SOURCE_ENVIRONMENT) );
    D_TESTS_HOST_CHECK( (d_option_env_int(&env,
                                          0u,
                                          2u) == 1) &&
                        (d_option_env_source(&env,
                                             0u,
                                             2u)
                         == D_OPTION_ENV_SOURCE_DEFAULT) );

    // the frame's own reader first; the build's is not asked
    dj_internal_host.asked = 0u;
    D_TESTS_HOST_CHECK(d_option_env_set_getenv(&env,
                                               d_internal_host_frame_getenv,
                                               &own).is_ok);
    result = d_option_env_import(&env,
                                 "DJHOST_");
    D_TESTS_HOST_CHECK( (result.is_ok)                &&
                        (result.payload.value == 2u)  &&
                        (own.asked != 0u)             &&
                        (dj_internal_host.asked == 0u) );
    D_TESTS_HOST_CHECK( (d_option_env_int(&env,
                                          0u,
                                          0u) == 3) &&
                        (d_option_env_int(&env,
                                          0u,
                                          2u) == 7) );

    // null gives the frame back to the build's
    D_TESTS_HOST_CHECK(d_option_env_set_getenv(&env,
                                               NULL,
                                               NULL).is_ok);
    result = d_option_env_import(&env,
                                 "DJHOST_");
    D_TESTS_HOST_CHECK( (result.is_ok)                  &&
                        (dj_internal_host.asked != 0u)  &&
                        (dj_internal_host.with_context == 0u) );
    D_TESTS_HOST_CHECK(d_option_env_int(&env,
                                        0u,
                                        0u) == 8);

    return;
}

int
main(void)
{
    printf("option_env with the build's reader alone "
           "(D_CFG_OPTION_ENV_GETENV_C 0)\n");

    d_tests_host_reader();

    printf("%u checks, %u failed\n",
           (unsigned)dj_internal_host_checks,
           (unsigned)dj_internal_host_failures);

    return (dj_internal_host_failures == 0u) ? 0 : 1;
}
