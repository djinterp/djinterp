/*******************************************************************************
* djinterp [re_std]                                          test_std_compat.cpp
*
* re_std::any vs std::any compatibility tests:
*   For every operation, verify that re_std::any and std::any behave
* identically given the same inputs.  These tests run only on
* C++17+ where <any> is available.
*
* COVERAGE
* --------
*   - construction parity
*   - has_value parity
*   - reset parity
*   - swap parity
*   - emplace parity
*   - any_cast parity (pointer + reference overloads)
*   - bad_any_cast vs std::bad_any_cast (parallel throwing behaviour)
*   - copy / move semantics parity
*
*
* requires:  C++20
* path:      /tests/re_std/cpp/any/test_std_compat.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <string>
// djinterp
#include "restd_any_tests.hpp"

#if RESTD_ANY_TESTS_HAS_STD_ANY

// std
#include <vector>


using re_std::any;
namespace tests = restd_any_tests;

// ===========================================================================
// CONSTRUCTION PARITY
// ===========================================================================

static bool
restd_any_std_compat_default_construct_parity()
{
    any      r;
    std::any s;

    EXPECT_EQ(r.has_value(), s.has_value());
    EXPECT_FALSE(r.has_value());

    return true;
}

static bool
restd_any_std_compat_int_construct_parity()
{
    any      r(42);
    std::any s(42);

    EXPECT_EQ(r.has_value(), s.has_value());
    EXPECT_EQ(re_std::any_cast<int>(r),
              std::any_cast<int>(s));

    return true;
}

static bool
restd_any_std_compat_string_construct_parity()
{
    std::string val("hello");
    any         r(val);
    std::any    s(val);

    EXPECT_EQ(r.has_value(), s.has_value());
    EXPECT_EQ(re_std::any_cast<std::string>(r),
              std::any_cast<std::string>(s));

    return true;
}

static bool
restd_any_std_compat_pointer_construct_parity()
{
    int x = 99;
    any      r(&x);
    std::any s(&x);

    EXPECT_EQ(re_std::any_cast<int*>(r),
              std::any_cast<int*>(s));

    return true;
}

// ===========================================================================
// COPY / MOVE PARITY
// ===========================================================================

static bool
restd_any_std_compat_copy_construct_parity()
{
    any      r1(42);
    std::any s1(42);

    any      r2(r1);
    std::any s2(s1);

    EXPECT_EQ(re_std::any_cast<int>(r1), std::any_cast<int>(s1));
    EXPECT_EQ(re_std::any_cast<int>(r2), std::any_cast<int>(s2));

    // both originals retained
    EXPECT_TRUE(r1.has_value());
    EXPECT_TRUE(s1.has_value());

    return true;
}

static bool
restd_any_std_compat_move_construct_parity()
{
    any      r1(std::string("moved"));
    std::any s1(std::string("moved"));

    any      r2(std::move(r1));
    std::any s2(std::move(s1));

    // a moved-from any is valid but its state unspecified ([any.cons]), so
    // r1 and s1 are not compared: Microsoft's std::any and re_std's differ
    EXPECT_TRUE(r2.has_value());
    EXPECT_TRUE(s2.has_value());

    return true;
}

static bool
restd_any_std_compat_copy_assign_parity()
{
    any      r1(7);
    std::any s1(7);
    any      r2;
    std::any s2;

    r2 = r1;
    s2 = s1;

    EXPECT_EQ(re_std::any_cast<int>(r2), std::any_cast<int>(s2));

    return true;
}

// ===========================================================================
// RESET PARITY
// ===========================================================================

static bool
restd_any_std_compat_reset_parity()
{
    any      r(1);
    std::any s(1);

    r.reset();
    s.reset();

    EXPECT_EQ(r.has_value(), s.has_value());
    EXPECT_FALSE(r.has_value());

    return true;
}

// ===========================================================================
// SWAP PARITY
// ===========================================================================

static bool
restd_any_std_compat_member_swap_parity()
{
    any      r1(1);
    any      r2(2);
    std::any s1(1);
    std::any s2(2);

    r1.swap(r2);
    s1.swap(s2);

    EXPECT_EQ(re_std::any_cast<int>(r1), std::any_cast<int>(s1));
    EXPECT_EQ(re_std::any_cast<int>(r2), std::any_cast<int>(s2));

    return true;
}

static bool
restd_any_std_compat_free_swap_parity()
{
    any      r1(std::string("a"));
    any      r2(std::string("b"));
    std::any s1(std::string("a"));
    std::any s2(std::string("b"));

    re_std::swap(r1, r2);
    std::swap(s1, s2);

    EXPECT_EQ(re_std::any_cast<std::string>(r1),
              std::any_cast<std::string>(s1));
    EXPECT_EQ(re_std::any_cast<std::string>(r2),
              std::any_cast<std::string>(s2));

    return true;
}

// ===========================================================================
// EMPLACE PARITY
// ===========================================================================

static bool
restd_any_std_compat_emplace_sbo_parity()
{
    any      r;
    std::any s;

    r.emplace<int>(99);
    s.emplace<int>(99);

    EXPECT_EQ(re_std::any_cast<int>(r), std::any_cast<int>(s));

    return true;
}

static bool
restd_any_std_compat_emplace_heap_parity()
{
    any      r;
    std::any s;

    r.emplace<std::string>(5u, 'q');
    s.emplace<std::string>(5u, 'q');

    EXPECT_EQ(re_std::any_cast<std::string>(r),
              std::any_cast<std::string>(s));

    return true;
}

static bool
restd_any_std_compat_emplace_initializer_list_parity()
{
    any      r;
    std::any s;

    r.emplace<std::vector<int>>({1, 2, 3});
    s.emplace<std::vector<int>>({1, 2, 3});

    const auto& rv = r.get_ref<std::vector<int>>();
    const auto& sv = std::any_cast<const std::vector<int>&>(s);

    EXPECT_EQ(rv.size(), sv.size());
    for (std::size_t i = 0; i < rv.size(); ++i)
    {
        EXPECT_EQ(rv[i], sv[i]);
    }

    return true;
}

// ===========================================================================
// ANY_CAST PARITY - POINTER OVERLOADS
// ===========================================================================

static bool
restd_any_std_compat_any_cast_pointer_match_parity()
{
    any      r(std::string("x"));
    std::any s(std::string("x"));

    auto* rp = re_std::any_cast<std::string>(&r);
    auto* sp = std::any_cast<std::string>(&s);

    EXPECT_TRUE(rp != nullptr);
    EXPECT_TRUE(sp != nullptr);
    EXPECT_EQ(*rp, *sp);

    return true;
}

static bool
restd_any_std_compat_any_cast_pointer_mismatch_parity()
{
    any      r(std::string("x"));
    std::any s(std::string("x"));

    // re_std refuses a pointer to a type it keeps in its small buffer, such
    // as int, at compile time; std gives null. Both give null for another
    // heap type.
    auto* rp = re_std::any_cast<tests::LargeType>(&r);
    auto* sp = std::any_cast<tests::LargeType>(&s);

    EXPECT_EQ(rp, static_cast<tests::LargeType*>(nullptr));
    EXPECT_EQ(sp, static_cast<tests::LargeType*>(nullptr));

    return true;
}

// ===========================================================================
// ANY_CAST PARITY - REFERENCE OVERLOADS / EXCEPTIONS
// ===========================================================================

static bool
restd_any_std_compat_any_cast_ref_match_parity()
{
    any      r(42);
    std::any s(42);

    int rv = re_std::any_cast<int>(static_cast<const any&>(r));
    int sv = std::any_cast<int>(static_cast<const std::any&>(s));

    EXPECT_EQ(rv, sv);

    return true;
}

// The two throwing casts need exceptions.
#if RE_STD_HAS_EXCEPTIONS
static bool
restd_any_std_compat_any_cast_ref_mismatch_throws_parity()
{
    any      r(42);
    std::any s(42);

    // both should throw their respective bad_*_cast
    bool r_threw = false;
    bool s_threw = false;

    try
    {
        (void)re_std::any_cast<double>(static_cast<const any&>(r));
    }
    catch (const re_std::bad_any_cast&)
    {
        r_threw = true;
    }

    try
    {
        (void)std::any_cast<double>(static_cast<const std::any&>(s));
    }
    catch (const std::bad_any_cast&)
    {
        s_threw = true;
    }

    EXPECT_TRUE(r_threw);
    EXPECT_TRUE(s_threw);
    EXPECT_EQ(r_threw, s_threw);

    return true;
}

static bool
restd_any_std_compat_any_cast_empty_throws_parity()
{
    any      r;
    std::any s;

    bool r_threw = false;
    bool s_threw = false;

    try { (void)re_std::any_cast<int>(static_cast<const any&>(r)); }
    catch (const re_std::bad_any_cast&) { r_threw = true; }

    try { (void)std::any_cast<int>(static_cast<const std::any&>(s)); }
    catch (const std::bad_any_cast&) { s_threw = true; }

    EXPECT_TRUE(r_threw);
    EXPECT_TRUE(s_threw);

    return true;
}
#endif  // RE_STD_HAS_EXCEPTIONS

// ===========================================================================
// MAKE_ANY PARITY
// ===========================================================================

static bool
restd_any_std_compat_make_any_int_parity()
{
    any      r = re_std::make_any<int>(7);
    std::any s = std::make_any<int>(7);

    EXPECT_EQ(re_std::any_cast<int>(r), std::any_cast<int>(s));

    return true;
}

static bool
restd_any_std_compat_make_any_string_parity()
{
    any      r = re_std::make_any<std::string>("forwarded");
    std::any s = std::make_any<std::string>("forwarded");

    EXPECT_EQ(re_std::any_cast<std::string>(r),
              std::any_cast<std::string>(s));

    return true;
}

static bool
restd_any_std_compat_make_any_args_parity()
{
    any      r = re_std::make_any<std::string>(3u, 'z');
    std::any s = std::make_any<std::string>(3u, 'z');

    EXPECT_EQ(re_std::any_cast<std::string>(r),
              std::any_cast<std::string>(s));

    return true;
}

// ===========================================================================
// LIFETIME PARITY
// ===========================================================================

static bool
restd_any_std_compat_destruction_parity_no_leaks()
{
    tests::Counted::reset_counts();
    int restd_alive_at_scope_end = -1;

    {
        any      r(tests::Counted(1));
        std::any s(tests::Counted(2));
        (void)r;
        (void)s;
    }

    restd_alive_at_scope_end = tests::Counted::alive();

    EXPECT_EQ(restd_alive_at_scope_end, 0);

    return true;
}

#else  // !RESTD_ANY_TESTS_HAS_STD_ANY

#include "restd_any_tests.hpp"

// std::any unavailable - emit a single placeholder test
static bool
restd_any_std_compat_std_any_unavailable()
{
    EXPECT_TRUE(true);

    return true;
}

#endif  // RESTD_ANY_TESTS_HAS_STD_ANY

// restd_any_std_compat_rows
//   constant: the block's rows, under the conditions their tests are;
// the last, which names no test, ends them.
static const struct dj_test_case_spec restd_any_std_compat_rows[] =
{
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "default_construct_parity",
      "default construct parity",
      &restd_any_std_compat_default_construct_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "int_construct_parity",
      "int construct parity",
      &restd_any_std_compat_int_construct_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "string_construct_parity",
      "string construct parity",
      &restd_any_std_compat_string_construct_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "pointer_construct_parity",
      "pointer construct parity",
      &restd_any_std_compat_pointer_construct_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "copy_construct_parity",
      "copy construct parity",
      &restd_any_std_compat_copy_construct_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "move_construct_parity",
      "move construct parity",
      &restd_any_std_compat_move_construct_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "copy_assign_parity",
      "copy assign parity",
      &restd_any_std_compat_copy_assign_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "reset_parity",
      "reset parity",
      &restd_any_std_compat_reset_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "member_swap_parity",
      "member swap parity",
      &restd_any_std_compat_member_swap_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "free_swap_parity",
      "free swap parity",
      &restd_any_std_compat_free_swap_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "emplace_sbo_parity",
      "emplace sbo parity",
      &restd_any_std_compat_emplace_sbo_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "emplace_heap_parity",
      "emplace heap parity",
      &restd_any_std_compat_emplace_heap_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "emplace_initializer_list_parity",
      "emplace initializer list parity",
      &restd_any_std_compat_emplace_initializer_list_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "any_cast_pointer_match_parity",
      "any cast pointer match parity",
      &restd_any_std_compat_any_cast_pointer_match_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "any_cast_pointer_mismatch_parity",
      "any cast pointer mismatch parity",
      &restd_any_std_compat_any_cast_pointer_mismatch_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "any_cast_ref_match_parity",
      "any cast ref match parity",
      &restd_any_std_compat_any_cast_ref_match_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY) && (RE_STD_HAS_EXCEPTIONS)
    { "any_cast_ref_mismatch_throws_parity",
      "any cast ref mismatch throws parity",
      &restd_any_std_compat_any_cast_ref_mismatch_throws_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY) && (RE_STD_HAS_EXCEPTIONS)
    { "any_cast_empty_throws_parity",
      "any cast empty throws parity",
      &restd_any_std_compat_any_cast_empty_throws_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "make_any_int_parity",
      "make any int parity",
      &restd_any_std_compat_make_any_int_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "make_any_string_parity",
      "make any string parity",
      &restd_any_std_compat_make_any_string_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "make_any_args_parity",
      "make any args parity",
      &restd_any_std_compat_make_any_args_parity },
#endif
#if (RESTD_ANY_TESTS_HAS_STD_ANY)
    { "destruction_parity_no_leaks",
      "destruction parity no leaks",
      &restd_any_std_compat_destruction_parity_no_leaks },
#endif
#if (!(RESTD_ANY_TESTS_HAS_STD_ANY))
    { "std_any_unavailable",
      "std any unavailable",
      &restd_any_std_compat_std_any_unavailable },
#endif
    { NULL, NULL, NULL }
};

/*
restd_any_std_compat_block
  The block of the std_compat tests, as many as this build compiles.
*/
struct dj_test_block_spec
restd_any_std_compat_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "std_compat";
    block.descriptor = "parity with std::any, where the library has it";
    block.tests      = restd_any_std_compat_rows;
    block.count      = (sizeof(restd_any_std_compat_rows) /
                        sizeof(restd_any_std_compat_rows[0])) - 1;

    return block;
}
