/*******************************************************************************
* djinterp [net]                                              tls_tests_kernel.c
*
* Tests of what the TLS kernel decides by itself, with no engine: whether a
* certificate's name is the host's, what an address literal is, the ALPN list,
* the first bytes of a stream, PEM, fingerprints, and the versions' and the
* verdicts' names.
*   Every engine leaves these to the kernel, so each is held here to its rule:
* RFC 9525 for host names, RFC 4291 for addresses, RFC 7301 for ALPN, RFC 7468
* for PEM. Before they were written down, the same answers were compared with
* inet_pton's, base64's and SHA-256's, and with a model of each rule, over
* hundreds of thousands of texts.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tls/tls_tests_kernel.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./tls_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <string.h>   // memcmp, memset, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // the kernel
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


// D_INTERNAL_TESTS_TLS_LABEL
//   constant: a label of 63 characters, the longest there is.
#define D_INTERNAL_TESTS_TLS_LABEL                                             \
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"                                         \
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"

/**
 * @brief A C string as the span the kernel takes.
 *
 * @param[in] _text  the string.
 * @return the span, without the terminator.
 */
static
struct dj_pack_text
d_tests_tls_span(
    const char* _text
)
{
    return (struct dj_pack_text){ _text, strlen(_text) };
}

/**
 * @brief Whether a span holds a C string's characters.
 *
 * @param[in] _span  the span.
 * @param[in] _text  the string.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_tls_span_is(
    struct dj_pack_text _span,
    const char*         _text
)
{
    return ( (_span.length == strlen(_text)) &&
             (memcmp(_span.data,
                     _text,
                     _span.length) == 0) );
}

/**
 * @brief The name a client sends for a host, against what it should be.
 *
 * @param[in] _host  the host.
 * @param[in] _want  the status expected.
 * @param[in] _name  the name expected with D_TLS_OK, or NULL.
 * @return true when both are as expected; false otherwise.
 */
static
bool
d_tests_tls_sni_is(
    const char*       _host,
    enum dj_tls_error _want,
    const char*       _name
)
{
    struct dj_pack_text name = { NULL, 0u };

    return ( (d_tls_sni_from_host(d_tests_tls_span(_host),
                                  &name) == _want) &&
             ( (_name == NULL) ||
               (d_tests_tls_span_is(name,
                                    _name)) ) );
}

