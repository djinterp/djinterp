/*******************************************************************************
* djinterp [test]                                                test_register.h
*
* Tests that enter themselves in the run.
*   D_TEST(block, name, "what it verifies") defines a test and registers it:
* no row in a table, no module spec to keep. The body is a bool (void), as a
* row's test is: it checks with D_TEST_REQUIRE and D_TEST_EXPECT and ends
* `return true;`, so a test moves between a table and registration as it
* is. A registered test lands in the module and block trees both faces
* already run, so filters, hooks, isolation, listeners and the reports see no
* difference from a row.
*
*   Its module is the file's D_TEST_MODULE, defined before its first D_TEST,
* or else the program's name; its block is the first argument, and a block of
* one name gathers its tests from every file. The run takes the modules, then
* each module's blocks, by name, and each block's tests by file, then line:
* the file by its name first, its folders after, so the order is the same on
* every toolchain.
*
*   How a test reaches the run depends on the toolchain, and is chosen by
* D_CFG_TEST_REGISTER: in C, a pointer to its record in a section of its own
* (ELF, Mach-O and PE, GCC, Clang and MSVC), which the run reads from the
* executable, or a constructor that hands the record over before main, where
* a toolchain has no section form; in C++, a static object whose
* constructor does. Neither runs code of the test's own before main.
*
*   D_TEST_MAIN defines a main that runs every registered test, reading the
* command line as d_test_run_modules does (test_suite.h);
* djinterp_c_test_main, a library of that one main, gives it to a program
* that links it. A main of one's own calls D_TEST_RUN_REGISTERED(argc,
* argv), or the C++ face's run_registered.
*
*   A test in a static library that nothing else in it reaches is left out
* by the linker, as any unreferenced object is: put registered tests in the
* executable, or link the library whole.
*
*   A record may also be a contract's instance (test_contract.h): the whole
* block of the contract's tests for one implementation, which the run makes
* a block of its own; and a typed test (cpp/test_each.hpp) registers one
* record whose cases are its types.
*   D_TEST_BESIDE writes a test beside the code it tests, in a production
* source. It registers in a build that defines D_TESTING (D_CFG_TEST_BESIDE
* says when), and elsewhere its body is still checked by the compiler but
* never built, so a release build needs DTest's headers and not its library.
* D_CFG_TEST_ENABLED 0 does the same to every D_TEST.
*
* HOW TO USE
* ----------
*     #define D_TEST_MODULE strings
*     #include "djinterp/modules/test/c/test_suite.h"
*
*     D_TEST(compare, empty_first, "an empty string sorts first")
*     {
*         D_TEST_REQUIRE(d_strcmp("", "a") < 0);
*
*         return true;
*     }
*
*     D_TEST_MAIN
*
*   The test's path is strings/compare/empty_first, for --filter and the
* reports.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A registered run
* reads the command line, the environment and the djin as any run does
* (test_suite_options.h).
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_REGISTER, in modules/test/config/c/cfg_test_suite.h: how a
* test registers itself: 0 not at all, 1 by section, 2 by constructor, 3 (the
* default) by section where the toolchain has one, else by constructor.
* D_CFG_TEST_ENABLED: 1, the default, builds registered tests; 0 checks
* their bodies and builds none. D_CFG_TEST_BESIDE: when D_TEST_BESIDE
* registers: 0 never, 1 (the default) under D_TESTING, 2 always.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_register.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_REGISTER_NONE
    2.  D_TEST_REGISTER_SECTIONS
    3.  D_TEST_REGISTER_CONSTRUCTORS
    4.  D_TEST_REGISTER_AUTO
    5.  D_TEST_REGISTER_FORM
2.  TYPES
    -----
    1.  dj_test_registration
3.  FUNCTIONS
    ---------
    1.  Registering
    2.  Reading and running
4.  MACROS
    ------
    1.  D_TEST
    2.  D_TEST_TIMEOUT
    3.  D_TEST_BESIDE
    4.  D_TEST_BESIDE_TIMEOUT
    5.  D_TEST_RUN_REGISTERED
    6.  D_TEST_MAIN
    7.  D_TEST_TAGGED
    8.  D_TEST_EACH
*/

