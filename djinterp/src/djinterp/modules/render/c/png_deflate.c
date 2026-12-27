/*******************************************************************************
* djinterp [render]                                                png_deflate.c
*
*   Deflate (png_deflate.h).
*   The input is gone through once: at each place the longest run that was seen
* before, no more than 32768 bytes back, is found along a chain of the places
* whose first three bytes hash alike, and is taken unless the next place has a
* longer one. What comes of it, bytes and runs, is gathered BLOCK at a time,
* and each block written in codes made for it: how often each symbol comes
* gives its code's length, by Huffman's method, no code longer than the format
* has room for.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/png_deflate.c
* link(s):   https://www.rfc-editor.org/rfc/rfc1951
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./png_deflate.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, malloc, realloc, free
#include <string.h>   // memset
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// BLOCK
//   constant: how many bytes and runs share one set of codes.
#define BLOCK 32768u

// WINDOW, HASHES
//   constants: how far back a run may lie, and how many chains there are.
#define WINDOW 32768u
#define HASHES 32768u

// RUN_LEAST, RUN_MOST
//   constants: how short and how long a run may be.
#define RUN_LEAST 3u
#define RUN_MOST  258u

// CHAIN_MOST, RUN_ENOUGH
//   constants: how many places of a chain are tried, and how long a run ends
// the trying.
static const uint32_t CHAIN_MOST = 96u;
static const uint32_t RUN_ENOUGH = 128u;

// LITERALS, DISTANCES, LENGTHS
//   constants: how many symbols each of a block's three codes has.
#define LITERALS  286u
#define DISTANCES 30u
#define LENGTHS   19u

// dj_internal_deflate_bits
//   struct: a stream being written, bit by bit.
struct dj_internal_deflate_bits
{
    uint8_t* bytes;
    size_t   count;
    size_t   capacity;
    uint32_t held;  // the bits not yet a byte, the first lowest
    uint32_t bits;  // how many
    bool     lost;
};

// dj_internal_deflate_state
//   struct: a compression under way: the chains, and the block being gathered.
struct dj_internal_deflate_state
{
    struct dj_internal_deflate_bits out;
    // each chain's latest place and 1; 0 for none
    uint32_t                        head[HASHES];
    // the place and 1 before each on its chain
    uint32_t                        before[WINDOW];
    // a byte, or a run's length and, 16 bits up, its distance
    uint32_t                        symbols[BLOCK];
    size_t                          symbol_count;
    // how often each symbol came
    uint32_t                        literal[LITERALS];
    uint32_t                        distance[DISTANCES];
};

/**
 * @brief Writes some bits, the lowest first.
 *
 * @param[in,out] _out    the stream; lost where memory runs out.
 * @param[in]     _value  the bits.
 * @param[in]     _count  how many, up to 16.
 */
static
void
d_internal_deflate_put(
    struct dj_internal_deflate_bits* _out,
    uint32_t                         _value,
    uint32_t                         _count
)
{
    _out->held |= _value << _out->bits;
    _out->bits += _count;

    while (_out->bits >= 8u)
    {
        if (_out->count == _out->capacity)
        {
            const size_t capacity = (_out->capacity * 2u) + 1024u;
            uint8_t*     grown    = (_out->lost) ? NULL : (uint8_t*)realloc(
                _out->bytes,
                capacity);

            if (!grown)
            {
                _out->lost = true;
                _out->bits = 0u;

                return;
            }

            _out->bytes    = grown;
            _out->capacity = capacity;
        }

        _out->bytes[_out->count++] = (uint8_t)(_out->held & 0xFFu);
        _out->held               >>= 8;
        _out->bits                -= 8u;
    }

    return;
}

/**
 * @brief The symbol of a run's length, and the bits that follow it.
 *
 * @param[in]  _run    the length, RUN_LEAST to RUN_MOST.
 * @param[out] _extra  receives what follows the symbol.
 * @param[out] _bits   receives how many bits of it.
 * @return the symbol, from 257.
 *
 * Past 10, four symbols share each number of bits, and each covers twice as
 * many lengths as one of the four before.
 */
