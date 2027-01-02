/*******************************************************************************
* djinterp [net]                                                imap_fuzz_text.c
*
* A fuzz harness for what IMAP says in words: responses, lists, sets, dates,
* tokens, strings and mailbox names.
*   Each reader gets the whole input. A set, a date, a quoted string and a
* mailbox's modified UTF-7 are written and read again, and must be what they
* were; the lexer's tokens must come to an end.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/imap/imap_fuzz_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <string.h>  // memcmp, memcpy
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/imap/imap.h"  // under test
#include "../net_fuzz.h"  // the input, the checks, a sink
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


// D_FUZZ_IMAP_MOST
//   constant: the most of an input that is read; each byte in modified UTF-7 is
// four at most.
#define D_FUZZ_IMAP_MOST 2000u

// D_FUZZ_IMAP_RANGES
//   constant: the most ranges of a sequence set that are asked for.
#define D_FUZZ_IMAP_RANGES 8u

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x00\x3C" "* OK [CAPABILITY IMAP4rev1 IDLE AUTH=PLAIN "
                    "LITERAL+ APPENDLIMIT=35651584] ready"),
    D_FUZZ_NET_SEED("\x03\x3C" "a001 NO [TRYCREATE] no"),
    D_FUZZ_NET_SEED("\x00\x3C" "* 23 EXISTS"),
    D_FUZZ_NET_SEED("\x01\x3C" "* LIST (\\HasNoChildren \\Marked) \"/\" "
                    "\"a &AOk-\""),
    D_FUZZ_NET_SEED("\x00\x3C" "* LIST () NIL {5}\r\nhello"),
    D_FUZZ_NET_SEED("\x00\x3C" "* FLAGS (\\Seen \\Answered $Junk key)"),
    D_FUZZ_NET_SEED("\x00\x3C" "* SEARCH 2 84 882 (MODSEQ 917162500)"),
    D_FUZZ_NET_SEED("\x00\x3C" "* STATUS \"x\" (MESSAGES 231 UIDNEXT 44292 "
                    "HIGHESTMODSEQ 7011231777)"),
    D_FUZZ_NET_SEED("\x05\x3C" "1:5,7,9:*"),
    D_FUZZ_NET_SEED("\x00\x3C" "\"17-Jul-1996 02:44:25 -0700\""),
    D_FUZZ_NET_SEED("\x00\x3C" "17-Jul-1996"),
    D_FUZZ_NET_SEED("\x02\x3C" "* 12 FETCH (FLAGS (\\Seen) BODY[TEXT] {3}\r\n"
                    "abc)"),
    D_FUZZ_NET_SEED("\x00\x3C" "~peter/mail/&U,BTFw-/&ZeVnLIqe-"),
    D_FUZZ_NET_SEED("\x00\x03" "~peter/\xE5\x8F\xB0\xE5\x8C\x97 & \"b\\\""),
    D_FUZZ_NET_SEED("\x00\x3C" "+ ready"),
    D_FUZZ_NET_SEED("\x00\x3C" "(UIDVALIDITY 1 UNSEEN 2)")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief A text as the data of each kind of response.
 *
 * @param[in] _input  the input, for its room and options.
 * @param[in] _data   the text.
 */
static
void
d_fuzz_imap_data(
    const struct dj_fuzz_net_input* _input,
    struct dj_pack_text             _data
)
{
    const size_t                room         = _input->room % 17u;
    uint32_t                    ids[16]      = {0};
    uint32_t                    set          = 0u;
    uint32_t                    unknown      = 0u;
    uint64_t                    modseq       = 0u;
    size_t                      count        = 0u;
    struct dj_imap_capabilities capabilities = {0};
    struct dj_imap_status_data  status       = {0};
    struct dj_imap_list_entry   entry        = {0};
    struct dj_fuzz_net_sink     sink         = {0};

    (void)d_imap_capabilities_parse(_data,
                                    &capabilities);
    (void)d_imap_flags_parse(_data,
                             &set,
                             &unknown);
    (void)d_imap_mailbox_attributes_parse(_data,
                                          &set,
                                          &unknown);
    (void)d_imap_status_data_parse(_data,
                                   &status);

    if (d_imap_search_parse(_data,
                            ids,
                            room,
                            &count,
                            &modseq) == D_IMAP_OK)
    {
        d_fuzz_net_expect((count <= room),
                          "no more numbers are found than there is room for");
    }

    if (d_imap_list_parse(_data,
                          &entry) == D_IMAP_OK)
    {
        d_fuzz_net_expect(d_fuzz_net_within(entry.name.text,
                                            _data),
                          "a mailbox's name is in the data");
        (void)d_imap_mailbox_decode(d_fuzz_net_sink_open(&sink,
                                                         _input->room),
                                    &entry.name,
                                    _input->options & 1u);
    }

    return;
}

