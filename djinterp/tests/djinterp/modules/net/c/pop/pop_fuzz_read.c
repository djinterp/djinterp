/*******************************************************************************
* djinterp [net]                                                 pop_fuzz_read.c
*
* A fuzz harness for what POP3 reads: responses, commands, listings, bodies,
* and lines and bodies off a connection.
*   A listing that is read is written and read again; the input is encoded as a
* body and decoded; and the input is what a server says over a connection, in
* pieces of a size the room gives.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/pop/pop_fuzz_read.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // memchr, strcmp
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/pop/pop.h"  // under test
#include "../net_fuzz.h"  // the input, the checks, a sink, a connection
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint64_t


// D_FUZZ_POP_LINE
//   constant: room for a line that a formatter writes.
#define D_FUZZ_POP_LINE 1200u

// D_FUZZ_POP_BODY
//   constant: the most of an input that is encoded as a body: every byte of it
// a line feed makes three of each.
#define D_FUZZ_POP_BODY 2000u

// D_FUZZ_POP_LINES
//   constant: the most lines read off a connection.
#define D_FUZZ_POP_LINES 6

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED(
        "\x00\x1E" "+OK POP3 <1896.697170952@dbc.mtview.ca.us>\r\n"),
    D_FUZZ_NET_SEED("\x01\x1E" "-ERR [AUTH] no\r\n"),
    D_FUZZ_NET_SEED("\x02\x1E" "+OK\r\nSASL PLAIN LOGIN\r\nEXPIRE 60 USER\r\n"
                    "LOGIN-DELAY 900\r\n.\r\n"),
    D_FUZZ_NET_SEED("\x00\x1E" "+OK 2 320"),
    D_FUZZ_NET_SEED("\x00\x1E" "2 320"),
    D_FUZZ_NET_SEED("\x00\x1E" "1 whqtswO00WBw418f9t5JxYwZ"),
    D_FUZZ_NET_SEED("\x00\x1E" "APOP mrose c4c9334bac560ecc979e58001b3e22fb"),
    D_FUZZ_NET_SEED("\x06\x05" "+OK 2 320\r\nFrom: a\r\n\r\n..dot\r\n"
                    "end\r\n.\r\n+OK\r\nx\r\n.\r\n"),
    D_FUZZ_NET_SEED("\x00\x1E" "TOP 1 10"),
    D_FUZZ_NET_SEED("\x00\x1E" "IMPLEMENTATION x"),
    D_FUZZ_NET_SEED("\x00\x1E" "EXPIRE NEVER"),
    D_FUZZ_NET_SEED("\x03\x01" ".\n..\r.\r\n\r\n")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief A text as each listing, which is written and read again.
 *
 * @param[in] _text  the text.
 */
static
void
d_fuzz_pop_listings(
    struct dj_pack_text _text
)
{
    struct dj_pop_maildrop     drop                  = {0};
    struct dj_pop_maildrop     drop_back             = {0};
    struct dj_pop_scan_listing scan                  = {0};
    struct dj_pop_scan_listing scan_back             = {0};
    struct dj_pop_uid_listing  uid                   = {0};
    struct dj_pop_uid_listing  uid_back              = {0};
    char                       line[D_FUZZ_POP_LINE] = {0};
    size_t                     length                = 0u;

    if (d_pop_maildrop_parse(_text,
                             &drop) == D_POP_OK)
    {
        d_fuzz_net_expect((d_pop_maildrop_format(&drop,
                                                 line,
                                                 sizeof(line),
                                                 &length) == D_POP_OK),
                          "a drop listing that is read is written");
        d_fuzz_net_expect((d_pop_maildrop_parse(d_fuzz_net_text(line,
                                                                length),
                                                &drop_back) == D_POP_OK),
                          "and reads back");
        d_fuzz_net_expect( ( (drop_back.count == drop.count) &&
                             (drop_back.octets == drop.octets) ),
                          "as the same one");
    }

    if (d_pop_scan_listing_parse(_text,
                                 &scan) == D_POP_OK)
    {
        d_fuzz_net_expect((d_pop_scan_listing_format(&scan,
                                                     line,
                                                     sizeof(line),
                                                     &length) == D_POP_OK),
                          "a scan listing that is read is written");
        d_fuzz_net_expect((d_pop_scan_listing_parse(d_fuzz_net_text(line,
                                                                    length),
                                                    &scan_back) == D_POP_OK),
                          "and reads back");
        d_fuzz_net_expect( ( (scan_back.number == scan.number) &&
                             (scan_back.octets == scan.octets) ),
                          "as the same one");
    }

    if (d_pop_uid_listing_parse(_text,
                                &uid) == D_POP_OK)
    {
        d_fuzz_net_expect((d_pop_uid_listing_format(&uid,
                                                    line,
                                                    sizeof(line),
                                                    &length) == D_POP_OK),
                          "a unique-id listing that is read is written");
        d_fuzz_net_expect((d_pop_uid_listing_parse(d_fuzz_net_text(line,
                                                                   length),
                                                   &uid_back) == D_POP_OK),
                          "and reads back");
        d_fuzz_net_expect( ( (uid_back.number == uid.number) &&
                             (strcmp(uid_back.uid,
                                     uid.uid) == 0) ),
                          "as the same one");
    }

    return;
}

