/*******************************************************************************
* djinterp [net]                                                     ftp_tests.c
*
* Exercises `ftp.h`, and the client's connection helpers in its private
* ftp_client_internal.h over a scripted transport.
*   The suite's section, d_tests_ftp, opens module ftp and runs a test per
* scenario. The client is plain here: nothing links TLS. Its connections run
* over ftp_tests_fake.h's scripted transport, or over real sockets on
* 127.0.0.1; FTPS is module ftps's suite.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ftp/ftp_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./ftp_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t
#include <string.h>   // memcmp, memset, strcmp, strlen
#include <time.h>     // clock_gettime, struct timespec
// POSIX
#include <arpa/inet.h>   // htonl
#include <netinet/in.h>  // struct sockaddr_in
#include <sys/socket.h>  // socket, bind, listen, getsockname
#include <unistd.h>      // close
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp.h"  // d_ftp_*
#include "./ftp_tests_fake.h"                                      // the fake
#include "../../../../../../src/djinterp/modules/net/c/ftp/ftp_client_internal.h"  // the client's helpers
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t,
                                                             // uint64_t,
                                                             // UINT64_MAX,
                                                             // uint32_t


// dj_internal_suite
//   variable: the suite d_tests_ftp records into; the tests' checks reach it
// through D_TESTS_FTP_CHECK.
static struct dj_test_suite* dj_internal_suite = NULL;

// dj_internal_failed
//   variable: how many of this file's checks have failed, so its section can
// say whether its tests passed.
static size_t dj_internal_failed = 0u;

/**
 * @brief Counts a check that failed, and gives back whether it held.
 *
 * @param[in] _held  whether the check held.
 * @return `_held`.
 */
static
bool
d_tests_ftp_held(
    bool _held
)
{
    // a failure counts toward the section's result
    if (!_held)
    {
        ++dj_internal_failed;
    }

    return _held;
}

// D_TESTS_FTP_CHECK
//   macro: one check of the open test, recorded with its condition's text,
// file and line.  A macro, so that the text and the line are the caller's.
#define D_TESTS_FTP_CHECK(c)                                                   \
    d_tests_ftp_held(d_test_suite_check(dj_internal_suite,                     \
                                        ((c) ? true : false),                  \
                                        #c,                                    \
                                        __FILE__,                              \
                                        __LINE__))

/**
 * @brief Whether a span holds exactly the literal's characters.
 *
 * @param[in] _span     the span.
 * @param[in] _literal  the literal.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_ftp_span_is(
    struct dj_pack_text _span,
    const char*         _literal
)
{
    const size_t length = strlen(_literal);

    return ( (_span.length == length) &&
             ( (length == 0) ||
               (memcmp(_span.data,
                       _literal,
                       length) == 0) ) );
}

/**
 * @brief Whether a buffer holds exactly the literal, terminator and length
 *        agreeing.
 *
 * @param[in] _buffer   the buffer.
 * @param[in] _literal  the literal.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_ftp_buffer_is(
    const struct dj_ftp_buffer* _buffer,
    const char*                 _literal
)
{
    return ((strcmp(_buffer->data,
                    _literal) == 0) &&
            (_buffer->length == strlen(_literal)));
}

/**
 * @brief Empties a buffer for the next formatting call.
 *
 * @param[in,out] _buffer  the buffer; left empty.
 */
static
void
d_tests_ftp_buffer_reset(
    struct dj_ftp_buffer* _buffer
)
{
    _buffer->length  = 0;
    _buffer->data[0] = '\0';

    return;
}

static char                 dj_internal_out[512];
static struct dj_ftp_buffer B;

/**
 * @brief d_ftp_reply_parser_feed, under a short name for the reply tests.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _s     the octets.
 * @param[in]     _n     how many.
 * @param[out]    _used  receives how many were taken.
 * @param[out]    _r     receives the reply, once whole.
 * @return the parser's status.
 */
static
enum dj_ftp_status
feed(
    struct dj_ftp_reply_parser* _p,
    const char*                 _s,
    size_t                      _n,
    size_t*                     _used,
    struct dj_ftp_reply*        _r
)
{
    return d_ftp_reply_parser_feed(_p,
                                   _s,
                                   _n,
                                   _used,
                                   _r);
}

/**
 * @brief Replies: d_ftp_reply_parser_init and d_ftp_reply_parser_feed.
 *
 * Tests the following: - a one-line reply, every byte used - a multi-line
 * reply, its lines joined by newlines, fed whole or a byte at a time - two
 * replies in one feed, taken one at a time - Telnet commands dropped, and IAC
 * IAC kept as one 0xff - a last line ended by a bare LF, and a code with no
 * text - a line within a multi-line reply that starts with another code, kept
 * as text - a reply cut between feeds, pending until its line ends - text past
 * the parser's storage truncated, and the storage terminated - a line without a
 * code failing the parser until it is reset, and a code out of range failing -
 * a parser without storage, which keeps the code alone - a null parser refused
 */
