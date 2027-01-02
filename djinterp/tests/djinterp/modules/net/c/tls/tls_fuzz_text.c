/*******************************************************************************
* djinterp [net]                                                 tls_fuzz_text.c
*
* A fuzz harness for what TLS's kernel reads before and beside an engine:
* names and addresses of hosts, protocol lists, a stream's first bytes, PEM,
* and fingerprints.
*   Each reader gets the whole input, and a name is matched against the rest
* of it. A protocol or a PEM block that is found lies in the input, and both
* come to an end; a fingerprint is written and read again.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/tls/tls_fuzz_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // under test
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x0D\x3C" "*.example.orgwww.example.org"),
    D_FUZZ_NET_SEED("\x09\x3C" "192.0.2.1192.0.2.1"),
    D_FUZZ_NET_SEED("\x04\x3C" "\xC0\0\x02\x01" "192.0.2.1"),
    D_FUZZ_NET_SEED("\x00\x3C" "\x02h2\x08http/1.1"),
    D_FUZZ_NET_SEED("\x00\x3C" "-----BEGIN CERTIFICATE-----\nAAECAwQF\n"
                    "-----END CERTIFICATE-----\n"),
    D_FUZZ_NET_SEED("\x00\x02" "AAECAwQF"),
    D_FUZZ_NET_SEED("\x00\x3C" "\x16\x03\x01\x02\0\x01"),
    D_FUZZ_NET_SEED("\x00\x3C" "AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:"
                    "aa:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:AA:BB"),
    D_FUZZ_NET_SEED("\x00\x3C" "TLSv1.3"),
    D_FUZZ_NET_SEED("\x00\x3C" "xn--bcher-kva.example"),
    D_FUZZ_NET_SEED("\x00\x3C" "2001:db8::1")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief The input as a host, and cut in two as what a certificate says and the
 *        host asked for.
 *
 * @param[in] _input  the input; its options say where it is cut.
 */
static
void
d_fuzz_tls_host(
    const struct dj_fuzz_net_input* _input
)
{
    const size_t               cut              =
        _input->options % (_input->size + 1u);
    const struct dj_pack_text  said             = d_fuzz_net_text(_input->bytes,
                                                                  cut);
    const struct dj_pack_text  asked            =
        d_fuzz_net_text(_input->bytes + cut,
                        _input->size - cut);
    const struct dj_pack_bytes address          = { _input->bytes, cut };
    struct dj_pack_text        sni              = {0};
    uint8_t                    ip[D_TLS_IP_MAX] = {0};
    size_t                     length           = 0u;

    (void)d_tls_hostname_is_valid(_input->text);
    (void)d_tls_host_is_ip(_input->text);
    (void)d_tls_hostname_match(said,
                               asked);
    (void)d_tls_ip_match(address,
                         asked);
    (void)d_tls_version_from_name(_input->text);

    if (d_tls_ip_parse(_input->text,
                       ip,
                       &length) == D_TLS_OK)
    {
        d_fuzz_net_expect((length <= sizeof(ip)),
                          "an address is no longer than its room");
    }

    if (d_tls_sni_from_host(_input->text,
                            &sni) == D_TLS_OK)
    {
        d_fuzz_net_expect(d_fuzz_net_within(sni,
                                            _input->text),
                          "the name to ask by is in the host");
    }

    return;
}

/**
 * @brief The input as a list of protocols, and as a stream's first bytes.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_tls_alpn(
    const struct dj_fuzz_net_input* _input
)
{
    const struct dj_pack_bytes  list     = { _input->bytes, _input->size };
    struct dj_pack_text         protocol = {0};
    struct dj_tls_record_header header   = {0};
    size_t                      offset   = 0u;
    size_t                      rounds   = 0u;

    (void)d_tls_sniff(list,
                      &header);
    (void)d_tls_alpn_contains(list,
                              d_fuzz_net_text("h2",
                                              2u));

    if (!d_tls_alpn_is_valid(list))
    {
        return;
    }

    // each protocol of a list that is one
    while (d_tls_alpn_next(list,
                           &offset,
                           &protocol) == D_TLS_OK)
    {
        ++rounds;
        d_fuzz_net_expect((rounds <= _input->size),
                          "the protocols come to an end");
        d_fuzz_net_expect(d_fuzz_net_within(protocol,
                                            _input->text),
                          "a protocol is in its list");
    }

    if (rounds > 0u)
    {
        d_fuzz_net_expect((d_tls_alpn_select(list,
                                             list,
                                             &protocol) == D_TLS_OK),
                          "a list agrees with itself");
    }

    return;
}

/**
 * @brief The input as PEM, each block of it decoded, and as a block's body.
 *
 * @param[in] _input  the input; its room is the decoder's.
 */
static
void
d_fuzz_tls_pem(
    const struct dj_fuzz_net_input* _input
)
{
    uint8_t* const          der    = d_fuzz_net_room(_input->room);
    struct dj_tls_pem_block block  = {0};
    size_t                  offset = 0u;
    size_t                  rounds = 0u;
    size_t                  length = 0u;

    // each block
    while (d_tls_pem_next(_input->text,
                          &offset,
                          &block) == D_TLS_OK)
    {
        ++rounds;
        d_fuzz_net_expect((rounds <= _input->size),
                          "the blocks come to an end");
        d_fuzz_net_expect(d_fuzz_net_within(block.label,
                                            _input->text),
                          "a block's label is in the text");
        d_fuzz_net_expect(d_fuzz_net_within(block.body,
                                            _input->text),
                          "and its body");
        (void)d_tls_pem_decode(block.body,
                               der,
                               _input->room,
                               &length);
    }

    if (d_tls_pem_decode(_input->text,
                         der,
                         _input->room,
                         &length) == D_TLS_OK)
    {
        d_fuzz_net_expect((length <= _input->room),
                          "what is decoded is no longer than its room");
    }

    free(der);

    return;
}

/**
 * @brief The input as a fingerprint, which is written and read again, and the
 *        options as what a certificate fails by.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_tls_fingerprint(
    const struct dj_fuzz_net_input* _input
)
{
    uint8_t     print[D_TLS_FINGERPRINT_LENGTH]         = {0};
    uint8_t     back[D_TLS_FINGERPRINT_LENGTH]          = {0};
    char        text[D_TLS_FINGERPRINT_TEXT_LENGTH + 1] = {0};
    char* const tight                                   =
        d_fuzz_net_room(_input->room);
    size_t      length                                  = 0u;

    if (d_tls_fingerprint_parse(_input->text,
                                print) == D_TLS_OK)
    {
        d_fuzz_net_expect((d_tls_fingerprint_format(print,
                                                    text) == D_TLS_OK),
                          "a fingerprint that is read is written");
        d_fuzz_net_expect(
            (d_tls_fingerprint_parse(d_fuzz_net_text(text,
                                                     strlen(text)),
                                     back) == D_TLS_OK),
            "and reads back");
        d_fuzz_net_expect(d_tls_fingerprint_equal(back,
                                                  print),
                          "as the same one");
    }

    (void)d_tls_verify_describe(_input->options * 257u,
                                tight,
                                _input->room,
                                &length);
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
                               SIZE_MAX))
    {
        return 0;
    }

    d_fuzz_tls_host(&input);
    d_fuzz_tls_alpn(&input);
    d_fuzz_tls_pem(&input);
    d_fuzz_tls_fingerprint(&input);
    d_fuzz_net_input_free(&input);

    return 0;
}
