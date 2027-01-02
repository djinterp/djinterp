/*******************************************************************************
* djinterp [test]                                                    test_fake.h
*
* Fakes of functions, in the manner of fff: a function the code under test
* calls, defined by a test as a fake that counts its calls, keeps their
* arguments, and returns what the test says.
*   D_TEST_FAKE_VOID(name, types...) and D_TEST_FAKE_VALUE(type, name,
* types...) define a fake of a function of up to ten parameters, at file
* scope, in the one source that links in place of the real function; a
* header that several sources share declares it with the _DECLARE forms and
* one source defines it with the _DEFINE forms. Each defines the function
* and a record of it, name_fake. D_TEST_FAKE_VOID_WRAP and _VALUE_WRAP, with
* their _WRAP_DEFINE forms, define the fake as the link's wrapper of the real
* function instead, __wrap_name, for a program whose link wraps the name
* (GNU ld's and lld's --wrap, as CMake's dtest_fakes does): the real
* function stays linked, the calls other units make reach the fake, and
* D_TEST_FAKE_REAL(name) is the real one, for the fake to call through. The
* record:
*   call_count, the calls since its reset; arg0_val to arg9_val, the last
* call's arguments; arg0_history to arg9_history, the first
* D_TEST_FAKE_HISTORY calls' arguments, arg_history_len of them kept and
* arg_histories_dropped past the room; and custom_fake, a function the fake
* calls with its arguments, when set. A value fake returns custom_fake's
* result, else the next of return_val_seq (return_val_seq_len of them, the
* last again once they run out; D_TEST_FAKE_RETURN_SEQ sets them), else
* return_val; return_val_history keeps what it returned.
*   scripts/dtest/dtest_fakes.py writes the fakes of a header's functions,
* each form above, as CMake's dtest_fakes runs it.
*   A fake is a mock's too (test_mock.h): each call is told to the mock that
* holds the fake, by where each argument is and its size, before the fake
* answers as above; an expectation the call meets may answer in its place,
* with a value or a function of the fake's kind.
*   Every fake enters a list as the program starts (or, on a toolchain with
* no constructor form, at its first call), and the runners of both faces
* reset every fake in it before each test, before the test's before_each, so
* a hook may set them; between attempts of a test run again too (--retries);
* and in a suite run inside another test, whose fakes it resets as well.
* D_TEST_FAKE_RESET resets one, d_test_fakes_reset every one. The order of
* calls across the fakes is kept too: d_test_fake_calls and
* D_TEST_FAKE_CALLED_AT.
*   A reset zeroes the record, so argument and result types are C's: plain
* values, pointers and structs of them, in C++ too; a type with a comma in
* it is given a typedef first. Variadic functions are not faked. Not
* thread-safe: calls from several threads at once race on the record. The
* forms are variadic macros: where the preprocessor has none (ISO C++98),
* only the functions are declared.
*
* HOW TO USE
* ----------
*     D_TEST_FAKE_VALUE(int, uart_send, const char*, size_t)
*     D_TEST_FAKE_VOID(led_set, int)
*
*     static bool
*     tests_report_sends_once(void)
*     {
*         uart_send_fake.return_val = 0;
*
*         D_TEST_REQUIRE(report_flush() == 0);
*         D_TEST_EXPECT_EQ_SIZE(uart_send_fake.call_count, 1u);
*         D_TEST_EXPECT_EQ_SIZE(uart_send_fake.arg1_val, 12u);
*         D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(0, uart_send));
*         D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(1, led_set));
*
*         return true;
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   In modules/test/config/c/cfg_test_suite.h: D_CFG_TEST_FAKE_HISTORY, the
* calls a fake's history keeps, 50 by default; D_CFG_TEST_FAKE_CALL_HISTORY,
* the calls the order across fakes keeps, 50; D_CFG_TEST_FAKE_RESET, whether
* the runners reset every fake before each test, 1. A build sets each once,
* for every source.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_fake.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_FAKE_HISTORY
    2.  D_TEST_FAKE_PARAMETERS_MAX
2.  TYPES
    -----
    1.  dj_test_fake_entry
    2.  dj_test_mock_answer
3.  FUNCTIONS
    ---------
    1.  A fake's calls
    2.  Resets
    3.  For a runner
    4.  For a mock
4.  MACROS
    ------
    1.  The parts of a fake
    2.  A fake of each arity
    3.  The forms of a fake
    4.  A fake's record
*/

#ifndef DJINTERP_C_TEST_FAKE_H
#define DJINTERP_C_TEST_FAKE_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"            // framework root
#include "../../../env/env.h"               // D_ENV_PP_HAS_VARIADIC_MACROS
#include "../config/c/cfg_test_suite.h"     // D_CFG_TEST_FAKE_*
#include "./test_register.h"                // D_INTERNAL_TEST_KEEP


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_FAKE_HISTORY
//------------------------------------------------------------------------------
// D_TEST_FAKE_HISTORY
//   constant: the calls a fake's argument and result histories keep,
// D_CFG_TEST_FAKE_HISTORY.
#define D_TEST_FAKE_HISTORY                                                    \
    ((size_t)D_CFG_NORM(D_CFG_TEST_FAKE_HISTORY))

// 1.2    D_TEST_FAKE_PARAMETERS_MAX
//------------------------------------------------------------------------------
// D_TEST_FAKE_PARAMETERS_MAX
//   constant: the most parameters a faked function has.
#define D_TEST_FAKE_PARAMETERS_MAX  10


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_test_fake_entry
//------------------------------------------------------------------------------
// dj_test_fake_entry
//   struct: a fake as the run knows it: its function's name and its record,
// which a reset zeroes; the next fake in the run's list, and whether it is
// in it. A fake's definition makes one, name_fake_entry.
struct dj_test_fake_entry
{
    const char*                name;     // the faked function's name
    void*                      record;   // its record, name_fake
    size_t                     size;     // the record's size
    struct dj_test_fake_entry* next;     // the next fake the run holds
    bool                       entered;  // whether the run holds it
};