static
uint32_t
d_internal_deflate_length(
    uint32_t  _run,
    uint32_t* _extra,
    uint32_t* _bits
)
{
    const uint32_t from = _run - RUN_LEAST;
    uint32_t       bits = 0u;

    *_extra = 0u;
    *_bits  = 0u;

    // the longest has a symbol of its own
    if (_run == RUN_MOST)
    {
        return 285u;
    }

    while ((from >> bits) >= 8u)
    {
        bits += 1u;
    }

    *_bits  = bits;
    *_extra = from & ((1u << bits) - 1u);

    return 257u + (4u * bits) + (from >> bits);
}

/**
 * @brief The symbol of a run's distance, and the bits that follow it.
 *
 * @param[in]  _distance  the distance, 1 to WINDOW.
 * @param[out] _extra     receives what follows the symbol.
 * @param[out] _bits      receives how many bits of it.
 * @return the symbol: two share each number of bits.
 */
static
uint32_t
d_internal_deflate_distance(
    uint32_t  _distance,
    uint32_t* _extra,
    uint32_t* _bits
)
{
    const uint32_t from = _distance - 1u;
    uint32_t       bits = 0u;

    while ((from >> bits) >= 4u)
    {
        bits += 1u;
    }

    *_bits  = bits;
    *_extra = from & ((1u << bits) - 1u);

    return (2u * bits) + (from >> bits);
}

/**
 * @brief Gives each symbol a code's length, by Huffman's method.
 *
 * @param[in]  _often    how often each comes.
 * @param[in]  _count    how many symbols, up to LITERALS.
 * @param[in]  _most     the longest a code may be.
 * @param[out] _lengths  receives the lengths; 0 for a symbol that never comes.
 *
 * The two trees that come least often are made one until one is left; a
 * symbol's length is how many times its tree was joined. Where that is too
 * long, every count is halved, none to nothing, and it is done again: the
 * lengths draw together, and soon fit.
 */
static
void
d_internal_deflate_huffman(
    const uint32_t* _often,
    size_t          _count,
    uint32_t        _most,
    uint8_t*        _lengths
)
{
    uint32_t weight[2u * LITERALS];
    size_t   above[2u * LITERALS];
    uint32_t often[LITERALS];
    uint32_t longest = 0u;

    for (size_t at = 0u; at < _count; ++at)
    {
        often[at] = _often[at];
    }

    do
    {
        size_t made = _count;
        size_t left = 0u;

        for (size_t at = 0u; at < (2u * LITERALS); ++at)
        {
            weight[at] = (at < _count) ? often[at] : 0u;
            above[at]  = 0u;
        }

        for (size_t at = 0u; at < _count; ++at)
        {
            left += (weight[at] > 0u) ? 1u : 0u;
        }

        while (left > 1u)
        {
            size_t least  = 0u;
            size_t second = 0u;

            // the two lightest; an earlier one before one as light
            for (size_t each = 0u; each < 2u; ++each)
            {
                size_t found = made;

                for (size_t at = 0u; at < made; ++at)
                {
                    if ( (weight[at] > 0u)                 &&
                         ( (found == made) ||
                           (weight[at] < weight[found]) )  &&
                         ( (each == 0u) ||
                           (at != least) ) )
                    {
                        found = at;
                    }
                }

                least  = (each == 0u) ? found : least;
                second = found;
            }

            weight[made]   = weight[least] + weight[second];
            weight[least]  = 0u;
            weight[second] = 0u;
            above[least]   = made;
            above[second]  = made;
            made          += 1u;
            left          -= 1u;
        }

        longest = 0u;

        for (size_t at = 0u; at < _count; ++at)
        {
            uint32_t length = 0u;

            for (size_t up = above[at]; up != 0u; up = above[up])
            {
                length += 1u;
            }

            // a code of one symbol still takes a bit
            length       = ( (often[at] > 0u) &&
                             (length == 0u) ) ? 1u : length;
            longest      = (length > longest) ? length : longest;
            _lengths[at] = (uint8_t)length;
            often[at]    = (often[at] > 0u) ? ((often[at] / 2u) + 1u) : 0u;
        }
    }
    while (longest > _most);

    return;
}