static
void
t_replies(void)
{
    char                       st[256];  // filled before it is read
    struct dj_ftp_reply_parser p       = { 0 };
    struct dj_ftp_reply        r       = { 0 };
    size_t                     used    = 0;
    d_ftp_reply_parser_init(&p,
                            st,
                            sizeof st);
    const char* s1 = "220 Service ready\r\n";
    D_TESTS_FTP_CHECK(feed(&p,
                           s1,
                           strlen(s1),
                           &used,
                           &r) ==
                      D_FTP_STATUS_COMPLETE);
    D_TESTS_FTP_CHECK( (used == strlen(s1))                    &&
                       (r.code == 220)                         &&
                       (r.line_count == 1)                     &&
                       (d_tests_ftp_span_is(r.text,
                                            "Service ready"))  &&
                       (!r.truncated) );
    const char* m = "211-Features:\r\n EPSV\r\n MDTM\r\n211 End\r\n";
    D_TESTS_FTP_CHECK(feed(&p,
                           m,
                           strlen(m),
                           &used,
                           &r) ==
                      D_FTP_STATUS_COMPLETE);
    D_TESTS_FTP_CHECK( (r.code == 211)      &&
                       (r.line_count == 4)  &&
                       (d_tests_ftp_span_is(r.text,
                                            "Features:\n EPSV\n MDTM\nEnd")) );
    enum dj_ftp_status s     = D_FTP_STATUS_PENDING;
    size_t             total = 0;

    // the reply a byte at a time, as a slow peer would send it
    for (size_t i = 0; i < strlen(m); i++)
    {
        s = feed(&p,
                 m + i,
                 1,
                 &used,
                 &r);
        total += used;

        // a verdict ends the feeding; the rest is not the reply's
        if (s != D_FTP_STATUS_PENDING)
        {
            break;
        }
    }

    D_TESTS_FTP_CHECK( (s == D_FTP_STATUS_COMPLETE)  &&
                       (total == strlen(m))          &&
                       (d_tests_ftp_span_is(r.text,
                                            "Features:\n EPSV\n MDTM\nEnd")) );
    const char* two = "150 Opening\r\n226 Done\r\n";
    D_TESTS_FTP_CHECK( (feed(&p,
                             two,
                             strlen(two),
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE)  &&
                       (r.code == 150)                      &&
                       (used == 13) );
    const size_t off = used;
    D_TESTS_FTP_CHECK( (feed(&p,
                             two + off,
                             strlen(two) - off,
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE)  &&
                       (r.code == 226)                      &&
                       (d_tests_ftp_span_is(r.text,
                                            "Done")) );
    const char tel[] = "\xff\xfb\x01"
                       "220 Hi\r\n";
    D_TESTS_FTP_CHECK( (feed(&p,
                             tel,
                             sizeof tel - 1,
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE) &&
                       (d_tests_ftp_span_is(r.text,
                                            "Hi")) );
    const char esc[] = "220 a\xff\xff"
                       "b\r\n";
    D_TESTS_FTP_CHECK( (feed(&p,
                             esc,
                             sizeof esc - 1,
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE) &&
                       (d_tests_ftp_span_is(r.text,
                                            "a\xff" "b")) );
    const char* h = "250-a\r\n250-b\r\n250 c\n";
    D_TESTS_FTP_CHECK( (feed(&p,
                             h,
                             strlen(h),
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE)  &&
                       (d_tests_ftp_span_is(r.text,
                                            "a\nb\nc"))     &&
                       (r.line_count == 3) );
    D_TESTS_FTP_CHECK( (feed(&p,
                             "226\r\n",
                             5,
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE)  &&
                       (r.code == 226)                      &&
                       (r.text.length == 0) );
    const char* o = "211-x\r\n123 y\r\n211 z\r\n";
    D_TESTS_FTP_CHECK( (feed(&p,
                             o,
                             strlen(o),
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE) &&
                       (d_tests_ftp_span_is(r.text,
                                            "x\n123 y\nz")) );
    D_TESTS_FTP_CHECK( (feed(&p,
                             "230 partial",
                             11,
                             &used,
                             &r) == D_FTP_STATUS_PENDING) &&
                       (used == 11) );
    D_TESTS_FTP_CHECK( (feed(&p,
                             "\r\n",
                             2,
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE) &&
                       (d_tests_ftp_span_is(r.text,
                                            "partial")) );
    char                       sm[8];  // filled before it is read
    struct dj_ftp_reply_parser q     = { 0 };
    d_ftp_reply_parser_init(&q,
                            sm,
                            sizeof sm);
    D_TESTS_FTP_CHECK( (feed(&q,
                             "220 0123456789\r\n",
                             16,
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE)  &&
                       (r.truncated)                        &&
                       (d_tests_ftp_span_is(r.text,
                                            "0123456"))     &&
                       (sm[7] == '\0') );
    d_ftp_reply_parser_reset(&p);
    D_TESTS_FTP_CHECK(feed(&p,
                           "hello\r\n",
                           7,
                           &used,
                           &r) ==
                      D_FTP_STATUS_FAILED);
    D_TESTS_FTP_CHECK(feed(&p,
                           "220 ok\r\n",
                           8,
                           &used,
                           &r) ==
                      D_FTP_STATUS_FAILED);
    d_ftp_reply_parser_reset(&p);
    D_TESTS_FTP_CHECK(feed(&p,
                           "220 ok\r\n",
                           8,
                           &used,
                           &r) ==
                      D_FTP_STATUS_COMPLETE);
    D_TESTS_FTP_CHECK(feed(&p,
                           "720 no\r\n",
                           8,
                           &used,
                           &r) ==
                      D_FTP_STATUS_FAILED);
    struct dj_ftp_reply_parser c = { 0 };
    d_ftp_reply_parser_init(&c,
                            NULL,
                            0);
    D_TESTS_FTP_CHECK( (feed(&c,
                             "200 x\r\n",
                             7,
                             &used,
                             &r) == D_FTP_STATUS_COMPLETE)  &&
                       (r.code == 200)                      &&
                       (r.text.length == 0) );
    D_TESTS_FTP_CHECK(d_ftp_reply_parser_feed(NULL,
                                              "x",
                                              1,
                                              &used,
                                              &r) ==
                      D_FTP_STATUS_FAILED);

    return;
}

/**
 * @brief Replies, continued: d_ftp_reply_format, d_ftp_error_from_reply, and a
 *        code's class and category.
 *
 * Tests the following: - a one-line reply, and a multi-line one whose first and
 * last lines carry the code, a line starting with a digit set off by a space -
 * text holding a CRLF and a code, which cannot pass for a reply of its own - a
 * code's standard text when none is given; a code without one, or out of range,
 * refused - a buffer too small, left empty and terminated - codes to errors:
 * 530, 226, 550, 599, 99, 632, 452 and 535 - 150's class and 530's category
 */
static
void
t_replies_2(void)
{
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_reply_format(220,
                                           "Ready",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "220 Ready\r\n")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK(d_ftp_reply_format(211,
                                         "Features:\n EPSV\n2 digits\nEnd",
                                         &B) == D_FTP_OK);
    D_TESTS_FTP_CHECK(d_tests_ftp_buffer_is(
        &B,
        "211-Features:\r\n EPSV\r\n 2 digits\r\n211 End\r\n"));
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_reply_format(550,
                                           "no such file\r\n230 fake",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "550-no such file\r\n"
                                              "550 230 fake\r\n")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK(
        (d_ftp_reply_format(421,
                            NULL,
                            &B) == D_FTP_OK) &&
        (d_tests_ftp_buffer_is(
             &B,
             "421 Service not available, closing control connection.\r\n")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK(d_ftp_reply_format(299,
                                         NULL,
                                         &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);
    D_TESTS_FTP_CHECK(d_ftp_reply_format(99,
                                         "x",
                                         &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);
    char                 t8[8];  // filled before it is read
    struct dj_ftp_buffer tb    = { 0 };
    d_ftp_buffer_init(&tb,
                      t8,
                      sizeof t8);
    D_TESTS_FTP_CHECK( (d_ftp_reply_format(220,
                                           "Ready now",
                                           &tb) ==
                        D_FTP_ERROR_BUFFER_TOO_SMALL)  &&
                       (tb.length == 0)                &&
                       (t8[0] == '\0') );
    D_TESTS_FTP_CHECK( (d_ftp_error_from_reply(530) ==
                        D_FTP_ERROR_LOGIN_DENIED) &&
                       (d_ftp_error_from_reply(226) == D_FTP_OK) );
    D_TESTS_FTP_CHECK( (d_ftp_error_from_reply(550) ==
                        D_FTP_ERROR_FILE_UNAVAILABLE) &&
                       (d_ftp_error_from_reply(599) == D_FTP_ERROR_REJECTED) );
    D_TESTS_FTP_CHECK( (d_ftp_error_from_reply(99) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_error_from_reply(632) ==
                        D_FTP_ERROR_UNSUPPORTED) );
    D_TESTS_FTP_CHECK( (d_ftp_error_from_reply(452) ==
                        D_FTP_ERROR_INSUFFICIENT_STORAGE) &&
                       (d_ftp_error_from_reply(535) == D_FTP_ERROR_SECURITY) );
    D_TESTS_FTP_CHECK( (d_ftp_reply_class_of(150) ==
                        D_FTP_REPLY_CLASS_PRELIMINARY) &&
                       (d_ftp_reply_category_of(530) ==
                        D_FTP_REPLY_CATEGORY_AUTHENTICATION) );

    return;
}

/**
 * @brief Replies, continued: which codes are valid, their standard texts, and
 *        the errors' strings.
 *
 * Tests the following: - 553 valid; 599, 700 and 99 not - a standard text for
 * 227, and none for 299 - a string for every error
 */
static
void
t_replies_3(void)
{
    D_TESTS_FTP_CHECK( (d_ftp_reply_is_valid(553))   &&
                       (!d_ftp_reply_is_valid(599))  &&
                       (!d_ftp_reply_is_valid(700))  &&
                       (!d_ftp_reply_is_valid(99)) );
    D_TESTS_FTP_CHECK( (d_ftp_reply_text(227) != NULL) &&
                       (d_ftp_reply_text(299) == NULL) );

    // every error, the last included, has a phrase
    for (int e = 0; e <= (int)D_FTP_ERROR_UNKNOWN; e++)
    {
        D_TESTS_FTP_CHECK(d_ftp_error_string((enum dj_ftp_error)e)[0] != '\0');
    }

    return;
}

/**
 * @brief Commands: d_ftp_command_format and d_ftp_command_format_raw.
 *
 * Tests the following: - a command with an argument, without one, and with an
 * empty one - an argument holding CRLF refused, the buffer left empty, and an
 * unknown command refused - a raw verb, and a verb that does not start with a
 * letter refused
 */
static
void
t_commands(void)
{
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_command_format(D_FTP_COMMAND_RETR,
                                             "file.txt",
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "RETR file.txt\r\n")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_command_format(D_FTP_COMMAND_PASV,
                                             NULL,
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "PASV\r\n")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_command_format(D_FTP_COMMAND_PASS,
                                             "",
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "PASS \r\n")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_command_format(D_FTP_COMMAND_RETR,
                                             "a\r\nDELE b",
                                             &B) ==
                        D_FTP_ERROR_INVALID_ARGUMENT) &&
                       (B.length == 0) );
    D_TESTS_FTP_CHECK(d_ftp_command_format(D_FTP_COMMAND_UNKNOWN,
                                           NULL,
                                           &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_command_format_raw("XSHA256",
                                                 "f",
                                                 &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "XSHA256 f\r\n")) );
    D_TESTS_FTP_CHECK(d_ftp_command_format_raw("1BAD",
                                               NULL,
                                               &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);

    return;
}

/**
 * @brief Commands, continued: parsing a command line, and the command table.
 *
 * Tests the following: - a lower-case verb with an argument holding spaces, a
 * verb alone, and an unknown verb kept as written - an empty line, and a verb
 * broken by a tab, MALFORMED - Telnet's IP and DM stripped from a line - lookup
 * in any case; CDUP taking no argument; LIST using a data connection, and MLST
 * not - every command's name, and none for an unknown value
 */
static
void
t_commands_2(void)
{
    struct dj_ftp_command_line cl = { 0 };
    const char*               l1 = "retr file name.txt\r\n";

    D_TESTS_FTP_CHECK( (d_ftp_command_parse(l1,
                                            strlen(l1),
                                            &cl) == D_FTP_OK)  &&
                       (cl.command == D_FTP_COMMAND_RETR)      &&
                       (cl.has_argument)                       &&
                       (d_tests_ftp_span_is(cl.argument,
                                            "file name.txt"))  &&
                       (d_tests_ftp_span_is(cl.verb,
                                            "retr")) );
    D_TESTS_FTP_CHECK( (d_ftp_command_parse("NOOP",
                                            4,
                                            &cl) == D_FTP_OK)  &&
                       (cl.command == D_FTP_COMMAND_NOOP)      &&
                       (!cl.has_argument) );
    D_TESTS_FTP_CHECK( (d_ftp_command_parse("FOO bar",
                                            7,
                                            &cl) == D_FTP_OK)  &&
                       (cl.command == D_FTP_COMMAND_UNKNOWN)   &&
                       (d_tests_ftp_span_is(cl.verb,
                                            "FOO")) );
    D_TESTS_FTP_CHECK( (d_ftp_command_parse("",
                                            0,
                                            &cl) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_command_parse("RE\tTR x",
                                            7,
                                            &cl) == D_FTP_ERROR_MALFORMED) );
    char ln[] = "\xff\xf4\xff\xf2"
                "ABOR\r\n";
    D_TESTS_FTP_CHECK( (d_ftp_telnet_strip(ln,
                                           strlen(ln)) == 6) &&
                       (memcmp(ln,
                               "ABOR\r\n",
                               6) == 0) );
    D_TESTS_FTP_CHECK( (d_ftp_command_lookup("mlsd",
                                             4) == D_FTP_COMMAND_MLSD) &&
                       (d_ftp_command_policy(D_FTP_COMMAND_CDUP) ==
                        D_FTP_ARGUMENT_NONE) );
    D_TESTS_FTP_CHECK( (d_ftp_command_uses_data(D_FTP_COMMAND_LIST)) &&
                       (!d_ftp_command_uses_data(D_FTP_COMMAND_MLST)) );
    D_TESTS_FTP_CHECK( (strcmp(d_ftp_command_name(D_FTP_COMMAND_RETR),
                               "RETR") == 0) &&
                       (d_ftp_command_name((enum dj_ftp_command)999) == NULL) );

    // every command but NONE has a name
    for (int i = 1; i < (int)D_FTP_COMMAND_COUNT; i++)
    {
        D_TESTS_FTP_CHECK(d_ftp_command_name((enum dj_ftp_command)i) != NULL);
    }

    d_tests_ftp_buffer_reset(&B);

    return;
}

/**
 * @brief Commands, continued: TYPE, and the codes of STRU, MODE and PROT.
 *
 * Tests the following: - TYPE written as A, A N and L 8, and a local type
 * without a byte size refused - TYPE read in any case: A N, I and L 36; an
 * unknown type UNSUPPORTED, an unknown format MALFORMED - STRU R, MODE Z and
 * PROT P from their codes in lower case, and an unknown PROT refused
 */
static
void
t_commands_3(void)
{
    struct dj_ftp_type t = { D_FTP_TYPE_ASCII, D_FTP_FORMAT_NONE, 8 };

    D_TESTS_FTP_CHECK( (d_ftp_type_format(&t,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "A")) );
    t.format = D_FTP_FORMAT_NON_PRINT;
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_type_format(&t,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "A N")) );
    t.data_type = D_FTP_TYPE_LOCAL;
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_type_format(&t,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "L 8")) );
    t.byte_size = 0;
    D_TESTS_FTP_CHECK(d_ftp_type_format(&t,
                                        &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);
    D_TESTS_FTP_CHECK( (d_ftp_type_parse("a n",
                                         3,
                                         &t) == D_FTP_OK)  &&
                       (t.data_type == D_FTP_TYPE_ASCII)   &&
                       (t.format == D_FTP_FORMAT_NON_PRINT) );
    D_TESTS_FTP_CHECK( (d_ftp_type_parse("I",
                                         1,
                                         &t) == D_FTP_OK) &&
                       (t.data_type == D_FTP_TYPE_IMAGE) );
    D_TESTS_FTP_CHECK( (d_ftp_type_parse("L 36",
                                         4,
                                         &t) == D_FTP_OK)  &&
                       (t.data_type == D_FTP_TYPE_LOCAL)   &&
                       (t.byte_size == 36) );
    D_TESTS_FTP_CHECK( (d_ftp_type_parse("X",
                                         1,
                                         &t) == D_FTP_ERROR_UNSUPPORTED) &&
                       (d_ftp_type_parse("A Q",
                                         3,
                                         &t) == D_FTP_ERROR_MALFORMED) );
    enum dj_ftp_structure     so = D_FTP_STRUCTURE_FILE;
    enum dj_ftp_transfer_mode mo = D_FTP_MODE_STREAM;
    enum dj_ftp_protection    pr = D_FTP_PROTECTION_CLEAR;
    D_TESTS_FTP_CHECK( (d_ftp_structure_from_code('r',
                                                  &so)) &&
                       (so == D_FTP_STRUCTURE_RECORD) );
    D_TESTS_FTP_CHECK( (d_ftp_mode_from_code('z',
                                             &mo)) &&
                       (mo == D_FTP_MODE_DEFLATE) );
    D_TESTS_FTP_CHECK( (d_ftp_protection_from_code('p',
                                                   &pr))  &&
                       (pr == D_FTP_PROTECTION_PRIVATE)   &&
                       (!d_ftp_protection_from_code('x',
                                                    &pr)) );

    return;
}

/**
 * @brief Endpoints: d_ftp_parse_pasv, d_ftp_parse_epsv, d_ftp_parse_port and
 *        d_ftp_parse_eprt.
 *
 * Tests the following: - PASV's six numbers in parentheses, without them, and
 * after an equals sign; a number past 255 refused - EPSV's port with the usual
 * delimiter and with another; port 0, or no closing delimiter, refused - PORT's
 * six numbers, and seven refused - EPRT for IPv4 and IPv6; an unknown family
 * PROTOCOL_UNSUPPORTED, a short address or an extra field MALFORMED
 */
static
void
t_endpoints(void)
{
    struct dj_ftp_endpoint ep = { 0 };
    const char*           p1 = "Entering Passive Mode (192,168,1,2,19,137).";
    D_TESTS_FTP_CHECK( (d_ftp_parse_pasv(p1,
                                         strlen(p1),
                                         &ep) == D_FTP_OK)  &&
                       (ep.family == D_FTP_FAMILY_IPV4)     &&
                       (strcmp(ep.address,
                               "192.168.1.2") == 0)         &&
                       (ep.port == 5001) );
    const char* p2 = "Entering Passive Mode 10,0,0,1,4,1";
    D_TESTS_FTP_CHECK( (d_ftp_parse_pasv(p2,
                                         strlen(p2),
                                         &ep) == D_FTP_OK)  &&
                       (strcmp(ep.address,
                               "10.0.0.1") == 0)            &&
                       (ep.port == 1025) );
    const char* p3 = "v2 mode =127,0,0,1,0,21";
    D_TESTS_FTP_CHECK( (d_ftp_parse_pasv(p3,
                                         strlen(p3),
                                         &ep) == D_FTP_OK)  &&
                       (strcmp(ep.address,
                               "127.0.0.1") == 0)           &&
                       (ep.port == 21) );
    D_TESTS_FTP_CHECK(d_ftp_parse_pasv("(300,1,1,1,1,1)",
                                       15,
                                       &ep) ==
                      D_FTP_ERROR_MALFORMED);
    const char* e1 = "Entering Extended Passive Mode (|||6446|)";
    D_TESTS_FTP_CHECK( (d_ftp_parse_epsv(e1,
                                         strlen(e1),
                                         &ep) == D_FTP_OK)  &&
                       (ep.port == 6446)                    &&
                       (ep.family == D_FTP_FAMILY_NONE) );
    D_TESTS_FTP_CHECK( (d_ftp_parse_epsv("(!!!80!)",
                                         8,
                                         &ep) == D_FTP_OK) &&
                       (ep.port == 80) );
    D_TESTS_FTP_CHECK( (d_ftp_parse_epsv("(|||0|)",
                                         7,
                                         &ep) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_parse_epsv("(|||80",
                                         6,
                                         &ep) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK( (d_ftp_parse_port("132,235,1,2,24,131",
                                         18,
                                         &ep) == D_FTP_OK)  &&
                       (strcmp(ep.address,
                               "132.235.1.2") == 0)         &&
                       (ep.port == 6275) );
    D_TESTS_FTP_CHECK(d_ftp_parse_port("1,2,3,4,5,6,7",
                                       13,
                                       &ep) ==
                      D_FTP_ERROR_MALFORMED);
    const char* x1 = "|1|132.235.1.2|6275|";
    const char* x2 = "|2|1080::8:800:200C:417A|5282|";
    D_TESTS_FTP_CHECK( (d_ftp_parse_eprt(x1,
                                         strlen(x1),
                                         &ep) == D_FTP_OK)  &&
                       (ep.family == D_FTP_FAMILY_IPV4)     &&
                       (ep.port == 6275) );
    D_TESTS_FTP_CHECK( (d_ftp_parse_eprt(x2,
                                         strlen(x2),
                                         &ep) == D_FTP_OK)  &&
                       (ep.family == D_FTP_FAMILY_IPV6)     &&
                       (strcmp(ep.address,
                               "1080::8:800:200C:417A") == 0) );
    D_TESTS_FTP_CHECK(d_ftp_parse_eprt("|3|x|1|",
                                       7,
                                       &ep) ==
                      D_FTP_ERROR_PROTOCOL_UNSUPPORTED);
    D_TESTS_FTP_CHECK( (d_ftp_parse_eprt("|1|1.2.3|5|",
                                         11,
                                         &ep) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_parse_eprt("|1|1.2.3.4|5|6|",
                                         15,
                                         &ep) == D_FTP_ERROR_MALFORMED) );

    return;
}

/**
 * @brief Endpoints, continued: d_ftp_format_port, d_ftp_format_pasv,
 *        d_ftp_format_eprt and d_ftp_format_epsv.
 *
 * Tests the following: - an IPv4 endpoint as PORT, PASV and EPRT, and its port
 * as EPSV - an IPv6 endpoint as EPRT, and refused as PORT - an address that is
 * not one refused
 */
static
void
t_endpoints_2(void)
{
    struct dj_ftp_endpoint ep = { 0 };

    memset(&ep,
           0,
           sizeof ep);
    ep.family = D_FTP_FAMILY_IPV4;
    strcpy(ep.address,
           "192.168.1.2");
    ep.port = 5001;
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_format_port(&ep,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "192,168,1,2,19,137")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_format_pasv(&ep,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(
                            &B,
                            "Entering Passive Mode (192,168,1,2,19,137).")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_format_eprt(&ep,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "|1|192.168.1.2|5001|")) );
    struct dj_ftp_endpoint e6 = { 0 };
    memset(&e6,
           0,
           sizeof e6);
    e6.family = D_FTP_FAMILY_IPV6;
    strcpy(e6.address,
           "::1");
    e6.port = 21;
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_format_eprt(&e6,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "|2|::1|21|")) );
    D_TESTS_FTP_CHECK(d_ftp_format_port(&e6,
                                        &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);
    ep.port = 6446;
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_format_epsv(&ep,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "Entering Extended Passive Mode (|||6446|)")) );
    struct dj_ftp_endpoint bad = { 0 };
    memset(&bad,
           'x',
           sizeof bad);
    bad.family = D_FTP_FAMILY_IPV4;
    bad.port   = 1;
    D_TESTS_FTP_CHECK(d_ftp_format_port(&bad,
                                        &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);

    return;
}

/**
 * @brief Paths and times: d_ftp_pathname_quote, d_ftp_pathname_unquote and
 *        d_ftp_path_resolve.
 *
 * Tests the following: - a pathname quoted, its quote doubled; unquoted from a
 * reply's text, with and without a doubled quote - text without quotes, or with
 * one unclosed, refused, the buffer left empty - resolving .., . and repeated
 * slashes, an absolute path, .. at the root, and no current directory
 */
static
void
t_paths_time(void)
{
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_pathname_quote("/a\"b",
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "\"/a\"\"b\"")) );
    const char* q1 = "\"/usr/dm\" created";
    const char* q2 = "\"/a\"\"b\" is current";
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_pathname_unquote(q1,
                                               strlen(q1),
                                               &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/usr/dm")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_pathname_unquote(q2,
                                               strlen(q2),
                                               &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/a\"b")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_pathname_unquote("no quotes",
                                               9,
                                               &B) == D_FTP_ERROR_MALFORMED)  &&
                       (d_ftp_pathname_unquote("\"open",
                                               5,
                                               &B) == D_FTP_ERROR_MALFORMED)  &&
                       (B.length == 0) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_path_resolve("/home/user",
                                           "../etc/./passwd",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/home/etc/passwd")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_path_resolve("/a",
                                           "/b//c/",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/b/c")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_path_resolve("/",
                                           "../../..",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_path_resolve(NULL,
                                           "x",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/x")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_path_resolve("/a/b",
                                           "..",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/a")) );
    d_tests_ftp_buffer_reset(&B);

    return;
}

/**
 * @brief Paths and times, continued: d_ftp_path_resolve.
 *
 * Tests the following: - a path that climbs past the root stops at it - a path
 * holding a line break refused
 */
static
void
t_paths_time_2(void)
{
    D_TESTS_FTP_CHECK( (d_ftp_path_resolve("/a",
                                           "../../../etc/passwd",
                                           &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/etc/passwd")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK(d_ftp_path_resolve("/a",
                                         "x\ny",
                                         &B) ==
                      D_FTP_ERROR_INVALID_ARGUMENT);

    return;
}

/**
 * @brief Paths and times, continued: MDTM's times, and Unix seconds.
 *
 * Tests the following: - a time read whole, and with a fraction amid spaces -
 * the 30th of February, a digit short, and a bare point refused - a time
 * written with and without its milliseconds - times to Unix seconds and back:
 * the epoch, 1 March 2000, the second before the epoch, and second
 * 1,000,000,000
 */
static
void
t_paths_time_3(void)
{
    struct dj_ftp_time tm = { 0 };

    D_TESTS_FTP_CHECK( (d_ftp_time_parse("20260925123456",
                                         14,
                                         &tm) == D_FTP_OK)  &&
                       (tm.year == 2026)                    &&
                       (tm.month == 9)                      &&
                       (tm.day == 25)                       &&
                       (tm.hour == 12)                      &&
                       (tm.minute == 34)                    &&
                       (tm.second == 56) );
    D_TESTS_FTP_CHECK( (d_ftp_time_parse(" 20260925123456.5 ",
                                         18,
                                         &tm) == D_FTP_OK) &&
                       (tm.millisecond == 500) );
    D_TESTS_FTP_CHECK( (d_ftp_time_parse("20260230000000",
                                         14,
                                         &tm) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_time_parse("2026092512345",
                                         13,
                                         &tm) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK(d_ftp_time_parse("20260925123456.",
                                       15,
                                       &tm) ==
                      D_FTP_ERROR_MALFORMED);
    d_ftp_time_parse("20260925123456.5",
                     16,
                     &tm);
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_time_format(&tm,
                                          true,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "20260925123456.500")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_time_format(&tm,
                                          false,
                                          &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "20260925123456")) );
    struct dj_ftp_time ep0 = { 1970, 1, 1, 0, 0, 0, 0 },
                      y2k = { 2000, 3, 1, 0, 0, 0, 0 };
    int64_t            sec = 7;
    D_TESTS_FTP_CHECK( (d_ftp_time_to_unix(&ep0,
                                           &sec) == D_FTP_OK) &&
                       (sec == 0) );
    D_TESTS_FTP_CHECK( (d_ftp_time_to_unix(&y2k,
                                           &sec) == D_FTP_OK) &&
                       (sec == 951868800) );
    D_TESTS_FTP_CHECK( (d_ftp_time_from_unix(951868800,
                                             &tm) == D_FTP_OK)  &&
                       (tm.year == 2000)                        &&
                       (tm.month == 3)                          &&
                       (tm.day == 1) );
    D_TESTS_FTP_CHECK( (d_ftp_time_from_unix(-1,
                                             &tm) == D_FTP_OK)  &&
                       (tm.year == 1969)                        &&
                       (tm.month == 12)                         &&
                       (tm.day == 31)                           &&
                       (tm.hour == 23)                          &&
                       (tm.minute == 59)                        &&
                       (tm.second == 59) );
    D_TESTS_FTP_CHECK( (d_ftp_time_from_unix(1000000000,
                                             &tm) == D_FTP_OK)  &&
                       (tm.year == 2001)                        &&
                       (tm.month == 9)                          &&
                       (tm.day == 9)                            &&
                       (tm.hour == 1)                           &&
                       (tm.minute == 46)                        &&
                       (tm.second == 40) );

    return;
}

/**
 * @brief Paths and times, continued: the round trip through Unix seconds, SIZE,
 *        and FEAT.
 *
 * Tests the following: - every 7,777,777th second within 5,000,000,000 of the
 * epoch, either side, survives the round trip - SIZE amid spaces, and at
 * UINT64_MAX; one more, or a stray letter, refused - FEAT's features as flags,
 * with MLST's facts and LANG's languages kept
 */
static
void
t_paths_time_4(void)
{
    // times either side of 1970, decades apart, there and back
    for (int64_t s = -5000000000LL; s < 5000000000LL; s += 7777777)
    {
        struct dj_ftp_time a  = { 0 };
        int64_t            b2 = 0;
        d_ftp_time_from_unix(s,
                             &a);
        d_ftp_time_to_unix(&a,
                           &b2);
        if (b2 != s)
        {
            D_TESTS_FTP_CHECK(b2 == s);
            break;
        }
    }

    uint64_t sz = 0;
    D_TESTS_FTP_CHECK( (d_ftp_parse_size("  12345 ",
                                         8,
                                         &sz) == D_FTP_OK) &&
                       (sz == 12345) );
    D_TESTS_FTP_CHECK( (d_ftp_parse_size("18446744073709551615",
                                         20,
                                         &sz) == D_FTP_OK) &&
                       (sz == UINT64_MAX) );
    D_TESTS_FTP_CHECK( (d_ftp_parse_size("18446744073709551616",
                                         20,
                                         &sz) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_parse_size("12a",
                                         3,
                                         &sz) == D_FTP_ERROR_MALFORMED) );
    const char* feat =
        "Features:\n EPSV\n MDTM\n MLST type*;size*;modify*;\n REST STREAM\n "
        "AUTH TLS;SSL\n UTF8\n LANG EN*\n MODE Z\nEnd";
    struct dj_ftp_features f = { 0 };
    D_TESTS_FTP_CHECK(d_ftp_features_parse(feat,
                                           strlen(feat),
                                           &f) == D_FTP_OK);
    const uint32_t want = D_FTP_FEATURE_EPSV        |
                          D_FTP_FEATURE_MDTM        |
                          D_FTP_FEATURE_MLST        |
                          D_FTP_FEATURE_REST_STREAM |
                          D_FTP_FEATURE_AUTH_TLS    |
                          D_FTP_FEATURE_AUTH_SSL    |
                          D_FTP_FEATURE_UTF8        |
                          D_FTP_FEATURE_LANG        |
                          D_FTP_FEATURE_MODE_Z;
    D_TESTS_FTP_CHECK( (f.flags == want)                              &&
                       (d_tests_ftp_span_is(f.mlst_facts,
                                            "type*;size*;modify*;"))  &&
                       (d_tests_ftp_span_is(f.languages,
                                            "EN*")) );

    return;
}

/**
 * @brief d_ftp_listing_parse of a C string, under a short name for the listing
 *        tests.
 *
 * @param[in]  _l    the line.
 * @param[in]  _fm   the listing's format.
 * @param[in]  _now  the time a listing's dates are read against.
 * @param[out] _e    receives the entry.
 * @return the parser's result.
 */
static
enum dj_ftp_line_result
P(
    const char*                _l,
    enum dj_ftp_listing_format _fm,
    const struct dj_ftp_time*  _now,
    struct dj_ftp_entry*       _e
)
{
    return d_ftp_listing_parse(_l,
                               strlen(_l),
                               _fm,
                               _now,
                               _e);
}

/**
 * @brief Listings: d_ftp_listing_parse, through P.
 *
 * Tests the following: - a Unix line: type, mode, size, owner, group, a name
 * with a space, and a time whose year comes from now - without now, the time
 * left unknown - a directory with a year; a date without one put in the past
 * year when it lies ahead of now, but not within a day - a symlink and its
 * target, a device without a size, an owner without a group, an ISO date,
 * setuid and sticky bits, and a trailing space kept - total lines and empty
 * ones skipped, and the 30th of February MALFORMED - DOS lines: a directory, a
 * size with a comma, a two-digit year, midnight, and an hour past 12 refused -
 * MLSD lines: a file in UTC with its facts, a directory, the current directory,
 * and a Unix symlink with its mode - an unknown line refused under AUTO, and
 * taken whole under NAMES
 */
static
void
t_listings(void)
{
    struct dj_ftp_time  now = { 2026, 9, 26, 12, 0, 0, 0 };
    struct dj_ftp_entry e   = { 0 };
    const char*         L1  =
        "-rw-r--r--    1 owner    group        1234 Sep 25 12:34 my file.txt";
    D_TESTS_FTP_CHECK( (P(L1,
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)   &&
                       (e.type == D_FTP_ENTRY_FILE)  &&
                       (e.size == 1234)              &&
                       (e.mode == 0644) );
    D_TESTS_FTP_CHECK( (d_tests_ftp_span_is(e.owner,
                                            "owner"))  &&
                       (d_tests_ftp_span_is(e.group,
                                            "group"))  &&
                       (d_tests_ftp_span_is(e.name,
                                            "my file.txt")) );
    D_TESTS_FTP_CHECK( (e.modified.year == 2026)  &&
                       (e.modified.month == 9)    &&
                       (e.modified.day == 25)     &&
                       (e.modified.hour == 12)    &&
                       (e.modified.minute == 34) );
    D_TESTS_FTP_CHECK( ((e.known & (D_FTP_ENTRY_KNOWN_MODIFIED |
                                    D_FTP_ENTRY_KNOWN_TIME     |
                                    D_FTP_ENTRY_KNOWN_SIZE)) ==
                        (D_FTP_ENTRY_KNOWN_MODIFIED |
                         D_FTP_ENTRY_KNOWN_TIME     |
                         D_FTP_ENTRY_KNOWN_SIZE)) &&
                       (!(e.known & D_FTP_ENTRY_KNOWN_UTC)) );
    D_TESTS_FTP_CHECK( (P(L1,
                          D_FTP_LISTING_UNIX,
                          NULL,
                          &e) == D_FTP_LINE_ENTRY)                &&
                       (!(e.known & D_FTP_ENTRY_KNOWN_MODIFIED))  &&
                       (d_tests_ftp_span_is(e.name,
                                            "my file.txt")) );
    D_TESTS_FTP_CHECK( (P("drwxr-xr-x 2 root root 4096 Jan  5  2024 dir",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)        &&
                       (e.type == D_FTP_ENTRY_DIRECTORY)  &&
                       (e.modified.year == 2024)          &&
                       (e.modified.day == 5)              &&
                       (e.mode == 0755)                   &&
                       (!(e.known & D_FTP_ENTRY_KNOWN_TIME)) );
    D_TESTS_FTP_CHECK( (P("-rw-r--r-- 1 a b 1 Dec 31 23:59 f",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY) &&
                       (e.modified.year == 2025) );
    D_TESTS_FTP_CHECK( (P("-rw-r--r-- 1 a b 1 Sep 27 23:59 f",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY) &&
                       (e.modified.year == 2026) );
    D_TESTS_FTP_CHECK( (P("lrwxrwxrwx 1 root root 7 Jan 1 2020 bin -> usr/bin",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)      &&
                       (e.type == D_FTP_ENTRY_SYMLINK)  &&
                       (d_tests_ftp_span_is(e.name,
                                            "bin"))     &&
                       (d_tests_ftp_span_is(e.link_target,
                                            "usr/bin")) );
    D_TESTS_FTP_CHECK( (P("crw-rw-rw- 1 root root 1, 3 Jan 1 2020 null",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)            &&
                       (e.type == D_FTP_ENTRY_OTHER)          &&
                       (!(e.known & D_FTP_ENTRY_KNOWN_SIZE))  &&
                       (d_tests_ftp_span_is(e.owner,
                                            "root"))          &&
                       (d_tests_ftp_span_is(e.group,
                                            "root")) );
    D_TESTS_FTP_CHECK( (P("-rw-r--r-- 1 ftp 42 Mar 3 2021 x",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)             &&
                       (d_tests_ftp_span_is(e.owner,
                                            "ftp"))            &&
                       (!(e.known & D_FTP_ENTRY_KNOWN_GROUP))  &&
                       (e.size == 42) );
    D_TESTS_FTP_CHECK( (P("-rw-r--r-- 1 u g 10 2026-09-25 12:34 iso.txt",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)  &&
                       (e.modified.year == 2026)    &&
                       (e.modified.minute == 34)    &&
                       (d_tests_ftp_span_is(e.name,
                                            "iso.txt")) );
    D_TESTS_FTP_CHECK( (P("-rwsr-xr-x 1 root root 10 Jan 1 2020 su",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY) &&
                       (e.mode == 04755) );
    D_TESTS_FTP_CHECK( (P("drwxrwxrwt+ 1 root root 10 Jan 1 2020 tmp",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY) &&
                       (e.mode == 01777) );
    D_TESTS_FTP_CHECK( (P("-rw-r--r-- 1 u g 1 Jan 1 2020 sp \r\n",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY) &&
                       (d_tests_ftp_span_is(e.name,
                                            "sp ")) );
    D_TESTS_FTP_CHECK( (P("total 48",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_SKIP) &&
                       (P("\r\n",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_SKIP) );
    D_TESTS_FTP_CHECK(P("-rw-r--r-- 1 u g 1 Feb 30 2020 bad",
                        D_FTP_LISTING_AUTO,
                        &now,
                        &e) ==
                      D_FTP_LINE_MALFORMED);
    D_TESTS_FTP_CHECK( (P("09-25-26  12:34PM       <DIR>          My Dir",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)        &&
                       (e.type == D_FTP_ENTRY_DIRECTORY)  &&
                       (e.modified.year == 2026)          &&
                       (e.modified.hour == 12)            &&
                       (d_tests_ftp_span_is(e.name,
                                            "My Dir")) );
    D_TESTS_FTP_CHECK( (P("09-25-2026  01:05AM              1,234 file.txt",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)   &&
                       (e.type == D_FTP_ENTRY_FILE)  &&
                       (e.size == 1234)              &&
                       (e.modified.hour == 1) );
    D_TESTS_FTP_CHECK( (P("12-01-99  12:00AM   5 old.txt",
                          D_FTP_LISTING_AUTO,
                          &now,
                          &e) == D_FTP_LINE_ENTRY)  &&
                       (e.modified.year == 1999)    &&
                       (e.modified.hour == 0) );
    D_TESTS_FTP_CHECK(P("09-25-26  13:34PM   5 x",
                        D_FTP_LISTING_DOS,
                        &now,
                        &e) ==
                      D_FTP_LINE_MALFORMED);
    D_TESTS_FTP_CHECK( (P("type=file;size=1024;modify=20260925123456;"
                          "perm=adfrw;unique=U1; report.pdf",
                          D_FTP_LISTING_AUTO,
                          NULL,
                          &e) == D_FTP_LINE_ENTRY)        &&
                       (e.type == D_FTP_ENTRY_FILE)       &&
                       (e.size == 1024)                   &&
                       (e.known & D_FTP_ENTRY_KNOWN_UTC)  &&
                       (d_tests_ftp_span_is(e.permissions,
                                            "adfrw"))     &&
                       (d_tests_ftp_span_is(e.unique,
                                            "U1"))        &&
                       (d_tests_ftp_span_is(e.name,
                                            "report.pdf")) );
    D_TESTS_FTP_CHECK( (P(" type=dir;modify=20260101000000; /pub",
                          D_FTP_LISTING_AUTO,
                          NULL,
                          &e) == D_FTP_LINE_ENTRY)        &&
                       (e.type == D_FTP_ENTRY_DIRECTORY)  &&
                       (d_tests_ftp_span_is(e.name,
                                            "/pub")) );
    D_TESTS_FTP_CHECK( (P("type=cdir; .",
                          D_FTP_LISTING_MLSX,
                          NULL,
                          &e) == D_FTP_LINE_ENTRY)                &&
                       (e.type == D_FTP_ENTRY_CURRENT_DIRECTORY)  &&
                       (d_tests_ftp_span_is(e.name,
                                            ".")) );
    D_TESTS_FTP_CHECK( (P("type=OS.unix=slink:/target;UNIX.mode=0777; link",
                          D_FTP_LISTING_AUTO,
                          NULL,
                          &e) == D_FTP_LINE_ENTRY)       &&
                       (e.type == D_FTP_ENTRY_SYMLINK)   &&
                       (d_tests_ftp_span_is(e.link_target,
                                            "/target"))  &&
                       (e.mode == 0777)                  &&
                       (d_tests_ftp_span_is(e.name,
                                            "link")) );
    D_TESTS_FTP_CHECK( (d_ftp_listing_detect("random",
                                             6) == D_FTP_LISTING_AUTO) &&
                       (P("random",
                          D_FTP_LISTING_AUTO,
                          NULL,
                          &e) == D_FTP_LINE_MALFORMED) );
    D_TESTS_FTP_CHECK( (P("random name",
                          D_FTP_LISTING_NAMES,
                          NULL,
                          &e) == D_FTP_LINE_ENTRY) &&
                       (d_tests_ftp_span_is(e.name,
                                            "random name")) );

    return;
}

/**
 * @brief URLs and ASCII: d_ftp_url_parse and d_ftp_url_port.
 *
 * Tests the following: - a URL with user, password, host, port, path and type
 * code - FTPS with an IPv6 literal and its default port, a bare host, FTPES in
 * upper case with a user alone, and a password holding @ - another scheme
 * UNSUPPORTED; no authority, no host, port 0, a space in the path, or an
 * unknown type MALFORMED - an empty port taking the default - hosts and ports
 * as net_url has them: an IPv6 zone escaped and not, a bad literal, a bad
 * character or escape, leading zeros, a port past 65535 or holding a letter
 */
static
void
t_urls_ascii(void)
{
    struct dj_ftp_url u = { 0 };
    const char*      u1 =
        "ftp://user:p%40ss@ftp.example.com:2121/pub/file.txt;type=i";
    D_TESTS_FTP_CHECK( (d_ftp_url_parse(u1,
                                        strlen(u1),
                                        &u) == D_FTP_OK)  &&
                       (u.scheme == D_FTP_SCHEME_FTP)     &&
                       (d_tests_ftp_span_is(u.user,
                                            "user"))      &&
                       (d_tests_ftp_span_is(u.password,
                                            "p%40ss")) );
    D_TESTS_FTP_CHECK( (d_tests_ftp_span_is(u.host,
                                            "ftp.example.com"))  &&
                       (u.has_port)                              &&
                       (u.port == 2121)                          &&
                       (d_tests_ftp_span_is(u.path,
                                            "pub/file.txt"))     &&
                       (u.type_code == 'i')                      &&
                       (d_ftp_url_port(&u) == 2121) );
    const char* u2 = "ftps://[2001:db8::1]/x";
    D_TESTS_FTP_CHECK( (d_ftp_url_parse(u2,
                                        strlen(u2),
                                        &u) == D_FTP_OK)     &&
                       (u.scheme == D_FTP_SCHEME_FTPS)       &&
                       (u.ipv6_literal)                      &&
                       (d_tests_ftp_span_is(u.host,
                                            "2001:db8::1"))  &&
                       (d_ftp_url_port(&u) == 990)           &&
                       (d_tests_ftp_span_is(u.path,
                                            "x")) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://host",
                                        10,
                                        &u) == D_FTP_OK)  &&
                       (d_tests_ftp_span_is(u.host,
                                            "host"))      &&
                       (u.path.length == 0)               &&
                       (!u.has_user)                      &&
                       (d_ftp_url_port(&u) == 21) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("FTPES://a@b/",
                                        12,
                                        &u) == D_FTP_OK)  &&
                       (u.scheme == D_FTP_SCHEME_FTPES)   &&
                       (d_tests_ftp_span_is(u.user,
                                            "a"))         &&
                       (d_tests_ftp_span_is(u.host,
                                            "b"))         &&
                       (!u.has_password) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://u:p@ss@h/",
                                        15,
                                        &u) == D_FTP_OK)  &&
                       (d_tests_ftp_span_is(u.password,
                                            "p@ss"))      &&
                       (d_tests_ftp_span_is(u.host,
                                            "h")) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("http://x/",
                                        9,
                                        &u) == D_FTP_ERROR_UNSUPPORTED) &&
                       (d_ftp_url_parse("ftp:/x",
                                        6,
                                        &u) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://",
                                        6,
                                        &u) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_url_parse("ftp://h:0/",
                                        10,
                                        &u) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://h/a b",
                                        11,
                                        &u) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_url_parse("ftp://h/x;type=q",
                                        16,
                                        &u) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://h:/p",
                                        10,
                                        &u) == D_FTP_OK)  &&
                       (!u.has_port)                      &&
                       (d_ftp_url_port(&u) == 21) );
    /* hosts and ports are net_url's, as RFC 3986 and RFC 6874 have them */
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://[fe80::1%25eth0]/x",
                                        24,
                                        &u) == D_FTP_OK)        &&
                       (u.ipv6_literal)                         &&
                       (d_tests_ftp_span_is(u.host,
                                            "fe80::1%25eth0"))  &&
                       (d_ftp_url_port(&u) == 21) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://[fe80::1%eth0]/",
                                        21,
                                        &u) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_url_parse("ftp://[::G]/",
                                        12,
                                        &u) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://ho^st/",
                                        12,
                                        &u) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_url_parse("ftp://h%zz/",
                                        11,
                                        &u) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://u@10.0.0.1:00021/",
                                        23,
                                        &u) == D_FTP_OK)  &&
                       (d_tests_ftp_span_is(u.host,
                                            "10.0.0.1"))  &&
                       (u.has_port)                       &&
                       (u.port == 21)                     &&
                       (!u.ipv6_literal) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://h:65536/",
                                        14,
                                        &u) == D_FTP_ERROR_MALFORMED) &&
                       (d_ftp_url_parse("ftp://h:2x/",
                                        11,
                                        &u) == D_FTP_ERROR_MALFORMED) );
    D_TESTS_FTP_CHECK( (d_ftp_url_parse("ftp://h:7/",
                                        10,
                                        &u) == D_FTP_OK)  &&
                       (u.has_port)                       &&
                       (u.port == 7)                      &&
                       (d_ftp_url_port(&u) == 7) );

    return;
}

/**
 * @brief URLs and ASCII, continued: a scheme's security, and percent-decoding.
 *
 * Tests the following: - FTPS implicit, FTPES explicit, FTP none - an escape
 * decoded; an escaped CR and LF refused, the buffer left empty - a bad escape,
 * a short one, and an escaped NUL refused - a raw CR or NUL refused as well
 */
static
void
t_urls_ascii_2(void)
{
    D_TESTS_FTP_CHECK( (d_ftp_scheme_security(D_FTP_SCHEME_FTPS) ==
                        D_FTP_SECURITY_IMPLICIT)  &&
                       (d_ftp_scheme_security(D_FTP_SCHEME_FTPES) ==
                        D_FTP_SECURITY_EXPLICIT)  &&
                       (d_ftp_scheme_security(D_FTP_SCHEME_FTP) ==
                        D_FTP_SECURITY_NONE) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_percent_decode("p%40ss",
                                             6,
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "p@ss")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_percent_decode("%0d%0a",
                                             6,
                                             &B) == D_FTP_ERROR_MALFORMED) &&
                       (B.length == 0) );
    D_TESTS_FTP_CHECK( (d_ftp_percent_decode("%zz",
                                             3,
                                             &B) == D_FTP_ERROR_MALFORMED)  &&
                       (d_ftp_percent_decode("%4",
                                             2,
                                             &B) == D_FTP_ERROR_MALFORMED)  &&
                       (d_ftp_percent_decode("a%00",
                                             4,
                                             &B) == D_FTP_ERROR_MALFORMED) );
    // a NUL, CR or LF is refused however it arrives; a bad escape beats a full
    // buffer
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_percent_decode("a\rb",
                                             3,
                                             &B) == D_FTP_ERROR_MALFORMED)  &&
                       (B.length == 0)                                      &&
                       (d_ftp_percent_decode("a\0b",
                                             3,
                                             &B) == D_FTP_ERROR_MALFORMED) );

    return;
}

/**
 * @brief URLs and ASCII, continued: percent-coding into a small buffer.
 *
 * Tests the following: - a decode that fails, or does not fit, leaves the
 * buffer empty and terminated - an encode that does not fit leaves it so too,
 * and one that fits is whole
 */
static
void
t_urls_ascii_3(void)
{
    {
        char                 small[4] = { 0 };
        struct dj_ftp_buffer sb       = { 0 };
        d_ftp_buffer_init(&sb,
                          small,
                          sizeof(small));
        D_TESTS_FTP_CHECK( (d_ftp_percent_decode("abcdef%zz",
                                                 9,
                                                 &sb) ==
                            D_FTP_ERROR_MALFORMED)  &&
                           (sb.length == 0)         &&
                           (small[0] == '\0') );
        D_TESTS_FTP_CHECK( (d_ftp_percent_decode("abcdef",
                                                 6,
                                                 &sb) ==
                            D_FTP_ERROR_BUFFER_TOO_SMALL)  &&
                           (sb.length == 0)                &&
                           (small[0] == '\0') );
        D_TESTS_FTP_CHECK( (d_ftp_percent_encode("a b",
                                                 3,
                                                 false,
                                                 &sb) ==
                            D_FTP_ERROR_BUFFER_TOO_SMALL)  &&
                           (sb.length == 0)                &&
                           (small[0] == '\0') );
        D_TESTS_FTP_CHECK( (d_ftp_percent_encode("a/b",
                                                 3,
                                                 true,
                                                 &sb) == D_FTP_OK) &&
                           (d_tests_ftp_buffer_is(&sb,
                                                  "a/b")) );
    }
    /* appending: what the buffer holds stays, and only the room left counts */

    return;
}

/**
 * @brief URLs and ASCII, continued: percent-coding appended to what a buffer
 *        holds.
 *
 * Tests the following: - decodes appended in turn - a decode that fails or does
 * not fit, and an encode that does not fit, leave what was there - an encode
 * that fits, appended - a null source or buffer refused, decoding and encoding
 */
static
void
t_urls_ascii_4(void)
{
    {
        char                 room[8] = { 0 };
        struct dj_ftp_buffer ab      = { 0 };
        d_ftp_buffer_init(&ab,
                          room,
                          sizeof(room));
        D_TESTS_FTP_CHECK( (d_ftp_percent_decode("ab",
                                                 2,
                                                 &ab) == D_FTP_OK)  &&
                           (d_ftp_percent_decode("c%41",
                                                 4,
                                                 &ab) == D_FTP_OK)  &&
                           (d_tests_ftp_buffer_is(&ab,
                                                  "abcA")) );
        D_TESTS_FTP_CHECK( (d_ftp_percent_decode("%0d",
                                                 3,
                                                 &ab) ==
                            D_FTP_ERROR_MALFORMED) &&
                           (d_tests_ftp_buffer_is(&ab,
                                                  "abcA")) );
        D_TESTS_FTP_CHECK( (d_ftp_percent_decode("defg",
                                                 4,
                                                 &ab) ==
                            D_FTP_ERROR_BUFFER_TOO_SMALL) &&
                           (d_tests_ftp_buffer_is(&ab,
                                                  "abcA")) );
        D_TESTS_FTP_CHECK( (d_ftp_percent_encode("d e",
                                                 3,
                                                 false,
                                                 &ab) ==
                            D_FTP_ERROR_BUFFER_TOO_SMALL) &&
                           (d_tests_ftp_buffer_is(&ab,
                                                  "abcA")) );
        D_TESTS_FTP_CHECK( (d_ftp_percent_encode("d/",
                                                 2,
                                                 true,
                                                 &ab) == D_FTP_OK) &&
                           (d_tests_ftp_buffer_is(&ab,
                                                  "abcAd/")) );
    }
    D_TESTS_FTP_CHECK( (d_ftp_percent_decode(NULL,
                                             1,
                                             &B) ==
                        D_FTP_ERROR_INVALID_ARGUMENT) &&
                       (d_ftp_percent_decode("a",
                                             1,
                                             NULL) ==
                        D_FTP_ERROR_INVALID_ARGUMENT) );
    D_TESTS_FTP_CHECK( (d_ftp_percent_encode(NULL,
                                             1,
                                             false,
                                             &B) ==
                        D_FTP_ERROR_INVALID_ARGUMENT) &&
                       (d_ftp_percent_encode("a",
                                             1,
                                             false,
                                             NULL) ==
                        D_FTP_ERROR_INVALID_ARGUMENT) );
    d_tests_ftp_buffer_reset(&B);

    return;
}

/**
 * @brief URLs and ASCII, continued: percent-encoding.
 *
 * Tests the following: - a path's spaces escaped and its slashes kept, leading
 * and trailing ones too - outside a path, slashes and high bytes escaped as
 * well, in upper-case hex
 */
static
void
t_urls_ascii_5(void)
{
    D_TESTS_FTP_CHECK( (d_ftp_percent_encode("a b/c",
                                             5,
                                             true,
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "a%20b/c")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_percent_encode("/a/b c/",
                                             7,
                                             true,
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "/a/b%20c/")) );
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_percent_encode("a b/c\xff",
                                             6,
                                             false,
                                             &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "a%20b%2Fc%FF")) );

    return;
}

