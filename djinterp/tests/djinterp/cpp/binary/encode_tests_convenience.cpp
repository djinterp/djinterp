/*******************************************************************************
* djinterp [binary]                                 encode_tests_convenience.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/encode_tests_convenience.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "encode_tests.hpp"  // corresponding header
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                           // re_std::int32_t


NS_DJINTERP
NS_TESTING

/*
tests_encode_convenience
  encode(value) is enc_tau realised as a total map to a fresh DByteString
  Tests the following:
  - encode returns a DByteString holding exactly what encode_into would append
  - it allocates a fresh buffer each call (successive calls do not accumulate)
  - it agrees with encode_into across the leaf families (bool, integral, float,
    enum, member surface)
  - encoding a value into an empty buffer and calling encode give equal results
*/
bool
tests_encode_convenience()
{
    // a fresh buffer each call - no accumulation across calls
    const DByteString _first  = encode(static_cast<re_std::uint16_t>(0x1234));
    const DByteString _second = encode(static_cast<re_std::uint16_t>(0x1234));
    D_EN_CHECK((_first == DByteString{ 0x12, 0x34 }));
    D_EN_CHECK((_second == DByteString{ 0x12, 0x34 }));
    D_EN_CHECK(_first.size() == 2);

    // encode agrees with a manual encode_into into an empty buffer, per family
    {
        DByteString _manual;
        encode_into(_manual,
                    true);
        D_EN_CHECK(encode(true) == _manual);
    }
    {
        DByteString _manual;
        encode_into(_manual,
                    static_cast<re_std::int32_t>(-2147483647 - 1));
        D_EN_CHECK(encode(static_cast<re_std::int32_t>(-2147483647 - 1)) ==
                   _manual);
    }
    {
        DByteString _manual;
        encode_into(_manual,
                    0.5);
        D_EN_CHECK(encode(0.5) == _manual);
    }
    {
        DByteString _manual;
        encode_into(_manual,
                    DEncEnumU16::value);
        D_EN_CHECK(encode(DEncEnumU16::value) == _manual);
    }
    {
        DByteString _manual;
        encode_into(_manual,
                    DEncCustomLeaf{});
        D_EN_CHECK(encode(DEncCustomLeaf{}) == _manual);
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