/**
 * @brief Gives each symbol its code, from the codes' lengths: in order of
 *        length, then of symbol, each the next number, its first bit lowest as
 *        the stream takes them.
 *
 * @param[in]  _lengths  the lengths.
 * @param[in]  _count    how many symbols.
 * @param[out] _codes    receives the codes.
 */
static
void
d_internal_deflate_codes(
    const uint8_t* _lengths,
    size_t         _count,
    uint16_t*      _codes
)
{
    uint32_t next = 0u;

    for (uint32_t length = 1u; length <= 15u; ++length)
    {
        for (size_t at = 0u; at < _count; ++at)
        {
            if (_lengths[at] == length)
            {
                uint32_t turned = 0u;

                for (uint32_t bit = 0u; bit < length; ++bit)
                {
                    turned |= ((next >> bit) & 1u) << (length - 1u - bit);
                }

                _codes[at] = (uint16_t)turned;
                next      += 1u;
            }
        }

        next <<= 1;
    }

    return;
}

// dj_internal_deflate_token
//   struct: one symbol of how a block's codes' lengths are written: a length,
// or how many times one is said again, or 0 is.
struct dj_internal_deflate_token
{
    uint8_t symbol;
    uint8_t extra;
    uint8_t bits;
};

/**
 * @brief Writes a run of codes' lengths as symbols.
 *
 * @param[in]  _lengths  the lengths.
 * @param[in]  _count    how many.
 * @param[out] _tokens   receives the symbols; room for one a length.
 * @return how many symbols.
 */
static
size_t
d_internal_deflate_tokens(
    const uint8_t*                    _lengths,
    size_t                            _count,
    struct dj_internal_deflate_token* _tokens
)
{
    size_t made = 0u;
    size_t at   = 0u;

    while (at < _count)
    {
        const uint8_t                    length = _lengths[at];
        struct dj_internal_deflate_token token  = { 0u, 0u, 0u };
        size_t                           run    = 1u;

        while ( ((at + run) < _count) &&
                (_lengths[at + run] == length) )
        {
            run += 1u;
        }

        token.symbol = length;

        // eleven zeros or more, three or more, or a length said again three
        // times or more
        if ( (length == 0u) &&
             (run >= 11u) )
        {
            run          = (run > 138u) ? 138u : run;
            token.symbol = 18u;
            token.extra  = (uint8_t)(run - 11u);
            token.bits   = 7u;
        }
        else if ( (length == 0u) &&
                  (run >= 3u) )
        {
            token.symbol = 17u;
            token.extra  = (uint8_t)(run - 3u);
            token.bits   = 3u;
        }
        else if ( (at > 0u)                      &&
                  (_lengths[at - 1u] == length)  &&
                  (run >= 3u) )
        {
            run          = (run > 6u) ? 6u : run;
            token.symbol = 16u;
            token.extra  = (uint8_t)(run - 3u);
            token.bits   = 2u;
        }
        else
        {
            run = 1u;
        }

        _tokens[made++] = token;
        at             += run;
    }

    return made;
}

// dj_internal_deflate_book
//   struct: a block's two codes, and each symbol's length in them: those of
// bytes and runs, then those of distances.
struct dj_internal_deflate_book
{
    uint8_t  lengths[LITERALS + DISTANCES];
    uint16_t literal[LITERALS];
    uint16_t distance[DISTANCES];
};

/**
 * @brief Writes how long each of a block's codes is, which is all that is
 *        needed to make them again.
 *
 * @param[in,out] _out   the stream.
 * @param[in]     _book  the block's codes.
 *
 * The lengths are symbols of a code of their own, whose lengths are written
 * first, three bits each, in an order that leaves the rare ones last.
 */