/**
 * @brief URLs and ASCII, continued: d_ftp_ascii_to_network,
 *        d_ftp_ascii_from_network and d_ftp_ascii_finish.
 *
 * Tests the following: - LF out as CRLF, a CRLF left as it is, and a CR split
 * from its LF across calls - CRLF in as LF, CR NUL as CR, and a CRLF split
 * across calls - a CR at the end held until finish writes it - a CR before
 * anything else kept - no half line end written when only part fits: one LF of
 * two used
 */
static
void
t_urls_ascii_6(void)
{
    struct dj_ftp_ascii_state st   = { 0 };
    size_t                    used = 0;

    d_ftp_ascii_init(&st);
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_ascii_to_network(&st,
                                               "a\nb\r\nc",
                                               6,
                                               &used,
                                               &B) == D_FTP_OK)  &&
                       (used == 6)                               &&
                       (d_tests_ftp_buffer_is(&B,
                                              "a\r\nb\r\nc")) );
    d_ftp_ascii_init(&st);
    d_tests_ftp_buffer_reset(&B);
    d_ftp_ascii_to_network(&st,
                           "a\r",
                           2,
                           &used,
                           &B);
    d_ftp_ascii_to_network(&st,
                           "\nb",
                           2,
                           &used,
                           &B);
    D_TESTS_FTP_CHECK(d_tests_ftp_buffer_is(&B,
                                            "a\r\nb"));
    d_ftp_ascii_init(&st);
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_ascii_from_network(&st,
                                                 "a\r\nb\r\0c",
                                                 7,
                                                 &used,
                                                 &B) == D_FTP_OK)  &&
                       (used == 7)                                 &&
                       (B.length == 5)                             &&
                       (memcmp(B.data,
                               "a\nb\rc",
                               5) == 0) );
    d_ftp_ascii_init(&st);
    d_tests_ftp_buffer_reset(&B);
    d_ftp_ascii_from_network(&st,
                             "a\r",
                             2,
                             &used,
                             &B);
    d_ftp_ascii_from_network(&st,
                             "\nb",
                             2,
                             &used,
                             &B);
    D_TESTS_FTP_CHECK(d_tests_ftp_buffer_is(&B,
                                            "a\nb"));
    d_ftp_ascii_init(&st);
    d_tests_ftp_buffer_reset(&B);
    d_ftp_ascii_from_network(&st,
                             "x\r",
                             2,
                             &used,
                             &B);
    D_TESTS_FTP_CHECK( (d_tests_ftp_buffer_is(&B,
                                              "x"))          &&
                       (d_ftp_ascii_finish(&st,
                                           &B) == D_FTP_OK)  &&
                       (d_tests_ftp_buffer_is(&B,
                                              "x\r")) );
    d_ftp_ascii_init(&st);
    d_tests_ftp_buffer_reset(&B);
    D_TESTS_FTP_CHECK( (d_ftp_ascii_from_network(&st,
                                                 "a\rb",
                                                 3,
                                                 &used,
                                                 &B) == D_FTP_OK) &&
                       (d_tests_ftp_buffer_is(&B,
                                              "a\rb")) );
    char                 s3[3];  // filled before it is read
    struct dj_ftp_buffer b3    = { 0 };
    d_ftp_buffer_init(&b3,
                      s3,
                      sizeof s3);
    d_ftp_ascii_init(&st);
    D_TESTS_FTP_CHECK( (d_ftp_ascii_to_network(&st,
                                               "\n\n",
                                               2,
                                               &used,
                                               &b3) == D_FTP_OK)  &&
                       (used == 1)                                &&
                       (d_tests_ftp_buffer_is(&b3,
                                              "\r\n")) );

    return;
}