#ifndef DJINTERP_C_TEST_REGISTER_H
#define DJINTERP_C_TEST_REGISTER_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"                // framework root
#include "../../../env/env.h"                   // D_ENV_LANG_*
#include "../config/c/cfg_test_suite.h"         // D_CFG_TEST_REGISTER


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_REGISTER_NONE
//------------------------------------------------------------------------------
// D_TEST_REGISTER_NONE
//   constant: D_TEST defines its test and registers nothing.
#define D_TEST_REGISTER_NONE          0

// 1.2    D_TEST_REGISTER_SECTIONS
//------------------------------------------------------------------------------
// D_TEST_REGISTER_SECTIONS
//   constant: a pointer to each test's record in a section of its own, read
// from the executable by the run.
#define D_TEST_REGISTER_SECTIONS      1

// 1.3    D_TEST_REGISTER_CONSTRUCTORS
//------------------------------------------------------------------------------
// D_TEST_REGISTER_CONSTRUCTORS
//   constant: a constructor for each test, which hands its record to the run
// before main (d_test_register).
#define D_TEST_REGISTER_CONSTRUCTORS  2

// 1.4    D_TEST_REGISTER_AUTO
//------------------------------------------------------------------------------
// D_TEST_REGISTER_AUTO
//   constant: sections where the toolchain has a form for them, else
// constructors, else none.
#define D_TEST_REGISTER_AUTO          3

// D_INTERNAL_TEST_SECTION_FORM
//   constant: the toolchain's section form: 0 none, 1 ELF, 2 Mach-O, 3 PE
// with MSVC's allocate, 4 PE with GCC's and Clang's section attribute.
#if ( defined(_MSC_VER) &&                                                     \
      (defined(_WIN32) || defined(_WIN64)) )
    #define D_INTERNAL_TEST_SECTION_FORM  3
#elif ( defined(__GNUC__) &&                                                   \
        (defined(_WIN32) || defined(__CYGWIN__)) )
    #define D_INTERNAL_TEST_SECTION_FORM  4
#elif ( defined(__GNUC__)   &&                                                 \
        defined(__APPLE__)  &&                                                 \
        defined(__MACH__) )
    #define D_INTERNAL_TEST_SECTION_FORM  2
#elif ( defined(__GNUC__) &&                                                   \
        defined(__ELF__) )
    #define D_INTERNAL_TEST_SECTION_FORM  1
#else
    #define D_INTERNAL_TEST_SECTION_FORM  0
#endif  // the section form

// D_INTERNAL_TEST_HAS_CONSTRUCTORS
//   constant: 1 where C has a constructor form: GCC's and Clang's attribute,
// or MSVC's start-up section.
#if ( defined(__GNUC__) ||                                                     \
      ( defined(_MSC_VER) &&                                                   \
        (defined(_WIN32) || defined(_WIN64)) ) )
    #define D_INTERNAL_TEST_HAS_CONSTRUCTORS  1
#else
    #define D_INTERNAL_TEST_HAS_CONSTRUCTORS  0
#endif  // the constructor form

// 1.5    D_TEST_REGISTER_FORM
//------------------------------------------------------------------------------
// D_TEST_REGISTER_FORM
//   constant: how this translation unit's tests register: D_CFG_TEST_REGISTER
// resolved for the toolchain. C++ registers by constructor, a static
// object's, whatever the knob asks but none.
#if (D_INTERNAL_TEST_SUITE_REGISTER == D_TEST_REGISTER_NONE)
    #define D_TEST_REGISTER_FORM  D_TEST_REGISTER_NONE
#elif defined(__cplusplus)
    #define D_TEST_REGISTER_FORM  D_TEST_REGISTER_CONSTRUCTORS
#elif (D_INTERNAL_TEST_SUITE_REGISTER == D_TEST_REGISTER_SECTIONS)
    #if (D_INTERNAL_TEST_SECTION_FORM == 0)
        #error "D_CFG_TEST_REGISTER 1: this toolchain has no section form"
    #endif
    #define D_TEST_REGISTER_FORM  D_TEST_REGISTER_SECTIONS
#elif (D_INTERNAL_TEST_SUITE_REGISTER == D_TEST_REGISTER_CONSTRUCTORS)
    #if (D_INTERNAL_TEST_HAS_CONSTRUCTORS == 0)
        #error "D_CFG_TEST_REGISTER 2: this toolchain has no constructor form"
    #endif
    #define D_TEST_REGISTER_FORM  D_TEST_REGISTER_CONSTRUCTORS
