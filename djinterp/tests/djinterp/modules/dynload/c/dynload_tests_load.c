/*******************************************************************************
* djinterp [dynload]                                        dynload_tests_load.c
*
*   Loading and unloading: a module loaded, looked into and referenced; held
* while referenced and unloaded once not, after which it is gone from the
* process's memory and every old reference is refused; unloaded as its last
* reference goes, where the loader asks; kept for good where the module
* asks; refused when older than asked for; the loader's room; and many
* threads at once.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/dynload_tests_load.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <string.h>  // strcmp, strstr
// djinterp
#include "./dynload_tests.h"                                        // the suite
#include "../../../../../inc/djinterp/c/sync/dmutex.h"              // threads


/**
 * @brief Tells whether a reference's module names itself as expected,
 *        through its own interface.
 *
 * @param[in] _ref   the reference.
 * @param[in] _name  the name expected.
 * @return true when it does.
 */
static bool
d_tests_dynload_named(
    const struct dj_dynload_ref* _ref,
    const char*                  _name
)
{
    const struct dj_tests_fixture_text* text =
        (const struct dj_tests_fixture_text*)
            d_dynload_interface(_ref, "fixture.text", 2u, sizeof(*text));

    return (text) &&
           (strcmp(text->name(), _name) == 0);
}

/*
d_tests_dynload_load_basic
  Tests the following:
  - a signed module loads; its init runs once, given the host's record
  - its interfaces are found by name and version, and work; another
    version, a larger table or an unknown name is not found
  - info gives its name, version, file, key and references
  - loading it again, and acquiring, add references without a second init
  - releasing them all leaves it loaded; unloading then runs fini once
*/
bool
d_tests_dynload_load_basic(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env         env;
    struct dj_dynload                   loader = { 0 };
    struct dj_dynload_slot              room[4];
    struct dj_dynload_ref               ref    = { 0 };
    struct dj_dynload_ref               again  = { 0 };
    struct dj_dynload_ref               copy   = { 0 };
    struct dj_dynload_info              info;
    const struct dj_tests_fixture_math* math   = NULL;
    const struct dj_tests_fixture_text* text   = NULL;
    bool                                result = true;

    d_test_suite_test(_suite, "load_basic");
    d_test_suite_describe(_suite, "loaded, looked into, referenced");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))          &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 4,
                                                      0) == 0),
                              "a module signed, a loader made") && result;

    result = D_TEST_CHECK_MSG(_suite, "loaded",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL, 0,
                                                    &ref) == 0)  &&
                              (env.inits == 1u)                  &&
                              (d_dynload_count(&loader) == 1u),
                              "it loads, and its init runs") && result;

    math = (const struct dj_tests_fixture_math*)
               d_dynload_interface(&ref, "fixture.math", 1u, sizeof(*math));
    text = (const struct dj_tests_fixture_text*)
               d_dynload_interface(&ref, "fixture.text", 2u, sizeof(*text));

    result = D_TEST_CHECK_MSG(_suite, "interfaces",
                              (math) && (text)          &&
                              (math->add(2, 40) == 42)  &&
                              (math->loads() == 1)      &&
                              (strcmp(text->name(), "fixture") == 0),
                              "its interfaces work") && result;
    result = D_TEST_CHECK_MSG(_suite, "interfaces_missing",
                              (d_dynload_interface(&ref, "fixture.text", 1u,
                                                   1) == NULL)      &&
                              (d_dynload_interface(&ref, "fixture.math", 1u,
                                                   sizeof(*math) + 1u) ==
                               NULL)                                &&
                              (d_dynload_interface(&ref, "fixture.nothing",
                                                   1u, 1) == NULL)  &&
                              (d_dynload_interface(&ref, NULL, 1u, 1) ==
                               NULL),
                              "another version, size or name is not found")   &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "info",
                              (d_dynload_info(&ref, &info) == 0)         &&
                              (strcmp(info.name, "fixture") == 0)        &&
                              (strcmp(info.version, "1.2.3") == 0)       &&
                              (strcmp(info.key, "suite") == 0)           &&
                              (strstr(info.path, env.dir) == info.path)  &&
                              (info.refs == 1u)                          &&
                              (info.flags == 0u),
                              "info names it, its file and its key")          &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "references",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL, 0,
                                                    &again) == 0)    &&
                              (again.slot == ref.slot)               &&
                              (d_dynload_acquire(&ref, &copy) == 0)  &&
                              (d_dynload_info(&ref, &info) == 0)     &&
                              (info.refs == 3u)                      &&
                              (env.inits == 1u),
                              "loading again and acquiring add references")   &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "released",
                              (d_dynload_release(&copy) == 0)   &&
                              (d_dynload_release(&again) == 0)  &&
                              (d_dynload_release(&ref) == 0)    &&
                              (d_dynload_count(&loader) == 1u)  &&
                              (env.finis == 0u),
                              "released, it stays loaded") && result;
    result = D_TEST_CHECK_MSG(_suite, "unloaded",
                              (d_dynload_unload(&loader, "fixture") == 0)  &&
                              (d_dynload_count(&loader) == 0u)             &&
                              (env.finis == 1u)                            &&
                              (env.wrong == 0u)                            &&
                              (d_dynload_fini(&loader) == 0),
                              "unloaded, its fini runs once with its state")  &&
             result;

    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_load_unload
  Tests the following:
  - a module is mapped while loaded; unloading is BUSY while a reference
    is held, and fini does not run
  - once released and unloaded, its mappings are gone, and every old
    reference is STALE: no interface, no info, no acquire, no release
  - unloading again is NOT_LOADED
  - loaded again, it is a fresh copy (its own count of loads is 1) in a
    new generation
  - finishing a loader is BUSY while a reference is held, then succeeds