// 2.2    dj_test_mock_answer
//------------------------------------------------------------------------------
// dj_test_mock_answer
//   struct: what a fake's mock (test_mock.h) answers a call with: a function
// of the fake's own kind to call with its arguments, whose result it
// returns; or for a value fake, the bytes of its result; or neither, and the
// fake answers as it would with no mock.
struct dj_test_mock_answer
{
    void  (*action)(void);  // a function of the fake's kind, or NULL
    void*   result;         // the result's bytes, sized as the fake's, or
                            // NULL
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    A fake's calls
//------------------------------------------------------------------------------
/**
 * @brief Enters a fake in the run's list, once; what a fake's constructor
 *        calls, and its first call where there is none.
 *
 * @param[in,out] _entry  the fake; `NULL` is ignored.
 */
void
d_test_fake_enter(
    struct dj_test_fake_entry* _entry
);

/**
 * @brief Notes a call of a fake: entered, and kept in the order of calls
 *        across the fakes while there is room.
 *
 * @param[in,out] _entry  the fake; `NULL` is ignored.
 */
void
d_test_fake_called(
    struct dj_test_fake_entry* _entry
);

/**
 * @brief How many calls the fakes took since the last reset of every fake.
 *
 * @return the count, every call's, kept in the order or not.
 */
size_t
d_test_fake_calls(void);

/**
 * @brief Which fake took a call, in the order of calls across the fakes.
 *
 * @param[in] _index  the call, from 0.
 * @return its fake, or `NULL` past the calls taken or the order's room.
 */
const struct dj_test_fake_entry*
d_test_fake_call(
    size_t _index
);

// 3.2    Resets
//------------------------------------------------------------------------------
/**
 * @brief Resets one fake: its record zeroed, its calls, arguments and
 *        results forgotten, and what it returns as new.
 *
 * @param[in,out] _entry  the fake; `NULL` is ignored.
 */
void
d_test_fake_reset(
    struct dj_test_fake_entry* _entry
);

/**
 * @brief Resets every fake the run holds, and the order of calls.
 */
void
d_test_fakes_reset(void);

// 3.3    For a runner
//------------------------------------------------------------------------------
/**
 * @brief The runners' reset before a test: every fake, unless
 *        D_CFG_TEST_FAKE_RESET is 0.
 */
void
d_test_fakes_reset_for_test(void);

// 3.4    For a mock
//------------------------------------------------------------------------------
/**
 * @brief A fake's call, told to the mock that holds it (test_mock.h): what
 *        its arguments are, and what it answers with.
 *
 * @param[in] _entry        the fake.
 * @param[in] _args         where each argument is.
 * @param[in] _sizes        each one's size.
 * @param[in] _count        how many.
 * @param[in] _result_size  the size of a value fake's result; 0 for a void
 *                          fake.
 * @return the answer: an action, a result, or neither.
 */
struct dj_test_mock_answer
d_test_mock_answer(
    struct dj_test_fake_entry* _entry,
    const void* const*         _args,
    const size_t*              _sizes,
    size_t                     _count,
    size_t                     _result_size
);

D_EXTERN_C_END


//==============================================================================
// 4.  MACROS
//==============================================================================

// 4.1    The parts of a fake
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_FAKE_NONE
//   macro: nothing, a fake of no parameters' fields and keeping.
#define D_INTERNAL_TEST_FAKE_NONE

// D_INTERNAL_TEST_FAKE_FIELD
//   macro: a parameter's fields: its last value and its history.
#define D_INTERNAL_TEST_FAKE_FIELD(_type, _i)                                  \
    _type arg##_i##_val;                                                       \
    _type arg##_i##_history[D_TEST_FAKE_HISTORY];

// D_INTERNAL_TEST_FAKE_KEEP
//   macro: a call's argument kept: as its last value, and in its history
// while there is room.
#define D_INTERNAL_TEST_FAKE_KEEP(_name, _i)                                   \
    _name##_fake.arg##_i##_val = arg##_i;                                      \
                                                                               \
    if (_name##_fake.call_count < D_TEST_FAKE_HISTORY)                         \
    {                                                                          \
        _name##_fake.arg##_i##_history[_name##_fake.call_count] = arg##_i;     \
    }

// D_INTERNAL_TEST_FAKE_ARG
//   macro: a call's argument made known to its mock: where it is and its
// size.
#define D_INTERNAL_TEST_FAKE_ARG(_i)                                           \
    d_internal_test_fake_args[_i]  = &arg##_i;                                \
    d_internal_test_fake_sizes[_i] = sizeof(arg##_i);

// D_INTERNAL_TEST_FAKE_ASK
//   macro: a call told to its mock (test_mock.h), and the answer kept: each
// argument's place and size, its count, and a value fake's result's size.
#define D_INTERNAL_TEST_FAKE_ASK(_name, _args, _count, _size)                  \
    const void* d_internal_test_fake_args[D_TEST_FAKE_PARAMETERS_MAX + 1] =   \
        { NULL };                                                              \
    size_t      d_internal_test_fake_sizes[D_TEST_FAKE_PARAMETERS_MAX + 1] =  \
        { 0u };                                                                \
    struct dj_test_mock_answer d_internal_test_fake_answer;                    \
                                                                               \
    _args                                                                      \
    d_internal_test_fake_answer =                                              \
        d_test_mock_answer(&_name##_fake_entry,                                \
                           d_internal_test_fake_args,                          \
                           d_internal_test_fake_sizes,                         \
                           (_count),                                           \
                           (_size));

// D_INTERNAL_TEST_FAKE_COUNT
//   macro: a call counted, in the history or past its room.
#define D_INTERNAL_TEST_FAKE_COUNT(_name)                                      \
    if (_name##_fake.call_count < D_TEST_FAKE_HISTORY)                         \
    {                                                                          \
        _name##_fake.arg_history_len++;                                        \
    }                                                                          \
    else                                                                       \
    {                                                                          \
        _name##_fake.arg_histories_dropped++;                                  \
    }                                                                          \
                                                                               \
    _name##_fake.call_count++;

// D_INTERNAL_TEST_FAKE_NEXT
//   macro: a value fake's next result in its sequence; the last again once
// they run out.
#define D_INTERNAL_TEST_FAKE_NEXT(_name)                                       \
    _name##_fake.return_val_seq[                                               \
        (_name##_fake.return_val_seq_idx < _name##_fake.return_val_seq_len)    \
            ? _name##_fake.return_val_seq_idx++                                \
            : (_name##_fake.return_val_seq_len - 1u)]

// D_INTERNAL_TEST_FAKE_RETURN
//   macro: a value fake's result, kept in its history while there is room,
// and returned.
#define D_INTERNAL_TEST_FAKE_RETURN(_ret, _name, _value)                       \
    {                                                                          \
        _ret const result = (_value);                                          \
                                                                               \
        if (_name##_fake.call_count <= D_TEST_FAKE_HISTORY)                    \
        {                                                                      \
            _name##_fake.return_val_history[_name##_fake.call_count - 1u] =    \
                result;                                                        \
        }                                                                      \
                                                                               \
        return result;                                                         \
    }

// D_INTERNAL_TEST_FAKE_ENTER
//   macro: what enters a fake in the run's list as the program starts: a
// static object's constructor in C++, a constructor function in GCC's and
// Clang's C, a pointer in MSVC's start-up section; with none, nothing, and
// the fake enters at its first call.
#if defined(__cplusplus)
    // dj_internal_test_fake_registrar
    //   class: a static object whose constructor enters a fake.
    struct dj_internal_test_fake_registrar
    {
        explicit dj_internal_test_fake_registrar(
            struct dj_test_fake_entry* _entry
        )
        {
            d_test_fake_enter(_entry);
        }
    };

    #define D_INTERNAL_TEST_FAKE_ENTER(_name)                                  \
        static const dj_internal_test_fake_registrar                           \
            _name##_fake_registrar(&_name##_fake_entry);
#elif defined(__GNUC__)
    #define D_INTERNAL_TEST_FAKE_ENTER(_name)                                  \
        __attribute__((constructor))                                           \
        static void _name##_fake_enter(void)                                   \
        {                                                                      \
            d_test_fake_enter(&_name##_fake_entry);                            \
        }
#elif ( defined(_MSC_VER) &&                                                   \
        (defined(_WIN32) || defined(_WIN64)) )
    #pragma section(".CRT$XCU", read)
    #define D_INTERNAL_TEST_FAKE_ENTER(_name)                                  \
        static void _name##_fake_enter(void)                                   \
        {                                                                      \
            d_test_fake_enter(&_name##_fake_entry);                            \
        }                                                                      \
        extern void (*const _name##_fake_entered)(void);                       \
        __declspec(allocate(".CRT$XCU"))                                       \
        void (*const _name##_fake_entered)(void) = _name##_fake_enter;         \
        D_INTERNAL_TEST_KEEP(_name##_fake_entered)
#else
    #define D_INTERNAL_TEST_FAKE_ENTER(_name)
#endif  // D_INTERNAL_TEST_FAKE_ENTER

// D_INTERNAL_TEST_FAKE_ENTRY
//   macro: a fake's entry, name_fake_entry, and what enters it.
#define D_INTERNAL_TEST_FAKE_ENTRY(_name)                                      \
    struct dj_test_fake_entry _name##_fake_entry =                             \
    {                                                                          \
        #_name,                                                                \
        &_name##_fake,                                                         \
        sizeof(_name##_fake),                                                  \
        NULL,                                                                  \
        false                                                                  \
    };                                                                         \
    D_INTERNAL_TEST_FAKE_ENTER(_name)

// D_INTERNAL_TEST_FAKE_PLAIN
//   macro: a fake's head, as the _DEFINE forms make it: the function itself,
// of the name the code calls.
#define D_INTERNAL_TEST_FAKE_PLAIN(_ret, _name, _params)                       \
    _ret _name _params

// D_INTERNAL_TEST_FAKE_WRAP
//   macro: a fake's head, as the _WRAP_DEFINE forms make it: the link's
// wrapper of the function, __wrap_name, which a link that wraps the name
// (GNU ld's and lld's --wrap) puts in front of it, declared with the real
// function behind it, __real_name.
#define D_INTERNAL_TEST_FAKE_WRAP(_ret, _name, _params)                        \
    _ret __wrap_##_name _params;                                               \
    _ret __real_##_name _params;                                               \
    _ret __wrap_##_name _params

// D_INTERNAL_TEST_FAKE_VOID_TYPE
//   macro: a void fake's record type, its record's and entry's
// declarations, and its function's.
#define D_INTERNAL_TEST_FAKE_VOID_TYPE(_name, _params, _types, _fields)        \
    struct dj_test_fake_of_##_name                                             \
    {                                                                          \
        size_t call_count;                                                     \
        size_t arg_history_len;                                                \
        size_t arg_histories_dropped;                                          \
        _fields                                                                \
        void (*custom_fake) _types;                                            \
    };                                                                         \
    extern struct dj_test_fake_of_##_name _name##_fake;                        \
    extern struct dj_test_fake_entry      _name##_fake_entry;                  \
    void _name _params;

// D_INTERNAL_TEST_FAKE_VOID_BODY
//   macro: a void fake's record and entry, and its function, its head by
// `_head`: the call noted, its arguments kept, counted, told to its mock,
// whose action runs where it has one, and custom_fake called when set.
#define D_INTERNAL_TEST_FAKE_VOID_BODY(_head, _name, _params, _types, _names,  \
                                       _keep, _args, _count)                   \
    struct dj_test_fake_of_##_name _name##_fake;                               \
    D_INTERNAL_TEST_FAKE_ENTRY(_name)                                          \
    _head(void, _name, _params)                                                \
    {                                                                          \
        d_test_fake_called(&_name##_fake_entry);                               \
        _keep                                                                  \
        D_INTERNAL_TEST_FAKE_COUNT(_name)                                      \
                                                                               \
        {                                                                      \
            D_INTERNAL_TEST_FAKE_ASK(_name, _args, _count, 0u)                 \
                                                                               \
            if (d_internal_test_fake_answer.action)                            \
            {                                                                  \
                ((void (*) _types)d_internal_test_fake_answer.action) _names;  \
                                                                               \
                return;                                                        \
            }                                                                  \
        }                                                                      \
                                                                               \
        if (_name##_fake.custom_fake)                                          \
        {                                                                      \
            _name##_fake.custom_fake _names;                                   \
        }                                                                      \
                                                                               \
        return;                                                                \
    }

// D_INTERNAL_TEST_FAKE_VALUE_TYPE
//   macro: a value fake's record type, its record's and entry's
// declarations, and its function's.
#define D_INTERNAL_TEST_FAKE_VALUE_TYPE(_ret, _name, _params, _types, _fields) \
    struct dj_test_fake_of_##_name                                             \
    {                                                                          \
        size_t call_count;                                                     \
        size_t arg_history_len;                                                \
        size_t arg_histories_dropped;                                          \
        _fields                                                                \
        _ret   return_val;                                                     \
        _ret*  return_val_seq;                                                 \
        size_t return_val_seq_len;                                             \
        size_t return_val_seq_idx;                                             \
        _ret   return_val_history[D_TEST_FAKE_HISTORY];                        \
        _ret (*custom_fake) _types;                                            \
    };                                                                         \
    extern struct dj_test_fake_of_##_name _name##_fake;                        \
    extern struct dj_test_fake_entry      _name##_fake_entry;                  \
    _ret _name _params;

// D_INTERNAL_TEST_FAKE_VALUE_BODY
//   macro: a value fake's record and entry, and its function, its head by
// `_head`: the call noted, its arguments kept, counted, told to its mock,
// and its result the mock's action's or value where it answers, else
// custom_fake's, its sequence's next, or return_val.
#define D_INTERNAL_TEST_FAKE_VALUE_BODY(_head, _ret, _name, _params, _types,   \
                                        _names, _keep, _args, _count)          \
    struct dj_test_fake_of_##_name _name##_fake;                               \
    D_INTERNAL_TEST_FAKE_ENTRY(_name)                                          \
    _head(_ret, _name, _params)                                                \
    {                                                                          \
        d_test_fake_called(&_name##_fake_entry);                               \
        _keep                                                                  \
        D_INTERNAL_TEST_FAKE_COUNT(_name)                                      \
                                                                               \
        {                                                                      \
            D_INTERNAL_TEST_FAKE_ASK(_name, _args, _count, sizeof(_ret))       \
                                                                               \
            if (d_internal_test_fake_answer.action)                            \
            {                                                                  \
                D_INTERNAL_TEST_FAKE_RETURN(                                   \
                    _ret,                                                      \
                    _name,                                                     \
                    ((_ret (*) _types)d_internal_test_fake_answer.action)      \
                        _names)                                                \
            }                                                                  \
                                                                               \
            if (d_internal_test_fake_answer.result)                            \
            {                                                                  \
                D_INTERNAL_TEST_FAKE_RETURN(                                   \
                    _ret,                                                      \
                    _name,                                                     \
                    *(_ret*)d_internal_test_fake_answer.result)                \
            }                                                                  \
        }                                                                      \
                                                                               \
        if (_name##_fake.custom_fake)                                          \
        {                                                                      \
            D_INTERNAL_TEST_FAKE_RETURN(_ret,                                  \
                                        _name,                                 \
                                        _name##_fake.custom_fake _names)       \
        }                                                                      \
                                                                               \
        if (_name##_fake.return_val_seq_len != 0u)                             \
        {                                                                      \
            D_INTERNAL_TEST_FAKE_RETURN(_ret,                                  \
                                        _name,                                 \
                                        D_INTERNAL_TEST_FAKE_NEXT(_name))      \
        }                                                                      \
                                                                               \
        D_INTERNAL_TEST_FAKE_RETURN(_ret,                                      \
                                    _name,                                     \
                                    _name##_fake.return_val)                   \
    }

// D_INTERNAL_TEST_FAKE_EXPAND
//   macro: its argument, expanded once more, for MSVC's traditional
// preprocessor, which passes __VA_ARGS__ on as one argument.
#define D_INTERNAL_TEST_FAKE_EXPAND(_x)  _x

// D_INTERNAL_TEST_FAKE_CAT2
// D_INTERNAL_TEST_FAKE_CAT
//   macros: two tokens as one, each expanded first by the second.
#define D_INTERNAL_TEST_FAKE_CAT2(_a, _b)  _a##_b
#define D_INTERNAL_TEST_FAKE_CAT(_a, _b)   D_INTERNAL_TEST_FAKE_CAT2(_a, _b)

// D_INTERNAL_TEST_FAKE_NTH
// D_INTERNAL_TEST_FAKE_COUNT_OF
//   macros: the thirteenth of its arguments, and, by it, how many arguments
// the second is given, 1 to 12. Variadic, as the forms that call them are:
// where the preprocessor has none (ISO C++98), they are absent.
#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN
#define D_INTERNAL_TEST_FAKE_NTH(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10,     \
                                 _11, _12, _n, ...)  _n
#define D_INTERNAL_TEST_FAKE_COUNT_OF(...)                                     \
    D_INTERNAL_TEST_FAKE_EXPAND(D_INTERNAL_TEST_FAKE_NTH(__VA_ARGS__,          \
                                                         12, 11, 10, 9, 8, 7, \
                                                         6, 5, 4, 3, 2, 1,    \
                                                         0))

// D_INTERNAL_TEST_FAKE_PICK
//   macro: the macro of a form for as many arguments as it is given.
#define D_INTERNAL_TEST_FAKE_PICK(_form, ...)                                  \
    D_INTERNAL_TEST_FAKE_CAT(_form, D_INTERNAL_TEST_FAKE_COUNT_OF(__VA_ARGS__))
    D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 4.2    A fake of each arity
//------------------------------------------------------------------------------
// generated by gen_fake.py: a form's macro is named for its arguments, the
// name and a value fake's type with its parameters' types; a _DEFINE
// macro takes the head first, D_INTERNAL_TEST_FAKE_PLAIN or _WRAP

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_1
//   macro: a void fake of 0 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_1(_name)                             \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (void),                                                                \
        (void),                                                                \
        D_INTERNAL_TEST_FAKE_NONE)

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_1
//   macro: a void fake of 0 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_1(_head, _name)                       \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (void),                                                                \
        (void),                                                                \
        (),                                                                    \
        D_INTERNAL_TEST_FAKE_NONE,                                             \
        D_INTERNAL_TEST_FAKE_NONE,                                             \
        0u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_2
//   macro: a void fake of 1 parameter, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_2(_name, _t0)                        \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0),                                                            \
        (_t0),                                                                 \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_2
//   macro: a void fake of 1 parameter, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_2(_head, _name, _t0)                  \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0),                                                            \
        (_t0),                                                                 \
        (arg0),                                                                \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0),                                           \
        1u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_3
//   macro: a void fake of 2 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_3(_name, _t0, _t1)                   \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1),                                                  \
        (_t0, _t1),                                                            \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_3
//   macro: a void fake of 2 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_3(_head, _name, _t0, _t1)             \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1),                                                  \
        (_t0, _t1),                                                            \
        (arg0, arg1),                                                          \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1),                                           \
        2u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_4
//   macro: a void fake of 3 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_4(_name, _t0, _t1, _t2)              \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2),                                        \
        (_t0, _t1, _t2),                                                       \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_4
//   macro: a void fake of 3 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_4(_head, _name, _t0, _t1, _t2)        \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2),                                        \
        (_t0, _t1, _t2),                                                       \
        (arg0, arg1, arg2),                                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2),                                           \
        3u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_5
//   macro: a void fake of 4 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_5(_name, _t0, _t1, _t2, _t3)         \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3),                              \
        (_t0, _t1, _t2, _t3),                                                  \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_5
//   macro: a void fake of 4 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_5(_head, _name, _t0, _t1, _t2, _t3)   \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3),                              \
        (_t0, _t1, _t2, _t3),                                                  \
        (arg0, arg1, arg2, arg3),                                              \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3),                                           \
        4u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_6
//   macro: a void fake of 5 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_6(_name, _t0, _t1, _t2, _t3, _t4)    \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4),                    \
        (_t0, _t1, _t2, _t3, _t4),                                             \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_6
//   macro: a void fake of 5 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_6(_head, _name, _t0, _t1, _t2, _t3,   \
                                           _t4)                                \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4),                    \
        (_t0, _t1, _t2, _t3, _t4),                                             \
        (arg0, arg1, arg2, arg3, arg4),                                        \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4),                                           \
        5u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_7
//   macro: a void fake of 6 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_7(_name, _t0, _t1, _t2, _t3, _t4,    \
                                            _t5)                               \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5),          \
        (_t0, _t1, _t2, _t3, _t4, _t5),                                        \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_7
//   macro: a void fake of 6 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_7(_head, _name, _t0, _t1, _t2, _t3,   \
                                           _t4, _t5)                           \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5),          \
        (_t0, _t1, _t2, _t3, _t4, _t5),                                        \
        (arg0, arg1, arg2, arg3, arg4, arg5),                                  \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5),                                           \
        6u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_8
//   macro: a void fake of 7 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_8(_name, _t0, _t1, _t2, _t3, _t4,    \
                                            _t5, _t6)                          \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6),                                                            \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6),                                   \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_8