/*
d_tests_tls_kernel_hosts
  Host names.
  Tests the following:
  - labels of 1 to 63 letters, digits, hyphens and underscores, 253 characters
    in all, no hyphen at a label's end, one trailing dot at most; no wildcard,
    blank or byte past ASCII
  - the name a client sends: without the trailing dot, none for an address
*/
bool
d_tests_tls_kernel_hosts(
    struct dj_test_suite* _suite
)
{
    static const char* const GOOD[] =
    {
        "a", "localhost", "example.com", "example.com.", "EXAMPLE.com",
        "a-b.example", "_dmarc.example.com", "xn--bcher-kva.example", "1.2.3",
        D_INTERNAL_TESTS_TLS_LABEL ".example"
    };
    static const char* const BAD[]  =
    {
        "", ".", "example..com", ".example.com", "example.com..",
        "-a.example", "a-.example", "*.example.com", "a b.example",
        "caf\303\251.example", "a:443", "a/b", "::1",
        "a" D_INTERNAL_TESTS_TLS_LABEL ".example"
    };
    char                     far[255] = { 0 };
    bool                     result   = true;

    for (size_t i = 0u; i < (sizeof(GOOD) / sizeof(GOOD[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_tls_hostname_is_valid(d_tests_tls_span(GOOD[i])),
                     "d_tls_hostname_is_valid",
                     GOOD[i],
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(BAD) / sizeof(BAD[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     !d_tls_hostname_is_valid(d_tests_tls_span(BAD[i])),
                     "d_tls_hostname_is_valid",
                     BAD[i],
                     _suite) && result;
    }

    // labels of one character: 253 in all, and then 254
    for (size_t i = 0u; i < (sizeof(far) - 1u); ++i)
    {
        far[i] = ((i % 2u) == 0u) ? 'a' : '.';
    }

    const struct dj_pack_text longest = { far, 253u };

    result = D_TESTS_NET_ASSERT(d_tls_hostname_is_valid(longest),
                                "d_tls_hostname_is_valid",
                                "253 characters",
                                _suite) && result;
    far[253] = 'a';
    result   = D_TESTS_NET_ASSERT(
                   !d_tls_hostname_is_valid(d_tests_tls_span(far)),
                   "d_tls_hostname_is_valid",
                   "254 characters",
                   _suite) && result;

    result = D_TESTS_NET_ASSERT(
                 (d_tests_tls_sni_is("example.com",
                                     D_TLS_OK,
                                     "example.com"))      &&
                     (d_tests_tls_sni_is("Example.com.",
                                         D_TLS_OK,
                                         "Example.com"))  &&
                     (d_tests_tls_sni_is("192.0.2.1",
                                         D_TLS_ERROR_NOT_FOUND,
                                         NULL))           &&
                     (d_tests_tls_sni_is("2001:db8::1",
                                         D_TLS_ERROR_NOT_FOUND,
                                         NULL))           &&
                     (d_tests_tls_sni_is("*.example.com",
                                         D_TLS_ERROR_MALFORMED,
                                         NULL)),
                 "d_tls_sni_from_host",
                 "the name without its dot, and none for an address",
                 _suite) && result;

    return result;
}

/*
d_tests_tls_kernel_matching
  A certificate's names against a host (RFC 9525, 6.3).
  Tests the following:
  - case and one trailing dot on either side ignored, and nothing else
  - "*." stands for one whole label, the first, over two more at least; no
    wildcard inside a label, elsewhere, alone, or for a name not there
  - a DNS name never matches an address, whatever it is written as
  - of several names, any may match; an address looks at addresses alone, and
    of no names none does
*/
bool
d_tests_tls_kernel_matching(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char* pattern;
        const char* host;
        bool        matches;
    } ROWS[] =
    {
        { "example.com",       "example.com",       true },
        { "EXAMPLE.com",       "example.COM",       true },
        { "example.com.",      "example.com",       true },
        { "example.com",       "example.com.",      true },
        { "example.com",       "www.example.com",   false },
        { "www.example.com",   "example.com",       false },
        { "example.com",       "example.org",       false },
        { "*.example.com",     "www.example.com",   true },
        { "*.example.com",     "WWW.example.com.",  true },
        { "*.example.com",     "example.com",       false },
        { "*.example.com",     "a.b.example.com",   false },
        { "*.example.com",     ".example.com",      false },
        { "*.com",             "example.com",       false },
        { "*",                 "localhost",         false },
        { "*.",                "localhost",         false },
        { "w*.example.com",    "www.example.com",   false },
        { "*w.example.com",    "www.example.com",   false },
        { "www.*.com",         "www.example.com",   false },
        { "*.*.com",           "www.example.com",   false },
        { "*.example.com",     "*.example.com",     false },
        { "192.0.2.1",         "192.0.2.1",         false },
        { "*.0.2.1",           "192.0.2.1",         false },
        { "",                  "",                  false }
    };
    static const uint8_t         FOUR[4]    = { 192u, 0u, 2u, 1u };
    static const uint8_t         SIXTEEN[]  = { 0x20u, 0x01u, 0x0Du, 0xB8u,
                                                0u, 0u, 0u, 0u,
                                                0u, 0u, 0u, 0u,
                                                0u, 0u, 0u, 1u };
    const struct dj_tls_peer_name NAMES[]   =
    {
        { D_TLS_NAME_DNS, { "*.example.com", 13u } },
        { D_TLS_NAME_DNS, { "192.0.2.9", 9u } },
        { D_TLS_NAME_IP,  { FOUR, sizeof(FOUR) } },
        { D_TLS_NAME_IP,  { SIXTEEN, sizeof(SIXTEEN) } }
    };
    static const char* const      FOUND[]   =
    {
        "www.example.com", "192.0.2.1", "2001:db8::1", "2001:DB8:0:0::0:1"
    };
    static const char* const      MISSING[] =
    {
        "example.com", "192.0.2.9", "192.0.2.2", "2001:db8::2",
        "::ffff:192.0.2.1", ""
    };
    bool                          result    = true;

    for (size_t i = 0u; i < (sizeof(ROWS) / sizeof(ROWS[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_tls_hostname_match(d_tests_tls_span(ROWS[i].pattern),
                                          d_tests_tls_span(ROWS[i].host)) ==
                         ROWS[i].matches,
                     "d_tls_hostname_match",
                     ROWS[i].pattern,
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(FOUND) / sizeof(FOUND[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_tls_identity_match(NAMES,
                                          sizeof(NAMES) / sizeof(NAMES[0]),
                                          d_tests_tls_span(FOUND[i])),
                     "d_tls_identity_match",
                     FOUND[i],
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(MISSING) / sizeof(MISSING[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     !d_tls_identity_match(NAMES,
                                           sizeof(NAMES) / sizeof(NAMES[0]),
                                           d_tests_tls_span(MISSING[i])),
                     "d_tls_identity_match",
                     MISSING[i],
                     _suite) && result;
    }

    result = D_TESTS_NET_ASSERT(
                 !d_tls_identity_match(NULL,
                                       0u,
                                       d_tests_tls_span("example.com")),
                 "d_tls_identity_match",
                 "no names at all",
                 _suite) && result;

    return result;
}

/*
d_tests_tls_kernel_addresses
  Address literals (RFC 4291, 2.2).
  Tests the following:
  - four fields of 0 to 255 without a leading zero; eight groups, "::" for one
    or more of them once, and a dotted tail for the last two
  - no brackets, zone, blank, port, fifth field, ninth group, second "::", or
    group of five digits; and then nothing is written
*/
bool
d_tests_tls_kernel_addresses(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char* text;
        size_t      length;
        uint8_t     octets[16];
    } GOOD[] =
    {
        { "0.0.0.0",          4u,  { 0 } },
        { "255.10.0.1",       4u,  { 255u, 10u, 0u, 1u } },
        { "::",               16u, { 0 } },
        { "::1",              16u, { [15] = 1u } },
        { "1::",              16u, { [1] = 1u } },
        { "fe80::aB:1",       16u, { 0xFEu, 0x80u, [13] = 0xABu, [15] = 1u } },
        { "1:2:3:4:5:6:7:8",  16u, { 0u, 1u, 0u, 2u, 0u, 3u, 0u, 4u,
                                     0u, 5u, 0u, 6u, 0u, 7u, 0u, 8u } },
        { "1:2:3:4:5:6:7::",  16u, { 0u, 1u, 0u, 2u, 0u, 3u, 0u, 4u,
                                     0u, 5u, 0u, 6u, 0u, 7u, 0u, 0u } },
        { "::ffff:192.0.2.1", 16u, { [10] = 0xFFu, 0xFFu,
                                     192u, 0u, 2u, 1u } },
        { "1:2:3:4:5:6:1.2.3.4",
                              16u, { 0u, 1u, 0u, 2u, 0u, 3u, 0u, 4u,
                                     0u, 5u, 0u, 6u, 1u, 2u, 3u, 4u } }
    };
    static const char* const BAD[] =
    {
        "", "1.2.3", "1.2.3.4.", "1.2.3.4.5", "1.2.3.256", "01.2.3.4",
        "1.2.3.04", "1..2.3", " 1.2.3.4", "1.2.3.4 ", "1.2.3.4:80", "0x1.2.3.4",
        ":", ":::", "1:2:3:4:5:6:7", "1:2:3:4:5:6:7:8:9", "1:2:3:4:5:6:7:8::",
        "1::2::3", "12345::", "g::", ":1::", "1:", "[::1]", "fe80::1%eth0",
        "::1.2.3", "::1.2.3.4:1", "1:2:3:4:5:6:7:1.2.3.4"
    };
    bool                     result = true;

    for (size_t i = 0u; i < (sizeof(GOOD) / sizeof(GOOD[0])); ++i)
    {
        uint8_t octets[D_TLS_IP_MAX] = { 0u };
        size_t  length               = 0u;

        result = D_TESTS_NET_ASSERT(
                     (d_tls_ip_parse(d_tests_tls_span(GOOD[i].text),
                                     octets,
                                     &length) == D_TLS_OK)  &&
                         (length == GOOD[i].length)         &&
                         (memcmp(octets,
                                 GOOD[i].octets,
                                 length) == 0)              &&
                         (d_tls_host_is_ip(
                              d_tests_tls_span(GOOD[i].text))),
                     "d_tls_ip_parse",
                     GOOD[i].text,
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(BAD) / sizeof(BAD[0])); ++i)
    {
        uint8_t octets[D_TLS_IP_MAX] = { 7u };
        size_t  length               = 9u;

        result = D_TESTS_NET_ASSERT(
                     (d_tls_ip_parse(d_tests_tls_span(BAD[i]),
                                     octets,
                                     &length) == D_TLS_ERROR_MALFORMED)  &&
                         (length == 9u)                                  &&
                         (octets[0] == 7u)                               &&
                         (!d_tls_host_is_ip(d_tests_tls_span(BAD[i]))),
                     "d_tls_ip_parse",
                     BAD[i],
                     _suite) && result;
    }

    return result;
}

/*
d_tests_tls_kernel_alpn
  ALPN lists (RFC 7301, 3.1).
  Tests the following:
  - names encoded in order, measured first, and read back one by one to the end
  - an empty name, an empty list, and one of 256 octets are refused; so is a
    list whose last name overruns it
  - a name is held exactly, case and length; the first of the server's names
    that the client offers is chosen, out of the client's list; and nothing is
    where nothing is shared
*/
bool
d_tests_tls_kernel_alpn(
    struct dj_test_suite* _suite
)
{
    static const char                WIRE[]    = "\010http/1.1\002h2";
    static const char                LATER[]   = "\002h2\010http/1.1";
    static const char                OTHER[]   = "\004imap";
    static const char                SHORT[]   = "\002h2\011http/1.1";
    static const char                EMPTY[]   = "\002h2\000";
    static char                      far[256]  = { 0 };
    const struct dj_pack_bytes       client    = { WIRE, sizeof(WIRE) - 1u };
    const struct dj_pack_bytes       server    = { LATER, sizeof(LATER) - 1u };
    const struct dj_pack_bytes       other     = { OTHER, sizeof(OTHER) - 1u };
    const struct dj_pack_bytes       cut       = { SHORT, sizeof(SHORT) - 1u };
    const struct dj_pack_bytes       hollow    = { EMPTY, sizeof(EMPTY) - 1u };
    const struct dj_pack_bytes       none      = { NULL, 0u };
    const struct dj_pack_text        names[]   = { { "http/1.1", 8u },
                                                   { "h2", 2u } };
    const struct dj_pack_text        nameless  = { "", 0u };
    const struct dj_pack_text        endless   = { far, sizeof(far) };
    char                             out[32]   = { 0 };
    size_t                           size      = 0u;
    size_t                           offset    = 0u;
    struct dj_pack_text              first     = { NULL, 0u };
    struct dj_pack_text              second    = { NULL, 0u };
    struct dj_pack_text              third     = { NULL, 0u };
    struct dj_pack_text              chosen    = { NULL, 0u };
    bool                             result    = true;

    memset(far,
           'x',
           sizeof(far));

    const bool encoded = ( (d_tls_alpn_encode(names,
                                              2u,
                                              NULL,
                                              0u,
                                              &size) == D_TLS_OK)  &&
                           (size == client.size)                   &&
                           (d_tls_alpn_encode(names,
                                              2u,
                                              out,
                                              size - 1u,
                                              &size) ==
                                D_TLS_ERROR_BUFFER_TOO_SMALL)      &&
                           (d_tls_alpn_encode(names,
                                              2u,
                                              out,
                                              sizeof(out),
                                              &size) == D_TLS_OK)  &&
                           (memcmp(out,
                                   WIRE,
                                   size) == 0) );
    const bool refused = ( (d_tls_alpn_encode(&nameless,
                                              1u,
                                              out,
                                              sizeof(out),
                                              &size) ==
                                D_TLS_ERROR_MALFORMED)     &&
                           (d_tls_alpn_encode(&endless,
                                              1u,
                                              NULL,
                                              0u,
                                              &size) ==
                                D_TLS_ERROR_MALFORMED)     &&
                           (!d_tls_alpn_is_valid(none))    &&
                           (!d_tls_alpn_is_valid(cut))     &&
                           (!d_tls_alpn_is_valid(hollow))  &&
                           (d_tls_alpn_is_valid(client)) );
    const bool stepped = ( (d_tls_alpn_next(client,
                                            &offset,
                                            &first) == D_TLS_OK)             &&
                           (d_tls_alpn_next(client,
                                            &offset,
                                            &second) == D_TLS_OK)            &&
                           (d_tls_alpn_next(client,
                                            &offset,
                                            &third) == D_TLS_ERROR_NOT_FOUND) &&
                           (d_tests_tls_span_is(first,
                                                "http/1.1"))                 &&
                           (d_tests_tls_span_is(second,
                                                "h2")) );
    const bool held    = ( (d_tls_alpn_contains(client,
                                                d_tests_tls_span("h2")))   &&
                           (!d_tls_alpn_contains(client,
                                                 d_tests_tls_span("H2")))  &&
                           (!d_tls_alpn_contains(client,
                                                 d_tests_tls_span("h")))   &&
                           (!d_tls_alpn_contains(cut,
                                                 d_tests_tls_span("h2"))) );
    const bool picked  = ( (d_tls_alpn_select(server,
                                              client,
                                              &chosen) == D_TLS_OK)  &&
                           (d_tests_tls_span_is(chosen,
                                                "h2"))               &&
                           (chosen.data == (WIRE + 10))              &&
                           (d_tls_alpn_select(other,
                                              client,
                                              &chosen) ==
                                D_TLS_ERROR_NOT_FOUND)               &&
                           (d_tls_alpn_select(server,
                                              cut,
                                              &chosen) ==
                                D_TLS_ERROR_MALFORMED) );

    result = D_TESTS_NET_ASSERT(encoded,
                                "d_tls_alpn_encode",
                                "two names, measured and written",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(refused,
                                "d_tls_alpn_is_valid",
                                "no empty name or list, none cut short",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(stepped,
                                "d_tls_alpn_next",
                                "each name, then the end",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(held,
                                "d_tls_alpn_contains",
                                "a name exactly, in a valid list",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(picked,
                                "d_tls_alpn_select",
                                "the server's first that the client offers",
                                _suite) && result;

    return result;
}

/*
d_tests_tls_kernel_sniffing
  The first bytes of a stream.
  Tests the following:
  - a handshake or alert record of version 3.x and a length that can be is TLS,
    its header read; an SSL 2.0 ClientHello is SSL2
  - other text is NOT_TLS from the first byte that says so, and what fits so far
    asks for more
*/
bool
d_tests_tls_kernel_sniffing(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char*              what;
        struct dj_pack_bytes     bytes;
        enum dj_tls_sniff_result result;
    } ROWS[] =
    {
        { "nothing yet",      { "", 0u },
          D_TLS_SNIFF_NEED_MORE },
        { "one byte that fits",
          { "\026", 1u },
          D_TLS_SNIFF_NEED_MORE },
        { "four bytes that fit",
          { "\026\003\001\002", 4u },
          D_TLS_SNIFF_NEED_MORE },
        { "a ClientHello",    { "\026\003\001\002\000\001", 6u },
          D_TLS_SNIFF_TLS },
        { "an alert",         { "\025\003\003\000\002", 5u },
          D_TLS_SNIFF_TLS },
        { "a record of no length",
          { "\026\003\001\000\000", 5u },
          D_TLS_SNIFF_NOT_TLS },
        { "a record too long",
          { "\026\003\001\377\377", 5u },
          D_TLS_SNIFF_NOT_TLS },
        { "version 2",        { "\026\002", 2u },
          D_TLS_SNIFF_NOT_TLS },
        { "application data first",
          { "\027\003\003\000\020", 5u },
          D_TLS_SNIFF_NOT_TLS },
        { "HTTP",             { "G", 1u },
          D_TLS_SNIFF_NOT_TLS },
        { "SSH",              { "SSH-2.0-", 8u },
          D_TLS_SNIFF_NOT_TLS },
        { "an SSL 2.0 hello for TLS 1.0",
          { "\200\056\001\003\001", 5u },
          D_TLS_SNIFF_SSL2 },
        { "an SSL 2.0 hello", { "\200\056\001\000\002", 5u },
          D_TLS_SNIFF_SSL2 },
        { "an SSL 2.0 record of another type",
          { "\200\056\002", 3u },
          D_TLS_SNIFF_NOT_TLS }
    };
    struct dj_tls_record_header header = { 0u, 0u, 0u };
    bool                        result = true;

    for (size_t i = 0u; i < (sizeof(ROWS) / sizeof(ROWS[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(d_tls_sniff(ROWS[i].bytes,
                                                NULL) == ROWS[i].result,
                                    "d_tls_sniff",
                                    ROWS[i].what,
                                    _suite) && result;
    }

    const bool read = ( (d_tls_sniff(ROWS[3].bytes,
                                     &header) == D_TLS_SNIFF_TLS)  &&
                        (header.content_type == 22u)               &&
                        (header.version == 0x0301u)                &&
                        (header.length == 512u) );

    result = D_TESTS_NET_ASSERT(read,
                                "d_tls_sniff",
                                "the opening record's header",
                                _suite) && result;

    return result;
}

/*
d_tests_tls_kernel_pem
  PEM (RFC 7468).
  Tests the following:
  - each block of a text in turn, whatever stands between them, with either
    line end, and the end after the last
  - a block whose END is missing or another's is malformed, and the cursor then
    at the end
  - a body decoded, measured first; one with another character, or padding cut
    short, refused
*/
bool
d_tests_tls_kernel_pem(
    struct dj_test_suite* _suite
)
{
    static const char        TEXT[] =
        "subject=/CN=one\n"
        "-----BEGIN CERTIFICATE-----\n"
        "aGVs\nbG8=\n"
        "-----END CERTIFICATE-----\n"
        "\n"
        "-----BEGIN PRIVATE KEY-----\r\n"
        "d29ybGQh\r\n"
        "-----END PRIVATE KEY-----\r\n";
    static const char* const TORN[] =
    {
        "-----BEGIN CERTIFICATE-----\naGVs\n",
        "-----BEGIN CERTIFICATE-----\naGVs\n-----END PRIVATE KEY-----\n"
    };
    static const char* const BAD[]  =
    {
        "aGVsbG8", "aGVsbG8=x", "aGVs*G8=", "=", "a===",
        "Proc-Type: 4,ENCRYPTED\n\naGVs"
    };
    const struct dj_pack_text text   = d_tests_tls_span(TEXT);
    struct dj_tls_pem_block   first  = { { NULL, 0u }, { NULL, 0u } };
    struct dj_tls_pem_block   second = { { NULL, 0u }, { NULL, 0u } };
    struct dj_tls_pem_block   third  = { { NULL, 0u }, { NULL, 0u } };
    char                      out[8] = { 0 };
    size_t                    offset = 0u;
    size_t                    size   = 0u;
    bool                      result = true;

    const bool found   = ( (d_tls_pem_next(text,
                                           &offset,
                                           &first) == D_TLS_OK)               &&
                           (d_tls_pem_next(text,
                                           &offset,
                                           &second) == D_TLS_OK)              &&
                           (d_tls_pem_next(text,
                                           &offset,
                                           &third) == D_TLS_ERROR_NOT_FOUND)  &&
                           (d_tests_tls_span_is(first.label,
                                                "CERTIFICATE"))               &&
                           (d_tests_tls_span_is(second.label,
                                                "PRIVATE KEY")) );
    const bool decoded = ( (d_tls_pem_decode(first.body,
                                             NULL,
                                             0u,
                                             &size) == D_TLS_OK)  &&
                           (size == 5u)                           &&
                           (d_tls_pem_decode(first.body,
                                             out,
                                             4u,
                                             &size) ==
                                D_TLS_ERROR_BUFFER_TOO_SMALL)     &&
                           (d_tls_pem_decode(first.body,
                                             out,
                                             sizeof(out),
                                             &size) == D_TLS_OK)  &&
                           (memcmp(out,
                                   "hello",
                                   5u) == 0)                      &&
                           (d_tls_pem_decode(second.body,
                                             out,
                                             sizeof(out),
                                             &size) == D_TLS_OK)  &&
                           (size == 6u)                           &&
                           (memcmp(out,
                                   "world!",
                                   6u) == 0) );

    result = D_TESTS_NET_ASSERT(found,
                                "d_tls_pem_next",
                                "two blocks, and what is between them",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(decoded,
                                "d_tls_pem_decode",
                                "each body",
                                _suite) && result;

    for (size_t i = 0u; i < (sizeof(TORN) / sizeof(TORN[0])); ++i)
    {
        offset = 0u;
        result = D_TESTS_NET_ASSERT(
                     (d_tls_pem_next(d_tests_tls_span(TORN[i]),
                                     &offset,
                                     &first) == D_TLS_ERROR_MALFORMED) &&
                         (offset == strlen(TORN[i])),
                     "d_tls_pem_next",
                     "a block without its END",
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(BAD) / sizeof(BAD[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_tls_pem_decode(d_tests_tls_span(BAD[i]),
                                      NULL,
                                      0u,
                                      &size) == D_TLS_ERROR_MALFORMED,
                     "d_tls_pem_decode",
                     BAD[i],
                     _suite) && result;
    }

    return result;
}

/*
d_tests_tls_kernel_fingerprints
  Fingerprints.
  Tests the following:
  - SHA-256 of the bytes, written as colon-joined upper-case pairs, and read
    from that, from plain digits of either case, and from openssl's own line
  - one digit fewer or more, a colon out of place or another character refused,
    and then nothing written; two that differ in their last bit are not equal
*/
bool
d_tests_tls_kernel_fingerprints(
    struct dj_test_suite* _suite
)
{
    static const char               COLONS[] =
        "BA:78:16:BF:8F:01:CF:EA:41:41:40:DE:5D:AE:22:23:"
        "B0:03:61:A3:96:17:7A:9C:B4:10:FF:61:F2:00:15:AD";
    static const char* const        SAME[]   =
    {
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD",
        "sha256 Fingerprint="
        "BA:78:16:BF:8F:01:CF:EA:41:41:40:DE:5D:AE:22:23:"
        "B0:03:61:A3:96:17:7A:9C:B4:10:FF:61:F2:00:15:AD\n"
    };
    static const char* const        BAD[]    =
    {
        "", "ba7816bf",
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015a",
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad0",
        "ga7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "BA:7816:BF:8F:01:CF:EA:"
        "41:41:40:DE:5D:AE:22:23:"
        "B0:03:61:A3:96:17:7A:9C:B4:10:FF:61:F2:00:15:AD"
    };
    const struct dj_pack_bytes      abc      = { "abc", 3u };
    uint8_t                         made[D_TLS_FINGERPRINT_LENGTH]     = { 0u };
    uint8_t                         read[D_TLS_FINGERPRINT_LENGTH]     = { 0u };
    char                            text[D_TLS_FINGERPRINT_TEXT_LENGTH + 1] =
        { 0 };
    bool                            result   = true;

    result = D_TESTS_NET_ASSERT((d_tls_fingerprint_compute(abc,
                                                           made) == D_TLS_OK) &&
                                    (d_tls_fingerprint_format(made,
                                                              text) ==
                                         D_TLS_OK)                            &&
                                    (strcmp(text,
                                            COLONS) == 0)                     &&
                                    (d_tls_fingerprint_parse(
                                         d_tests_tls_span(COLONS),
                                         read) == D_TLS_OK)                   &&
                                    (d_tls_fingerprint_equal(made,
                                                             read)),
                                "d_tls_fingerprint_format",
                                "SHA-256 of \"abc\", written and read",
                                _suite) && result;

    for (size_t i = 0u; i < (sizeof(SAME) / sizeof(SAME[0])); ++i)
    {
        memset(read,
               0,
               sizeof(read));
        result = D_TESTS_NET_ASSERT(
                     (d_tls_fingerprint_parse(d_tests_tls_span(SAME[i]),
                                              read) == D_TLS_OK) &&
                         (d_tls_fingerprint_equal(made,
                                                  read)),
                     "d_tls_fingerprint_parse",
                     SAME[i],
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(BAD) / sizeof(BAD[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     (d_tls_fingerprint_parse(d_tests_tls_span(BAD[i]),
                                              read) ==
                          D_TLS_ERROR_MALFORMED) &&
                         (d_tls_fingerprint_equal(made,
                                                  read)),
                     "d_tls_fingerprint_parse",
                     "no fingerprint",
                     _suite) && result;
    }

    read[D_TLS_FINGERPRINT_LENGTH - 1] ^= 1u;
    result = D_TESTS_NET_ASSERT(!d_tls_fingerprint_equal(made,
                                                         read),
                                "d_tls_fingerprint_equal",
                                "not with the last bit another",
                                _suite) && result;

    return result;
}

/*
d_tests_tls_kernel_names
  Versions and verdicts by name.
  Tests the following:
  - a version read as configuration files spell it, in any case, and no other
  - a verdict as its phrases, the lowest bit first, "ok" for none and "other"
    once for what has no name; measured first, and refused where it does not
    fit with its end
*/
bool
d_tests_tls_kernel_names(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char*         name;
        enum dj_tls_version version;
    } VERSIONS[] =
    {
        { "TLSv1.3",  D_TLS_VERSION_TLS1_3 },
        { "TLS1.2",   D_TLS_VERSION_TLS1_2 },
        { "tls 1.2",  D_TLS_VERSION_TLS1_2 },
        { "TLS_1_1",  D_TLS_VERSION_TLS1_1 },
        { "1.2",      D_TLS_VERSION_TLS1_2 },
        { "TLSv1",    D_TLS_VERSION_TLS1_0 },
        { "SSLv3",    D_TLS_VERSION_SSL3 },
        { "TLSv1.4",  D_TLS_VERSION_NONE },
        { "TLSv2.0",  D_TLS_VERSION_NONE },
        { "SSLv2",    D_TLS_VERSION_NONE },
        { "TLSv1.22", D_TLS_VERSION_NONE },
        { "TLS",      D_TLS_VERSION_NONE },
        { "",         D_TLS_VERSION_NONE }
    };
    static const struct
    {
        const char* text;
        uint32_t    flags;
    } VERDICTS[] =
    {
        { "ok",
          D_TLS_VERIFY_FLAG_NONE },
        { "expired",
          D_TLS_VERIFY_FLAG_EXPIRED },
        { "untrusted issuer, hostname mismatch",
          D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH | D_TLS_VERIFY_FLAG_UNTRUSTED },
        { "pin mismatch, other",
          D_TLS_VERIFY_FLAG_PIN_MISMATCH | D_TLS_VERIFY_FLAG_OTHER | 0x30000u }
    };
    bool result = true;

    for (size_t i = 0u; i < (sizeof(VERSIONS) / sizeof(VERSIONS[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_tls_version_from_name(
                         d_tests_tls_span(VERSIONS[i].name)) ==
                         VERSIONS[i].version,
                     "d_tls_version_from_name",
                     VERSIONS[i].name,
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(VERDICTS) / sizeof(VERDICTS[0])); ++i)
    {
        const size_t length   = strlen(VERDICTS[i].text);
        char         text[64] = { 0 };
        size_t       size     = 0u;

        result = D_TESTS_NET_ASSERT(
                     (d_tls_verify_describe(VERDICTS[i].flags,
                                            NULL,
                                            0u,
                                            &size) == D_TLS_OK)  &&
                         (size == length)                        &&
                         (d_tls_verify_describe(
                              VERDICTS[i].flags,
                              text,
                              length,
                              &size) ==
                              D_TLS_ERROR_BUFFER_TOO_SMALL)      &&
                         (d_tls_verify_describe(
                              VERDICTS[i].flags,
                              text,
                              length + 1u,
                              &size) == D_TLS_OK)                &&
                         (strcmp(text,
                                 VERDICTS[i].text) == 0),
                     "d_tls_verify_describe",
                     VERDICTS[i].text,
                     _suite) && result;
    }

    return result;
}