/**
 * @brief The input as a response, and as the data of one.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_imap_response(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_imap_response response = {0};
    uint32_t                set      = 0u;
    uint32_t                unknown  = 0u;

    if (d_imap_response_parse(_input->text,
                              &response) == D_IMAP_OK)
    {
        d_fuzz_net_expect(d_fuzz_net_within(response.tag,
                                            _input->text),
                          "a response's tag is in its line");
        d_fuzz_net_expect(d_fuzz_net_within(response.text,
                                            _input->text),
                          "and its text");
        d_fuzz_net_expect(d_fuzz_net_within(response.rest,
                                            _input->text),
                          "and its data");
        d_fuzz_net_expect(d_fuzz_net_within(response.code_argument,
                                            _input->text),
                          "and its code's argument");
        d_fuzz_imap_data(_input,
                         response.rest);
        (void)d_imap_flags_parse(response.code_argument,
                                 &set,
                                 &unknown);
    }

    d_fuzz_imap_data(_input,
                     _input->text);
    (void)d_imap_command_from_name(_input->text);
    (void)d_imap_code_from_name(_input->text);
    (void)d_imap_condition_from_name(_input->text);
    (void)d_imap_mailbox_is_inbox(_input->text);

    return;
}

/**
 * @brief The input as a sequence set, which is written and read again.
 *
 * @param[in] _input  the input; its options and room are a number to look for
 *                    and the largest there is.
 */
static
void
d_fuzz_imap_seqset(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_imap_seq_range ranges[D_FUZZ_IMAP_RANGES] = {{0}};
    struct dj_imap_seq_range back[D_FUZZ_IMAP_RANGES]   = {{0}};
    struct dj_fuzz_net_sink  sink                       = {0};
    size_t                   count                      = 0u;
    size_t                   again                      = 0u;

    if ( (d_imap_seqset_parse(_input->text,
                              ranges,
                              D_FUZZ_IMAP_RANGES,
                              &count) != D_IMAP_OK) ||
         (count == 0u) )
    {
        return;
    }

    d_fuzz_net_expect((count <= D_FUZZ_IMAP_RANGES),
                      "no more ranges are read than there is room for");
    (void)d_imap_seqset_contains(ranges,
                                 count,
                                 _input->options,
                                 (uint32_t)_input->room);
    d_fuzz_net_expect(
        (d_imap_seqset_write(d_fuzz_net_sink_open(&sink,
                                                  D_FUZZ_NET_KEPT),
                             ranges,
                             count) == D_IMAP_OK),
        "a set that is read is written");
    d_fuzz_net_expect((d_imap_seqset_parse(d_fuzz_net_sink_text(&sink),
                                           back,
                                           D_FUZZ_IMAP_RANGES,
                                           &again) == D_IMAP_OK),
                      "a set that is written reads back");
    d_fuzz_net_expect( ( (again == count) &&
                         (memcmp(back,
                                 ranges,
                                 count * sizeof(ranges[0])) == 0) ),
                      "as the same ranges");

    // room for every range is enough, and for one fewer is not
    d_fuzz_net_expect((d_imap_seqset_parse(_input->text,
                                           back,
                                           count,
                                           &again) == D_IMAP_OK),
                      "a set is read where it just fits");
    d_fuzz_net_expect(
        (d_imap_seqset_parse(_input->text,
                             back,
                             count - 1u,
                             &again) == D_IMAP_ERROR_BUFFER_TOO_SMALL),
        "and refused where it does not");

    return;
}

/**
 * @brief Whether two dates are the same, the zone aside.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so; false otherwise.
 */
static
bool
d_fuzz_imap_same_date(
    const struct dj_imap_datetime* _a,
    const struct dj_imap_datetime* _b
)
{
    return ( (_a->year == _b->year)      &&
             (_a->month == _b->month)    &&
             (_a->day == _b->day)        &&
             (_a->hour == _b->hour)      &&
             (_a->minute == _b->minute)  &&
             (_a->second == _b->second) );
}