/**
 * @brief The input as a server's line: a response, and a capability.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_pop_response(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_pop_response            response               = {0};
    struct dj_pop_capabilities* const capabilities          =
        d_fuzz_net_room(sizeof(*capabilities));
    char                              line[D_FUZZ_POP_LINE] = {0};
    size_t                            length                = 0u;

    if (d_pop_response_parse(_input->text,
                             &response) == D_POP_OK)
    {
        d_fuzz_net_expect(d_fuzz_net_within(response.text,
                                            _input->text),
                          "a response's text is in its line");
        d_fuzz_net_expect(d_fuzz_net_within(response.code_text,
                                            _input->text),
                          "and its code");
        d_fuzz_pop_listings(response.text);

        if (d_pop_response_format(&response,
                                  line,
                                  sizeof(line),
                                  &length) == D_POP_OK)
        {
            d_fuzz_net_expect((length <= sizeof(line)),
                              "a response is no longer than its room");
        }
    }

    d_pop_capabilities_init(capabilities);
    (void)d_pop_capabilities_parse_line(capabilities,
                                        _input->text);
    d_fuzz_net_expect((memchr(capabilities->sasl_mechanisms,
                              '\0',
                              sizeof(capabilities->sasl_mechanisms)) != NULL),
                      "the mechanisms end in a NUL");
    d_fuzz_net_expect((memchr(capabilities->implementation,
                              '\0',
                              sizeof(capabilities->implementation)) != NULL),
                      "and the implementation");
    free(capabilities);

    return;
}

/**
 * @brief The input as a client's command, as a number, and as APOP's parts.
 *
 * @param[in] _input  the input; its room is a formatter's.
 */
static
void
d_fuzz_pop_command(
    const struct dj_fuzz_net_input* _input
)
{
    const struct dj_pack_text  secret                               =
        d_fuzz_net_text("tanstaaf",
                        8u);
    char* const                tight                                =
        d_fuzz_net_room(_input->room);
    struct dj_pop_command_line command                              = {0};
    struct dj_pack_text        timestamp                            = {0};
    char                       digest[D_POP_APOP_DIGEST_LENGTH + 1] = {0};
    char                       line[D_FUZZ_POP_LINE]                = {0};
    size_t                     length                               = 0u;
    uint64_t                   number                               = 0u;

    if (d_pop_command_parse(_input->text,
                            &command) == D_POP_OK)
    {
        d_fuzz_net_expect((command.arg_count <= D_POP_ARGS_MAX),
                          "a command has no more arguments than its room");
        (void)d_pop_command_format(&command,
                                   tight,
                                   _input->room,
                                   &length);

        if (d_pop_command_format(&command,
                                 line,
                                 sizeof(line),
                                 &length) == D_POP_OK)
        {
            d_fuzz_net_expect((length <= sizeof(line)),
                              "a command is no longer than its room");
        }
    }

    if (d_pop_apop_timestamp(_input->text,
                             &timestamp) == D_POP_OK)
    {
        d_fuzz_net_expect(d_fuzz_net_within(timestamp,
                                            _input->text),
                          "a greeting's timestamp is in it");
        (void)d_pop_apop_digest(timestamp,
                                secret,
                                digest);
    }

    (void)d_pop_apop_verify(_input->text,
                            secret,
                            _input->text);
    (void)d_pop_uid_is_valid(_input->text);
    (void)d_pop_resp_code_from_text(_input->text);
    (void)d_pop_parse_decimal(_input->text,
                              (_input->options != 0u) ? UINT64_MAX : 4096u,
                              &number);
    free(tight);

    return;
}

