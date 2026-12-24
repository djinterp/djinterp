/*******************************************************************************
* djinterp [text]                                              utf_tests_codec.c
*
* The utf suite: every block. Expected bytes are written out as escapes, the
* maximal-subpart example is the Unicode Standard's own (section 3.9, table
* 3-8), and transcoded text is collected through a buffer sink, so that the
* sinks a caller would use are the ones tested.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/unicode/utf_tests_codec.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./utf_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp
#include <wchar.h>   // wchar_t, WCHAR_MAX
// djinterp
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"        // d_utf8_*
#include "../../../../../inc/djinterp/c/util/sink_common.h"        // sinks
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// D_INTERNAL_UTF_TEXT
//   macro: a string literal and its length less its NUL, as two arguments.
// A macro because sizeof must see the literal itself: a function would get
// a pointer, and lose the length of a literal with a NUL inside it.
#define D_INTERNAL_UTF_TEXT(_literal)                                         \
    (_literal), (sizeof(_literal) - 1u)

/**
 * @brief Whether a sequence decodes, as the flags allow, to a code point in a
 *        number of bytes.
 *
 * @param[in] _text    the bytes.
 * @param[in] _length  how many.
 * @param[in] _flags   the decoder's flags.
 * @param[in] _used    the bytes it should use; 0 for a refusal.
 * @param[in] _value   the code point it should give, where it gives one.
 * @return true when it does.
 */
static bool
d_internal_decodes(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    size_t      _used,
    uint32_t    _value
)
{
    uint32_t     code_point = 0xFFFFFFFFu;
    const size_t used       = d_utf8_decode_ex(_text,
                                               _length,
                                               _flags,
                                               &code_point);

    return ( (used == _used) &&
             ( (_used == 0u) ||
               (code_point == _value) ) );
}

/**
 * @brief Whether a code point encodes, as the flags allow, to given bytes.
 *
 * @param[in] _code_point  the code point.
 * @param[in] _flags       the encoder's flags.
 * @param[in] _bytes       the bytes it should give.
 * @param[in] _length      how many; 0 for a refusal.
 * @return true when it does.
 */
static bool
d_internal_encodes(
    uint32_t    _code_point,
    unsigned    _flags,
    const char* _bytes,
    size_t      _length
)
{
    char         out[D_UTF8_MAX_BYTES] = { '\0', '\0', '\0', '\0' };
    const size_t length                = d_utf8_encode_ex(_code_point,
                                                          _flags,
                                                          out);

    return ( (length == _length) &&
             (memcmp(out,
                     _bytes,
                     _length) == 0) );
}

/**
 * @brief Whether a buffer sink's record holds given bytes and no more.
 *
 * @param[in] _buffer  the record.
 * @param[in] _bytes   the bytes expected.
 * @param[in] _length  how many.
 * @return true when it does, and nothing overflowed.
 */
static bool
d_internal_holds(
    const struct dj_pack_buffer_sink* _buffer,
    const char*                       _bytes,
    size_t                            _length
)
{
    return ( (!_buffer->overflow)           &&
             (_buffer->written == _length)  &&
             (memcmp(_buffer->buffer,
                     _bytes,
                     _length) == 0) );
}

/**
 * @brief A sink's write that takes nothing.
 *
 * @param[in] _context  unused.
 * @param[in] _data     unused.
 * @param[in] _size     unused.
 * @return 0: no byte taken.
 */
static size_t
d_internal_refuse(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    (void)_context;
    (void)_data;
    (void)_size;

    return 0u;
}

