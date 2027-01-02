/*******************************************************************************
* djinterp [binary]                              encode_options_tests_leaves.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/encode_options_tests_leaves.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "encode_options_tests.hpp"  // corresponding header
// djinterp
#include "../../../../inc/djinterp/cpp/binary/encode.hpp"  // enc_tau,
                                                           // the reference
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                           // re_std::uint32_t,
                                                           // re_std::int16_t,
                                                           // re_std::int32_t,
                                                           // re_std::uint8_t,
                                                           // re_std::int64_t


NS_DJINTERP
NS_TESTING

/*
tests_encode_options_leaf_bool
  the bool leaf is one byte, 0 or 1, regardless of byte order
  Tests the following:
  - encode_leaf<big>(true/false) is 0x01 / 0x00
  - encode_leaf<little> gives the same single byte (order cannot reorder one
    byte)
  - the leaf writes through a minimal push_back sink as well
*/
bool
tests_encode_options_leaf_bool()
{
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(true) == DByteString{ 0x01 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(false) == DByteString{ 0x00 }));
    D_EO_CHECK(
        (encode_leaf<DSerialEndian::little>(true) == DByteString{ 0x01 }));
    D_EO_CHECK(
        (encode_leaf<DSerialEndian::little>(false) == DByteString{ 0x00 }));

    DEoSink _s;
    encode_leaf_into<DSerialEndian::little>(_s,
                                            true);
    D_EO_CHECK((_s.m_data == DByteString{ 0x01 }));

    return true;
}

/*
tests_encode_options_leaf_integrals
  integrals are written at their natural width in the chosen byte order
  Tests the following:
  - a multi-byte unsigned value reverses byte order between big and little
  - a signed value's two's-complement pattern reverses likewise
  - a one-byte value is identical under either order
  - INT32_MIN under little-endian is the byte-reversed big-endian field
*/
bool
tests_encode_options_leaf_integrals()
{
    // unsigned, order reverses
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(
        static_cast<re_std::uint16_t>(0x1234)) == DByteString{ 0x12, 0x34 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(
                    static_cast<re_std::uint16_t>(0x1234)) ==
                DByteString{ 0x34, 0x12 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(static_cast<re_std::uint32_t>(
        0xDEADBEEF)) == DByteString{ 0xDE, 0xAD, 0xBE, 0xEF }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(
                    static_cast<re_std::uint32_t>(0xDEADBEEF)) ==
                DByteString{ 0xEF, 0xBE, 0xAD, 0xDE }));

    // signed, order reverses
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(
        static_cast<re_std::int16_t>(-2)) == DByteString{ 0xFF, 0xFE }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(
        static_cast<re_std::int16_t>(-2)) == DByteString{ 0xFE, 0xFF }));
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(
                    static_cast<re_std::int32_t>(-2147483647 - 1)) ==
                DByteString{ 0x80, 0x00, 0x00, 0x00 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(
                    static_cast<re_std::int32_t>(-2147483647 - 1)) ==
                DByteString{ 0x00, 0x00, 0x00, 0x80 }));

    // one byte is order-invariant
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(
        static_cast<re_std::uint8_t>(0xFF)) == DByteString{ 0xFF }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(
        static_cast<re_std::uint8_t>(0xFF)) == DByteString{ 0xFF }));

    // an all-ones 64-bit value is eight 0xFF bytes under either order
    D_EO_CHECK(
        (encode_leaf<DSerialEndian::big>(static_cast<re_std::int64_t>(-1)) ==
         DByteString{ 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }));
    D_EO_CHECK(
        (encode_leaf<DSerialEndian::little>(static_cast<re_std::int64_t>(-1)) ==
         DByteString{ 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }));

    return true;
}