/**
 * @brief The input as a date with its time, as a date alone, and as Unix's
 *        seconds.
 *
 * @param[in] _input  the input; its options are the seconds' zone.
 */
static
void
d_fuzz_imap_date(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_imap_datetime date    = {0};
    struct dj_imap_datetime back    = {0};
    struct dj_fuzz_net_sink sink    = {0};
    int64_t                 seconds = 0;

    if (d_imap_datetime_parse(_input->text,
                              &date) == D_IMAP_OK)
    {
        d_fuzz_net_expect(
            (d_imap_datetime_write(d_fuzz_net_sink_open(&sink,
                                                        D_FUZZ_NET_KEPT),
                                   date) == D_IMAP_OK),
            "a date that is read is written");
        d_fuzz_net_expect((d_imap_datetime_parse(d_fuzz_net_sink_text(&sink),
                                                 &back) == D_IMAP_OK),
                          "a date that is written reads back");
        d_fuzz_net_expect( ( (d_fuzz_imap_same_date(&back,
                                                    &date)) &&
                             (back.zone == date.zone) ),
                          "as the same one");

        // a leap second is the next minute's first in Unix's count
        if ( (d_imap_datetime_to_unix(date,
                                      &seconds) == D_IMAP_OK) &&
             (date.second < 60) )
        {
            d_fuzz_net_expect((d_imap_datetime_from_unix(seconds,
                                                         date.zone,
                                                         &back) == D_IMAP_OK),
                              "a date's seconds are a date");
            d_fuzz_net_expect(d_fuzz_imap_same_date(&back,
                                                    &date),
                              "the same one");
        }
    }

    if (d_imap_date_parse(_input->text,
                          &date) == D_IMAP_OK)
    {
        d_fuzz_net_expect(
            (d_imap_date_write(d_fuzz_net_sink_open(&sink,
                                                    D_FUZZ_NET_KEPT),
                               date) == D_IMAP_OK),
            "a day that is read is written");
    }

    if (_input->size >= sizeof(seconds))
    {
        memcpy(&seconds,
               _input->bytes,
               sizeof(seconds));
        (void)d_imap_datetime_from_unix(seconds,
                                        (int32_t)_input->options * 60,
                                        &date);
    }

    return;
}

/**
 * @brief The input's tokens, each decoded as a string and as a mailbox.
 *
 * @param[in] _input  the input; its options choose how a string is read.
 */
static
void
d_fuzz_imap_tokens(
    const struct dj_fuzz_net_input* _input
)
{
    const uint32_t          flags  =
        ((_input->options & 2u) != 0u) ? D_IMAP_LEX_ASTRING : 0u;
    struct dj_imap_lexer    lexer  = {0};
    struct dj_imap_token    token  = {0};
    struct dj_fuzz_net_sink sink   = {0};
    size_t                  rounds = 0u;

    d_imap_lexer_init(&lexer,
                      _input->text);

    // each token, until the end or what is none
    while ( (d_imap_lexer_next(&lexer,
                               flags,
                               &token) == D_IMAP_OK) &&
            (token.kind != D_IMAP_TOKEN_END) )
    {
        ++rounds;
        d_fuzz_net_expect((rounds <= _input->size + 1u),
                          "the tokens come to an end");
        d_fuzz_net_expect(d_fuzz_net_within(token.text,
                                            _input->text),
                          "a token is in the text");
        (void)d_imap_string_decode(d_fuzz_net_sink_open(&sink,
                                                        D_FUZZ_NET_KEPT),
                                   &token);
        (void)d_imap_mailbox_decode(d_fuzz_net_sink_open(&sink,
                                                         _input->room),
                                    &token,
                                    _input->options & 1u);
    }

    d_fuzz_net_expect(d_fuzz_net_within(d_imap_lexer_rest(&lexer),
                                        _input->text),
                      "what is left is in the text");

    return;
}

/**
 * @brief The input as a mailbox's name in UTF-8 and in modified UTF-7, each
 *        taken to the other and back.
 *
 * @param[in] _input  the input.
 */
