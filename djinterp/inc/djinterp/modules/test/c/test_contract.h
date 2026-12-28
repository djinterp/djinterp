/*******************************************************************************
* djinterp [test]                                                test_contract.h
*
* Contracts: tests written once against an interface, which each of its
* implementations runs as a block of its own, contract[implementation].
*   A contract's tests are spec rows (dj_test_case_spec, D_TEST_CASE) in an
* array. Each test reaches the implementation it runs for through
* d_test_contract_table, the implementation's table of functions, and
* d_test_contract_context, the context it was given. D_TEST_CONTRACT_IMPL
* makes an implementation's instance of a contract, which
* D_TEST_CONTRACT_BLOCK puts among a module's blocks; D_TEST_CONTRACT_RUN
* makes one and registers it, as D_TEST registers a test (test_register.h).
* While an instance's block runs, its implementation is the current one: the
* block's setup makes it so and then runs the instance's own setup, and its
* teardown runs the instance's teardown and then makes none current. Each
* thread has its own, as a run's worker threads do.
*   In C++, a contract may be a class template over the implementation,
* whose static rows, tests, are its tests: each instance is the template for
* one type, so its tests need no table. D_TEST_CONTRACT_TYPE registers one,
* in C++11 and later.
*
* HOW TO USE
* ----------
*     struct stack_ops { void* (*make)(void); void (*push)(void*, int);
*                        int (*pop)(void*); void (*free)(void*); };
*
*     static bool
*     stack_push_pop(void)
*     {
*         const struct stack_ops* const ops =
*             D_TEST_CONTRACT_TABLE(struct stack_ops);
*         void* const                   s   = ops->make();
*
*         ops->push(s, 7);
*         D_TEST_EXPECT(ops->pop(s) == 7);
*         ops->free(s);
*
*         return true;
*     }
*
*     static const struct dj_test_case_spec stack[] =
*     {
*         D_TEST_CASE(stack_push_pop, "a value pushed is the one popped")
*     };
*
*     D_TEST_CONTRACT_RUN(stack, array, "an array's stack", &array_ops,
*                         NULL);
*     D_TEST_CONTRACT_RUN(stack, list, "a list's stack", &list_ops, NULL);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A contract's
* instances run as any block runs.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. D_CFG_TEST_REGISTER
* (test_register.h) says whether D_TEST_CONTRACT_RUN registers.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_contract.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_test_contract_instance
2.  FUNCTIONS
    ---------
    1.  The current implementation
3.  MACROS
    ------
    1.  Instances
    2.  The current implementation
*/

#ifndef DJINTERP_C_TEST_CONTRACT_H
#define DJINTERP_C_TEST_CONTRACT_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"        // framework root
#include "../../../env/env.h"           // D_ENV_LANG_*
#include "../config/c/cfg_test_suite.h"  // D_INTERNAL_TEST_SUITE_ENABLED


//==============================================================================
// 1.  TYPES
//==============================================================================

// the case spec, defined in test_suite.h, which includes this header
struct dj_test_case_spec;

// 1.1    dj_test_contract_instance
//------------------------------------------------------------------------------
// dj_test_contract_instance
//   struct: one implementation's instance of a contract: its block's name,
// contract[implementation], and descriptor; the contract's rows; the
// implementation's table and context; the instance's own setup and
// teardown; and the block's hooks that make it current and none.
struct dj_test_contract_instance
{
    const char*                     block;       // contract[implementation]
    const char*                     descriptor;  // what its block covers
    const char*                     name;        // the implementation's
    const struct dj_test_case_spec* tests;       // the contract's rows
    size_t                          count;       // how many
    const void*                     table;       // its functions; may be NULL
    void*                           context;     // its context; may be NULL
    bool (*setup)(void);     // once it is current, before its tests; may be
                             // NULL
    bool (*teardown)(void);  // after them, still current; may be NULL
    bool (*enter)(void);     // its block's setup: current, then setup
    bool (*leave)(void);     // its block's teardown: teardown, then none
};

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    The current implementation
//------------------------------------------------------------------------------

/**
 * @brief Makes an instance's implementation the calling thread's current
 *        one, then runs the instance's setup: an instance's block's setup.
 *
 * @param[in] _instance  the instance.
 * @return its setup's result, `true` with none; `false` for `NULL`. A setup
 *         that fails leaves none current.
 */
bool
d_test_contract_enter(
    const struct dj_test_contract_instance* _instance
);

/**
 * @brief Runs an instance's teardown, then leaves no implementation
 *        current: an instance's block's teardown.
 *
 * @param[in] _instance  the instance.
 * @return its teardown's result, `true` with none.
 */
bool
d_test_contract_leave(
    const struct dj_test_contract_instance* _instance
);

/**
 * @brief The calling thread's current instance.
 *
 * @return it, or `NULL` outside a contract's block.
 */
const struct dj_test_contract_instance*
d_test_contract_current(void);

/**
 * @brief The current implementation's table of functions.
 *
 * @return it, or `NULL` outside a contract's block.
 */
