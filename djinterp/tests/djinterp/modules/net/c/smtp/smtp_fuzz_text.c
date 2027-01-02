/*******************************************************************************
* djinterp [net]                                                smtp_fuzz_text.c
*
* A fuzz harness for what SMTP says in words: replies and the capabilities in
* them, commands, paths and their parameters, addresses, base64, and a
* message's dots.
*   Each reader gets the input whole; replies get it line by line, each line in
* a block of its own. The parameters of a path come to an end, and a message's
* encoder never uses more than it was given.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/smtp/smtp_fuzz_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // memchr
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_common.h"  // under test
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x00\x50" "250-example.org\r\n250-SIZE 35882577\r\n"
                    "250-AUTH PLAIN LOGIN CRAM-MD5\r\n250-8BITMIME\r\n"
                    "250-ENHANCEDSTATUSCODES\r\n250 SMTPUTF8\r\n"),
    D_FUZZ_NET_SEED("\x00\x50" "550 5.1.1 no such user\r\n"),
    D_FUZZ_NET_SEED("\x02\x50" "MAIL FROM:<a.b@example.org> SIZE=100 "
                    "BODY=8BITMIME AUTH=<>"),
    D_FUZZ_NET_SEED("\x00\x50" "RCPT TO:<\"q u\"@[192.0.2.1]> ORCPT=rfc822;x"),
    D_FUZZ_NET_SEED("\x00\x50" "FROM:<@a,@b:c@d>"),
    D_FUZZ_NET_SEED("\x00\x50" "AHVzZXIAc2VjcmV0"),
    D_FUZZ_NET_SEED("\x00\x50" "..dot"),
    D_FUZZ_NET_SEED("\x00\x50" "a@[IPv6:2001:db8::1]"),
    D_FUZZ_NET_SEED("\x01\x50" "\xC3\xA9@b\xC3\xBC""cher.example"),
    D_FUZZ_NET_SEED("\x00\x50" "x\r\n.\r\ny\n.\n"),
    D_FUZZ_NET_SEED("\x00\x50" "CRAM-MD5")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief A reply that is whole: its lines, what it can do, and the reply
 *        written again.
 *
 * @param[in] _input  the input, for its room.
 * @param[in] _reply  the reply.
 */
static
void
d_fuzz_smtp_whole_reply(
    const struct dj_fuzz_net_input* _input,
    const struct dj_smtp_reply*     _reply
)
{
    struct dj_smtp_capabilities capabilities = {0};
    struct dj_smtp_buffer       buffer       = {0};
    char* const                 tight        = d_fuzz_net_room(_input->room);

    d_fuzz_net_expect((memchr(_reply->text,
                              '\0',
                              sizeof(_reply->text)) != NULL),
                      "a reply's text ends in a NUL");

    // each line, and one past the last
    for (size_t at = 0u; at <= _reply->line_count; ++at)
    {
        size_t            length = 0u;
        const char* const line   = d_smtp_reply_line(_reply,
                                                     at,
                                                     &length);

        if (line)
        {
            d_fuzz_net_read(line,
                            length);
        }
    }

    d_smtp_capabilities_clear(&capabilities);
    (void)d_smtp_capabilities_parse(&capabilities,
                                    _reply);
    d_smtp_buffer_init(&buffer,
                       tight,
                       _input->room);
    (void)d_smtp_reply_format(&buffer,
                              _reply->code,
                              &_reply->status,
                              _reply->text);
    free(tight);

    return;
}

/**
 * @brief The input as replies, a line at a time.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_smtp_replies(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_smtp_reply* const reply = d_fuzz_net_room(sizeof(*reply));
    enum dj_smtp_error          error = D_SMTP_OK;
    size_t                      at    = 0u;

    d_smtp_reply_clear(reply);

    // each line, without its end, until one is no reply's
    while ( (error == D_SMTP_OK) &&
            (at < _input->size) )
    {
        const size_t      left = _input->size - at;
        const char* const from = _input->text.data + at;
        const char* const end  = memchr(from,
                                        '\n',
                                        left);
        const size_t      size = (end) ? (size_t)(end - from) : left;
        char* const       line = (char*)d_fuzz_net_copy(from,
                                                        size);

        error = d_smtp_reply_feed(reply,
                                  line,
                                  size);
        free(line);
        at += size + 1u;

        if ( (error == D_SMTP_OK) &&
             (reply->complete) )
        {
            d_fuzz_smtp_whole_reply(_input,
                                    reply);
            d_smtp_reply_clear(reply);
        }
    }

    free(reply);

    return;
}

/**
 * @brief A path's argument, and the parameters after it.
 *
 * @param[in] _argument  the argument.
 * @param[in] _keyword   what comes before its `:`.
 */
