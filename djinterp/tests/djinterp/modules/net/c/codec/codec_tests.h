/*******************************************************************************
* djinterp [net]                                                   codec_tests.h
*
* Tests of net's codec: the digests, HMAC, and the comparison and
* wiping that go with them; base64 in each of its variants; hex; ASCII's
* classes, folding, comparison and trimming; line framing; and the errors'
* mapping onto net.h's.
*   Known answers come from the documents that define each function - RFC
* 1321's test suite for MD5, FIPS 180's examples for SHA-1 and SHA-256, RFC 2202
* and RFC 4231 for HMAC, RFC 4648 for base64 - and digests are compared as hex
* text, which the suite renders itself, so no codec checks its own output. Where
* no document gives an answer, the tests check properties that must hold
* instead: data given in pieces digests as it does whole, and a key longer than
* a block authenticates as its digest does. Each test returns true when every
* assertion held.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/codec/codec_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  Constants
         1.  D_TESTS_CODEC_HEX_MAX
         2.  D_TESTS_CODEC_SPAN_MAX
    2.  Types
         1.  dj_tests_codec_case
         2.  dj_tests_codec_span
         3.  dj_tests_codec_mac
    3.  Helpers
2.  TESTS
    -----
    1.  Digests
    2.  HMAC
    3.  Secrets
    4.  Base64
    5.  Hex
    6.  ASCII
    7.  Lines
    8.  Errors
    9.  The section
*/

#ifndef DJINTERP_NET_CODEC_CODEC_TESTS_H
#define DJINTERP_NET_CODEC_CODEC_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"   // ASCII
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_base64.h"  // base64
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_common.h"  // errors
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_digest.h"  // the digests
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_hex.h"  // hex
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_line.h"  // lines
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
#include "../net_tests_assert.h"  // asserts
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_CODEC_HEX_MAX
//   constant: room for the hex of the largest digest, and its NUL.
#define D_TESTS_CODEC_HEX_MAX ((2 * D_NET_DIGEST_MAX_SIZE) + 1)

// 1.1.2
// D_TESTS_CODEC_SPAN_MAX
//   constant: the most octets a test span describes.
#define D_TESTS_CODEC_SPAN_MAX 256

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_tests_codec_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_codec_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.2.2
// dj_tests_codec_span
//   struct: octets as a test document writes them: some text; or, when `text`
// is NULL, `count` copies of `fill`; or, when `fill` is 0 too, the octets 1,
// 2, ... `count`.
struct dj_tests_codec_span
{
    const char*   text;
    unsigned char fill;
    size_t        count;
};

// 1.2.3
// dj_tests_codec_mac
//   struct: an HMAC case: the key, the message, and the MAC in lowercase hex,
// or the leading part of it a document truncates the MAC to.
struct dj_tests_codec_mac
{
    struct dj_tests_codec_span key;
    struct dj_tests_codec_span data;
    const char*               expected;
};

// 1.3    Helpers
//------------------------------------------------------------------------------
// helpers - defined in codec_tests_digest.c.
//   d_tests_codec_hex renders octets as lowercase hex, independently of the
// codec; d_tests_codec_span_fill writes a span's octets to `_out` and returns
// how many there are.
/**
 * @brief Renders octets as lowercase hex, independently of the codec.
 *
 * @param[in]  _bytes  the octets.
 * @param[in]  _size   how many.
 * @param[out] _out    receives the hex, terminated: 2 * `_size` + 1 bytes.
 */
void
d_tests_codec_hex(
    const uint8_t* _bytes,
    size_t         _size,
    char*          _out
);

/**
 * @brief Writes a span's octets: text copied, a fill repeated, a run counting
 *        up from 1.
 *
 * @param[in]  _span  the span.
 * @param[out] _out   receives the octets.
 * @return how many there are.
 */
size_t
d_tests_codec_span_fill(
    const struct dj_tests_codec_span* _span,
    uint8_t*                          _out
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Digests
//------------------------------------------------------------------------------
bool
d_tests_codec_digest_sizes(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_md5_known(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_sha1_known(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_sha256_known(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_digest_million(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_digest_pieces(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_digest_refusals(
    struct dj_test_suite* _suite
);

// 2.2    HMAC
//------------------------------------------------------------------------------
bool
d_tests_codec_hmac_md5_known(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_hmac_sha1_known(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_hmac_sha256_known(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_hmac_keys(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_hmac_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_digest_overlap(
    struct dj_test_suite* _suite
);

// 2.3    Secrets
//------------------------------------------------------------------------------
bool
d_tests_codec_digest_equal(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_wipe(
    struct dj_test_suite* _suite
);

// 2.4    Base64
//------------------------------------------------------------------------------
bool
d_tests_codec_base64_known(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_base64_strict(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_base64_canonical(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_base64_blanks(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_base64_modified(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_base64_lengths(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_base64_buffers(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_base64_round_trip(
    struct dj_test_suite* _suite
);

// 2.5    Hex
//------------------------------------------------------------------------------
bool
d_tests_codec_hex_digits(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_hex_strings(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_hex_buffers(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_hex_edges(
    struct dj_test_suite* _suite
);

// 2.6    ASCII
//------------------------------------------------------------------------------
bool
d_tests_codec_ascii_classes(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_ascii_compare(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_ascii_trim(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_ascii_edges(
    struct dj_test_suite* _suite
);

// 2.7    Lines
//------------------------------------------------------------------------------
bool
d_tests_codec_line_find(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_next(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_checks(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_buffer(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_room(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_edges(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_held(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_spill(
    struct dj_test_suite* _suite
);

bool
d_tests_codec_line_stream(
    struct dj_test_suite* _suite
);

// 2.8    Errors
//------------------------------------------------------------------------------
bool
d_tests_codec_errors_to_net(
    struct dj_test_suite* _suite
);

// 2.9    The section
//------------------------------------------------------------------------------
bool
d_tests_codec(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_CODEC_CODEC_TESTS_H