//   macro: a void fake of 7 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_8(_head, _name, _t0, _t1, _t2, _t3,   \
                                           _t4, _t5, _t6)                      \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6),                                                            \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6),                                   \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6),                            \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6),                                           \
        7u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_9
//   macro: a void fake of 8 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_9(_name, _t0, _t1, _t2, _t3, _t4,    \
                                            _t5, _t6, _t7)                     \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7),                                                  \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7),                              \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t7, 7))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_9
//   macro: a void fake of 8 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_9(_head, _name, _t0, _t1, _t2, _t3,   \
                                           _t4, _t5, _t6, _t7)                 \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7),                                                  \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7),                              \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7),                      \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 7),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6)                                            \
        D_INTERNAL_TEST_FAKE_ARG(7),                                           \
        8u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_10
//   macro: a void fake of 9 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_10(_name, _t0, _t1, _t2, _t3, _t4,   \
                                             _t5, _t6, _t7, _t8)               \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8),                                        \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8),                         \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t7, 7)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t8, 8))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_10
//   macro: a void fake of 9 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_10(_head, _name, _t0, _t1, _t2, _t3,  \
                                            _t4, _t5, _t6, _t7, _t8)           \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8),                                        \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8),                         \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8),                \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 7)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 8),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6)                                            \
        D_INTERNAL_TEST_FAKE_ARG(7)                                            \
        D_INTERNAL_TEST_FAKE_ARG(8),                                           \
        9u)

