/*******************************************************************************
* djinterp [net]                                                    codec_fuzz.c
*
* A fuzz harness for net's codecs: base64, hexadecimal, and lines.
*   What is encoded must decode to what it was, in every alphabet. A text is
* split into its lines whole, and fed in pieces to a buffer that may be
* smaller than a line: each line must lie in what was given, and the lines
* come to an end.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/codec/codec_fuzz.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // memcpy
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec.h"  // under test
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x00\x28" "aGVsbG8="),
    D_FUZZ_NET_SEED("\x02\x28" "aGVs\r\nbG8"),
    D_FUZZ_NET_SEED("\x0D\x28" "-_+/,=="),
    D_FUZZ_NET_SEED("\x02\x28" "68656C6c6f"),
    D_FUZZ_NET_SEED("\x03\x28" "line one\r\nline two\nthree\r\r\n"),
    D_FUZZ_NET_SEED("\x00\x04" "longer than the buffer\r\n\r\nx\n"),
    D_FUZZ_NET_SEED("\x04\x28" "\0\xFF\x10\n\0")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief The input as bytes to encode in base64, and as base64 to decode.
 *
 * @param[in] _input  the input; its options are the codec's.
 */
static
void
d_fuzz_codec_base64(
    const struct dj_fuzz_net_input* _input
)
{
    const unsigned             flags  = _input->options & 15u;
    const struct dj_pack_bytes bytes  = { _input->bytes, _input->size };
    const size_t               need   =
        d_net_base64_encoded_length(_input->size,
                                    flags);
    char* const                text   = d_fuzz_net_room(need + 1u);
    uint8_t* const             back   = d_fuzz_net_room(_input->size);
    char* const                tight  = d_fuzz_net_room(_input->room);
    size_t                     length = 0u;
    size_t                     size   = 0u;

    if (d_net_base64_encode(bytes,
                            flags,
                            text,
                            need + 1u,
                            &length) == D_NET_CODEC_OK)
    {
        d_fuzz_net_expect((length == need),
                          "base64 is as long as it was said to be");
        d_fuzz_net_expect((d_net_base64_decode(d_fuzz_net_text(text,
                                                               length),
                                               flags,
                                               back,
                                               _input->size,
                                               &size) == D_NET_CODEC_OK),
                          "base64 that is encoded is decoded");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_text(back,
                                                          size),
                                          _input->text),
                          "to what it was");
    }

    // room for a part of it at most, and the input as the text
    (void)d_net_base64_encode(bytes,
                              flags,
                              tight,
                              _input->room,
                              &length);
    (void)d_net_base64_decode(_input->text,
                              flags,
                              tight,
                              _input->room,
                              &size);
    free(tight);
    free(back);
    free(text);

    return;
}

/**
 * @brief The input as bytes to encode in hexadecimal, and as digits to decode.
 *
 * @param[in] _input  the input; its options choose the digits' case.
 */
static
void
d_fuzz_codec_hex(
    const struct dj_fuzz_net_input* _input
)
{
    const unsigned             flags  = _input->options & 1u;
    const struct dj_pack_bytes bytes  = { _input->bytes, _input->size };
    const size_t               need   = (2u * _input->size) + 1u;
    char* const                text   = d_fuzz_net_room(need);
    uint8_t* const             back   = d_fuzz_net_room(_input->size);
    char* const                tight  = d_fuzz_net_room(_input->room);
    size_t                     length = 0u;
    size_t                     size   = 0u;

    if (d_net_hex_encode(bytes,
                         flags,
                         text,
                         need,
                         &length) == D_NET_CODEC_OK)
    {
        d_fuzz_net_expect((d_net_hex_decode(d_fuzz_net_text(text,
                                                            length),
                                            back,
                                            _input->size,
                                            &size) == D_NET_CODEC_OK),
                          "digits that are encoded are decoded");
        d_fuzz_net_expect(d_fuzz_net_same(d_fuzz_net_text(back,
                                                          size),
                                          _input->text),
                          "to what they were");
    }

    // room for a part of it at most, and the input as the digits
    (void)d_net_hex_encode(bytes,
                           flags,
                           tight,
                           _input->room,
                           &length);
    (void)d_net_hex_decode(_input->text,
                           tight,
                           _input->room,
                           &size);
    free(tight);
    free(back);
    free(text);

    return;
}