/*
d_tests_utf_decode_table
  Decoding at each of Table 3-7's boundaries.
  Tests the following:
  - the first and last sequence of every row decode to their code points
  - C0, C1 and F5 to FF begin nothing; a lone continuation byte is refused
  - a second byte just outside its row's range is refused: E0 9F, F0 8F, F4 90
  - a sequence cut short is refused, and NULL or no bytes give 0
*/
bool
d_tests_utf_decode_table(void)
{
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\x00"),
                                     0u,
                                     1u,
                                     0x00u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\x7F"),
                                     0u,
                                     1u,
                                     0x7Fu));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xC2\x80"),
                                     0u,
                                     2u,
                                     0x80u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xDF\xBF"),
                                     0u,
                                     2u,
                                     0x7FFu));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xE0\xA0\x80"),
                                     0u,
                                     3u,
                                     0x800u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xED\x9F\xBF"),
                                     0u,
                                     3u,
                                     0xD7FFu));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xEE\x80\x80"),
                                     0u,
                                     3u,
                                     0xE000u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xEF\xBF\xBF"),
                                     0u,
                                     3u,
                                     0xFFFFu));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xF0\x90\x80\x80"),
                                     0u,
                                     4u,
                                     0x10000u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xF4\x8F\xBF\xBF"),
                                     0u,
                                     4u,
                                     0x10FFFFu));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xC0\x80"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xC1\xBF"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xF5\x80\x80\x80"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xFF"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\x80"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xE0\x9F\xBF"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xF0\x8F\xBF\xBF"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xF4\x90\x80\x80"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xE2\x82"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xE2\x82\x41"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(NULL,
                                     3u,
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes("a",
                                     0u,
                                     0u,
                                     0u,
                                     0u));

    return true;
}

/*
d_tests_utf_decode_surrogates
  Decoding surrogates.
  Tests the following:
  - ED A0 80 and ED BF BF are refused by the strict decoder
  - with D_UTF_ALLOW_SURROGATES they are U+D800 and U+DFFF, as WTF-8 has them
  - the allowance widens nothing else: E0 9F BF is still refused
*/
bool
d_tests_utf_decode_surrogates(void)
{
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xED\xA0\x80"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xED\xBF\xBF"),
                                     0u,
                                     0u,
                                     0u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xED\xA0\x80"),
                                     D_UTF_ALLOW_SURROGATES,
                                     3u,
                                     0xD800u));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xED\xBF\xBF"),
                                     D_UTF_ALLOW_SURROGATES,
                                     3u,
                                     0xDFFFu));
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xE0\x9F\xBF"),
                                     D_UTF_ALLOW_SURROGATES,
                                     0u,
                                     0u));

    return true;
}

/*
d_tests_utf_decode_replace
  Replacing what is not well-formed.
  Tests the following:
  - the Standard's example 61 F1 80 80 E1 80 C2 62 80 63 80 BF 64 decodes to
    a, three U+FFFD, b, one, c, two, d: one for each maximal subpart
  - a surrogate's subpart is its lead alone under the strict ranges
*/
bool
d_tests_utf_decode_replace(void)
{
    const char     text[]     = "\x61\xF1\x80\x80\xE1\x80\xC2\x62\x80\x63\x80"
                                "\xBF\x64";
    const uint32_t expected[] = { 0x61u, 0xFFFDu, 0xFFFDu, 0xFFFDu, 0x62u,
                                  0xFFFDu, 0x63u, 0xFFFDu, 0xFFFDu, 0x64u };
    const size_t   length     = sizeof(text) - 1u;
    size_t         at         = 0u;
    size_t         count      = 0u;
    bool           same       = true;

    // each code point, replacement or not, against the Standard's
    while ( (at < length) &&
            (count < D_ARRAY_COUNT(expected)) )
    {
        uint32_t     code_point = 0u;
        const size_t used       = d_utf8_decode_ex(text + at,
                                                   length - at,
                                                   D_UTF_REPLACE,
                                                   &code_point);

        same   = ( (same)       &&
                   (used > 0u)  &&
                   (code_point == expected[count]) );
        at    += (used > 0u) ? used : 1u;
        count += 1u;
    }

    D_TEST_EXPECT(same);
    D_TEST_EXPECT(count == D_ARRAY_COUNT(expected));
    D_TEST_EXPECT(at == length);
    D_TEST_EXPECT(d_utf8_count(text,
                               length,
                               D_UTF_REPLACE) == 10u);
    D_TEST_EXPECT(d_internal_decodes(D_INTERNAL_UTF_TEXT("\xED\xA0\x80"),
                                     D_UTF_REPLACE,
                                     1u,
                                     0xFFFDu));

    return true;
}