// D_INTERNAL_TEST_FAKE_VOID_DECLARE_11
//   macro: a void fake of 10 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VOID_DECLARE_11(_name, _t0, _t1, _t2, _t3, _t4,   \
                                             _t5, _t6, _t7, _t8, _t9)          \
    D_INTERNAL_TEST_FAKE_VOID_TYPE(                                            \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8, _t9 arg9),                              \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8, _t9),                    \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t7, 7)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t8, 8)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t9, 9))

// D_INTERNAL_TEST_FAKE_VOID_DEFINE_11
//   macro: a void fake of 10 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VOID_DEFINE_11(_head, _name, _t0, _t1, _t2, _t3,  \
                                            _t4, _t5, _t6, _t7, _t8, _t9)      \
    D_INTERNAL_TEST_FAKE_VOID_BODY(                                            \
        _head,                                                                 \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8, _t9 arg9),                              \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8, _t9),                    \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9),          \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 7)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 8)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 9),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6)                                            \
        D_INTERNAL_TEST_FAKE_ARG(7)                                            \
        D_INTERNAL_TEST_FAKE_ARG(8)                                            \
        D_INTERNAL_TEST_FAKE_ARG(9),                                           \
        10u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_2
//   macro: a value fake of 0 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_2(_ret, _name)                      \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (void),                                                                \
        (void),                                                                \
        D_INTERNAL_TEST_FAKE_NONE)

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_2
//   macro: a value fake of 0 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_2(_head, _ret, _name)                \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (void),                                                                \
        (void),                                                                \
        (),                                                                    \
        D_INTERNAL_TEST_FAKE_NONE,                                             \
        D_INTERNAL_TEST_FAKE_NONE,                                             \
        0u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_3
