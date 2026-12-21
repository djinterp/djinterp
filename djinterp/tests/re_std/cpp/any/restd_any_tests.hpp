/*******************************************************************************
* djinterp [re_std]                                          restd_any_tests.hpp
*
* re_std any test suite header:
*   Declarations, helper types and check macros for the re_std::any unit test
* suite, which runs on DTest's C face. Each test file holds one block: its
* tests, bool functions that return true, its rows, under the conditions its
* tests are compiled, and the block's provider; restd_any_tests_spec() makes
* the module of the nine blocks, which the runner hands to
* d_test_run_modules.
*
* CHECKS
* ------
*   EXPECT_TRUE, EXPECT_FALSE, EXPECT_EQ, EXPECT_NE, EXPECT_THROWS and
* EXPECT_NO_THROW are D_TEST_EXPECT's: each is one check, counted and kept by
* the suite, and a failed one fails its test whatever the test returns.
*
* PORTABILITY
* -----------
*   C++98 minimum.  C++11+ tests gated on feature macros; C++17+
* std::any compatibility tests gated on <any>. Where exceptions aren't
* built, EXPECT_THROWS and EXPECT_NO_THROW check nothing and leave a note.
*
*
* requires:  C++20
* path:      /tests/re_std/cpp/any/restd_any_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RESTD_ANY_TESTS_
#define RESTD_ANY_TESTS_ 1

// std
#include <cstddef>
#include <cstdio>
// djinterp
#include "djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT, specs
// djinterp / re_std
#include "re_std/cpp/any/any.hpp"
#include "re_std/cpp/any/any_cast.hpp"
#include "re_std/cpp/any/any_swap.hpp"
#include "re_std/cpp/any/bad_any_cast.hpp"
#include "re_std/cpp/type_traits/type_traits.hpp"

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "re_std/cpp/any/make_any.hpp"
#endif

#if RE_STD_LANG_IS_CPP17_OR_HIGHER && \
    defined(__has_include)
    #if __has_include(<any>)
        // std
        #include <any>
        #define RESTD_ANY_TESTS_HAS_STD_ANY 1
    #endif
#endif

#ifndef RESTD_ANY_TESTS_HAS_STD_ANY
    #define RESTD_ANY_TESTS_HAS_STD_ANY 0
#endif

namespace restd_any_tests
{

// ===========================================================================
// I.   HELPER TYPES
// ===========================================================================

// Counted
//   class: instrumented type that tracks alive instances for
// leak-detection tests.  Each instance carries a unique id; the
// alive counter is shared.
class Counted
{
public:
    Counted();
    Counted(int _payload);
    Counted(const Counted& _other);
    Counted&
    operator=(const Counted& _other);
    ~Counted();

    int
    id() const RE_STD_NOEXCEPT;

    int
    payload() const RE_STD_NOEXCEPT;

    static int
    alive() RE_STD_NOEXCEPT;

    static int
    total_constructed() RE_STD_NOEXCEPT;

    static void
    reset_counts() RE_STD_NOEXCEPT;

private:
    int m_id;
    int m_payload;
};

// LargeType
//   class: oversized type used to exercise the heap path with
// a non-trivial payload.  256-byte buffer plus a marker.
struct LargeType
{
    char m_buf[256];
    int  m_marker;

    LargeType();
    LargeType(int _marker);
    LargeType(const LargeType& _other);

    bool
    operator==(const LargeType& _other) const;
};

// Polymorphic types: Base / Derived
struct Base
{
    virtual ~Base();
    virtual int
    kind() const;
};

struct Derived : public Base
{
    int m_extra;

    Derived();
    explicit Derived(int _extra);

    virtual int
    kind() const;
};

// ThrowOnCopy
//   class: throws on copy construction.  Used to test exception
// safety of the heap path.
struct ThrowOnCopy
{
    ThrowOnCopy();
    ThrowOnCopy(const ThrowOnCopy& _other);
};

// SmallEnum
//   enum: small enum for category dispatch tests.
enum SmallEnum
{
    se_zero = 0,
    se_one  = 1,
    se_two  = 2
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
enum class ScopedEnum : int
{
    sc_zero = 0,
    sc_one  = 1,
    sc_two  = 2
};
#endif

// Aggregate
//   struct: simple value-semantic aggregate for heap tests.
struct Aggregate
{
    int    m_a;
    double m_b;

    Aggregate();
    Aggregate(int _a, double _b);

    bool
    operator==(const Aggregate& _other) const;
};

// ===========================================================================
// II.  HELPER FUNCTIONS
// ===========================================================================

// dummy_function
//   function: target for function-pointer tests.
int
dummy_function();

int
dummy_function_with_args(int _a, int _b);

}  // namespace restd_any_tests

// ===========================================================================
// III. BLOCKS AND THE MODULE
// ===========================================================================

// the blocks' providers, one a file
// test_any_cast.cpp
struct dj_test_block_spec
restd_any_any_cast_block(void);

// test_constexpr.cpp
struct dj_test_block_spec
restd_any_constexpr_tier_block(void);

// test_construction.cpp
struct dj_test_block_spec
restd_any_construction_block(void);

// test_edge_cases.cpp
struct dj_test_block_spec
restd_any_edge_block(void);

// test_make_any.cpp
struct dj_test_block_spec
restd_any_make_any_block(void);

// test_modifiers.cpp
struct dj_test_block_spec
restd_any_modifiers_block(void);

// test_observers.cpp
struct dj_test_block_spec
restd_any_observers_block(void);

// test_retrieval.cpp
struct dj_test_block_spec
restd_any_retrieval_block(void);

// test_std_compat.cpp
struct dj_test_block_spec
restd_any_std_compat_block(void);

// restd_any_tests_spec
//   function: the suite's module: the nine blocks, made on the first call.
const struct dj_test_module_spec*
restd_any_tests_spec(void);

// ===========================================================================
// IV.  CHECK MACROS
// ===========================================================================
//   Each is a statement, and one check of the suite's (D_TEST_EXPECT): a
// failure is counted and kept, with its file and line, and fails the test.

// EXPECT_TRUE
//   macro: one check that _expr holds.
#define EXPECT_TRUE(_expr)                                                    \
    ((void)D_TEST_EXPECT(_expr))

// EXPECT_FALSE
//   macro: one check that _expr doesn't hold.
#define EXPECT_FALSE(_expr)                                                   \
    ((void)D_TEST_EXPECT(!(_expr)))

// EXPECT_EQ
//   macro: one check that _a == _b.
#define EXPECT_EQ(_a, _b)                                                     \
    ((void)D_TEST_EXPECT((_a) == (_b)))

// EXPECT_NE
//   macro: one check that _a != _b.
#define EXPECT_NE(_a, _b)                                                     \
    ((void)D_TEST_EXPECT((_a) != (_b)))

// EXPECT_THROWS
//   macro: one check that _stmt throws an _exc; another exception, or none,
// fails it. Where exceptions aren't built it compiles _stmt but doesn't run
// it, checks nothing, and says so.
#if RE_STD_HAS_EXCEPTIONS
    #define EXPECT_THROWS(_stmt, _exc)                                        \
        do                                                                     \
        {                                                                      \
            bool restd_any_threw = false;                                      \
                                                                               \
            try                                                                \
            {                                                                  \
                _stmt;                                                         \
            }                                                                  \
            catch (const _exc&)                                                \
            {                                                                  \
                restd_any_threw = true;                                        \
            }                                                                  \
            catch (...)                                                        \
            {                                                                  \
                restd_any_threw = false;                                       \
            }                                                                  \
                                                                               \
            (void)d_test_suite_require(restd_any_threw,                        \
                                       "throws " #_exc ": " #_stmt,            \
                                       __FILE__,                               \
                                       __LINE__);                              \
        }                                                                      \
        while (0)
#else
    #define EXPECT_THROWS(_stmt, _exc)                                        \
        do                                                                     \
        {                                                                      \
            if (false)                                                         \
            {                                                                  \
                _stmt;                                                         \
            }                                                                  \
                                                                               \
            (void)D_TEST_NOTE("not checked, no exceptions: %s", #_stmt);       \
        }                                                                      \
        while (0)
#endif

// EXPECT_NO_THROW
//   macro: one check that _stmt throws nothing. Where exceptions aren't
// built it runs _stmt and checks nothing.
#if RE_STD_HAS_EXCEPTIONS
    #define EXPECT_NO_THROW(_stmt)                                            \
        do                                                                     \
        {                                                                      \
            bool restd_any_threw = false;                                      \
                                                                               \
            try                                                                \
            {                                                                  \
                _stmt;                                                         \
            }                                                                  \
            catch (...)                                                        \
            {                                                                  \
                restd_any_threw = true;                                        \
            }                                                                  \
                                                                               \
            (void)d_test_suite_require(!restd_any_threw,                       \
                                       "throws nothing: " #_stmt,              \
                                       __FILE__,                               \
                                       __LINE__);                              \
        }                                                                      \
        while (0)
#else
    #define EXPECT_NO_THROW(_stmt) do { _stmt; } while (0)
#endif


#endif  // RESTD_ANY_TESTS_