/**
 * @brief URLs and ASCII, continued: the options' defaults, a buffer without
 *        storage, and line splitting.
 *
 * Tests the following: - options: no user, security required, data private and
 * passive, TYPE I, PASV's address ignored, the peer and host verified, 30
 * seconds to connect and 60 for a reply - a buffer given no storage has no
 * capacity, and a command into it is refused - d_net_line_next splitting CRLF
 * and LF lines, an empty one among them
 */
static
void
t_urls_ascii_7(void)
{
    struct dj_ftp_options o = { 0 };
    d_ftp_options_init(&o);
    D_TESTS_FTP_CHECK( (o.user == NULL)                                 &&
                       (o.require_security)                             &&
                       (o.data_protection == D_FTP_PROTECTION_PRIVATE)  &&
                       (o.data_mode == D_FTP_DATA_PASSIVE_AUTO) );
    D_TESTS_FTP_CHECK( (o.type.data_type == D_FTP_TYPE_IMAGE)  &&
                       (o.ignore_pasv_address)                 &&
                       (o.verify_peer)                         &&
                       (o.verify_host)                         &&
                       (o.connect_timeout_ms == 30000)         &&
                       (o.response_timeout_ms == 60000) );
    struct dj_ftp_buffer nb = { 0 };
    d_ftp_buffer_init(&nb,
                      NULL,
                      64);
    D_TESTS_FTP_CHECK( (nb.capacity == 0) &&
                       (d_ftp_command_format(D_FTP_COMMAND_NOOP,
                                             NULL,
                                             &nb) ==
                        D_FTP_ERROR_INVALID_ARGUMENT) );
    struct dj_pack_text cur    = { "a\r\nb\n\nc\n", 8 }, line;
    int                 n      = 0;
    const char*         want[] = { "a", "b", "", "c" };
    while (d_net_line_next(&cur,
                           &line))
    {
        D_TESTS_FTP_CHECK( (n < 4) &&
                           (d_tests_ftp_span_is(line,
                                                want[n])) );
        n++;
    }

    D_TESTS_FTP_CHECK(n == 4);

    return;
}