//   macro: a value fake of 1 parameter, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_3(_ret, _name, _t0)                 \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0),                                                            \
        (_t0),                                                                 \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_3
//   macro: a value fake of 1 parameter, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_3(_head, _ret, _name, _t0)           \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0),                                                            \
        (_t0),                                                                 \
        (arg0),                                                                \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0),                                           \
        1u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_4
//   macro: a value fake of 2 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_4(_ret, _name, _t0, _t1)            \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1),                                                  \
        (_t0, _t1),                                                            \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_4
//   macro: a value fake of 2 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_4(_head, _ret, _name, _t0, _t1)      \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1),                                                  \
        (_t0, _t1),                                                            \
        (arg0, arg1),                                                          \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1),                                           \
        2u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_5
//   macro: a value fake of 3 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_5(_ret, _name, _t0, _t1, _t2)       \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2),                                        \
        (_t0, _t1, _t2),                                                       \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_5
//   macro: a value fake of 3 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_5(_head, _ret, _name, _t0, _t1, _t2) \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2),                                        \
        (_t0, _t1, _t2),                                                       \
        (arg0, arg1, arg2),                                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2),                                           \
        3u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_6
//   macro: a value fake of 4 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_6(_ret, _name, _t0, _t1, _t2, _t3)  \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3),                              \
        (_t0, _t1, _t2, _t3),                                                  \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_6