/**
 * @brief The input as a text whose lines are found where they stand.
 *
 * @param[in] _input  the input; its options say where one line is looked for.
 */
static
void
d_fuzz_codec_lines(
    const struct dj_fuzz_net_input* _input
)
{
    struct dj_pack_text cursor = _input->text;
    struct dj_pack_text line   = {0};
    struct dj_net_line  found  = {0};
    size_t              total  = 0u;
    size_t              rounds = 0u;

    // each line, in order
    while (d_net_line_next(&cursor,
                           &line))
    {
        ++rounds;
        total += line.length;
        d_fuzz_net_expect(d_fuzz_net_within(line,
                                            _input->text),
                          "a line is in the text");
        d_fuzz_net_expect((rounds <= _input->size + 1u),
                          "the lines come to an end");
    }

    d_fuzz_net_expect((total <= _input->size),
                      "the lines are no longer than the text");
    d_fuzz_net_expect(d_fuzz_net_within(d_net_line_chomp(_input->text),
                                        _input->text),
                      "a text with its line's end cut off is in the text");
    (void)d_net_line_has_break(_input->text);
    (void)d_net_line_is_clean(_input->text);

    if (d_net_line_find(_input->text,
                        _input->options,
                        &found))
    {
        d_fuzz_net_expect(d_fuzz_net_within(found.text,
                                            _input->text),
                          "a line that is found is in the text");
    }

    return;
}

/**
 * @brief The input fed in pieces to a line buffer, which gives back its lines.
 *
 * @param[in] _input  the input; its room says how large the buffer is, its
 *                    options how large a piece.
 */
static
void
d_fuzz_codec_line_buffer(
    const struct dj_fuzz_net_input* _input
)
{
    const size_t              capacity = (_input->room % 64u) + 2u;
    const size_t              piece    = (_input->options & 7u) + 1u;
    char* const               storage  = d_fuzz_net_room(capacity);
    const struct dj_pack_text held     = { storage, capacity };
    struct dj_net_line_buffer buffer   = {0};
    struct dj_net_line        line     = {0};
    size_t                    at       = 0u;
    bool                      more     = true;

    d_net_line_buffer_init(&buffer,
                           capacity);

    // a line, where there is one; otherwise another piece
    for (size_t round = 0u; more; ++round)
    {
        const enum dj_net_line_found found = d_net_line_buffer_find(&buffer,
                                                                    storage,
                                                                    &line);

        d_fuzz_net_expect((round < 4u * _input->size + 16u),
                          "the buffer comes to an end");

        if (found == D_NET_LINE_FOUND)
        {
            d_fuzz_net_expect(d_fuzz_net_within(line.text,
                                                held),
                              "a line is in the buffer");
            d_fuzz_net_expect((line.size <= capacity),
                              "and no longer than it");
            d_net_line_buffer_consume(&buffer,
                                      line.size);

            continue;
        }

        // full of one line: what is held of it is taken
        if (found == D_NET_LINE_FULL)
        {
            d_fuzz_net_expect(
                d_fuzz_net_within(d_net_line_buffer_spill(&buffer,
                                                          storage),
                                  held),
                "what is spilled is in the buffer");
        }

        size_t      room = 0u;
        char* const into = d_net_line_buffer_room(&buffer,
                                                  storage,
                                                  &room);

        room = (room < piece) ? room : piece;
        room = (room < _input->size - at) ? room : _input->size - at;
        d_fuzz_net_expect(d_fuzz_net_within(d_fuzz_net_text(into,
                                                            room),
                                            held),
                          "the room is in the buffer");
        more = (at < _input->size);

        if (room > 0u)
        {
            memcpy(into,
                   _input->bytes + at,
                   room);
            at += room;
            d_net_line_buffer_commit(&buffer,
                                     room);
        }
    }

    free(storage);

    return;
}

/*
LLVMFuzzerTestOneInput
  Every codec reads the whole input.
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

    d_fuzz_codec_base64(&input);
    d_fuzz_codec_hex(&input);
    d_fuzz_codec_lines(&input);
    d_fuzz_codec_line_buffer(&input);
    d_fuzz_net_input_free(&input);

    return 0;
}
