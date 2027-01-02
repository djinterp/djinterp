/*******************************************************************************
* djinterp [desc]                                            desc_of_net_tests.c
*
*   The suite of desc's describers of net's common types (desc/of/net_desc.h),
* in DTest's C face: each type against its describer's record of it; then an
* endpoint, an I/O result, a URL as net's parser makes it, and a pipe's byte
* ring, each in facts and in each ring; every error's phrase against
* d_net_error_string; and a URL's password and query, which show only as far
* as D_CFG_DESC_OF_NET_SECRETS lets them, in prose and in facts. The suite
* passes at each of its settings.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_net_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strcmp
// djinterp
#include "../../../../inc/djinterp/c/desc/of/net_desc.h"  // describers
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  HELPERS
//==============================================================================

#if D_INTERNAL_DESC_OF_NET

// D_TESTS_NET_SECRETS
//   constant: the secrets setting the suite is built at.
#define D_TESTS_NET_SECRETS  D_CFG_DESC_OF_NET_SECRETS

// D_TESTS_NET_TEXT
//   macro: a span over a string literal, its terminator left out.
#define D_TESTS_NET_TEXT(literal_)                                             \
    { (literal_), (sizeof(literal_) - 1u) }

#if (D_TESTS_NET_SECRETS < 2)
/**
 * @brief Whether no kept fact's text holds a secret. A text value is its
 *        size's bytes, which need not end in a terminator, so it is
 *        searched by its size.
 *
 * @param[in] _keep    the keeper.
 * @param[in] _secret  the secret; not empty.
 * @return true when none does.
 */
static
bool
d_internal_tests_net_keeps_none(
    const struct dj_tests_of_keep* _keep,
    const char*                    _secret
)
{
    for (size_t index = 0u; index < _keep->count; ++index)
    {
        const struct dj_ostream_value* value = &_keep->facts[index].value;

        // not text
        if ( (value->kind != (int32_t)D_OSTREAM_VALUE_TEXT) ||
             (value->text == NULL) )
        {
            continue;
        }

        // each place the secret could start
        for (size_t at = 0u; at < value->size; ++at)
        {
            size_t length = 0u;

            // as far as the secret matches
            while ( (_secret[length] != '\0')      &&
                    ((at + length) < value->size)  &&
                    (value->text[at + length] == _secret[length]) )
            {
                ++length;
            }

            if (_secret[length] == '\0')
            {
                return false;
            }
        }
    }

    return true;
}
#endif  // D_TESTS_NET_SECRETS < 2

/**
 * @brief A URL as net's parser makes it.
 *
 * @param[in]  _text  the reference.
 * @param[out] _url   the parsed URL.
 * @return true when it parsed.
 */
static
bool
d_internal_tests_net_url(
    struct dj_pack_text _text,
    struct dj_net_url*  _url
)
{
    size_t error_at = 0u;

    return (d_net_url_parse(_text,
                            _url,
                            &error_at) == D_NET_URL_OK);
}

#endif  // D_INTERNAL_DESC_OF_NET


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_desc_of_net_layout
  net's records against its types.
  Tests the following:
  - each type against its record, and the describers' build against this
    program's, as d_tests_of_layout does
*/
static
void
d_tests_desc_of_net_layout(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_of_layout* rows  = NULL;
    size_t count = d_desc_of_net_layout_here(&rows);
    size_t index = count;
    int    agree = d_desc_of_net_agrees(&index);

    d_tests_of_layout(_suite,
                      "net's",
                      D_INTERNAL_DESC_OF_NET,
                      rows,
                      count,
                      agree,
                      index);

    return;
}

#if D_INTERNAL_DESC_OF_NET