//   macro: a value fake of 4 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_6(_head, _ret, _name, _t0, _t1,      \
                                            _t2, _t3)                          \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3),                              \
        (_t0, _t1, _t2, _t3),                                                  \
        (arg0, arg1, arg2, arg3),                                              \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3),                                           \
        4u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_7
//   macro: a value fake of 5 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_7(_ret, _name, _t0, _t1, _t2, _t3,  \
                                             _t4)                              \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4),                    \
        (_t0, _t1, _t2, _t3, _t4),                                             \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_7
//   macro: a value fake of 5 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_7(_head, _ret, _name, _t0, _t1,      \
                                            _t2, _t3, _t4)                     \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4),                    \
        (_t0, _t1, _t2, _t3, _t4),                                             \
        (arg0, arg1, arg2, arg3, arg4),                                        \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4),                                           \
        5u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_8
//   macro: a value fake of 6 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_8(_ret, _name, _t0, _t1, _t2, _t3,  \
                                             _t4, _t5)                         \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5),          \
        (_t0, _t1, _t2, _t3, _t4, _t5),                                        \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_8
//   macro: a value fake of 6 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_8(_head, _ret, _name, _t0, _t1,      \
                                            _t2, _t3, _t4, _t5)                \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5),          \
        (_t0, _t1, _t2, _t3, _t4, _t5),                                        \
        (arg0, arg1, arg2, arg3, arg4, arg5),                                  \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5),                                           \
        6u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_9
//   macro: a value fake of 7 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_9(_ret, _name, _t0, _t1, _t2, _t3,  \
                                             _t4, _t5, _t6)                    \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6),                                                            \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6),                                   \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_9