/**
 * @brief Errors to net: d_ftp_error_to_net.
 *
 * Tests the following: - each FTP error in MAP to its net error - an unknown
 * value to UNKNOWN
 */
static
void
t_errors_to_net(void)
{
    static const struct
    {
        enum dj_ftp_error from;
        enum dj_net_error to;
    } MAP[] = { { D_FTP_OK, D_NET_OK },
                { D_FTP_ERROR_INVALID_ARGUMENT, D_NET_ERROR_INVALID_ARGUMENT },
                { D_FTP_ERROR_BUFFER_TOO_SMALL, D_NET_ERROR_INVALID_ARGUMENT },
                { D_FTP_ERROR_MALFORMED, D_NET_ERROR_PROTOCOL },
                { D_FTP_ERROR_UNSUPPORTED, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_OUT_OF_MEMORY, D_NET_ERROR_OUT_OF_MEMORY },
                { D_FTP_ERROR_RESOLVE, D_NET_ERROR_HOST_NOT_FOUND },
                { D_FTP_ERROR_CONNECT, D_NET_ERROR_CONNECTION_REFUSED },
                { D_FTP_ERROR_TIMED_OUT, D_NET_ERROR_TIMED_OUT },
                { D_FTP_ERROR_CLOSED, D_NET_ERROR_CLOSED },
                { D_FTP_ERROR_TLS, D_NET_ERROR_PROTOCOL },
                { D_FTP_ERROR_SERVICE_UNAVAILABLE, D_NET_ERROR_CLOSED },
                { D_FTP_ERROR_DATA_CONNECTION, D_NET_ERROR_CONNECTION_REFUSED },
                { D_FTP_ERROR_TRANSFER_ABORTED, D_NET_ERROR_CLOSED },
                { D_FTP_ERROR_FILE_UNAVAILABLE, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_LOCAL_ERROR, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_INSUFFICIENT_STORAGE, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_COMMAND_UNRECOGNIZED, D_NET_ERROR_PROTOCOL },
                { D_FTP_ERROR_SYNTAX, D_NET_ERROR_PROTOCOL },
                { D_FTP_ERROR_NOT_IMPLEMENTED, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_BAD_SEQUENCE, D_NET_ERROR_PROTOCOL },
                { D_FTP_ERROR_PROTOCOL_UNSUPPORTED, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_LOGIN_DENIED, D_NET_ERROR_ACCESS_DENIED },
                { D_FTP_ERROR_ACCOUNT_REQUIRED, D_NET_ERROR_ACCESS_DENIED },
                { D_FTP_ERROR_PAGE_TYPE_UNKNOWN, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_NAME_NOT_ALLOWED, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_SECURITY, D_NET_ERROR_ACCESS_DENIED },
                { D_FTP_ERROR_REJECTED, D_NET_ERROR_UNKNOWN },
                { D_FTP_ERROR_UNEXPECTED_REPLY, D_NET_ERROR_PROTOCOL },
                { D_FTP_ERROR_UNKNOWN, D_NET_ERROR_UNKNOWN } };

    for (size_t i = 0; i < sizeof MAP / sizeof MAP[0]; i++)
    {
        D_TESTS_FTP_CHECK(d_ftp_error_to_net(MAP[i].from) == MAP[i].to);
    }

    D_TESTS_FTP_CHECK(d_ftp_error_to_net((enum dj_ftp_error)99) ==
                      D_NET_ERROR_UNKNOWN);

    return;
}