#elif (D_INTERNAL_TEST_SECTION_FORM != 0)
    #define D_TEST_REGISTER_FORM  D_TEST_REGISTER_SECTIONS
#elif (D_INTERNAL_TEST_HAS_CONSTRUCTORS != 0)
    #define D_TEST_REGISTER_FORM  D_TEST_REGISTER_CONSTRUCTORS
#else
    #define D_TEST_REGISTER_FORM  D_TEST_REGISTER_NONE
#endif  // D_TEST_REGISTER_FORM

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_test_registration
//------------------------------------------------------------------------------
// dj_test_registration
//   struct: one registered test's record, which D_TEST defines beside the
// test. module is the stringized D_TEST_MODULE, or "D_TEST_MODULE" itself
// where the file defines none, which the run reads as the program's name; a
// module written in quotes loses them.
//   each, where set, is the source of the cases it runs for (test_each.h),
// whose struct is test_each.h's, unseen here.
//   contract, where set, makes the record a contract's instance
// (test_contract.h): the run makes it a block, named block, of the
// instance's tests, its hooks the instance's; fn and each are then unused.
struct dj_test_each;
struct dj_test_contract_instance;

struct dj_test_registration
{
    const char*                  module;
    const char*                  block;
    const char*                  name;
    const char*                  descriptor;
    bool                         (*fn)(void);
    unsigned long                timeout_ms;  // its own limit; 0 the run's
    const char*                  file;
    int                          line;
    struct dj_test_registration* next;        // the handed-over list's link
    const char*                  tags;        // its tags (test_marks.h)
    const struct dj_test_each*   each;        // its cases (test_each.h)
    const struct dj_test_contract_instance*
                                 contract;    // an instance's block
                                              // (test_contract.h); NULL for
                                              // a test
};


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Registering
//------------------------------------------------------------------------------
/**
 * @brief Hands a record to the run: what a test's constructor calls.
 *
 * @param[in,out] _record  the record, which lives as long as the program;
 *                         one handed over already, or `NULL`, is ignored.
 *
 * Not thread-safe: constructors run one at a time, before main.
 */
void
d_test_register(
    struct dj_test_registration* _record
);

// 3.2    Reading and running
//------------------------------------------------------------------------------
/**
 * @brief Every registered test's record, in the run's order: by module,
 *        block, file's name, file's path and line.
 *
 * @warning Allocates: free the result.
 *
 * @param[in]  _begin  the first of the section's pointers, or `NULL` for
 *                     none (D_INTERNAL_TEST_SECTION_BEGIN gives it).
 * @param[in]  _end    past its last.
 * @param[in]  _program  the name a record without a module takes; `NULL`
 *                       leaves it "D_TEST_MODULE".
 * @param[out] _count  how many.
 * @return the records, or `NULL` for none or no memory (`*_count` then 0).
 *
 * The section's null pointers, which mark it and pad it, are skipped; the
 * records handed over by constructors are added.
 */
struct dj_test_registration**
d_test_registered(
    struct dj_test_registration* const* _begin,
    struct dj_test_registration* const* _end,
    const char*                         _program,
    size_t*                             _count
);

/**
 * @brief The module name a record's text gives: its quotes dropped, and the
 *        program's name where it is "D_TEST_MODULE", none being defined.
 *
 * @param[in]  _module   the record's module.
 * @param[in]  _program  the program's name; `NULL` keeps the text.
 * @param[out] _out      receives the name.
 * @param[in]  _size     its room.
 * @return `_out`.
 */
char*
d_test_registered_module(
    const char* _module,
    const char* _program,
    char*       _out,
    size_t      _size
);

/**
 * @brief The program's name from argv[0]: its folders and its extension
 *        dropped.
 *
 * @param[in]  _argv0  argv[0]; `NULL` gives "tests".
 * @param[out] _out    receives the name.
 * @param[in]  _size   its room.
 * @return `_out`.
 */
char*
d_test_program_name(
    const char* _argv0,
    char*       _out,
    size_t      _size
);

/**
 * @brief Runs every registered test as d_test_run_modules runs modules: the
 *        command line, the options and the report as any run.
 *
 * @param[in] _argc   the argument count.
 * @param[in] _argv   the arguments.
 * @param[in] _begin  the section's first pointer (D_TEST_RUN_REGISTERED
 *                    gives it).
 * @param[in] _end    past its last.
 * @return the run's exit code (D_TEST_SUITE_EXIT_*).
 *
 * A build that registers nothing says so on stderr, and runs nothing.
 */
