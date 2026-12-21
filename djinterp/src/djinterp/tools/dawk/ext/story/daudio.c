/*******************************************************************************
* djinterp [tools]                                                      daudio.c
*
* Definitions for the declarations in daudio.h.
*   An MP3 is walked frame by frame from its first frame, which is the first
* header whose frame is followed by another header, or by the end: a
* header's eleven sync bits occur by chance in tags and data, and a second
* header where the first frame ends is what tells a frame from chance. Junk
* between frames is skipped the same way; what follows the last frame (an
* ID3v1 or APE tag) is not a frame, and ends the walk. A frame cut short at
* the end is not counted.
*   Nothing here opens a file or allocates: the bytes are the caller's.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/ext/story/daudio.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/daudio.h"  // corresponding header
// std
#include <string.h>  // memcmp, memset


//==============================================================================
// 1.  MPEG FRAMES
//==============================================================================

// dj_internal_frame
//   struct: one MPEG audio frame header, read: its MPEG version (3 for 1, 2
//   for 2, 0 for 2.5), its layer, its sample rate, its size in bytes, the
//   samples it holds, its channels, and where its side information ends,
//   from the frame's start - which is where a Xing or Info tag would begin.
struct dj_internal_frame
{
    unsigned      version;
    unsigned      layer;
    unsigned long rate;
    size_t        size;
    unsigned      samples;
    unsigned      channels;
    size_t        info;
};

// dj_internal_bitrates
//   constant: kilobits a second by [MPEG 1 or not][layer - 1][index].
static const unsigned dj_internal_bitrates[2][3][16] =
{
    {   // MPEG 2 and 2.5
        { 0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256,
          0 },
        { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0 },
        { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0 }
    },
    {   // MPEG 1
        { 0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416,
          448, 0 },
        { 0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384,
          0 },
        { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320,
          0 }
    }
};

// dj_internal_rates
//   constant: samples a second by [version][index], version as the header
//   writes it.
static const unsigned long dj_internal_rates[4][3] =
{
    { 11025, 12000, 8000 },   // MPEG 2.5
    { 0, 0, 0 },              // reserved
    { 22050, 24000, 16000 },  // MPEG 2
    { 44100, 48000, 32000 }   // MPEG 1
};

/**
 * @brief Reads the frame header at _at; false where there is none: no sync, a
 *        reserved version, layer or rate, a free or bad bitrate.
 *
 * @param[in]  _bytes   the file's bytes.
 * @param[in]  _length  how many there are.
 * @param[in]  _at      where to read.
 * @param[out] _out     receives the frame's facts.
 * @return true for a frame; false where there is none.
 */
static
bool
d_internal_frame(
    const unsigned char*      _bytes,
    size_t                    _length,
    size_t                    _at,
    struct dj_internal_frame* _out
)
{
    // four bytes, beginning with the sync
    if ( ( (_at + 4u) > _length )  ||
         (_bytes[_at] != 0xFFu)    ||
         ( (_bytes[_at + 1u] & 0xE0u) != 0xE0u ) )
    {
        return false;
    }

    const unsigned version = (_bytes[_at + 1u] >> 3) & 3u;
    const unsigned coded   = (_bytes[_at + 1u] >> 1) & 3u;
    const bool     crc     = ((_bytes[_at + 1u] & 1u) == 0u);
    const unsigned index   = (_bytes[_at + 2u] >> 4) & 15u;
    const unsigned rated   = (_bytes[_at + 2u] >> 2) & 3u;
    const unsigned padding = (_bytes[_at + 2u] >> 1) & 1u;
    const unsigned mode    = (_bytes[_at + 3u] >> 6) & 3u;

    // reserved, free or bad: no frame of ours
    if ( (version == 1u)  ||
         (coded == 0u)    ||
         (index == 0u)    ||
         (index == 15u)   ||
         (rated == 3u) )
    {
        return false;
    }

    const unsigned      layer = 4u - coded;
    const bool          one   = (version == 3u);
    const unsigned long rate  = dj_internal_rates[version][rated];
    const unsigned long bits  =
        (unsigned long)dj_internal_bitrates[one ? 1 : 0][layer - 1u][index] *
        1000ul;

    _out->version  = version;
    _out->layer    = layer;
    _out->rate     = rate;
    _out->channels = (mode == 3u) ? 1u : 2u;

    // its size and its samples, by layer
    if (layer == 1u)
    {
        _out->size    = (size_t)(((12ul * bits) / rate) + padding) * 4u;
        _out->samples = 384u;
    }
    else if (layer == 2u)
    {
        _out->size    = (size_t)((144ul * bits) / rate) + padding;
        _out->samples = 1152u;
    }
    else
    {
        _out->size    = (size_t)(((one ? 144ul : 72ul) * bits) / rate) +
                        padding;
        _out->samples = one ? 1152u : 576u;
    }

    // the side information of layer III, after the header and any CRC
    _out->info = 4u + (crc ? 2u : 0u) +
                 ( (layer != 3u) ? 0u
                   : (one)        ? ((mode == 3u) ? 17u : 32u)
                                  : ((mode == 3u) ? 9u : 17u) );

    return (_out->size >= 4u);
}