static struct dj_ftp_client dj_internal_cl;

/**
 * @brief The plain adapter: d_ftp_client_init.
 *
 * Tests the following: - a client initialized without options, the one
 * t_adapter_plain_2 checks
 */
static
void
t_adapter_plain(void)
{
    d_ftp_client_init(&dj_internal_cl,
                      NULL);

    return;
}

/**
 * @brief The plain adapter, continued: the client's reads, writes and failures.
 *
 * It runs past 75 lines because one fixture's state runs through every check,
 * and no cut leaves both halves whole. Tests the following: - a read's bytes,
 * the end of the stream, and a failure with its error kept - a write made whole
 * through short ones; a departed peer CLOSED, any other failure or a stall
 * TRANSPORT - judging a failure: the transport's timeout first, then a stream
 * that ended or broke, then the layer's own - truncation lost on the control
 * connection, and a TLS error on the data connection with the layer's status -
 * a security failure TLS, with the layer's status
 */
static
void
t_adapter_plain_2(void)
{
    static const enum dj_net_error GONE[]  = { D_NET_ERROR_CLOSED,
                                              D_NET_ERROR_CONNECTION_RESET,
                                              D_NET_ERROR_CONNECTION_ABORTED };
    struct dj_ftp_connection*      k       = &dj_internal_cl.control;
    char                           buf[64];  // filled before it is read
    size_t                         n       = 99;

    // reads: the bytes, the end of the stream, a failure with its error kept
    d_tests_ftp_fake_on(k,
                        "220 hi\r\n",
                        D_NET_OK,
                        0,
                        D_NET_OK);
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_read(&dj_internal_cl,
                                                   k,
                                                   buf,
                                                   sizeof buf,
                                                   &n) == D_FTP_IO_OK)  &&
                       (n == 8)                                         &&
                       (!memcmp(buf,
                                "220 hi\r\n",
                                8))                                     &&
                       (k->failure == D_NET_OK) );
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_read(&dj_internal_cl,
                                                   k,
                                                   buf,
                                                   sizeof buf,
                                                   &n) == D_FTP_IO_CLOSED) &&
                       (n == 0) );
    d_tests_ftp_fake_on(k,
                        NULL,
                        D_NET_ERROR_TIMED_OUT,
                        0,
                        D_NET_OK);
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_read(&dj_internal_cl,
                                                   k,
                                                   buf,
                                                   sizeof buf,
                                                   &n) ==
                        D_FTP_IO_TRANSPORT) &&
                       (k->failure == D_NET_ERROR_TIMED_OUT) );
    // writes: whole through short ones, a departed peer CLOSED, any other
    // failure TRANSPORT
    d_tests_ftp_fake_on(k,
                        NULL,
                        D_NET_OK,
                        5,
                        D_NET_OK);
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_write(&dj_internal_cl,
                                                    k,
                                                    "NOOP\r\n",
                                                    6) == D_FTP_IO_OK)  &&
                       (g_ftp_fake.out_len == 6)                        &&
                       (!memcmp(g_ftp_fake.out,
                                "NOOP\r\n",
                                6))                                     &&
                       (k->failure == D_NET_OK) );
    for (size_t i = 0; i < sizeof GONE / sizeof GONE[0]; i++)
    {
        d_tests_ftp_fake_on(k,
                            NULL,
                            D_NET_OK,
                            0,
                            GONE[i]);
        D_TESTS_FTP_CHECK( (d_ftp_internal_client_write(&dj_internal_cl,
                                                        k,
                                                        "QUIT\r\n",
                                                        6) ==
                            D_FTP_IO_CLOSED) &&
                           (k->failure == GONE[i]) );
    }

    d_tests_ftp_fake_on(k,
                        NULL,
                        D_NET_OK,
                        0,
                        D_NET_ERROR_TIMED_OUT);
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_write(&dj_internal_cl,
                                                    k,
                                                    "QUIT\r\n",
                                                    6) ==
                        D_FTP_IO_TRANSPORT) &&
                       (k->failure == D_NET_ERROR_TIMED_OUT) );
    d_tests_ftp_fake_on(k,
                        NULL,
                        D_NET_OK,
                        0,
                        D_NET_OK);
    g_ftp_fake.stalls = true;
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_write(&dj_internal_cl,
                                                    k,
                                                    "QUIT\r\n",
                                                    6) ==
                        D_FTP_IO_TRANSPORT) &&
                       (k->failure == D_NET_OK) );
    // judging: the transport's timeout first, then a stream that ended or
    // broke, then the layer's - truncation counting as lost on the control
    // connection alone, and the layer's status kept as it gave it
    k->failure = D_NET_ERROR_TIMED_OUT;
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_failure(&dj_internal_cl,
                                                      k,
                                                      D_FTP_IO_TRANSPORT,
                                                      D_FTP_ERROR_CLOSED) ==
                        D_FTP_ERROR_TIMED_OUT) &&
                       (dj_internal_cl.net_error == D_NET_ERROR_TIMED_OUT) );
    k->failure = D_NET_ERROR_CONNECTION_RESET;
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_failure(&dj_internal_cl,
                                                      k,
                                                      D_FTP_IO_CLOSED,
                                                      D_FTP_ERROR_CLOSED) ==
                        D_FTP_ERROR_CLOSED) &&
                       (dj_internal_cl.net_error ==
                        D_NET_ERROR_CONNECTION_RESET) );
    k->failure = D_NET_OK;
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_failure(&dj_internal_cl,
                                                      k,
                                                      D_FTP_IO_TRANSPORT,
                                                      D_FTP_ERROR_CLOSED) ==
                        D_FTP_ERROR_CLOSED) &&
                       (dj_internal_cl.net_error == D_NET_OK) );
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_failure(&dj_internal_cl,
                                                      k,
                                                      D_FTP_IO_TRUNCATED,
                                                      D_FTP_ERROR_CLOSED) ==
                        D_FTP_ERROR_CLOSED) &&
                       (dj_internal_cl.security_status == 0) );
    dj_internal_cl.security_last = 11;
    const enum dj_ftp_error data_failure =
        d_ftp_internal_client_failure(&dj_internal_cl,
                                      &dj_internal_cl.data,
                                      D_FTP_IO_TRUNCATED,
                                      D_FTP_ERROR_DATA_CONNECTION);

    D_TESTS_FTP_CHECK( (data_failure == D_FTP_ERROR_TLS) &&
                       (dj_internal_cl.security_status == 11) );
    dj_internal_cl.security_last = 7;
    D_TESTS_FTP_CHECK( (d_ftp_internal_client_failure(&dj_internal_cl,
                                                      k,
                                                      D_FTP_IO_SECURITY,
                                                      D_FTP_ERROR_CLOSED) ==
                        D_FTP_ERROR_TLS) &&
                       (dj_internal_cl.security_status == 7) );

    return;
}

