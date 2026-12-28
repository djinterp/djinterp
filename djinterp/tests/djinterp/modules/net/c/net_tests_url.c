/*******************************************************************************
* djinterp [net]                                                 net_tests_url.c
*
* Tests of net.h's URLs (section 8).
*   Resolution is checked against every example in RFC 3986, section 5.4,
* normal and abnormal, verbatim. The rest checks components, absent against
* empty, refusals and where they point, every host form, recomposition,
* normalization, percent-encoding, and endpoints.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/net_tests_url.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./net_tests.h"  // the suite
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/modules/net/c/net_url.h"  // the URL API
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


// dj_tests_url_pair
//   struct: an input and the text it must become.
struct dj_tests_url_pair
{
    const char* input;
    const char* expected;
};

// dj_tests_url_expect
//   struct: the text components a URL must split into.
struct dj_tests_url_expect
{
    const char* scheme;
    const char* userinfo;
    const char* host;
    const char* path;
    const char* query;
    const char* fragment;
};

// dj_tests_url_endpoint_case
//   struct: a URL and the endpoint it must reach.
struct dj_tests_url_endpoint_case
{
    const char* url;
    const char* host;
    dj_net_port port;
};

// dj_tests_url_refusal
//   struct: a reference that must be refused, why, and where.
struct dj_tests_url_refusal
{
    const char*           text;
    enum dj_net_url_error error;
    size_t                at;
};

// dj_internal_resolutions
//   constant: RFC 3986, section 5.4, against the base "http://a/b/c/d;p?q".
static const struct dj_tests_url_pair dj_internal_resolutions[] =
{
    { "g:h",           "g:h" },
    { "g",             "http://a/b/c/g" },
    { "./g",           "http://a/b/c/g" },
    { "g/",            "http://a/b/c/g/" },
    { "/g",            "http://a/g" },
    { "//g",           "http://g" },
    { "?y",            "http://a/b/c/d;p?y" },
    { "g?y",           "http://a/b/c/g?y" },
    { "#s",            "http://a/b/c/d;p?q#s" },
    { "g#s",           "http://a/b/c/g#s" },
    { "g?y#s",         "http://a/b/c/g?y#s" },
    { ";x",            "http://a/b/c/;x" },
    { "g;x",           "http://a/b/c/g;x" },
    { "g;x?y#s",       "http://a/b/c/g;x?y#s" },
    { "",              "http://a/b/c/d;p?q" },
    { ".",             "http://a/b/c/" },
    { "./",            "http://a/b/c/" },
    { "..",            "http://a/b/" },
    { "../",           "http://a/b/" },
    { "../g",          "http://a/b/g" },
    { "../..",         "http://a/" },
    { "../../",        "http://a/" },
    { "../../g",       "http://a/g" },
    { "../../../g",    "http://a/g" },
    { "../../../../g", "http://a/g" },
    { "/./g",          "http://a/g" },
    { "/../g",         "http://a/g" },
    { "g.",            "http://a/b/c/g." },
    { ".g",            "http://a/b/c/.g" },
    { "g..",           "http://a/b/c/g.." },
    { "..g",           "http://a/b/c/..g" },
    { "./../g",        "http://a/b/g" },
    { "./g/.",         "http://a/b/c/g/" },
    { "g/./h",         "http://a/b/c/g/h" },
    { "g/../h",        "http://a/b/c/h" },
    { "g;x=1/./y",     "http://a/b/c/g;x=1/y" },
    { "g;x=1/../y",    "http://a/b/c/y" },
    { "g?y/./x",       "http://a/b/c/g?y/./x" },
    { "g?y/../x",      "http://a/b/c/g?y/../x" },
    { "g#s/./x",       "http://a/b/c/g#s/./x" },
    { "g#s/../x",      "http://a/b/c/g#s/../x" },
    { "http:g",        "http:g" }
};

// dj_internal_refusals
//   constant: malformed references, their errors, and the offsets named.
static const struct dj_tests_url_refusal dj_internal_refusals[] =
{
    { "1a:b",                   D_NET_URL_ERROR_SCHEME,     0u  },
    { ":x",                     D_NET_URL_ERROR_SCHEME,     0u  },
    { "http://u^@h",            D_NET_URL_ERROR_USERINFO,   8u  },
    { "http://a@b@c",           D_NET_URL_ERROR_HOST,       10u },
    { "http://h o/",            D_NET_URL_ERROR_HOST,       8u  },
    { "http://[::1",            D_NET_URL_ERROR_IP_LITERAL, 7u  },
    { "http://[1:2:3:4:5:6:7:8:9]/", D_NET_URL_ERROR_IP_LITERAL, 8u },
    { "http://[::1]x/",         D_NET_URL_ERROR_IP_LITERAL, 12u },
    { "http://h:8x/",           D_NET_URL_ERROR_PORT,       10u },
    { "http://h:65536/",        D_NET_URL_ERROR_PORT,       9u  },
    { "http://h/a b",           D_NET_URL_ERROR_PATH,       10u },
    { "http://h/?a b",          D_NET_URL_ERROR_QUERY,      11u },
    { "http://h/#a#b",          D_NET_URL_ERROR_FRAGMENT,   11u },
    { "http://h/%2",            D_NET_URL_ERROR_PERCENT,    9u  },
    { "http://h/%zz",           D_NET_URL_ERROR_PERCENT,    9u  }
};

// dj_internal_ipv6_valid, dj_internal_ipv6_invalid
//   constant: bracketed hosts that are, and are not, IPv6 literals.
static const char* const dj_internal_ipv6_valid[] =
{
    "[::]", "[::1]", "[1::]", "[1:2:3:4:5:6:7:8]", "[1:2:3:4:5:6:7::]",
    "[::ffff:1.2.3.4]", "[1:2:3:4:5:6:1.2.3.4]", "[2001:DB8::1:0:0:1]",
    "[fe80::1%25eth0]"
};
static const char* const dj_internal_ipv6_invalid[] =
{
    "[:1]", "[1:::2]", "[1::2::3]", "[12345::]", "[1:2:3:4:5:6:7:8:9]",
    "[1.2.3.4]", "[::1.2.3.256]", "[::01.2.3.4]", "[1:2:3:4:5:6:7:1.2.3.4]",
    "[fe80::1%eth0]", "[fe80::1%25]", "[1:2:3:4:5:6:7]"
};

// dj_internal_round_trips
//   constant: references that recompose to themselves, empty parts kept.
static const char* const dj_internal_round_trips[] =
{
    "https://user:pw@example.com:8443/a/b;p?q=1#frag",
    "http://h?", "http://h#", "http://h:", "http://@h", "file:///etc/hosts",
    "//h/p", "/p?q", "p/q", "", "?", "#", "mailto:x@example.com",
    "http://[2001:db8::1]:80/", "http://[v7.abc]/", "urn:isbn:0451450523"
};

// dj_internal_normalizations
//   constant: references and their normal forms (RFC 3986, 6.2).
static const struct dj_tests_url_pair dj_internal_normalizations[] =
{
    { "HTTP://User@Example.COM:80/%7Efoo/./bar/../baz?%7a#%7A",
      "http://User@example.com/~foo/baz?z#z" },
    { "https://h:0443",           "https://h/" },
    { "http://h:8080",            "http://h:8080/" },
    { "http://h:08080/",          "http://h:8080/" },
    { "http://[2001:DB8::1]/",    "http://[2001:db8::1]/" },
    { "http://[fe80::A%25Eth0]/", "http://[fe80::a%25Eth0]/" },
    { "http://h/%2f%3a",          "http://h/%2F%3A" },
    { "ftp://h:21",               "ftp://h" },
    { "a/./b/../c",               "a/./b/../c" },
    { "http://h:/",               "http://h/" },
    { "http:..///h",              "http:/.//h" },
    { "x:/a/..//h/./p",           "x:/.//h/p" },
    { "x:/.//h/p",                "x:/.//h/p" },
    { "x:/a//b",                  "x:/a//b" }
};

// dj_internal_endpoints, dj_internal_unreachable
//   constant: URLs and the endpoints they reach; URLs that reach none.
static const struct dj_tests_url_endpoint_case dj_internal_endpoints[] =
{
    { "https://example.com/x",    "example.com",  443u  },
    { "http://[::1]:8080/",       "::1",          8080u },
    { "http://[fe80::1%25eth0]/", "fe80::1%eth0", 80u   },
    { "http://ex%61mple.com",     "example.com",  80u   },
    { "foo://h:9/",               "h",            9u    }
};
static const char* const dj_internal_unreachable[] =
{
    "mailto:x@example.com", "foo://h/", "http://[v1.x]/",
    "http://%C3%A9.example/"
};

/**
 * @brief A view of a C string; the net foundation links nothing that makes one.
 *
 * @param[in] _text  the text.
 * @return the view.
 */