/**
 * @brief Whether two frames are of one stream: version, layer and rate.
 *
 * @param[in] _a  the one frame.
 * @param[in] _b  the other.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_alike(
    const struct dj_internal_frame* _a,
    const struct dj_internal_frame* _b
)
{
    return ( (_a->version == _b->version)  &&
             (_a->layer == _b->layer)      &&
             (_a->rate == _b->rate) );
}

/**
 * @brief Whether a frame is at _at and is followed by another of its stream, or
 *        by the end of the bytes: a frame, not chance.
 *
 * @param[in]  _bytes   the file's bytes.
 * @param[in]  _length  how many there are.
 * @param[in]  _at      the offset where it starts.
 * @param[out] _out     receives the facts.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_settled(
    const unsigned char*      _bytes,
    size_t                    _length,
    size_t                    _at,
    struct dj_internal_frame* _out
)
{
    struct dj_internal_frame next = {0};

    // a header whose frame fits
    if ( (!d_internal_frame(_bytes,
                            _length,
                            _at,
                            _out)) ||
         ( (_at + _out->size) > _length ) )
    {
        return false;
    }

    // at the end, or before another of its stream
    return ( ( (_at + _out->size) == _length ) ||
             ( (d_internal_frame(_bytes,
                                 _length,
                                 _at + _out->size,
                                 &next)) &&
               (d_internal_alike(_out,
                                 &next)) ) );
}

/**
 * @brief Reads a big-endian 32-bit word.
 *
 * @param[in] _at  the word.
 * @return its value.
 */
static
unsigned long
d_internal_big(
    const unsigned char* _at
)
{
    return ((unsigned long)_at[0] << 24) | ((unsigned long)_at[1] << 16) |
           ((unsigned long)_at[2] << 8) | (unsigned long)_at[3];
}

/**
 * @brief Where the audio begins: past every ID3v2 tag at the front.
 *
 * @param[in] _bytes   the file's bytes.
 * @param[in] _length  how many there are.
 * @return the place.
 */
static
size_t
d_internal_after_id3(
    const unsigned char* _bytes,
    size_t               _length
)
{
    size_t at = 0;

    // each tag: "ID3", version, flags, a 28-bit size, a footer by flag
    while ( ( (at + 10u) <= _length ) &&
            (memcmp(&_bytes[at],
                    "ID3",
                    3u) == 0) )
    {
        const size_t size = ((size_t)(_bytes[at + 6u] & 0x7Fu) << 21) |
                            ((size_t)(_bytes[at + 7u] & 0x7Fu) << 14) |
                            ((size_t)(_bytes[at + 8u] & 0x7Fu) << 7) |
                            (size_t)(_bytes[at + 9u] & 0x7Fu);

        at += 10u + size + ((_bytes[at + 5u] & 0x10u) ? 10u : 0u);
    }

    return (at < _length) ? at : _length;
}

/**
 * @brief A LAME tag's encoder delay and padding, from the tag's start, where
 *        its encoder's name looks like one; false where it does not.
 *
 * @param[in]  _bytes    the file's bytes.
 * @param[in]  _length   how many there are.
 * @param[in]  _at       where the tag starts.
 * @param[out] _delay    receives the encoder's delay, in samples.
 * @param[out] _padding  receives the padding, in samples.
 * @return true where the tag looks like LAME's; false otherwise.
 */
