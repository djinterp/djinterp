/*******************************************************************************
* djinterp [re_std]                                            test_make_any.cpp
*
* re_std::make_any tests:
*   make_any<T>(args...) and make_any<T>(initializer_list, args...).
* Available only on C++11+ (requires variadic templates).
*
*
* requires:  C++20
* path:      /tests/re_std/cpp/any/test_make_any.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <string>
// djinterp
#include "restd_any_tests.hpp"

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// std
#include <vector>


using re_std::any;
using re_std::make_any;
namespace tests = restd_any_tests;

// ===========================================================================
// MAKE_ANY - SBO TYPES
// ===========================================================================

static bool
restd_any_make_any_sbo_int()
{
    any a = make_any<int>(42);

    EXPECT_TRUE(a.holds<int>());
    EXPECT_EQ(a.get<int>(), 42);

    return true;
}

static bool
restd_any_make_any_sbo_double()
{
    any a = make_any<double>(3.14);

    EXPECT_TRUE(a.holds<double>());
    EXPECT_EQ(a.get<double>(), 3.14);

    return true;
}

static bool
restd_any_make_any_sbo_pointer()
{
    int  x = 7;
    any  a = make_any<int*>(&x);

    EXPECT_TRUE(a.holds<int*>());
    EXPECT_EQ(a.get<int*>(), &x);

    return true;
}

// ===========================================================================
// MAKE_ANY - HEAP TYPES
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_make_any_heap_string_default()
{
    any a = make_any<std::string>();

    EXPECT_TRUE(a.holds<std::string>());
    EXPECT_EQ(a.get_ref<std::string>(), std::string(""));

    return true;
}

static bool
restd_any_make_any_heap_string_from_literal()
{
    any a = make_any<std::string>("constructed");

    EXPECT_EQ(a.get_ref<std::string>(), std::string("constructed"));

    return true;
}

static bool
restd_any_make_any_heap_string_with_args()
{
    any a = make_any<std::string>(static_cast<std::size_t>(4), 'q');

    EXPECT_EQ(a.get_ref<std::string>(), std::string("qqqq"));

    return true;
}

static bool
restd_any_make_any_heap_aggregate()
{
    any a = make_any<tests::Aggregate>(5, 6.5);

    const tests::Aggregate& ag = a.get_ref<tests::Aggregate>();
    EXPECT_EQ(ag.m_a, 5);
    EXPECT_EQ(ag.m_b, 6.5);

    return true;
}

static bool
restd_any_make_any_heap_vector_initializer_list()
{
    any a = make_any<std::vector<int> >({10, 20, 30});

    std::vector<int>& v = a.get_ref<std::vector<int> >();
    EXPECT_EQ(v.size(), static_cast<std::size_t>(3));
    EXPECT_EQ(v[0], 10);
    EXPECT_EQ(v[1], 20);
    EXPECT_EQ(v[2], 30);

    return true;
}

static bool
restd_any_make_any_heap_no_unnecessary_copies()
{
    tests::Counted::reset_counts();

    {
        any a = make_any<tests::Counted>(99);
        EXPECT_TRUE(tests::Counted::alive() > 0);
        // emplace construction should keep alive count low
    }

    EXPECT_EQ(tests::Counted::alive(), 0);

    return true;
}
#endif  // RE_STD_HAS_HEADER_NEW

// ===========================================================================
// MAKE_ANY - PERFECT FORWARDING
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW
namespace
{

struct CountForward
{
    int m_lvalue_ctor;
    int m_rvalue_ctor;

    CountForward(const std::string& _s)
        : m_lvalue_ctor(1),
          m_rvalue_ctor(0)
    {
        (void)_s;
    }

    CountForward(std::string&& _s)
        : m_lvalue_ctor(0),
          m_rvalue_ctor(1)
    {
        (void)_s;
    }
};

}  // namespace

static bool
restd_any_make_any_forwards_rvalue_correctly()
{
    any a = re_std::make_any<CountForward>(std::string("rvalue"));

    const CountForward& cf = a.get_ref<CountForward>();
    EXPECT_EQ(cf.m_rvalue_ctor, 1);
    EXPECT_EQ(cf.m_lvalue_ctor, 0);

    return true;
}

static bool
restd_any_make_any_forwards_lvalue_correctly()
{
    std::string s("lvalue");
    any         a = re_std::make_any<CountForward>(s);

    const CountForward& cf = a.get_ref<CountForward>();
    EXPECT_EQ(cf.m_lvalue_ctor, 1);
    EXPECT_EQ(cf.m_rvalue_ctor, 0);

    return true;
}
#endif

#else  // no variadic templates

// Suite placeholder so the runner reports "0 tests in suite make_any"
// instead of "no such suite".
static bool
restd_any_make_any_unavailable_on_cpp98()
{
    EXPECT_TRUE(true);

    return true;
}

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// restd_any_make_any_rows
//   constant: the block's rows, under the conditions their tests are;
// the last, which names no test, ends them.
static const struct dj_test_case_spec restd_any_make_any_rows[] =
{
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES)
    { "sbo_int",
      "sbo int",
      &restd_any_make_any_sbo_int },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES)
    { "sbo_double",
      "sbo double",
      &restd_any_make_any_sbo_double },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES)
    { "sbo_pointer",
      "sbo pointer",
      &restd_any_make_any_sbo_pointer },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "heap_string_default",
      "heap string default",
      &restd_any_make_any_heap_string_default },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "heap_string_from_literal",
      "heap string from literal",
      &restd_any_make_any_heap_string_from_literal },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "heap_string_with_args",
      "heap string with args",
      &restd_any_make_any_heap_string_with_args },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "heap_aggregate",
      "heap aggregate",
      &restd_any_make_any_heap_aggregate },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "heap_vector_initializer_list",
      "heap vector initializer list",
      &restd_any_make_any_heap_vector_initializer_list },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "heap_no_unnecessary_copies",
      "heap no unnecessary copies",
      &restd_any_make_any_heap_no_unnecessary_copies },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "forwards_rvalue_correctly",
      "forwards rvalue correctly",
      &restd_any_make_any_forwards_rvalue_correctly },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "forwards_lvalue_correctly",
      "forwards lvalue correctly",
      &restd_any_make_any_forwards_lvalue_correctly },
#endif
#if (!(RE_STD_LANG_HAS_VARIADIC_TEMPLATES))
    { "unavailable_on_cpp98",
      "unavailable on cpp98",
      &restd_any_make_any_unavailable_on_cpp98 },
#endif
    { NULL, NULL, NULL }
};

/*
restd_any_make_any_block
  The block of the make_any tests, as many as this build compiles.
*/
struct dj_test_block_spec
restd_any_make_any_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "make_any";
    block.descriptor = "make_any, for small-buffer and heap types";
    block.tests      = restd_any_make_any_rows;
    block.count      = (sizeof(restd_any_make_any_rows) /
                        sizeof(restd_any_make_any_rows[0])) - 1;

    return block;
}