static
struct dj_pack_text
d_tests_url_cstr(
    const char* _text
)
{
    const struct dj_pack_text view = { _text,
                                      strlen(_text) };

    return view;
}

/**
 * @brief Parses a C string into a URL.
 *
 * @param[in]  _text  the text.
 * @param[out] _out   receives the URL.
 * @param[out] _at    receives where an error was found.
 * @return the parse's result.
 */
static
enum dj_net_url_error
d_tests_url_parse_cstr(
    const char*        _text,
    struct dj_net_url* _out,
    size_t*            _at
)
{
    return d_net_url_parse(d_tests_url_cstr(_text),
                           _out,
                           _at);
}

/**
 * @brief Whether a view holds exactly a C string.
 *
 * @param[in] _text      the text.
 * @param[in] _expected  the text expected.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_text_is(
    struct dj_pack_text _text,
    const char*         _expected
)
{
    const size_t length = strlen(_expected);

    return ( (_text.length == length) &&
             ( (length == 0u) ||
               (memcmp(_text.data,
                       _expected,
                       length) == 0) ) );
}

/**
 * @brief Whether a parsed URL's text components are exactly those expected.
 *
 * @param[in] _url     the URL.
 * @param[in] _expect  the components expected.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_parts_are(
    const struct dj_net_url*          _url,
    const struct dj_tests_url_expect* _expect
)
{
    return ( (d_tests_url_text_is(_url->scheme,
                                  _expect->scheme))    &&
             (d_tests_url_text_is(_url->userinfo,
                                  _expect->userinfo))  &&
             (d_tests_url_text_is(_url->host,
                                  _expect->host))      &&
             (d_tests_url_text_is(_url->path,
                                  _expect->path))      &&
             (d_tests_url_text_is(_url->query,
                                  _expect->query))     &&
             (d_tests_url_text_is(_url->fragment,
                                  _expect->fragment)) );
}

/**
 * @brief Whether each host kind is recognized: IPv4, zoned IPv6 with a port,
 *        and IPvFuture.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_kinds_hold(void)
{
    struct dj_net_url ipv4   = { .port = 0u };
    struct dj_net_url ipv6   = { .port = 0u };
    struct dj_net_url future = { .port = 0u };

    return ( (d_tests_url_parse_cstr("http://10.0.0.1/",
                                     &ipv4,
                                     NULL) == D_NET_URL_OK)  &&
             (ipv4.host_kind == D_NET_URL_HOST_IPV4)         &&
             (d_tests_url_parse_cstr("http://[fe80::1%25en0]:9/",
                                     &ipv6,
                                     NULL) == D_NET_URL_OK)  &&
             (ipv6.host_kind == D_NET_URL_HOST_IPV6)         &&
             (d_tests_url_text_is(ipv6.host,
                                  "fe80::1%25en0"))          &&
             (ipv6.port == 9u)                               &&
             (d_tests_url_parse_cstr("http://[v7.a:b]/",
                                     &future,
                                     NULL) == D_NET_URL_OK)  &&
             (future.host_kind == D_NET_URL_HOST_IPVFUTURE) );
}

/**
 * @brief Whether absent parts are told from empty ones, and the relative forms
 *        parse: a network-path reference and the empty one.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_marks_hold(void)
{
    struct dj_net_url marked  = { .port = 0u };
    struct dj_net_url network = { .port = 0u };
    struct dj_net_url empty   = { .port = 0u };

    return ( (d_tests_url_parse_cstr("http://@h:?",
                                     &marked,
                                     NULL) == D_NET_URL_OK)  &&
             (marked.has_userinfo)                           &&
             (marked.has_port)                               &&
             (marked.has_query)                              &&
             (!marked.has_fragment)                          &&
             (marked.port_text.length == 0u)                 &&
             (d_tests_url_parse_cstr("//h/p",
                                     &network,
                                     NULL) == D_NET_URL_OK)  &&
             (network.has_authority)                         &&
             (!d_net_url_is_absolute(&network))              &&
             (d_tests_url_parse_cstr("",
                                     &empty,
                                     NULL) == D_NET_URL_OK)  &&
             (!empty.has_authority)                          &&
             (empty.path.length == 0u) );
}

/*
d_tests_net_url_components
  URL components.
  Tests the following:
  - every component of a full URL, without its delimiters
  - each host kind: a name, IPv4, IPv6 with a zone, IPvFuture
  - absent parts told from empty ones
  - relative references: network-path and empty
*/
bool
d_tests_net_url_components(
    struct dj_test_suite* _suite
)
{
    const char* const                TEST   = "d_net_url_parse";
    const struct dj_tests_url_expect FULL   = { "https",
                                               "user:pw",
                                               "Example.COM",
                                               "/a/b;p",
                                               "q=1",
                                               "f" };
    struct dj_net_url                url    = { .port = 0u };
    bool                             result = true;

    const bool full = ( (d_tests_url_parse_cstr(
                             "https://user:pw@Example.COM:8443/a/b;p?q=1#f",
                             &url,
                             NULL) == D_NET_URL_OK)             &&
                        (d_tests_url_parts_are(&url,
                                               &FULL))          &&
                        (url.port == 8443u)                     &&
                        (url.host_kind == D_NET_URL_HOST_NAME)  &&
                        (d_net_url_is_absolute(&url)) );

    result = D_TESTS_NET_ASSERT(full,
                                TEST,
                                "a full URL splits into its components",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_url_kinds_hold(),
                                TEST,
                                "names, IPv4, zoned IPv6, IPvFuture",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_url_marks_hold(),
                                TEST,
                                "absent parts are told from empty ones",
                                _suite) && result;

    return result;
}