int
d_test_run_registered(
    int                                 _argc,
    char**                              _argv,
    struct dj_test_registration* const* _begin,
    struct dj_test_registration* const* _end
);

D_EXTERN_C_END


//==============================================================================
// 4.  MACROS
//==============================================================================

// D_INTERNAL_TEST_STRINGIZE2
// D_INTERNAL_TEST_STRINGIZE
//   macros: its argument as text, after the second expands it.
#define D_INTERNAL_TEST_STRINGIZE2(_x)  #_x
#define D_INTERNAL_TEST_STRINGIZE(_x)   D_INTERNAL_TEST_STRINGIZE2(_x)

// D_INTERNAL_TEST_MODULE_TEXT
//   macro: the file's D_TEST_MODULE as text, or "D_TEST_MODULE" where it
// defines none.
#define D_INTERNAL_TEST_MODULE_TEXT                                            \
    D_INTERNAL_TEST_STRINGIZE(D_TEST_MODULE)

// D_INTERNAL_TEST_ID
//   macro: an identifier of a test's own, from its block and name, with no
// double underscore, which C++ keeps for itself.
#define D_INTERNAL_TEST_ID(_prefix, _block, _name)                             \
    d_internal_test_##_prefix##_##_block##_0_##_name

// D_INTERNAL_TEST_IN_SECTION
//   macro: what puts a test's pointer in the section, in the form the unit
// has.
// D_INTERNAL_TEST_SECTION_BEGIN
// D_INTERNAL_TEST_SECTION_END
//   constants: the section's bounds; NULL where the unit has none. Its
// markers are in every translation unit, so the section is there whether or
// not a test is; a marker is a null pointer, which the run skips.
#if (D_INTERNAL_TEST_SECTION_FORM == 1)
    // D_INTERNAL_TEST_RETAIN
    //   macro: keeps the section from a linker that drops what nothing names.
    #if defined(__has_attribute)
        #if __has_attribute(retain)
            #define D_INTERNAL_TEST_RETAIN  __attribute__((retain))
        #endif
    #endif
    #ifndef D_INTERNAL_TEST_RETAIN
        #define D_INTERNAL_TEST_RETAIN
    #endif  // D_INTERNAL_TEST_RETAIN

    #define D_INTERNAL_TEST_IN_SECTION                                         \
        __attribute__((used, section("dtest_registered")))                     \
        D_INTERNAL_TEST_RETAIN

    // D_INTERNAL_TEST_BOUND
    //   macro: the name the linker gives the section's `_which`, start or
    // stop, a reserved one of its own.
    #define D_INTERNAL_TEST_BOUND(_which)  __##_which##_dtest_registered

    D_EXTERN_C_BEGIN
    extern struct dj_test_registration* const D_INTERNAL_TEST_BOUND(start)[];

    extern struct dj_test_registration* const D_INTERNAL_TEST_BOUND(stop)[];
    D_EXTERN_C_END

    static struct dj_test_registration* const dj_internal_test_marker
        D_INTERNAL_TEST_IN_SECTION = NULL;

    #define D_INTERNAL_TEST_SECTION_BEGIN  (D_INTERNAL_TEST_BOUND(start))
    #define D_INTERNAL_TEST_SECTION_END    (D_INTERNAL_TEST_BOUND(stop))
#elif (D_INTERNAL_TEST_SECTION_FORM == 2)
    #define D_INTERNAL_TEST_IN_SECTION                                         \
        __attribute__((used, section("__DATA,__dtest_regs")))

    // D_INTERNAL_TEST_SYMBOL
    //   macro: gives a declaration the symbol `_symbol`, which no C name can
    // spell.
    #define D_INTERNAL_TEST_SYMBOL(_symbol)  __asm(_symbol)

    D_EXTERN_C_BEGIN
    extern struct dj_test_registration* const dj_internal_test_section_start[]
        D_INTERNAL_TEST_SYMBOL("section$start$__DATA$__dtest_regs");

    extern struct dj_test_registration* const dj_internal_test_section_stop[]
        D_INTERNAL_TEST_SYMBOL("section$end$__DATA$__dtest_regs");
    D_EXTERN_C_END

    static struct dj_test_registration* const dj_internal_test_marker
        D_INTERNAL_TEST_IN_SECTION = NULL;

    #define D_INTERNAL_TEST_SECTION_BEGIN  (dj_internal_test_section_start)
    #define D_INTERNAL_TEST_SECTION_END    (dj_internal_test_section_stop)
