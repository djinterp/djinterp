/*******************************************************************************
* djinterp [net]                                                  net_fuzz_url.c
*
* A fuzz harness for net's readers of addresses: ports, endpoints and URLs.
*   An endpoint or a URL that is read is written, and what is written must read
* back as the same; a URL made normal must stay so; two halves of the input are
* resolved, one against the other, and what comes of it must be absolute; and
* what is encoded must decode to what it was.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/net_fuzz_url.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // memchr
// djinterp
#include "../../../../../inc/djinterp/modules/net/c/net_url.h"  // under test
#include "./net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_FUZZ_URL_MOST
//   constant: the most of an input that is read; each byte encoded is three.
#define D_FUZZ_URL_MOST 600u

// D_FUZZ_URL_ROOM
//   constant: room for whatever that much can be written as.
#define D_FUZZ_URL_ROOM 2048u

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x00\xC8"
                    "http://user:pw@example.org:8080/a/b/../c;x=1?q=2&r=%20#f"),
    D_FUZZ_NET_SEED("\x12\xC8" "http://a/b/c/d;p?q" "../../g;x?y#z"),
    D_FUZZ_NET_SEED("\x12\xC8" "http://a/b/c/d;p?q" "//[2001:db8::1]:443/"),
    D_FUZZ_NET_SEED("\x12\x14" "http://a/b/c/d;p?q" "?y=%7e"),
    D_FUZZ_NET_SEED("\x03\xC8" "mailto:a@b"),
    D_FUZZ_NET_SEED("\x04\xC8" "ftp://h/%2Fetc;type=a"),
    D_FUZZ_NET_SEED("\x05\xC8" "HTTP://EXAMPLE.org:80/%7Ea/./b"),
    D_FUZZ_NET_SEED("\x00\xC8" "[::1]:80"),
    D_FUZZ_NET_SEED("\x01\xC8" "192.0.2.1:65535"),
    D_FUZZ_NET_SEED("\x02\xC8" "/run/s.sock"),
    D_FUZZ_NET_SEED("\x06\x03" "a b\xC3\xA9\0%")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief Ports and endpoints: one that is read, written and read again, is the
 *        same.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_url_endpoint(
    const struct dj_fuzz_net_input* _input
)
{
    const enum dj_net_protocol protocol                =
        (enum dj_net_protocol)(_input->options % 4u);
    struct dj_net_endpoint     endpoint                = {0};
    struct dj_net_endpoint     back                    = {0};
    dj_net_port                port                    = 0u;
    char                       written[D_FUZZ_URL_ROOM] = {0};

    // a port is written in digits
    if (d_net_port_parse(_input->text,
                         &port) == D_NET_OK)
    {
        d_fuzz_net_expect((d_net_port_format(port,
                                             written,
                                             sizeof(written)) > 0u),
                          "a port that is read is written");
    }

    if (d_net_endpoint_parse(_input->text,
                             protocol,
                             &endpoint) != D_NET_OK)
    {
        return;
    }

    const size_t length = d_net_endpoint_format(&endpoint,
                                                written,
                                                sizeof(written));

    d_fuzz_net_expect((length < sizeof(written)),
                      "an endpoint is no longer than its room");
    d_fuzz_net_expect((memchr(endpoint.host,
                              '\0',
                              sizeof(endpoint.host)) != NULL),
                      "an endpoint's host ends in a NUL");

    // a path has no port to tell it from a host by
    if (endpoint.protocol != D_NET_PROTOCOL_UNIX)
    {
        d_fuzz_net_expect((d_net_endpoint_parse(d_fuzz_net_text(written,
                                                                length),
                                                endpoint.protocol,
                                                &back) == D_NET_OK),
                          "an endpoint that is written reads back");
        d_fuzz_net_expect(d_net_endpoint_equal(&endpoint,
                                               &back),
                          "and is the same");
    }

    return;
}

/**
 * @brief A URL: written it is the input again, and made normal it stays so.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_url_whole(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_net_url      url                     = {0};
    struct dj_net_url      again                   = {0};
    struct dj_net_endpoint endpoint                = {0};
    size_t                 at                      = 0u;
    size_t                 length                  = 0u;
    size_t                 length_again            = 0u;
    char                   normal[D_FUZZ_URL_ROOM] = {0};
    char                   twice[D_FUZZ_URL_ROOM]  = {0};
    char* const            tight                   =
        d_fuzz_net_room(_input->room);

    (void)d_net_url_parse_authority(_input->text,
                                    &url,
                                    &at);
    at = 0u;

    // one that is no URL says where it stops being one
    if (d_net_url_parse(_input->text,
                        &url,
                        &at) != D_NET_URL_OK)
    {
        d_fuzz_net_expect((at <= _input->size),
                          "an error's place is in the text");
        free(tight);

        return;
    }

    d_fuzz_net_expect((d_net_url_format(&url,
                                        normal,
                                        sizeof(normal),
                                        &length) == D_NET_URL_OK),
                      "a URL that is read is written");
    d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_text(normal,
                                                      length),
                                      _input->text),
                      "as it was");
    (void)d_net_url_endpoint(&url,
                             &endpoint);

    // room for a part of it at most
    (void)d_net_url_format(&url,
                           tight,
                           _input->room,
                           &length);
    (void)d_net_url_normalize(&url,
                              tight,
                              _input->room,
                              &length);
    free(tight);

    if (d_net_url_normalize(&url,
                            normal,
                            sizeof(normal),
                            &length) == D_NET_URL_OK)
    {
        d_fuzz_net_expect((d_net_url_parse(d_fuzz_net_text(normal,
                                                           length),
                                           &again,
                                           &at) == D_NET_URL_OK),
                          "a normal URL reads back");
        d_fuzz_net_expect((d_net_url_normalize(&again,
                                               twice,
                                               sizeof(twice),
                                               &length_again) == D_NET_URL_OK),
                          "and can be made normal");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_text(twice,
                                                          length_again),
                                          d_fuzz_net_text(normal,
                                                          length)),
                          "and is so already");
    }

    return;
}

/**
 * @brief The input in two, the second part resolved against the first.
 *
 * @param[in] _input  the input; its options say where it is cut.
 */