/**
 * @brief Whether an authority parses alone, with the host, port, and userinfo
 *        presence given.
 *
 * @param[in] _text  the text.
 * @param[in] _host  the host expected.
 * @param[in] _port  the port expected.
 * @param[in] _kind  the host's kind expected.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_authority_ok(
    const char*          _text,
    const char*          _host,
    dj_net_port          _port,
    enum dj_net_url_host _kind
)
{
    struct dj_net_url url = { .port = 0u };

    return ( (d_net_url_parse_authority(d_tests_url_cstr(_text),
                                        &url,
                                        NULL) == D_NET_URL_OK)  &&
             (url.has_authority)                                &&
             (d_tests_url_text_is(url.host,
                                  _host))                       &&
             (url.port == _port)                                &&
             (url.host_kind == _kind) );
}

/**
 * @brief Whether an authority is refused with an error, at an offset.
 *
 * @param[in] _text   the text.
 * @param[in] _error  the error expected.
 * @param[in] _at     the offset expected.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_authority_refused(
    const char*           _text,
    enum dj_net_url_error _error,
    size_t                _at
)
{
    struct dj_net_url url   = { .port = 0u };
    size_t            where = 99u;

    return ( (d_net_url_parse_authority(d_tests_url_cstr(_text),
                                        &url,
                                        &where) == _error)  &&
             (where == _at)                                 &&
             (url.text.data == NULL) );
}

/*
d_tests_net_url_authority
  URL authorities.
  Tests the following:
  - an authority alone: a name and port, an IPv6 literal, userinfo, and the
    empty authority an HTTP Host may be
  - refusals, each at its offset: a path character, a port out of range,
    an unclosed bracket
*/
bool
d_tests_net_url_authority(
    struct dj_test_suite* _suite
)
{
    struct dj_net_url user   = { .port = 0u };
    bool              result = true;

    result = D_TESTS_NET_ASSERT(
                 (d_tests_url_authority_ok("example.com:8080",
                                           "example.com",
                                           8080u,
                                           D_NET_URL_HOST_NAME))    &&
                 (d_tests_url_authority_ok("[::1]:443",
                                           "::1",
                                           443u,
                                           D_NET_URL_HOST_IPV6))    &&
                 (d_tests_url_authority_ok("",
                                           "",
                                           0u,
                                           D_NET_URL_HOST_NAME))    &&
                 (d_net_url_parse_authority(d_tests_url_cstr("user@h"),
                                            &user,
                                            NULL) == D_NET_URL_OK)  &&
                 (user.has_userinfo)                                &&
                 (d_tests_url_text_is(user.userinfo,
                                      "user")),
                 "d_net_url_parse_authority",
                 "names, IPv6, userinfo, and the empty authority",
                 _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_tests_url_authority_refused("h/x",
                                                D_NET_URL_ERROR_HOST,
                                                1u))  &&
                 (d_tests_url_authority_refused("h:99999",
                                                D_NET_URL_ERROR_PORT,
                                                2u))  &&
                 (d_tests_url_authority_refused("[::1",
                                                D_NET_URL_ERROR_IP_LITERAL,
                                                0u)),
                 "d_net_url_parse_authority",
                 "refusals name their error and offset",
                 _suite) && result;

    return result;
}