static
bool
d_internal_lame(
    const unsigned char* _bytes,
    size_t               _length,
    size_t               _at,
    unsigned*            _delay,
    unsigned*            _padding
)
{
    // the tag: an encoder's name, then 20 more bytes to the two lengths
    if ( (_at + 24u) > _length )
    {
        return false;
    }

    for (size_t k = 0; k < 4u; ++k)
    {
        const unsigned char c = _bytes[_at + k];

        // a name: printable, a letter first
        if ( (c < 0x20u)  ||
             (c > 0x7Eu)  ||
             ( (k == 0u) &&
               (!( ( (c >= 'A') &&
                     (c <= 'Z') ) ||
                   ( (c >= 'a') &&
                     (c <= 'z') ) )) ) )
        {
            return false;
        }
    }

    *_delay   = ((unsigned)_bytes[_at + 21u] << 4) |
                ((unsigned)_bytes[_at + 22u] >> 4);
    *_padding = (((unsigned)_bytes[_at + 22u] & 15u) << 8) |
                (unsigned)_bytes[_at + 23u];

    return true;
}

/**
 * @brief An MP3's facts: its first frame found, a Xing, Info or VBRI frame set
 *        aside, every frame after counted.
 *
 * @param[in]  _bytes   the file's bytes.
 * @param[in]  _length  how many there are.
 * @param[out] _out     receives the facts.
 * @return true when it is an MP3 with samples; false otherwise.
 *
 * Long as an MP3's first frame, its Xing, Info or VBRI frame and every frame
 * after are each read in turn.
 */
static
bool
d_internal_mp3(
    const unsigned char*   _bytes,
    size_t                 _length,
    struct dj_audio_facts* _out
)
{
    struct dj_internal_frame first = {0};
    size_t                   at    = d_internal_after_id3(_bytes,
                                                          _length);
    bool                     found = false;

    // the first frame: the first header a second confirms
    while ( (!found) &&
            ( (at + 4u) <= _length ) )
    {
        found = d_internal_settled(_bytes,
                                   _length,
                                   at,
                                   &first);
        at   += (found) ? 0u : 1u;
    }

    if (!found)
    {
        return false;
    }

    bool     tagged  = false;
    bool     lame    = false;
    unsigned delay   = 0;
    unsigned padding = 0;

    // a Xing or Info frame, at the end of layer III's side information
    if ( (first.layer == 3u)                    &&
         ( (at + first.info + 8u) <= _length )  &&
         ( (memcmp(&_bytes[at + first.info],
                   "Xing",
                   4u) == 0) ||
           (memcmp(&_bytes[at + first.info],
                   "Info",
                   4u) == 0) ) )
    {
        const unsigned long flags = d_internal_big(&_bytes[at + first.info +
                                                           4u]);
        size_t              tag   = at + first.info + 8u;

        // past its fields: frames, bytes, table, quality, as flagged
        tag += (flags & 1u) ? 4u : 0u;
        tag += (flags & 2u) ? 4u : 0u;
        tag += (flags & 4u) ? 100u : 0u;
        tag += (flags & 8u) ? 4u : 0u;

        tagged = true;
        lame   = d_internal_lame(_bytes,
                                 _length,
                                 tag,
                                 &delay,
                                 &padding);
    }
    // a VBRI frame, 32 bytes after the header
    else if ( ( (at + 36u + 4u) <= _length ) &&
              (memcmp(&_bytes[at + 36u],
                      "VBRI",
                      4u) == 0) )
    {
        tagged = true;
    }

    unsigned long frames = 0;
    unsigned      most   = first.channels;

    // every frame, junk between them skipped
    while ( (at + 4u) <= _length )
    {
        struct dj_internal_frame each = {0};

        if ( (d_internal_frame(_bytes,
                               _length,
                               at,
                               &each))  &&
             (d_internal_alike(&first,
                               &each))  &&
             ( (at + each.size) <= _length ) )
        {
            frames++;
            most = (each.channels > most) ? each.channels : most;
            at  += each.size;

            continue;
        }

        // junk: the next frame a second confirms, or the end
        size_t next = at + 1u;

        while ( ( (next + 4u) <= _length ) &&
                ( (!d_internal_settled(_bytes,
                                       _length,
                                       next,
                                       &each)) ||
                  (!d_internal_alike(&first,
                                     &each)) ) )
        {
            next++;
        }

        if ( (next + 4u) > _length )
        {
            break;
        }

        at = next;
    }

    // the tag frame is not audio
    if ( (tagged) &&
         (frames > 0u) )
    {
        frames--;
    }

    unsigned long long samples = (unsigned long long)frames *
                                 (unsigned long long)first.samples;

    // the encoder's delay and padding are not the clip's
    if ( (lame) &&
         ( (unsigned long long)delay + padding < samples ) )
    {
        samples -= (unsigned long long)delay + padding;
    }
    else
    {
        delay   = 0;
        padding = 0;
    }

    _out->format       = D_AUDIO_MP3;
    _out->rate         = first.rate;
    _out->channels     = most;
    _out->samples      = samples;
    _out->frames       = frames;
    _out->delay        = delay;
    _out->padding      = padding;
    _out->milliseconds = (unsigned long)((samples * 1000ull) / first.rate);

    return (samples > 0u);
}