#elif (D_INTERNAL_TEST_SECTION_FORM == 3)
    // .dtest$a opens the section and .dtest$z closes it; the linker lays the
    // pieces in their names' order, so every test's pointer, in .dtest$m,
    // lies between any unit's two markers
    #pragma section(".dtest$a", read)
    #pragma section(".dtest$m", read)
    #pragma section(".dtest$z", read)
    #define D_INTERNAL_TEST_IN_SECTION  __declspec(allocate(".dtest$m"))

    __declspec(allocate(".dtest$a"))
    static struct dj_test_registration* const dj_internal_test_section_start =
        NULL;
    __declspec(allocate(".dtest$z"))
    static struct dj_test_registration* const dj_internal_test_section_stop =
        NULL;

    #define D_INTERNAL_TEST_SECTION_BEGIN  (&dj_internal_test_section_start)
    #define D_INTERNAL_TEST_SECTION_END    (&dj_internal_test_section_stop + 1)
#elif (D_INTERNAL_TEST_SECTION_FORM == 4)
    #define D_INTERNAL_TEST_IN_SECTION                                         \
        __attribute__((used, section(".dtest$m")))

    // D_INTERNAL_TEST_PLACED
    //   macro: what puts a marker in the section's piece `_piece`.
    #define D_INTERNAL_TEST_PLACED(_piece)                                     \
        __attribute__((used, section(_piece)))

    static struct dj_test_registration* const dj_internal_test_section_start
        D_INTERNAL_TEST_PLACED(".dtest$a") = NULL;

    static struct dj_test_registration* const dj_internal_test_section_stop
        D_INTERNAL_TEST_PLACED(".dtest$z") = NULL;

    #define D_INTERNAL_TEST_SECTION_BEGIN  (&dj_internal_test_section_start)
    #define D_INTERNAL_TEST_SECTION_END    (&dj_internal_test_section_stop + 1)
#else
    #define D_INTERNAL_TEST_SECTION_BEGIN  NULL
    #define D_INTERNAL_TEST_SECTION_END    NULL
#endif  // the section's markers and bounds

// D_INTERNAL_TEST_KEPT_ID3
// D_INTERNAL_TEST_KEPT_ID2
// D_INTERNAL_TEST_KEPT_ID
//   macros: MSVC's name for a test's entry, which must have external linkage
// so the compiler keeps it, and a /include so the linker does: the block,
// the name and the line, which two files of one program share only by
// writing one test at one line in each. The first two paste the last's.
#define D_INTERNAL_TEST_KEPT_ID3(_prefix, _block, _name, _line)                \
    d_internal_test_##_prefix##_##_block##_0_##_name##_0_##_line
#define D_INTERNAL_TEST_KEPT_ID2(_prefix, _block, _name, _line)                \
    D_INTERNAL_TEST_KEPT_ID3(_prefix, _block, _name, _line)
#define D_INTERNAL_TEST_KEPT_ID(_prefix, _block, _name)                        \
    D_INTERNAL_TEST_KEPT_ID2(_prefix, _block, _name, __LINE__)

// D_INTERNAL_TEST_KEEP
//   macro: the linker's /include of a kept entry, by its C name, which x86
// writes with a leading underscore.
#if defined(_M_IX86)
    #define D_INTERNAL_TEST_KEEP(_id)                                          \
        __pragma(comment(linker,                                               \
                         "/include:_" D_INTERNAL_TEST_STRINGIZE(_id)))
#else
    #define D_INTERNAL_TEST_KEEP(_id)                                          \
        __pragma(comment(linker,                                               \
                         "/include:" D_INTERNAL_TEST_STRINGIZE(_id)))
#endif  // _M_IX86

// D_INTERNAL_TEST_ENTER
//   macro: what enters a test's record in the run, by the unit's form.
#if (D_TEST_REGISTER_FORM == D_TEST_REGISTER_NONE)
    #define D_INTERNAL_TEST_ENTER(_block, _name)