/*
d_tests_desc_of_net_endpoint
  An endpoint.
  Tests the following:
  - the host, the port and the protocol, as facts
  - the noun by the protocol; the host and port at the line; a Unix socket
    has no port, and a protocol net does not name is a network endpoint
  - a host that fills its array without a terminator is read no further
*/
static
void
d_tests_desc_of_net_endpoint(
    struct dj_test_suite* _suite
)
{
    struct dj_net_endpoint  endpoint  = { { 0 }, 443u, D_NET_PROTOCOL_TCP };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "an endpoint");
    endpoint.host[0] = 'd';
    endpoint.host[1] = 'b';
    endpoint.host[2] = '.';
    endpoint.host[3] = 'x';
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_net_endpoint),
                                     &endpoint,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "host",
                                    "db.x"))       &&
                   (d_tests_of_is(&keep,
                                  "port",
                                  0u,
                                  443u))           &&
                   (d_tests_of_text(&keep,
                                    "protocol",
                                    "tcp")) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_net_endpoint),
                         &endpoint,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "TCP",
                    text,
                    D_TESTS_OF_A "TCP endpoint at db.x, with port 443");
    endpoint.protocol = D_NET_PROTOCOL_UNIX;
    (void)d_tests_of_say(D_DESC_OF(dj_net_endpoint),
                         &endpoint,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a Unix socket",
                    text,
                    D_TESTS_OF_A "Unix socket endpoint at db.x");
    endpoint.protocol = D_NET_PROTOCOL_UDP;
    endpoint.host[0]  = '\0';
    endpoint.port     = 53u;
    (void)d_tests_of_say(D_DESC_OF(dj_net_endpoint),
                         &endpoint,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "UDP, no host",
                    text,
                    D_TESTS_OF_A "UDP endpoint with port 53");
    endpoint.protocol = (enum dj_net_protocol)9;
    (void)d_tests_of_say(D_DESC_OF(dj_net_endpoint),
                         &endpoint,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "unnamed",
                    text,
                    "network endpoint");
#else
    (void)text;
#endif

    // a host with no terminator: the array's bytes, and no further
    endpoint.protocol = (enum dj_net_protocol)9;
    for (size_t index = 0u; index < sizeof(endpoint.host); ++index)
    {
        endpoint.host[index] = 'h';
    }

    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_net_endpoint),
                                     &endpoint,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "protocol",
                                    "unknown"))    &&
                   (d_tests_of_find(&keep,
                                    "host",
                                    0u) != NULL)   &&
                   (d_tests_of_find(&keep,
                                    "host",
                                    0u)->value.size ==
                    sizeof(endpoint.host)) ));

    return;
}

/*
d_tests_desc_of_net_io_result
  An I/O result.
  Tests the following:
  - bytes moved, the end of the stream, and a failure with its error
  - every error's phrase is d_net_error_string's, and one net does not
    name is "unknown error"
*/
static
void
d_tests_desc_of_net_io_result(
    struct dj_test_suite* _suite
)
{
    struct dj_net_io_result result    = { 512u, D_NET_OK };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[256] = { 0 };
    bool                    phrases   = true;

    (void)d_test_suite_test(_suite,
                            "an I/O result");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_net_io_result),
                                     &result,
                                     &keep) == 0)  &&
                   (d_tests_of_is(&keep,
                                  "count",
                                  0u,
                                  512u))           &&
                   (d_tests_of_text(&keep,
                                    "error",
                                    "none"))       &&
                   (d_tests_of_flag(&keep,
                                    "ok",
                                    1u))           &&
                   (d_tests_of_flag(&keep,
                                    "eof",
                                    0u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_net_io_result),
                         &result,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "bytes",
                    text,
                    D_TESTS_OF_AN "I/O result of 512 bytes");
    result.count = 0u;
    (void)d_tests_of_say(D_DESC_OF(dj_net_io_result),
                         &result,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the end",
                    text,
                    D_TESTS_OF_AN "I/O result at the end of the stream");
    result.count = 1u;
    result.error = D_NET_ERROR_TIMED_OUT;
    (void)d_tests_of_say(D_DESC_OF(dj_net_io_result),
                         &result,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a failure",
                    text,
                    D_TESTS_OF_A "failed I/O result of 1 byte, with the error "
                    "timed out");
#else
    (void)text;
#endif

    // every error, and one past them, as d_net_error_string phrases it
    for (int32_t error = 0; error <= 22; ++error)
    {
        result.count = 0u;
        result.error = (enum dj_net_error)error;

        phrases = ( (phrases)                       &&
                    (d_tests_of_facts(D_DESC_OF(dj_net_io_result),
                                      &result,
                                      &keep) == 0)  &&
                    (d_tests_of_text(&keep,
                                     "error",
                                     d_net_error_string(result.error))) );
    }

    D_TESTS_FACT(_suite,
                 phrases);
    D_TESTS_FACT(_suite,
                 d_tests_of_flag(&keep,
                                 "ok",
                                 0u));

    return;
}

