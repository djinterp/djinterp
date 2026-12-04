/*******************************************************************************
* djinterp [re_std]                                            test_any_cast.cpp
*
* re_std::any_cast tests:
*   All overloads of any_cast:
*     any_cast<T>(any*)       -> T*       (heap-only, nullptr on mismatch)
*     any_cast<T>(const any*) -> const T*
*     any_cast<T>(const any&) -> T        (throws bad_any_cast on mismatch)
*     any_cast<T>(any&)       -> T&       (heap-only)
*     any_cast<T>(any&&)      -> T        (C++11+)
*
*
* path:      /tests/re_std/cpp/any/test_any_cast.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.03
*******************************************************************************/

// std
#include <string>
// djinterp
#include "restd_any_tests.hpp"


using re_std::any;
using re_std::any_cast;
using re_std::bad_any_cast;
namespace tests = restd_any_tests;


// ===========================================================================
// POINTER OVERLOADS - HEAP ONLY
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW

static bool
restd_any_any_cast_pointer_match_heap()
{
    any         a(std::string("ptr_match"));
    std::string* p = any_cast<std::string>(&a);

    EXPECT_TRUE(p != static_cast<std::string*>(RE_STD_NULLPTR));
    EXPECT_EQ(*p, std::string("ptr_match"));

    return true;
}


// A pointer or a reference to a type that any keeps converted in its small
// buffer, such as int, is refused at compile time, so a mismatch is checked
// with another heap type.
static bool
restd_any_any_cast_pointer_mismatch_returns_null()
{
    any               a(std::string("text"));
    tests::LargeType* p = any_cast<tests::LargeType>(&a);

    EXPECT_EQ(p, static_cast<tests::LargeType*>(RE_STD_NULLPTR));

    return true;
}


static bool
restd_any_any_cast_pointer_null_any_returns_null()
{
    any* nullp = RE_STD_NULLPTR;
    std::string* result = any_cast<std::string>(nullp);

    EXPECT_EQ(result, static_cast<std::string*>(RE_STD_NULLPTR));

    return true;
}


static bool
restd_any_any_cast_const_pointer_match_heap()
{
    any              a(std::string("const_ptr"));
    const any&       ca = a;
    const std::string* p = any_cast<std::string>(&ca);

    EXPECT_TRUE(p != static_cast<const std::string*>(RE_STD_NULLPTR));
    EXPECT_EQ(*p, std::string("const_ptr"));

    return true;
}


static bool
restd_any_any_cast_const_pointer_mismatch_returns_null()
{
    any                     a(std::string("text"));
    const any&              ca = a;
    const tests::LargeType* p  = any_cast<tests::LargeType>(&ca);

    EXPECT_EQ(p, static_cast<const tests::LargeType*>(RE_STD_NULLPTR));

    return true;
}


static bool
restd_any_any_cast_pointer_mutate_through()
{
    any          a(std::string("v1"));
    std::string* p = any_cast<std::string>(&a);

    *p = "v2";

    EXPECT_EQ(a.get_ref<std::string>(), std::string("v2"));

    return true;
}

#endif  // RE_STD_HAS_HEADER_NEW


// ===========================================================================
// CONST LVALUE REF OVERLOAD - CHECKED COPY
// ===========================================================================


static bool
restd_any_any_cast_const_ref_match_sbo()
{
    any        a(42);
    const any& ca = a;

    int v = any_cast<int>(ca);

    EXPECT_EQ(v, 42);

    return true;
}


#if RE_STD_HAS_HEADER_NEW
static bool
restd_any_any_cast_const_ref_match_heap()
{
    any         a(std::string("ref_match"));
    const any&  ca = a;

    std::string v = any_cast<std::string>(ca);

    EXPECT_EQ(v, std::string("ref_match"));

    return true;
}
#endif


static bool
restd_any_any_cast_const_ref_mismatch_throws()
{
    any        a(42);
    const any& ca = a;

    EXPECT_THROWS(any_cast<double>(ca), bad_any_cast);

    return true;
}


static bool
restd_any_any_cast_const_ref_empty_throws()
{
    any        a;
    const any& ca = a;

    EXPECT_THROWS(any_cast<int>(ca), bad_any_cast);

    return true;
}


// ===========================================================================
// MUTABLE LVALUE REF OVERLOAD - HEAP-ONLY
// ===========================================================================

#if RE_STD_HAS_HEADER_NEW

static bool
restd_any_any_cast_mutable_ref_match_heap()
{
    any a(std::string("mut"));

    std::string& r = any_cast<std::string&>(a);
    r = "altered";

    EXPECT_EQ(a.get_ref<std::string>(), std::string("altered"));

    return true;
}


// As the pointer forms: a reference to an int would not compile.
static bool
restd_any_any_cast_mutable_ref_mismatch_throws()
{
    any a(std::string("x"));

    EXPECT_THROWS(any_cast<tests::LargeType&>(a), bad_any_cast);

    return true;
}


// ===========================================================================
// RVALUE REF OVERLOAD (C++11+)
// ===========================================================================

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
static bool
restd_any_any_cast_rvalue_match_heap()
{
    any a(std::string("rvalue"));

    std::string moved = any_cast<std::string>(static_cast<any&&>(a));

    EXPECT_EQ(moved, std::string("rvalue"));

    return true;
}


