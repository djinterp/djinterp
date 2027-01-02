/*******************************************************************************
* djinterp [binary]                         decode_options_tests_convenience.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/decode_options_tests_convenience.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "decode_options_tests.hpp"  // corresponding header
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                           // re_std::uint8_t,
                                                           // re_std::uint32_t


NS_DJINTERP
NS_TESTING

/*
tests_decode_options_convenience
  decode_leaf<E>(DByteString) wraps a reader and reads one leaf from the front
  Tests the following:
  - a whole-buffer decode returns the leading value in the chosen order
  - only the leading leaf is consumed; trailing bytes are ignored
  - a too-short buffer fails with ok = false
  - the byte order reaches the result (the same bytes differ big vs little)
*/
bool
tests_decode_options_convenience()
{
    // whole-buffer decode, big-endian
    D_DO_CHECK((decode_leaf<DSerialEndian::big, re_std::uint16_t>(
                    DByteString{ 0x12, 0x34 })
                    .m_value == 0x1234u));
    // whole-buffer decode, little-endian
    D_DO_CHECK((decode_leaf<DSerialEndian::little, re_std::uint16_t>(
                    DByteString{ 0x34, 0x12 })
                    .m_value == 0x1234u));

    // leading leaf only - a trailing byte is left unread
    DDecodeResult<re_std::uint8_t> _lead =
        decode_leaf<DSerialEndian::big, re_std::uint8_t>(
            DByteString{ 0xAB, 0xCD });
    D_DO_CHECK(_lead.m_ok);
    D_DO_CHECK(_lead.m_value == 0xABu);

    // too short
    D_DO_CHECK((!decode_leaf<DSerialEndian::little, re_std::uint32_t>(
                     DByteString{ 0x01, 0x02 })
                     .m_ok));

    // the same two bytes decode to different values under the two orders
    const DByteString _b = { 0x12, 0x34 };
    D_DO_CHECK(
        decode_leaf<DSerialEndian::big, re_std::uint16_t>(_b).m_value !=
        decode_leaf<DSerialEndian::little, re_std::uint16_t>(_b).m_value);

    return true;
}

NS_END  // testing
NS_END  // djinterp
