/*******************************************************************************
* djinterp [re_std]                                        type_traits_tests.cpp
*
*   re_std's <type_traits> where it is easy to get wrong: a reference and a
* pointer to a function type that can have neither; what no function returns;
* the destructor of a reference, of an array without bound and one that is
* deleted; the integers that an enumeration and a character stand for, and
* those of 128 bits; a swap that is deleted; what an INVOKE gives that nobody
* can move; what a program told std's common_type and basic_common_reference;
* and how strictly aligned_storage is aligned unless told.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/type_traits/type_traits_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/limits/limits"     // the limits
#include "../../../../inc/re_std/cpp/type_traits/type_traits.hpp"  // this
#include "../../../../inc/re_std/cpp/utility/swap.hpp"  // re_std::swap

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <chrono>       // durations, which std's common_type knows
    #include <tuple>        // std::tuple
    #include <type_traits>  // std::common_type
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    // constant_member
    //   type: the type of a const member function without its class: there is
    // no reference and no pointer to it.
    typedef void constant_member() const;

    // plain
    //   type: an ordinary function type.
    typedef void plain();

    // small, large
    //   enum: two enumerations, of different sizes as a rule.
    enum small
    {
        small_one = 1
    };

    enum large
    {
        large_one = 0x7fffffff,
        large_two = -1
    };

    /*
    tests_type_traits_function_types
      add_pointer and the add_references leave a type alone that can have none,
    void for a reference and the type of a const member function for all three.
    */
    bool
    tests_type_traits_function_types()
    {
        using namespace re_std;

        D_TEST_REQUIRE(
            (is_same<add_pointer<constant_member>::type,
                     constant_member>::value)  &&
            (is_same<add_lvalue_reference<constant_member>::type,
                     constant_member>::value)  &&
            (is_same<add_rvalue_reference<constant_member>::type,
                     constant_member>::value)  &&
            (is_same<decay<constant_member>::type, constant_member>::value) );
        D_TEST_REQUIRE(
            (is_same<add_pointer<plain>::type, void (*)()>::value)        &&
            (is_same<add_lvalue_reference<plain>::type,
                     void (&)()>::value)                                  &&
            (is_same<decay<plain>::type, void (*)()>::value)              &&
            (is_same<add_pointer<const void>::type, const void*>::value)  &&
            (is_same<add_pointer<int&>::type, int*>::value)               &&
            (is_same<add_lvalue_reference<const void>::type,
                     const void>::value) );

        return true;
    }

    /*
    tests_type_traits_integers
      make_signed and make_unsigned map an enumeration and a character type to
    the integer of the same size, and keep const and volatile.
    */
    bool
    tests_type_traits_integers()
    {
        using namespace re_std;

        D_TEST_REQUIRE(
            (is_same<make_unsigned<int>::type, unsigned int>::value)  &&
            (is_same<make_signed<unsigned long>::type, long>::value)  &&
            (is_same<make_signed<char>::type, signed char>::value)    &&
            (is_same<make_unsigned<const volatile short>::type,
                     const volatile unsigned short>::value) );
        D_TEST_REQUIRE(
            (sizeof(make_signed<wchar_t>::type) == sizeof(wchar_t))  &&
            (is_signed<make_signed<wchar_t>::type>::value)           &&
            (is_unsigned<make_unsigned<wchar_t>::type>::value)       &&
            (sizeof(make_unsigned<large>::type) == sizeof(large))    &&
            (is_unsigned<make_unsigned<large>::type>::value)         &&
            (is_same<make_signed<const small>::type,
                     const make_signed<small>::type>::value) );

        return true;
    }

    /*
    tests_type_traits_limits
      The limits of every integer, from its size alone.
    */
    template<typename Type>
    bool
    has_std_limits()
    {
        typedef re_std::numeric_limits<Type> own;
        typedef std::numeric_limits<Type>    stds;

        return ( ((own::max)() == (stds::max)())  &&
                 ((own::min)() == (stds::min)())  &&
                 (own::digits == stds::digits)    &&
                 (own::digits10 == stds::digits10) );
    }

    bool
    tests_type_traits_limits()
    {
        D_TEST_REQUIRE( (has_std_limits<char>())            &&
                        (has_std_limits<signed char>())     &&
                        (has_std_limits<unsigned char>())   &&
                        (has_std_limits<wchar_t>())         &&
                        (has_std_limits<short>())           &&
                        (has_std_limits<unsigned short>())  &&
                        (has_std_limits<int>())             &&
                        (has_std_limits<unsigned int>())    &&
                        (has_std_limits<long>())            &&
                        (has_std_limits<unsigned long>()) );

    #if defined(__SIZEOF_INT128__)
        typedef re_std::internal::int128        wide;
        typedef re_std::internal::uint128       wide_unsigned;
        typedef re_std::numeric_limits<wide>    limits;

        D_TEST_REQUIRE( (re_std::is_integral<wide>::value)          &&
                        (re_std::is_signed<wide>::value)            &&
                        (!re_std::is_signed<wide_unsigned>::value)  &&
                        (re_std::is_same<
                             re_std::make_unsigned<wide>::type,
                             wide_unsigned>::value)                 &&
                        (limits::digits == 127)                     &&
                        (limits::digits10 == 38)                    &&
                        (static_cast<wide_unsigned>((limits::max)()) + 1 ==
                         static_cast<wide_unsigned>((limits::min)())) );
    #endif

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // without_end
    //   struct: something that cannot be destroyed.
    struct without_end
    {
        ~without_end() = delete;
    };

    // throwing_end
    //   struct: something whose destructor may throw.
    struct throwing_end
    {
        ~throwing_end() noexcept(false)
        {}
    };

    /*
    tests_type_traits_destroyed
      A reference goes without a call; an array goes as its elements do, one
    without bound not at all; and what cannot go is not trivial to destroy.
    */
    bool
    tests_type_traits_destroyed()
    {
        using namespace re_std;

        D_TEST_REQUIRE(
            (is_nothrow_destructible<int&>::value)              &&
            (is_nothrow_destructible<throwing_end&&>::value)    &&
            (!is_nothrow_destructible<throwing_end>::value)     &&
            (!is_nothrow_destructible<throwing_end[2]>::value)  &&
            (is_nothrow_destructible<int[2][3]>::value)         &&
            (!is_nothrow_destructible<int[]>::value)            &&
            (!is_nothrow_destructible<void>::value)             &&
            (!is_nothrow_destructible<constant_member>::value)  &&
            (is_nothrow_destructible<void (&)()>::value) );
        D_TEST_REQUIRE(
            (is_trivially_destructible<int[2]>::value)        &&
            (is_trivially_destructible<int&>::value)          &&
            (!is_trivially_destructible<int[]>::value)        &&
            (!is_trivially_destructible<without_end>::value)  &&
            (!is_trivially_destructible<throwing_end>::value) );

        return true;
    }

    /*
    tests_type_traits_converted
      Nothing converts to an array or to a function, as no function returns
    one; void converts to void, without throwing.
    */
    bool
    tests_type_traits_converted()
    {
        using namespace re_std;

        D_TEST_REQUIRE(
            (!is_convertible<int*, int[3]>::value)            &&
            (!is_convertible<void (*)(), plain>::value)       &&
            (is_convertible<plain, void (*)()>::value)        &&
            (is_convertible<int[3], const int*>::value)       &&
            (!is_convertible<constant_member, plain>::value)  &&
            (!is_convertible<int, void>::value)               &&
            (is_convertible<const void, void>::value) );
        D_TEST_REQUIRE(
            (is_nothrow_convertible<const void, void>::value)  &&
            (is_nothrow_convertible<int, long>::value)         &&
            (!is_nothrow_convertible<int, void>::value) );

        return true;
    }

    // stays
    //   struct: something that nobody can move, and a function gives.
    struct stays
    {
        stays()
        {}

        stays(
            stays&&
        ) = delete;
    };

    /*
    tests_type_traits_called
      INVOKE<R> has the call's result returned: something that nobody can move
    too, from C++17 on; not as an array.
    */
    bool
    tests_type_traits_called()
    {
        using namespace re_std;

        const bool from_cpp17 = (RE_STD_LANG_IS_CPP17_OR_HIGHER != 0);

        D_TEST_REQUIRE(
            (is_invocable_r<stays, stays (*)()>::value == from_cpp17)  &&
            (is_invocable_r<void, stays (*)()>::value)                 &&
            (!is_invocable_r<int, stays (*)()>::value)                 &&
            (is_invocable_r<long, int (*)()>::value)                   &&
            (!is_invocable_r<int[3], int* (*)()>::value)               &&
            (!is_invocable<constant_member>::value) );
        D_TEST_REQUIRE(
            (!is_nothrow_invocable_r<long, int (*)()>::value)          &&
            (!is_nothrow_invocable_r<void, stays (*)()>::value) );

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        D_TEST_REQUIRE(
            (is_nothrow_invocable_r<stays, stays (*)() noexcept>::value) );
    #endif

        return true;
    }

    // unswapped
    //   struct: something that says it is not to be swapped.
    struct unswapped
    {
        int value;

        friend
        void
        swap(
            unswapped&,
            unswapped&
        ) = delete;
    };

    /*
    tests_type_traits_swapped
      A swap that is deleted is not gone round by moves.
    */
    bool
    tests_type_traits_swapped()
    {
        using namespace re_std;

        D_TEST_REQUIRE( (!is_swappable<unswapped>::value)     &&
                        (!is_swappable<unswapped[2]>::value)  &&
                        (is_swappable<int[2]>::value)         &&
                        (is_swappable<stays*>::value)         &&
                        (!is_swappable<stays>::value)         &&
                        (!is_swappable<void>::value)          &&
                        (!is_swappable<constant_member>::value) );

        return true;
    }

    // coloured
    //   enum: an enumeration of one byte.
    enum class coloured : unsigned char
    {
        red
    };

    // has_underlying
    //   trait: whether underlying_type has a type for Type.
    template<typename Type,
             typename = void>
    struct has_underlying
        : re_std::false_type
    {};

    template<typename Type>
    struct has_underlying<
        Type,
        re_std::void_t<typename re_std::underlying_type<Type>::type> >
        : re_std::true_type
    {};

    /*
    tests_type_traits_enumerations
      underlying_type has no type for what is no enumeration; the integers of
    char16_t, char32_t and an enumeration's own type.
    */
    bool
    tests_type_traits_enumerations()
    {
        using namespace re_std;

        D_TEST_REQUIRE( (has_underlying<coloured>::value)  &&
                        (!has_underlying<int>::value)      &&
                        (!has_underlying<void>::value) );
        D_TEST_REQUIRE(
            (is_same<make_signed<coloured>::type, signed char>::value)  &&
            (is_same<make_signed<char16_t>::type, short>::value)        &&
            (is_same<make_unsigned<char32_t>::type,
                     unsigned int>::value) );

        return true;
    }

    /*
    tests_type_traits_storage
      aligned_storage's default is as strict as an object of that size can ask.
    */
    bool
    tests_type_traits_storage()
    {
        using namespace re_std;

        D_TEST_REQUIRE(
            (sizeof(aligned_storage<1>::type) == 1)   &&
            (alignof(aligned_storage<2>::type) == 2)  &&
            (alignof(aligned_storage<7>::type) == 4)  &&
            (alignof(aligned_storage<sizeof(double)>::type) >=
             alignof(double))                         &&
            (alignof(aligned_storage<1000>::type) >=
             alignof(long double))                    &&
            (alignof(aligned_storage<3, 16>::type) == 16) );
        D_TEST_REQUIRE( (is_pod<aligned_storage<8>::type>::value) &&
                        (!is_pod<stays>::value) );

        return true;
    }

    // metres, feet, lengths
    //   struct: two lengths, and what both convert to: std is told so.
    struct metres
    {};

    struct feet
    {};

    struct lengths
    {
        lengths(metres) {}

        lengths(feet) {}
    };

    /*
    tests_type_traits_common
      The type that two have in common, by the rule, and by what std was told;
    and the reference, whose const is not lost.
    */
    bool
    tests_type_traits_common();

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

namespace std
{
    // common_type
    //   trait: what metres and feet have in common.
    template<>
    struct common_type<djinterp::testing::metres, djinterp::testing::feet>
    {
        typedef djinterp::testing::lengths type;
    };
}  // std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

NS_DJINTERP
NS_TESTING

namespace
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    bool
    tests_type_traits_common()
    {
        using namespace re_std;

        D_TEST_REQUIRE(
            (is_same<common_type<int, long>::type, long>::value)        &&
            (is_same<common_type<metres, feet>::type, lengths>::value)  &&
            (is_same<common_type<std::chrono::hours,
                                 std::chrono::seconds>::type,
                     std::chrono::seconds>::value) );
        D_TEST_REQUIRE(
            (is_same<common_reference<const metres&, metres&>::type,
                     const metres&>::value)  &&
            (is_same<common_reference<const int&, long>::type,
                     long>::value)           &&
            (is_same<common_reference<const metres, metres>::type,
                     const metres>::value)   &&
            (is_same<common_reference<metres, feet>::type,
                     lengths>::value) );

    #if RE_STD_LANG_IS_CPP23_OR_HIGHER &&                                      \
        defined(__cpp_lib_ranges_zip)
        // std's tuple of references, which std's trait knows
        D_TEST_REQUIRE(
            (is_same<common_reference<std::tuple<int&>,
                                      std::tuple<int>&>::type,
                     std::tuple<int&> >::value) );
    #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_type_traits_function_types, "types without reference"),
        D_TEST_CASE(tests_type_traits_integers, "integers of another sign"),
        D_TEST_CASE(tests_type_traits_limits, "the limits of the integers")
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        D_TEST_CASE(tests_type_traits_destroyed, "destructors"),
        D_TEST_CASE(tests_type_traits_converted, "conversions"),
        D_TEST_CASE(tests_type_traits_called, "what a call gives"),
        D_TEST_CASE(tests_type_traits_swapped, "a swap that is deleted"),
        D_TEST_CASE(tests_type_traits_enumerations, "enumerations"),
        D_TEST_CASE(tests_type_traits_storage, "room for an object"),
        D_TEST_CASE(tests_type_traits_common, "what two types have in common")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "type_traits",
          "what a type is, and what it becomes",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "type_traits",
        "what a type is, and what it becomes",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's type_traits",
                              modules,
                              1);
}