//   macro: a value fake of 7 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_9(_head, _ret, _name, _t0, _t1,      \
                                            _t2, _t3, _t4, _t5, _t6)           \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6),                                                            \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6),                                   \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6),                            \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6),                                           \
        7u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_10
//   macro: a value fake of 8 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_10(_ret, _name, _t0, _t1, _t2,      \
                                              _t3, _t4, _t5, _t6, _t7)         \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7),                                                  \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7),                              \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t7, 7))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_10
//   macro: a value fake of 8 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_10(_head, _ret, _name, _t0, _t1,     \
                                             _t2, _t3, _t4, _t5, _t6, _t7)     \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7),                                                  \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7),                              \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7),                      \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 7),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6)                                            \
        D_INTERNAL_TEST_FAKE_ARG(7),                                           \
        8u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_11
//   macro: a value fake of 9 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_11(_ret, _name, _t0, _t1, _t2,      \
                                              _t3, _t4, _t5, _t6, _t7, _t8)    \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8),                                        \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8),                         \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t7, 7)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t8, 8))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_11
//   macro: a value fake of 9 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_11(_head, _ret, _name, _t0, _t1,     \
                                             _t2, _t3, _t4, _t5, _t6, _t7,     \
                                             _t8)                              \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8),                                        \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8),                         \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8),                \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 7)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 8),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6)                                            \
        D_INTERNAL_TEST_FAKE_ARG(7)                                            \
        D_INTERNAL_TEST_FAKE_ARG(8),                                           \
        9u)

// D_INTERNAL_TEST_FAKE_VALUE_DECLARE_12
//   macro: a value fake of 10 parameters, declared.
#define D_INTERNAL_TEST_FAKE_VALUE_DECLARE_12(_ret, _name, _t0, _t1, _t2,      \
                                              _t3, _t4, _t5, _t6, _t7, _t8,    \
                                              _t9)                             \
    D_INTERNAL_TEST_FAKE_VALUE_TYPE(                                           \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8, _t9 arg9),                              \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8, _t9),                    \
        D_INTERNAL_TEST_FAKE_FIELD(_t0, 0)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t1, 1)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t2, 2)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t3, 3)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t4, 4)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t5, 5)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t6, 6)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t7, 7)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t8, 8)                                     \
        D_INTERNAL_TEST_FAKE_FIELD(_t9, 9))

// D_INTERNAL_TEST_FAKE_VALUE_DEFINE_12
//   macro: a value fake of 10 parameters, defined, its head by `_head`.
#define D_INTERNAL_TEST_FAKE_VALUE_DEFINE_12(_head, _ret, _name, _t0, _t1,     \
                                             _t2, _t3, _t4, _t5, _t6, _t7,     \
                                             _t8, _t9)                         \
    D_INTERNAL_TEST_FAKE_VALUE_BODY(                                           \
        _head,                                                                 \
        _ret,                                                                  \
        _name,                                                                 \
        (_t0 arg0, _t1 arg1, _t2 arg2, _t3 arg3, _t4 arg4, _t5 arg5,           \
         _t6 arg6, _t7 arg7, _t8 arg8, _t9 arg9),                              \
        (_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8, _t9),                    \
        (arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9),          \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 0)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 1)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 2)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 3)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 4)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 5)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 6)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 7)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 8)                                    \
        D_INTERNAL_TEST_FAKE_KEEP(_name, 9),                                   \
        D_INTERNAL_TEST_FAKE_ARG(0)                                            \
        D_INTERNAL_TEST_FAKE_ARG(1)                                            \
        D_INTERNAL_TEST_FAKE_ARG(2)                                            \
        D_INTERNAL_TEST_FAKE_ARG(3)                                            \
        D_INTERNAL_TEST_FAKE_ARG(4)                                            \
        D_INTERNAL_TEST_FAKE_ARG(5)                                            \
        D_INTERNAL_TEST_FAKE_ARG(6)                                            \
        D_INTERNAL_TEST_FAKE_ARG(7)                                            \
        D_INTERNAL_TEST_FAKE_ARG(8)                                            \
        D_INTERNAL_TEST_FAKE_ARG(9),                                           \
        10u)

// 4.3    The forms of a fake
//------------------------------------------------------------------------------
#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN
// D_TEST_FAKE_VOID_DECLARE
//   macro: declares a fake of a void function, D_TEST_FAKE_VOID_DECLARE(name,
// types...): its record's type, its record, name_fake, its entry and its
// function; for a header that the sources share.
#define D_TEST_FAKE_VOID_DECLARE(...)                                          \
    D_INTERNAL_TEST_FAKE_EXPAND(                                               \
        D_INTERNAL_TEST_FAKE_PICK(D_INTERNAL_TEST_FAKE_VOID_DECLARE_,          \
                                  __VA_ARGS__)(__VA_ARGS__))

// D_TEST_FAKE_VOID_DEFINE
//   macro: defines a fake that D_TEST_FAKE_VOID_DECLARE declared, in one
// source.
#define D_TEST_FAKE_VOID_DEFINE(...)                                           \
    D_INTERNAL_TEST_FAKE_EXPAND(                                               \
        D_INTERNAL_TEST_FAKE_PICK(D_INTERNAL_TEST_FAKE_VOID_DEFINE_,           \
                                  __VA_ARGS__)(D_INTERNAL_TEST_FAKE_PLAIN,     \
                                               __VA_ARGS__))

