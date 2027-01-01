/*******************************************************************************
* djinterp [binary]                                      encode_tests_medium.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/encode_tests_medium.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "encode_tests.hpp"  // corresponding header
// std
#include <type_traits>  // std::is_same, std::is_signed
#include <vector>       // std::vector
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TESTING

/*
tests_encode_medium_types
  the three medium type aliases are exactly what the model's B* requires
  Tests the following:
  - byte is an unsigned octet (unsigned char, one byte wide)
  - DByteString is the flat run of bytes std::vector<byte>
  - DEncodeLengthType is an 8-byte unsigned integer (the leading-count width)
  - a DByteString composes from byte values and reads them back in order
*/
bool
tests_encode_medium_types()
{
    // byte: one unsigned octet
    D_EN_CHECK((std::is_same<DByte, unsigned char>::value));
    D_EN_CHECK(sizeof(DByte) == 1);
    D_EN_CHECK(!std::is_signed<DByte>::value);

    // DByteString: the concrete B* - a growable run of bytes
    D_EN_CHECK((std::is_same<DByteString, std::vector<DByte>>::value));

    // DEncodeLengthType: the width-fixed unsigned leading count
    D_EN_CHECK((std::is_same<DEncodeLengthType, re_std::uint64_t>::value));
    D_EN_CHECK(sizeof(DEncodeLengthType) == 8);
    D_EN_CHECK(!std::is_signed<DEncodeLengthType>::value);

    // a DByteString carries byte values in order
    DByteString _b;
    _b.push_back(static_cast<DByte>(0x01));
    _b.push_back(static_cast<DByte>(0xFE));
    D_EN_CHECK(_b.size() == 2);
    D_EN_CHECK(_b[0] == static_cast<DByte>(0x01));
    D_EN_CHECK(_b[1] == static_cast<DByte>(0xFE));

    return true;
}

NS_END  // testing
NS_END  // djinterp
