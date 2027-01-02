/*******************************************************************************
* djinterp [net]                                                 ssh_fuzz_wire.c
*
* A fuzz harness for what SSH's client reads by itself: the wire's types, a
* host's key, a list of names, and a file of known hosts.
*   The input is read as one value after another, of kinds the options choose;
* a string, a number or a list that is read must lie in it. With the options'
* top bit set it is a file of known hosts instead, written to
* ssh_fuzz_known_hosts.txt in the working folder and removed again, in which a
* host's key is looked for.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/ssh/ssh_fuzz_wire.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdio.h>   // remove
#include <string.h>  // memchr
// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_write_all_with
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_key.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_known_hosts.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_wire.h"  // under test
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_FUZZ_SSH_VALUES
//   constant: the most values read from an input.
#define D_FUZZ_SSH_VALUES 40u

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x04\x20" "\0\0\0\x0Bssh-ed25519"
                    "\0\0\0\x20kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"),
    D_FUZZ_NET_SEED("\x00\x08" "\x14\x01\0\0\0\x07\0\0\0\0\0\0\0\x05"
                    "\0\0\0\x03" "abc\0\0\0\x02\x80\0\0\0\0\x0Anone,zlib,"),
    D_FUZZ_NET_SEED("\x06\x20" "\0\0\0\x14" "curve25519,none,a@b.c"),
    D_FUZZ_NET_SEED("\x81\x20" "# a comment\n"
                    "h.example.org,192.0.2.1 ssh-ed25519 "
                    "AAAAC3NzaC1lZDI1NTE5AAAAAgcH\n"
                    "@revoked *.example.org ssh-ed25519 AAAA\n"),
    D_FUZZ_NET_SEED("\x81\x20" "|1|F1E1KeoE/eEWhi10WpGv4OdiO6Y=|"
                    "3988QV0VE8wmZL7suNrYQLITLCg= ssh-rsa AAAA\n"
                    "!h.example.org,*.org ssh-ed25519 AAAA\n"),
    D_FUZZ_NET_SEED("\x80\x20" "[h.example.org]:2222 ssh-ed25519 "
                    "AAAAC3NzaC1lZDI1NTE5AAAAAgcH")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief The next value of a kind, which must lie in the input.
 *
 * @param[in]     _input   the input.
 * @param[in,out] _reader  the reader over it.
 * @param[in]     _kind    which kind, from 0 to 6.
 */
static
void
d_fuzz_ssh_value(
    const struct dj_fuzz_net_input* _input,
    struct dj_ssh_reader*           _reader,
    unsigned                        _kind
)
{
    const unsigned char* bytes    = NULL;
    const char*          list     = NULL;
    size_t               size     = 0u;
    bool                 flag     = false;
    uint8_t              byte     = 0u;
    uint32_t             number   = 0u;
    uint64_t             number64 = 0u;

    switch (_kind)
    {
        case 0u:
            (void)d_ssh_read_byte(_reader,
                                  &byte);
            break;

        case 1u:
            (void)d_ssh_read_boolean(_reader,
                                     &flag);
            break;

        case 2u:
            (void)d_ssh_read_uint32(_reader,
                                    &number);
            break;

        case 3u:
            (void)d_ssh_read_uint64(_reader,
                                    &number64);
            break;

        case 4u:
            if (d_ssh_read_string(_reader,
                                  &bytes,
                                  &size))
            {
                d_fuzz_net_expect(d_fuzz_net_within(d_fuzz_net_text(bytes,
                                                                    size),
                                                    _input->text),
                                  "a string is in the input");
            }

            break;

        case 5u:
            if (d_ssh_read_mpint(_reader,
                                 &bytes,
                                 &size,
                                 &flag))
            {
                d_fuzz_net_expect(d_fuzz_net_within(d_fuzz_net_text(bytes,
                                                                    size),
                                                    _input->text),
                                  "a number's bytes are in the input");
            }

            break;

        default:
            if (d_ssh_read_name_list(_reader,
                                     &list,
                                     &size))
            {
                d_fuzz_net_expect(d_fuzz_net_within(d_fuzz_net_text(list,
                                                                    size),
                                                    _input->text),
                                  "a list is in the input");
                (void)d_ssh_name_list_contains(list,
                                               size,
                                               "none");
            }

            break;
    }

    return;
}

/**
 * @brief The input as values one after another, as a key, and as a list of
 *        names.
 *
 * @param[in] _input  the input; its room is a name's.
 */
static
void
d_fuzz_ssh_values(
    const struct dj_fuzz_net_input* _input
)
{
    const size_t         room      = (_input->room % 16u) + 1u;
    struct dj_ssh_reader reader    = {0};
    char                 name[128] = {0};

    d_ssh_reader_init(&reader,
                      _input->bytes,
                      _input->size);

    // as many as there are, each of the next kind
    for (unsigned at = 0u;
         ( (at < D_FUZZ_SSH_VALUES) &&
           (!d_ssh_reader_done(&reader)) );
         ++at)
    {
        d_fuzz_ssh_value(_input,
                         &reader,
                         (_input->options + at) % 7u);
        d_fuzz_net_expect((d_ssh_reader_remaining(&reader) <= _input->size),
                          "what is left is no more than there was");
    }

    if (d_ssh_key_type(_input->bytes,
                       _input->size,
                       name,
                       sizeof(name)) == D_SSH_OK)
    {
        d_fuzz_net_expect((memchr(name,
                                  '\0',
                                  sizeof(name)) != NULL),
                          "a key's type ends in a NUL");
    }

    (void)d_ssh_key_type(_input->bytes,
                         _input->size,
                         name,
                         room);
    (void)d_ssh_fingerprint(_input->bytes,
                            _input->size,
                            name,
                            sizeof(name));
    (void)d_ssh_fingerprint(_input->bytes,
                            _input->size,
                            name,
                            room);
    (void)d_ssh_name_list_contains(_input->text.data,
                                   _input->size,
                                   "a");

    return;
}

/**
 * @brief The input as a file of known hosts, in which a host's key is looked
 *        for.
 *
 * @param[in] _input  the input; its options say at which port.
 */
static
void
d_fuzz_ssh_known_hosts(
    const struct dj_fuzz_net_input* _input
)
{
    static const char          path[] = "ssh_fuzz_known_hosts.txt";
    static const unsigned char key[]  =
        "\0\0\0\x0Bssh-ed25519\0\0\0\x02\x07\x07";
    const unsigned             port   =
        ((_input->options & 1u) != 0u) ? 22u : 2222u;
    enum dj_ssh_host_match     match  = D_SSH_HOST_UNKNOWN;

    d_fuzz_net_expect((d_file_write_all_with(path,
                                             _input->bytes,
                                             _input->size,
                                             D_FILE_WRITE_IN_PLACE) == 0),
                      "a file can be written in the working folder");
    (void)d_ssh_known_hosts_check(path,
                                  "h.example.org",
                                  port,
                                  key,
                                  sizeof(key) - 1u,
                                  &match);
    (void)remove(path);

    return;
}

/*
LLVMFuzzerTestOneInput
  A file takes longer than the rest together, so the options choose.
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

    if ((input.options & 0x80u) != 0u)
    {
        d_fuzz_ssh_known_hosts(&input);
    }
    else
    {
        d_fuzz_ssh_values(&input);
    }

    d_fuzz_net_input_free(&input);

    return 0;
}
