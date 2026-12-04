/*******************************************************************************
* djinterp [re_std]                                           test_observers.cpp
*
* re_std::any observer tests:
*   has_value(), category(), type(), holds<T>(), is_sbo(),
* operator bool / safe-bool.
*
*
* path:      /tests/re_std/cpp/any/test_observers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.03
*******************************************************************************/

// std
#include <string>
// djinterp
#include "restd_any_tests.hpp"

// long long, as re_std::any keeps it: quiet under -pedantic at C++98
RE_STD_LONG_LONG_DIAG_PUSH


using re_std::any;
using re_std::DAnyCategory;
namespace tests = restd_any_tests;


// ===========================================================================
// HAS_VALUE
// ===========================================================================

static bool
restd_any_observers_has_value_empty()
{
    any a;
    EXPECT_FALSE(a.has_value());

    return true;
}


static bool
restd_any_observers_has_value_after_construct()
{
    any a(42);
    EXPECT_TRUE(a.has_value());

    return true;
}


static bool
restd_any_observers_has_value_after_reset()
{
    any a(42);
    a.reset();
    EXPECT_FALSE(a.has_value());

    return true;
}


// ===========================================================================
// OPERATOR BOOL / SAFE-BOOL
// ===========================================================================

static bool
restd_any_observers_bool_true_when_populated()
{
    any a(1);
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    EXPECT_TRUE(static_cast<bool>(a));
#else
    EXPECT_TRUE(a);
#endif

    return true;
}


static bool
restd_any_observers_bool_false_when_empty()
{
    any a;
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    EXPECT_FALSE(static_cast<bool>(a));
#else
    EXPECT_FALSE(a);
#endif

    return true;
}


// safe-bool should not permit implicit conversion to int.  We can't
// negative-test this at runtime, but a smoke test of usage in an
// if-statement context still has value.
static bool
restd_any_observers_bool_works_in_conditional()
{
    any a(7);

    int hit = 0;
    if (a)
    {
        hit = 1;
    }

    EXPECT_EQ(hit, 1);

    return true;
}


// ===========================================================================
// CATEGORY
// ===========================================================================

static bool
restd_any_observers_category_empty()
{
    any a;
    EXPECT_EQ(a.category(), DAnyCategory::cat_empty);

    return true;
}


static bool
restd_any_observers_category_bool()
{
    any a(true);
    EXPECT_EQ(a.category(), DAnyCategory::cat_bool);

    return true;
}


static bool
restd_any_observers_category_signed()
{
    any a(-1);
    EXPECT_EQ(a.category(), DAnyCategory::cat_signed);

    return true;
}


static bool
restd_any_observers_category_unsigned()
{
    any a(7u);
    EXPECT_EQ(a.category(), DAnyCategory::cat_unsigned);

    return true;
}


static bool
restd_any_observers_category_floating()
{
    any a(1.5);
    EXPECT_EQ(a.category(), DAnyCategory::cat_floating);

    return true;
}


static bool
restd_any_observers_category_pointer()
{
    int x;
    any a(&x);
    EXPECT_EQ(a.category(), DAnyCategory::cat_pointer);

    return true;
}


static bool
restd_any_observers_category_cpointer()
{
    const int  x = 0;
    const int* p = &x;
    any        a(p);
    EXPECT_EQ(a.category(), DAnyCategory::cat_cpointer);

    return true;
}


#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_observers_category_heap()
{
    any a(std::string("heap"));
    EXPECT_EQ(a.category(), DAnyCategory::cat_heap);

    return true;
}
#endif


// ===========================================================================
// TYPE
// ===========================================================================

static bool
restd_any_observers_type_empty_is_null()
{
    any a;
    EXPECT_EQ(a.type(), static_cast<re_std::any_type_id>(0));

    return true;
}


static bool
restd_any_observers_type_distinct_per_type()
{
    any ai(1);
    any al(1L);
    any af(1.0f);
    any ad(1.0);

    EXPECT_NE(ai.type(), al.type());
    EXPECT_NE(ai.type(), af.type());
    EXPECT_NE(ai.type(), ad.type());
    EXPECT_NE(af.type(), ad.type());

    return true;
}


static bool
restd_any_observers_type_stable_across_copy()
{
    any a(42);
    any b(a);

    EXPECT_EQ(a.type(), b.type());

    return true;
}


// ===========================================================================
// HOLDS<T>
// ===========================================================================

static bool
restd_any_observers_holds_correct_for_each_integral()
{
    any ai(int(1));
    any al(long(1));
#if RE_STD_HAS_LONG_LONG
    any all(static_cast<long long>(1));
#endif
    any au(static_cast<unsigned int>(1));

    EXPECT_TRUE(ai.holds<int>());
    EXPECT_FALSE(ai.holds<long>());
    EXPECT_FALSE(ai.holds<unsigned int>());

    EXPECT_TRUE(al.holds<long>());
    EXPECT_FALSE(al.holds<int>());

#if RE_STD_HAS_LONG_LONG
    EXPECT_TRUE(all.holds<long long>());
    EXPECT_FALSE(all.holds<long>());
#endif

    EXPECT_TRUE(au.holds<unsigned int>());
    EXPECT_FALSE(au.holds<int>());

    return true;
}


static bool
restd_any_observers_holds_correct_for_each_float()
{
    any af(1.0f);
    any ad(1.0);

    EXPECT_TRUE(af.holds<float>());
    EXPECT_FALSE(af.holds<double>());
    EXPECT_TRUE(ad.holds<double>());
    EXPECT_FALSE(ad.holds<float>());

    return true;
}