/**
 * @brief Errors from net: d_ftp_error_from_net.
 *
 * Tests the following: - each of net.h's errors, and an unknown value, to its
 * FTP error - the round trip through d_ftp_error_to_net for every transport
 * error
 */
static
void
t_errors_from_net(void)
{
    static const struct
    {
        enum dj_net_error n;
        enum dj_ftp_error f;
    } T[] = { { D_NET_OK, D_FTP_OK },
              { D_NET_ERROR_INVALID_ARGUMENT, D_FTP_ERROR_INVALID_ARGUMENT },
              { D_NET_ERROR_OUT_OF_MEMORY, D_FTP_ERROR_OUT_OF_MEMORY },
              { D_NET_ERROR_TIMED_OUT, D_FTP_ERROR_TIMED_OUT },
              { D_NET_ERROR_CLOSED, D_FTP_ERROR_CLOSED },
              { D_NET_ERROR_CONNECTION_RESET, D_FTP_ERROR_CLOSED },
              { D_NET_ERROR_CONNECTION_ABORTED, D_FTP_ERROR_CLOSED },
              { D_NET_ERROR_ADDRESS_INVALID, D_FTP_ERROR_RESOLVE },
              { D_NET_ERROR_ADDRESS_UNAVAILABLE, D_FTP_ERROR_RESOLVE },
              { D_NET_ERROR_HOST_UNREACHABLE, D_FTP_ERROR_RESOLVE },
              { D_NET_ERROR_HOST_NOT_FOUND, D_FTP_ERROR_RESOLVE },
              { D_NET_ERROR_CONNECTION_REFUSED, D_FTP_ERROR_CONNECT },
              { D_NET_ERROR_NETWORK_DOWN, D_FTP_ERROR_CONNECT },
              { D_NET_ERROR_UNSUPPORTED, D_FTP_ERROR_CONNECT },
              { D_NET_ERROR_ACCESS_DENIED, D_FTP_ERROR_CONNECT },
              { D_NET_ERROR_PROTOCOL, D_FTP_ERROR_MALFORMED },
              { D_NET_ERROR_WOULD_BLOCK, D_FTP_ERROR_UNKNOWN },
              { D_NET_ERROR_INTERRUPTED, D_FTP_ERROR_UNKNOWN },
              { D_NET_ERROR_ADDRESS_IN_USE, D_FTP_ERROR_UNKNOWN },
              { D_NET_ERROR_MESSAGE_TOO_LARGE, D_FTP_ERROR_UNKNOWN },
              { D_NET_ERROR_TOO_MANY_OPEN_FILES, D_FTP_ERROR_UNKNOWN },
              { D_NET_ERROR_UNKNOWN, D_FTP_ERROR_UNKNOWN },
              { (enum dj_net_error)9999, D_FTP_ERROR_UNKNOWN } };

    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++)
    {
        D_TESTS_FTP_CHECK(d_ftp_error_from_net(T[i].n) == T[i].f);
    }

    static const enum dj_ftp_error R[] = { D_FTP_OK,
                                          D_FTP_ERROR_INVALID_ARGUMENT,
                                          D_FTP_ERROR_OUT_OF_MEMORY,
                                          D_FTP_ERROR_RESOLVE,
                                          D_FTP_ERROR_CONNECT,
                                          D_FTP_ERROR_TIMED_OUT,
                                          D_FTP_ERROR_CLOSED };

    for (size_t i = 0; i < sizeof R / sizeof R[0]; i++)
    {
        D_TESTS_FTP_CHECK(d_ftp_error_from_net(d_ftp_error_to_net(R[i])) ==
                          R[i]);
    }

    return;
}