static
void
d_internal_deflate_preface(
    struct dj_internal_deflate_bits*       _out,
    const struct dj_internal_deflate_book* _book
)
{
    static const uint8_t             ORDER[LENGTHS] =
        { 16u, 17u, 18u, 0u, 8u, 7u, 9u, 6u, 10u, 5u,
          11u, 4u, 12u, 3u, 13u, 2u, 14u, 1u, 15u };
    struct dj_internal_deflate_token tokens[LITERALS + DISTANCES];
    uint32_t                         often[LENGTHS] = { 0u };
    // filled before it is read
    uint8_t shape[LENGTHS];
    // filled where shape is not 0
    uint16_t     codes[LENGTHS];
    size_t       written = LENGTHS;
    const size_t count   = d_internal_deflate_tokens(_book->lengths,
                                                     LITERALS + DISTANCES,
                                                     tokens);

    for (size_t at = 0u; at < count; ++at)
    {
        often[tokens[at].symbol] += 1u;
    }

    d_internal_deflate_huffman(often,
                               LENGTHS,
                               7u,
                               shape);
    d_internal_deflate_codes(shape,
                             LENGTHS,
                             codes);

    while ( (written > 4u) &&
            (shape[ORDER[written - 1u]] == 0u) )
    {
        written -= 1u;
    }

    d_internal_deflate_put(_out,
                           LITERALS - 257u,
                           5u);
    d_internal_deflate_put(_out,
                           DISTANCES - 1u,
                           5u);
    d_internal_deflate_put(_out,
                           (uint32_t)written - 4u,
                           4u);

    for (size_t at = 0u; at < written; ++at)
    {
        d_internal_deflate_put(_out,
                               shape[ORDER[at]],
                               3u);
    }

    for (size_t at = 0u; at < count; ++at)
    {
        d_internal_deflate_put(_out,
                               codes[tokens[at].symbol],
                               shape[tokens[at].symbol]);
        d_internal_deflate_put(_out,
                               tokens[at].extra,
                               tokens[at].bits);
    }

    return;
}

/**
 * @brief Writes the block gathered, and begins another.
 *
 * @param[in,out] _state  the state.
 * @param[in]     _last   whether it is the stream's last.
 */
static
void
d_internal_deflate_block(
    struct dj_internal_deflate_state* _state,
    bool                              _last
)
{
    struct dj_internal_deflate_bits* out = &_state->out;
    struct dj_internal_deflate_book  book;  // filled before it is read

    // the block's own end is a symbol, and a code of no distances has one
    _state->literal[256] = 1u;
    _state->distance[0] += (_state->distance[0] == 0u) ? 1u : 0u;
    d_internal_deflate_huffman(_state->literal,
                               LITERALS,
                               15u,
                               book.lengths);
    d_internal_deflate_huffman(_state->distance,
                               DISTANCES,
                               15u,
                               book.lengths + LITERALS);
    d_internal_deflate_codes(book.lengths,
                             LITERALS,
                             book.literal);
    d_internal_deflate_codes(book.lengths + LITERALS,
                             DISTANCES,
                             book.distance);

    // whether it is the last, that its codes are its own, and the codes
    d_internal_deflate_put(out,
                           (_last) ? 1u : 0u,
                           1u);
    d_internal_deflate_put(out,
                           2u,
                           2u);
    d_internal_deflate_preface(out,
                               &book);

    for (size_t at = 0u; at < _state->symbol_count; ++at)
    {
        const uint32_t value    = _state->symbols[at] & 0xFFFFu;
        const uint32_t distance = _state->symbols[at] >> 16;
        uint32_t       extra    = 0u;
        uint32_t       bits     = 0u;

        if (distance == 0u)
        {
            d_internal_deflate_put(out,
                                   book.literal[value],
                                   book.lengths[value]);

            continue;
        }

        const uint32_t run = d_internal_deflate_length(value,
                                                       &extra,
                                                       &bits);

        d_internal_deflate_put(out,
                               book.literal[run],
                               book.lengths[run]);
        d_internal_deflate_put(out,
                               extra,
                               bits);

        const uint32_t back = d_internal_deflate_distance(distance,
                                                          &extra,
                                                          &bits);

        d_internal_deflate_put(out,
                               book.distance[back],
                               book.lengths[LITERALS + back]);
        d_internal_deflate_put(out,
                               extra,
                               bits);
    }

    d_internal_deflate_put(out,
                           book.literal[256],
                           book.lengths[256]);
    memset(_state->literal,
           0,
           sizeof(_state->literal));
    memset(_state->distance,
           0,
           sizeof(_state->distance));
    _state->symbol_count = 0u;

    return;
}