*/
bool
d_tests_dynload_load_unload(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env         env;
    struct dj_dynload                   loader = { 0 };
    struct dj_dynload_slot              room[2];
    struct dj_dynload_ref               ref    = { 0 };
    struct dj_dynload_ref               old    = { 0 };
    struct dj_dynload_ref               copy   = { 0 };
    struct dj_dynload_info              info;
    const struct dj_tests_fixture_math* math;
    char                                needle[600];
    int                                 before;
    int                                 loaded;
    bool                                result = true;

    d_test_suite_test(_suite, "load_unload");
    d_test_suite_describe(_suite, "unloaded only when free, then gone");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))          &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0),
                              "a module signed, a loader made") && result;

    (void)d_tests_dynload_needle(&env, needle, sizeof(needle));
    before = d_tests_dynload_mapped(needle);
    (void)d_tests_dynload_load(_suite, &loader, "fixture", NULL, 0, &ref);
    loaded = d_tests_dynload_mapped(needle);
    old    = ref;

    result = D_TEST_CHECK_MSG(_suite, "mapped",
                              (before >= 0) && (loaded > before),
                              "loaded, it is mapped") && result;
    result = D_TEST_CHECK_MSG(_suite, "busy",
                              (d_dynload_unload(&loader, "fixture") ==
                               D_DYNLOAD_STATUS_BUSY)  &&
                              (env.finis == 0u)        &&
                              (d_dynload_count(&loader) == 1u),
                              "a referenced module is not unloaded") &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "unloaded",
                              (d_dynload_release(&ref) == 0)               &&
                              (d_dynload_unload(&loader, "fixture") == 0)  &&
                              (env.finis == 1u)                            &&
                              (d_tests_dynload_mapped(needle) == before),
                              "unloaded, it is gone from memory") && result;
    result = D_TEST_CHECK_MSG(_suite, "stale",
                              (d_dynload_interface(&old, "fixture.math", 1u,
                                                   1) == NULL)  &&
                              (d_dynload_info(&old, &info) ==
                               D_DYNLOAD_STATUS_STALE)          &&
                              (d_dynload_acquire(&old, &copy) ==
                               D_DYNLOAD_STATUS_STALE)          &&
                              (d_dynload_release(&old) ==
                               D_DYNLOAD_STATUS_STALE),
                              "an old reference is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "not_loaded",
                              d_dynload_unload(&loader, "fixture") ==
                                  D_DYNLOAD_STATUS_NOT_LOADED,
                              "unloading twice is NOT_LOADED") && result;

    old = ref;
    (void)d_tests_dynload_load(_suite, &loader, "fixture", NULL, 0, &ref);
    math = (const struct dj_tests_fixture_math*)
               d_dynload_interface(&ref, "fixture.math", 1u, sizeof(*math));

    result = D_TEST_CHECK_MSG(_suite, "fresh",
                              (math)                &&
                              (math->loads() == 1)  &&
                              (env.inits == 2u),
                              "loaded again, it is a fresh copy") && result;
    result = D_TEST_CHECK_MSG(_suite, "fini_busy",
                              (d_dynload_fini(&loader) ==
                               D_DYNLOAD_STATUS_BUSY)           &&
                              (d_dynload_count(&loader) == 1u)  &&
                              (d_dynload_release(&ref) == 0)    &&
                              (d_dynload_fini(&loader) == 0)    &&
                              (env.finis == 2u)                 &&
                              (d_tests_dynload_mapped(needle) == before),
                              "a loader in use is not finished") && result;

    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_load_auto_unload
  Tests the following:
  - under D_DYNLOAD_AUTO_UNLOAD, releasing all but one reference leaves the
    module loaded, and releasing the last unloads it: fini runs, its
    mappings go, the loader is empty