/*
d_tests_utf_encode
  Encoding.
  Tests the following:
  - the first and last code point of each length encode as Table 3-7 has it
  - a surrogate is refused, written in three bytes where allowed, and U+FFFD
    where replaced; a value past U+10FFFF is refused or replaced
  - the encoded lengths agree
*/
bool
d_tests_utf_encode(void)
{
    D_TEST_EXPECT(d_internal_encodes(0x41u,
                                     0u,
                                     "A",
                                     1u));
    D_TEST_EXPECT(d_internal_encodes(0x80u,
                                     0u,
                                     "\xC2\x80",
                                     2u));
    D_TEST_EXPECT(d_internal_encodes(0x7FFu,
                                     0u,
                                     "\xDF\xBF",
                                     2u));
    D_TEST_EXPECT(d_internal_encodes(0x800u,
                                     0u,
                                     "\xE0\xA0\x80",
                                     3u));
    D_TEST_EXPECT(d_internal_encodes(0xFFFFu,
                                     0u,
                                     "\xEF\xBF\xBF",
                                     3u));
    D_TEST_EXPECT(d_internal_encodes(0x10000u,
                                     0u,
                                     "\xF0\x90\x80\x80",
                                     4u));
    D_TEST_EXPECT(d_internal_encodes(0x10FFFFu,
                                     0u,
                                     "\xF4\x8F\xBF\xBF",
                                     4u));
    D_TEST_EXPECT(d_internal_encodes(0xD800u,
                                     0u,
                                     "",
                                     0u));
    D_TEST_EXPECT(d_internal_encodes(0xD800u,
                                     D_UTF_ALLOW_SURROGATES,
                                     "\xED\xA0\x80",
                                     3u));
    D_TEST_EXPECT(d_internal_encodes(0xDFFFu,
                                     D_UTF_REPLACE,
                                     "\xEF\xBF\xBD",
                                     3u));
    D_TEST_EXPECT(d_internal_encodes(0x110000u,
                                     D_UTF_ALLOW_SURROGATES,
                                     "",
                                     0u));
    D_TEST_EXPECT(d_internal_encodes(0x110000u,
                                     D_UTF_REPLACE,
                                     "\xEF\xBF\xBD",
                                     3u));
    D_TEST_EXPECT(d_utf8_encoded_length(0x7Fu) == 1u);
    D_TEST_EXPECT(d_utf8_encoded_length(0x7FFu) == 2u);
    D_TEST_EXPECT(d_utf8_encoded_length(0xFFFFu) == 3u);
    D_TEST_EXPECT(d_utf8_encoded_length(0x10FFFFu) == 4u);
    D_TEST_EXPECT(d_utf8_encoded_length(0xDC00u) == 0u);
    D_TEST_EXPECT(d_utf8_encoded_length(0x110000u) == 0u);

    return true;
}

