/*******************************************************************************
* djinterp [re_std]                                        test_construction.cpp
*
* re_std::any construction tests:
*   Exercises every constructor path on every C++ standard, plus
* the resulting category / type-id observers immediately after
* construction.
*
* Covered:
*   - default
*   - bool, signed/unsigned integrals, char, wchar_t, floating
*   - non-const / const pointer, null pointer, void pointer
*   - enum (SBO when intrinsics available; otherwise via underlying)
*   - copy
*   - move (C++11+)
*   - heap (class type)
*   - long long / unsigned long long (gated)
*
*
* path:      /tests/re_std/cpp/any/test_construction.cpp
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
// DEFAULT CONSTRUCTION
// ===========================================================================

static bool
restd_any_construction_default_constructs_empty()
{
    any a;

    EXPECT_FALSE(a.has_value());
    EXPECT_EQ(a.category(), DAnyCategory::cat_empty);
    EXPECT_EQ(a.type(), static_cast<re_std::any_type_id>(0));
    EXPECT_FALSE(a.is_sbo());

    return true;
}


static bool
restd_any_construction_default_operator_bool_false()
{
    any a;

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    EXPECT_FALSE(static_cast<bool>(a));
#else
    EXPECT_FALSE(a);
#endif

    return true;
}


// ===========================================================================
// BOOL
// ===========================================================================

static bool
restd_any_construction_bool_true()
{
    any a(true);

    EXPECT_TRUE(a.has_value());
    EXPECT_TRUE(a.is_sbo());
    EXPECT_EQ(a.category(), DAnyCategory::cat_bool);
    EXPECT_TRUE(a.holds<bool>());
    EXPECT_EQ(a.get<bool>(), true);

    return true;
}


static bool
restd_any_construction_bool_false()
{
    any a(false);

    EXPECT_TRUE(a.has_value());
    EXPECT_EQ(a.category(), DAnyCategory::cat_bool);
    EXPECT_EQ(a.get<bool>(), false);

    return true;
}


// ===========================================================================
// SIGNED INTEGRALS
// ===========================================================================

static bool
restd_any_construction_signed_char()
{
    signed char v = -7;
    any         a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_signed);
    EXPECT_TRUE(a.holds<signed char>());
    EXPECT_EQ(static_cast<int>(a.get<signed char>()), -7);

    return true;
}


static bool
restd_any_construction_short_int()
{
    short v = -32000;
    any   a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_signed);
    EXPECT_TRUE(a.holds<short>());
    EXPECT_EQ(a.get<short>(), static_cast<short>(-32000));

    return true;
}


static bool
restd_any_construction_int_negative()
{
    any a(-12345);

    EXPECT_EQ(a.category(), DAnyCategory::cat_signed);
    EXPECT_TRUE(a.holds<int>());
    EXPECT_EQ(a.get<int>(), -12345);

    return true;
}


static bool
restd_any_construction_long_int()
{
    long v = -2147483647L;
    any  a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_signed);
    EXPECT_TRUE(a.holds<long>());
    EXPECT_EQ(a.get<long>(), -2147483647L);

    return true;
}


#if RE_STD_HAS_LONG_LONG
static bool
restd_any_construction_long_long_int()
{
    long long v = -9000000000LL;
    any       a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_signed);
    EXPECT_TRUE(a.holds<long long>());
    EXPECT_EQ(a.get<long long>(), -9000000000LL);

    return true;
}
#endif


// ===========================================================================
// UNSIGNED INTEGRALS
// ===========================================================================

static bool
restd_any_construction_unsigned_char()
{
    unsigned char v = 200;
    any           a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_unsigned);
    EXPECT_TRUE(a.holds<unsigned char>());
    EXPECT_EQ(static_cast<int>(a.get<unsigned char>()), 200);

    return true;
}


static bool
restd_any_construction_unsigned_short()
{
    unsigned short v = 60000U;
    any            a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_unsigned);
    EXPECT_TRUE(a.holds<unsigned short>());
    EXPECT_EQ(a.get<unsigned short>(), static_cast<unsigned short>(60000U));

    return true;
}


static bool
restd_any_construction_unsigned_int()
{
    unsigned int v = 4000000000U;
    any          a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_unsigned);
    EXPECT_TRUE(a.holds<unsigned int>());
    EXPECT_EQ(a.get<unsigned int>(), 4000000000U);

    return true;
}


static bool
restd_any_construction_unsigned_long()
{
    unsigned long v = 1234567890UL;
    any           a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_unsigned);
    EXPECT_TRUE(a.holds<unsigned long>());
    EXPECT_EQ(a.get<unsigned long>(), 1234567890UL);

    return true;
}


#if RE_STD_HAS_LONG_LONG
static bool
restd_any_construction_unsigned_long_long()
{
    unsigned long long v = 18000000000ULL;
    any                a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_unsigned);
    EXPECT_TRUE(a.holds<unsigned long long>());
    EXPECT_EQ(a.get<unsigned long long>(), 18000000000ULL);

    return true;
}
#endif


// ===========================================================================
// CHAR / WCHAR_T (PLATFORM-DEPENDENT SIGNEDNESS)
// ===========================================================================

static bool
restd_any_construction_plain_char()
{
    char c = 'A';
    any  a(c);

    EXPECT_TRUE(a.has_value());
    EXPECT_TRUE(a.is_sbo());
    EXPECT_TRUE(a.holds<char>());
    EXPECT_EQ(a.get<char>(), 'A');

    // category must be signed or unsigned (not bool)
    EXPECT_TRUE( (a.category() == DAnyCategory::cat_signed) ||
                 (a.category() == DAnyCategory::cat_unsigned) );

    return true;
}


static bool
restd_any_construction_wide_char()
{
    wchar_t w = L'Z';
    any     a(w);

    EXPECT_TRUE(a.holds<wchar_t>());
    EXPECT_EQ(a.get<wchar_t>(), L'Z');

    return true;
}


// ===========================================================================
// FLOATING POINT
// ===========================================================================

static bool
restd_any_construction_float_value()
{
    any a(3.14f);

    EXPECT_EQ(a.category(), DAnyCategory::cat_floating);
    EXPECT_TRUE(a.holds<float>());
    EXPECT_TRUE(a.get<float>() > 3.13f);
    EXPECT_TRUE(a.get<float>() < 3.15f);

    return true;
}


static bool
restd_any_construction_double_value()
{
    any a(2.71828);

    EXPECT_EQ(a.category(), DAnyCategory::cat_floating);
    EXPECT_TRUE(a.holds<double>());
    EXPECT_TRUE(a.get<double>() > 2.718);
    EXPECT_TRUE(a.get<double>() < 2.719);

    return true;
}


static bool
restd_any_construction_long_double_value()
{
    long double v = 1.41421356L;
    any         a(v);

    EXPECT_EQ(a.category(), DAnyCategory::cat_floating);
    EXPECT_TRUE(a.holds<long double>());

    return true;
}


// ===========================================================================
// POINTERS
// ===========================================================================

static bool
restd_any_construction_mutable_pointer()
{
    int  x = 42;
    int* p = &x;
    any  a(p);

    EXPECT_EQ(a.category(), DAnyCategory::cat_pointer);
    EXPECT_TRUE(a.holds<int*>());
    EXPECT_EQ(a.get<int*>(), &x);

    return true;
}


static bool
restd_any_construction_const_pointer()
{
    int        x = 42;
    const int* p = &x;
    any        a(p);

    EXPECT_EQ(a.category(), DAnyCategory::cat_cpointer);
    EXPECT_TRUE(a.holds<const int*>());
    EXPECT_EQ(a.get<const int*>(), &x);

    return true;
}


static bool
restd_any_construction_null_pointer_int()
{
    int* p = RE_STD_NULLPTR;
    any  a(p);

    EXPECT_EQ(a.category(), DAnyCategory::cat_pointer);
    EXPECT_TRUE(a.holds<int*>());
    EXPECT_EQ(a.get<int*>(), static_cast<int*>(RE_STD_NULLPTR));

    return true;
}


static bool
restd_any_construction_void_pointer()
{
    int   x = 99;
    void* p = &x;
    any   a(p);

    EXPECT_EQ(a.category(), DAnyCategory::cat_pointer);
    EXPECT_TRUE(a.holds<void*>());
    EXPECT_EQ(a.get<void*>(), &x);

    return true;
}


static bool
restd_any_construction_const_void_pointer()
{
    int         x = 99;
    const void* p = &x;
    any         a(p);

    EXPECT_EQ(a.category(), DAnyCategory::cat_cpointer);
    EXPECT_TRUE(a.holds<const void*>());
    EXPECT_EQ(a.get<const void*>(), &x);

    return true;
}


static bool
restd_any_construction_pointer_and_const_pointer_distinct()
{
    int        x = 1;
    int*       p1 = &x;
    const int* p2 = &x;

    any a1(p1);
    any a2(p2);

    EXPECT_NE(a1.type(), a2.type());
    EXPECT_TRUE(a1.holds<int*>());
    EXPECT_FALSE(a1.holds<const int*>());
    EXPECT_TRUE(a2.holds<const int*>());
    EXPECT_FALSE(a2.holds<int*>());

    return true;
}


// ===========================================================================
// ENUM
// ===========================================================================

#if RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE
static bool
restd_any_construction_unscoped_enum()
{
    any a(tests::se_two);

    EXPECT_TRUE(a.has_value());
    EXPECT_TRUE(a.is_sbo());
    EXPECT_TRUE(a.holds<tests::SmallEnum>());
    EXPECT_EQ(a.get<tests::SmallEnum>(), tests::se_two);

    return true;
}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
static bool
restd_any_construction_scoped_enum()
{
    any a(tests::ScopedEnum::sc_one);

    EXPECT_TRUE(a.holds<tests::ScopedEnum>());
    EXPECT_TRUE(a.get<tests::ScopedEnum>() == tests::ScopedEnum::sc_one);

    return true;
}
#endif
#endif


// ===========================================================================
// HEAP
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_construction_heap_std_string()
{
    std::string s("hello world");
    any         a(s);

    EXPECT_TRUE(a.has_value());
    EXPECT_FALSE(a.is_sbo());
    EXPECT_EQ(a.category(), DAnyCategory::cat_heap);
    EXPECT_TRUE(a.holds<std::string>());

    return true;
}


static bool
restd_any_construction_heap_aggregate()
{
    tests::Aggregate orig(7, 8.5);
    any              a(orig);

    EXPECT_TRUE(a.has_value());
    EXPECT_FALSE(a.is_sbo());
    EXPECT_TRUE(a.holds<tests::Aggregate>());

    return true;
}


static bool
restd_any_construction_heap_largetype()
{
    tests::LargeType lt(99);
    any              a(lt);

    EXPECT_TRUE(a.holds<tests::LargeType>());
    EXPECT_FALSE(a.is_sbo());

    return true;
}
#endif


// ===========================================================================
// COPY
// ===========================================================================

static bool
restd_any_construction_copy_sbo()
{
    any a(42);
    any b(a);

    EXPECT_EQ(a.category(), b.category());
    EXPECT_EQ(a.type(),     b.type());
    EXPECT_EQ(a.get<int>(), b.get<int>());
    EXPECT_TRUE(a.has_value());
    EXPECT_TRUE(b.has_value());

    return true;
}


#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_construction_copy_heap()
{
    any a(std::string("copy me"));
    any b(a);

    EXPECT_TRUE(a.holds<std::string>());
    EXPECT_TRUE(b.holds<std::string>());
    EXPECT_EQ(a.get_ref<std::string>(), b.get_ref<std::string>());

    // mutating b's heap copy must not touch a
    b.get_ref<std::string>() = "altered";
    EXPECT_NE(a.get_ref<std::string>(), b.get_ref<std::string>());

    return true;
}
#endif


static bool
restd_any_construction_copy_empty()
{
    any a;
    any b(a);

    EXPECT_FALSE(b.has_value());
    EXPECT_EQ(b.category(), DAnyCategory::cat_empty);

    return true;
}


// ===========================================================================
// MOVE (C++11+)
// ===========================================================================

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
static bool
restd_any_construction_move_sbo()
{
    any a(123);
    any b(static_cast<any&&>(a));

    EXPECT_TRUE(b.has_value());
    EXPECT_EQ(b.get<int>(), 123);
    EXPECT_FALSE(a.has_value());

    return true;
}


#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_construction_move_heap()
{
    any a(std::string("move me"));
    any b(static_cast<any&&>(a));

    EXPECT_FALSE(a.has_value());
    EXPECT_TRUE(b.has_value());
    EXPECT_TRUE(b.holds<std::string>());
    EXPECT_EQ(b.get_ref<std::string>(), std::string("move me"));

    return true;
}


static bool
restd_any_construction_move_does_not_clone()
{
    tests::Counted::reset_counts();

    {
        any a(tests::Counted(5));
        int before = tests::Counted::alive();
        any b(static_cast<any&&>(a));
        int after  = tests::Counted::alive();

        // move must not allocate a new Counted
        EXPECT_EQ(before, after);
        (void)b;
    }

    // post-scope: all Counted destroyed
    EXPECT_EQ(tests::Counted::alive(), 0);

    return true;
}
#endif


static bool
restd_any_construction_move_empty()
{
    any a;
    any b(static_cast<any&&>(a));

    EXPECT_FALSE(a.has_value());
    EXPECT_FALSE(b.has_value());

    return true;
}
#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


// ===========================================================================
// LEAK CHECK
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_construction_no_leak_on_temporary()
{
    tests::Counted::reset_counts();

    {
        any a(tests::Counted(7));
        EXPECT_TRUE(a.holds<tests::Counted>());
        // a goes out of scope here
    }

    EXPECT_EQ(tests::Counted::alive(), 0);

    return true;
}


static bool
restd_any_construction_no_leak_chain_of_copies()
{
    tests::Counted::reset_counts();

    {
        any a(tests::Counted(1));
        any b(a);
        any c(b);
        any d(c);
        (void)d;
    }

    EXPECT_EQ(tests::Counted::alive(), 0);

    return true;
}
#endif


// restd_any_construction_rows
//   constant: the block's rows, under the conditions their tests are;
// the last, which names no test, ends them.
static const struct dj_test_case_spec restd_any_construction_rows[] =
{
    { "default_constructs_empty",
      "default constructs empty",
      &restd_any_construction_default_constructs_empty },
    { "default_operator_bool_false",
      "default operator bool false",
      &restd_any_construction_default_operator_bool_false },
    { "bool_true",
      "bool true",
      &restd_any_construction_bool_true },
    { "bool_false",
      "bool false",
      &restd_any_construction_bool_false },
    { "signed_char",
      "signed char",
      &restd_any_construction_signed_char },
    { "short_int",
      "short int",
      &restd_any_construction_short_int },
    { "int_negative",
      "int negative",
      &restd_any_construction_int_negative },
    { "long_int",
      "long int",
      &restd_any_construction_long_int },
#if (RE_STD_HAS_LONG_LONG)
    { "long_long_int",
      "long long int",
      &restd_any_construction_long_long_int },
#endif
    { "unsigned_char",
      "unsigned char",
      &restd_any_construction_unsigned_char },
    { "unsigned_short",
      "unsigned short",
      &restd_any_construction_unsigned_short },
    { "unsigned_int",
      "unsigned int",
      &restd_any_construction_unsigned_int },
    { "unsigned_long",
      "unsigned long",
      &restd_any_construction_unsigned_long },
#if (RE_STD_HAS_LONG_LONG)
    { "unsigned_long_long",
      "unsigned long long",
      &restd_any_construction_unsigned_long_long },
#endif
    { "plain_char",
      "plain char",
      &restd_any_construction_plain_char },
    { "wide_char",
      "wide char",
      &restd_any_construction_wide_char },
    { "float_value",
      "float value",
      &restd_any_construction_float_value },
    { "double_value",
      "double value",
      &restd_any_construction_double_value },
    { "long_double_value",
      "long double value",
      &restd_any_construction_long_double_value },
    { "mutable_pointer",
      "mutable pointer",
      &restd_any_construction_mutable_pointer },
    { "const_pointer",
      "const pointer",
      &restd_any_construction_const_pointer },
    { "null_pointer_int",
      "null pointer int",
      &restd_any_construction_null_pointer_int },
    { "void_pointer",
      "void pointer",
      &restd_any_construction_void_pointer },
    { "const_void_pointer",
      "const void pointer",
      &restd_any_construction_const_void_pointer },
    { "pointer_and_const_pointer_distinct",
      "pointer and const pointer distinct",
      &restd_any_construction_pointer_and_const_pointer_distinct },
#if (RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE)
    { "unscoped_enum",
      "unscoped enum",
      &restd_any_construction_unscoped_enum },
#endif
#if (RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE) && (RE_STD_LANG_IS_CPP11_OR_HIGHER)
    { "scoped_enum",
      "scoped enum",
      &restd_any_construction_scoped_enum },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "heap_std_string",
      "heap std string",
      &restd_any_construction_heap_std_string },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "heap_aggregate",
      "heap aggregate",
      &restd_any_construction_heap_aggregate },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "heap_largetype",
      "heap largetype",
      &restd_any_construction_heap_largetype },
#endif
    { "copy_sbo",
      "copy sbo",
      &restd_any_construction_copy_sbo },
#if (RE_STD_HAS_HEADER_NEW)
    { "copy_heap",
      "copy heap",
      &restd_any_construction_copy_heap },
#endif
    { "copy_empty",
      "copy empty",
      &restd_any_construction_copy_empty },
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES)
    { "move_sbo",
      "move sbo",
      &restd_any_construction_move_sbo },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES) && (RE_STD_HAS_HEADER_NEW)
    { "move_heap",
      "move heap",
      &restd_any_construction_move_heap },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES) && (RE_STD_HAS_HEADER_NEW)
    { "move_does_not_clone",
      "move does not clone",
      &restd_any_construction_move_does_not_clone },
#endif
#if (RE_STD_LANG_HAS_RVALUE_REFERENCES)
    { "move_empty",
      "move empty",
      &restd_any_construction_move_empty },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "no_leak_on_temporary",
      "no leak on temporary",
      &restd_any_construction_no_leak_on_temporary },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "no_leak_chain_of_copies",
      "no leak chain of copies",
      &restd_any_construction_no_leak_chain_of_copies },
#endif
    { NULL, NULL, NULL }
};

/*
restd_any_construction_block
  The block of the construction tests, as many as this build compiles.
*/
struct dj_test_block_spec
restd_any_construction_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "construction";
    block.descriptor = "construction from every scalar, pointers, enums, heap types";
    block.tests      = restd_any_construction_rows;
    block.count      = (sizeof(restd_any_construction_rows) /
                        sizeof(restd_any_construction_rows[0])) - 1;

    return block;
}

RE_STD_LONG_LONG_DIAG_POP