static bool
restd_any_observers_holds_pointer_vs_const_pointer()
{
    int        x = 0;
    int*       p = &x;
    const int* q = &x;

    any a(p);
    any b(q);

    EXPECT_TRUE(a.holds<int*>());
    EXPECT_FALSE(a.holds<const int*>());
    EXPECT_TRUE(b.holds<const int*>());
    EXPECT_FALSE(b.holds<int*>());

    return true;
}


static bool
restd_any_observers_holds_negative_on_empty()
{
    any a;

    EXPECT_FALSE(a.holds<int>());
    EXPECT_FALSE(a.holds<double>());
    EXPECT_FALSE(a.holds<std::string>());

    return true;
}


// ===========================================================================
// IS_SBO
// ===========================================================================

static bool
restd_any_observers_is_sbo_for_primitives()
{
    EXPECT_TRUE(any(true).is_sbo());
    EXPECT_TRUE(any(1).is_sbo());
    EXPECT_TRUE(any(1u).is_sbo());
    EXPECT_TRUE(any(1.0).is_sbo());

    int x;
    EXPECT_TRUE(any(&x).is_sbo());

    return true;
}


#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_observers_is_sbo_false_for_heap()
{
    any a(std::string("heap"));
    EXPECT_FALSE(a.is_sbo());

    return true;
}
#endif


static bool
restd_any_observers_is_sbo_false_for_empty()
{
    any a;
    EXPECT_FALSE(a.is_sbo());

    return true;
}


// ===========================================================================
// OBSERVERS NOEXCEPT (compile-time check)
// ===========================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
static bool
restd_any_observers_observers_are_noexcept()
{
    any a(1);

    static_assert(noexcept(a.has_value()), "has_value must be noexcept");
    static_assert(noexcept(a.category()),  "category must be noexcept");
    static_assert(noexcept(a.type()),      "type must be noexcept");
    static_assert(noexcept(a.holds<int>()), "holds must be noexcept");
    static_assert(noexcept(a.is_sbo()),    "is_sbo must be noexcept");

    EXPECT_TRUE(true);  // reaches here only if static_asserts pass

    return true;
}
#endif


// restd_any_observers_rows
//   constant: the block's rows, under the conditions their tests are;
// the last, which names no test, ends them.
static const struct dj_test_case_spec restd_any_observers_rows[] =
{
    { "has_value_empty",
      "has value empty",
      &restd_any_observers_has_value_empty },
    { "has_value_after_construct",
      "has value after construct",
      &restd_any_observers_has_value_after_construct },
    { "has_value_after_reset",
      "has value after reset",
      &restd_any_observers_has_value_after_reset },
    { "bool_true_when_populated",
      "bool true when populated",
      &restd_any_observers_bool_true_when_populated },
    { "bool_false_when_empty",
      "bool false when empty",
      &restd_any_observers_bool_false_when_empty },
    { "bool_works_in_conditional",
      "bool works in conditional",
      &restd_any_observers_bool_works_in_conditional },
    { "category_empty",
      "category empty",
      &restd_any_observers_category_empty },
    { "category_bool",
      "category bool",
      &restd_any_observers_category_bool },
    { "category_signed",
      "category signed",
      &restd_any_observers_category_signed },
    { "category_unsigned",
      "category unsigned",
      &restd_any_observers_category_unsigned },
    { "category_floating",
      "category floating",
      &restd_any_observers_category_floating },
    { "category_pointer",
      "category pointer",
      &restd_any_observers_category_pointer },
    { "category_cpointer",
      "category cpointer",
      &restd_any_observers_category_cpointer },
#if (RE_STD_HAS_HEADER_NEW)
    { "category_heap",
      "category heap",
      &restd_any_observers_category_heap },
#endif
    { "type_empty_is_null",
      "type empty is null",
      &restd_any_observers_type_empty_is_null },
    { "type_distinct_per_type",
      "type distinct per type",
      &restd_any_observers_type_distinct_per_type },
    { "type_stable_across_copy",
      "type stable across copy",
      &restd_any_observers_type_stable_across_copy },
    { "holds_correct_for_each_integral",
      "holds correct for each integral",
      &restd_any_observers_holds_correct_for_each_integral },
    { "holds_correct_for_each_float",
      "holds correct for each float",
      &restd_any_observers_holds_correct_for_each_float },
    { "holds_pointer_vs_const_pointer",
      "holds pointer vs const pointer",
      &restd_any_observers_holds_pointer_vs_const_pointer },
    { "holds_negative_on_empty",
      "holds negative on empty",
      &restd_any_observers_holds_negative_on_empty },
    { "is_sbo_for_primitives",
      "is sbo for primitives",
      &restd_any_observers_is_sbo_for_primitives },
#if (RE_STD_HAS_HEADER_NEW)
    { "is_sbo_false_for_heap",
      "is sbo false for heap",
      &restd_any_observers_is_sbo_false_for_heap },
#endif
    { "is_sbo_false_for_empty",
      "is sbo false for empty",
      &restd_any_observers_is_sbo_false_for_empty },
#if (RE_STD_LANG_IS_CPP11_OR_HIGHER)
    { "observers_are_noexcept",
      "observers are noexcept",
      &restd_any_observers_observers_are_noexcept },
#endif
    { NULL, NULL, NULL }
};

/*
restd_any_observers_block
  The block of the observers tests, as many as this build compiles.
*/
struct dj_test_block_spec
restd_any_observers_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "observers";
    block.descriptor = "has_value, type, holds, and their const forms";
    block.tests      = restd_any_observers_rows;
    block.count      = (sizeof(restd_any_observers_rows) /
                        sizeof(restd_any_observers_rows[0])) - 1;

    return block;
}

RE_STD_LONG_LONG_DIAG_POP
