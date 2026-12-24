/*******************************************************************************
* djinterp [re_std]                                           test_modifiers.cpp
*
* re_std::any modifier tests:
*   reset(), swap(), emplace<T>(...), copy / move assignment.
*
*
* requires:  C++20
* path:      /tests/re_std/cpp/any/test_modifiers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <exception>  // std::exception
#include <string>
// djinterp
#include "restd_any_tests.hpp"


using re_std::any;
using re_std::DAnyCategory;
namespace tests = restd_any_tests;

// ===========================================================================
// RESET
// ===========================================================================

static bool
restd_any_modifiers_reset_empty_is_noop()
{
    any a;
    a.reset();
    EXPECT_FALSE(a.has_value());

    return true;
}

static bool
restd_any_modifiers_reset_sbo()
{
    any a(42);
    EXPECT_TRUE(a.has_value());

    a.reset();
    EXPECT_FALSE(a.has_value());
    EXPECT_EQ(a.category(), DAnyCategory::cat_empty);
    EXPECT_EQ(a.type(), static_cast<re_std::any_type_id>(0));

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_reset_heap_destroys()
{
    tests::Counted::reset_counts();

    any a(tests::Counted(7));
    EXPECT_TRUE(tests::Counted::alive() > 0);

    a.reset();
    EXPECT_EQ(tests::Counted::alive(), 0);
    EXPECT_FALSE(a.has_value());

    return true;
}

static bool
restd_any_modifiers_reset_then_reuse()
{
    any a(std::string("first"));
    a.reset();
    a = 42;

    EXPECT_TRUE(a.holds<int>());
    EXPECT_EQ(a.get<int>(), 42);

    return true;
}
#endif

// ===========================================================================
// SWAP - MEMBER
// ===========================================================================

static bool
restd_any_modifiers_swap_sbo_sbo()
{
    any a(1);
    any b(2);

    a.swap(b);

    EXPECT_EQ(a.get<int>(), 2);
    EXPECT_EQ(b.get<int>(), 1);

    return true;
}

static bool
restd_any_modifiers_swap_empty_sbo()
{
    any a;
    any b(7);

    a.swap(b);

    EXPECT_TRUE(a.has_value());
    EXPECT_FALSE(b.has_value());
    EXPECT_EQ(a.get<int>(), 7);

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_swap_sbo_heap()
{
    any a(99);
    any b(std::string("text"));

    a.swap(b);

    EXPECT_TRUE(a.holds<std::string>());
    EXPECT_TRUE(b.holds<int>());
    EXPECT_EQ(a.get_ref<std::string>(), std::string("text"));
    EXPECT_EQ(b.get<int>(), 99);

    return true;
}

static bool
restd_any_modifiers_swap_heap_heap()
{
    any a(std::string("alpha"));
    any b(std::string("beta"));

    a.swap(b);

    EXPECT_EQ(a.get_ref<std::string>(), std::string("beta"));
    EXPECT_EQ(b.get_ref<std::string>(), std::string("alpha"));

    return true;
}
#endif

static bool
restd_any_modifiers_swap_self()
{
    any a(42);

    a.swap(a);  // must remain a valid 42

    EXPECT_TRUE(a.has_value());
    EXPECT_EQ(a.get<int>(), 42);

    return true;
}

// ===========================================================================
// SWAP - FREE FUNCTION
// ===========================================================================

static bool
restd_any_modifiers_free_swap()
{
    any a(1);
    any b(2);

    re_std::swap(a, b);

    EXPECT_EQ(a.get<int>(), 2);
    EXPECT_EQ(b.get<int>(), 1);

    return true;
}

// ===========================================================================
// EMPLACE (C++11+ only)
// ===========================================================================

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

static bool
restd_any_modifiers_emplace_sbo_int()
{
    any a;
    a.emplace<int>(123);

    EXPECT_TRUE(a.holds<int>());
    EXPECT_EQ(a.get<int>(), 123);

    return true;
}

static bool
restd_any_modifiers_emplace_sbo_overwrites()
{
    any a(std::string("old"));
    a.emplace<int>(42);

    EXPECT_TRUE(a.holds<int>());
    EXPECT_FALSE(a.holds<std::string>());
    EXPECT_EQ(a.get<int>(), 42);

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_emplace_heap()
{
    any a;
    a.emplace<std::string>("emplaced");

    EXPECT_TRUE(a.holds<std::string>());
    EXPECT_EQ(a.get_ref<std::string>(), std::string("emplaced"));

    return true;
}

static bool
restd_any_modifiers_emplace_heap_with_args()
{
    any a;
    a.emplace<std::string>(5, 'x');  // string(count, char)

    EXPECT_EQ(a.get_ref<std::string>(), std::string("xxxxx"));

    return true;
}

static bool
restd_any_modifiers_emplace_does_not_leak_previous()
{
    tests::Counted::reset_counts();

    any a(tests::Counted(1));
    int alive_before = tests::Counted::alive();
    EXPECT_TRUE(alive_before > 0);

    a.emplace<tests::Counted>(2);

    // previous Counted destroyed; new one alive
    EXPECT_EQ(tests::Counted::alive(), 1);
    EXPECT_EQ(a.get_ref<tests::Counted>().payload(), 2);

    return true;
}

static bool
restd_any_modifiers_emplace_initializer_list()
{
    any a;
    a.emplace<std::string>({'a', 'b', 'c'});

    EXPECT_EQ(a.get_ref<std::string>(), std::string("abc"));

    return true;
}
#endif  // RE_STD_HAS_HEADER_NEW

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// ===========================================================================
// COPY ASSIGNMENT
// ===========================================================================

static bool
restd_any_modifiers_copy_assign_sbo()
{
    any a(1);
    any b;

    b = a;

    EXPECT_TRUE(b.holds<int>());
    EXPECT_EQ(b.get<int>(), 1);
    // source unaffected
    EXPECT_EQ(a.get<int>(), 1);

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_copy_assign_heap_deep_copy()
{
    any a(std::string("source"));
    any b;

    b = a;

    EXPECT_TRUE(b.holds<std::string>());
    EXPECT_EQ(b.get_ref<std::string>(), std::string("source"));

    // independent storage
    b.get_ref<std::string>() = "modified";
    EXPECT_EQ(a.get_ref<std::string>(), std::string("source"));

    return true;
}
#endif

static bool
restd_any_modifiers_copy_assign_overwrites_different_type()
{
    any a(1);     // int
    any b(2.0);   // double

    a = b;

    EXPECT_FALSE(a.holds<int>());
    EXPECT_TRUE(a.holds<double>());
    EXPECT_EQ(a.get<double>(), 2.0);

    return true;
}

static bool
restd_any_modifiers_self_copy_assign_is_safe()
{
    any a(99);

    // by reference, so no compiler warns of the deliberate self-assign
    any& self = a;

    a = self;

    EXPECT_TRUE(a.has_value());
    EXPECT_EQ(a.get<int>(), 99);

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_copy_assign_heap_no_leak()
{
    tests::Counted::reset_counts();

    {
        any a(tests::Counted(1));
        any b(tests::Counted(2));
        b = a;
        // b previously held its own; that one should be destroyed
    }

    EXPECT_EQ(tests::Counted::alive(), 0);

    return true;
}
#endif

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_swap_keeps_address()
{
    any                a(std::string("one"));
    any                b(2);
    const std::string* held = &a.get_ref<std::string>();

    tests::Counted::reset_counts();

    any c = any(tests::Counted(3));
    any d = any(tests::Counted(4));

    const int made = tests::Counted::total_constructed();

    a.swap(b);
    c.swap(d);

    // a heap value stays where it is, and nothing is copied
    EXPECT_TRUE(&b.get_ref<std::string>() == held);
    EXPECT_EQ(a.get<int>(), 2);
    EXPECT_EQ(tests::Counted::total_constructed(), made);
    EXPECT_EQ(c.get_ref<tests::Counted>().payload(), 4);
    EXPECT_EQ(d.get_ref<tests::Counted>().payload(), 3);

    return true;
}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

// DMoved
//   fixture: a value too big for the small buffer that counts its copies and
// its moves.
struct DMoved
{
    static int copies;
    static int moves;

    char text[64];

    DMoved()
        : text()
    {}

    DMoved(const DMoved&)
        : text()
    {
        ++copies;
    }

    DMoved(DMoved&&) RE_STD_NOEXCEPT
        : text()
    {
        ++moves;
    }
};

int DMoved::copies = 0;
int DMoved::moves  = 0;

static bool
restd_any_modifiers_moves_temporaries()
{
    DMoved       value;
    const DMoved fixed;

    DMoved::copies = 0;
    DMoved::moves  = 0;

    any a(DMoved{});
    any b;

    b = DMoved{};
    a = static_cast<DMoved&&>(value);

    EXPECT_EQ(DMoved::copies, 0);
    EXPECT_EQ(DMoved::moves, 3);

    // an lvalue is copied, and so is what is const
    b = value;
    a = static_cast<const DMoved&&>(fixed);

    EXPECT_EQ(DMoved::copies, 2);
    EXPECT_EQ(DMoved::moves, 3);

    return true;
}
#endif

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES
static bool
restd_any_modifiers_copy_assign_throws()
{
    any a(5);
    any b;

    b.emplace<tests::ThrowOnCopy>();

    // the copy fails, and a is as it was ([any.assign])
    EXPECT_THROWS(a = b, std::exception);
    EXPECT_TRUE(a.holds<int>());
    EXPECT_EQ(a.get<int>(), 5);

    return true;
}
#endif
#endif

// ===========================================================================
// MOVE ASSIGNMENT (C++11+)
// ===========================================================================

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

static bool
restd_any_modifiers_move_assign_sbo()
{
    any a(7);
    any b;

    b = static_cast<any&&>(a);

    EXPECT_TRUE(b.holds<int>());
    EXPECT_EQ(b.get<int>(), 7);
    EXPECT_FALSE(a.has_value());

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_move_assign_heap()
{
    any a(std::string("moved"));
    any b;

    b = static_cast<any&&>(a);

    EXPECT_TRUE(b.holds<std::string>());
    EXPECT_EQ(b.get_ref<std::string>(), std::string("moved"));
    EXPECT_FALSE(a.has_value());

    return true;
}

static bool
restd_any_modifiers_move_assign_overwrite_heap()
{
    tests::Counted::reset_counts();

    {
        any a(tests::Counted(1));
        any b(tests::Counted(2));

        b = static_cast<any&&>(a);
        // a is empty, b owns the originally-a Counted, the
        // originally-b Counted is destroyed
    }

    EXPECT_EQ(tests::Counted::alive(), 0);

    return true;
}
#endif

static bool
restd_any_modifiers_self_move_assign_is_safe()
{
    any a(42);

    any& ref = a;
    a = static_cast<any&&>(ref);

    EXPECT_TRUE(a.has_value());

    return true;
}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

// ===========================================================================
// VALUE ASSIGNMENT (implicit via converting constructor + assignment)
// ===========================================================================

static bool
restd_any_modifiers_assign_int_replaces_empty()
{
    any a;
    a = 5;

    EXPECT_TRUE(a.holds<int>());
    EXPECT_EQ(a.get<int>(), 5);

    return true;
}

static bool
restd_any_modifiers_assign_replaces_type()
{
    any a(1);
    a = 2.5;

    EXPECT_TRUE(a.holds<double>());
    EXPECT_FALSE(a.holds<int>());

    return true;
}

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_modifiers_assign_replaces_heap_with_sbo()
{
    any a(std::string("text"));
    a = 99;

    EXPECT_TRUE(a.holds<int>());
    EXPECT_FALSE(a.holds<std::string>());

    return true;
}

static bool
restd_any_modifiers_assign_replaces_sbo_with_heap()
{
    any a(42);
    a = std::string("text");

    EXPECT_TRUE(a.holds<std::string>());
    EXPECT_EQ(a.get_ref<std::string>(), std::string("text"));

    return true;
}
#endif

// restd_any_modifiers_rows
//   constant: the block's rows, under the conditions their tests are;
// the last, which names no test, ends them.
static const struct dj_test_case_spec restd_any_modifiers_rows[] =
{
    { "reset_empty_is_noop",
      "reset empty is noop",
      &restd_any_modifiers_reset_empty_is_noop },
    { "reset_sbo",
      "reset sbo",
      &restd_any_modifiers_reset_sbo },
#if (RE_STD_HAS_HEADER_NEW)
    { "reset_heap_destroys",
      "reset heap destroys",
      &restd_any_modifiers_reset_heap_destroys },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "reset_then_reuse",
      "reset then reuse",
      &restd_any_modifiers_reset_then_reuse },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "swap_keeps_address",
      "swap copies nothing and moves no heap value",
      &restd_any_modifiers_swap_keeps_address },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES) && (RE_STD_HAS_HEADER_NEW)
    { "moves_temporaries",
      "a temporary is moved in, not copied",
      &restd_any_modifiers_moves_temporaries },
    { "copy_assign_throws",
      "a copy that throws leaves the target as it was",
      &restd_any_modifiers_copy_assign_throws },
#endif
    { "swap_sbo_sbo",
      "swap sbo sbo",
      &restd_any_modifiers_swap_sbo_sbo },
    { "swap_empty_sbo",
      "swap empty sbo",
      &restd_any_modifiers_swap_empty_sbo },
#if (RE_STD_HAS_HEADER_NEW)
    { "swap_sbo_heap",
      "swap sbo heap",
      &restd_any_modifiers_swap_sbo_heap },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "swap_heap_heap",
      "swap heap heap",
      &restd_any_modifiers_swap_heap_heap },
#endif
    { "swap_self",
      "swap self",
      &restd_any_modifiers_swap_self },
    { "free_swap",
      "free swap",
      &restd_any_modifiers_free_swap },
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES)
    { "emplace_sbo_int",
      "emplace sbo int",
      &restd_any_modifiers_emplace_sbo_int },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES)
    { "emplace_sbo_overwrites",
      "emplace sbo overwrites",
      &restd_any_modifiers_emplace_sbo_overwrites },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "emplace_heap",
      "emplace heap",
      &restd_any_modifiers_emplace_heap },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "emplace_heap_with_args",
      "emplace heap with args",
      &restd_any_modifiers_emplace_heap_with_args },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "emplace_does_not_leak_previous",
      "emplace does not leak previous",
      &restd_any_modifiers_emplace_does_not_leak_previous },
#endif
#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES) && (RE_STD_HAS_HEADER_NEW)
    { "emplace_initializer_list",
      "emplace initializer list",
      &restd_any_modifiers_emplace_initializer_list },
#endif
    { "copy_assign_sbo",
      "copy assign sbo",
      &restd_any_modifiers_copy_assign_sbo },
#if (RE_STD_HAS_HEADER_NEW)
    { "copy_assign_heap_deep_copy",
      "copy assign heap deep copy",
      &restd_any_modifiers_copy_assign_heap_deep_copy },
#endif
    { "copy_assign_overwrites_different_type",
      "copy assign overwrites different type",
      &restd_any_modifiers_copy_assign_overwrites_different_type },
    { "self_copy_assign_is_safe",
      "self copy assign is safe",
      &restd_any_modifiers_self_copy_assign_is_safe },
#if (RE_STD_HAS_HEADER_NEW)
    { "copy_assign_heap_no_leak",
      "copy assign heap no leak",
      &restd_any_modifiers_copy_assign_heap_no_leak },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES)
    { "move_assign_sbo",
      "move assign sbo",
      &restd_any_modifiers_move_assign_sbo },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES) && (RE_STD_HAS_HEADER_NEW)
    { "move_assign_heap",
      "move assign heap",
      &restd_any_modifiers_move_assign_heap },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES) && (RE_STD_HAS_HEADER_NEW)
    { "move_assign_overwrite_heap",
      "move assign overwrite heap",
      &restd_any_modifiers_move_assign_overwrite_heap },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES)
    { "self_move_assign_is_safe",
      "self move assign is safe",
      &restd_any_modifiers_self_move_assign_is_safe },
#endif
    { "assign_int_replaces_empty",
      "assign int replaces empty",
      &restd_any_modifiers_assign_int_replaces_empty },
    { "assign_replaces_type",
      "assign replaces type",
      &restd_any_modifiers_assign_replaces_type },
#if (RE_STD_HAS_HEADER_NEW)
    { "assign_replaces_heap_with_sbo",
      "assign replaces heap with sbo",
      &restd_any_modifiers_assign_replaces_heap_with_sbo },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "assign_replaces_sbo_with_heap",
      "assign replaces sbo with heap",
      &restd_any_modifiers_assign_replaces_sbo_with_heap },
#endif
    { NULL, NULL, NULL }
};

/*
restd_any_modifiers_block
  The block of the modifiers tests, as many as this build compiles.
*/
struct dj_test_block_spec
restd_any_modifiers_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "modifiers";
    block.descriptor = "emplace, reset, swap and assignment";
    block.tests      = restd_any_modifiers_rows;
    block.count      = (sizeof(restd_any_modifiers_rows) /
                        sizeof(restd_any_modifiers_rows[0])) - 1;

    return block;
}
