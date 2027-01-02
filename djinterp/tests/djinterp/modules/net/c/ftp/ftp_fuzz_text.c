/*******************************************************************************
* djinterp [net]                                                 ftp_fuzz_text.c
*
* A fuzz harness for what FTP says in words: replies, listings, addresses,
* times, paths, URLs, commands and ASCII's line ends.
*   Each reader gets the input whole, and the reply parser in pieces. What has
* a writer is written and read again: an address, a time, a path, a name
* encoded for a URL.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/ftp/ftp_fuzz_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp.h"  // under test
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, int64_t


// D_FUZZ_FTP_MOST
//   constant: the most of an input that is read; each byte encoded is three.
#define D_FUZZ_FTP_MOST 1200u

// D_FUZZ_FTP_ROOM
//   constant: room for whatever that much can be written as.
#define D_FUZZ_FTP_ROOM 4096u

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x05\x5A" "220-Welcome\r\n 220 not the end\r\n"
                    "220 ready\r\n331 pw\r\n"),
    D_FUZZ_NET_SEED("\x00\x5A" "227 Entering Passive Mode (192,0,2,1,200,13)"),
    D_FUZZ_NET_SEED("\x00\x5A" "Entering Extended Passive Mode (|||6446|)"),
    D_FUZZ_NET_SEED("\x00\x5A" "|2|2001:db8::1|5282|"),
    D_FUZZ_NET_SEED("\x00\x5A" "132,235,1,2,24,131"),
    D_FUZZ_NET_SEED("\x01\x5A" "-rw-r--r--   1 owner    group        1803 "
                    "Dec 25 12:00 file name.txt"),
    D_FUZZ_NET_SEED(
        "\x00\x5A" "lrwxrwxrwx 1 o g 7 Jan  1  2024 link -> target"),
    D_FUZZ_NET_SEED("\x00\x5A" "crw-rw---- 1 root tty 4, 64 Mar 3 10:00 ttyS0"),
    D_FUZZ_NET_SEED("\x01\x5A" "12-26-26  10:00AM       <DIR>          "
                    "Program Files"),
    D_FUZZ_NET_SEED("\x00\x5A" "12-26-2026  10:00                 1024 a.txt"),
    D_FUZZ_NET_SEED("\x00\x5A" "type=file;size=1024;modify=20261226100000.123;"
                    "UNIX.mode=0644;perm=adfr; a b.txt"),
    D_FUZZ_NET_SEED("\x00\x5A" "type=OS.unix=slink:/t;unique=1; l"),
    D_FUZZ_NET_SEED("\x0F\x5A" "211-Extensions supported:\r\n"
                    " MLST size*;create;modify*;perm;media-type\r\n SIZE\r\n"
                    " UTF8\r\n LANG EN*;FR\r\n211 END"),
    D_FUZZ_NET_SEED("\x01\x5A" "20261226100000.500"),
    D_FUZZ_NET_SEED("\x00\x5A" "ftp://u:p@h:21/a%20b/c;type=i"),
    D_FUZZ_NET_SEED("\x00\x5A" "\"/a \"\"q\"\" b\" created"),
    D_FUZZ_NET_SEED("\x05\x5A" "a/../b//./c"),
    D_FUZZ_NET_SEED("\x00\x5A" "STOR a b\r\n"),
    D_FUZZ_NET_SEED("\x00\x5A" "\xFF\xFB\x01\xFF\xFF\r\0\r\n"),
    D_FUZZ_NET_SEED("\x00\x5A" "A N"),
    D_FUZZ_NET_SEED("\x00\x5A" "L 8")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief The input as replies, fed in pieces of a size the options choose, into
 *        storage of the room's size.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_ftp_replies(
    const struct dj_fuzz_net_input* _input
)
{
    const size_t               capacity = _input->room + 1u;
    const size_t               piece    = (_input->options & 15u) + 1u;
    char* const                storage  = d_fuzz_net_room(capacity);
    struct dj_ftp_reply_parser parser   = {0};
    struct dj_ftp_reply        reply    = {0};
    enum dj_ftp_status         status   = D_FTP_STATUS_PENDING;
    size_t                     at       = 0u;

    d_ftp_reply_parser_init(&parser,
                            storage,
                            capacity);

    // a piece at a time, each in a block of its own, until one is refused
    while ( (at < _input->size) &&
            ( (status == D_FTP_STATUS_PENDING) ||
              (status == D_FTP_STATUS_COMPLETE) ) )
    {
        const size_t left = _input->size - at;
        const size_t size = (piece < left) ? piece : left;
        char* const  part = (char*)d_fuzz_net_copy(_input->bytes + at,
                                                   size);
        size_t       used = 0u;

        status = d_ftp_reply_parser_feed(&parser,
                                         part,
                                         size,
                                         &used,
                                         &reply);
        free(part);
        d_fuzz_net_expect((used <= size),
                          "no more is used than was fed");
        d_fuzz_net_expect( ( (used > 0u) ||
                             (status != D_FTP_STATUS_PENDING) ),
                          "a piece that is fed is used");
        at += used;

        if (status == D_FTP_STATUS_COMPLETE)
        {
            d_fuzz_net_expect((reply.text.length <= capacity),
                              "a reply's text is no longer than its storage");
            d_fuzz_net_read(reply.text.data,
                            reply.text.length);
            (void)d_ftp_error_from_reply(reply.code);
            (void)d_ftp_reply_text(reply.code);
            d_ftp_reply_parser_reset(&parser);
        }
    }

    free(storage);

    return;
}

/**
 * @brief The input as a line of a listing, in each format.
 *
 * @param[in] _input  the input; its options say whether the day is known.
 */