/*
tests_encode_options_leaf_enums
  an enum is written as its underlying integer in the chosen byte order
  Tests the following:
  - a uint16_t-backed enum reverses byte order between big and little
  - an int32_t-backed enum's negative pattern reverses likewise
*/
bool
tests_encode_options_leaf_enums()
{
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(DEoEnumU16::value)
                == DByteString{ 0x12, 0x34 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(DEoEnumU16::value)
                == DByteString{ 0x34, 0x12 }));

    D_EO_CHECK((encode_leaf<DSerialEndian::big>(DEoEnumI32::value)
                == DByteString{ 0xFF, 0xFE, 0x1D, 0xC0 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(DEoEnumI32::value)
                == DByteString{ 0xC0, 0x1D, 0xFE, 0xFF }));

    return true;
}

/*
tests_encode_options_leaf_floating
  a 4-/8-byte float is written through its bit pattern in the chosen byte order
  Tests the following:
  - float 1.0 / -2.0 reverse byte order between big and little
  - double 1.0 reverses likewise across all eight bytes
  - both the 4- and 8-byte writer branches are exercised under each order
*/
bool
tests_encode_options_leaf_floating()
{
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(1.0f)
                == DByteString{ 0x3F, 0x80, 0x00, 0x00 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(1.0f)
                == DByteString{ 0x00, 0x00, 0x80, 0x3F }));
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(-2.0f)
                == DByteString{ 0xC0, 0x00, 0x00, 0x00 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(-2.0f)
                == DByteString{ 0x00, 0x00, 0x00, 0xC0 }));

    D_EO_CHECK((encode_leaf<DSerialEndian::big>(1.0) ==
                DByteString{ 0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(1.0) ==
                DByteString{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x3F }));

    return true;
}

/*
tests_encode_options_leaf_member
  a custom leaf owns its byte layout - the byte order option does not touch it
  Tests the following:
  - the custom leaf emits its three-byte signature under big-endian
  - it emits the identical signature under little-endian (order is not applied)
  - it writes through a minimal push_back sink
*/
bool
tests_encode_options_leaf_member()
{
    D_EO_CHECK((encode_leaf<DSerialEndian::big>(DEoCustomLeaf{})
                == DByteString{ 0xAB, 0xCD, 0xEF }));
    D_EO_CHECK((encode_leaf<DSerialEndian::little>(DEoCustomLeaf{})
                == DByteString{ 0xAB, 0xCD, 0xEF }));

    DEoSink _s;
    encode_leaf_into<DSerialEndian::big>(_s,
                                         DEoCustomLeaf{});
    D_EO_CHECK((_s.m_data == DByteString{ 0xAB, 0xCD, 0xEF }));

    return true;
}

/*
tests_encode_options_big_matches_encode
  encode_leaf<big> reproduces encode.hpp's fixed enc_tau byte for byte
  Tests the following:
  - the big-endian parameterised path equals encode(value) for a bool
  - it equals encode(value) for an unsigned and a signed integral
  - it equals encode(value) for an enum and for a float and a double
  - (the fixed encoder is exactly the big-endian instance of this one)
*/
bool
tests_encode_options_big_matches_encode()
{
    D_EO_CHECK(encode_leaf<DSerialEndian::big>(true) == encode(true));
    D_EO_CHECK(encode_leaf<DSerialEndian::big>(
                   static_cast<re_std::uint32_t>(0xDEADBEEF)) ==
               encode(static_cast<re_std::uint32_t>(0xDEADBEEF)));
    D_EO_CHECK(encode_leaf<DSerialEndian::big>(
                   static_cast<re_std::int32_t>(-2147483647 - 1)) ==
               encode(static_cast<re_std::int32_t>(-2147483647 - 1)));
    D_EO_CHECK(encode_leaf<DSerialEndian::big>(DEoEnumI32::value)
               == encode(DEoEnumI32::value));
    D_EO_CHECK(encode_leaf<DSerialEndian::big>(1.0f) == encode(1.0f));
    D_EO_CHECK(encode_leaf<DSerialEndian::big>(0.5) == encode(0.5));

    return true;
}

NS_END  // testing
NS_END  // djinterp
