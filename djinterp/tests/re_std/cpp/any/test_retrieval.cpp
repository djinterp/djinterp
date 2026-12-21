/*******************************************************************************
* djinterp [re_std]                                           test_retrieval.cpp
*
* re_std::any retrieval tests:
*   get<T>() (by-value retrieval, all SBO categories + heap)
*   get_ref<T>() (heap-only reference retrieval)
*
*
* requires:  C++20
* path:      /tests/re_std/cpp/any/test_retrieval.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <string>
// djinterp
#include "restd_any_tests.hpp"


using re_std::any;
namespace tests = restd_any_tests;

// ===========================================================================
// GET<T> - SBO PATH
// ===========================================================================

static bool
restd_any_retrieval_get_bool_roundtrip()
{
    any a(true);
    EXPECT_EQ(a.get<bool>(), true);

    any b(false);
    EXPECT_EQ(b.get<bool>(), false);

    return true;
}

static bool
restd_any_retrieval_get_signed_full_range()
{
    EXPECT_EQ(any(-128).get<int>(), -128);
    EXPECT_EQ(any(127).get<int>(), 127);
    EXPECT_EQ(any(0).get<int>(),    0);

    return true;
}

static bool
restd_any_retrieval_get_unsigned_full_range()
{
    EXPECT_EQ(any(0u).get<unsigned int>(),   0u);
    EXPECT_EQ(any(1u).get<unsigned int>(),   1u);
    EXPECT_EQ(any(4294967295U).get<unsigned int>(), 4294967295U);

    return true;
}

static bool
restd_any_retrieval_get_floating_double()
{
    any a(3.14159);
    double v = a.get<double>();
    EXPECT_TRUE( (v > 3.14) && (v < 3.15) );

    return true;
}

static bool
restd_any_retrieval_get_floating_float()
{
    any a(2.5f);
    float v = a.get<float>();
    EXPECT_EQ(v, 2.5f);

    return true;
}

static bool
restd_any_retrieval_get_pointer_identity()
{
    int  x = 42;
    int* p = &x;
    any  a(p);

    int* recovered = a.get<int*>();
    EXPECT_EQ(recovered, p);
    EXPECT_EQ(*recovered, 42);

    return true;
}

static bool
restd_any_retrieval_get_const_pointer_identity()
{
    int        x  = 42;
    const int* cp = &x;
    any        a(cp);

    const int* recovered = a.get<const int*>();
    EXPECT_EQ(recovered, cp);
    EXPECT_EQ(*recovered, 42);

    return true;
}

// ===========================================================================
// GET<T> - HEAP PATH
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_retrieval_get_heap_string()
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    any a(std::string("hello"));
    const std::string& s = a.get<std::string>();
    EXPECT_EQ(s, std::string("hello"));
#else
    any a(std::string("hello"));
    std::string s = a.get<std::string>();
    EXPECT_EQ(s, std::string("hello"));
#endif

    return true;
}

static bool
restd_any_retrieval_get_heap_aggregate()
{
    tests::Aggregate orig(11, 22.5);
    any              a(orig);

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    const tests::Aggregate& got = a.get<tests::Aggregate>();
#else
    tests::Aggregate got = a.get<tests::Aggregate>();
#endif

    EXPECT_TRUE(got == orig);

    return true;
}

static bool
restd_any_retrieval_get_heap_largetype()
{
    tests::LargeType lt(123);
    any              a(lt);

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    const tests::LargeType& got = a.get<tests::LargeType>();
#else
    tests::LargeType got = a.get<tests::LargeType>();
#endif

    EXPECT_TRUE(got == lt);

    return true;
}
#endif

// ===========================================================================
// GET_REF<T> - HEAP-ONLY
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_retrieval_get_ref_mutates_underlying()
{
    any a(std::string("before"));

    std::string& ref = a.get_ref<std::string>();
    EXPECT_EQ(ref, std::string("before"));

    ref = "after";
    EXPECT_EQ(a.get_ref<std::string>(), std::string("after"));

    return true;
}

static bool
restd_any_retrieval_get_ref_const_overload()
{
    any         a(std::string("immutable"));
    const any&  ca = a;

    const std::string& ref = ca.get_ref<std::string>();
    EXPECT_EQ(ref, std::string("immutable"));

    return true;
}

static bool
restd_any_retrieval_get_ref_independent_per_any()
{
    any a(std::string("apple"));
    any b(std::string("banana"));

    EXPECT_NE(&a.get_ref<std::string>(), &b.get_ref<std::string>());

    return true;
}
#endif

// ===========================================================================
// TYPE COERCION (NEGATIVE - get<T> WITH WRONG T IS UNDEFINED)
// ===========================================================================
// We don't test wrong-type get<T>() directly because it's undefined.
// Use any_cast for checked retrieval; tested in test_any_cast.cpp.

// ===========================================================================
// CHAINED RETRIEVAL
// ===========================================================================

static bool
restd_any_retrieval_get_multiple_times()
{
    any a(99);
    EXPECT_EQ(a.get<int>(), 99);
    EXPECT_EQ(a.get<int>(), 99);
    EXPECT_EQ(a.get<int>(), 99);

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_retrieval_get_ref_then_mutate_then_get()
{
    any a(std::string("v1"));

    a.get_ref<std::string>() += "-v2";
    a.get_ref<std::string>() += "-v3";

    EXPECT_EQ(a.get_ref<std::string>(), std::string("v1-v2-v3"));

    return true;
}
#endif

// restd_any_retrieval_rows
//   constant: the block's rows, under the conditions their tests are;
// the last, which names no test, ends them.
static const struct dj_test_case_spec restd_any_retrieval_rows[] =
{
    { "get_bool_roundtrip",
      "get bool roundtrip",
      &restd_any_retrieval_get_bool_roundtrip },
    { "get_signed_full_range",
      "get signed full range",
      &restd_any_retrieval_get_signed_full_range },
    { "get_unsigned_full_range",
      "get unsigned full range",
      &restd_any_retrieval_get_unsigned_full_range },
    { "get_floating_double",
      "get floating double",
      &restd_any_retrieval_get_floating_double },
    { "get_floating_float",
      "get floating float",
      &restd_any_retrieval_get_floating_float },
    { "get_pointer_identity",
      "get pointer identity",
      &restd_any_retrieval_get_pointer_identity },
    { "get_const_pointer_identity",
      "get const pointer identity",
      &restd_any_retrieval_get_const_pointer_identity },
#if (RE_STD_HAS_HEADER_NEW)
    { "get_heap_string",
      "get heap string",
      &restd_any_retrieval_get_heap_string },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "get_heap_aggregate",
      "get heap aggregate",
      &restd_any_retrieval_get_heap_aggregate },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "get_heap_largetype",
      "get heap largetype",
      &restd_any_retrieval_get_heap_largetype },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "get_ref_mutates_underlying",
      "get ref mutates underlying",
      &restd_any_retrieval_get_ref_mutates_underlying },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "get_ref_const_overload",
      "get ref const overload",
      &restd_any_retrieval_get_ref_const_overload },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "get_ref_independent_per_any",
      "get ref independent per any",
      &restd_any_retrieval_get_ref_independent_per_any },
#endif
    { "get_multiple_times",
      "get multiple times",
      &restd_any_retrieval_get_multiple_times },
#if (RE_STD_HAS_HEADER_NEW)
    { "get_ref_then_mutate_then_get",
      "get ref then mutate then get",
      &restd_any_retrieval_get_ref_then_mutate_then_get },
#endif
    { NULL, NULL, NULL }
};

/*
restd_any_retrieval_block
  The block of the retrieval tests, as many as this build compiles.
*/
struct dj_test_block_spec
restd_any_retrieval_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "retrieval";
    block.descriptor = "get and try_get, by reference and by pointer";
    block.tests      = restd_any_retrieval_rows;
    block.count      = (sizeof(restd_any_retrieval_rows) /
                        sizeof(restd_any_retrieval_rows[0])) - 1;

    return block;
}