*/
bool
d_tests_dynload_load_auto_unload(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    struct dj_dynload_ref       ref    = { 0 };
    struct dj_dynload_ref       copy   = { 0 };
    char                        needle[600];
    int                         before;
    bool                        result = true;

    d_test_suite_test(_suite, "load_auto_unload");
    d_test_suite_describe(_suite, "the last release unloads");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))          &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      D_DYNLOAD_AUTO_UNLOAD) ==
                               0),
                              "a module signed, a loader made") && result;

    (void)d_tests_dynload_needle(&env, needle, sizeof(needle));
    before = d_tests_dynload_mapped(needle);

    result = D_TEST_CHECK_MSG(_suite, "held",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL, 0,
                                                    &ref) == 0)      &&
                              (d_dynload_acquire(&ref, &copy) == 0)  &&
                              (d_dynload_release(&copy) == 0)        &&
                              (d_dynload_count(&loader) == 1u)       &&
                              (env.finis == 0u),
                              "while referenced, it stays") && result;
    result = D_TEST_CHECK_MSG(_suite, "released",
                              (d_dynload_release(&ref) == 0)    &&
                              (d_dynload_count(&loader) == 0u)  &&
                              (env.finis == 1u)                 &&
                              (d_tests_dynload_mapped(needle) == before),
                              "the last release unloads it") && result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_load_resident
  Tests the following:
  - a resident module loads, and says so in its flags
  - unloading it is RESIDENT, and the last release under AUTO_UNLOAD does
    not unload it
  - finishing the loader succeeds without its fini, and leaves it mapped
