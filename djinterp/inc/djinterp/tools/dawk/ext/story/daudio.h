/*******************************************************************************
* djinterp [tools]                                                      daudio.h
*
* What an audio file is, read from its bytes: its format, its sample rate,
* its channels, how many samples it holds, and how long it plays.
*   A story records a clip's length where its timeline shows it, so a clip
* replaced or added must be measured the way the authoring tool measures
* it. Two formats are read:
*     MP3   MPEG audio frames, layers I to III, MPEG 1, 2 and 2.5, after any
*           ID3v2 tag; a Xing, Info or VBRI frame first is not audio, and a
*           LAME tag in it gives the encoder's delay and padding, which are
*           not counted either - the gapless length. Measured so, the nine
*           clips of a real Storyline course give the sample counts and
*           millisecond lengths Storyline itself recorded for them.
*     WAV   RIFF WAVE, PCM or not: the data chunk over the block size.
* A file of another format, or one these cannot read, has no facts.
*   The reader opens no file: its caller reads one and hands the bytes in,
* so the same reader serves a file on disk, a part of a package and a page.
*
* HOW TO USE
* ----------
*     struct dj_audio_facts facts;
*
*     if (d_audio_facts(bytes, length, &facts))
*     {
*         printf("%s, %lu ms\n", d_audio_format_name(facts.format),
*                facts.milliseconds);
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It needs only the C library's string
* functions.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/ext/story/daudio.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_audio_format
    2.  dj_audio_facts
2.  OPERATIONS
    ----------
    1.  Reading
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_STORY_DAUDIO_H
#define DJINTERP_TOOLS_DAWK_EXT_STORY_DAUDIO_H 1

// std
#include <stdbool.h>                                  // bool
#include <stddef.h>                                   // size_t
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    dj_audio_format
//------------------------------------------------------------------------------
// dj_audio_format
//   enum: the formats read.
enum dj_audio_format
{
    D_AUDIO_UNKNOWN = 0,
    D_AUDIO_MP3,
    D_AUDIO_WAV
};

// 1.2    dj_audio_facts
//------------------------------------------------------------------------------
// dj_audio_facts
//   struct: a file's facts: its format; samples a second; channels, 1 or 2
//   for MP3; samples, each channel's, gapless where the file says how; and
//   the length, samples * 1000 / rate, truncated, as Storyline records it.
//   `frames` is an MP3's audio frames, a Xing, Info or VBRI frame left out;
//   `delay` and `padding` the samples a LAME tag says it added at either
//   end, 0 without one.
struct dj_audio_facts
{
    enum dj_audio_format format;
    unsigned long        rate;
    unsigned             channels;
    uint64_t             samples;
    unsigned long        milliseconds;
    unsigned long        frames;
    unsigned             delay;
    unsigned             padding;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Reading
//------------------------------------------------------------------------------
/**
 * @brief Reads an audio file's facts from its bytes.
 *
 * @param[in]  _bytes   the file's contents.
 * @param[in]  _length  how many bytes there are.
 * @param[out] _out     receives the facts; zeroed when there are none.
 * @return `true` when the bytes are MP3 or WAV audio with at least one
 *         sample; `false` otherwise.
 */
bool
d_audio_facts(
    const unsigned char*   _bytes,
    size_t                 _length,
    struct dj_audio_facts* _out
);

/**
 * @brief Names a format, for a reader.
 *
 * @param[in] _format  the format.
 * @return "mp3", "wav", or "" for any other.
 */
const char*
d_audio_format_name(
    enum dj_audio_format _format
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TOOLS_DAWK_EXT_STORY_DAUDIO_H