/**
 * @brief Gathers a byte or a run, and writes the block it fills.
 *
 * @param[in,out] _state     the state.
 * @param[in]     _value     the byte, or the run's length.
 * @param[in]     _distance  how far back the run lies; 0 for a byte.
 */
static
void
d_internal_deflate_gather(
    struct dj_internal_deflate_state* _state,
    uint32_t                          _value,
    uint32_t                          _distance
)
{
    uint32_t extra = 0u;
    uint32_t bits  = 0u;

    if (_state->symbol_count == BLOCK)
    {
        d_internal_deflate_block(_state,
                                 false);
    }

    _state->symbols[_state->symbol_count++] = _value | (_distance << 16);

    if (_distance == 0u)
    {
        _state->literal[_value] += 1u;

        return;
    }

    _state->literal[d_internal_deflate_length(_value,
                                              &extra,
                                              &bits)]       += 1u;
    _state->distance[d_internal_deflate_distance(_distance,
                                                 &extra,
                                                 &bits)] += 1u;

    return;
}

/**
 * @brief Puts a place on the chain of its first three bytes.
 *
 * @param[in,out] _state  the state.
 * @param[in]     _in     the input.
 * @param[in]     _count  its length.
 * @param[in]     _at     the place.
 * @return the place and 1 that was the chain's latest before; 0 for none, or
 *         where there are not three bytes left.
 */
static
uint32_t
d_internal_deflate_note(
    struct dj_internal_deflate_state* _state,
    const uint8_t*                    _in,
    size_t                            _count,
    size_t                            _at
)
{
    if ((_count - _at) < RUN_LEAST)
    {
        return 0u;
    }

    const uint32_t three  =
        ((uint32_t)_in[_at] << 16) | ((uint32_t)_in[_at + 1u] << 8) |
        (uint32_t)_in[_at + 2u];
    const uint32_t hash   = (three * 0x9E3779B1u) >> 17;
    const uint32_t latest = _state->head[hash];

    _state->before[_at % WINDOW] = latest;
    _state->head[hash]           = (uint32_t)_at + 1u;

    return latest;
}

/**
 * @brief Finds the longest run at a place that was seen before, and puts the
 *        place on its chain.
 *
 * @param[in,out] _state     the state.
 * @param[in]     _in        the input.
 * @param[in]     _count     its length.
 * @param[in]     _at        the place.
 * @param[out]    _distance  receives how far back the run lies.
 * @return the run's length; 0 where there is none.
 *
 * Distances are kept in 16 bits, so the farthest is one short of the window.
 */
static
uint32_t
d_internal_deflate_find(
    struct dj_internal_deflate_state* _state,
    const uint8_t*                    _in,
    size_t                            _count,
    size_t                            _at,
    uint32_t*                         _distance
)
{
    const size_t   left = _count - _at;
    const uint32_t most = (left < RUN_MOST) ? (uint32_t)left : RUN_MOST;
    uint32_t       next = d_internal_deflate_note(_state,
                                                  _in,
                                                  _count,
                                                  _at);
    uint32_t       best = 0u;

    *_distance = 0u;

    for (uint32_t tried = 0u; ( (next != 0u)          &&
                                (tried < CHAIN_MOST)  &&
                                (best < RUN_ENOUGH) ); ++tried)
    {
        const size_t place = next - 1u;
        uint32_t     run   = 0u;

        // too far back, or written over by a later place
        if ( (place >= _at) ||
             ((_at - place) >= WINDOW) )
        {
            break;
        }

        // only one that goes on where the best so far ends can be longer
        if ( (best < most) &&
             (_in[place + best] == _in[_at + best]) )
        {
            while ( (run < most) &&
                    (_in[place + run] == _in[_at + run]) )
            {
                run += 1u;
            }
        }

        if (run > best)
        {
            best       = run;
            *_distance = (uint32_t)(_at - place);
        }

        next = _state->before[place % WINDOW];
    }

    return (best >= RUN_LEAST) ? best : 0u;
}


