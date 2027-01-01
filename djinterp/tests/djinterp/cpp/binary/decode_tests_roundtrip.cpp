/*******************************************************************************
* djinterp [binary]                                   decode_tests_roundtrip.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/decode_tests_roundtrip.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "decode_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../../inc/djinterp/cpp/binary/encode.hpp"  // the write side
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                           // re_std::uint16_t,
                                                           // re_std::uint32_t,
                                                           // re_std::uint64_t,
                                                           // re_std::int8_t,
                                                           // re_std::int16_t,
                                                           // re_std::int32_t,
                                                           // re_std::int64_t


NS_DJINTERP
NS_TESTING

// rt_check
//   helper: a value survives a round trip iff decode(encode(v)) recovers it.
// Element type is explicit so encode deduces it from the argument and decode is
// told it directly.
template<typename _Type>
static
bool
rt_check(
    _Type _v
)
{
    DDecodeResult<_Type> _r = decode<_Type>(encode(_v));

    return ( (_r.m_ok) &&
             ( _r.m_value == _v ) );
}

/*
tests_decode_roundtrip_integrals
  every integral leaf decodes back to the value encode wrote
  Tests the following:
  - unsigned 8/16/32/64-bit boundary values (0, 1, max) round-trip
  - signed 8/16/32/64-bit boundary values (min, -1, 0, max) round-trip
  - the character types round-trip
*/
bool
tests_decode_roundtrip_integrals()
{
    // unsigned boundaries
    D_DE_CHECK(rt_check<re_std::uint8_t>(0x00));
    D_DE_CHECK(rt_check<re_std::uint8_t>(0xFF));
    D_DE_CHECK(rt_check<re_std::uint16_t>(0x0000));
    D_DE_CHECK(rt_check<re_std::uint16_t>(0xFFFF));
    D_DE_CHECK(rt_check<re_std::uint32_t>(0xDEADBEEFu));
    D_DE_CHECK(rt_check<re_std::uint64_t>(0xFFFFFFFFFFFFFFFFull));
    D_DE_CHECK(rt_check<re_std::uint64_t>(0x0123456789ABCDEFull));

    // signed boundaries
    D_DE_CHECK(rt_check<re_std::int8_t>(-128));
    D_DE_CHECK(rt_check<re_std::int8_t>(-1));
    D_DE_CHECK(rt_check<re_std::int8_t>(127));
    D_DE_CHECK(rt_check<re_std::int16_t>(-2));
    D_DE_CHECK(rt_check<re_std::int16_t>(0));
    D_DE_CHECK(rt_check<re_std::int32_t>(-2147483647 - 1));
    D_DE_CHECK(rt_check<re_std::int32_t>(123456789));
    D_DE_CHECK(rt_check<re_std::int64_t>(-1));
    D_DE_CHECK(rt_check<re_std::int64_t>(0x7FFFFFFFFFFFFFFFll));

    // character types
    D_DE_CHECK(rt_check<char>('Z'));
    D_DE_CHECK(rt_check<char16_t>(static_cast<char16_t>(0xBEEF)));
    D_DE_CHECK(rt_check<char32_t>(static_cast<char32_t>(0x0010FFFF)));

    return true;
}

/*
tests_decode_roundtrip_floating
  a float or double decodes back bit-exactly to what encode wrote
  Tests the following:
  - exactly-representable values (1.0, -2.0, 0.5, 0.0) round-trip
  - irrational-looking values round-trip exactly (the medium is bit-exact)
  - both float and double are covered
*/
bool
tests_decode_roundtrip_floating()
{
    D_DE_CHECK(rt_check<float>(1.0f));
    D_DE_CHECK(rt_check<float>(-2.0f));
    D_DE_CHECK(rt_check<float>(0.5f));
    D_DE_CHECK(rt_check<float>(0.0f));
    D_DE_CHECK(rt_check<float>(3.14159f));

    D_DE_CHECK(rt_check<double>(1.0));
    D_DE_CHECK(rt_check<double>(-2.0));
    D_DE_CHECK(rt_check<double>(0.5));
    D_DE_CHECK(rt_check<double>(2.718281828459045));

    return true;
}

/*
tests_decode_roundtrip_bool_enum
  bool and enumerations decode back to the encoded value
  Tests the following:
  - true and false round-trip
  - a uint16_t-backed enum round-trips
  - an int32_t-backed enum with a negative value round-trips
*/
bool
tests_decode_roundtrip_bool_enum()
{
    D_DE_CHECK(rt_check<bool>(true));
    D_DE_CHECK(rt_check<bool>(false));

    D_DE_CHECK(rt_check<DDecEnumU16>(DDecEnumU16::value));
    D_DE_CHECK(rt_check<DDecEnumI32>(DDecEnumI32::value));

    return true;
}

/*
tests_decode_roundtrip_member
  a custom leaf's own surfaces invert each other through the medium
  Tests the following:
  - encoding then decoding a custom leaf recovers its payload
  - the round trip holds for several payload values including the extremes
*/
bool
tests_decode_roundtrip_member()
{
    const re_std::uint32_t _values[] =
        { 0x00000000u, 0x0000002Au, 0xDEADBEEFu, 0xFFFFFFFFu };

    for (std::size_t _i = 0; _i < (sizeof(_values) / sizeof(_values[0])); ++_i)
    {
        DDecodeResult<DRtLeaf> _r =
            decode<DRtLeaf>(encode(DRtLeaf(_values[_i])));
        D_DE_CHECK(_r.m_ok);
        D_DE_CHECK(_r.m_value.m_payload == _values[_i]);
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