/*
d_tests_net_url_refusals
  URL refusals.
  Tests the following:
  - each malformed reference in dj_internal_refusals gets its error, at its
    offset
  - a refused parse zeroes the result
  - NULL arguments are refused
*/
bool
d_tests_net_url_refusals(
    struct dj_test_suite* _suite
)
{
    const char* const         TEST    = "d_net_url_parse refusals";
    const struct dj_pack_text NO_TEXT = { NULL,
                                         3u };
    const size_t              count   = sizeof(dj_internal_refusals) /
                                        sizeof(dj_internal_refusals[0]);
    struct dj_net_url         url     = { .port = 0u };
    size_t                    matched = 0u;
    bool                      result  = true;

    // the first mismatch, named in the message
    char message[160] = "every refusal names its error and offset";

    // each refusal, error and offset both
    for (size_t i = 0u; i < count; ++i)
    {
        size_t                      at    = 99u;
        const enum dj_net_url_error found =
            d_tests_url_parse_cstr(dj_internal_refusals[i].text,
                                   &url,
                                   &at);

        // a match, or the first mismatch recorded
        if ( (found == dj_internal_refusals[i].error)  &&
             (at == dj_internal_refusals[i].at)        &&
             (url.text.data == NULL) )
        {
            matched += 1u;
        }
        else if (matched == i)
        {
            (void)snprintf(message,
                           sizeof(message),
                           "\"%s\": %s at %zu",
                           dj_internal_refusals[i].text,
                           d_net_url_error_name(found),
                           at);
        }
    }

    result = D_TESTS_NET_ASSERT(matched == count,
                                TEST,
                                message,
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_net_url_parse(d_tests_url_cstr("x"),
                                  NULL,
                                  NULL) == D_NET_URL_ERROR_INVALID_ARGUMENT) &&
                 (d_net_url_parse(NO_TEXT,
                                  &url,
                                  NULL) == D_NET_URL_ERROR_INVALID_ARGUMENT),
                 TEST,
                 "NULL arguments are refused",
                 _suite) && result;

    return result;
}

/**
 * @brief How many of a list of hosts, each put in "http://<host>/", parse, and
 *        of kind _kind.
 *
 * @param[in] _hosts  the hosts.
 * @param[in] _count  how many.
 * @param[in] _kind   the kind they must be.
 * @return how many did.
 */
static
size_t
d_tests_url_count_valid(
    const char* const*   _hosts,
    size_t               _count,
    enum dj_net_url_host _kind
)
{
    size_t valid = 0u;

    // each host, inside a URL
    for (size_t i = 0u; i < _count; ++i)
    {
        struct dj_net_url url = { .port = 0u };

        // the text as a URL
        char text[96] = { 0 };

        (void)snprintf(text,
                       sizeof(text),
                       "http://%s/",
                       _hosts[i]);

        // parsed, and of the kind asked
        if ( (d_tests_url_parse_cstr(text,
                                     &url,
                                     NULL) == D_NET_URL_OK) &&
             (url.host_kind == _kind) )
        {
            valid += 1u;
        }
    }

    return valid;
}

