/*******************************************************************************
* djinterp [test]                                                 test_fixture.h
*
* Named fixtures: a value a test asks for by name, set up when it is first
* asked for in its scope, and torn down when the scope ends.
*   A fixture has a name, a scope (a test, a block, a module or the run), a
* setup that makes its value and says whether it held, a teardown that
* takes the value back, and a context for both. D_TEST_FIXTURE(name, scope,
* setup, teardown, context) defines one at file scope, entered as the
* program starts (or by d_test_fixture_add, where the toolchain has no
* constructor form, or for one made at run time).
*   A test asks for it with D_TEST_USE(name), then reads its value with
* D_TEST_FIXTURE_VALUE(name). Its first ask in its scope sets it up; the
* scope's later asks take the same value; the scope's end tears it down, the
* fixtures set up last first: a test's after its after_each, a block's and a
* module's before their teardown hooks, the run's as it ends; and a test's
* between the attempts of a test run again. A fixture's setup may ask for
* another of its own scope or a wider one.
*   When a setup fails, the test that asked is unresolved: its D_TEST_USE
* ends it, skipped, failed or stopping the run as the options' hook_failure
* says of a hook (D_TEST_OUTCOME_UNRESOLVED, counted apart), its reason the
* fixture's. Every later ask in the scope finds the failure without a second
* setup, so the tests that depend on it are unresolved too, as is a fixture
* whose setup asks for it; the scope's end forgets it. A name no fixture has,
* a fixture that asks for itself, and one that asks for a narrower one are
* failures too.
*   In a test isolated in a child process (--timeout-mode=isolate), the
* fixtures the child sets up are torn down as its test ends, as nothing
* outlives the child. Not thread-safe: a test's threads leave the asking to
* it.
*
* HOW TO USE
* ----------
*     static bool
*     db_open(void** _value, void* _context)
*     {
*         *_value = db_connect((const char*)_context);
*
*         return (*_value != NULL);
*     }
*
*     static void
*     db_close(void* _value, void* _context)
*     {
*         (void)_context;
*         db_disconnect((struct db*)_value);
*     }
*
*     D_TEST_FIXTURE(db, D_TEST_FIXTURE_MODULE, db_open, db_close,
*                    (void*)"test.sqlite")
*
*     static bool
*     tests_query_counts(void)
*     {
*         D_TEST_USE(db);
*
*         struct db* const db = (struct db*)D_TEST_FIXTURE_VALUE(db);
*
*         D_TEST_REQUIRE(db_count(db, "users") == 3);
*
*         return true;
*     }
*
* OPTIONS
* -------
*   dj_test_suite_options' hook_failure (--hook-failure=skip|fail|stop): what
* an unresolved test is, as for a test a failed hook guards.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_fixture.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_FIXTURE_*
2.  TYPES
    -----
    1.  fn_test_fixture_setup
    2.  fn_test_fixture_teardown
    3.  dj_test_fixture
3.  FUNCTIONS
    ---------
    1.  Fixtures
    2.  For a runner
4.  MACROS
    ------
    1.  D_TEST_FIXTURE
    2.  D_TEST_USE
    3.  D_TEST_FIXTURE_VALUE
*/

#ifndef DJINTERP_C_TEST_FIXTURE_H
#define DJINTERP_C_TEST_FIXTURE_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./test_register.h"      // D_INTERNAL_TEST_KEEP


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_FIXTURE_*
//------------------------------------------------------------------------------
// D_TEST_FIXTURE_TEST
//   constant: a fixture of a test: set up for each test that asks, torn down
// as it ends.
#define D_TEST_FIXTURE_TEST    0

// D_TEST_FIXTURE_BLOCK
//   constant: a fixture of a block: set up once in a block, for its tests
// that ask, torn down as the block ends.
#define D_TEST_FIXTURE_BLOCK   1

// D_TEST_FIXTURE_MODULE
//   constant: a fixture of a module, torn down as the module ends.
#define D_TEST_FIXTURE_MODULE  2

