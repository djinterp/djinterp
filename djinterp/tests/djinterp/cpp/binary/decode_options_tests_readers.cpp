/*******************************************************************************
* djinterp [binary]                             decode_options_tests_readers.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/decode_options_tests_readers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "decode_options_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TESTING

/*
tests_decode_options_get_uint
  get_uint<E> reads a fixed-width scalar in the chosen byte order
  Tests the following:
  - big-endian reassembles most-significant byte first at widths 1/2/4/8
  - little-endian reassembles least-significant byte first
  - a width greater than 8 is refused, leaving the reader good and unconsumed
  - an underflowing width fails and leaves the reader bad
*/
bool
tests_decode_options_get_uint()
{
    // big-endian
    {
        const DByteString _b = { 0x12, 0x34 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(djinterp::internal::get_uint<DSerialEndian::big>(_r,
                                                                    2,
                                                                    _v));
        D_DO_CHECK(_v == 0x1234u);
    }
    {
        const DByteString _b = { 0xDE, 0xAD, 0xBE, 0xEF };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(djinterp::internal::get_uint<DSerialEndian::big>(_r,
                                                                    4,
                                                                    _v));
        D_DO_CHECK(_v == 0xDEADBEEFu);
    }
    // little-endian
    {
        const DByteString _b = { 0x34, 0x12 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(djinterp::internal::get_uint<DSerialEndian::little>(_r,
                                                                       2,
                                                                       _v));
        D_DO_CHECK(_v == 0x1234u);
    }
    {
        const DByteString _b = { 0xEF, 0xBE, 0xAD, 0xDE };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(djinterp::internal::get_uint<DSerialEndian::little>(_r,
                                                                       4,
                                                                       _v));
        D_DO_CHECK(_v == 0xDEADBEEFu);
    }
    // width 1 identical, width 8 both orders
    {
        const DByteString _b = { 0x2A };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(djinterp::internal::get_uint<DSerialEndian::little>(_r,
                                                                       1,
                                                                       _v));
        D_DO_CHECK(_v == 0x2Au);
    }
    {
        const DByteString _b =
            { 0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(djinterp::internal::get_uint<DSerialEndian::little>(_r,
                                                                       8,
                                                                       _v));
        D_DO_CHECK(_v == 0x0102030405060708ull);
    }
    // width > 8: refused, reader good and unconsumed
    {
        const DByteString _b =
            { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(!djinterp::internal::get_uint<DSerialEndian::big>(_r,
                                                                     9,
                                                                     _v));
        D_DO_CHECK(_r.good());
        D_DO_CHECK(_r.remaining() == 9);
    }
    // underflow: bad reader
    {
        const DByteString _b = { 0x01, 0x02 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(!djinterp::internal::get_uint<DSerialEndian::little>(_r,
                                                                        4,
                                                                        _v));
        D_DO_CHECK(!_r.good());
    }

    return true;
}

/*
tests_decode_options_get_varint
  get_varint reads an unsigned LEB128 and rejects malformed input
  Tests the following:
  - single- and multi-group values decode (0, 127, 128, 300, 16384)
  - the maximal ten-group value decodes to the full 64-bit maximum
  - a truncated varint (continuation bit with no successor) fails
  - an overlong varint (more groups than 64 bits allow) fails
*/
bool
tests_decode_options_get_varint()
{
    struct case_t
    {
        DByteString m_bytes;
        re_std::uint64_t m_value;
    };

    const case_t _cases[] =
    {
        { { 0x00 }, 0u },
        { { 0x7F }, 127u },
        { { 0x80, 0x01 }, 128u },
        { { 0xAC, 0x02 }, 300u },
        { { 0x80, 0x80, 0x01 }, 16384u },
        { { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01 },
          0xFFFFFFFFFFFFFFFFull },
    };

    for (std::size_t _i = 0; _i < (sizeof(_cases) / sizeof(_cases[0])); ++_i)
    {
        DByteReader _r(_cases[_i].m_bytes);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(djinterp::internal::get_varint(_r,
                                                  _v));
        D_DO_CHECK(_v == _cases[_i].m_value);
    }

    // truncated: a lone continuation byte has no successor
    {
        const DByteString _b = { 0x80 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(!djinterp::internal::get_varint(_r,
                                                   _v));
    }
    // overlong: ten continuation groups overrun the 64-bit budget
    {
        const DByteString _b =
            { 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK(!djinterp::internal::get_varint(_r,
                                                   _v));
    }

    return true;
}

/*
tests_decode_options_get_length
  get_length<L,E> reads the leading count per the length policy
  Tests the following:
  - u16 / u32 / u64 read a fixed 2/4/8-byte count in the chosen order
  - the fixed widths honour byte order (u16 big vs little)
  - varint self-delimits and ignores byte order
  - a truncated fixed width fails
*/
bool
tests_decode_options_get_length()
{
    // fixed widths, big-endian
    {
        const DByteString _b = { 0x00, 0x05 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK((djinterp::internal::get_length<DSerialLength::u16,
                                                   DSerialEndian::big>(_r,
                                                                       _v)));
        D_DO_CHECK(_v == 5u);
    }
    {
        const DByteString _b = { 0x00, 0x00, 0x00, 0x05 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK((djinterp::internal::get_length<DSerialLength::u32,
                                                   DSerialEndian::big>(_r,
                                                                       _v)));
        D_DO_CHECK(_v == 5u);
    }
    {
        const DByteString _b =
            { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK((djinterp::internal::get_length<DSerialLength::u64,
                                                   DSerialEndian::big>(_r,
                                                                       _v)));
        D_DO_CHECK(_v == 5u);
    }
    // fixed width honours byte order
    {
        const DByteString _b = { 0x05, 0x00 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK((djinterp::internal::get_length<DSerialLength::u16,
                                                   DSerialEndian::little>(_r,
                                                                          _v)));
        D_DO_CHECK(_v == 5u);
    }
    // varint self-delimits, order-independent
    {
        const DByteString _b = { 0xAC, 0x02 };
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK((djinterp::internal::get_length<DSerialLength::varint,
                                                   DSerialEndian::big>(_r,
                                                                       _v)));
        D_DO_CHECK(_v == 300u);
    }
    // truncated fixed width fails
    {
        const DByteString _b = { 0x00 };  // u16 needs two bytes
        DByteReader _r(_b);
        re_std::uint64_t _v = 0;
        D_DO_CHECK((!djinterp::internal::get_length<DSerialLength::u16,
                                                    DSerialEndian::big>(_r,
                                                                        _v)));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