#elif ( (D_TEST_REGISTER_FORM == D_TEST_REGISTER_SECTIONS) &&                  \
        (D_INTERNAL_TEST_SECTION_FORM == 3) )
    #define D_INTERNAL_TEST_ENTER(_block, _name)                               \
        extern struct dj_test_registration* const                              \
            D_INTERNAL_TEST_KEPT_ID(entry, _block, _name);                     \
        D_INTERNAL_TEST_IN_SECTION                                             \
        struct dj_test_registration* const                                     \
            D_INTERNAL_TEST_KEPT_ID(entry, _block, _name) =                    \
                &D_INTERNAL_TEST_ID(record, _block, _name);                    \
        D_INTERNAL_TEST_KEEP(D_INTERNAL_TEST_KEPT_ID(entry, _block, _name))
#elif (D_TEST_REGISTER_FORM == D_TEST_REGISTER_SECTIONS)
    #define D_INTERNAL_TEST_ENTER(_block, _name)                               \
        D_INTERNAL_TEST_IN_SECTION                                             \
        static struct dj_test_registration* const                              \
            D_INTERNAL_TEST_ID(entry, _block, _name) =                         \
                &D_INTERNAL_TEST_ID(record, _block, _name);
#elif defined(__cplusplus)
    // dj_internal_test_registrar
    //   class: a static object whose constructor hands a record over.
    struct dj_internal_test_registrar
    {
        explicit dj_internal_test_registrar(
            struct dj_test_registration* _record
        )
        {
            d_test_register(_record);
        }
    };

    #define D_INTERNAL_TEST_ENTER(_block, _name)                               \
        static const dj_internal_test_registrar                                \
            D_INTERNAL_TEST_ID(entry, _block, _name)(                          \
                &D_INTERNAL_TEST_ID(record, _block, _name));
#elif defined(__GNUC__)
    #define D_INTERNAL_TEST_ENTER(_block, _name)                               \
        __attribute__((constructor))                                           \
        static void D_INTERNAL_TEST_ID(entry, _block, _name)(void)             \
        {                                                                      \
            d_test_register(&D_INTERNAL_TEST_ID(record, _block, _name));       \
        }
#else
    // MSVC's C runs the function pointers in .CRT$XCU before main; each is
    // kept as a section's entry is
    #pragma section(".CRT$XCU", read)
    #define D_INTERNAL_TEST_ENTER(_block, _name)                               \
        static void D_INTERNAL_TEST_ID(enter, _block, _name)(void)             \
        {                                                                      \
            d_test_register(&D_INTERNAL_TEST_ID(record, _block, _name));       \
        }                                                                      \
        extern void (*const D_INTERNAL_TEST_KEPT_ID(entry, _block, _name))(    \
            void);                                                             \
        __declspec(allocate(".CRT$XCU"))                                       \
        void (*const D_INTERNAL_TEST_KEPT_ID(entry, _block, _name))(void) =    \
            D_INTERNAL_TEST_ID(enter, _block, _name);                          \
        D_INTERNAL_TEST_KEEP(D_INTERNAL_TEST_KEPT_ID(entry, _block, _name))
#endif  // D_INTERNAL_TEST_ENTER

// D_INTERNAL_TEST_MAYBE_UNUSED
//   macro: marks a record no entry reads, where a build registers nothing,
// for compilers that warn of it.
#if ( defined(__GNUC__) ||                                                     \
      defined(__clang__) )
    #define D_INTERNAL_TEST_MAYBE_UNUSED  __attribute__((unused))
#else
    #define D_INTERNAL_TEST_MAYBE_UNUSED
#endif  // __GNUC__ or __clang__

// D_INTERNAL_TEST_DEFINE
//   macro: a registered test's declaration, record and entry, then the head
// of its definition, whose body follows the macro.
#define D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, _timeout_ms,        \
                               _tags, _each)                                   \
    static bool D_INTERNAL_TEST_ID(case, _block, _name)(void);                 \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static struct dj_test_registration                                         \
        D_INTERNAL_TEST_ID(record, _block, _name) =                            \
        {                                                                      \
            D_INTERNAL_TEST_MODULE_TEXT,                                       \
            #_block,                                                           \
            #_name,                                                            \
            (_descriptor),                                                     \
            &D_INTERNAL_TEST_ID(case, _block, _name),                          \
            (_timeout_ms),                                                     \
            __FILE__,                                                          \
            __LINE__,                                                          \
            NULL,                                                              \
            (_tags),                                                           \
            (_each),                                                           \
            NULL                                                               \
        };                                                                     \
    D_INTERNAL_TEST_ENTER(_block, _name)                                       \
    static bool D_INTERNAL_TEST_ID(case, _block, _name)(void)