const void*
d_test_contract_table(void);

/**
 * @brief The current implementation's context.
 *
 * @return it, or `NULL` outside a contract's block.
 */
void*
d_test_contract_context(void);

/**
 * @brief The current implementation's name.
 *
 * @return it; "" outside a contract's block.
 */
const char*
d_test_contract_name(void);

D_EXTERN_C_END


//==============================================================================
// 3.  MACROS
//==============================================================================

// 3.1    Instances
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_CONTRACT_ID
//   macro: an identifier of an instance's own, from its contract and its
// implementation, with no double underscore.
#define D_INTERNAL_TEST_CONTRACT_ID(_what, _contract, _impl)                   \
    d_internal_test_contract_##_what##_##_contract##_0_##_impl

// D_TEST_CONTRACT_INSTANCE
//   macro: the name of the struct dj_test_contract_instance
// D_TEST_CONTRACT_IMPL or D_TEST_CONTRACT_RUN made for _contract and
// _impl.
#define D_TEST_CONTRACT_INSTANCE(_contract, _impl)                             \
    D_INTERNAL_TEST_CONTRACT_ID(instance, _contract, _impl)

// D_INTERNAL_TEST_CONTRACT_END
//   macro: the declaration that takes the semicolon after an instance's
// macro.
#if ( defined(__GNUC__) ||                                                     \
      defined(__clang__) )
    #define D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)                     \
        __attribute__((unused))                                                \
        static const char D_INTERNAL_TEST_CONTRACT_ID(end, _contract, _impl) = \
            0
#else
    #define D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)                     \
        static const char D_INTERNAL_TEST_CONTRACT_ID(end, _contract, _impl) = \
            0
#endif  // __GNUC__ or __clang__

// D_INTERNAL_TEST_CONTRACT_PARTS
//   macro: an instance's name and descriptor, its block's hooks and the
// instance, over _tests, _count rows.
#define D_INTERNAL_TEST_CONTRACT_PARTS(_contract, _impl, _descriptor, _tests,  \
                                       _count, _table, _context, _setup,       \
                                       _teardown)                              \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static const char D_INTERNAL_TEST_CONTRACT_ID(block, _contract, _impl)[] = \
        #_contract "[" #_impl "]";                                             \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static const char D_INTERNAL_TEST_CONTRACT_ID(text, _contract, _impl)[] =  \
        _descriptor;                                                           \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static bool D_INTERNAL_TEST_CONTRACT_ID(enter, _contract, _impl)(void);    \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static bool D_INTERNAL_TEST_CONTRACT_ID(leave, _contract, _impl)(void);    \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static const struct dj_test_contract_instance                              \
        D_TEST_CONTRACT_INSTANCE(_contract, _impl) =                           \
        {                                                                      \
            D_INTERNAL_TEST_CONTRACT_ID(block, _contract, _impl),              \
            D_INTERNAL_TEST_CONTRACT_ID(text, _contract, _impl),               \
            #_impl,                                                            \
            (_tests),                                                          \
            (_count),                                                          \
            (_table),                                                          \
            (_context),                                                        \
            (_setup),                                                          \
            (_teardown),                                                       \
            &D_INTERNAL_TEST_CONTRACT_ID(enter, _contract, _impl),             \
            &D_INTERNAL_TEST_CONTRACT_ID(leave, _contract, _impl)              \
        };                                                                     \
    static bool D_INTERNAL_TEST_CONTRACT_ID(enter, _contract, _impl)(void)     \
    {                                                                          \
        return d_test_contract_enter(                                          \
                   &D_TEST_CONTRACT_INSTANCE(_contract, _impl));               \
    }                                                                          \
    static bool D_INTERNAL_TEST_CONTRACT_ID(leave, _contract, _impl)(void)     \
    {                                                                          \
        return d_test_contract_leave(                                          \
                   &D_TEST_CONTRACT_INSTANCE(_contract, _impl));               \
    }

// D_TEST_CONTRACT_IMPL
//   macro: _impl's instance of _contract, an array of spec rows: a block,
// _contract[_impl], that _descriptor describes, whose tests find _table and
// _context, constant addresses or NULL, as the current implementation's. A
// semicolon follows it; D_TEST_CONTRACT_BLOCK puts it in a module.
#define D_TEST_CONTRACT_IMPL(_contract, _impl, _descriptor, _table, _context)  \
    D_INTERNAL_TEST_CONTRACT_PARTS(_contract, _impl, _descriptor, _contract,   \
                                   sizeof(_contract) / sizeof((_contract)[0]), \
                                   _table, _context, NULL, NULL)               \
    D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)

// D_TEST_CONTRACT_IMPL_HOOKS
//   macro: D_TEST_CONTRACT_IMPL with the instance's own setup and teardown,
// bool (void)s or NULL, run while it is current: setup before its tests,
// teardown after them.
#define D_TEST_CONTRACT_IMPL_HOOKS(_contract, _impl, _descriptor, _table,      \
                                   _context, _setup, _teardown)                \
    D_INTERNAL_TEST_CONTRACT_PARTS(_contract, _impl, _descriptor, _contract,   \
                                   sizeof(_contract) / sizeof((_contract)[0]), \
                                   _table, _context, _setup, _teardown)        \
    D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)

