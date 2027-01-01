/*******************************************************************************
* djinterp [binary]                                decode_tests_decodability.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/decode_tests_decodability.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "decode_tests.hpp"  // corresponding header
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                           // re_std::int16_t,
                                                           // re_std::uint32_t,
                                                           // re_std::int64_t


NS_DJINTERP
NS_TESTING

/*
tests_decode_is_leaf_decodable
  is_leaf_decodable is true for exactly the leaves this header can read
  Tests the following:
  - the member surface makes a non-built-in type decodable
  - each built-in family is decodable: bool, an <=8-byte integral, the character
    types, an enum, and a 4-/8-byte floating type
  - a non-leaf is not decodable: void, an aggregate with no decode, a pointer
  - a type whose decode has the wrong return type is not decodable
  - a wide floating type is decodable iff its width is 4 or 8 (the width gate)
  - the trait strips cv / reference qualifiers before deciding
*/
bool
tests_decode_is_leaf_decodable()
{
    // member surface
    D_DE_CHECK(is_leaf_decodable<DRtLeaf>::value);

    // built-in families
    D_DE_CHECK(is_leaf_decodable<bool>::value);
    D_DE_CHECK(is_leaf_decodable<re_std::uint8_t>::value);
    D_DE_CHECK(is_leaf_decodable<re_std::int16_t>::value);
    D_DE_CHECK(is_leaf_decodable<re_std::uint32_t>::value);
    D_DE_CHECK(is_leaf_decodable<re_std::int64_t>::value);
    D_DE_CHECK(is_leaf_decodable<char>::value);
    D_DE_CHECK(is_leaf_decodable<char16_t>::value);
    D_DE_CHECK(is_leaf_decodable<char32_t>::value);
    D_DE_CHECK(is_leaf_decodable<wchar_t>::value);
    D_DE_CHECK(is_leaf_decodable<DDecEnumU16>::value);
    D_DE_CHECK(is_leaf_decodable<float>::value);
    D_DE_CHECK(is_leaf_decodable<double>::value);

    // non-leaves
    D_DE_CHECK(!is_leaf_decodable<void>::value);
    D_DE_CHECK(!is_leaf_decodable<DDecNoDecode>::value);
    D_DE_CHECK(!is_leaf_decodable<DDecWrongDecode>::value);
    D_DE_CHECK(!is_leaf_decodable<int*>::value);

    // wide float: leaf only at width 4 or 8
    D_DE_CHECK(is_leaf_decodable<long double>::value
               == ( (sizeof(long double) == 4) ||
                    (sizeof(long double) == 8) ));

    // cv / reference stripping
    D_DE_CHECK(is_leaf_decodable<const int>::value);
    D_DE_CHECK(is_leaf_decodable<int&>::value);
    D_DE_CHECK(is_leaf_decodable<const volatile double&>::value);

    return true;
}

/*
tests_decode_is_leaf_decodable_v
  the is_leaf_decodable_v companion mirrors the trait's value
  Tests the following:
  - _v equals ::value on decodable leaves (bool, integral, float, enum, member)
  - _v equals ::value on non-decodable types (void, aggregate with no decode)
*/
bool
tests_decode_is_leaf_decodable_v()
{
    D_DE_CHECK(is_leaf_decodable_v<bool> == is_leaf_decodable<bool>::value);
    D_DE_CHECK(is_leaf_decodable_v<re_std::uint32_t> == true);
    D_DE_CHECK(is_leaf_decodable_v<double> == true);
    D_DE_CHECK(is_leaf_decodable_v<DDecEnumU16> == true);
    D_DE_CHECK(is_leaf_decodable_v<DRtLeaf> == true);

    D_DE_CHECK(is_leaf_decodable_v<void> == false);
    D_DE_CHECK(is_leaf_decodable_v<DDecNoDecode> == false);

    return true;
}

NS_END  // testing
NS_END  // djinterp