*/
bool
d_tests_dynload_load_resident(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    struct dj_dynload_ref       ref    = { 0 };
    struct dj_dynload_info      info;
    char                        needle[600];
    int                         before;
    bool                        result = true;

    d_test_suite_test(_suite, "load_resident");
    d_test_suite_describe(_suite, "a resident module is never unloaded");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))           &&
                              (d_tests_dynload_ready(&env, "resident",
                                                     "resident", NULL))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      D_DYNLOAD_AUTO_UNLOAD) ==
                               0),
                              "a module signed, a loader made") && result;

    (void)d_tests_dynload_needle(&env, needle, sizeof(needle));
    before = d_tests_dynload_mapped(needle);

    result = D_TEST_CHECK_MSG(_suite, "loaded",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "resident", NULL, 0,
                                                    &ref) == 0)   &&
                              (d_dynload_info(&ref, &info) == 0)  &&
                              (info.flags == D_DYNLOAD_MODULE_RESIDENT),
                              "it loads, resident") && result;
    result = D_TEST_CHECK_MSG(_suite, "kept",
                              (d_dynload_release(&ref) == 0)    &&
                              (d_dynload_count(&loader) == 1u)  &&
                              (d_dynload_unload(&loader, "resident") ==
                               D_DYNLOAD_STATUS_RESIDENT)       &&
                              (env.finis == 0u),
                              "neither releasing nor unloading removes it")  &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "fini",
                              (d_dynload_fini(&loader) == 0)  &&
                              (env.finis == 0u)               &&
                              (d_tests_dynload_mapped(needle) > before),
                              "the loader finishes; the module stays")       &&
             result;

    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_load_versions
  Tests the following:
  - a minimum the module meets loads; one it does not meet is VERSION,
    compared numerically (1.10.0 is newer than 1.2.3)
  - a malformed minimum is INVALID
  - an older module, rightly signed, put in a newer one's place, is
    VERSION where the newer is asked for: no rollback
  - a module already loaded but older than asked is VERSION, and keeps
    its references
*/
bool
d_tests_dynload_load_versions(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    struct dj_dynload_ref       ref    = { 0 };
    struct dj_dynload_ref       other  = { 0 };
    struct dj_dynload_info      info;
    bool                        result = true;

    d_test_suite_test(_suite, "load_versions");
    d_test_suite_describe(_suite, "the oldest version taken, no rollback");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))          &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      D_DYNLOAD_AUTO_UNLOAD) ==
                               0),
                              "a module signed, a loader made") && result;
    result = D_TEST_CHECK_MSG(_suite, "met",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", "1.2.3", 0,
                                                    &ref) == 0)  &&
                              (d_dynload_release(&ref) == 0)     &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", "0.9.99", 0,
                                                    &ref) == 0)  &&
                              (d_dynload_release(&ref) == 0),
                              "a minimum met loads") && result;
    result = D_TEST_CHECK_MSG(_suite, "not_met",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", "1.2.4",
                                                    D_DYNLOAD_STATUS_VERSION,
                                                    &ref) ==
                               D_DYNLOAD_STATUS_VERSION)  &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", "1.10.0",
                                                    D_DYNLOAD_STATUS_VERSION,
                                                    &ref) ==
                               D_DYNLOAD_STATUS_VERSION)  &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", "1.2",
                                                    D_DYNLOAD_STATUS_INVALID,
                                                    &ref) ==
                               D_DYNLOAD_STATUS_INVALID)  &&
                              (d_dynload_count(&loader) == 0u),
                              "a minimum not met is refused") && result;

    // an older, rightly signed module in the newer one's place
    result = D_TEST_CHECK_MSG(_suite, "rollback",
                              (d_tests_dynload_ready(&env, "fixture_old",
                                                     "fixture", "1.0.0"))  &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", "1.2.0",
                                                    D_DYNLOAD_STATUS_VERSION,
                                                    &ref) ==
                               D_DYNLOAD_STATUS_VERSION)                   &&
                              (env.inits == 2u),
                              "an older module is not taken for a newer") &&
             result;

    // loaded already, and too old for the next ask
    result = D_TEST_CHECK_MSG(_suite, "loaded_older",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL, 0,
                                                    &ref) == 0)     &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", "1.0.1",
                                                    D_DYNLOAD_STATUS_VERSION,
                                                    &other) ==
                               D_DYNLOAD_STATUS_VERSION)            &&
                              (d_dynload_info(&ref, &info) == 0)    &&
                              (info.refs == 1u)                     &&
                              (strcmp(info.version, "1.0.0") == 0)  &&
                              (d_dynload_release(&ref) == 0),
                              "a loaded module too old is refused, its "
                              "references kept") && result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_load_capacity
  Tests the following:
  - a loader needs room and a live state: no room, no slots, no options'
    keys out of shape
  - a full loader refuses another module (FULL), and takes it once one is
    unloaded