static
void
d_fuzz_ftp_listing(
    const struct dj_fuzz_net_input* _input
)
{
    const struct dj_ftp_time now   =
        { .year = 2026u, .month = 12u, .day = 26u, .hour = 10u };
    struct dj_ftp_entry      entry = {0};

    (void)d_ftp_listing_detect(_input->text.data,
                               _input->size);

    // each format, whether it is that or not
    for (int format = 0; format < 5; ++format)
    {
        memset(&entry,
               0,
               sizeof(entry));

        if (d_ftp_listing_parse(_input->text.data,
                                _input->size,
                                (enum dj_ftp_listing_format)format,
                                ((_input->options & 1u) != 0u) ? &now : NULL,
                                &entry) != D_FTP_LINE_ENTRY)
        {
            continue;
        }

        d_fuzz_net_expect((entry.name.length > 0u),
                          "an entry has a name");
        d_fuzz_net_expect(d_fuzz_net_within(entry.name,
                                            _input->text),
                          "which is in its line");
        d_fuzz_net_expect(d_fuzz_net_within(entry.link_target,
                                            _input->text),
                          "as a link's target is");
        d_fuzz_net_expect(d_fuzz_net_within(entry.owner,
                                            _input->text),
                          "and its owner");
        d_fuzz_net_expect(d_fuzz_net_within(entry.permissions,
                                            _input->text),
                          "and its permissions");
    }

    return;
}