// D_INTERNAL_TEST_RECORD
//   macro: a registered test's record and entry, for a function made
// elsewhere, _fn: a typed test's (cpp/test_each.hpp).
#define D_INTERNAL_TEST_RECORD(_block, _name, _descriptor, _fn, _each)         \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    static struct dj_test_registration                                         \
        D_INTERNAL_TEST_ID(record, _block, _name) =                            \
        {                                                                      \
            D_INTERNAL_TEST_MODULE_TEXT,                                       \
            #_block,                                                           \
            #_name,                                                            \
            (_descriptor),                                                     \
            (_fn),                                                             \
            0u,                                                                \
            __FILE__,                                                          \
            __LINE__,                                                          \
            NULL,                                                              \
            NULL,                                                              \
            (_each),                                                           \
            NULL                                                               \
        };                                                                     \
    D_INTERNAL_TEST_ENTER(_block, _name)

// D_INTERNAL_TEST_DEFINE_UNUSED
//   macro: a test that is not built: the head of a function whose body the
// compiler checks and, being inline and never called, does not emit; no
// record, no entry, and nothing of DTest's library called.
#define D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, _descriptor, _timeout_ms) \
    D_INTERNAL_TEST_MAYBE_UNUSED                                               \
    D_STATIC_INLINE bool D_INTERNAL_TEST_ID(unused, _block, _name)(void)

// D_INTERNAL_TEST_BESIDE_ON
//   constant: 1 where D_TEST_BESIDE registers, as D_CFG_TEST_BESIDE says,
// in a build of registered tests.
#if ( (D_INTERNAL_TEST_SUITE_ENABLED)                     &&                   \
      ( (D_INTERNAL_TEST_SUITE_BESIDE == 2) ||                                 \
        ( (D_INTERNAL_TEST_SUITE_BESIDE == 1) &&                               \
          defined(D_TESTING) ) ) )
    #if ( (D_INTERNAL_TEST_SUITE_BESIDE == 1) &&                               \
          ((D_TESTING + 0) == 0) )
        #define D_INTERNAL_TEST_BESIDE_ON  0
    #else
        #define D_INTERNAL_TEST_BESIDE_ON  1
    #endif  // D_TESTING's value
#else
    #define D_INTERNAL_TEST_BESIDE_ON  0
#endif  // D_INTERNAL_TEST_BESIDE_ON

// 4.1    D_TEST
//------------------------------------------------------------------------------
// D_TEST
//   macro: defines a test, block/name in the file's module, and registers
// it; the test's body, a bool (void)'s, follows. _block and _name are
// identifiers; _descriptor says what the test verifies. With
// D_CFG_TEST_ENABLED 0 the body is checked and not built.
#if D_INTERNAL_TEST_SUITE_ENABLED
    #define D_TEST(_block, _name, _descriptor)                                 \
        D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, 0u, NULL, NULL)
#else
    #define D_TEST(_block, _name, _descriptor)                                 \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, _descriptor, 0u)
#endif  // D_INTERNAL_TEST_SUITE_ENABLED

// 4.2    D_TEST_TIMEOUT
//------------------------------------------------------------------------------
// D_TEST_TIMEOUT
//   macro: D_TEST with the test's own time limit, in milliseconds, as
// D_TEST_CASE_TIMEOUT gives a row's.
#if D_INTERNAL_TEST_SUITE_ENABLED
    #define D_TEST_TIMEOUT(_block, _name, _descriptor, _timeout_ms)            \
        D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, (_timeout_ms),      \
                               NULL, NULL)
#else
    #define D_TEST_TIMEOUT(_block, _name, _descriptor, _timeout_ms)            \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, _descriptor, 0u)
#endif  // D_INTERNAL_TEST_SUITE_ENABLED

// 4.3    D_TEST_BESIDE
//------------------------------------------------------------------------------
// D_TEST_BESIDE
//   macro: D_TEST for a test beside the code it tests, in a production
// source: it registers where D_CFG_TEST_BESIDE says, by default in a build
// that defines D_TESTING, and elsewhere its body is checked and not built,
// so a release build needs DTest's headers and not its library.
#if D_INTERNAL_TEST_BESIDE_ON
    #define D_TEST_BESIDE(_block, _name, _descriptor)                          \
        D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, 0u, NULL, NULL)