/*
d_tests_desc_of_net_url
  A URL, as net's parser makes it.
  Tests the following:
  - its parts as facts, and its user and host at the line
  - its password and query show only as far as the build's setting lets
    them: given, by default; the query in full and the text masked at 1;
    everything at 2. Neither shows in a fact where it must not
  - a relative reference, and a URL without a password, whose text shows
    in full from 1
*/
static
void
d_tests_desc_of_net_url(
    struct dj_test_suite* _suite
)
{
    struct dj_pack_text     full      = D_TESTS_NET_TEXT(
        "https://app:hunter2@db.example:8443/orders?token=t0k3n#top");
    struct dj_pack_text     relative  = D_TESTS_NET_TEXT("../a/b");
    struct dj_pack_text     plain     = D_TESTS_NET_TEXT("http://db.example/");
    struct dj_net_url       url;
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[400] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a URL");
    // parsed outside the facts' checks, which a build without facts leaves
    // out
    D_TEST_CHECK(_suite,
                 d_internal_tests_net_url(full,
                                          &url));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_net_url),
                                     &url,
                                     &keep) == 0)   &&
                   (d_tests_of_text(&keep,
                                    "scheme",
                                    "https"))       &&
                   (d_tests_of_text(&keep,
                                    "host",
                                    "db.example"))  &&
                   (d_tests_of_text(&keep,
                                    "host_kind",
                                    "name"))        &&
                   (d_tests_of_is(&keep,
                                  "port",
                                  0u,
                                  8443u))           &&
                   (d_tests_of_text(&keep,
                                    "path",
                                    "/orders"))     &&
                   (d_tests_of_flag(&keep,
                                    "query_set",
                                    1u))            &&
                   (d_tests_of_text(&keep,
                                    "fragment",
                                    "top"))         &&
                   (d_tests_of_text(&keep,
                                    "user",
                                    "app"))         &&
                   (d_tests_of_flag(&keep,
                                    "password_set",
                                    1u)) ));
#if (D_TESTS_NET_SECRETS == 0)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "query",
                                    NULL))                       &&
                   (d_tests_of_text(&keep,
                                    "password",
                                    NULL))                       &&
                   (d_tests_of_text(&keep,
                                    "text",
                                    NULL))                       &&
                   (d_internal_tests_net_keeps_none(&keep,
                                                    "hunter2"))  &&
                   (d_internal_tests_net_keeps_none(&keep,
                                                    "t0k3n")) ));
#elif (D_TESTS_NET_SECRETS == 1)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "query",
                                    "token=t0k3n"))  &&
                   (d_tests_of_text(&keep,
                                    "password",
                                    NULL))           &&
                   (d_tests_of_text(&keep,
                                    "text",
                                    NULL))           &&
                   (d_internal_tests_net_keeps_none(&keep,
                                                    "hunter2")) ));
#else
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "query",
                                    "token=t0k3n"))  &&
                   (d_tests_of_text(&keep,
                                    "password",
                                    "hunter2"))      &&
                   (d_tests_of_text(&keep,
                                    "text",
                                    "https://app:hunter2@db.example:8443/"
                                    "orders?token=t0k3n#top")) ));
#endif

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_net_url),
                         &url,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
#if (D_TESTS_NET_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "withheld",
                    text,
                    D_TESTS_OF_A "URL for db.example, with user app, a "
                    "password and a query. Its scheme is https. Its port is "
                    "8443. Its path is /orders. Its fragment is top.");
#elif (D_TESTS_NET_SECRETS == 1)
    D_TESTS_OF_SAYS(_suite,
                    "masked",
                    text,
                    D_TESTS_OF_A "URL for db.example, with user app and a "
                    "password. Its scheme is https. Its port is 8443. Its "
                    "path is /orders. Its query is token=t0k3n. Its fragment "
                    "is top. Its text is https://app:****@db.example:8443/"
                    "orders?token=t0k3n#top.");
#else
    D_TESTS_OF_SAYS(_suite,
                    "shown",
                    text,
                    D_TESTS_OF_A "URL for db.example, with user app and a "
                    "password. Its scheme is https. Its port is 8443. Its "
                    "path is /orders. Its query is token=t0k3n. Its fragment "
                    "is top. Its text is https://app:hunter2@db.example:8443/"
                    "orders?token=t0k3n#top. Its password is hunter2.");
#endif
#endif  // D_TESTS_OF_FULL_BUILD

    // a relative reference
    D_TEST_CHECK(_suite,
                 d_internal_tests_net_url(relative,
                                          &url));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_net_url),
                                     &url,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "scheme",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "host_kind",
                                    "none"))       &&
                   (d_tests_of_flag(&keep,
                                    "password_set",
                                    0u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_net_url),
                         &url,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
#if (D_TESTS_NET_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "relative",
                    text,
                    D_TESTS_OF_A "relative URL. Its path is ../a/b.");