static
void
d_fuzz_imap_mutf7(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_fuzz_net_sink sink = {0};
    struct dj_fuzz_net_sink back = {0};

    (void)d_imap_mutf7_decode(d_fuzz_net_sink_open(&sink,
                                                   _input->room),
                              _input->text);
    (void)d_imap_mutf7_encode(d_fuzz_net_sink_open(&sink,
                                                   _input->room),
                              _input->text);

    if (d_imap_mutf7_encode(d_fuzz_net_sink_open(&sink,
                                                 D_FUZZ_NET_KEPT),
                            _input->text) == D_IMAP_OK)
    {
        d_fuzz_net_expect(
            (d_imap_mutf7_decode(d_fuzz_net_sink_open(&back,
                                                      D_FUZZ_NET_KEPT),
                                 d_fuzz_net_sink_text(&sink)) == D_IMAP_OK),
            "a name that is encoded is decoded");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_sink_text(&back),
                                          _input->text),
                          "to what it was");
    }

    if (d_imap_mutf7_decode(d_fuzz_net_sink_open(&sink,
                                                 D_FUZZ_NET_KEPT),
                            _input->text) == D_IMAP_OK)
    {
        d_fuzz_net_expect(
            (d_imap_mutf7_encode(d_fuzz_net_sink_open(&back,
                                                      D_FUZZ_NET_KEPT),
                                 d_fuzz_net_sink_text(&sink)) == D_IMAP_OK),
            "a name that is decoded is encoded");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_sink_text(&back),
                                          _input->text),
                          "to the one way there is to write it");
    }

    return;
}

/**
 * @brief The input as a string to write: quoted, as an astring, and as a
 *        mailbox.
 *
 * @param[in] _input  the input; its options are the writers' flags.
 */
static
void
d_fuzz_imap_written(
    const struct dj_fuzz_net_input* _input
)
{
    const uint32_t            flags = _input->options & 15u;
    enum dj_imap_string_form  form  = D_IMAP_STRING_ATOM;
    struct dj_imap_lexer      lexer = {0};
    struct dj_imap_token      token = {0};
    struct dj_fuzz_net_sink   sink  = {0};
    struct dj_fuzz_net_sink   back  = {0};

    (void)d_imap_quoted_unescape(d_fuzz_net_sink_open(&sink,
                                                      _input->room),
                                 _input->text);
    (void)d_imap_mailbox_write(d_fuzz_net_sink_open(&sink,
                                                    D_FUZZ_NET_KEPT),
                               _input->text,
                               flags,
                               &form);

    if (d_imap_quoted_write(d_fuzz_net_sink_open(&sink,
                                                 D_FUZZ_NET_KEPT),
                            _input->text,
                            flags & 1u) == D_IMAP_OK)
    {
        d_imap_lexer_init(&lexer,
                          d_fuzz_net_sink_text(&sink));
        d_fuzz_net_expect( ( (d_imap_lexer_next(&lexer,
                                                0u,
                                                &token) == D_IMAP_OK) &&
                             (token.kind == D_IMAP_TOKEN_QUOTED) ),
                          "a quoted string that is written is one token");
        d_fuzz_net_expect(
            (d_imap_string_decode(d_fuzz_net_sink_open(&back,
                                                       D_FUZZ_NET_KEPT),
                                  &token) == D_IMAP_OK),
            "which is decoded");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_sink_text(&back),
                                          _input->text),
                          "to what it was");
    }

    // a literal is written in two parts, with the server's word between them
    if ( (d_imap_astring_write(d_fuzz_net_sink_open(&sink,
                                                    D_FUZZ_NET_KEPT),
                               _input->text,
                               flags & 7u,
                               &form) == D_IMAP_OK) &&
         ( (form == D_IMAP_STRING_ATOM) ||
           (form == D_IMAP_STRING_QUOTED) ) )
    {
        d_imap_lexer_init(&lexer,
                          d_fuzz_net_sink_text(&sink));
        d_fuzz_net_expect((d_imap_lexer_next(&lexer,
                                             D_IMAP_LEX_ASTRING,
                                             &token) == D_IMAP_OK),
                          "an astring that is written is a token");
    }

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
                               D_FUZZ_IMAP_MOST))
    {
        return 0;
    }

    d_fuzz_imap_response(&input);
    d_fuzz_imap_seqset(&input);
    d_fuzz_imap_date(&input);
    d_fuzz_imap_tokens(&input);
    d_fuzz_imap_mutf7(&input);
    d_fuzz_imap_written(&input);
    d_fuzz_net_input_free(&input);

    return 0;
}