/**
 * @brief The input as a message, encoded as a body and decoded.
 *
 * @param[in] _input  the input; its options say how strictly it is read.
 */
static
void
d_fuzz_pop_body(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_fuzz_net_sink    encoded  = {0};
    struct dj_fuzz_net_sink    decoded  = {0};
    struct dj_pop_body_encoder encoder  = {0};
    struct dj_pop_body_decoder decoder  = {0};
    const struct dj_pack_sink  sink     = d_fuzz_net_sink_open(&encoded,
                                                               D_FUZZ_NET_KEPT);
    size_t                     consumed = 0u;

    if (_input->size > D_FUZZ_POP_BODY)
    {
        return;
    }

    d_pop_body_encoder_init(&encoder);
    d_fuzz_net_expect( ( (d_pop_body_encode(&encoder,
                                            _input->bytes,
                                            _input->size,
                                            sink) == D_POP_OK) &&
                         (d_pop_body_encode_finish(&encoder,
                                                   sink) == D_POP_OK) ),
                      "any message can be encoded");
    d_pop_body_decoder_init(&decoder);
    decoder.strict = (int32_t)(_input->options & 1u);
    d_fuzz_net_expect((d_pop_body_decode(&decoder,
                                         encoded.bytes,
                                         encoded.length,
                                         d_fuzz_net_sink_open(&decoded,
                                                              D_FUZZ_NET_KEPT),
                                         &consumed) == D_POP_OK),
                      "a body that is encoded is decoded");
    d_fuzz_net_expect( ( (d_pop_body_decoder_is_done(&decoder)) &&
                         (consumed == encoded.length) ),
                      "to its end");

    return;
}

/**
 * @brief The input as all that a server says, read line by line, each with a
 *        body after it where the options say so.
 *
 * @param[in] _input  the input; its room is the piece a read gives.
 */
static
void
d_fuzz_pop_reader(
    const struct dj_fuzz_net_input* _input
)
{
    const bool                  bodies  = ((_input->options & 2u) != 0u);
    const size_t                room    =
        ((_input->options & 4u) != 0u) ? 64u : D_FUZZ_NET_KEPT;
    struct dj_pop_reader* const reader  = d_fuzz_net_room(sizeof(*reader));
    struct dj_fuzz_net_peer     peer    = {0};
    struct dj_fuzz_net_sink     sink    = {0};
    struct dj_pop_body_decoder  decoder = {0};
    struct dj_pack_text         line    = {0};
    enum dj_pop_error           error   = D_POP_OK;

    d_fuzz_net_peer_init(&peer,
                         _input->text,
                         _input->room,
                         0u);
    d_pop_reader_init(reader);
    reader->strict = (int32_t)(_input->options & 1u);

    // a few lines, until one cannot be read
    for (int at = 0;
         ( (error == D_POP_OK) &&
           (at < D_FUZZ_POP_LINES) );
         ++at)
    {
        error = d_pop_reader_read_line(reader,
                                       &peer.base,
                                       &line);

        if (error != D_POP_OK)
        {
            break;
        }

        d_fuzz_net_expect((line.length <= sizeof(reader->buffer)),
                          "a line is no longer than the reader");
        d_fuzz_net_read(line.data,
                        line.length);

        if (bodies)
        {
            d_pop_body_decoder_init(&decoder);
            decoder.strict = reader->strict;
            error          = d_pop_reader_read_body(reader,
                                                    &peer.base,
                                                    &decoder,
                                                    d_fuzz_net_sink_open(&sink,
                                                                         room));
        }
    }

    free(reader);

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

    d_fuzz_pop_response(&input);
    d_fuzz_pop_listings(input.text);
    d_fuzz_pop_command(&input);
    d_fuzz_pop_body(&input);
    d_fuzz_pop_reader(&input);
    d_fuzz_net_input_free(&input);

    return 0;
}