#else
    D_TESTS_OF_SAYS(_suite,
                    "relative",
                    text,
                    D_TESTS_OF_A "relative URL. Its path is ../a/b. Its text "
                    "is ../a/b.");
#endif
#endif

    // no password: the text in full from 1
    D_TEST_CHECK(_suite,
                 d_internal_tests_net_url(plain,
                                          &url));
    D_TESTS_FACT(_suite,
                 d_tests_of_facts(D_DESC_OF(dj_net_url),
                                  &url,
                                  &keep) == 0);
#if (D_TESTS_NET_SECRETS >= 1)
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "text",
                                 "http://db.example/"));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "text",
                                 NULL));
#endif
    (void)text;

    return;
}

/*
d_tests_desc_of_net_ring
  A pipe's byte ring.
  Tests the following:
  - its capacity, what waits, and where the next byte is read
  - closed, abandoned, empty and full; no storage, in detail
*/
static
void
d_tests_desc_of_net_ring(
    struct dj_test_suite* _suite
)
{
    unsigned char           storage[64] = { 0 };
    struct dj_net_ring      ring        = { storage, sizeof(storage), 4u,
                                            12u, false, false };
    struct dj_tests_of_keep keep        = { 0 };
    char                    text[256]   = { 0 };

    (void)d_test_suite_test(_suite,
                            "a byte ring");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_net_ring),
                                     &ring,
                                     &keep) == 0)  &&
                   (d_tests_of_is(&keep,
                                  "capacity",
                                  0u,
                                  64u))            &&
                   (d_tests_of_is(&keep,
                                  "size",
                                  0u,
                                  12u))            &&
                   (d_tests_of_is(&keep,
                                  "head",
                                  0u,
                                  4u))             &&
                   (d_tests_of_flag(&keep,
                                    "closed",
                                    0u))           &&
                   (d_tests_of_flag(&keep,
                                    "storage",
                                    1u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_net_ring),
                         &ring,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "waiting",
                    text,
                    D_TESTS_OF_A "byte ring of 64 bytes, with 12 bytes "
                    "waiting. Its next byte is read at offset 4.");
    ring.size   = 0u;
    ring.closed = true;
    (void)d_tests_of_say(D_DESC_OF(dj_net_ring),
                         &ring,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "closed and empty",
                    text,
                    D_TESTS_OF_A "closed, empty byte ring of 64 bytes");
    ring.size      = 64u;
    ring.closed    = false;
    ring.abandoned = true;
    (void)d_tests_of_say(D_DESC_OF(dj_net_ring),
                         &ring,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "abandoned and full",
                    text,
                    D_TESTS_OF_AN "abandoned, full byte ring of 64 bytes");
    ring.data      = NULL;
    ring.capacity  = 0u;
    ring.size      = 0u;
    ring.abandoned = false;
    (void)d_tests_of_say(D_DESC_OF(dj_net_ring),
                         &ring,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "no storage",
                    text,
                    D_TESTS_OF_AN "empty byte ring. It has no storage.");
    (void)d_tests_of_say(D_DESC_OF(dj_net_ring),
                         &ring,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the name",
                    text,
                    "byte ring");
#else
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_net_declare
  net's types declared to desc.
  Tests the following:
  - each type's name is an identifier, so it declares to desc
*/
static
void
d_tests_desc_of_net_declare(
    struct dj_test_suite* _suite
)
{
    bool declared =
        ( (d_desc_declare(D_DESC_OF(dj_net_endpoint)) == 0)   &&
          (d_desc_declare(D_DESC_OF(dj_net_io_result)) == 0)  &&
          (d_desc_declare(D_DESC_OF(dj_net_url)) == 0)        &&
          (d_desc_declare(D_DESC_OF(dj_net_ring)) == 0) );

    (void)d_test_suite_test(_suite,
                            "each type declares by its name");
    D_TEST_CHECK(_suite,
                 declared);

    return;
}

#endif  // D_INTERNAL_DESC_OF_NET

/*
d_tests_desc_of_net
  The suite's section for desc/of/net_desc.h, in the module d_tests_desc
opened.
*/
void
d_tests_desc_of_net(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_of_net");

    d_tests_desc_of_net_layout(_suite);
#if D_INTERNAL_DESC_OF_NET
    d_tests_desc_of_net_endpoint(_suite);
    d_tests_desc_of_net_io_result(_suite);
    d_tests_desc_of_net_url(_suite);
    d_tests_desc_of_net_ring(_suite);
    d_tests_desc_of_net_declare(_suite);
#endif

    return;
}