/**
 * @brief The input as each form of a data connection's address, which is
 *        written and read again.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_ftp_endpoint(
    const struct dj_fuzz_net_input* _input
)
{
    const char* const      text                     = _input->text.data;
    struct dj_ftp_endpoint endpoint                 = {0};
    struct dj_ftp_endpoint back                     = {0};
    struct dj_ftp_buffer   out                      = {0};
    char                   written[D_FUZZ_FTP_ROOM] = {0};

    if (d_ftp_parse_pasv(text,
                         _input->size,
                         &endpoint) == D_FTP_OK)
    {
        d_ftp_buffer_init(&out,
                          written,
                          sizeof(written));
        (void)d_ftp_format_pasv(&endpoint,
                                &out);
    }

    if (d_ftp_parse_epsv(text,
                         _input->size,
                         &endpoint) == D_FTP_OK)
    {
        d_ftp_buffer_init(&out,
                          written,
                          sizeof(written));
        (void)d_ftp_format_epsv(&endpoint,
                                &out);
    }

    d_ftp_buffer_init(&out,
                      written,
                      sizeof(written));

    if ( (d_ftp_parse_port(text,
                           _input->size,
                           &endpoint) == D_FTP_OK) &&
         (d_ftp_format_port(&endpoint,
                            &out) == D_FTP_OK) )
    {
        d_fuzz_net_expect((d_ftp_parse_port(written,
                                            out.length,
                                            &back) == D_FTP_OK),
                          "a PORT that is written reads back");
        d_fuzz_net_expect( ( (back.port == endpoint.port) &&
                             (strcmp(back.address,
                                     endpoint.address) == 0) ),
                          "as the same address");
    }

    d_ftp_buffer_init(&out,
                      written,
                      sizeof(written));

    if ( (d_ftp_parse_eprt(text,
                           _input->size,
                           &endpoint) == D_FTP_OK) &&
         (d_ftp_format_eprt(&endpoint,
                            &out) == D_FTP_OK) )
    {
        d_fuzz_net_expect((d_ftp_parse_eprt(written,
                                            out.length,
                                            &back) == D_FTP_OK),
                          "an EPRT that is written reads back");
        d_fuzz_net_expect( ( (back.port == endpoint.port) &&
                             (strcmp(back.address,
                                     endpoint.address) == 0) ),
                          "as the same address");
    }

    return;
}

/**
 * @brief The input as a time, which is taken to Unix's seconds and back, and as
 *        the seconds.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_ftp_time(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_ftp_time   time    = {0};
    struct dj_ftp_time   back    = {0};
    struct dj_ftp_buffer out     = {0};
    char* const          tight   = d_fuzz_net_room(_input->room);
    int64_t              seconds = 0;
    uint64_t             size    = 0u;

    if (d_ftp_time_parse(_input->text.data,
                         _input->size,
                         &time) == D_FTP_OK)
    {
        d_fuzz_net_expect(d_ftp_time_is_valid(&time),
                          "a time that is read is one");
        d_ftp_buffer_init(&out,
                          tight,
                          _input->room);
        (void)d_ftp_time_format(&time,
                                ((_input->options & 1u) != 0u),
                                &out);

        // a leap second is the next minute's first in Unix's count
        if ( (d_ftp_time_to_unix(&time,
                                 &seconds) == D_FTP_OK) &&
             (time.second < 60u) )
        {
            d_fuzz_net_expect((d_ftp_time_from_unix(seconds,
                                                    &back) == D_FTP_OK),
                              "a time's seconds are a time");
            d_fuzz_net_expect( ( (back.year == time.year)      &&
                                 (back.month == time.month)    &&
                                 (back.day == time.day)        &&
                                 (back.hour == time.hour)      &&
                                 (back.minute == time.minute)  &&
                                 (back.second == time.second) ),
                              "the same one");
        }
    }

    if (_input->size >= sizeof(seconds))
    {
        memcpy(&seconds,
               _input->bytes,
               sizeof(seconds));
        (void)d_ftp_time_from_unix(seconds,
                                   &time);
    }

    (void)d_ftp_parse_size(_input->text.data,
                           _input->size,
                           &size);
    free(tight);

    return;
}

/**
 * @brief The input as a path in two parts, as a quoted one, and as a name to
 *        quote.
 *
 * @param[in] _input  the input; its options say where it is cut in two.
 */
static
void
d_fuzz_ftp_path(
    const struct dj_fuzz_net_input* _input
)
{
    const size_t         cut                      =
        _input->options % (_input->size + 1u);
    char* const          name                     =
        d_fuzz_net_string(_input->bytes,
                          _input->size);
    char* const          base                     =
        d_fuzz_net_string(_input->bytes,
                          cut);
    char* const          tight                    =
        d_fuzz_net_room(_input->room);
    struct dj_ftp_buffer out                      = {0};
    struct dj_ftp_buffer out_back                 = {0};
    char                 written[D_FUZZ_FTP_ROOM] = {0};
    char                 back[D_FUZZ_FTP_ROOM]    = {0};

    d_ftp_buffer_init(&out,
                      written,
                      sizeof(written));
    (void)d_ftp_path_resolve(base,
                             name + cut,
                             &out);
    d_ftp_buffer_init(&out,
                      tight,
                      _input->room);
    (void)d_ftp_path_resolve(base,
                             name + cut,
                             &out);
    d_ftp_buffer_init(&out,
                      tight,
                      _input->room);
    (void)d_ftp_pathname_quote(name,
                               &out);
    d_ftp_buffer_init(&out,
                      tight,
                      _input->room);
    (void)d_ftp_pathname_unquote(_input->text.data,
                                 _input->size,
                                 &out);
    d_ftp_buffer_init(&out,
                      written,
                      sizeof(written));
    d_ftp_buffer_init(&out_back,
                      back,
                      sizeof(back));

    if (d_ftp_pathname_quote(name,
                             &out) == D_FTP_OK)
    {
        d_fuzz_net_expect((d_ftp_pathname_unquote(written,
                                                  out.length,
                                                  &out_back) == D_FTP_OK),
                          "a path that is quoted is unquoted");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_text(back,
                                                          out_back.length),
                                          d_fuzz_net_text(name,
                                                          strlen(name))),
                          "to what it was");
    }

    free(tight);
    free(base);
    free(name);

    return;
}

/**
 * @brief The input as a URL, as a name to encode for one, and as an encoded
 *        one.
 *
 * @param[in] _input  the input; its options say whether slashes are kept.
 */
