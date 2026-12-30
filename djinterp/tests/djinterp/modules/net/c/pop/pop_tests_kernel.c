/*******************************************************************************
* djinterp [net]                                              pop_tests_kernel.c
*
* Tests of POP3's grammar (pop.h), with no connection: command lines and
* replies read and written, what a state allows and what follows it, listings,
* capabilities, dot-stuffing and APOP's digest.
*   RFC 1939 and RFC 2449 are the rule, and RFC 1939's own exchange the digest's
* example. The same functions were run against Dovecot's POP3 server, every
* message fetched whole, before their answers were written down.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/pop/pop_tests_kernel.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./pop_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <string.h>   // memcmp, memset, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/pop/pop.h"  // the kernel
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t, UINT32_MAX, UINT64_MAX


/**
 * @brief A C string as the span the kernel takes.
 *
 * @param[in] _text  the string, or NULL for nothing.
 * @return the span, without the terminator.
 */
static
struct dj_pack_text
d_tests_pop_span(
    const char* _text
)
{
    return (struct dj_pack_text){ _text, (_text) ? strlen(_text) : 0u };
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
d_tests_pop_span_is(
    struct dj_pack_text _span,
    const char*         _text
)
{
    return ( (_span.length == strlen(_text)) &&
             ( (_span.length == 0u) ||
               (memcmp(_span.data,
                       _text,
                       _span.length) == 0) ) );
}

/*
d_tests_pop_kernel_commands
  Command lines.
  Tests the following:
  - a keyword in any case, and its arguments between blanks; PASS's is all of
    the line after one blank, blanks and all, as RFC 1939 has it
  - written again with the keyword in capitals and one blank between
  - too few arguments or too many, no keyword, and one unknown are refused; an
    argument with a blank or a line's end is not written
*/
bool
d_tests_pop_kernel_commands(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char*         line;
        enum dj_pop_command command;
        size_t              count;
        const char*         args[2];
        const char*         back;
    } GOOD[] =
    {
        { "STAT",         D_POP_COMMAND_STAT, 0u, { "", "" },
          "STAT\r\n" },
        { "user mrose",   D_POP_COMMAND_USER, 1u, { "mrose", "" },
          "USER mrose\r\n" },
        { "PASS a  b ",   D_POP_COMMAND_PASS, 1u, { "a  b ", "" },
          "PASS a  b \r\n" },
        { "Pass  x",      D_POP_COMMAND_PASS, 1u, { " x", "" },
          "PASS  x\r\n" },
        { "TOP 1  10",    D_POP_COMMAND_TOP,  2u, { "1", "10" },
          "TOP 1 10\r\n" },
        { "LIST",         D_POP_COMMAND_LIST, 0u, { "", "" },
          "LIST\r\n" },
        { "LIST 2 ",      D_POP_COMMAND_LIST, 1u, { "2", "" },
          "LIST 2\r\n" },
        { "AUTH PLAIN =", D_POP_COMMAND_AUTH, 2u, { "PLAIN", "=" },
          "AUTH PLAIN =\r\n" }
    };
    static const struct
    {
        const char*       line;
        enum dj_pop_error status;
    } BAD[] =
    {
        { "",          D_POP_ERROR_MALFORMED },
        { "USER",      D_POP_ERROR_MALFORMED },
        { "PASS ",     D_POP_ERROR_MALFORMED },
        { "RETR 1 2",  D_POP_ERROR_MALFORMED },
        { "TOP 1",     D_POP_ERROR_MALFORMED },
        { "STAT 1",    D_POP_ERROR_MALFORMED },
        { "XTND ABC",  D_POP_ERROR_UNKNOWN_COMMAND }
    };
    struct dj_pop_command_line line     = { .arg_count = 0u };
    char                       out[64]  = { 0 };
    size_t                     size     = 0u;
    bool                       result   = true;

    for (size_t i = 0u; i < (sizeof(GOOD) / sizeof(GOOD[0])); ++i)
    {
        memset(&line,
               0,
               sizeof(line));
        result = D_TESTS_NET_ASSERT(
                     ( (d_pop_command_parse(d_tests_pop_span(GOOD[i].line),
                                            &line) == D_POP_OK)   &&
                       (line.command == GOOD[i].command)          &&
                       (line.arg_count == GOOD[i].count)          &&
                       (d_tests_pop_span_is(line.args[0],
                                            GOOD[i].args[0]))     &&
                       (d_tests_pop_span_is(line.args[1],
                                            GOOD[i].args[1]))     &&
                       (d_pop_command_format(&line,
                                             out,
                                             sizeof(out),
                                             &size) == D_POP_OK)  &&
                       (size == strlen(GOOD[i].back))             &&
                       (memcmp(out,
                               GOOD[i].back,
                               size) == 0) ),
                     "d_pop_command_parse",
                     GOOD[i].line,
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(BAD) / sizeof(BAD[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_pop_command_parse(d_tests_pop_span(BAD[i].line),
                                         &line) == BAD[i].status,
                     "d_pop_command_parse",
                     BAD[i].line,
                     _suite) && result;
    }

    memset(&line,
           0,
           sizeof(line));
    line.command   = D_POP_COMMAND_USER;
    line.args[0]   = d_tests_pop_span("two words");
    line.arg_count = 1u;

    const bool blank  = (d_pop_command_format(&line,
                                              out,
                                              sizeof(out),
                                              &size) ==
                             D_POP_ERROR_MALFORMED);

    line.command = D_POP_COMMAND_PASS;
    line.args[0] = d_tests_pop_span("x\r\nDELE 1");

    const bool broken = (d_pop_command_format(&line,
                                              out,
                                              sizeof(out),
                                              &size) ==
                             D_POP_ERROR_MALFORMED);

    result = D_TESTS_NET_ASSERT(( (blank) &&
                                  (broken) ),
                                "d_pop_command_format",
                                "no blank in a name, no second line anywhere",
                                _suite) && result;

    return result;
}

/*
d_tests_pop_kernel_states
  States.
  Tests the following:
  - which commands a state allows, and which replies have a body
  - PASS, APOP and AUTH, once accepted, lead to TRANSACTION, and refused stay;
    QUIT leads to CLOSED before a login and to UPDATE after one
*/
bool
d_tests_pop_kernel_states(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char*           what;
        enum dj_pop_state     state;
        enum dj_pop_command   command;
        enum dj_pop_indicator indicator;
        bool                  allowed;
        enum dj_pop_state     next;
    } ROWS[] =
    {
        { "USER",                D_POP_STATE_AUTHORIZATION, D_POP_COMMAND_USER,
          D_POP_INDICATOR_OK,    true,  D_POP_STATE_AUTHORIZATION },
        { "PASS accepted",       D_POP_STATE_AUTHORIZATION, D_POP_COMMAND_PASS,
          D_POP_INDICATOR_OK,    true,  D_POP_STATE_TRANSACTION },
        { "PASS refused",        D_POP_STATE_AUTHORIZATION, D_POP_COMMAND_PASS,
          D_POP_INDICATOR_ERR,   true,  D_POP_STATE_AUTHORIZATION },
        { "APOP accepted",       D_POP_STATE_AUTHORIZATION, D_POP_COMMAND_APOP,
          D_POP_INDICATOR_OK,    true,  D_POP_STATE_TRANSACTION },
        { "AUTH accepted",       D_POP_STATE_AUTHORIZATION, D_POP_COMMAND_AUTH,
          D_POP_INDICATOR_OK,    true,  D_POP_STATE_TRANSACTION },
        { "QUIT before a login", D_POP_STATE_AUTHORIZATION, D_POP_COMMAND_QUIT,
          D_POP_INDICATOR_OK,    true,  D_POP_STATE_CLOSED },
        { "RETR before a login", D_POP_STATE_AUTHORIZATION, D_POP_COMMAND_RETR,
          D_POP_INDICATOR_ERR,   false, D_POP_STATE_AUTHORIZATION },
        { "RETR",                D_POP_STATE_TRANSACTION,   D_POP_COMMAND_RETR,
          D_POP_INDICATOR_OK,    true,  D_POP_STATE_TRANSACTION },
        { "USER after a login",  D_POP_STATE_TRANSACTION,   D_POP_COMMAND_USER,
          D_POP_INDICATOR_ERR,   false, D_POP_STATE_TRANSACTION },
        { "QUIT",                D_POP_STATE_TRANSACTION,   D_POP_COMMAND_QUIT,
          D_POP_INDICATOR_OK,    true,  D_POP_STATE_UPDATE }
    };
    bool result = true;

    for (size_t i = 0u; i < (sizeof(ROWS) / sizeof(ROWS[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     ( (d_pop_command_is_allowed(ROWS[i].command,
                                                 ROWS[i].state) ==
                          ROWS[i].allowed) &&
                       (d_pop_state_next(ROWS[i].state,
                                         ROWS[i].command,
                                         ROWS[i].indicator) ==
                            ROWS[i].next) ),
                     "d_pop_state_next",
                     ROWS[i].what,
                     _suite) && result;
    }

    const bool bodies = ( (d_pop_command_expects_body(D_POP_COMMAND_RETR,
                                                      1u))   &&
                          (d_pop_command_expects_body(D_POP_COMMAND_TOP,
                                                      2u))   &&
                          (d_pop_command_expects_body(D_POP_COMMAND_CAPA,
                                                      0u))   &&
                          (d_pop_command_expects_body(D_POP_COMMAND_LIST,
                                                      0u))   &&
                          (!d_pop_command_expects_body(D_POP_COMMAND_LIST,
                                                       1u))  &&
                          (d_pop_command_expects_body(D_POP_COMMAND_UIDL,
                                                      0u))   &&
                          (!d_pop_command_expects_body(D_POP_COMMAND_UIDL,
                                                       1u))  &&
                          (!d_pop_command_expects_body(D_POP_COMMAND_STAT,
                                                       0u)) );

    result = D_TESTS_NET_ASSERT(bodies,
                                "d_pop_command_expects_body",
                                "RETR, TOP, CAPA, and LIST and UIDL of all",
                                _suite) && result;

    return result;
}

/*
d_tests_pop_kernel_replies
  Replies.
  Tests the following:
  - an indicator in any case, and the text after it; on -ERR a code in
    brackets, known or not, and on +OK a bracket like any text
  - a line that begins with neither is refused
  - written again as it was
*/
bool
d_tests_pop_kernel_replies(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char*           line;
        enum dj_pop_indicator indicator;
        enum dj_pop_resp_code code;
        const char*           code_text;
        const char*           text;
    } GOOD[] =
    {
        { "+OK",                D_POP_INDICATOR_OK,
          D_POP_RESP_CODE_NONE, "", "" },
        { "+OK 2 320",          D_POP_INDICATOR_OK,
          D_POP_RESP_CODE_NONE, "", "2 320" },
        { "+OK [AUTH] x",       D_POP_INDICATOR_OK,
          D_POP_RESP_CODE_NONE, "", "[AUTH] x" },
        { "-ERR no such message",
                                D_POP_INDICATOR_ERR,
          D_POP_RESP_CODE_NONE, "", "no such message" },
        { "-ERR [IN-USE] busy", D_POP_INDICATOR_ERR,
          D_POP_RESP_CODE_IN_USE, "IN-USE", "busy" },
        { "-ERR [SYS/TEMP] later",
                                D_POP_INDICATOR_ERR,
          D_POP_RESP_CODE_SYS_TEMP, "SYS/TEMP", "later" },
        { "-ERR [X-OWN] what",  D_POP_INDICATOR_ERR,
          D_POP_RESP_CODE_UNKNOWN, "X-OWN", "what" },
        { "-ERR [open",         D_POP_INDICATOR_ERR,
          D_POP_RESP_CODE_NONE, "", "[open" }
    };
    static const char* const BAD[] = { "", "OK", "+OKAY", "-ERROR", " +OK" };
    struct dj_pop_response   reply = { D_POP_INDICATOR_NONE,
                                       D_POP_RESP_CODE_NONE,
                                       { NULL, 0u },
                                       { NULL, 0u } };
    char                     out[64] = { 0 };
    size_t                   size    = 0u;
    bool                     result  = true;

    for (size_t i = 0u; i < (sizeof(GOOD) / sizeof(GOOD[0])); ++i)
    {
        const size_t length = strlen(GOOD[i].line);

        result = D_TESTS_NET_ASSERT(
                     ( (d_pop_response_parse(d_tests_pop_span(GOOD[i].line),
                                             &reply) == D_POP_OK)  &&
                       (reply.indicator == GOOD[i].indicator)      &&
                       (reply.code == GOOD[i].code)                &&
                       (d_tests_pop_span_is(reply.code_text,
                                            GOOD[i].code_text))    &&
                       (d_tests_pop_span_is(reply.text,
                                            GOOD[i].text))         &&
                       (d_pop_response_format(&reply,
                                              out,
                                              sizeof(out),
                                              &size) == D_POP_OK)  &&
                       (size == length + 2u)                       &&
                       (memcmp(out,
                               GOOD[i].line,
                               length) == 0)                       &&
                       (memcmp(out + length,
                               "\r\n",
                               2u) == 0) ),
                     "d_pop_response_parse",
                     GOOD[i].line,
                     _suite) && result;
    }

    for (size_t i = 0u; i < (sizeof(BAD) / sizeof(BAD[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_pop_response_parse(d_tests_pop_span(BAD[i]),
                                          &reply) == D_POP_ERROR_MALFORMED,
                     "d_pop_response_parse",
                     BAD[i],
                     _suite) && result;
    }

    const bool any_case =
        ( (d_pop_response_parse(d_tests_pop_span("-err [auth] no"),
                                &reply) == D_POP_OK)  &&
          (reply.indicator == D_POP_INDICATOR_ERR)    &&
          (reply.code == D_POP_RESP_CODE_AUTH) );

    result = D_TESTS_NET_ASSERT(any_case,
                                "d_pop_response_parse",
                                "in any case",
                                _suite) && result;

    return result;
}

/*
d_tests_pop_kernel_listings
  Listings, numbers and capabilities.
  Tests the following:
  - STAT's count and size, LIST's number and size, and UIDL's number and id, to
    the largest of each; one past it, a sign, a message 0, and an id of 71
    characters are refused; what a server appends is passed
  - capability lines: the flags, the delays, for each user too, SASL's
    mechanisms, and one unknown passed
*/
bool
d_tests_pop_kernel_listings(
    struct dj_test_suite* _suite
)
{
    static const char* const    NUMBERS[] = { "", "+1", "-1", " 1", "1 ", "1a",
                                              "18446744073709551616" };
    static const char* const    LINES[]   =
    {
        "TOP", "USER", "SASL PLAIN SCRAM-SHA-256", "RESP-CODES",
        "LOGIN-DELAY 900 USER", "PIPELINING", "EXPIRE 60", "UIDL", "X-OTHER 1"
    };
    static const uint32_t       FLAGS     =
        D_POP_CAPABILITY_TOP        | D_POP_CAPABILITY_USER        |
        D_POP_CAPABILITY_SASL       | D_POP_CAPABILITY_RESP_CODES  |
        D_POP_CAPABILITY_LOGIN_DELAY | D_POP_CAPABILITY_PIPELINING |
        D_POP_CAPABILITY_EXPIRE     | D_POP_CAPABILITY_UIDL;
    struct dj_pop_maildrop      drop      = { 0u, 0u };
    struct dj_pop_scan_listing  scan      = { 0u, 0u };
    struct dj_pop_uid_listing   uid       = { .number = 0u };
    struct dj_pop_capabilities  caps;  // filled before it is read
    char                        far[80]   = { 0 };
    uint64_t                    value     = 0u;
    bool                        read      = true;
    bool                        result    = true;

    const bool sizes =
        ( (d_pop_maildrop_parse(d_tests_pop_span("2 320"),
                                &drop) == D_POP_OK)                   &&
          (drop.count == 2u)                                          &&
          (drop.octets == 320u)                                       &&
          (d_pop_scan_listing_parse(
               d_tests_pop_span("4294967295 18446744073709551615 more"),
               &scan) == D_POP_OK)                                    &&
          (scan.number == UINT32_MAX)                                 &&
          (scan.octets == UINT64_MAX)                                 &&
          (d_pop_scan_listing_parse(d_tests_pop_span("0 1"),
                                    &scan) == D_POP_ERROR_MALFORMED)  &&
          (d_pop_scan_listing_parse(d_tests_pop_span("4294967296 1"),
                                    &scan) == D_POP_ERROR_MALFORMED)  &&
          (d_pop_scan_listing_parse(d_tests_pop_span("1"),
                                    &scan) == D_POP_ERROR_MALFORMED) );

    result = D_TESTS_NET_ASSERT(sizes,
                                "d_pop_scan_listing_parse",
                                "a count or a number, and a size",
                                _suite) && result;

    for (size_t i = 0u; i < (sizeof(NUMBERS) / sizeof(NUMBERS[0])); ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     d_pop_parse_decimal(d_tests_pop_span(NUMBERS[i]),
                                         UINT64_MAX,
                                         &value) == D_POP_ERROR_MALFORMED,
                     "d_pop_parse_decimal",
                     NUMBERS[i],
                     _suite) && result;
    }

    // an id of 70 characters, and then of 71
    memset(far,
           '~',
           72u);
    far[0] = '1';
    far[1] = ' ';

    const bool longest = (d_pop_uid_listing_parse(d_tests_pop_span(far),
                                                  &uid) == D_POP_OK);

    far[72] = '~';

    const bool ids =
        ( (longest)                                                 &&
          (strlen(uid.uid) == D_POP_UID_MAX)                        &&
          (d_pop_uid_listing_parse(d_tests_pop_span(far),
                                   &uid) == D_POP_ERROR_MALFORMED)  &&
          (d_pop_uid_listing_parse(d_tests_pop_span("2 QhdPYR:00WBw1Ph7x7"),
                                   &uid) == D_POP_OK)               &&
          (uid.number == 2u)                                        &&
          (strcmp(uid.uid,
                  "QhdPYR:00WBw1Ph7x7") == 0)                       &&
          (d_pop_uid_listing_parse(d_tests_pop_span("2"),
                                   &uid) == D_POP_ERROR_MALFORMED) );

    result = D_TESTS_NET_ASSERT(ids,
                                "d_pop_uid_listing_parse",
                                "an id of 1 to 70 characters",
                                _suite) && result;
    d_pop_capabilities_init(&caps);

    for (size_t i = 0u; i < (sizeof(LINES) / sizeof(LINES[0])); ++i)
    {
        read = ( (d_pop_capabilities_parse_line(&caps,
                                                d_tests_pop_span(LINES[i])) ==
                      D_POP_OK) &&
                 (read) );
    }

    const bool known =
        ( (read)                                                 &&
          (caps.flags == FLAGS)                                  &&
          (caps.login_delay == 900)                              &&
          (caps.login_delay_per_user != 0)                       &&
          (caps.expire == 60)                                    &&
          (caps.expire_per_user == 0)                            &&
          (strcmp(caps.sasl_mechanisms,
                  "PLAIN SCRAM-SHA-256") == 0)                   &&
          (d_pop_capabilities_has(&caps,
                                  D_POP_CAPABILITY_PIPELINING))  &&
          (!d_pop_capabilities_has(&caps,
                                   D_POP_CAPABILITY_STLS)) );

    result = D_TESTS_NET_ASSERT(known,
                                "d_pop_capabilities_parse_line",
                                "a server's list",
                                _suite) && result;

    return result;
}

/*
d_tests_pop_store
  A sink's function: into the capture, for as long as it has room.
*/
static
size_t
d_tests_pop_store(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_tests_pop_capture* const into = _context;

    if ( (_size > (sizeof(into->data) - into->length)) ||
         (_size == 0u) )
    {
        return 0u;
    }

    memcpy(into->data + into->length,
           _data,
           _size);
    into->length += _size;

    return _size;
}

/*
d_tests_pop_kernel_stuffing
  A body's dots.
  Tests the following:
  - a line that begins with a dot gains one, a bare line feed its carriage
    return, a last line its end; and the terminator closes it
  - the body comes back as it was, and what follows the terminator is left
  - both cut in two at every place
*/
bool
d_tests_pop_kernel_stuffing(
    struct dj_test_suite* _suite
)
{
    static const char    BODY[]    = ".\n..x\r\na.b\n\n.end";
    static const char    WIRE[]    =
        "..\r\n...x\r\na.b\r\n\r\n..end\r\n.\r\n+OK";
    static const char    BACK[]    = ".\r\n..x\r\na.b\r\n\r\n.end\r\n";
    static const size_t  REST      = 3u;
    bool                 stuffed   = true;
    bool                 unstuffed = true;

    for (size_t cut = 0u; cut < sizeof(BODY); ++cut)
    {
        struct dj_tests_pop_capture out     = { .length = 0u };
        const struct dj_pack_sink   sink    = { d_tests_pop_store, &out };
        struct dj_pop_body_encoder  encoder;  // filled before it is read

        d_pop_body_encoder_init(&encoder);
        stuffed = ( (stuffed)                                     &&
                    (d_pop_body_encode(&encoder,
                                       BODY,
                                       cut,
                                       sink) == D_POP_OK)         &&
                    (d_pop_body_encode(&encoder,
                                       BODY + cut,
                                       sizeof(BODY) - 1u - cut,
                                       sink) == D_POP_OK)         &&
                    (d_pop_body_encode_finish(&encoder,
                                              sink) == D_POP_OK)  &&
                    (out.length == sizeof(WIRE) - 1u - REST)      &&
                    (memcmp(out.data,
                            WIRE,
                            out.length) == 0) );
    }

    for (size_t cut = 0u; cut < sizeof(WIRE); ++cut)
    {
        struct dj_tests_pop_capture out     = { .length = 0u };
        const struct dj_pack_sink   sink    = { d_tests_pop_store, &out };
        struct dj_pop_body_decoder  decoder;  // filled before it is read
        size_t                      first   = 0u;
        size_t                      second  = 0u;

        d_pop_body_decoder_init(&decoder);
        unstuffed = ( (unstuffed)                                   &&
                      (d_pop_body_decode(&decoder,
                                         WIRE,
                                         cut,
                                         sink,
                                         &first) == D_POP_OK)       &&
                      (d_pop_body_decode(&decoder,
                                         WIRE + first,
                                         sizeof(WIRE) - 1u - first,
                                         sink,
                                         &second) == D_POP_OK)      &&
                      (d_pop_body_decoder_is_done(&decoder))        &&
                      (first + second == sizeof(WIRE) - 1u - REST)  &&
                      (out.length == sizeof(BACK) - 1u)             &&
                      (decoder.octets == out.length)                &&
                      (memcmp(out.data,
                              BACK,
                              out.length) == 0) );
    }

    const bool result = D_TESTS_NET_ASSERT(stuffed,
                                           "d_pop_body_encode",
                                           "stuffed, cut at every place",
                                           _suite);

    return ( (D_TESTS_NET_ASSERT(unstuffed,
                                 "d_pop_body_decode",
                                 "and back, up to the terminator",
                                 _suite)) &&
             (result) );
}

/*
d_tests_pop_kernel_apop
  APOP's digest.
  Tests the following:
  - RFC 1939's own example: the timestamp out of the greeting, the digest of it
    and the secret, and that it verifies, in either case
  - another secret, or a digest cut short, does not; a greeting without a
    timestamp has none
*/
bool
d_tests_pop_kernel_apop(
    struct dj_test_suite* _suite
)
{
    static const char STAMP[]  = "<1896.697170952@dbc.mtview.ca.us>";
    static const char DIGEST[] = "c4c9334bac560ecc979e58001b3e22fb";
    char                made[D_POP_APOP_DIGEST_LENGTH + 1] = { 0 };
    struct dj_pack_text stamp                              = { NULL, 0u };

    const bool found    =
        ( (d_pop_apop_timestamp(
               d_tests_pop_span("+OK POP3 server ready "
                                "<1896.697170952@dbc.mtview.ca.us>"),
               &stamp) == D_POP_OK)     &&
          (d_tests_pop_span_is(stamp,
                               STAMP))  &&
          (d_pop_apop_timestamp(d_tests_pop_span("+OK ready <now>"),
                                &stamp) != D_POP_OK) );
    const bool digested =
        ( (d_pop_apop_digest(d_tests_pop_span(STAMP),
                             d_tests_pop_span("tanstaaf"),
                             made) == D_POP_OK) &&
          (strcmp(made,
                  DIGEST) == 0) );
    const bool verified =
        ( (d_pop_apop_verify(d_tests_pop_span(STAMP),
                             d_tests_pop_span("tanstaaf"),
                             d_tests_pop_span(DIGEST)))   &&
          (!d_pop_apop_verify(d_tests_pop_span(STAMP),
                              d_tests_pop_span("tanstaaF"),
                              d_tests_pop_span(DIGEST)))  &&
          (!d_pop_apop_verify(d_tests_pop_span(STAMP),
                              d_tests_pop_span("tanstaaf"),
                              d_tests_pop_span("c4c9334bac560ecc"))) );
    bool       result   = true;

    result = D_TESTS_NET_ASSERT(found,
                                "d_pop_apop_timestamp",
                                "a greeting's, and none in another",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(digested,
                                "d_pop_apop_digest",
                                "RFC 1939's example",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(verified,
                                "d_pop_apop_verify",
                                "that secret, and no other",
                                _suite) && result;

    return result;
}