*/
bool
d_tests_dynload_load_capacity(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    struct dj_dynload_ref       a      = { 0 };
    struct dj_dynload_ref       b      = { 0 };
    struct dj_dynload_ref       c      = { 0 };
    bool                        result = true;

    d_test_suite_test(_suite, "load_capacity");
    d_test_suite_describe(_suite, "a loader's room");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))  &&
                              (d_tests_dynload_ready(&env, "alpha", "alpha",
                                                     NULL))     &&
                              (d_tests_dynload_ready(&env, "beta", "beta",
                                                     NULL))     &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL)),
                              "three modules signed") && result;
    result = D_TEST_CHECK_MSG(_suite, "init_refused",
                              (d_tests_dynload_loader(&env, &loader, room, 0,
                                                      0) ==
                               D_DYNLOAD_STATUS_INVALID)  &&
                              (d_tests_dynload_loader(&env, &loader, NULL, 2,
                                                      0) ==
                               D_DYNLOAD_STATUS_INVALID)  &&
                              (d_dynload_init(NULL, NULL, room, 2) ==
                               D_DYNLOAD_STATUS_INVALID)  &&
                              (d_dynload_count(NULL) == 0u),
                              "no room is refused") && result;

    (void)d_tests_dynload_loader(&env, &loader, room, 2, 0);

    result = D_TEST_CHECK_MSG(_suite, "full",
                              (d_tests_dynload_load(_suite, &loader, "alpha",
                                                    NULL, 0, &a) == 0)  &&
                              (d_tests_dynload_load(_suite, &loader, "beta",
                                                    NULL, 0, &b) == 0)  &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL,
                                                    D_DYNLOAD_STATUS_FULL,
                                                    &c) ==
                               D_DYNLOAD_STATUS_FULL)                   &&
                              (c.loader == NULL),
                              "a full loader refuses another") && result;
    result = D_TEST_CHECK_MSG(_suite, "each_its_own",
                              d_tests_dynload_named(&a, "alpha") &&
                              d_tests_dynload_named(&b, "beta"),
                              "each module loaded is its own, not one "
                              "loaded before it") && result;
    result = D_TEST_CHECK_MSG(_suite, "room_again",
                              (d_dynload_release(&a) == 0)               &&
                              (d_dynload_unload(&loader, "alpha") == 0)  &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL, 0,
                                                    &c) == 0)            &&
                              (d_dynload_count(&loader) == 2u),
                              "an unload makes room") && result;

    (void)d_dynload_release(&b);
    (void)d_dynload_release(&c);
    result = D_TEST_CHECK_MSG(_suite, "fini",
                              (d_dynload_fini(&loader) == 0)    &&
                              (env.inits == 3u)                 &&
                              (env.finis == 3u)                 &&
                              (d_dynload_count(&loader) == 0u)  &&
                              (d_dynload_fini(&loader) ==
                               D_DYNLOAD_STATUS_INVALID),
                              "finished, every fini ran; twice is refused") &&
             result;

    d_tests_dynload_env_close(&env);

    return result;
}

// dj_tests_dynload_worker
//   type: what each thread of load_threads is given, and what it found.
struct dj_tests_dynload_worker
{
    struct dj_dynload*           loader;  // the loader shared
    const struct dj_dynload_ref* ref;     // a reference the main thread holds
    unsigned                     index;   // which thread
    unsigned                     errors;  // anything that went wrong
};

/**
 * @brief A thread of load_threads: acquires, uses and releases, and loads
 *        and releases, many times.
 *
 * @param[in,out] _arg  its dj_tests_dynload_worker.
 * @return D_THREAD_SUCCESS.
 */
