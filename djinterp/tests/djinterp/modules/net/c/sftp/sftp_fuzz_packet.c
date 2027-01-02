/*******************************************************************************
* djinterp [net]                                              sftp_fuzz_packet.c
*
* A fuzz harness for SFTP's packets: where one ends, and what is in it.
*   The input is a packet, and its body is read as every kind of reply there
* is, whatever its type says. A name, a message or data that is read must lie
* in the input, and attributes that are read are written and read again.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/sftp/sftp_fuzz_packet.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <string.h>  // memcmp
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/sftp/sftp_common.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_wire.h"  // dj_ssh_reader
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    // a status: no such file
    D_FUZZ_NET_SEED("\0\0" "\0\0\0\x11\x65\0\0\0\x07\0\0\0\x02\0\0\0\x02no"
                    "\0\0\0\x02" "en"),
    // a handle
    D_FUZZ_NET_SEED("\0\0" "\0\0\0\x0D\x66\0\0\0\x07\0\0\0\x04hand"),
    // data
    D_FUZZ_NET_SEED("\0\0" "\0\0\0\x0E\x67\0\0\0\x07\0\0\0\x05hello"),
    // two names, with attributes
    D_FUZZ_NET_SEED("\0\0" "\0\0\0\x3A\x68\0\0\0\x07\0\0\0\x02"
                    "\0\0\0\x01" "a\0\0\0\x05-rw a\0\0\0\x0F"
                    "\0\0\0\0\0\0\0\x05\0\0\0\x01\0\0\0\x02\0\0\x81\xA4"
                    "\0\0\0\x03\0\0\0\x04"
                    "\0\0\0\x01.\0\0\0\0\0\0\0\0"),
    // attributes
    D_FUZZ_NET_SEED("\0\0" "\0\0\0\x15\x69\0\0\0\x07\0\0\0\x05"
                    "\0\0\0\0\0\0\0\x05\0\0\x81\xA4"),
    // the server's version and what it adds
    D_FUZZ_NET_SEED("\0\0" "\0\0\0\x40\x02\0\0\0\x03"
                    "\0\0\0\x18posix-rename@openssh.com\0\0\0\x01" "1"
                    "\0\0\0\x12limits@openssh.com\0\0\0\x01" "1"),
    // limits
    D_FUZZ_NET_SEED("\0\0" "\0\0\0\x25\xC9\0\0\0\x07\0\0\0\0\0\x04\0\0"
                    "\0\0\0\0\0\x03\xFC\0\0\0\0\0\0\x03\xFC\0"
                    "\0\0\0\0\0\0\0\0")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief Names, one after another, until one cannot be read.
 *
 * @param[in]     _input  the input.
 * @param[in,out] _body   the packet's body.
 */
static
void
d_fuzz_sftp_names(
    const struct dj_fuzz_net_input* _input,
    struct dj_ssh_reader*           _body
)
{
    struct dj_sftp_name name   = {0};
    size_t              rounds = 0u;

    while (d_sftp_read_name(_body,
                            &name) == D_SFTP_OK)
    {
        ++rounds;
        d_fuzz_net_expect((rounds <= _input->size + 1u),
                          "the names come to an end");
        d_fuzz_net_expect(d_fuzz_net_within(name.filename,
                                            _input->text),
                          "a name is in its packet");
        d_fuzz_net_expect(d_fuzz_net_within(name.longname,
                                            _input->text),
                          "and its long form");
    }

    return;
}

/**
 * @brief Attributes, which are written and read again.
 *
 * @param[in,out] _body  the packet's body.
 */
static
void
d_fuzz_sftp_attributes(
    struct dj_ssh_reader* _body
)
{
    struct dj_sftp_attributes attributes = {0};
    struct dj_sftp_attributes back       = {0};
    struct dj_ssh_reader      reader     = {0};
    struct dj_ssh_writer      writer     = {0};

    if (!d_sftp_read_attributes(_body,
                                &attributes))
    {
        return;
    }

    d_ssh_writer_init(&writer);

    if (d_sftp_write_attributes(&writer,
                                &attributes))
    {
        d_ssh_reader_init(&reader,
                          writer.data,
                          writer.size);
        d_fuzz_net_expect( ( (d_sftp_read_attributes(&reader,
                                                     &back)) &&
                             (d_ssh_reader_done(&reader)) ),
                          "attributes that are written read back");
        d_fuzz_net_expect( ( (back.size == attributes.size)                &&
                             (back.uid == attributes.uid)                  &&
                             (back.gid == attributes.gid)                  &&
                             (back.permissions == attributes.permissions)  &&
                             (back.atime == attributes.atime)              &&
                             (back.mtime == attributes.mtime) ),
                          "as the same ones");
    }

    d_ssh_writer_free(&writer);

    return;
}

/**
 * @brief A packet's body as one kind of reply.
 *
 * @param[in] _input  the input.
 * @param[in] _body   the body; each kind reads it from its start.
 * @param[in] _kind   which kind, from 0 to 6.
 */
static
void
d_fuzz_sftp_reply(
    const struct dj_fuzz_net_input* _input,
    struct dj_ssh_reader            _body,
    int                             _kind
)
{
    struct dj_ssh_reader  body       = _body;
    struct dj_sftp_handle handle     = {0};
    struct dj_sftp_limits limits     = {0};
    struct dj_pack_bytes  data       = {0};
    struct dj_pack_text   message    = {0};
    uint32_t              code       = 0u;
    uint32_t              extensions = 0u;

    switch (_kind)
    {
        case 0:
            if (d_sftp_read_status(&body,
                                   &code,
                                   &message) == D_SFTP_OK)
            {
                d_fuzz_net_expect(d_fuzz_net_within(message,
                                                    _input->text),
                                  "a message is in its packet");
            }

            break;

        case 1:
            if (d_sftp_read_handle(&body,
                                   &handle) == D_SFTP_OK)
            {
                d_fuzz_net_expect((handle.length <= sizeof(handle.bytes)),
                                  "a handle is no longer than its room");
            }

            break;

        case 2:
            if (d_sftp_read_data(&body,
                                 &data) == D_SFTP_OK)
            {
                d_fuzz_net_expect(d_fuzz_net_within(d_fuzz_net_text(data.data,
                                                                    data.size),
                                                    _input->text),
                                  "data is in its packet");
            }

            break;

        case 3:
            d_fuzz_sftp_names(_input,
                              &body);
            break;

        case 4:
            (void)d_sftp_read_extensions(&body,
                                         &extensions);
            break;

        case 5:
            (void)d_sftp_read_limits(&body,
                                     &limits);
            break;

        default:
            d_fuzz_sftp_attributes(&body);
            break;
    }

    return;
}

/*
LLVMFuzzerTestOneInput
  A packet's type isn't asked: a server may say one thing and send another.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    struct dj_fuzz_net_input input  = {0};
    struct dj_sftp_packet    packet = {0};
    size_t                   size   = 0u;

    if (!d_fuzz_net_input_init(&input,
                               _data,
                               _size,
                               SIZE_MAX))
    {
        return 0;
    }

    (void)d_sftp_packet_frame(input.bytes,
                              input.size,
                              &size);

    if (d_sftp_packet_parse(input.bytes,
                            input.size,
                            &packet) == D_SFTP_OK)
    {
        for (int kind = 0; kind < 7; ++kind)
        {
            d_fuzz_sftp_reply(&input,
                              packet.body,
                              kind);
        }
    }

    d_fuzz_net_input_free(&input);

    return 0;
}