// D_TEST_FIXTURE_RUN
//   constant: a fixture of the run, torn down as it ends.
#define D_TEST_FIXTURE_RUN     3


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    fn_test_fixture_setup
//------------------------------------------------------------------------------
// fn_test_fixture_setup
//   function pointer: a fixture's setup: makes its value into _value, given
// its context, and says whether it held.
typedef bool (*fn_test_fixture_setup)(void** _value, void* _context);

// 2.2    fn_test_fixture_teardown
//------------------------------------------------------------------------------
// fn_test_fixture_teardown
//   function pointer: a fixture's teardown: takes its value back, given its
// context.
typedef void (*fn_test_fixture_teardown)(void* _value, void* _context);

// 2.3    dj_test_fixture
//------------------------------------------------------------------------------
// dj_test_fixture
//   struct: a named fixture: its name, scope, setup, teardown and context,
// written by its maker; and its state, the run's, which starts zeroed.
struct dj_test_fixture
{
    const char*              name;      // the name a test asks by
    int                      scope;     // D_TEST_FIXTURE_*
    fn_test_fixture_setup    setup;     // may be NULL: up, its value NULL
    fn_test_fixture_teardown teardown;  // may be NULL
    void*                    context;   // given to both; may be NULL
    struct dj_test_fixture*  next;      // the next fixture the run holds
    struct dj_test_fixture*  below;     // the fixture set up before it
    void*                    value;     // its value, while it is up
    int                      state;     // down, setting up, up or failed
    bool                     entered;   // whether the run holds it
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Fixtures
//------------------------------------------------------------------------------
/**
 * @brief Enters a fixture in the run, once: what D_TEST_FIXTURE's constructor
 *        calls, and a maker of one at run time.
 *
 * @param[in,out] _fixture  the fixture, which outlives the run.
 * @return `true` when the run holds it; `false` for `NULL`, no name, a
 *         scope that is not one, or a name another fixture has.
 */
bool
d_test_fixture_add(
    struct dj_test_fixture* _fixture
);

/**
 * @brief Finds a fixture the run holds, by name.
 *
 * @param[in] _name  the name.
 * @return the fixture, or `NULL` for none.
 */
struct dj_test_fixture*
d_test_fixture_find(
    const char* _name
);

/**
 * @brief Asks for a fixture, for the test being run: sets it up when it is
 *        not yet up in its scope, and gives its value.
 *
 * @param[in]  _name   the fixture's name.
 * @param[out] _value  receives its value; may be `NULL`.
 * @return `true` when it is up; `false` when it could not be, and the test
 *         being run is then unresolved, as the options' hook_failure says:
 *         no fixture of the name, a setup that failed now or before in its
 *         scope, one that asks for itself, or for a narrower fixture.
 */
bool
d_test_fixture_use(
    const char* _name,
    void**      _value
);

/**
 * @brief A fixture's value, once it is up.
 *
 * @param[in] _name  the fixture's name.
 * @return its value; `NULL` when it is not up.
 */
void*
d_test_fixture_value(
    const char* _name
);

// 3.2    For a runner
//------------------------------------------------------------------------------
/**
 * @brief Ends a scope: tears down every fixture up of it or of a narrower
 *        one, the last set up first, and forgets their failures.
 *
 * @param[in] _scope  D_TEST_FIXTURE_*.
 */
void
d_test_fixtures_end(
    int _scope
);

/**
 * @brief A mark of the fixtures up now, for d_test_fixtures_unwind: what a
 *        child process takes before it runs its test.
 *
 * @return the mark; `NULL` when none is up.
 */
struct dj_test_fixture*
d_test_fixtures_top(void);

/**
 * @brief Tears down every fixture set up since a mark, the last first: what
 *        a child process does as its test ends, as nothing outlives it.
 *
 * @param[in] _top  the mark, from d_test_fixtures_top.
 */
void
d_test_fixtures_unwind(
    struct dj_test_fixture* _top
);

D_EXTERN_C_END


//==============================================================================
// 4.  MACROS
//==============================================================================

// D_INTERNAL_TEST_FIXTURE_ENTER
//   macro: what enters a fixture in the run as the program starts, as a
// fake's entry does (test_fake.h); with no constructor form, nothing, and
// the maker calls d_test_fixture_add.
#if defined(__cplusplus)
    // dj_internal_test_fixture_registrar
    //   class: a static object whose constructor enters a fixture.
    struct dj_internal_test_fixture_registrar
    {
        explicit dj_internal_test_fixture_registrar(
            struct dj_test_fixture* _fixture
        )
        {
            (void)d_test_fixture_add(_fixture);
        }
    };