static dj_thread_result_t
d_tests_dynload_worker(
    void* _arg
)
{
    struct dj_tests_dynload_worker* worker =
        (struct dj_tests_dynload_worker*)_arg;
    unsigned i;

    for (i = 0; i < 400u; ++i)
    {
        struct dj_dynload_ref               mine;
        struct dj_dynload_info              info;
        const struct dj_tests_fixture_math* math;

        if ((i + worker->index) % 4u == 0u)
        {
            if (d_dynload_load(worker->loader, "fixture", NULL, &mine) != 0)
            {
                ++worker->errors;

                continue;
            }
        }
        else if (d_dynload_acquire(worker->ref, &mine) != 0)
        {
            ++worker->errors;

            continue;
        }

        math = (const struct dj_tests_fixture_math*)
                   d_dynload_interface(&mine, "fixture.math", 1u,
                                       sizeof(*math));

        if ( (!math)                              ||
             (math->add((int)i, (int)worker->index) !=
              (int)(i + worker->index))           ||
             (d_dynload_info(&mine, &info) != 0)  ||
             (info.refs < 2u) )
        {
            ++worker->errors;
        }

        if (d_dynload_release(&mine) != 0)
        {
            ++worker->errors;
        }
    }

    return D_THREAD_SUCCESS;
}

/*
d_tests_dynload_load_threads
  Tests the following:
  - eight threads, each loading, acquiring, using and releasing the same
    module 400 times through one loader, see no error
  - afterwards only the main thread's reference is held, init ran once,
    and the module unloads
*/
bool
d_tests_dynload_load_threads(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env    env;
    struct dj_dynload              loader = { 0 };
    struct dj_dynload_slot         room[2];
    struct dj_dynload_ref          ref    = { 0 };
    struct dj_dynload_info         info;
    struct dj_tests_dynload_worker workers[8];
    dj_thread_t                    threads[8];
    bool                           started[8];
    unsigned                       errors = 0;
    unsigned                       i;
    bool                           result = true;

    d_test_suite_test(_suite, "load_threads");
    d_test_suite_describe(_suite, "one loader, eight threads");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))          &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0)          &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL, 0,
                                                    &ref) == 0),
                              "a module loaded") && result;

    for (i = 0; i < 8u; ++i)
    {
        workers[i].loader = &loader;
        workers[i].ref    = &ref;
        workers[i].index  = i;
        workers[i].errors = 0;
        started[i]        = (d_thread_create(&threads[i],
                                             d_tests_dynload_worker,
                                             &workers[i]) == 0);
    }

    for (i = 0; i < 8u; ++i)
    {
        if (started[i])
        {
            (void)d_thread_join(threads[i], NULL);
            errors += workers[i].errors;
        }
        else
        {
            ++errors;
        }
    }

    result = D_TEST_CHECK_MSG(_suite, "no_errors", errors == 0u,
                              "every thread's every call succeeded")  &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "balanced",
                              (d_dynload_info(&ref, &info) == 0)  &&
                              (info.refs == 1u)                   &&
                              (env.inits == 1u),
                              "every reference taken was released")   &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "unloaded",
                              (d_dynload_release(&ref) == 0)               &&
                              (d_dynload_unload(&loader, "fixture") == 0)  &&
                              (env.finis == 1u)                            &&
                              (d_dynload_fini(&loader) == 0),
                              "then it unloads") && result;

    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_load_kept
  Tests the following, with a module the system's loader keeps after it is
