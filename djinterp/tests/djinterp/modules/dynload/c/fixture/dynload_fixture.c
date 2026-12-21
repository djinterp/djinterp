/*******************************************************************************
* djinterp [dynload]                                           dynload_fixture.c
*
*   The module the dynload suite loads, built once per variant by defines:
* a right one, and one for each way a module's record can be wrong. Each
* offers two interfaces: "fixture.math" (version 1), whose loads() counts
* how often init ran in this copy of the module, so that a fresh count
* after an unload shows the module truly left memory; and "fixture.text"
* (version 2). Its init and fini log "init" and "fini" through the host,
* which is how the suite counts them.
*
* OPTIONS
* -------
*   D_TESTS_FIXTURE_NAME         the record's name ("fixture").
*   D_TESTS_FIXTURE_VERSION      the record's version ("1.2.3").
*   D_TESTS_FIXTURE_FLAGS        the record's flags (0).
*   D_TESTS_FIXTURE_INIT_RESULT  what init returns (0).
*   D_TESTS_FIXTURE_LAYOUT_XOR   flips bits of the fingerprint (0).
*   D_TESTS_FIXTURE_ABI          the record's ABI (D_DYNLOAD_ABI).
*   D_TESTS_FIXTURE_DUPLICATE    when defined, an interface listed twice.
*   D_TESTS_FIXTURE_NO_ENTRY     when defined, no entry function exported.
*   D_TESTS_FIXTURE_NO_RECORD    when defined, the entry gives NULL.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/fixture/dynload_fixture.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "djinterp/modules/dynload/c/dynload_module.h"  // the module's records


#ifndef D_TESTS_FIXTURE_NAME
    #define D_TESTS_FIXTURE_NAME "fixture"
#endif

#ifndef D_TESTS_FIXTURE_VERSION
    #define D_TESTS_FIXTURE_VERSION "1.2.3"
#endif

#ifndef D_TESTS_FIXTURE_FLAGS
    #define D_TESTS_FIXTURE_FLAGS 0u
#endif

#ifndef D_TESTS_FIXTURE_INIT_RESULT
    #define D_TESTS_FIXTURE_INIT_RESULT 0
#endif

#ifndef D_TESTS_FIXTURE_LAYOUT_XOR
    #define D_TESTS_FIXTURE_LAYOUT_XOR 0u
#endif

#ifndef D_TESTS_FIXTURE_ABI
    #define D_TESTS_FIXTURE_ABI D_DYNLOAD_ABI
#endif


// dj_tests_fixture_math
//   type: the table of "fixture.math", version 1.
struct dj_tests_fixture_math
{
    int (*add)(int _a, int _b);
    int (*loads)(void);
};

// dj_tests_fixture_text
//   type: the table of "fixture.text", version 2.
struct dj_tests_fixture_text
{
    const char* (*name)(void);
};

// how often init ran in this copy of the module
static int d_tests_fixture_loads = 0;

/**
 * @brief Adds two numbers.
 *
 * @param[in] _a  a number.
 * @param[in] _b  a number.
 * @return their sum.
 */
static int
d_tests_fixture_add(
    int _a,
    int _b
)
{
    return _a + _b;
}

/**
 * @brief Tells how often init ran in this copy of the module.
 *
 * @return the count.
 */
static int
d_tests_fixture_count(void)
{
    return d_tests_fixture_loads;
}

/**
 * @brief Names the module.
 *
 * @return its record's name.
 */
static const char*
d_tests_fixture_name(void)
{
    return D_TESTS_FIXTURE_NAME;
}

/**
 * @brief Counts a load, logs "init", and says what the variant says.
 *
 * @param[in]  _host   the host.
 * @param[out] _state  set to the count's address.
 * @return D_TESTS_FIXTURE_INIT_RESULT.
 */
static int
d_tests_fixture_init(
    const struct dj_dynload_host* _host,
    void**                        _state
)
{
    d_tests_fixture_loads += 1;
    *_state = &d_tests_fixture_loads;

    if ( (_host) &&
         (_host->log) )
    {
        _host->log(_host->context, D_DYNLOAD_LOG_INFO, D_TESTS_FIXTURE_NAME,
                   "init");
    }

    return D_TESTS_FIXTURE_INIT_RESULT;
}

/**
 * @brief Logs "fini", or "fini with the wrong state" where the state is not
 *        the one init gave.
 *
 * @param[in] _host   the host.
 * @param[in] _state  what init gave.
 */
static void
d_tests_fixture_fini(
    const struct dj_dynload_host* _host,
    void*                         _state
)
{
    if ( (_host) &&
         (_host->log) )
    {
        _host->log(_host->context, D_DYNLOAD_LOG_INFO, D_TESTS_FIXTURE_NAME,
                   (_state == (void*)&d_tests_fixture_loads)
                       ? "fini"
                       : "fini with the wrong state");
    }

    return;
}

static const struct dj_tests_fixture_math D_TESTS_FIXTURE_MATH =
{
    d_tests_fixture_add,
    d_tests_fixture_count
};

static const struct dj_tests_fixture_text D_TESTS_FIXTURE_TEXT =
{
    d_tests_fixture_name
};

static const struct dj_dynload_interface D_TESTS_FIXTURE_INTERFACES[] =
{
    D_DYNLOAD_INTERFACE("fixture.math", 1u, D_TESTS_FIXTURE_MATH),
#if defined(D_TESTS_FIXTURE_DUPLICATE)
    D_DYNLOAD_INTERFACE("fixture.math", 1u, D_TESTS_FIXTURE_MATH),
#endif
    D_DYNLOAD_INTERFACE("fixture.text", 2u, D_TESTS_FIXTURE_TEXT)
};

static const struct dj_dynload_module D_TESTS_FIXTURE_MODULE =
{
    D_TESTS_FIXTURE_ABI,
    (uint32_t)sizeof(struct dj_dynload_module),
    { D_DYNLOAD_LAYOUT_0,
      D_DYNLOAD_LAYOUT_1 ^ (uint32_t)D_TESTS_FIXTURE_LAYOUT_XOR },
    D_TESTS_FIXTURE_NAME,
    D_TESTS_FIXTURE_VERSION,
    D_TESTS_FIXTURE_FLAGS,
    (uint32_t)(sizeof(D_TESTS_FIXTURE_INTERFACES) /
               sizeof(D_TESTS_FIXTURE_INTERFACES[0])),
    D_TESTS_FIXTURE_INTERFACES,
    d_tests_fixture_init,
    d_tests_fixture_fini
};

#if defined(D_TESTS_FIXTURE_NO_ENTRY)
    // the record, under another name than the loader looks for
    D_DYNLOAD_EXPORT
    const struct dj_dynload_module*
    d_dynload_module_entry_misspelled(void)
    {
        return &D_TESTS_FIXTURE_MODULE;
    }
#else
    /**
     * @brief The module's entry function.
     *
     * @return its record, or NULL in the variant that gives none.
     */
    D_DYNLOAD_EXPORT
    const struct dj_dynload_module*
    d_dynload_module_entry(void)
    {
    #if defined(D_TESTS_FIXTURE_NO_RECORD)
        return NULL;
    #else
        return &D_TESTS_FIXTURE_MODULE;
    #endif
    }
#endif