    #define D_INTERNAL_TEST_FIXTURE_ENTER(_name)                               \
        static const dj_internal_test_fixture_registrar                        \
            _name##_fixture_registrar(&_name##_fixture);
#elif defined(__GNUC__)
    #define D_INTERNAL_TEST_FIXTURE_ENTER(_name)                               \
        __attribute__((constructor))                                           \
        static void _name##_fixture_enter(void)                                \
        {                                                                      \
            (void)d_test_fixture_add(&_name##_fixture);                        \
        }
#elif ( defined(_MSC_VER) &&                                                   \
        (defined(_WIN32) || defined(_WIN64)) )
    #pragma section(".CRT$XCU", read)
    #define D_INTERNAL_TEST_FIXTURE_ENTER(_name)                               \
        static void _name##_fixture_enter(void)                                \
        {                                                                      \
            (void)d_test_fixture_add(&_name##_fixture);                        \
        }                                                                      \
        extern void (*const _name##_fixture_entered)(void);                    \
        __declspec(allocate(".CRT$XCU"))                                       \
        void (*const _name##_fixture_entered)(void) = _name##_fixture_enter;   \
        D_INTERNAL_TEST_KEEP(_name##_fixture_entered)
#else
    #define D_INTERNAL_TEST_FIXTURE_ENTER(_name)
#endif  // D_INTERNAL_TEST_FIXTURE_ENTER

// 4.1    D_TEST_FIXTURE
//------------------------------------------------------------------------------
// D_TEST_FIXTURE
//   macro: defines a fixture at file scope, name_fixture, and enters it as
// the program starts: its name, its scope (D_TEST_FIXTURE_*), its setup and
// teardown, either NULL, and their context.
#define D_TEST_FIXTURE(_name, _scope, _setup, _teardown, _context)             \
    struct dj_test_fixture _name##_fixture =                                   \
    {                                                                          \
        #_name,                                                                \
        (_scope),                                                              \
        (_setup),                                                              \
        (_teardown),                                                           \
        (_context),                                                            \
        NULL,                                                                  \
        NULL,                                                                  \
        NULL,                                                                  \
        0,                                                                     \
        false                                                                  \
    };                                                                         \
    D_INTERNAL_TEST_FIXTURE_ENTER(_name)

// 4.2    D_TEST_USE
//------------------------------------------------------------------------------
// D_TEST_USE
//   macro: inside a test, asks for the fixture of that name, setting it up
// when it is not yet up in its scope; when it cannot be, ends the test,
// unresolved, returning true as D_TEST_SKIP does.
#define D_TEST_USE(_name)                                                      \
    do                                                                         \
    {                                                                          \
        if (!d_test_fixture_use(#_name,                                        \
                                NULL))                                         \
        {                                                                      \
            return true;                                                       \
        }                                                                      \
    } while (0)

// 4.3    D_TEST_FIXTURE_VALUE
//------------------------------------------------------------------------------
// D_TEST_FIXTURE_VALUE
//   macro: the value of the fixture of that name, once D_TEST_USE has it up;
// a void pointer, NULL when it is not up.
#define D_TEST_FIXTURE_VALUE(_name)                                            \
    d_test_fixture_value(#_name)


#endif  // DJINTERP_C_TEST_FIXTURE_H