//==============================================================================
// 2.  COMPRESSING
//==============================================================================

/**
 * @brief Goes through the input, gathering bytes and runs.
 *
 * @param[in,out] _state  the state.
 * @param[in]     _in     the input.
 * @param[in]     _count  its length.
 *
 * A run waits a place, in case the next has a longer one; the bytes of one
 * taken are still put on their chains. None waits at the end: the last two
 * places have no room for one.
 */
static
void
d_internal_deflate_input(
    struct dj_internal_deflate_state* _state,
    const uint8_t*                    _in,
    size_t                            _count
)
{
    uint32_t held          = 0u;  // the run that waits
    uint32_t held_distance = 0u;

    for (size_t at = 0u; at < _count; ++at)
    {
        uint32_t       distance = 0u;
        const uint32_t run      = d_internal_deflate_find(_state,
                                                          _in,
                                                          _count,
                                                          at,
                                                          &distance);

        if ( (held > 0u) &&
             (held >= run) )
        {
            // the one that waited is taken, from the place before this
            d_internal_deflate_gather(_state,
                                      held,
                                      held_distance);

            for (uint32_t skipped = 2u; skipped < held; ++skipped)
            {
                at += 1u;
                (void)d_internal_deflate_note(_state,
                                              _in,
                                              _count,
                                              at);
            }

            held = 0u;

            continue;
        }

        // the place before is a byte: this one's run is longer
        if (held > 0u)
        {
            d_internal_deflate_gather(_state,
                                      _in[at - 1u],
                                      0u);
        }

        held          = run;
        held_distance = distance;

        if (run == 0u)
        {
            d_internal_deflate_gather(_state,
                                      _in[at],
                                      0u);
        }
    }

    return;
}

/*
d_png_internal_deflate
  The stream begins with zlib's two bytes and ends with the sum it checks the
input by, taken 5552 bytes at a time: as many as cannot carry it past 32 bits.
*/
uint8_t*
d_png_internal_deflate(
    const uint8_t* _in,
    size_t         _count,
    size_t*        _size
)
{
    struct dj_internal_deflate_state* state =
        (struct dj_internal_deflate_state*)calloc(
            1u,
            sizeof(struct dj_internal_deflate_state));
    uint32_t                          a     = 1u;
    uint32_t                          b     = 0u;

    // a place is kept in 32 bits
    if ( (!state) ||
         (_count >= 0xFFFFFFFEu) )
    {
        free(state);

        return NULL;
    }

    d_internal_deflate_put(&state->out,
                           0x78u,
                           8u);
    d_internal_deflate_put(&state->out,
                           0x9Cu,
                           8u);
    d_internal_deflate_input(state,
                             _in,
                             _count);
    d_internal_deflate_block(state,
                             true);
    d_internal_deflate_put(&state->out,
                           0u,
                           (8u - state->out.bits) % 8u);

    for (size_t at = 0u; at < _count; )
    {
        const size_t end = ((_count - at) > 5552u) ? (at + 5552u) : _count;

        for (; at < end; ++at)
        {
            a += _in[at];
            b += a;
        }

        a %= 65521u;
        b %= 65521u;
    }

    d_internal_deflate_put(&state->out,
                           b >> 8,
                           8u);
    d_internal_deflate_put(&state->out,
                           b & 0xFFu,
                           8u);
    d_internal_deflate_put(&state->out,
                           a >> 8,
                           8u);
    d_internal_deflate_put(&state->out,
                           a & 0xFFu,
                           8u);

    uint8_t* bytes = state->out.bytes;

    *_size = state->out.count;

    if (state->out.lost)
    {
        free(bytes);
        bytes = NULL;
    }

    free(state);

    return bytes;
}