//==============================================================================
// 2.  RIFF WAVE
//==============================================================================

/**
 * @brief Reads a little-endian word of up to 4 bytes.
 *
 * @param[in] _at    the word.
 * @param[in] _size  how many bytes.
 * @return its value.
 */
static
unsigned long
d_internal_little(
    const unsigned char* _at,
    size_t               _size
)
{
    unsigned long value = 0;

    for (size_t k = _size; k > 0u; --k)
    {
        value = (value << 8) | _at[k - 1u];
    }

    return value;
}

/**
 * @brief A RIFF WAVE file's facts: its fmt chunk and its data chunk's size.
 *
 * @param[in]  _bytes   the file's bytes.
 * @param[in]  _length  how many there are.
 * @param[out] _out     receives the facts.
 * @return true when it is a WAVE file with samples; false otherwise.
 */
static
bool
d_internal_wav(
    const unsigned char*   _bytes,
    size_t                 _length,
    struct dj_audio_facts* _out
)
{
    // RIFF, a size, WAVE
    if ( (_length < 12u)    ||
         (memcmp(_bytes,
                 "RIFF",
                 4u) != 0)  ||
         (memcmp(&_bytes[8],
                 "WAVE",
                 4u) != 0) )
    {
        return false;
    }

    unsigned long rate     = 0;
    unsigned      channels = 0;
    unsigned long block    = 0;
    unsigned long data     = 0;
    bool          has_data = false;
    size_t        at       = 12u;

    // each chunk: its name, its size, its bytes, to an even length
    while ( (at + 8u) <= _length )
    {
        const unsigned long size = d_internal_little(&_bytes[at + 4u],
                                                     4u);

        if ( (memcmp(&_bytes[at],
                     "fmt ",
                     4u) == 0)  &&
             (size >= 16u)      &&
             ( (at + 8u + 16u) <= _length ) )
        {
            channels = (unsigned)d_internal_little(&_bytes[at + 10u],
                                                   2u);
            rate     = d_internal_little(&_bytes[at + 12u],
                                         4u);
            block    = d_internal_little(&_bytes[at + 20u],
                                         2u);
        }
        else if (memcmp(&_bytes[at],
                        "data",
                        4u) == 0)
        {
            // a data chunk cut short holds what is there
            const size_t left = _length - (at + 8u);

            data     = (size > left) ? (unsigned long)left : size;
            has_data = true;
        }

        if ( (size_t)size > (_length - (at + 8u)) )
        {
            break;
        }

        at += 8u + (size_t)size + (size & 1u);
    }

    if ( (!has_data)    ||
         (rate == 0u)   ||
         (block == 0u)  ||
         (channels == 0u) )
    {
        return false;
    }

    _out->format       = D_AUDIO_WAV;
    _out->rate         = rate;
    _out->channels     = channels;
    _out->samples      = data / block;
    _out->milliseconds = (unsigned long)((_out->samples * 1000ull) / rate);

    return (_out->samples > 0u);
}


//==============================================================================
// 3.  READING
//==============================================================================

/*
d_audio_facts
  WAV by its header, else MP3 by its frames.
*/
bool
d_audio_facts(
    const unsigned char*   _bytes,
    size_t                 _length,
    struct dj_audio_facts* _out
)
{
    // parameter validation first
    if (!_out)
    {
        return false;
    }

    memset(_out,
           0,
           sizeof(*_out));

    if (!_bytes)
    {
        return false;
    }

    // what it is not leaves no facts
    if ( (!d_internal_wav(_bytes,
                          _length,
                          _out)) &&
         (!d_internal_mp3(_bytes,
                          _length,
                          _out)) )
    {
        memset(_out,
               0,
               sizeof(*_out));

        return false;
    }

    return true;
}

/*
d_audio_format_name
  "mp3", "wav", or "".
*/
const char*
d_audio_format_name(
    enum dj_audio_format _format
)
{
    return (_format == D_AUDIO_MP3)   ? "mp3"
           : (_format == D_AUDIO_WAV) ? "wav"
                                      : "";
}