static bool
restd_any_any_cast_rvalue_mismatch_throws()
{
    any a(std::string("x"));

    EXPECT_THROWS(any_cast<int>(static_cast<any&&>(a)), bad_any_cast);

    return true;
}
#endif

#endif  // RE_STD_HAS_HEADER_NEW



// ===========================================================================
// BAD_ANY_CAST WHAT()
// ===========================================================================

static bool
restd_any_any_cast_bad_any_cast_what()
{
    bad_any_cast e;
    const char*  msg = e.what();

    EXPECT_TRUE(msg != static_cast<const char*>(RE_STD_NULLPTR));
    // we don't assert the exact text, just non-empty
    EXPECT_TRUE(msg[0] != '\0');

    return true;
}


#if RE_STD_HAS_EXCEPTIONS && RE_STD_HAS_RTTI
static bool
restd_any_any_cast_bad_any_cast_inherits_bad_cast()
{
    try
    {
        any a(1);
        any_cast<double>(static_cast<const any&>(a));
        EXPECT_TRUE(false);  // unreached
    }
    catch (const std::bad_cast& _e)
    {
        EXPECT_TRUE(true);
        (void)_e;
    }

    return true;
}
#endif

#if RE_STD_HAS_EXCEPTIONS
static bool
restd_any_any_cast_bad_any_cast_inherits_exception()
{
    try
    {
        any a(1);
        any_cast<double>(static_cast<const any&>(a));
        EXPECT_TRUE(false);  // unreached
    }
    catch (const std::exception& _e)
    {
        EXPECT_TRUE(true);
        (void)_e;
    }

    return true;
}
#endif


// restd_any_any_cast_rows
//   constant: the block's rows, under the conditions their tests are;
// the last, which names no test, ends them.
static const struct dj_test_case_spec restd_any_any_cast_rows[] =
{
#if (RE_STD_HAS_HEADER_NEW)
    { "pointer_match_heap",
      "pointer match heap",
      &restd_any_any_cast_pointer_match_heap },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "pointer_mismatch_returns_null",
      "pointer mismatch returns null",
      &restd_any_any_cast_pointer_mismatch_returns_null },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "pointer_null_any_returns_null",
      "pointer null any returns null",
      &restd_any_any_cast_pointer_null_any_returns_null },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "const_pointer_match_heap",
      "const pointer match heap",
      &restd_any_any_cast_const_pointer_match_heap },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "const_pointer_mismatch_returns_null",
      "const pointer mismatch returns null",
      &restd_any_any_cast_const_pointer_mismatch_returns_null },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "pointer_mutate_through",
      "pointer mutate through",
      &restd_any_any_cast_pointer_mutate_through },
#endif
    { "const_ref_match_sbo",
      "const ref match sbo",
      &restd_any_any_cast_const_ref_match_sbo },
#if (RE_STD_HAS_HEADER_NEW)
    { "const_ref_match_heap",
      "const ref match heap",
      &restd_any_any_cast_const_ref_match_heap },
#endif
    { "const_ref_mismatch_throws",
      "const ref mismatch throws",
      &restd_any_any_cast_const_ref_mismatch_throws },
    { "const_ref_empty_throws",
      "const ref empty throws",
      &restd_any_any_cast_const_ref_empty_throws },
#if (RE_STD_HAS_HEADER_NEW)
    { "mutable_ref_match_heap",
      "mutable ref match heap",
      &restd_any_any_cast_mutable_ref_match_heap },
#endif
#if (RE_STD_HAS_HEADER_NEW)
    { "mutable_ref_mismatch_throws",
      "mutable ref mismatch throws",
      &restd_any_any_cast_mutable_ref_mismatch_throws },
#endif
#if (RE_STD_HAS_HEADER_NEW) && (RE_STD_LANG_HAS_RVALUE_REFERENCES)
    { "rvalue_match_heap",
      "rvalue match heap",
      &restd_any_any_cast_rvalue_match_heap },
#endif
#if (RE_STD_HAS_HEADER_NEW) && (RE_STD_LANG_HAS_RVALUE_REFERENCES)
    { "rvalue_mismatch_throws",
      "rvalue mismatch throws",
      &restd_any_any_cast_rvalue_mismatch_throws },
#endif
    { "bad_any_cast_what",
      "bad any cast what",
      &restd_any_any_cast_bad_any_cast_what },
#if (RE_STD_HAS_EXCEPTIONS) && (RE_STD_HAS_RTTI)
    { "bad_any_cast_inherits_bad_cast",
      "bad any cast inherits bad cast",
      &restd_any_any_cast_bad_any_cast_inherits_bad_cast },
#endif
#if (RE_STD_HAS_EXCEPTIONS)
    { "bad_any_cast_inherits_exception",
      "bad any cast inherits exception",
      &restd_any_any_cast_bad_any_cast_inherits_exception },
#endif
    { NULL, NULL, NULL }
};

/*
restd_any_any_cast_block
  The block of the any_cast tests, as many as this build compiles.
*/
struct dj_test_block_spec
restd_any_any_cast_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "any_cast";
    block.descriptor = "any_cast: by pointer, by reference and by value; bad_any_cast";
    block.tests      = restd_any_any_cast_rows;
    block.count      = (sizeof(restd_any_any_cast_rows) /
                        sizeof(restd_any_any_cast_rows[0])) - 1;

    return block;
}