/*
d_tests_net_url_hosts
  URL hosts.
  Tests the following:
  - every literal in dj_internal_ipv6_valid parses as IPv6, and none in
    dj_internal_ipv6_invalid
  - dotted-decimal hosts are IPv4 only when strictly so; otherwise names
*/
bool
d_tests_net_url_hosts(
    struct dj_test_suite* _suite
)
{
    const char* const TEST     = "IP literals and IPv4";
    const size_t      valid    = sizeof(dj_internal_ipv6_valid) /
                                 sizeof(dj_internal_ipv6_valid[0]);
    const size_t      invalid  = sizeof(dj_internal_ipv6_invalid) /
                                 sizeof(dj_internal_ipv6_invalid[0]);
    const char* const ipv4[]   = { "192.168.0.1", "0.0.0.0",
                                   "255.255.255.255" };
    const char* const names[]  = { "256.1.1.1", "01.2.3.4", "1.2.3",
                                   "1.2.3.4.5", "example.com" };
    bool              result   = true;

    result = D_TESTS_NET_ASSERT(
                 d_tests_url_count_valid(dj_internal_ipv6_valid,
                                         valid,
                                         D_NET_URL_HOST_IPV6) == valid,
                 TEST,
                 "every valid IPv6 literal parses as IPv6",
                 _suite) && result;
    result =
        D_TESTS_NET_ASSERT(d_tests_url_count_valid(dj_internal_ipv6_invalid,
                                                   invalid,
                                                   D_NET_URL_HOST_IPV6) == 0u,
                           TEST,
                           "no malformed IPv6 literal parses",
                           _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_tests_url_count_valid(ipv4,
                                          3u,
                                          D_NET_URL_HOST_IPV4) == 3u) &&
                 (d_tests_url_count_valid(names,
                                          5u,
                                          D_NET_URL_HOST_NAME) == 5u),
                 TEST,
                 "strict dotted-decimal is IPv4; the rest are names",
                 _suite) && result;

    return result;
}