/*
d_tests_utf_spans
  Whole spans.
  Tests the following:
  - a well-formed span is valid, its whole length its valid prefix, and its
    count its code points; an empty span is valid and counts 0
  - an ill-formed span's valid prefix stops before the first bad sequence,
    and its count is D_UTF_NPOS unless replaced
*/
bool
d_tests_utf_spans(void)
{
    D_TEST_EXPECT(d_utf8_is_valid(D_INTERNAL_UTF_TEXT("a\xC3\xA9\xE2\x82\xAC"
                                                      "\xF0\x9F\x98\x80")));
    D_TEST_EXPECT(d_utf8_count(D_INTERNAL_UTF_TEXT("a\xC3\xA9\xE2\x82\xAC"
                                                   "\xF0\x9F\x98\x80"),
                               0u) == 4u);
    D_TEST_EXPECT(d_utf8_is_valid(NULL,
                                  0u));
    D_TEST_EXPECT(d_utf8_count("",
                               0u,
                               0u) == 0u);
    D_TEST_EXPECT(!d_utf8_is_valid(D_INTERNAL_UTF_TEXT("ab\xC3")));
    D_TEST_EXPECT(d_utf8_valid_length(D_INTERNAL_UTF_TEXT("ab\xC3")) == 2u);
    D_TEST_EXPECT(d_utf8_valid_length(D_INTERNAL_UTF_TEXT("\xC3\xA9\xFF"
                                                          "z")) == 2u);
    D_TEST_EXPECT(d_utf8_count(D_INTERNAL_UTF_TEXT("ab\xC3"),
                               0u) == D_UTF_NPOS);
    D_TEST_EXPECT(d_utf8_count(D_INTERNAL_UTF_TEXT("ab\xC3"),
                               D_UTF_REPLACE) == 3u);

    return true;
}

/*
d_tests_utf_round_trip
  Every scalar value.
  Tests the following:
  - each, encoded in UTF-8, decodes to itself in as many bytes
  - each, encoded in UTF-16, decodes to itself in as many units
*/
bool
d_tests_utf_round_trip(void)
{
    bool utf8  = true;
    bool utf16 = true;

    // every code point, the surrogates passed over
    for (uint32_t code_point = 0u;
         code_point <= D_UTF_MAX_CODE_POINT;
         ++code_point)
    {
        // a surrogate is no scalar value
        if (d_utf_is_surrogate(code_point))
        {
            continue;
        }

        char         bytes[D_UTF8_MAX_BYTES];  // filled before it is read
        uint16_t     units[2];
        uint32_t     back8  = 0u;
        uint32_t     back16 = 0u;
        const size_t length = d_utf8_encode(code_point,
                                            bytes);
        const size_t count  = d_utf16_encode(code_point,
                                             units);

        utf8  = ( (utf8)                             &&
                  (length > 0u)                      &&
                  (d_utf8_decode(bytes,
                                 length,
                                 &back8) == length)  &&
                  (back8 == code_point) );
        utf16 = ( (utf16)                             &&
                  (count > 0u)                        &&
                  (d_utf16_decode(units,
                                  count,
                                  0u,
                                  &back16) == count)  &&
                  (back16 == code_point) );
    }

    D_TEST_EXPECT(utf8);
    D_TEST_EXPECT(utf16);

    return true;
}

/*
d_tests_utf_utf16_units
  Decoding UTF-16 units.
  Tests the following:
  - a unit outside the surrogates is itself; a high then a low is a pair
  - a lone high one, at the end or before another unit, and a lone low one,
    are refused, given as themselves where allowed, or replaced
*/
bool
d_tests_utf_utf16_units(void)
{
    const uint16_t pair[2]  = { 0xD83Du, 0xDE00u };
    const uint16_t high[2]  = { 0xD83Du, 0x0041u };
    const uint16_t low[1]   = { 0xDE00u };
    uint32_t       value    = 0u;

    D_TEST_EXPECT( (d_utf16_decode(pair,
                                   2u,
                                   0u,
                                   &value) == 2u)  &&
                   (value == 0x1F600u) );
    D_TEST_EXPECT(d_utf16_decode(pair,
                                 1u,
                                 0u,
                                 &value) == 0u);
    D_TEST_EXPECT(d_utf16_decode(high,
                                 2u,
                                 0u,
                                 &value) == 0u);
    D_TEST_EXPECT( (d_utf16_decode(high,
                                   2u,
                                   D_UTF_ALLOW_SURROGATES,
                                   &value) == 1u)  &&
                   (value == 0xD83Du) );
    D_TEST_EXPECT( (d_utf16_decode(low,
                                   1u,
                                   D_UTF_REPLACE,
                                   &value) == 1u)  &&
                   (value == 0xFFFDu) );
    D_TEST_EXPECT( (d_utf16_decode(high + 1,
                                   1u,
                                   0u,
                                   &value) == 1u)  &&
                   (value == 0x41u) );

    return true;
}