/**
 * @brief Timeouts: the control connection bounded by response_timeout_ms.
 *
 * Tests the following: - a listener that never greets, the kernel completing
 * the handshake from its backlog: connect gives up with TIMED_OUT near its 300
 * ms, after 250 ms and within 5 s
 */
static
void
t_timeouts(void)
{
    const int          l  = socket(AF_INET,
                                   SOCK_STREAM,
                                   0);
    struct sockaddr_in a  = { 0 };
    socklen_t          al = sizeof a;
    memset(&a,
           0,
           sizeof a);
    a.sin_family      = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    D_TESTS_FTP_CHECK( (l >= 0)               &&
                       (bind(l,
                             (struct sockaddr*)&a,
                             sizeof a) == 0)  &&
                       (listen(l,
                               4) == 0)       &&
                       (getsockname(l,
                                    (struct sockaddr*)&a,
                                    &al) == 0) );
    struct dj_ftp_options o = { 0 };
    d_ftp_options_init(&o);
    o.response_timeout_ms = 300;
    static struct dj_ftp_client c = { 0 };
    d_ftp_client_init(&c,
                      &o);
    struct timespec t0 = { 0 };
    struct timespec t1 = { 0 };
    clock_gettime(CLOCK_MONOTONIC,
                  &t0);
    const enum dj_ftp_error e = d_ftp_client_connect(&c,
                                                     "127.0.0.1",
                                                     ntohs(a.sin_port));
    clock_gettime(CLOCK_MONOTONIC,
                  &t1);
    const long ms = (long)(t1.tv_sec - t0.tv_sec) * 1000L +
                    (t1.tv_nsec - t0.tv_nsec) / 1000000L;
    D_TESTS_FTP_CHECK(e == D_FTP_ERROR_TIMED_OUT);
    D_TESTS_FTP_CHECK( (ms >= 250) &&
                       (ms < 5000) );
    d_ftp_client_close(&c);
    close(l);

    return;
}

// dj_tests_ftp_case
//   struct: a row of dj_internal_tests_ftp_cases: a test's name, or NULL to
// go on in the test above, and the function that makes its checks.
struct dj_tests_ftp_case
{
    const char* name;
    void        (*run)(void);
};

// dj_internal_tests_ftp_cases
//   constant: the suite's tests, in the order run. A row with no name runs
// in the test above it: it continues a scenario cut where it ran past 75
// lines.
static const struct dj_tests_ftp_case dj_internal_tests_ftp_cases[] =
{
    { "replies",         t_replies },
    { NULL,              t_replies_2 },
    { NULL,              t_replies_3 },
    { "commands",        t_commands },
    { NULL,              t_commands_2 },
    { NULL,              t_commands_3 },
    { "endpoints",       t_endpoints },
    { NULL,              t_endpoints_2 },
    { "paths and times", t_paths_time },
    { NULL,              t_paths_time_2 },
    { NULL,              t_paths_time_3 },
    { NULL,              t_paths_time_4 },
    { "listings",        t_listings },
    { "URLs and ASCII",  t_urls_ascii },
    { NULL,              t_urls_ascii_2 },
    { NULL,              t_urls_ascii_3 },
    { NULL,              t_urls_ascii_4 },
    { NULL,              t_urls_ascii_5 },
    { NULL,              t_urls_ascii_6 },
    { NULL,              t_urls_ascii_7 },
    { "errors to net",   t_errors_to_net },
    { "plain adapter",   t_adapter_plain },
    { NULL,              t_adapter_plain_2 },
    { "errors from net", t_errors_from_net },
    { "timeouts",        t_timeouts }
};

/*
d_tests_ftp
  The suite's section: opens module ftp, then a test per named row of
  dj_internal_tests_ftp_cases. True if every check passed.
  Tests the following:
  - every row of dj_internal_tests_ftp_cases, in order, each a test of its
    own, over the scripted transport and loopback sockets
*/
bool
d_tests_ftp(
    struct dj_test_suite* _suite
)
{
    const size_t COUNT  = sizeof(dj_internal_tests_ftp_cases) /
                          sizeof(dj_internal_tests_ftp_cases[0]);
    const size_t before = dj_internal_failed;

    dj_internal_suite = _suite;
    (void)d_test_suite_module(_suite,
                              "ftp");
    (void)d_test_suite_describe(_suite,
                                "FTP: ftp.h's own functions, and the plain "
                                "client and its helpers over a scripted "
                                "transport and loopback sockets");
    d_ftp_buffer_init(&B,
                      dj_internal_out,
                      sizeof dj_internal_out);

    // each row in order, a named row opening a test of its own
    for (size_t i = 0u; i < COUNT; ++i)
    {
        // a named row opens a test; the rows after it belong to it
        if (dj_internal_tests_ftp_cases[i].name)
        {
            (void)d_test_suite_test(_suite,
                                    dj_internal_tests_ftp_cases[i].name);
        }

        dj_internal_tests_ftp_cases[i].run();
    }

    return (dj_internal_failed == before);
}