static
void
d_fuzz_ftp_url(
    const struct dj_fuzz_net_input* _input
)
{
    const bool           slashes                  =
        ((_input->options & 1u) != 0u);
    char* const          tight                    =
        d_fuzz_net_room(_input->room);
    struct dj_ftp_url    url                      = {0};
    struct dj_ftp_buffer out                      = {0};
    struct dj_ftp_buffer out_back                 = {0};
    char                 written[D_FUZZ_FTP_ROOM] = {0};
    char                 back[D_FUZZ_FTP_ROOM]    = {0};

    d_ftp_buffer_init(&out,
                      written,
                      sizeof(written));

    if (d_ftp_url_parse(_input->text.data,
                        _input->size,
                        &url) == D_FTP_OK)
    {
        (void)d_ftp_url_port(&url);
        (void)d_ftp_percent_decode(url.path.data,
                                   url.path.length,
                                   &out);
    }

    d_ftp_buffer_init(&out,
                      tight,
                      _input->room);
    (void)d_ftp_percent_encode(_input->text.data,
                               _input->size,
                               slashes,
                               &out);
    d_ftp_buffer_init(&out,
                      tight,
                      _input->room);
    (void)d_ftp_percent_decode(_input->text.data,
                               _input->size,
                               &out);
    d_ftp_buffer_init(&out,
                      written,
                      sizeof(written));
    d_ftp_buffer_init(&out_back,
                      back,
                      sizeof(back));

    // a name with a byte that no path may hold is encoded and not decoded
    if ( (d_ftp_percent_encode(_input->text.data,
                               _input->size,
                               slashes,
                               &out) == D_FTP_OK) &&
         (d_ftp_percent_decode(written,
                               out.length,
                               &out_back) == D_FTP_OK) )
    {
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_text(back,
                                                          out_back.length),
                                          _input->text),
                          "a name that is encoded decodes to itself");
    }

    free(tight);

    return;
}

/**
 * @brief The input as a command, as what Telnet sends, as features and a type,
 *        and as a text whose line ends are changed.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_ftp_command(
    const struct dj_fuzz_net_input* _input
)
{
    const char* const          text     = _input->text.data;
    char* const                argument = d_fuzz_net_string(_input->bytes,
                                                            _input->size);
    char* const                own      = (char*)d_fuzz_net_copy(_input->bytes,
                                                                 _input->size);
    char* const                tight    = d_fuzz_net_room(_input->room);
    struct dj_ftp_command_line line     = {0};
    struct dj_ftp_features     features = {0};
    struct dj_ftp_type         type     = {0};
    struct dj_ftp_ascii_state  state    = {0};
    struct dj_ftp_buffer       out      = {0};
    size_t                     used     = 0u;

    if (d_ftp_command_parse(text,
                            _input->size,
                            &line) == D_FTP_OK)
    {
        d_ftp_buffer_init(&out,
                          tight,
                          _input->room);
        (void)d_ftp_command_format(line.command,
                                   argument,
                                   &out);
    }

    d_fuzz_net_expect((d_ftp_telnet_strip(own,
                                          _input->size) <= _input->size),
                      "Telnet's commands are taken out, and nothing put in");
    (void)d_ftp_features_parse(text,
                               _input->size,
                               &features);
    (void)d_ftp_type_parse(text,
                           _input->size,
                           &type);

    // to the network's line ends, and from them, in what room there is
    d_ftp_ascii_init(&state);
    d_ftp_buffer_init(&out,
                      tight,
                      _input->room);
    (void)d_ftp_ascii_to_network(&state,
                                 text,
                                 _input->size,
                                 &used,
                                 &out);
    d_fuzz_net_expect((used <= _input->size),
                      "no more is used than there is");
    (void)d_ftp_ascii_finish(&state,
                             &out);
    d_ftp_ascii_init(&state);
    d_ftp_buffer_init(&out,
                      tight,
                      _input->room);
    (void)d_ftp_ascii_from_network(&state,
                                   text,
                                   _input->size,
                                   &used,
                                   &out);
    d_fuzz_net_expect((used <= _input->size),
                      "no more is used than there is");
    (void)d_ftp_ascii_finish(&state,
                             &out);
    free(tight);
    free(own);
    free(argument);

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
                               D_FUZZ_FTP_MOST))
    {
        return 0;
    }

    d_fuzz_ftp_replies(&input);
    d_fuzz_ftp_listing(&input);
    d_fuzz_ftp_endpoint(&input);
    d_fuzz_ftp_time(&input);
    d_fuzz_ftp_path(&input);
    d_fuzz_ftp_url(&input);
    d_fuzz_ftp_command(&input);
    d_fuzz_net_input_free(&input);

    return 0;
}