/*
d_tests_utf_from_utf16
  Writing UTF-16 as UTF-8.
  Tests the following:
  - text with a pair writes as UTF-8 through a buffer sink
  - an unpaired surrogate fails strictly, after what came before it
  - it writes as WTF-8 where allowed, and as U+FFFD where replaced
  - a buffer with too little room counts what it needed, as buffer sinks do
  - a sink that takes nothing fails as the sink's failure
*/
bool
d_tests_utf_from_utf16(void)
{
    const uint16_t             good[3] = { 0x0041u, 0xD83Du, 0xDE00u };
    const uint16_t             bad[2]  = { 0x0041u, 0xDC00u };
    unsigned char              out[16];  // filled before it is read
    unsigned char              tiny[2];  // filled before it is read
    struct dj_pack_buffer_sink buffer;  // filled before it is read
    const struct dj_pack_sink  refusing = { d_internal_refuse,
                                            NULL };

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16(good,
                                    3u,
                                    0u,
                                    d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_OK);
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   "A\xF0\x9F\x98\x80",
                                   5u));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16(bad,
                                    2u,
                                    0u,
                                    d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_ILL_FORMED);
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   "A",
                                   1u));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16(bad,
                                    2u,
                                    D_UTF_ALLOW_SURROGATES,
                                    d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_OK);
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   "A\xED\xB0\x80",
                                   4u));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16(bad,
                                    2u,
                                    D_UTF_REPLACE,
                                    d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_OK);
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   "A\xEF\xBF\xBD",
                                   4u));

    d_pack_buffer_sink_init(&buffer,
                            tiny,
                            sizeof(tiny));
    D_TEST_EXPECT(d_utf8_from_utf16(good,
                                    3u,
                                    0u,
                                    d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_OK);
    D_TEST_EXPECT( (buffer.overflow)  &&
                   (buffer.needed == 5u) );
    D_TEST_EXPECT(d_utf8_from_utf16(good,
                                    3u,
                                    0u,
                                    refusing) == D_UTF_SINK_FAILED);

    return true;
}

/*
d_tests_utf_from_utf16_bytes
  Reading UTF-16 bytes.
  Tests the following:
  - little-endian and big-endian bytes give the same UTF-8
  - a high surrogate before a unit that is no low one is unpaired, and that
    unit is still read
  - a high surrogate at the very end is unpaired
  - an odd byte at the end is refused, or replaced
*/
bool
d_tests_utf_from_utf16_bytes(void)
{
    const unsigned char        little[6] = { 0x41u, 0x00u, 0x3Du, 0xD8u,
                                             0x00u, 0xDEu };
    const unsigned char        big[6]    = { 0x00u, 0x41u, 0xD8u, 0x3Du,
                                             0xDEu, 0x00u };
    const unsigned char        broken[7] = { 0x3Du, 0xD8u, 0x42u, 0x00u,
                                             0x3Du, 0xD8u, 0x43u };
    unsigned char              out[24];  // filled before it is read
    struct dj_pack_buffer_sink buffer;  // filled before it is read

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16_bytes(little,
                                          6u,
                                          false,
                                          0u,
                                          d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_OK);
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   "A\xF0\x9F\x98\x80",
                                   5u));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16_bytes(big,
                                          6u,
                                          true,
                                          0u,
                                          d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_OK);
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   "A\xF0\x9F\x98\x80",
                                   5u));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16_bytes(broken,
                                          7u,
                                          false,
                                          D_UTF_REPLACE,
                                          d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_OK);
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   "\xEF\xBF\xBD" "B\xEF\xBF\xBD"
                                   "\xEF\xBF\xBD",
                                   10u));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_utf8_from_utf16_bytes(little,
                                          5u,
                                          false,
                                          0u,
                                          d_pack_sink_from_buffer(&buffer)) ==
                  D_UTF_ILL_FORMED);

    return true;
}

