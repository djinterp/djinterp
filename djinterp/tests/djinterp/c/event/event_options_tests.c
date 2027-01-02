/*******************************************************************************
* djinterp [event]                                         event_options_tests.c
*
*   Event's djin and its setting, in DTest's C face. event_options.h: the
* djin's rows, name and registration, once in a registry; and
* event.key_check, as the build has it, and as a run sets it, by its full
* name and from the environment, where the program's registry holds the djin
* and where it does not.
*   The suite follows D_CFG_EVENT_KEY_CHECK, so its leaf builds it with the
* comparison and without.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_options_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./event_options_tests.h"  // corresponding header

// std
#include <string.h>  // strcmp, strlen, memcpy
// djinterp
#include "../../../../inc/djinterp/c/event/event_options.h"  // tested

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FIXTURES
//==============================================================================

/**
 * @brief An environment of one variable, DJINTERP_EVENT_KEY_CHECK, whose
 *        value is the context's text.
 *
 * @param[in]  _context  the value, a text.
 * @param[in]  _name     the variable asked for.
 * @param[out] _value    where its value and a NUL go.
 * @param[in]  _size     its size.
 * @param[out] _length   the value's length.
 * @return as fn_option_env_getenv: 1, 0 or -1.
 */
static
int32_t
d_internal_eo_getenv(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
)
{
    const char* const text = (const char*)_context;

    // any other variable is unset
    if (strcmp(_name,
               "DJINTERP_EVENT_KEY_CHECK") != 0)
    {
        *_length = 0u;

        return 0;
    }

    *_length = strlen(text);

    // no room for it and its NUL
    if (*_length >= _size)
    {
        return -1;
    }

    memcpy(_value,
           text,
           *_length + 1u);

    return 1;
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_eo_djin
  The djin and its registration.
  Tests the following:
  - its rows are as declaring them would have them, its name is "event", and
    its one variable names the knob that builds what it chooses
  - it registers once in a registry of the suite's own, which finds it by its
    name, and is taken off it
*/
static
void
d_tests_eo_djin(
    struct dj_test_suite* _suite
)
{
    static struct dj_option_env_registry registry;
    struct dj_option_result              result = { 0 };

    (void)d_test_suite_test(_suite,
                            "the djin");
    result = d_option_env_verify(d_event_djin());
    D_TEST_CHECK(_suite,
                 result.is_ok);
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_event_djin()->name,
                           "event") == 0)             &&
                   (d_event_djin()->var_count == 1u)  &&
                   (strcmp(d_event_djin()->vars[0]->knob,
                           "D_CFG_EVENT_KEY_CHECK") == 0) ));

    result = d_option_env_registry_init(&registry,
                                        "tests");
    D_TEST_CHECK(_suite,
                 result.is_ok);
    result = d_event_register(&registry);
    D_TEST_CHECK(_suite,
                 result.is_ok);
    D_TEST_CHECK(_suite,
                 d_option_env_registry_find(&registry,
                                            "event",
                                            5u) == d_event_djin());
    result = d_event_register(&registry);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    result = d_option_env_registry_remove(&registry,
                                          d_event_djin());
    D_TEST_CHECK(_suite,
                 result.is_ok);

    return;
}

/*
d_tests_eo_key_check
  Whether a run compares keys.
  Tests the following:
  - with no djin in the program's registry, as the build has it, though the
    djin's own binding says otherwise
  - with it, by default as the build has it; false once event.key_check is,
    in the djin, by its full name and from the environment; and as built
    again without the bindings
  - where the build compares none, true is refused, as not built
*/
static
void
d_tests_eo_key_check(
    struct dj_test_suite* _suite
)
{
    struct dj_option_env_registry* const registry = d_option_env_registry();
    const bool                           built    =
        (D_INTERNAL_EVENT_KEY_CHECK_BUILT != 0);
    static char                          no[]     = "false";
    struct dj_option_result              result   = { 0 };

    (void)d_test_suite_test(_suite,
                            "event.key_check");
    result = d_option_env_put(d_event_djin(),
                              "key_check=false");
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (d_event_key_check() == built) ));

    // registering takes the binding off, so the default is in force
    result = d_event_register(NULL);
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (d_event_key_check() == built) ));
    result = d_option_env_put(d_event_djin(),
                              "key_check=false");
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (!d_event_key_check()) ));
    d_option_env_clear(d_event_djin());

    // by its full name
    result = d_option_env_registry_put(registry,
                                       "event.key_check=false",
                                       (int32_t)D_OPTION_ENV_SOURCE_COMMAND_LINE);
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (!d_event_key_check()) ));
    result = d_option_env_registry_put(registry,
                                       "event.key_check=true",
                                       (int32_t)D_OPTION_ENV_SOURCE_COMMAND_LINE);
    D_TEST_CHECK(_suite,
                 result.is_ok == built);

    if (!built)
    {
        D_TEST_CHECK(_suite,
                     d_option_result_status(&result) ==
                     (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    }

    D_TEST_CHECK(_suite,
                 d_event_key_check() == built);

    // from the environment
    d_option_env_clear(d_event_djin());
    d_option_env_registry_set_getenv(registry,
                                     d_internal_eo_getenv,
                                     no);
    result = d_option_env_registry_import(registry,
                                          "DJINTERP_");
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (!d_event_key_check()) ));
    d_option_env_registry_set_getenv(registry,
                                     NULL,
                                     NULL);
    d_option_env_clear(d_event_djin());

    // off the registry again
    result = d_option_env_registry_remove(registry,
                                          d_event_djin());
    D_TEST_CHECK(_suite,
                 ( (result.is_ok) &&
                   (d_event_key_check() == built) ));

    return;
}

#endif  // RE_STD_HAS_INT64

/*
d_tests_event_options
  The section: event's module, its djin's block, the djin a test and its
setting another.
*/
void
d_tests_event_options(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "event");
    (void)d_test_suite_block(_suite,
                             "event's djin");

#if RE_STD_HAS_INT64
    d_tests_eo_djin(_suite);
    d_tests_eo_key_check(_suite);
#endif

    return;
}