static
void
d_fuzz_url_resolved(
    const struct dj_fuzz_net_input* _input
)
{
    const size_t      cut                       =
        _input->options % (_input->size + 1u);
    uint8_t* const    first                     = d_fuzz_net_copy(_input->bytes,
                                                                  cut);
    uint8_t* const    second                    =
        d_fuzz_net_copy(_input->bytes + cut,
                        _input->size - cut);
    char* const       tight                     = d_fuzz_net_room(_input->room);
    struct dj_net_url base                      = {0};
    struct dj_net_url reference                 = {0};
    struct dj_net_url target                    = {0};
    size_t            at                        = 0u;
    size_t            length                    = 0u;
    char              resolved[D_FUZZ_URL_ROOM] = {0};

    if ( (d_net_url_parse(d_fuzz_net_text(first,
                                          cut),
                          &base,
                          &at) == D_NET_URL_OK) &&
         (d_net_url_parse(d_fuzz_net_text(second,
                                          _input->size - cut),
                          &reference,
                          &at) == D_NET_URL_OK) )
    {
        (void)d_net_url_resolve(&base,
                                &reference,
                                tight,
                                _input->room,
                                &length);

        if (d_net_url_resolve(&base,
                              &reference,
                              resolved,
                              sizeof(resolved),
                              &length) == D_NET_URL_OK)
        {
            d_fuzz_net_expect((d_net_url_parse(d_fuzz_net_text(resolved,
                                                               length),
                                               &target,
                                               &at) == D_NET_URL_OK),
                              "a URL that is resolved reads back");
            d_fuzz_net_expect(d_net_url_is_absolute(&target),
                              "and is absolute");
        }
    }

    free(tight);
    free(second);
    free(first);

    return;
}

/**
 * @brief The input encoded for a part of a URL, and decoded.
 *
 * @param[in] _input  the input; its options say for which part.
 */
static
void
d_fuzz_url_encoded(
    const struct dj_fuzz_net_input* _input
)
{
    const enum dj_net_url_part part                     =
        (enum dj_net_url_part)(_input->options % 7u);
    char* const                tight                    =
        d_fuzz_net_room(_input->room);
    size_t                     length                   = 0u;
    size_t                     length_back              = 0u;
    char                       encoded[D_FUZZ_URL_ROOM] = {0};
    char                       back[D_FUZZ_URL_ROOM]    = {0};

    (void)d_net_url_encode(_input->text,
                           part,
                           tight,
                           _input->room,
                           &length);
    (void)d_net_url_decode(_input->text,
                           tight,
                           _input->room,
                           &length);

    if (d_net_url_encode(_input->text,
                         part,
                         encoded,
                         sizeof(encoded),
                         &length) == D_NET_URL_OK)
    {
        d_fuzz_net_expect((d_net_url_decode(d_fuzz_net_text(encoded,
                                                            length),
                                            back,
                                            sizeof(back),
                                            &length_back) == D_NET_URL_OK),
                          "what is encoded is decoded");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_text(back,
                                                          length_back),
                                          _input->text),
                          "to what it was");
    }

    free(tight);

    return;
}

/*
LLVMFuzzerTestOneInput
  Every reader reads the whole input, whatever the others made of it.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    struct dj_fuzz_net_input input = {0};

    if (!d_fuzz_net_input_init(&input,
                               _data,
                               _size,
                               D_FUZZ_URL_MOST))
    {
        return 0;
    }

    d_fuzz_url_endpoint(&input);
    d_fuzz_url_whole(&input);
    d_fuzz_url_resolved(&input);
    d_fuzz_url_encoded(&input);
    d_fuzz_net_input_free(&input);

    return 0;
}