/*
d_tests_utf_to_utf16
  Writing UTF-8 as UTF-16 and wchar_t.
  Tests the following:
  - measured with no array, then written: a pair past the basic plane
  - the count is the whole text's, though the room given cuts what is written
  - ill-formed text is D_UTF_NPOS, or replaced
  - wchar_t takes a pair only where it has 16 bits
*/
bool
d_tests_utf_to_utf16(void)
{
    const char     text[]   = "A\xF0\x9F\x98\x80";
    uint16_t       units[4] = { 0u, 0u, 0u, 0u };
    wchar_t        wide[4]  = { 0, 0, 0, 0 };
    const size_t   wanted   = (WCHAR_MAX <= 0xFFFF) ? 3u : 2u;

    D_TEST_EXPECT(d_utf8_to_utf16(text,
                                  5u,
                                  0u,
                                  NULL,
                                  0u) == 3u);
    D_TEST_EXPECT(d_utf8_to_utf16(text,
                                  5u,
                                  0u,
                                  units,
                                  4u) == 3u);
    D_TEST_EXPECT( (units[0] == 0x0041u)  &&
                   (units[1] == 0xD83Du)  &&
                   (units[2] == 0xDE00u)  &&
                   (units[3] == 0u) );
    units[1] = 0u;
    D_TEST_EXPECT(d_utf8_to_utf16(text,
                                  5u,
                                  0u,
                                  units,
                                  1u) == 3u);
    D_TEST_EXPECT(units[1] == 0u);
    D_TEST_EXPECT(d_utf8_to_utf16("a\xFF",
                                  2u,
                                  0u,
                                  NULL,
                                  0u) == D_UTF_NPOS);
    D_TEST_EXPECT(d_utf8_to_utf16("a\xFF",
                                  2u,
                                  D_UTF_REPLACE,
                                  units,
                                  4u) == 2u);
    D_TEST_EXPECT(units[1] == 0xFFFDu);
    D_TEST_EXPECT(d_utf8_to_wide(text,
                                 5u,
                                 0u,
                                 wide,
                                 4u) == wanted);
    D_TEST_EXPECT(wide[0] == (wchar_t)0x41);

    return true;
}

/*
d_tests_utf_bom
  Byte-order marks.
  Tests the following:
  - EF BB BF is UTF-8's, three bytes; FF FE and FE FF UTF-16's, two
  - too few bytes, other bytes, and NULL with no size are none
*/
bool
d_tests_utf_bom(void)
{
    enum dj_utf_bom kind = D_UTF_BOM_NONE;

    D_TEST_EXPECT( (d_utf_bom_detect("\xEF\xBB\xBFx",
                                     4u,
                                     &kind) == 3u)  &&
                   (kind == D_UTF_BOM_UTF8) );
    D_TEST_EXPECT( (d_utf_bom_detect("\xFF\xFE",
                                     2u,
                                     &kind) == 2u)  &&
                   (kind == D_UTF_BOM_UTF16_LE) );
    D_TEST_EXPECT( (d_utf_bom_detect("\xFE\xFF\x00",
                                     3u,
                                     &kind) == 2u)  &&
                   (kind == D_UTF_BOM_UTF16_BE) );
    D_TEST_EXPECT( (d_utf_bom_detect("\xEF\xBB",
                                     2u,
                                     &kind) == 0u)  &&
                   (kind == D_UTF_BOM_NONE) );
    D_TEST_EXPECT(d_utf_bom_detect("ab",
                                   2u,
                                   NULL) == 0u);
    D_TEST_EXPECT(d_utf_bom_detect(NULL,
                                   0u,
                                   &kind) == 0u);

    return true;
}