#else
    #define D_TEST_BESIDE(_block, _name, _descriptor)                          \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, _descriptor, 0u)
#endif  // D_INTERNAL_TEST_BESIDE_ON

// 4.4    D_TEST_BESIDE_TIMEOUT
//------------------------------------------------------------------------------
// D_TEST_BESIDE_TIMEOUT
//   macro: D_TEST_BESIDE with the test's own time limit, in milliseconds.
#if D_INTERNAL_TEST_BESIDE_ON
    #define D_TEST_BESIDE_TIMEOUT(_block, _name, _descriptor, _timeout_ms)     \
        D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, (_timeout_ms),      \
                               NULL, NULL)
#else
    #define D_TEST_BESIDE_TIMEOUT(_block, _name, _descriptor, _timeout_ms)     \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, _descriptor, 0u)
#endif  // D_INTERNAL_TEST_BESIDE_ON

// 4.5    D_TEST_RUN_REGISTERED
//------------------------------------------------------------------------------
// D_TEST_RUN_REGISTERED
//   macro: runs every registered test (d_test_run_registered), the section
// read in the unit that calls it, which is the executable's.
#define D_TEST_RUN_REGISTERED(_argc, _argv)                                    \
    d_test_run_registered((_argc),                                             \
                          (_argv),                                             \
                          D_INTERNAL_TEST_SECTION_BEGIN,                       \
                          D_INTERNAL_TEST_SECTION_END)

// 4.6    D_TEST_MAIN
//------------------------------------------------------------------------------
// D_TEST_MAIN
//   macro: a main that runs every registered test, at file scope.
#define D_TEST_MAIN                                                            \
    int                                                                        \
    main(                                                                      \
        int   _argc,                                                           \
        char* _argv[]                                                          \
    )                                                                          \
    {                                                                          \
        return D_TEST_RUN_REGISTERED(_argc,                                    \
                                     _argv);                                   \
    }

// 4.7    D_TEST_TAGGED
//------------------------------------------------------------------------------
// D_TEST_TAGGED
//   macro: D_TEST with the test's tags, words separated by spaces or commas,
// which a filter's tag:NAME picks it by (test_marks.h).
#if D_INTERNAL_TEST_SUITE_ENABLED
    #define D_TEST_TAGGED(_block, _name, _descriptor, _tags)                   \
        D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, 0u, (_tags), NULL)
#else
    #define D_TEST_TAGGED(_block, _name, _descriptor, _tags)                   \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, _descriptor, 0u)
#endif  // D_INTERNAL_TEST_SUITE_ENABLED

// 4.8    D_TEST_EACH
//------------------------------------------------------------------------------
// D_TEST_EACH
//   macro: D_TEST run for each case of a source (test_each.h): in C, _source
// is a struct dj_test_each; in C++11 and later, that or any container or
// array (cpp/test_each.hpp). Each case is a test of its own, name[case], or
// the cases run in one test, as the run's each says; the body reads its
// case by D_TEST_PARAM.
#if D_INTERNAL_TEST_SUITE_ENABLED
    #if ( defined(__cplusplus) &&                                              \
          D_ENV_LANG_IS_CPP11_OR_HIGHER )
        #define D_TEST_EACH(_block, _name, _descriptor, _source)               \
            static const struct dj_test_each                                   \
                D_INTERNAL_TEST_ID(each, _block, _name) =                      \
                    ::djinterp::test::test_each_of(_source);                   \
            D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, 0u, NULL,       \
                                   &D_INTERNAL_TEST_ID(each, _block, _name))
    #else
        #define D_TEST_EACH(_block, _name, _descriptor, _source)               \
            D_INTERNAL_TEST_DEFINE(_block, _name, _descriptor, 0u, NULL,       \
                                   &(_source))
    #endif  // C++11
#else
    #define D_TEST_EACH(_block, _name, _descriptor, _source)                   \
        D_INTERNAL_TEST_MAYBE_UNUSED                                           \
        static const void* const                                               \
            D_INTERNAL_TEST_ID(each, _block, _name) = &(_source);              \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, _descriptor, 0u)
#endif  // D_INTERNAL_TEST_SUITE_ENABLED


#endif  // DJINTERP_C_TEST_REGISTER_H