static
void
d_fuzz_smtp_path(
    struct dj_pack_text _argument,
    const char*         _keyword
)
{
    struct dj_smtp_path      path      = {0};
    struct dj_smtp_parameter parameter = {0};
    size_t                   rounds    = 0u;

    if (d_smtp_path_parse(_argument.data,
                          _argument.length,
                          _keyword,
                          &path) != D_SMTP_OK)
    {
        return;
    }

    d_fuzz_net_expect(d_fuzz_net_within(d_fuzz_net_text(path.address,
                                                        path.address_length),
                                        _argument),
                      "an address is in its argument");

    if (!path.parameters)
    {
        return;
    }

    const char* const end    = path.parameters + path.parameters_length;
    const char*       cursor = path.parameters;

    // each parameter
    while (d_smtp_parameter_next(&cursor,
                                 end,
                                 &parameter))
    {
        ++rounds;
        d_fuzz_net_expect((rounds <= _argument.length + 1u),
                          "the parameters come to an end");
        d_fuzz_net_expect(
            d_fuzz_net_within(d_fuzz_net_text(parameter.keyword,
                                              parameter.keyword_length),
                              _argument),
            "and are in the argument");
        d_fuzz_net_read(parameter.value,
                        (parameter.value) ? parameter.value_length : 0u);
    }

    return;
}

/**
 * @brief The input as a command, as a path, and as a name of each kind.
 *
 * @param[in] _input  the input; its options say whether UTF-8 is allowed, and
 *                    which path a command has.
 */
static
void
d_fuzz_smtp_command(
    const struct dj_fuzz_net_input* _input
)
{
    const bool             utf8    = ((_input->options & 1u) != 0u);
    const char* const      keyword =
        ((_input->options & 2u) != 0u) ? "FROM" : "TO";
    struct dj_smtp_command command = {0};

    (void)d_smtp_address_is_valid(_input->text.data,
                                  _input->size,
                                  utf8);
    (void)d_smtp_domain_is_valid(_input->text.data,
                                 _input->size,
                                 utf8);
    (void)d_smtp_auth_from_name(_input->text.data,
                                _input->size);
    d_fuzz_smtp_path(_input->text,
                     "FROM");

    if ( (d_smtp_command_parse(_input->text.data,
                               _input->size,
                               &command) == D_SMTP_OK) &&
         (command.argument) )
    {
        d_fuzz_smtp_path(d_fuzz_net_text(command.argument,
                                         command.argument_length),
                         keyword);
    }

    return;
}

/**
 * @brief The input as a message whose lines' dots are doubled, as a line whose
 *        dot is taken off, and as base64 both ways.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_smtp_message(
    const struct dj_fuzz_net_input* _input
)
{
    const size_t                room    = (3u * _input->size) + 16u;
    const char* const           text    = _input->text.data;
    char* const                 whole   = d_fuzz_net_room(room);
    char* const                 tight   = d_fuzz_net_room(_input->room);
    struct dj_smtp_data_encoder encoder = {0};
    struct dj_smtp_buffer       buffer  = {0};
    const char*                 payload = NULL;
    size_t                      length  = 0u;

    // with room for all of it, and then for what there is
    d_smtp_data_encoder_init(&encoder);
    d_smtp_buffer_init(&buffer,
                       whole,
                       room);
    d_fuzz_net_expect((d_smtp_data_encode(&encoder,
                                          text,
                                          _input->size,
                                          &buffer) == _input->size),
                      "a message is encoded whole where there is room");
    d_fuzz_net_expect((d_smtp_data_finish(&encoder,
                                          &buffer) == D_SMTP_OK),
                      "and ended");
    d_smtp_data_encoder_init(&encoder);
    d_smtp_buffer_init(&buffer,
                       tight,
                       _input->room);
    d_fuzz_net_expect((d_smtp_data_encode(&encoder,
                                          text,
                                          _input->size,
                                          &buffer) <= _input->size),
                      "no more is used than there is");
    (void)d_smtp_data_finish(&encoder,
                             &buffer);

    if (d_smtp_data_unstuff(text,
                            _input->size,
                            &payload,
                            &length))
    {
        d_fuzz_net_expect(d_fuzz_net_within(d_fuzz_net_text(payload,
                                                            length),
                                            _input->text),
                          "a line with its dot off is in the line");
    }

    d_smtp_buffer_init(&buffer,
                       tight,
                       _input->room);
    (void)d_smtp_buffer_append_from_base64(&buffer,
                                           text,
                                           _input->size);
    d_smtp_buffer_init(&buffer,
                       tight,
                       _input->room);
    (void)d_smtp_buffer_append_base64(&buffer,
                                      _input->bytes,
                                      _input->size);
    free(tight);
    free(whole);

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

    d_fuzz_smtp_replies(&input);
    d_fuzz_smtp_command(&input);
    d_fuzz_smtp_message(&input);
    d_fuzz_net_input_free(&input);

    return 0;
}