unloaded (linked -z nodelete), where the build could make one:
  - it loads and unloads, its fini runs, and it stays mapped
  - a module loaded next is itself, not the kept one, though the kept one's
    name (its memory file's descriptor, or its path) might be the next
    module's
  - loading the kept module again gives a fresh copy under the memory
    method, whose memory file is another file; under the path method it is
    refused (LOAD), since the system's loader would give back the old copy
    and not the file read
*/
bool
d_tests_dynload_load_kept(
    struct dj_test_suite* _suite
)
{
#if defined(D_TESTS_DYNLOAD_HAS_NODELETE)
    struct dj_tests_dynload_env         env;
    struct dj_dynload                   loader = { 0 };
    struct dj_dynload_slot              room[2];
    struct dj_dynload_ref               ref    = { 0 };
    const struct dj_tests_fixture_math* math;
    char                                needle[600];
    int                                 before;
    const bool                          memory =
        (d_tests_dynload_method() == D_TESTS_DYNLOAD_METHOD_MEMORY);
    bool                                result = true;

    d_test_suite_test(_suite, "load_kept");
    d_test_suite_describe(_suite, "a module the system keeps is not reused");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))         &&
                              (d_tests_dynload_ready(&env, "sticky",
                                                     "sticky", NULL))  &&
                              (d_tests_dynload_ready(&env, "alpha", "alpha",
                                                     NULL))            &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      D_DYNLOAD_AUTO_UNLOAD) ==
                               0),
                              "modules signed, a loader made") && result;

    (void)d_tests_dynload_needle(&env, needle, sizeof(needle));
    before = d_tests_dynload_mapped(needle);

    result = D_TEST_CHECK_MSG(_suite, "kept",
                              (d_tests_dynload_load(_suite, &loader,
                                                    "sticky", NULL, 0,
                                                    &ref) == 0)        &&
                              (d_tests_dynload_named(&ref, "sticky"))  &&
                              (d_dynload_release(&ref) == 0)           &&
                              (d_dynload_count(&loader) == 0u)         &&
                              (env.finis == 1u)                        &&
                              (d_tests_dynload_mapped(needle) > before),
                              "unloaded, it stays mapped") && result;
    result = D_TEST_CHECK_MSG(_suite, "next_is_itself",
                              (d_tests_dynload_load(_suite, &loader, "alpha",
                                                    NULL, 0, &ref) == 0)  &&
                              (d_tests_dynload_named(&ref, "alpha"))      &&
                              (d_dynload_release(&ref) == 0),
                              "the next module is not the kept one") &&
             result;

    if (memory)
    {
        result = D_TEST_CHECK_MSG(_suite, "again",
                                  (d_tests_dynload_load(_suite, &loader,
                                                        "sticky", NULL, 0,
                                                        &ref) == 0)  &&
                                  ((math = (const struct
                                            dj_tests_fixture_math*)
                                       d_dynload_interface(
                                           &ref, "fixture.math", 1u,
                                           sizeof(*math))) != NULL)  &&
                                  (math->loads() == 1)               &&
                                  (d_dynload_release(&ref) == 0),
                                  "loaded again, a fresh copy") && result;
    }
    else
    {
        result = D_TEST_CHECK_MSG(_suite, "again",
                                  d_tests_dynload_load(_suite, &loader,
                                                       "sticky", NULL,
                                                       D_DYNLOAD_STATUS_LOAD,
                                                       &ref) ==
                                      D_DYNLOAD_STATUS_LOAD,
                                  "loaded again from its path, refused") &&
                 result;
    }

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
#else
    d_test_suite_test(_suite, "load_kept");
    d_test_suite_describe(_suite, "a module the system keeps is not reused");
    (void)d_test_suite_skip(_suite, "this build makes no module the "
                            "system's loader keeps");

    return true;
#endif
}

/*
d_tests_dynload_load_all
  Section II's aggregation.
*/
bool
d_tests_dynload_load_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "loading");

    result = true;

    result = d_tests_dynload_load_basic(_suite)       && result;
    result = d_tests_dynload_load_unload(_suite)      && result;
    result = d_tests_dynload_load_auto_unload(_suite) && result;
    result = d_tests_dynload_load_versions(_suite)    && result;
    result = d_tests_dynload_load_capacity(_suite)    && result;
    result = d_tests_dynload_load_threads(_suite)     && result;
    result = d_tests_dynload_load_kept(_suite)        && result;
    result = d_tests_dynload_load_resident(_suite)    && result;

    return result;
}