// D_TEST_FAKE_VOID_WRAP_DEFINE
//   macro: defines a fake that D_TEST_FAKE_VOID_DECLARE declared as the
// link's wrapper of the real function, __wrap_name, in one source; its
// record is name_fake still.
#define D_TEST_FAKE_VOID_WRAP_DEFINE(...)                                      \
    D_INTERNAL_TEST_FAKE_EXPAND(                                               \
        D_INTERNAL_TEST_FAKE_PICK(D_INTERNAL_TEST_FAKE_VOID_DEFINE_,           \
                                  __VA_ARGS__)(D_INTERNAL_TEST_FAKE_WRAP,      \
                                               __VA_ARGS__))

// D_TEST_FAKE_VOID
//   macro: declares and defines a fake of a void function,
// D_TEST_FAKE_VOID(name, types...), of up to ten parameters.
#define D_TEST_FAKE_VOID(...)                                                  \
    D_TEST_FAKE_VOID_DECLARE(__VA_ARGS__)                                      \
    D_TEST_FAKE_VOID_DEFINE(__VA_ARGS__)

// D_TEST_FAKE_VOID_WRAP
//   macro: declares and defines a fake of a void function as the link's
// wrapper of the real one, D_TEST_FAKE_VOID_WRAP(name, types...).
#define D_TEST_FAKE_VOID_WRAP(...)                                             \
    D_TEST_FAKE_VOID_DECLARE(__VA_ARGS__)                                      \
    D_TEST_FAKE_VOID_WRAP_DEFINE(__VA_ARGS__)

// D_TEST_FAKE_VALUE_DECLARE
//   macro: declares a fake of a function that returns a value,
// D_TEST_FAKE_VALUE_DECLARE(type, name, types...); for a shared header.
#define D_TEST_FAKE_VALUE_DECLARE(...)                                         \
    D_INTERNAL_TEST_FAKE_EXPAND(                                               \
        D_INTERNAL_TEST_FAKE_PICK(D_INTERNAL_TEST_FAKE_VALUE_DECLARE_,         \
                                  __VA_ARGS__)(__VA_ARGS__))

// D_TEST_FAKE_VALUE_DEFINE
//   macro: defines a fake that D_TEST_FAKE_VALUE_DECLARE declared, in one
// source.
#define D_TEST_FAKE_VALUE_DEFINE(...)                                          \
    D_INTERNAL_TEST_FAKE_EXPAND(                                               \
        D_INTERNAL_TEST_FAKE_PICK(D_INTERNAL_TEST_FAKE_VALUE_DEFINE_,          \
                                  __VA_ARGS__)(D_INTERNAL_TEST_FAKE_PLAIN,     \
                                               __VA_ARGS__))

// D_TEST_FAKE_VALUE_WRAP_DEFINE
//   macro: defines a fake that D_TEST_FAKE_VALUE_DECLARE declared as the
// link's wrapper of the real function, __wrap_name, in one source; its
// record is name_fake still.
#define D_TEST_FAKE_VALUE_WRAP_DEFINE(...)                                     \
    D_INTERNAL_TEST_FAKE_EXPAND(                                               \
        D_INTERNAL_TEST_FAKE_PICK(D_INTERNAL_TEST_FAKE_VALUE_DEFINE_,          \
                                  __VA_ARGS__)(D_INTERNAL_TEST_FAKE_WRAP,      \
                                               __VA_ARGS__))

// D_TEST_FAKE_VALUE
//   macro: declares and defines a fake of a function that returns a value,
// D_TEST_FAKE_VALUE(type, name, types...), of up to ten parameters.
#define D_TEST_FAKE_VALUE(...)                                                 \
    D_TEST_FAKE_VALUE_DECLARE(__VA_ARGS__)                                     \
    D_TEST_FAKE_VALUE_DEFINE(__VA_ARGS__)

// D_TEST_FAKE_VALUE_WRAP
//   macro: declares and defines a fake of a function that returns a value as
// the link's wrapper of the real one, D_TEST_FAKE_VALUE_WRAP(type, name,
// types...).
#define D_TEST_FAKE_VALUE_WRAP(...)                                            \
    D_TEST_FAKE_VALUE_DECLARE(__VA_ARGS__)                                     \
    D_TEST_FAKE_VALUE_WRAP_DEFINE(__VA_ARGS__)
    D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 4.4    A fake's record
//------------------------------------------------------------------------------
// D_TEST_FAKE_RESET
//   macro: resets a fake: its calls, arguments and results forgotten, and
// what it returns as new.
#define D_TEST_FAKE_RESET(_name)                                               \
    d_test_fake_reset(&_name##_fake_entry)

// D_TEST_FAKE_RETURN_SEQ
//   macro: a value fake's results in turn, `_count` of `_values`, an array
// that outlives the calls; the last again once they run out.
#define D_TEST_FAKE_RETURN_SEQ(_name, _values, _count)                         \
    ( (void)(_name##_fake.return_val_seq     = (_values)),                     \
      (void)(_name##_fake.return_val_seq_len = (size_t)(_count)),              \
      (void)(_name##_fake.return_val_seq_idx = 0u) )

// D_TEST_FAKE_REAL
//   macro: the real function behind a wrapper fake (the _WRAP forms),
// __real_name, which the link that wraps the name resolves; to call it, or
// to set as the fake's custom_fake, so the fake records each call and the
// real function answers it.
#define D_TEST_FAKE_REAL(_name)  __real_##_name

// D_TEST_FAKE_CALLED_AT
//   macro: whether the call at `_index`, from 0, in the order of calls across
// the fakes, was the fake's.
#define D_TEST_FAKE_CALLED_AT(_index, _name)                                   \
    (d_test_fake_call(_index) == &_name##_fake_entry)


#endif  // DJINTERP_C_TEST_FAKE_H