// D_TEST_CONTRACT_BLOCK
//   macro: the block spec of _impl's instance of _contract, made by
// D_TEST_CONTRACT_IMPL above it in the file, for a module's array of blocks.
#define D_TEST_CONTRACT_BLOCK(_contract, _impl)                                \
    {                                                                          \
        D_INTERNAL_TEST_CONTRACT_ID(block, _contract, _impl),                  \
        D_INTERNAL_TEST_CONTRACT_ID(text, _contract, _impl),                   \
        (_contract),                                                           \
        sizeof(_contract) / sizeof((_contract)[0]),                            \
        &D_INTERNAL_TEST_CONTRACT_ID(enter, _contract, _impl),                 \
        &D_INTERNAL_TEST_CONTRACT_ID(leave, _contract, _impl),                 \
        NULL,                                                                  \
        NULL,                                                                  \
        NULL                                                                   \
    }

// D_INTERNAL_TEST_CONTRACT_RECORD
//   macro: an instance's registration, a block of the file's module, and
// its entry (test_register.h).
#define D_INTERNAL_TEST_CONTRACT_RECORD(_contract, _impl)                      \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static struct dj_test_registration                                         \
        D_INTERNAL_TEST_ID(record, _contract, _impl) =                         \
        {                                                                      \
            D_INTERNAL_TEST_MODULE_TEXT,                                       \
            D_INTERNAL_TEST_CONTRACT_ID(block, _contract, _impl),              \
            #_impl,                                                            \
            D_INTERNAL_TEST_CONTRACT_ID(text, _contract, _impl),               \
            NULL,                                                              \
            0u,                                                                \
            __FILE__,                                                          \
            __LINE__,                                                          \
            NULL,                                                              \
            NULL,                                                              \
            NULL,                                                              \
            &D_TEST_CONTRACT_INSTANCE(_contract, _impl)                        \
        };                                                                     \
    D_INTERNAL_TEST_ENTER(_contract, _impl)

// D_TEST_CONTRACT_RUN
//   macro: D_TEST_CONTRACT_IMPL, registered: the instance's block runs with
// the program's registered tests, in the file's module (test_register.h). A
// semicolon follows it. With D_CFG_TEST_ENABLED 0 it makes and registers
// nothing.
#if D_INTERNAL_TEST_SUITE_ENABLED
    #define D_TEST_CONTRACT_RUN(_contract, _impl, _descriptor, _table,         \
                                _context)                                      \
        D_INTERNAL_TEST_CONTRACT_PARTS(_contract, _impl, _descriptor,          \
                                       _contract,                              \
                                       sizeof(_contract) /                     \
                                           sizeof((_contract)[0]),             \
                                       _table, _context, NULL, NULL)           \
        D_INTERNAL_TEST_CONTRACT_RECORD(_contract, _impl)                      \
        D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)
#else
    #define D_TEST_CONTRACT_RUN(_contract, _impl, _descriptor, _table,         \
                                _context)                                      \
        D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)
#endif  // D_INTERNAL_TEST_SUITE_ENABLED

// D_TEST_CONTRACT_TYPE
//   macro: in C++11 and later, the instance for the type _type, named
// _impl, of a C++ contract, a class template _contract whose static rows,
// `tests`, are its tests: registered as D_TEST_CONTRACT_RUN registers, a
// block _contract[_impl]. _type is one token or a name without a comma: a
// type alias names any other. A semicolon follows it.
#if ( defined(__cplusplus) &&                                                  \
      D_ENV_LANG_IS_CPP11_OR_HIGHER )
    #if D_INTERNAL_TEST_SUITE_ENABLED
        #define D_TEST_CONTRACT_TYPE(_contract, _type, _impl, _descriptor)     \
            D_INTERNAL_TEST_CONTRACT_PARTS(                                    \
                _contract, _impl, _descriptor, _contract< _type >::tests,      \
                sizeof(_contract< _type >::tests) /                            \
                    sizeof(_contract< _type >::tests[0]),                      \
                NULL, NULL, NULL, NULL)                                        \
            D_INTERNAL_TEST_CONTRACT_RECORD(_contract, _impl)                  \
            D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)
    #else
        #define D_TEST_CONTRACT_TYPE(_contract, _type, _impl, _descriptor)     \
            D_INTERNAL_TEST_CONTRACT_END(_contract, _impl)
    #endif  // D_INTERNAL_TEST_SUITE_ENABLED
#endif  // C++11

// 3.2    The current implementation
//------------------------------------------------------------------------------
// D_TEST_CONTRACT_TABLE
//   macro: the current implementation's table, as a pointer to const _type;
// NULL outside a contract's block.
#define D_TEST_CONTRACT_TABLE(_type)                                           \
    ((const _type*)d_test_contract_table())


#endif  // DJINTERP_C_TEST_CONTRACT_H