/*
d_tests_net_url_format
  URL format.
  Tests the following:
  - each of dj_internal_round_trips recomposes to its own text, empty parts kept
  - a buffer too small reports BUFFER_TOO_SMALL and the exact length
*/
bool
d_tests_net_url_format(
    struct dj_test_suite* _suite
)
{
    const char* const TEST   = "d_net_url_format";
    const size_t      count  = sizeof(dj_internal_round_trips) /
                               sizeof(dj_internal_round_trips[0]);
    size_t            same   = 0u;
    size_t            length = 0u;
    struct dj_net_url url    = { .port = 0u };
    bool              result = true;

    // the recomposed text
    char text[128] = { 0 };

    // each reference, parsed and recomposed
    for (size_t i = 0u; i < count; ++i)
    {
        // parsed, recomposed, and unchanged
        if ( (d_tests_url_parse_cstr(dj_internal_round_trips[i],
                                     &url,
                                     NULL) == D_NET_URL_OK)  &&
             (d_net_url_format(&url,
                               text,
                               sizeof(text),
                               &length) == D_NET_URL_OK)     &&
             (strcmp(text,
                     dj_internal_round_trips[i]) == 0) )
        {
            same += 1u;
        }
    }

    const bool sized = ( (d_tests_url_parse_cstr(dj_internal_round_trips[0],
                                                 &url,
                                                 NULL) == D_NET_URL_OK)  &&
                         (d_net_url_format(&url,
                                           NULL,
                                           0u,
                                           &length) ==
                          D_NET_URL_ERROR_BUFFER_TOO_SMALL)              &&
                         (length == strlen(dj_internal_round_trips[0])) );

    result = D_TESTS_NET_ASSERT(same == count,
                                TEST,
                                "every reference recomposes to itself",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(sized,
                                TEST,
                                "a sizing call reports the exact length",
                                _suite) && result;

    return result;
}

/**
 * @brief Whether a relative base is refused, and a sizing call reports a length
 *        that then suffices for the target.
 *
 * @param[in] _base  an absolute base.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_resolve_edges(
    const struct dj_net_url* _base
)
{
    struct dj_net_url ref    = { .port = 0u };
    size_t            length = 0u;

    // the target
    char target[128] = { 0 };

    return ( (d_tests_url_parse_cstr("../g",
                                     &ref,
                                     NULL) == D_NET_URL_OK)        &&
             (d_net_url_resolve(&ref,
                                &ref,
                                target,
                                sizeof(target),
                                &length) == D_NET_URL_ERROR_BASE)  &&
             (d_net_url_resolve(_base,
                                &ref,
                                NULL,
                                0u,
                                &length) ==
              D_NET_URL_ERROR_BUFFER_TOO_SMALL)                    &&
             (length >= strlen("http://a/b/g"))                    &&
             (d_net_url_resolve(_base,
                                &ref,
                                target,
                                length + 1u,
                                &length) == D_NET_URL_OK)          &&
             (strcmp(target,
                     "http://a/b/g") == 0) );
}

/**
 * @brief Whether a base without an authority gives a target without one, whose
 *        path that would begin with "//" keeps a dot segment ahead of it.
 *
 * @return true if so, and a sizing call's length suffices; false otherwise.
 */
static
bool
d_tests_url_resolve_bare(void)
{
    struct dj_net_url base   = { .port = 0u };
    struct dj_net_url ref    = { .port = 0u };
    struct dj_net_url whole  = { .port = 0u };
    size_t            length = 0u;

    // the target
    char target[64] = { 0 };

    return ( (d_tests_url_parse_cstr("x:/a/b",
                                     &base,
                                     NULL) == D_NET_URL_OK)  &&
             (d_tests_url_parse_cstr("..//h/p",
                                     &ref,
                                     NULL) == D_NET_URL_OK)  &&
             (d_net_url_resolve(&base,
                                &ref,
                                NULL,
                                0u,
                                &length) ==
              D_NET_URL_ERROR_BUFFER_TOO_SMALL)              &&
             (length < sizeof(target))                       &&
             (d_net_url_resolve(&base,
                                &ref,
                                target,
                                length + 1u,
                                &length) == D_NET_URL_OK)    &&
             (strcmp(target,
                     "x:/.//h/p") == 0)                      &&
             (d_tests_url_parse_cstr(target,
                                     &whole,
                                     NULL) == D_NET_URL_OK)  &&
             (!whole.has_authority) );
}

/*
d_tests_net_url_resolve
  URL resolution.
  Tests the following:
  - every example of RFC 3986, section 5.4, normal and abnormal
  - a relative base is refused
  - a buffer too small reports a length that then suffices
  - a target's path is never read as its authority
*/
bool
d_tests_net_url_resolve(
    struct dj_test_suite* _suite
)
{
    const char* const TEST   = "d_net_url_resolve";
    const size_t      count  = sizeof(dj_internal_resolutions) /
                               sizeof(dj_internal_resolutions[0]);
    struct dj_net_url base   = { .port = 0u };
    struct dj_net_url ref    = { .port = 0u };
    size_t            right  = 0u;
    size_t            length = 0u;
    bool              result = true;

    // the target, and the first wrong one, named
    char target[128] = { 0 };
    char message[160] = "all RFC 3986 section 5.4 examples resolve";

    (void)d_tests_url_parse_cstr("http://a/b/c/d;p?q",
                                 &base,
                                 NULL);

    // each example
    for (size_t i = 0u; i < count; ++i)
    {
        // parsed, resolved, and as the RFC says
        if ( (d_tests_url_parse_cstr(dj_internal_resolutions[i].input,
                                     &ref,
                                     NULL) == D_NET_URL_OK)  &&
             (d_net_url_resolve(&base,
                                &ref,
                                target,
                                sizeof(target),
                                &length) == D_NET_URL_OK)    &&
             (strcmp(target,
                     dj_internal_resolutions[i].expected) == 0) )
        {
            right += 1u;
        }
        else if (right == i)
        {
            (void)snprintf(message,
                           sizeof(message),
                           "\"%s\" resolved to \"%s\"",
                           dj_internal_resolutions[i].input,
                           target);
        }
    }

    result = D_TESTS_NET_ASSERT(right == count,
                                TEST,
                                message,
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_url_resolve_edges(&base),
                                TEST,
                                "a relative base is refused; sizing works",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_url_resolve_bare(),
                                TEST,
                                "a path does not become a host",
                                _suite) && result;

    return result;
}

/**
 * @brief How many pairs a function taking a parsed URL maps as expected.
 *
 * @param[in] _pairs  the pairs.
 * @param[in] _count  how many.
 * @return how many did.
 */
static
size_t
d_tests_url_matches(
    const struct dj_tests_url_pair* _pairs,
    size_t                          _count
)
{
    size_t same = 0u;

    // each pair, normalized and compared
    for (size_t i = 0u; i < _count; ++i)
    {
        struct dj_net_url url    = { .port = 0u };
        size_t            length = 0u;

        // the normal form
        char text[128] = { 0 };

        // parsed, normalized, and as expected
        if ( (d_tests_url_parse_cstr(_pairs[i].input,
                                     &url,
                                     NULL) == D_NET_URL_OK)  &&
             (d_net_url_normalize(&url,
                                  text,
                                  sizeof(text),
                                  &length) == D_NET_URL_OK)  &&
             (strcmp(text,
                     _pairs[i].expected) == 0) )
        {
            same += 1u;
        }
    }

    return same;
}

/*
d_tests_net_url_normalize
  URL normal forms.
  Tests the following:
  - case, escapes, dot segments, default and empty ports, and the empty
    web path, as dj_internal_normalizations lists them
  - an IPv6 zone keeps its case; a relative reference keeps its dots
  - a path that would begin with "//", and be a host, begins with "/.//"
*/
bool
d_tests_net_url_normalize(
    struct dj_test_suite* _suite
)
{
    const size_t count = sizeof(dj_internal_normalizations) /
                         sizeof(dj_internal_normalizations[0]);

    return D_TESTS_NET_ASSERT(d_tests_url_matches(dj_internal_normalizations,
                                                  count) == count,
                              "d_net_url_normalize",
                              "every reference takes its normal form",
                              _suite);
}

/**
 * @brief Whether raw text encodes, for a part, to exactly the expected text.
 *
 * @param[in] _raw       the raw text.
 * @param[in] _part      the part.
 * @param[in] _expected  the text expected.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_encodes_to(
    const char*          _raw,
    enum dj_net_url_part _part,
    const char*          _expected
)
{
    size_t length = 0u;

    // the encoding
    char text[64] = { 0 };

    return ( (d_net_url_encode(d_tests_url_cstr(_raw),
                               _part,
                               text,
                               sizeof(text),
                               &length) == D_NET_URL_OK)  &&
             (length == strlen(_expected))                &&
             (strcmp(text,
                     _expected) == 0) );
}

/**
 * @brief Whether text decodes to exactly the expected bytes; with NULL
 *        expected, whether it is refused as a malformed escape.
 *
 * @param[in] _encoded   the encoded text.
 * @param[in] _expected  the bytes expected; NULL for a refusal.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_decodes_to(
    const char* _encoded,
    const char* _expected
)
{
    size_t length = 0u;

    // the decoding
    char text[64] = { 0 };

    const enum dj_net_url_error found =
        d_net_url_decode(d_tests_url_cstr(_encoded),
                         text,
                         sizeof(text),
                         &length);

    return (_expected) ? ( (found == D_NET_URL_OK) &&
                           (strcmp(text,
                                   _expected) == 0) )
                       : (found == D_NET_URL_ERROR_PERCENT);
}

/**
 * @brief Whether sizing calls, with no buffer, report the exact lengths.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_tests_url_sizes_exactly(void)
{
    size_t encoded = 0u;
    size_t decoded = 0u;

    // each call with no buffer reports the length it needs
    const enum dj_net_url_error encode_said =
        d_net_url_encode(d_tests_url_cstr("a b/c?d#e%f"),
                         D_NET_URL_PART_QUERY,
                         NULL,
                         0u,
                         &encoded);
    const enum dj_net_url_error decode_said =
        d_net_url_decode(d_tests_url_cstr("%41%42"),
                         NULL,
                         0u,
                         &decoded);

    return ( (encode_said == D_NET_URL_ERROR_BUFFER_TOO_SMALL)  &&
             (encoded == strlen("a%20b/c?d%23e%25f"))           &&
             (decode_said == D_NET_URL_ERROR_BUFFER_TOO_SMALL)  &&
             (decoded == 2u) );
}

/*
d_tests_net_url_percent
  URL escapes.
  Tests the following:
  - each part encodes exactly what it must, '%' included, in uppercase
  - decoding reverses encoding, and refuses a malformed escape
  - sizing calls report exact lengths
*/
bool
d_tests_net_url_percent(
    struct dj_test_suite* _suite
)
{
    const char* const TEST   = "percent-encoding";
    const char* const RAW    = "a b/c?d#e%f";
    bool              result = true;

    // each part encodes what it must
    const bool component = d_tests_url_encodes_to(RAW,
                                                  D_NET_URL_PART_COMPONENT,
                                                  "a%20b%2Fc%3Fd%23e%25f");
    const bool segment   = d_tests_url_encodes_to(RAW,
                                                  D_NET_URL_PART_SEGMENT,
                                                  "a%20b%2Fc%3Fd%23e%25f");
    const bool path      = d_tests_url_encodes_to(RAW,
                                                  D_NET_URL_PART_PATH,
                                                  "a%20b/c%3Fd%23e%25f");
    const bool query     = d_tests_url_encodes_to(RAW,
                                                  D_NET_URL_PART_QUERY,
                                                  "a%20b/c?d%23e%25f");
    const bool encoded   = ( component  &&
                             segment    &&
                             path       &&
                             query );

    // decoding reverses encoding, and refuses a malformed escape
    const bool reversed = ( (d_tests_url_decodes_to("a%20b%2Fc%3Fd%23e%25f",
                                                    RAW))   &&
                            (d_tests_url_decodes_to("%41%42",
                                                    "AB"))  &&
                            (d_tests_url_decodes_to("%zz",
                                                    NULL))  &&
                            (d_tests_url_decodes_to("%4",
                                                    NULL)) );

    result = D_TESTS_NET_ASSERT(encoded,
                                TEST,
                                "each part encodes what it must",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(reversed,
                                TEST,
                                "decoding reverses; bad escapes refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_url_sizes_exactly(),
                                TEST,
                                "sizing calls report exact lengths",
                                _suite) && result;

    return result;
}

/**
 * @brief How many of dj_internal_endpoints reach exactly their host and port,
 *        over TCP.
 *
 * @return how many did.
 */
static
size_t
d_tests_url_reaches(void)
{
    const size_t count   = sizeof(dj_internal_endpoints) /
                           sizeof(dj_internal_endpoints[0]);
    size_t       reached = 0u;

    // each URL, parsed and taken to its endpoint
    for (size_t i = 0u; i < count; ++i)
    {
        struct dj_net_url      url      = { .port = 0u };
        struct dj_net_endpoint endpoint = { .port = 0u };

        // parsed, reached, and exactly as listed
        if ( (d_tests_url_parse_cstr(dj_internal_endpoints[i].url,
                                     &url,
                                     NULL) == D_NET_URL_OK)    &&
             (d_net_url_endpoint(&url,
                                 &endpoint) == D_NET_OK)       &&
             (strcmp(endpoint.host,
                     dj_internal_endpoints[i].host) == 0)      &&
             (endpoint.port == dj_internal_endpoints[i].port)  &&
             (endpoint.protocol == D_NET_PROTOCOL_TCP) )
        {
            reached += 1u;
        }
    }

    return reached;
}

/**
 * @brief How many of dj_internal_unreachable parse and yet have no endpoint.
 *
 * @return how many did.
 */
static
size_t
d_tests_url_unreachable(void)
{
    const size_t count   = sizeof(dj_internal_unreachable) /
                           sizeof(dj_internal_unreachable[0]);
    size_t       refused = 0u;

    // each URL, parsed and refused an endpoint
    for (size_t i = 0u; i < count; ++i)
    {
        struct dj_net_url      url      = { .port = 0u };
        struct dj_net_endpoint endpoint = { .port = 0u };

        // parsed, then refused
        if ( (d_tests_url_parse_cstr(dj_internal_unreachable[i],
                                     &url,
                                     NULL) == D_NET_URL_OK) &&
             (d_net_url_endpoint(&url,
                                 &endpoint) ==
              D_NET_ERROR_ADDRESS_INVALID) )
        {
            refused += 1u;
        }
    }

    return refused;
}

/*
d_tests_net_url_endpoints
  URL endpoints.
  Tests the following:
  - a URL's endpoint: its host, and its port or its scheme's default
  - zones and escaped names decode; brackets go
  - no authority, no port, IPvFuture, and non-ASCII names are refused
  - default ports and TLS schemes, without case
*/
bool
d_tests_net_url_endpoints(
    struct dj_test_suite* _suite
)
{
    const char* const TEST   = "d_net_url_endpoint";
    bool              result = true;

    const bool schemes = ( (d_net_url_default_port(
                                d_tests_url_cstr("HTTPS")) == 443u)  &&
                           (d_net_url_default_port(
                                d_tests_url_cstr("gopher")) == 0u)   &&
                           (d_net_url_scheme_is_tls(
                                d_tests_url_cstr("Wss")))            &&
                           (!d_net_url_scheme_is_tls(
                                 d_tests_url_cstr("http"))) );

    result = D_TESTS_NET_ASSERT(d_tests_url_reaches() ==
                                sizeof(dj_internal_endpoints) /
                                sizeof(dj_internal_endpoints[0]),
                                TEST,
                                "hosts and ports reach their endpoints",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_url_unreachable() ==
                                sizeof(dj_internal_unreachable) /
                                sizeof(dj_internal_unreachable[0]),
                                TEST,
                                "URLs naming no reachable host are refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(schemes,
                                TEST,
                                "default ports and TLS, without case",
                                _suite) && result;

    return result;
}

// dj_tests_net_url_mapping
//   struct: an error, and the dj_net_error it maps to.
struct dj_tests_net_url_mapping
{
    enum dj_net_url_error error;
    enum dj_net_error     net;
};

/*
d_tests_net_url_errors_to_net
  URL net errors.
  Tests the following:
  - each error maps onto the dj_net_error net.h's rules give it
  - a value outside the enum maps to D_NET_ERROR_UNKNOWN
*/
bool
d_tests_net_url_errors_to_net(
    struct dj_test_suite* _suite
)
{
    const struct dj_tests_net_url_mapping MAP[]  =
    {
        { D_NET_URL_OK,                     D_NET_OK                     },
        { D_NET_URL_ERROR_INVALID_ARGUMENT, D_NET_ERROR_INVALID_ARGUMENT },
        { D_NET_URL_ERROR_SCHEME,           D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_USERINFO,         D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_HOST,             D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_IP_LITERAL,       D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_PORT,             D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_PATH,             D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_QUERY,            D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_FRAGMENT,         D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_PERCENT,          D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_BASE,             D_NET_ERROR_ADDRESS_INVALID  },
        { D_NET_URL_ERROR_BUFFER_TOO_SMALL, D_NET_ERROR_INVALID_ARGUMENT }
    };
    const size_t                          count  = sizeof(MAP) / sizeof(MAP[0]);
    bool                                  mapped = true;
    bool                                  result = true;

    // each error against the table
    for (size_t i = 0u; i < count; ++i)
    {
        mapped = ( (mapped) &&
                   (d_net_url_error_to_net(MAP[i].error) == MAP[i].net) );
    }

    const bool outside =
        (d_net_url_error_to_net((enum dj_net_url_error)99) ==
         D_NET_ERROR_UNKNOWN);

    result = D_TESTS_NET_ASSERT(mapped,
                                "d_net_url_error_to_net",
                                "each error maps by net.h's rules",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(outside,
                                "d_net_url_error_to_net",
                                "a value outside the enum is unknown",
                                _suite) && result;

    return result;
}
