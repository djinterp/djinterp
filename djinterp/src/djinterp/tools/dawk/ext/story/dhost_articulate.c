/*******************************************************************************
* djinterp [tools]                                            dhost_articulate.c
*
* Definitions for the declarations in dhost_articulate.h.
*   The package is opened once and kept: a slide's name and its media are read
* when the story is opened, a replacement goes into the package's copy of the
* media part at once, and the checksums are rewritten only when the story is
* saved, after every replacement is known. Each assumption about the format
* named in the header is a function of its own here, so correcting one
* against a real .story changes one function.
*   Layers and sounds are read with the slides (section 5): what follows was
* checked against a real course, made by Storyline 3 in 2026: a slide's base
* layer is <sld>'s <shapeLst>, each other layer an <sldLayer> of its
* <sldLayerLst>, and a layer's timeline is as long as its <tmProps min>; a
* sound is a <sound> in a layer's list, its timeline a <sndTmCtx> - start
* and dur in milliseconds - and its assetG an <audio> asset of the story
* part's media list, which the theme part lists again; an asset's
* <md5Checksum><stream> is the checksum of the media part it is. An object
* shown "until the end" records its length to the timeline's end. A clip's
* length is its samples, gapless, over its rate (daudio.h), truncated to the
* millisecond: so the course records each of its nine clips.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/ext/story/dhost_articulate.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.31
*******************************************************************************/
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/dhost_articulate.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, calloc, realloc, free, qsort, strtoul
#include <string.h>  // memcpy, memcmp, memset, strchr, strcmp, strlen,
                     // strncmp, strrchr, strstr
#include <time.h>    // time, clock, localtime_r, gmtime_r, mktime, strftime
// djinterp
#include "../../../../../../inc/djinterp/tools/dawk/dfs.h"   // d_fs_full_path
#include "../../../../../../inc/djinterp/tools/dawk/dxml.h"  // d_xml_next
#include "../../../../../../inc/djinterp/tools/dawk/dzip.h"  // d_zip_open
#include "../../../../../../inc/djinterp/tools/dawk/ext/story/daudio.h"  // d_audio_facts
#include "../../../../../../inc/djinterp/c/util/dhash.h"     // d_hash_splitmix64_next
#include "../../../../c/text/xml_internal.h"  // d_internal_xml_letter


//==============================================================================
// 1.  INTERNAL TYPES
//==============================================================================

// D_INTERNAL_STORY_PART
//   constant: where the story part is taken to be.
#define D_INTERNAL_STORY_PART "story/story.xml"
// D_INTERNAL_STORY_RELS
//   constant: where the story part's relationships are taken to be.
#define D_INTERNAL_STORY_RELS "story/_rels/story.xml.rels"

// 1.1    State
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_use
//   struct: a media part, and how many relationships, in any part, use it.
struct dj_internal_use
{
    char*  part;
    size_t count;
};

// D_INTERNAL_GUID
//   constant: room for a GUID's 36 characters and its end.
#define D_INTERNAL_GUID 40u

// 1.1.2
// dj_internal_change
//   struct: a media part replaced, with the MD5 the XML records for it and
//   the MD5 it must record; the new bytes' length, their audio facts where
//   they could be read, and the file they came from.  `applied` is set once
//   a save has rewritten them.
struct dj_internal_change
{
    char*                 part;
    unsigned char         before[16];
    unsigned char         after[16];
    bool                  applied;
    bool                  measured;
    struct dj_audio_facts facts;
    size_t                length;
    char*                 source;
    char                  cache[D_INTERNAL_GUID];
};

// 1.1.2.1
// dj_internal_asset
//   struct: an audio asset of the story part: its GUID, the name a reader
//   knows it by, its captions' GUID ("" for none), and the checksum of the
//   media part it is.
struct dj_internal_asset
{
    char          guid[D_INTERNAL_GUID];
    char*         display;
    char          captions[D_INTERNAL_GUID];
    unsigned char md5[16];
    bool          has_md5;
};

// 1.1.2.2
// dj_internal_caption
//   struct: a captions asset: its GUID and its name.
struct dj_internal_caption
{
    char  guid[D_INTERNAL_GUID];
    char* display;
};

// 1.1.2.3
// dj_internal_digest
//   struct: an audio part the slides use, and its checksum.
struct dj_internal_digest
{
    unsigned char md5[16];
    char*         part;
};

// 1.1.2.4
// dj_internal_placed
//   struct: a sound read from a slide or added to one: where the model has
//   it, the asset it plays and the media part that is, where it starts and
//   how long it is.
struct dj_internal_placed
{
    size_t slide;
    size_t layer;
    size_t sound;
    char   asset[D_INTERNAL_GUID];
    char*  media;
    long   start;
    long   length;
};

// 1.1.2.5
// dj_internal_addition
//   struct: audio added: the slide and layer, the media part made for it,
//   the GUIDs of its asset, its asset's version, its decoded copy and its
//   sound, its relationship's id, when it was added, the file's name and
//   full path, where it starts, its facts, its size and checksum - made once,
//   so every part that lists the asset lists it alike.  `applied` is set
//   once a save has written it into the XML.
struct dj_internal_addition
{
    size_t                slide;
    size_t                layer;
    char*                 part;
    char                  asset[D_INTERNAL_GUID];
    char                  version[D_INTERNAL_GUID];
    char                  cache[D_INTERNAL_GUID];
    char                  sound[D_INTERNAL_GUID];
    char                  rel[24];
    char                  added[40];
    char*                 display;
    char*                 source;
    long                  start;
    struct dj_audio_facts facts;
    size_t                length;
    unsigned char         md5[16];
    bool                  applied;
};

// 1.1.3
// dj_internal_articulate
//   struct: the package, and what replacing and saving need of it.
struct dj_internal_articulate
{
    struct dj_zip*               zip;
    struct dj_story*             story;
    struct dj_internal_use*      uses;
    size_t                       use_count;
    struct dj_internal_change*   changes;
    size_t                       change_count;
    char**                       slide_parts;
    size_t                       slide_part_count;
    struct dj_internal_asset*    assets;
    size_t                       asset_count;
    struct dj_internal_caption*  captions;
    size_t                       caption_count;
    struct dj_internal_digest*   digests;
    size_t                       digest_count;
    struct dj_internal_placed*   placed;
    size_t                       placed_count;
    struct dj_internal_addition* additions;
    size_t                       addition_count;
    unsigned long long           seed;
};

// 1.1.4
// dj_internal_slide_part
//   struct: a slide part found by the scene list, or by its name.
struct dj_internal_slide_part
{
    char*  part;
    size_t scene;
    size_t order;
};


//==============================================================================
// 2.  HELPERS
//==============================================================================

/**
 * @brief Writes a reason into a caller's buffer, which may be NULL; always
 *        false.
 *
 * @param[out] _problem   receives the reason; NULL writes nothing.
 * @param[in]  _capacity  the size of `_problem`.
 * @param[in]  _message   the message.
 * @param[in]  _subject   what it is about, or NULL.
 * @return false, always.
 */
static
bool
d_internal_problem(
    char*       _problem,
    size_t      _capacity,
    const char* _message,
    const char* _subject
)
{
    // a caller that did not ask for the reason is given none
    if ( (_problem) &&
         (_capacity > 0) )
    {
        (void)snprintf(_problem,
                       _capacity,
                       (_subject) ? "%s: %s" : "%s",
                       _message,
                       _subject);
    }

    return false;
}

/**
 * @brief Whether a string ends with another, ignoring ASCII case.
 *
 * @param[in] _text  the part's text.
 * @param[in] _end   the end.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_ends_with(
    const char* _text,
    const char* _end
)
{
    const size_t length = strlen(_text);
    const size_t span   = strlen(_end);

    // a string shorter than its ending cannot end with it
    if (span > length)
    {
        return false;
    }

    // the suffix, compared without case
    for (size_t at = 0; at < span; ++at)
    {
        const char left  = _text[length - span + at];
        const char right = _end[at];
        const char lower = ( (left >= 'A') &&
                             (left <= 'Z') )
                         ? (char)(left - 'A' + 'a') : left;

        // a character that differs
        if (lower != right)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief An attribute's value, decoded, as an allocated string; NULL when the
 *        tag has no such attribute or memory ran out.
 *
 * @param[in] _token  the tag.
 * @param[in] _name   the attribute's name.
 * @return the value, for the caller to free; NULL when the tag has no such
 *         attribute or memory ran out.
 */
static
char*
d_internal_attribute(
    const struct dj_xml_token* _token,
    const char*                _name
)
{
    const char* raw    = NULL;
    size_t      length = 0;

    // a tag without the attribute gives nothing
    if (!d_xml_attribute(_token,
                         _name,
                         &raw,
                         &length))
    {
        return NULL;
    }

    char* const value = malloc(length + 1u);

    // a value that cannot be held is reported by its absence
    if (value)
    {
        value[d_xml_decode(raw,
                           length,
                           value)] = '\0';
    }

    return value;
}

/**
 * @brief Reads a part as text; NULL when the package does not hold it.
 *
 * @param[in,out] _zip         the package.
 * @param[in]     _part        the part's name.
 * @param[out]    _out_length  receives the text's length.
 * @param[out]    _problem     receives why it could not be read.
 * @param[in]     _capacity    the size of `_problem`.
 * @return the text, for the caller to free; NULL when the package does not hold
 *         it.
 */
static
char*
d_internal_read_part(
    struct dj_zip* _zip,
    const char*    _part,
    size_t*        _out_length,
    char*          _problem,
    size_t         _capacity
)
{
    const size_t   index  = d_zip_find(_zip,
                                       _part);
    unsigned char* bytes  = NULL;
    size_t         length = 0;

    // a part the package does not hold reads as nothing
    if (index == D_ZIP_NONE)
    {
        return NULL;
    }

    // a part that cannot be read reads as nothing, saying why
    if (!d_zip_read(_zip,
                    index,
                    &bytes,
                    &length,
                    _problem,
                    _capacity))
    {
        return NULL;
    }

    // a caller that does not want the length is not given it
    if (_out_length)
    {
        *_out_length = length;
    }

    return (char*)bytes;
}

/**
 * @brief The package name a relationship's target names: an absolute target is
 *        the part's name without its leading `/`; a relative one is joined to
 *        the directory of the part the relationship belongs to, with `..` and
 *        `.` taken out.
 *
 * @param[in] _base_directory  the directory of the part the relationship
 *                             belongs to.
 * @param[in] _target          the target.
 * @return the name, for the caller to free; NULL when memory runs out.
 */
static
char*
d_internal_resolve(
    const char* _base_directory,
    const char* _target
)
{
    const bool   absolute = (_target[0] == '/');
    const char*  base     = absolute ? "" : _base_directory;
    const size_t length   = strlen(base) + strlen(_target) + 2u;
    char* const  joined   = malloc(length);
    char* const  out      = malloc(length);

    // a name that cannot be held is reported by its absence
    if ( (!joined) ||
         (!out) )
    {
        free(joined);
        free(out);

        return NULL;
    }

    (void)snprintf(joined,
                   length,
                   "%s%s",
                   base,
                   absolute ? &_target[1]
                            : _target);

    size_t used = 0;

    // each segment is copied, `.` dropped and `..` taking back the last
    for (const char* at = joined; *at != '\0';)
    {
        const char*  slash = strchr(at,
                                    '/');
        const size_t span  = (slash) ? (size_t)(slash - at) : strlen(at);

        if ( (span == 2u)    &&
             (at[0] == '.')  &&
             (at[1] == '.') )
        {
            // `..` removes the segment before it, if there is one
            while ( (used > 0) &&
                    (out[used - 1u] != '/') )
            {
                used--;
            }

            used = (used > 0) ? (used - 1u) : 0u;
        }
        else if ( (span > 0)                            &&
                  (!( (span == 1u)   &&
                      (at[0] == '.') )) )
        {
            // a segment is joined to what is there with a `/`
            if (used > 0)
            {
                out[used++] = '/';
            }

            memcpy(&out[used],
                   at,
                   span);
            used += span;
        }

        at = (slash) ? (slash + 1) : (at + span);
    }

    out[used] = '\0';
    free(joined);

    return out;
}

/**
 * @brief The relationship part of a part: dir/_rels/name.rels.
 *
 * @param[in]  _part           the part's name.
 * @param[out] _out_directory  receives the part's directory, with its `/`,
 *                             which its relative targets are read against.
 * @return the relationship part's name, for the caller to free; NULL when
 *         memory runs out.
 */
static
char*
d_internal_rels_of(
    const char* _part,
    char**      _out_directory
)
{
    const char* const slash     = strrchr(_part,
                                          '/');
    const size_t      directory = (slash) ? (size_t)(slash - _part) + 1u : 0u;
    const size_t      length    = strlen(_part) + sizeof("_rels/.rels");
    char* const       rels      = malloc(length);
    char* const       dir       = malloc(directory + 1u);

    // names that cannot be held are reported by their absence
    if ( (!rels) ||
         (!dir) )
    {
        free(rels);
        free(dir);

        return NULL;
    }

    memcpy(dir,
           _part,
           directory);
    dir[directory] = '\0';
    (void)snprintf(rels,
                   length,
                   "%s_rels/%s.rels",
                   dir,
                   &_part[directory]);
    *_out_directory = dir;

    return rels;
}


//==============================================================================
// 3.  MD5
//==============================================================================

/**
 * @brief RFC 1321.
 *
 * @param[in]  _bytes   the bytes.
 * @param[in]  _length  the length of `_bytes`, in bytes.
 * @param[out] _out     receives the result.
 *
 * The checksum the XML records for each media part; it is no safeguard here,
 * only a value to keep in step.
 *
 * Long as MD5's padding and its 64 rounds are written out as RFC 1321 has them.
 */
static
void
d_internal_md5(
    const unsigned char* _bytes,
    size_t               _length,
    unsigned char*       _out
)
{
    static const unsigned long sines[64] =
    {
        0xd76aa478ul, 0xe8c7b756ul, 0x242070dbul, 0xc1bdceeeul, 0xf57c0faful,
        0x4787c62aul, 0xa8304613ul, 0xfd469501ul, 0x698098d8ul, 0x8b44f7aful,
        0xffff5bb1ul, 0x895cd7beul, 0x6b901122ul, 0xfd987193ul, 0xa679438eul,
        0x49b40821ul, 0xf61e2562ul, 0xc040b340ul, 0x265e5a51ul, 0xe9b6c7aaul,
        0xd62f105dul, 0x02441453ul, 0xd8a1e681ul, 0xe7d3fbc8ul, 0x21e1cde6ul,
        0xc33707d6ul, 0xf4d50d87ul, 0x455a14edul, 0xa9e3e905ul, 0xfcefa3f8ul,
        0x676f02d9ul, 0x8d2a4c8aul, 0xfffa3942ul, 0x8771f681ul, 0x6d9d6122ul,
        0xfde5380cul, 0xa4beea44ul, 0x4bdecfa9ul, 0xf6bb4b60ul, 0xbebfbc70ul,
        0x289b7ec6ul, 0xeaa127faul, 0xd4ef3085ul, 0x04881d05ul, 0xd9d4d039ul,
        0xe6db99e5ul, 0x1fa27cf8ul, 0xc4ac5665ul, 0xf4292244ul, 0x432aff97ul,
        0xab9423a7ul, 0xfc93a039ul, 0x655b59c3ul, 0x8f0ccc92ul, 0xffeff47dul,
        0x85845dd1ul, 0x6fa87e4ful, 0xfe2ce6e0ul, 0xa3014314ul, 0x4e0811a1ul,
        0xf7537e82ul, 0xbd3af235ul, 0x2ad7d2bbul, 0xeb86d391ul
    };
    static const unsigned shifts[64] =
    {
        7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
        5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20,
        4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
        6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
    };

    unsigned long state[4] =
    {
        0x67452301ul, 0xefcdab89ul, 0x98badcfeul, 0x10325476ul
    };

    // the message, a 1 bit, zeros, and the bit length make whole blocks
    const size_t blocks = ((_length + 8u) / 64u) + 1u;

    // MD5, block by block
    for (size_t block = 0; block < blocks; ++block)
    {
        unsigned char chunk[64] = {0};
        unsigned long words[16] = {0};

        // each byte of the block is the message's, the pad's or the length's
        for (size_t at = 0; at < 64u; ++at)
        {
            const size_t offset = (block * 64u) + at;

            chunk[at] = (offset < _length)  ? _bytes[offset]
                      : (offset == _length) ? (unsigned char)0x80u
                      :                       (unsigned char)0u;
        }

        // the last block ends with the length in bits, least byte first
        if ((block + 1u) == blocks)
        {
            const unsigned long long bits = (unsigned long long)_length * 8u;

            // the length in bits, little-endian, closes the last block
            for (size_t at = 0; at < 8u; ++at)
            {
                chunk[56u + at] = (unsigned char)((bits >> (8u * at)) & 0xFFu);
            }
        }

        // the block as sixteen little-endian words
        for (size_t at = 0; at < 16u; ++at)
        {
            words[at] =  (unsigned long)chunk[at * 4u]               |
                        ((unsigned long)chunk[(at * 4u) + 1u] << 8)  |
                        ((unsigned long)chunk[(at * 4u) + 2u] << 16) |
                        ((unsigned long)chunk[(at * 4u) + 3u] << 24);
        }

        unsigned long a = state[0];
        unsigned long b = state[1];
        unsigned long c = state[2];
        unsigned long d = state[3];

        // sixty-four rounds, four functions of sixteen each
        for (unsigned round = 0; round < 64u; ++round)
        {
            unsigned long f    = 0;
            unsigned      word = 0;

            // F, G, H, then I: each round's function, and the word it reads
            if (round < 16u)
            {
                f    = (b & c) | (~b & d);
                word = round;
            }
            else if (round < 32u)
            {
                f    = (d & b) | (~d & c);
                word = ((5u * round) + 1u) % 16u;
            }
            else if (round < 48u)
            {
                f    = b ^ c ^ d;
                word = ((3u * round) + 5u) % 16u;
            }
            else
            {
                f    = c ^ (b | ~d);
                word = (7u * round) % 16u;
            }

            const unsigned long sum =
                (a + (f & 0xFFFFFFFFul) + sines[round] + words[word]) &
                0xFFFFFFFFul;

            a = d;
            d = c;
            c = b;
            b = (b + (((sum << shifts[round]) |
                       (sum >> (32u - shifts[round]))) & 0xFFFFFFFFul)) &
                0xFFFFFFFFul;
        }

        state[0] = (state[0] + a) & 0xFFFFFFFFul;
        state[1] = (state[1] + b) & 0xFFFFFFFFul;
        state[2] = (state[2] + c) & 0xFFFFFFFFul;
        state[3] = (state[3] + d) & 0xFFFFFFFFul;
    }

    // the digest, little-endian
    for (size_t at = 0; at < 16u; ++at)
    {
        _out[at] = (unsigned char)((state[at / 4u] >> (8u * (at % 4u))) &
                                   0xFFu);
    }

    return;
}

/**
 * @brief Spells a digest the three ways the XML might record it: lower-case
 *        hex, upper-case hex, and base64 without its padding, which a padded
 *        value still begins with.
 *
 * @param[in]  _digest  the 16 bytes.
 * @param[out] _lower   receives the lower-case hex.
 * @param[out] _upper   receives the upper-case hex.
 * @param[out] _base64  receives the base64, without its padding.
 */
static
void
d_internal_spell(
    const unsigned char* _digest,
    char                 _lower[33],
    char                 _upper[33],
    char                 _base64[23]
)
{
    static const char lower_digits[] = "0123456789abcdef";
    static const char upper_digits[] = "0123456789ABCDEF";
    static const char digits[]       =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    // the digest in hex
    for (size_t at = 0; at < 16u; ++at)
    {
        _lower[at * 2u]      = lower_digits[_digest[at] >> 4];
        _lower[at * 2u + 1u] = lower_digits[_digest[at] & 0x0Fu];
        _upper[at * 2u]      = upper_digits[_digest[at] >> 4];
        _upper[at * 2u + 1u] = upper_digits[_digest[at] & 0x0Fu];
    }

    _lower[32] = '\0';
    _upper[32] = '\0';

    size_t used = 0;

    // three bytes are four digits; the sixteenth byte is two more
    for (size_t at = 0; at < 16u; at += 3u)
    {
        const unsigned long group =
             ((unsigned long)_digest[at] << 16)                         |
            (((at + 1u) < 16u) ? ((unsigned long)_digest[at + 1u] << 8) : 0ul) |
            (((at + 2u) < 16u) ? (unsigned long)_digest[at + 2u] : 0ul);
        const size_t        count = ((at + 3u) <= 16u) ? 4u : 2u;

        // each group's base64 digits
        for (size_t digit = 0; digit < count; ++digit)
        {
            _base64[used++] = digits[(group >> (18u - (6u * digit))) & 0x3Fu];
        }
    }

    _base64[used] = '\0';

    return;
}


//==============================================================================
// 4.  READING THE PACKAGE
//==============================================================================

/**
 * @brief Calls `_visit` for every relationship of type "media" in one
 *        relationship part, with the part it targets.
 *
 * @param[in,out] _zip        the package.
 * @param[in]     _rels       the relationship part.
 * @param[in]     _directory  the directory relative targets are read against.
 * @param[in]     _visit      what to call: a false from it ends the walk.
 * @param[in]     _user       the visit's data.
 * @return true when every visit was true, or the part has no relationship part;
 *         false when a visit was not, or memory ran out.
 *
 * A type is "media" itself or a URI ending in "/media"; an external target is
 * not a part of the package and is skipped.
 */
static
bool
d_internal_each_media(
    struct dj_zip* _zip,
    const char*    _rels,
    const char*    _directory,
    bool (*_visit)(void*, const char*),
    void*          _user
)
{
    size_t      length = 0;
    char* const text   = d_internal_read_part(_zip,
                                              _rels,
                                              &length,
                                              NULL,
                                              0);
    bool        ok     = true;

    // a part with no relationship part uses nothing
    if (!text)
    {
        return true;
    }

    struct dj_xml       xml   = {0};
    struct dj_xml_token token = {0};

    d_xml_begin(&xml,
                text,
                length);

    while ( (ok) &&
            (d_xml_next(&xml,
                        &token)) )
    {
        // only a Relationship element says anything
        if ( ( (token.kind != D_XML_START) &&
               (token.kind != D_XML_EMPTY) ) ||
             (!d_xml_is(&token,
                        "Relationship")) )
        {
            continue;
        }

        char* const type   = d_internal_attribute(&token,
                                                  "Type");
        char* const target = d_internal_attribute(&token,
                                                  "Target");
        char* const mode   = d_internal_attribute(&token,
                                                  "TargetMode");

        // a media relationship to a part of the package is visited
        if ( (type)                                &&
             (target)                              &&
             ( (strcmp(type,
                       "media") == 0)           ||
               (d_internal_ends_with(type,
                                     "/media")) )  &&
             ( (!mode)                   ||
               (strcmp(mode,
                       "External") != 0) ) )
        {
            char* const part = d_internal_resolve(_directory,
                                                  target);

            ok = ( (part)         &&
                   (_visit(_user,
                           part)) );
            free(part);
        }

        free(type);
        free(target);
        free(mode);
    }

    free(text);

    return ok;
}

/**
 * @brief Counts one use of a media part, as d_internal_each_media visits it.
 *
 * @param[in,out] _user  the driver's state.
 * @param[in]     _part  the part's name.
 * @return true when counted; false when memory runs out.
 */
static
bool
d_internal_count_use(
    void*       _user,
    const char* _part
)
{
    struct dj_internal_articulate* const state = _user;

    for (size_t at = 0; at < state->use_count; ++at)
    {
        // a part counted before is counted again
        if (strcmp(state->uses[at].part,
                   _part) == 0)
        {
            state->uses[at].count++;

            return true;
        }
    }

    struct dj_internal_use* const grown =
        realloc(state->uses,
                (state->use_count + 1u) * sizeof(*grown));
    char* const part = malloc(strlen(_part) + 1u);

    // report the failure rather than miscounting
    if ( (!grown) ||
         (!part) )
    {
        state->uses = (grown) ? grown : state->uses;
        free(part);

        return false;
    }

    memcpy(part,
           _part,
           strlen(_part) + 1u);
    grown[state->use_count].part  = part;
    grown[state->use_count].count = 1u;
    state->uses                   = grown;
    state->use_count++;

    return true;
}

/**
 * @brief Counts every media relationship of every relationship part: a slide's,
 *        a layout's, a master's, the story's own.
 *
 * @param[in,out] _state  the driver's state.
 * @return true when counted; false otherwise.
 *
 * What the count is for is refusing to replace a part through one slide that
 * something else also shows.
 */
static
bool
d_internal_count_uses(
    struct dj_internal_articulate* _state
)
{
    for (size_t at = 0; at < d_zip_count(_state->zip); ++at)
    {
        const char* const name = d_zip_name(_state->zip,
                                            at);
        const char* const rels = strstr(name,
                                        "_rels/");

        // only a relationship part relates anything
        if ( (!rels) ||
             (!d_internal_ends_with(name,
                                    ".rels")) )
        {
            continue;
        }

        const size_t directory = (size_t)(rels - name);
        char* const  base      = malloc(directory + 1u);

        // a name that cannot be held stops the count
        if (!base)
        {
            return false;
        }

        memcpy(base,
               name,
               directory);
        base[directory] = '\0';

        const bool ok = d_internal_each_media(_state->zip,
                                              name,
                                              base,
                                              d_internal_count_use,
                                              _state);

        free(base);

        // a part whose relationships could not be counted stops the count
        if (!ok)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Appends a slide part to the list being built.
 *
 * @param[in,out] _parts  the list; replaced when it grows.
 * @param[in,out] _count  how many it holds.
 * @param[in,out] _part   the part's name, taken.
 * @param[in]     _scene  its scene's number.
 * @param[in]     _order  its order in its scene.
 * @return true when added; false when memory runs out, the name freed.
 */
static
bool
d_internal_add_part(
    struct dj_internal_slide_part** _parts,
    size_t*                         _count,
    char*                           _part,
    size_t                          _scene,
    size_t                          _order
)
{
    struct dj_internal_slide_part* const grown =
        realloc(*_parts,
                (*_count + 1u) * sizeof(*grown));

    // report the failure rather than losing a slide
    if (!grown)
    {
        free(_part);

        return false;
    }

    grown[*_count].part  = _part;
    grown[*_count].scene = _scene;
    grown[*_count].order = _order;
    *_parts              = grown;
    (*_count)++;

    return true;
}

/**
 * @brief The target the story's relationship part gives an id; NULL for an id
 *        it does not have.
 *
 * @param[in,out] _zip  the package.
 * @param[in]     _id   the id.
 * @return the target, for the caller to free; NULL for an id the part does not
 *         have.
 */
static
char*
d_internal_relationship_target(
    struct dj_zip* _zip,
    const char*    _id
)
{
    size_t      length = 0;
    char* const text   = d_internal_read_part(_zip,
                                              D_INTERNAL_STORY_RELS,
                                              &length,
                                              NULL,
                                              0);
    char*       found  = NULL;

    struct dj_xml       xml   = {0};
    struct dj_xml_token token = {0};

    d_xml_begin(&xml,
                text,
                (text) ? length : 0u);

    while ( (!found) &&
            (d_xml_next(&xml,
                        &token)) )
    {
        // only a Relationship element with this id is the answer
        if ( ( (token.kind == D_XML_START) ||
               (token.kind == D_XML_EMPTY) ) &&
             (d_xml_is(&token,
                       "Relationship")) )
        {
            char* const id = d_internal_attribute(&token,
                                                  "Id");

            // the target is taken when the id is the one asked for
            if ( (id) &&
                 (strcmp(id,
                         _id) == 0) )
            {
                char* const target = d_internal_attribute(&token,
                                                          "Target");

                found = (target) ? d_internal_resolve("story/",
                                                      target)
                                 : NULL;
                free(target);
            }

            free(id);
        }
    }

    free(text);

    return found;
}

/**
 * @brief The relationship id an <sldId> holds: as an r:id or id attribute, or
 *        as its text.
 *
 * @param[in] _xml    the scan, at the <sldId>; read ahead on a copy, so left
 *                    where it is.
 * @param[in] _token  the tag.
 * @return the id, for the caller to free; NULL when there is none or memory ran
 *         out.
 */
static
char*
d_internal_slide_id(
    struct dj_xml*             _xml,
    const struct dj_xml_token* _token
)
{
    char* id = d_internal_attribute(_token,
                                    "r:id");

    // the unprefixed attribute, then the text, are tried in turn
    if (!id)
    {
        id = d_internal_attribute(_token,
                                  "id");
    }

    if ( (!id) &&
         (_token->kind == D_XML_START) )
    {
        struct dj_xml_token text = {0};
        struct dj_xml       peek = *_xml;

        // text directly inside the element is the id
        if ( (d_xml_next(&peek,
                         &text)) &&
             (text.kind == D_XML_TEXT) )
        {
            id = malloc(text.text_length + 1u);

            if (id)
            {
                id[d_xml_decode(text.text,
                                text.text_length,
                                id)] = '\0';
            }
        }
    }

    return id;
}

/**
 * @brief The slides the scene list names, in order: the assumption most worth
 *        checking against a real .story.
 *
 * @param[in,out] _zip       the package.
 * @param[in,out] _parts     the list, added to.
 * @param[in,out] _count     how many it holds.
 * @param[out]    _problem   receives why it failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true when the story part was read, though it may list no slides;
 *         false when the package has no story part or memory runs out,
 *         `_problem` saying why.
 *
 * Scenes are the <scene> elements inside <sceneLst>, so the question banks'
 * scenes, which are elsewhere, are not slides of the story.
 *
 * Long as the story part is read a tag at a time, the scene list, each scene
 * and each slide id in it taken as they are met.
 */
static
bool
d_internal_scene_slides(
    struct dj_zip*                  _zip,
    struct dj_internal_slide_part** _parts,
    size_t*                         _count,
    char*                           _problem,
    size_t                          _capacity
)
{
    size_t      length = 0;
    char* const text   = d_internal_read_part(_zip,
                                              D_INTERNAL_STORY_PART,
                                              &length,
                                              _problem,
                                              _capacity);

    // a package without the story part is no Storyline story
    if (!text)
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "not a Storyline package: no part",
                                  D_INTERNAL_STORY_PART);
    }

    struct dj_xml       xml        = {0};
    struct dj_xml_token token      = {0};
    size_t              depth      = 0;
    size_t              list_depth = 0;
    size_t              scene      = 0;
    bool                ok         = true;

    d_xml_begin(&xml,
                text,
                length);

    while ( (ok) &&
            (d_xml_next(&xml,
                        &token)) )
    {
        // an end tag closes the scene list when it closes its element
        if (token.kind == D_XML_CLOSE)
        {
            depth      = (depth > 0) ? (depth - 1u) : 0u;
            list_depth = (depth < list_depth) ? 0u : list_depth;
            continue;
        }

        // only tags matter here
        if ( (token.kind != D_XML_START) &&
             (token.kind != D_XML_EMPTY) )
        {
            continue;
        }

        const bool opens = (token.kind == D_XML_START);

        // the scene list, a scene in it, and a slide id in a scene; an empty
        // scene list holds nothing, and opens nothing
        if ( (list_depth == 0)  &&
             (opens)            &&
             (d_xml_is(&token,
                       "sceneLst")) )
        {
            list_depth = depth + 1u;
        }
        else if ( (list_depth > 0) &&
                  (d_xml_is(&token,
                            "scene")) )
        {
            scene++;
        }
        else if ( (list_depth > 0)  &&
                  (scene > 0)       &&
                  (d_xml_is(&token,
                            "sldId")) )
        {
            char* const id     = d_internal_slide_id(&xml,
                                                     &token);
            char* const target = (id) ? d_internal_relationship_target(_zip,
                                                                       id)
                                      : NULL;

            free(id);

            // a slide id that resolves is a slide; one that does not is
            // skipped, since it names no part this driver can read
            if (target)
            {
                ok = d_internal_add_part(_parts,
                                         _count,
                                         target,
                                         scene,
                                         *_count);
            }
        }

        depth += (opens) ? 1u : 0u;
    }

    free(text);

    return ok ? true
              : d_internal_problem(_problem,
                                   _capacity,
                                   "out of memory",
                                   NULL);
}

/**
 * @brief Orders slide parts by the number in their names, slide2 before
 *        slide10.
 *
 * @param[in] _left   the one part.
 * @param[in] _right  the other.
 * @return less than 0 when `_left` goes first, as qsort reads it.
 */
static
int
d_internal_compare_parts(
    const void* _left,
    const void* _right
)
{
    const struct dj_internal_slide_part* const left  = _left;
    const struct dj_internal_slide_part* const right = _right;

    return (left->order < right->order) ? -1
         : (left->order > right->order) ?  1
         :                                 0;
}

/**
 * @brief The fallback order: every story/slides/slideN.xml, by N.
 *
 * @param[in,out] _zip    the package.
 * @param[in,out] _parts  the list, added to.
 * @param[in,out] _count  how many it holds.
 * @return true when found; false when memory runs out.
 */
static
bool
d_internal_named_slides(
    struct dj_zip*                  _zip,
    struct dj_internal_slide_part** _parts,
    size_t*                         _count
)
{
    static const char prefix[] = "story/slides/slide";

    for (size_t at = 0; at < d_zip_count(_zip); ++at)
    {
        const char* const name = d_zip_name(_zip,
                                            at);
        char*             end  = NULL;

        // only a slide part, named by its number, is a slide
        if ( (strncmp(name,
                      prefix,
                      sizeof(prefix) - 1u) != 0)  ||
             (name[sizeof(prefix) - 1u] < '0')    ||
             (name[sizeof(prefix) - 1u] > '9') )
        {
            continue;
        }

        const unsigned long number = strtoul(&name[sizeof(prefix) - 1u],
                                             &end,
                                             10);

        // the number must be all that stands before .xml
        if ( (!end) ||
             (strcmp(end,
                     ".xml") != 0) )
        {
            continue;
        }

        char* const part = malloc(strlen(name) + 1u);

        // a name that cannot be held stops the list
        if ( (!part) ||
             (!d_internal_add_part(_parts,
                                   _count,
                                   memcpy(part,
                                          name,
                                          strlen(name) + 1u),
                                   1u,
                                   (size_t)number)) )
        {
            return false;
        }
    }

    // a package with no slide has no list to order
    if (*_count > 0u)
    {
        qsort(*_parts,
              *_count,
              sizeof(**_parts),
              d_internal_compare_parts);
    }

    return true;
}

/**
 * @brief The name the root <sld> of a slide part gives it; "" when it gives
 *        none.
 *
 * @param[in,out] _zip   the package.
 * @param[in]     _part  the part's name.
 * @return the name, for the caller to free; NULL when memory runs out.
 */
static
char*
d_internal_slide_name(
    struct dj_zip* _zip,
    const char*    _part
)
{
    size_t      length = 0;
    char* const text   = d_internal_read_part(_zip,
                                              _part,
                                              &length,
                                              NULL,
                                              0);
    char*       name   = NULL;

    struct dj_xml       xml   = {0};
    struct dj_xml_token token = {0};

    d_xml_begin(&xml,
                text,
                (text) ? length : 0u);

    // the first element is the root, and only an <sld> root is read
    while (d_xml_next(&xml,
                      &token))
    {
        if ( (token.kind == D_XML_START) ||
             (token.kind == D_XML_EMPTY) )
        {
            name = (d_xml_is(&token,
                             "sld"))
                 ? d_internal_attribute(&token,
                                        "name")
                 : NULL;
            break;
        }
    }

    free(text);

    return name;
}

// dj_internal_slide_media
//   struct: the slide whose media are being added, as the visitor below is
//   handed it.
struct dj_internal_slide_media
{
    struct dj_story* story;
    size_t           slide;
};

/**
 * @brief Adds one media part to the slide being built, as d_internal_each_media
 *        visits it.
 *
 * @param[in,out] _user  the driver's state.
 * @param[in]     _part  the part's name.
 * @return true when added; false when memory runs out.
 */
static
bool
d_internal_add_slide_media(
    void*       _user,
    const char* _part
)
{
    struct dj_internal_slide_media* const target = _user;

    return (d_story_add_media(target->story,
                              target->slide,
                              _part) !=
            D_STORY_NONE);
}

/**
 * @brief Adds every slide, with its name and its media, to the story.
 *
 * @param[in,out] _state  the driver's state.
 * @param[in]     _parts  the slide parts, in order.
 * @param[in]     _count  how many there are.
 * @return true when built; false when memory runs out.
 */
static
bool
d_internal_build(
    struct dj_internal_articulate*       _state,
    const struct dj_internal_slide_part* _parts,
    size_t                               _count
)
{
    size_t scene  = 0;
    size_t number = 0;

    for (size_t at = 0; at < _count; ++at)
    {
        // the number counts through each scene from 1
        number = (_parts[at].scene == scene) ? (number + 1u) : 1u;
        scene  = _parts[at].scene;

        char* const  name  = d_internal_slide_name(_state->zip,
                                                   _parts[at].part);
        const size_t slide = d_story_add_slide(_state->story,
                                               (name) ? name : "",
                                               scene,
                                               number);

        free(name);

        char*       directory = NULL;
        char* const rels      = d_internal_rels_of(_parts[at].part,
                                                   &directory);

        struct dj_internal_slide_media target = { _state->story, slide };

        const bool ok = ( (slide != D_STORY_NONE)  &&
                          (rels)                   &&
                          (d_internal_each_media(_state->zip,
                                                 rels,
                                                 directory,
                                                 d_internal_add_slide_media,
                                                 &target)) );

        free(rels);
        free(directory);

        // a slide that could not be added stops the build
        if (!ok)
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 5.  LAYERS, SOUNDS AND ASSETS
//==============================================================================
//   read with the slides, and written by a save before the checksums are:
// each layer of a slide, its timeline's length and its sounds; each audio
// asset of the story part, its name, its captions and its checksum, which
// is what ties a sound's asset to the media part it plays. A save finds
// every copy of an asset in every XML part by that checksum - the theme
// keeps one - and every sound by its asset's GUID.

// D_INTERNAL_GRID
//   constant: Storyline's timeline steps, in milliseconds: a layer made
//   longer ends on one.
#define D_INTERNAL_GRID 250L

// D_INTERNAL_START_POINT
//   constant: where the samples begin in the decoded copy Storyline keeps
//   of a clip, as each props element of a real course records it.
#define D_INTERNAL_START_POINT 78ul

// 5.1    Small things
//------------------------------------------------------------------------------
/**
 * @brief A copy of a string; NULL when memory ran out.
 *
 * @param[in] _text  the part's text.
 * @return the copy, for the caller to free; NULL when memory ran out.
 */
static
char*
d_internal_copy_text(
    const char* _text
)
{
    const size_t length = strlen((_text) ? _text : "");
    char* const  copy   = malloc(length + 1u);

    // a copy that cannot be held is reported by its absence
    if (copy)
    {
        memcpy(copy,
               (_text) ? _text : "",
               length + 1u);
    }

    return copy;
}

/**
 * @brief A length rounded up to the timeline's step.
 *
 * @param[in] _milliseconds  the length.
 * @return the length, rounded.
 */
static
long
d_internal_grid(
    long _milliseconds
)
{
    return ((_milliseconds + D_INTERNAL_GRID - 1L) / D_INTERNAL_GRID) *
           D_INTERNAL_GRID;
}

/**
 * @brief The next of a sequence that only has to make names no story holds yet:
 *        splitmix64 over a seed taken from the clock, the state's address and a
 *        count, so two runs a second apart do not repeat each other.
 *
 * @param[in,out] _state  the driver's state.
 * @return the next number.
 */
static
unsigned long long
d_internal_random(
    struct dj_internal_articulate* _state
)
{
    // the first call seeds the sequence
    if (_state->seed == 0ull)
    {
        _state->seed = ((unsigned long long)time(NULL) << 20) ^
                       (unsigned long long)clock() ^
                       (unsigned long long)(size_t)_state ^
                       0x9E3779B97F4A7C15ull;
    }

    uint64_t       state = (uint64_t)_state->seed;
    const uint64_t next  = d_hash_splitmix64_next(&state);

    _state->seed = (unsigned long long)state;

    return (unsigned long long)next;
}

/**
 * @brief A random GUID, as Storyline writes them: lower-case, version 4.
 *
 * @param[in,out] _state  the driver's state.
 * @param[out]    _out    receives the GUID, terminated.
 */
static
void
d_internal_new_guid(
    struct dj_internal_articulate* _state,
    char                           _out[D_INTERNAL_GUID]
)
{
    static const char digits[]  = "0123456789abcdef";
    unsigned char     bytes[16] = {0};

    // sixteen random bytes, eight at a time
    for (size_t at = 0; at < 16u; at += 8u)
    {
        const unsigned long long word = d_internal_random(_state);

        for (size_t k = 0; k < 8u; ++k)
        {
            bytes[at + k] = (unsigned char)(word >> (8u * k));
        }
    }

    bytes[6] = (unsigned char)((bytes[6] & 0x0Fu) | 0x40u);
    bytes[8] = (unsigned char)((bytes[8] & 0x3Fu) | 0x80u);

    size_t used = 0;

    for (size_t at = 0; at < 16u; ++at)
    {
        // the dashes of 8-4-4-4-12
        if ( (at == 4u)  ||
             (at == 6u)  ||
             (at == 8u)  ||
             (at == 10u) )
        {
            _out[used++] = '-';
        }

        _out[used++] = digits[bytes[at] >> 4];
        _out[used++] = digits[bytes[at] & 0x0Fu];
    }

    _out[used] = '\0';

    return;
}

/**
 * @brief _count random letters and digits, as Storyline's media names and morph
 *        keys are.
 *
 * @param[in,out] _state  the driver's state.
 * @param[out]    _out    receives the letters, terminated.
 * @param[in]     _count  how many.
 */
static
void
d_internal_new_word(
    struct dj_internal_articulate* _state,
    char*                          _out,
    size_t                         _count
)
{
    static const char digits[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

    // random letters and digits
    for (size_t at = 0; at < _count; ++at)
    {
        _out[at] = digits[d_internal_random(_state) % 62u];
    }

    _out[_count] = '\0';

    return;
}

/**
 * @brief The time now as Storyline writes a date: local, to the ten-millionth
 *        of a second, with its offset from UTC.
 *
 * @note The broken-down times are the thread-safe forms', each system's own:
 *       localtime_s and gmtime_s on Windows, localtime_r and gmtime_r
 *       elsewhere. A time either cannot break down is the epoch's, at no
 *       offset.
 *
 * @param[out] _out  receives the result.
 */
static
void
d_internal_now(
    char _out[40]
)
{
    const time_t now   = time(NULL);
    struct tm    local = {0};
    struct tm    utc   = {0};

    memset(&local,
           0,
           sizeof(local));
    memset(&utc,
           0,
           sizeof(utc));

#if defined(_WIN32)
    const bool broken = ( (localtime_s(&local,
                                       &now) == 0) &&
                          (gmtime_s(&utc,
                                    &now) == 0) );
#else
    const bool broken = ( (localtime_r(&now,
                                       &local) != NULL) &&
                          (gmtime_r(&now,
                                    &utc) != NULL) );
#endif

    // a time that will not break down is the epoch, in UTC
    if (!broken)
    {
        memset(&local,
               0,
               sizeof(local));
        local.tm_year = 70;
        local.tm_mday = 1;
        utc           = local;
    }

    utc.tm_isdst = local.tm_isdst;

    const long offset    = (long)difftime(mktime(&local),
                                          mktime(&utc));
    const long minutes   = ((offset < 0) ? -offset : offset) / 60L;
    const int  hours     = (int)((minutes / 60L) % 24L);
    const int  rest      = (int)(minutes % 60L);
    char       stamp[24] = {0};

    (void)strftime(stamp,
                   sizeof(stamp),
                   "%Y-%m-%dT%H:%M:%S",
                   &local);
    (void)snprintf(_out,
                   40u,
                   "%.23s.0000000%c%02d:%02d",
                   stamp,
                   (offset < 0) ? '-' : '+',
                   hours,
                   rest);

    return;
}

/**
 * @brief A digest read from 32 hex digits, of either case; false for anything
 *        else.
 *
 * @param[in]  _text    the part's text.
 * @param[in]  _length  the length of `_text`, in bytes.
 * @param[out] _out     receives the 16 bytes.
 * @return true for 32 hex digits; false for anything else.
 */
static
bool
d_internal_hex_digest(
    const char*    _text,
    size_t         _length,
    unsigned char* _out
)
{
    // exactly 32 digits
    if (_length != 32u)
    {
        return false;
    }

    // thirty-two hex digits
    for (size_t at = 0; at < 32u; ++at)
    {
        const char    c     = _text[at];
        const int     digit = ( (c >= '0') &&
                                (c <= '9') ) ? (c - '0')
                            : ( (c >= 'a') &&
                                (c <= 'f') ) ? (c - 'a' + 10)
                            : ( (c >= 'A') &&
                                (c <= 'F') ) ? (c - 'A' + 10)
                                                           : -1;

        // a character that is no hex digit
        if (digit < 0)
        {
            return false;
        }

        _out[at / 2u] = (unsigned char)((at % 2u)
                                        ? (_out[at / 2u] | digit)
                                        : (digit << 4));
    }

    return true;
}

/**
 * @brief A path's last part, after any `/` or `\`.
 *
 * @param[in] _path  the path.
 * @return the last part.
 */
static
const char*
d_internal_base_name(
    const char* _path
)
{
    const char* last = _path;

    // the name after the last separator
    for (const char* at = _path; *at != '\0'; ++at)
    {
        if ( (*at == '/') ||
             (*at == '\\') )
        {
            last = at + 1;
        }
    }

    return last;
}

// 5.2    Text with edits
//------------------------------------------------------------------------------
// 5.2.1
// dj_internal_edit
//   struct: text put in place of `length` bytes at `at`.
struct dj_internal_edit
{
    size_t at;
    size_t length;
    char*  text;
};

// 5.2.2
// dj_internal_edits
//   struct: a part's edits, in any order until they are applied.
struct dj_internal_edits
{
    struct dj_internal_edit* list;
    size_t                   count;
    size_t                   capacity;
    bool                     failed;
};

/**
 * @brief Records an edit; a failure to is remembered, and fails the save.
 *
 * @param[in,out] _edits   the edits.
 * @param[in]     _at      where it starts.
 * @param[in]     _length  how many bytes it replaces; 0 inserts.
 * @param[in]     _text    what it writes.
 */
static
void
d_internal_edit(
    struct dj_internal_edits* _edits,
    size_t                    _at,
    size_t                    _length,
    const char*               _text
)
{
    // grow the list when it is full
    if (_edits->count == _edits->capacity)
    {
        const size_t capacity = (_edits->capacity == 0)
                                    ? 16u
                                    : (_edits->capacity * 2u);

        struct dj_internal_edit* const grown =
            realloc(_edits->list,
                    capacity * sizeof(*grown));

        // no room: the edits are marked failed
        if (!grown)
        {
            _edits->failed = true;

            return;
        }

        _edits->list     = grown;
        _edits->capacity = capacity;
    }

    char* const text = d_internal_copy_text(_text);

    if (!text)
    {
        _edits->failed = true;

        return;
    }

    _edits->list[_edits->count].at     = _at;
    _edits->list[_edits->count].length = _length;
    _edits->list[_edits->count].text   = text;
    _edits->count++;

    return;
}

/**
 * @brief An edit putting a number in place of an attribute's value.
 *
 * @param[in,out] _edits   the edits.
 * @param[in]     _at      where the value starts.
 * @param[in]     _length  the old value's length.
 * @param[in]     _number  the number.
 */
static
void
d_internal_edit_number(
    struct dj_internal_edits* _edits,
    size_t                    _at,
    size_t                    _length,
    unsigned long long        _number
)
{
    char text[32] = {0};

    (void)snprintf(text,
                   sizeof(text),
                   "%llu",
                   _number);
    d_internal_edit(_edits,
                    _at,
                    _length,
                    text);

    return;
}

/**
 * @brief Releases the edits' texts and list.
 *
 * @param[in,out] _edits  the edits.
 */
static
void
d_internal_release_edits(
    struct dj_internal_edits* _edits
)
{
    for (size_t at = 0; at < _edits->count; ++at)
    {
        free(_edits->list[at].text);
    }

    free(_edits->list);
    memset(_edits,
           0,
           sizeof(*_edits));

    return;
}

/**
 * @brief By place; an insertion before a replacement at the same place.
 *
 * @param[in] _a  the one edit.
 * @param[in] _b  the other.
 * @return less than 0 when `_a` goes first, as qsort reads it.
 */
static
int
d_internal_compare_edits(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_edit* const a = _a;
    const struct dj_internal_edit* const b = _b;

    // edits in the order of their places, shorter first
    if (a->at != b->at)
    {
        return (a->at < b->at) ? -1 : 1;
    }

    return (a->length < b->length) ? -1 : (a->length > b->length) ? 1 : 0;
}

/**
 * @brief The part's text with its edits, which overlap none, as the part's new
 *        bytes; true when there was nothing to do.
 *
 * @param[in,out] _zip     the package.
 * @param[in]     _index   the part's index in the package.
 * @param[in]     _text    the part's text.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @param[in]     _edits   the edits.
 * @return true when applied, or there was nothing to do; false when an edit
 *         failed, one lies inside one before it, or memory ran out.
 */
static
bool
d_internal_apply_edits(
    struct dj_zip*            _zip,
    size_t                    _index,
    const char*               _text,
    size_t                    _length,
    struct dj_internal_edits* _edits
)
{
    // a part with no edits is left as it is
    if (_edits->count == 0)
    {
        return !_edits->failed;
    }

    qsort(_edits->list,
          _edits->count,
          sizeof(*_edits->list),
          d_internal_compare_edits);

    size_t size = _length;

    // the size once every edit is made
    for (size_t at = 0; at < _edits->count; ++at)
    {
        size += strlen(_edits->list[at].text);
    }

    char* const out = malloc(size + 1u);

    // no room for the result
    if (!out)
    {
        return false;
    }

    size_t used = 0;
    size_t from = 0;

    // the text between edits, then each edit's text
    for (size_t at = 0; at < _edits->count; ++at)
    {
        const struct dj_internal_edit* const edit = &_edits->list[at];

        // an edit inside one before it is a mistake here, and not made
        if (edit->at < from)
        {
            free(out);

            return false;
        }

        memcpy(&out[used],
               &_text[from],
               edit->at - from);
        used += edit->at - from;
        memcpy(&out[used],
               edit->text,
               strlen(edit->text));
        used += strlen(edit->text);
        from  = edit->at + edit->length;
    }

    memcpy(&out[used],
           &_text[from],
           _length - from);
    used += _length - from;

    const bool ok = d_zip_replace(_zip,
                                  _index,
                                  (const unsigned char*)out,
                                  used);

    free(out);

    return ok;
}

/**
 * @brief Gives what stands for a letter in an attribute's value.
 *
 * @param[in]  _text   the text; its first letter is the one asked about.
 * @param[in]  _left   its length, at least 1.
 * @param[out] _taken  receives how many of its bytes are answered for.
 * @return an entity for a character that would end or confuse the value; for
 *         any other, a reference by its number, U+FFFD where XML has no such
 *         letter, or NULL for one that is written as it is.
 */
static
const char*
d_internal_reference(
    const char* _text,
    size_t      _left,
    size_t*     _taken
)
{
    *_taken = 1u;

    switch (*_text)
    {
        case '&':
            return "&amp;";

        case '<':
            return "&lt;";

        case '>':
            return "&gt;";

        case '"':
            return "&quot;";

        case '\'':
            return "&apos;";

        default:
            return d_internal_xml_letter(_text,
                                         _left,
                                         true,
                                         _taken);
    }
}

/**
 * @brief A value as XML text in an attribute, each letter that would not read
 *        back as itself as what stands for it. A file's name may hold any
 *        byte, and one that XML has no letter for would end the reading of the
 *        whole part.
 *
 * @param[in] _value  the value, as written.
 * @return the value, for the caller to free; NULL when memory ran out.
 */
static
char*
d_internal_escaped(
    const char* _value
)
{
    const size_t length = strlen(_value);
    size_t       size   = 1u;
    size_t       taken  = 0;

    // the size once each letter is what stands for it
    for (size_t at = 0; at < length; at += taken)
    {
        const char* const reference = d_internal_reference(&_value[at],
                                                           length - at,
                                                           &taken);

        size += (reference) ? strlen(reference) : taken;
    }

    char* const out = malloc(size);

    if (!out)
    {
        return NULL;
    }

    size_t used = 0;

    for (size_t at = 0; at < length; at += taken)
    {
        const char* const reference = d_internal_reference(&_value[at],
                                                           length - at,
                                                           &taken);
        const size_t      span      = (reference) ? strlen(reference) : taken;

        memcpy(&out[used],
               (reference) ? reference : &_value[at],
               span);
        used += span;
    }

    out[used] = '\0';

    return out;
}

/**
 * @brief Where an attribute's value is in the scanned text, and how long it is;
 *        false when the tag has no such attribute.
 *
 * @param[in]  _token   the tag.
 * @param[in]  _text    the part's text.
 * @param[in]  _name    the attribute's name.
 * @param[out] _at      receives where the value is.
 * @param[out] _length  receives how long it is.
 * @return true when the tag has it; false otherwise.
 */
static
bool
d_internal_value_at(
    const struct dj_xml_token* _token,
    const char*                _text,
    const char*                _name,
    size_t*                    _at,
    size_t*                    _length
)
{
    const char* raw = NULL;

    if (!d_xml_attribute(_token,
                         _name,
                         &raw,
                         _length))
    {
        return false;
    }

    *_at = (size_t)(raw - _text);

    return true;
}

/**
 * @brief An edit putting a value, escaped, in place of an attribute's, where
 *        the tag has it.
 *
 * @param[in,out] _edits  the edits.
 * @param[in]     _token  the tag.
 * @param[in]     _text   the part's text.
 * @param[in]     _name   the attribute's name.
 * @param[in]     _value  the value.
 */
static
void
d_internal_set_attribute(
    struct dj_internal_edits*  _edits,
    const struct dj_xml_token* _token,
    const char*                _text,
    const char*                _name,
    const char*                _value
)
{
    size_t at     = 0;
    size_t length = 0;

    // a tag without the attribute is left without it
    if (!d_internal_value_at(_token,
                             _text,
                             _name,
                             &at,
                             &length))
    {
        return;
    }

    char* const escaped = d_internal_escaped(_value);

    if (!escaped)
    {
        _edits->failed = true;

        return;
    }

    d_internal_edit(_edits,
                    at,
                    length,
                    escaped);
    free(escaped);

    return;
}

/**
 * @brief An edit putting a number in place of an attribute's value, where the
 *        tag has it.
 *
 * @param[in,out] _edits   the edits.
 * @param[in]     _token   the tag.
 * @param[in]     _text    the part's text.
 * @param[in]     _name    the attribute's name.
 * @param[in]     _number  the number.
 */
static
void
d_internal_set_number(
    struct dj_internal_edits*  _edits,
    const struct dj_xml_token* _token,
    const char*                _text,
    const char*                _name,
    unsigned long long         _number
)
{
    size_t at     = 0;
    size_t length = 0;

    if (d_internal_value_at(_token,
                            _text,
                            _name,
                            &at,
                            &length))
    {
        d_internal_edit_number(_edits,
                               at,
                               length,
                               _number);
    }

    return;
}

/**
 * @brief Whether a tag has an attribute.
 *
 * @param[in] _token  the tag.
 * @param[in] _name   the name.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_has_attribute(
    const struct dj_xml_token* _token,
    const char*                _name
)
{
    const char* raw    = NULL;
    size_t      length = 0;

    return d_xml_attribute(_token,
                           _name,
                           &raw,
                           &length);
}

/**
 * @brief An attribute's value as a whole number; _fallback when it has none.
 *
 * @param[in] _token     the tag.
 * @param[in] _name      the attribute's name.
 * @param[in] _fallback  what to give when it has none.
 * @return the number; `_fallback` when the tag has none.
 */
static
long
d_internal_long_attribute(
    const struct dj_xml_token* _token,
    const char*                _name,
    long                       _fallback
)
{
    const char* raw    = NULL;
    size_t      length = 0;

    // a number of 1 to 20 digits, or the fallback
    if ( (!d_xml_attribute(_token,
                           _name,
                           &raw,
                           &length))  ||
         (length == 0)                ||
         (length > 20u) )
    {
        return _fallback;
    }

    char digits[24] = {0};

    memcpy(digits,
           raw,
           length);
    digits[length] = '\0';

    return strtol(digits,
                  NULL,
                  10);
}

/**
 * @brief An attribute's value as a GUID, lower-cased; "" when it has none.
 *
 * @param[in]  _token  the tag.
 * @param[in]  _name   the name.
 * @param[out] _out    receives the result.
 */
static
void
d_internal_guid_attribute(
    const struct dj_xml_token* _token,
    const char*                _name,
    char                       _out[D_INTERNAL_GUID]
)
{
    const char* raw    = NULL;
    size_t      length = 0;

    _out[0] = '\0';

    if ( (!d_xml_attribute(_token,
                           _name,
                           &raw,
                           &length)) ||
         (length >= D_INTERNAL_GUID) )
    {
        return;
    }

    // the GUID's characters
    for (size_t at = 0; at < length; ++at)
    {
        const char c = raw[at];

        _out[at] = ( (c >= 'A') &&
                     (c <= 'Z') ) ? (char)(c - 'A' + 'a') : c;
    }

    _out[length] = '\0';

    return;
}

// 5.3    A slide's layers
//------------------------------------------------------------------------------
// 5.3.1
// dj_internal_timed
//   struct: an object directly on a layer: whether it is a sound and its
//   asset; its z-order; its timeline - where it starts, how long it shows,
//   whether to the timeline's end - and where its length is in the text.
struct dj_internal_timed
{
    bool   sound;
    char   asset[D_INTERNAL_GUID];
    char*  name;
    long   z;
    bool   timed;
    long   start;
    long   duration;
    bool   until_end;
    size_t duration_at;
    size_t duration_length;
};

// 5.3.2
// dj_internal_layer_map
//   struct: one layer of a slide part as its text has it: its name, its
//   timeline's length and where that is in the text, where its shape list
//   ends - or the empty list's tag - and its objects.
struct dj_internal_layer_map
{
    char*                     name;
    long                      length;
    bool                      has_length;
    size_t                    length_at;
    size_t                    length_length;
    bool                      has_list;
    bool                      list_empty;
    size_t                    list_at;
    size_t                    list_end;
    long                      top_z;
    struct dj_internal_timed* timed;
    size_t                    timed_count;
    size_t                    timed_capacity;
};

// 5.3.3
// dj_internal_slide_map
//   struct: a slide part's layers, the base layer first, and the slide's
//   size as its objects record it.
struct dj_internal_slide_map
{
    struct dj_internal_layer_map* layers;
    size_t                        layer_count;
    long                          width;
    long                          height;
};

/**
 * @brief Frees a slide map.
 *
 * @param[in,out] _map  the map; left empty.
 */
static
void
d_internal_release_map(
    struct dj_internal_slide_map* _map
)
{
    for (size_t at = 0; at < _map->layer_count; ++at)
    {
        struct dj_internal_layer_map* const layer = &_map->layers[at];

        // each timed object's name
        for (size_t k = 0; k < layer->timed_count; ++k)
        {
            free(layer->timed[k].name);
        }

        free(layer->timed);
        free(layer->name);
    }

    free(_map->layers);
    memset(_map,
           0,
           sizeof(*_map));

    return;
}

/**
 * @brief A new layer at the end of the map; NULL when memory ran out.
 *
 * @param[in,out] _map   the slide map.
 * @param[in,out] _name  the layer's name, taken.
 * @return the layer; NULL when memory ran out, the name freed.
 */
static
struct dj_internal_layer_map*
d_internal_map_layer(
    struct dj_internal_slide_map* _map,
    char*                         _name
)
{
    struct dj_internal_layer_map* const grown =
        realloc(_map->layers,
                (_map->layer_count + 1u) * sizeof(*grown));

    if ( (!grown) ||
         (!_name) )
    {
        _map->layers = (grown) ? grown : _map->layers;
        free(_name);

        return NULL;
    }

    struct dj_internal_layer_map* const layer = &grown[_map->layer_count];

    memset(layer,
           0,
           sizeof(*layer));
    layer->name   = _name;
    layer->length = -1L;
    layer->top_z  = -1L;
    _map->layers  = grown;
    _map->layer_count++;

    return layer;
}

/**
 * @brief A new object at the end of a layer; NULL when memory ran out.
 *
 * @param[in,out] _layer  the layer.
 * @return the object; NULL when memory ran out.
 */
static
struct dj_internal_timed*
d_internal_map_timed(
    struct dj_internal_layer_map* _layer
)
{
    // grow the objects when they are full
    if (_layer->timed_count == _layer->timed_capacity)
    {
        const size_t capacity = (_layer->timed_capacity == 0)
                              ? 16u
                              : (_layer->timed_capacity * 2u);
        struct dj_internal_timed* const grown =
            realloc(_layer->timed,
                    capacity * sizeof(*grown));

        if (!grown)
        {
            return NULL;
        }

        _layer->timed          = grown;
        _layer->timed_capacity = capacity;
    }

    struct dj_internal_timed* const timed = &_layer->timed[_layer->timed_count];

    memset(timed,
           0,
           sizeof(*timed));
    timed->start = -1L;
    _layer->timed_count++;

    return timed;
}

/**
 * @brief Whether an element's local name, held by start and length, is _name.
 *
 * @param[in] _start   the start.
 * @param[in] _length  the length of `_start`, in bytes.
 * @param[in] _name    the name.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_named(
    const char* _start,
    size_t      _length,
    const char* _name
)
{
    const char* const colon = memchr(_start,
                                     ':',
                                     _length);
    const char* const local = (colon) ? (colon + 1) : _start;
    const size_t      size  = _length - (size_t)(local - _start);

    return ( (strlen(_name) == size) &&
             (memcmp(local,
                     _name,
                     size) == 0) );
}

/**
 * @brief Reads a slide part's layers: the shape list and the timeline
 *        properties of <sld> are the base layer's, those of each <sldLayer> in
 *        its <sldLayerLst> each layer's; an element directly in a layer's shape
 *        list is an object on it, and the first timeline context in its
 *        <tmCtxLst> its timeline.
 *
 * @param[in]  _text    the part's text.
 * @param[in]  _length  the length of `_text`, in bytes.
 * @param[out] _out     receives the map.
 * @return true when read; false when the part is malformed or memory ran out.
 *
 * Long as a slide part's base layer and each of its layers are read, their
 * shapes and timelines, in one scan.
 */
static
bool
d_internal_map_slide(
    const char*                   _text,
    size_t                        _length,
    struct dj_internal_slide_map* _out
)
{
    struct dj_xml       xml      = {0};
    struct dj_xml_token token    = {0};
    const char**        names    = NULL;
    size_t*             sizes    = NULL;
    size_t              depth    = 0;
    size_t              capacity = 0;
    long                owner    = -1L;
    long                list     = -1L;
    long                object   = -1L;
    bool                ok       = true;

    struct dj_internal_layer_map* layer = NULL;
    struct dj_internal_timed*     timed = NULL;

    memset(_out,
           0,
           sizeof(*_out));
    d_xml_begin(&xml,
                _text,
                _length);

    while ( (ok) &&
            (d_xml_next(&xml,
                        &token)) )
    {
        // an end tag: the element it closes, and what closing it ends
        if (token.kind == D_XML_CLOSE)
        {
            depth = (depth > 0u) ? (depth - 1u) : 0u;

            if ((long)depth == object)
            {
                object = -1L;
                timed  = NULL;
            }

            if ((long)depth == list)
            {
                layer->list_at = token.start;
                list           = -1L;
            }

            if ((long)depth == owner)
            {
                owner = -1L;
            }

            continue;
        }

        // only tags say anything
        if ( (token.kind != D_XML_START) &&
             (token.kind != D_XML_EMPTY) )
        {
            continue;
        }

        const long here = (long)depth;

        // the base layer: the slide itself
        if ( (here == 0L) &&
             (d_xml_is(&token,
                       "sld")) )
        {
            layer = d_internal_map_layer(_out,
                                         d_internal_copy_text(""));
            owner = 0L;
            ok    = (layer != NULL);
        }
        // a layer over it
        else if ( (here == 2L)            &&
                  (d_xml_is(&token,
                            "sldLayer"))  &&
                  (d_internal_named(names[1],
                                    sizes[1],
                                    "sldLayerLst")) )
        {
            char* const name = d_internal_attribute(&token,
                                                    "name");

            layer = d_internal_map_layer(_out,
                                         (name) ? name
                                                : d_internal_copy_text(""));
            owner = 2L;
            ok    = (layer != NULL);
        }
        // a layer's timeline: its length
        else if ( (owner >= 0L)          &&
                  (here == owner + 1L)   &&
                  (d_xml_is(&token,
                            "tmProps"))  &&
                  (!layer->has_length) )
        {
            layer->has_length = d_internal_value_at(&token,
                                                    _text,
                                                    "min",
                                                    &layer->length_at,
                                                    &layer->length_length);
            layer->length     = d_internal_long_attribute(&token,
                                                          "min",
                                                          -1L);
        }
        // a layer's shape list
        else if ( (owner >= 0L)           &&
                  (here == owner + 1L)    &&
                  (d_xml_is(&token,
                            "shapeLst"))  &&
                  (!layer->has_list) )
        {
            layer->has_list = true;

            if (token.kind == D_XML_EMPTY)
            {
                layer->list_empty = true;
                layer->list_at    = token.start;
                layer->list_end   = token.end;
            }
            else
            {
                list = here;
            }
        }
        // an object on a layer
        else if ( (list >= 0L) &&
                  (here == list + 1L) )
        {
            timed = d_internal_map_timed(layer);
            ok    = (timed != NULL);

            if (ok)
            {
                timed->sound = d_xml_is(&token,
                                        "sound");
                timed->z     = d_internal_long_attribute(&token,
                                                         "zOrder",
                                                         -1L);
                layer->top_z = (timed->z > layer->top_z) ? timed->z
                                                         : layer->top_z;

                if (timed->sound)
                {
                    d_internal_guid_attribute(&token,
                                              "assetG",
                                              timed->asset);
                    timed->name = d_internal_attribute(&token,
                                                       "name");
                }

                object = (token.kind == D_XML_START) ? here : -1L;
            }
        }
        // an object's timeline
        else if ( (object >= 0L)                  &&
                  (timed)                         &&
                  (!timed->timed)                 &&
                  (here == object + 2L)           &&
                  (d_internal_named(names[object + 1L],
                                    sizes[object + 1L],
                                    "tmCtxLst"))  &&
                  ( (d_xml_is(&token,
                              "tmCtx"))     ||
                    (d_xml_is(&token,
                              "txtTmCtx"))  ||
                    (d_xml_is(&token,
                              "sndTmCtx")) ) )
        {
            const char* until  = NULL;
            size_t      length = 0;

            timed->timed     = d_internal_value_at(&token,
                                                   _text,
                                                   "dur",
                                                   &timed->duration_at,
                                                   &timed->duration_length);
            timed->start     = d_internal_long_attribute(&token,
                                                         "start",
                                                         0L);
            timed->duration  = d_internal_long_attribute(&token,
                                                         "dur",
                                                         0L);
            timed->until_end = ( (d_xml_attribute(&token,
                                                  "untilEnd",
                                                  &until,
                                                  &length))  &&
                                 (length == 4u)              &&
                                 (memcmp(until,
                                         "true",
                                         4u) == 0) );
        }

        // the slide's size, from the first object that records it
        if ( (_out->width == 0L) &&
             (d_xml_is(&token,
                       "sldSz")) )
        {
            _out->width  = d_internal_long_attribute(&token,
                                                     "w",
                                                     0L);
            _out->height = d_internal_long_attribute(&token,
                                                     "h",
                                                     0L);
        }

        // a start tag is open until its end tag
        if (token.kind == D_XML_START)
        {
            // grow the stack when it is full
            if (depth == capacity)
            {
                const size_t grown_to = (capacity == 0) ? 64u : (capacity * 2u);
                const char** const grown_names =
                    realloc(names,
                            grown_to * sizeof(*names));

                if (grown_names)
                {
                    names = grown_names;
                }

                size_t* const grown_sizes = realloc(sizes,
                                                    grown_to * sizeof(*sizes));

                if (grown_sizes)
                {
                    sizes = grown_sizes;
                }

                ok       = ( (grown_names) &&
                             (grown_sizes) );
                capacity = (ok) ? grown_to : capacity;
            }

            if (ok)
            {
                names[depth] = token.name;
                sizes[depth] = token.name_length;
                depth++;
            }
        }
    }

    free(names);
    free(sizes);

    // malformed markup is not a slide to change
    if ( (!ok)                        ||
         (token.kind == D_XML_ERROR)  ||
         (_out->layer_count == 0) )
    {
        d_internal_release_map(_out);

        return false;
    }

    return true;
}

// 5.4    The story part's assets
//------------------------------------------------------------------------------
/**
 * @brief The audio assets of the story part, and its captions: each <audio>
 *        with a GUID, its display name, its captions' GUID and its stream
 *        checksum; each <media> of type Vtt, its GUID and display name.
 *
 * @param[in,out] _state  the driver's state.
 * @return true when read; false when the part cannot be read or memory ran out.
 *
 * Long as each audio asset and each caption of the story part is read in one
 * scan.
 */
static
bool
d_internal_read_assets(
    struct dj_internal_articulate* _state
)
{
    size_t      length = 0;
    char* const text   = d_internal_read_part(_state->zip,
                                              D_INTERNAL_STORY_PART,
                                              &length,
                                              NULL,
                                              0);

    // a story part that cannot be read has no assets to tie sounds to
    if (!text)
    {
        return true;
    }

    struct dj_xml       xml    = {0};
    struct dj_xml_token token  = {0};
    bool                ok     = true;
    bool                inside = false;
    bool                stream = false;

    d_xml_begin(&xml,
                text,
                length);

    while ( (ok) &&
            (d_xml_next(&xml,
                        &token)) )
    {
        // an audio asset begins
        if ( (token.kind == D_XML_START)  &&
             (d_xml_is(&token,
                       "audio"))          &&
             (d_internal_has_attribute(&token,
                                       "g")) )
        {
            struct dj_internal_asset* const grown =
                realloc(_state->assets,
                        (_state->asset_count + 1u) * sizeof(*grown));

            ok = (grown != NULL);

            if (ok)
            {
                struct dj_internal_asset* const asset =
                    &grown[_state->asset_count];

                memset(asset,
                       0,
                       sizeof(*asset));
                d_internal_guid_attribute(&token,
                                          "g",
                                          asset->guid);
                d_internal_guid_attribute(&token,
                                          "ClosedCaptionsAssetGuid",
                                          asset->captions);
                asset->display  = d_internal_attribute(&token,
                                                       "displayName");
                _state->assets  = grown;
                _state->asset_count++;
                inside          = true;
            }
        }
        // its checksum
        else if ( (inside)                     &&
                  (token.kind == D_XML_START)  &&
                  (d_xml_is(&token,
                            "stream")) )
        {
            stream = true;
        }
        else if ( (inside)  &&
                  (stream)  &&
                  (token.kind == D_XML_TEXT) )
        {
            struct dj_internal_asset* const asset =
                &_state->assets[_state->asset_count - 1u];

            asset->has_md5 = d_internal_hex_digest(token.text,
                                                   token.text_length,
                                                   asset->md5);
        }
        else if (token.kind == D_XML_CLOSE)
        {
            stream = ( (stream)              &&
                       (!d_xml_is(&token,
                                  "stream")) );
            inside = ( (inside)             &&
                       (!d_xml_is(&token,
                                  "audio")) );
        }

        // a captions asset
        if ( ( (token.kind == D_XML_START) ||
               (token.kind == D_XML_EMPTY) ) &&
             (d_xml_is(&token,
                       "media")) )
        {
            char* const type = d_internal_attribute(&token,
                                                    "type");

            if ( (type) &&
                 (strcmp(type,
                         "Vtt") == 0) )
            {
                struct dj_internal_caption* const grown =
                    realloc(_state->captions,
                            (_state->caption_count + 1u) * sizeof(*grown));

                ok = (grown != NULL);

                if (ok)
                {
                    struct dj_internal_caption* const caption =
                        &grown[_state->caption_count];

                    memset(caption,
                           0,
                           sizeof(*caption));
                    d_internal_guid_attribute(&token,
                                              "g",
                                              caption->guid);
                    caption->display  = d_internal_attribute(&token,
                                                             "displayName");
                    _state->captions  = grown;
                    _state->caption_count++;
                }
            }

            free(type);
        }
    }

    free(text);

    return ok;
}

/**
 * @brief The asset a GUID names, or NULL.
 *
 * @param[in] _state  the driver's state.
 * @param[in] _guid   the GUID.
 * @return the asset; NULL for none.
 */
static
const struct dj_internal_asset*
d_internal_asset_of(
    const struct dj_internal_articulate* _state,
    const char*                          _guid
)
{
    // the asset by its GUID
    for (size_t at = 0; at < _state->asset_count; ++at)
    {
        if (strcmp(_state->assets[at].guid,
                   _guid) == 0)
        {
            return &_state->assets[at];
        }
    }

    return NULL;
}

/**
 * @brief The name of the captions a GUID names, or "".
 *
 * @param[in] _state  the driver's state.
 * @param[in] _guid   the GUID.
 * @return the name; "" for none.
 */
static
const char*
d_internal_caption_of(
    const struct dj_internal_articulate* _state,
    const char*                          _guid
)
{
    for (size_t at = 0;
         ( (_guid[0] != '\0')           &&
           (at < _state->caption_count) );
         ++at)
    {
        // the caption's display text; empty when it has none
        if (strcmp(_state->captions[at].guid,
                   _guid) == 0)
        {
            return (_state->captions[at].display) ? _state->captions[at].display
                                                  : "";
        }
    }

    return "";
}

/**
 * @brief The media part of the story whose bytes have a checksum, or NULL: what
 *        ties an asset to the part it is.
 *
 * @param[in] _state  the driver's state.
 * @param[in] _md5    the checksum.
 * @return the part; NULL for none.
 */
static
const char*
d_internal_part_of_digest(
    const struct dj_internal_articulate* _state,
    const unsigned char*                 _md5
)
{
    for (size_t at = 0; at < _state->digest_count; ++at)
    {
        // the part whose audio has this digest
        if (memcmp(_state->digests[at].md5,
                   _md5,
                   16u) == 0)
        {
            return _state->digests[at].part;
        }
    }

    return NULL;
}

/**
 * @brief The audio part, other than _except, whose bytes have a checksum; NULL
 *        for none.
 *
 * @param[in] _state   the driver's state.
 * @param[in] _md5     the checksum.
 * @param[in] _except  the part set aside.
 * @return the part; NULL for none.
 *
 * Two parts with one checksum are two assets the XML cannot tell apart, since a
 * checksum is all that ties an asset to its part.
 */
static
const char*
d_internal_same_audio(
    const struct dj_internal_articulate* _state,
    const unsigned char*                 _md5,
    const char*                          _except
)
{
    for (size_t at = 0; at < _state->digest_count; ++at)
    {
        if ( (memcmp(_state->digests[at].md5,
                     _md5,
                     16u) == 0) &&
             ( (!_except) ||
               (strcmp(_state->digests[at].part,
                       _except) != 0) ) )
        {
            return _state->digests[at].part;
        }
    }

    return NULL;
}

/**
 * @brief An audio part's checksum, as its bytes now are.
 *
 * @param[in,out] _state  the driver's state.
 * @param[in]     _part   the part's name.
 * @param[in]     _md5    the checksum.
 * @return true when set; false when memory runs out.
 */
static
bool
d_internal_set_digest(
    struct dj_internal_articulate* _state,
    const char*                    _part,
    const unsigned char*           _md5
)
{
    for (size_t at = 0; at < _state->digest_count; ++at)
    {
        // a part digested before has its digest replaced
        if (strcmp(_state->digests[at].part,
                   _part) == 0)
        {
            memcpy(_state->digests[at].md5,
                   _md5,
                   16u);

            return true;
        }
    }

    struct dj_internal_digest* const grown =
        realloc(_state->digests,
                (_state->digest_count + 1u) * sizeof(*grown));
    char* const copy = d_internal_copy_text(_part);

    if ( (!grown) ||
         (!copy) )
    {
        _state->digests = (grown) ? grown : _state->digests;
        free(copy);

        return false;
    }

    memcpy(grown[_state->digest_count].md5,
           _md5,
           16u);
    grown[_state->digest_count].part = copy;
    _state->digests = grown;
    _state->digest_count++;

    return true;
}

/**
 * @brief The checksum of each audio part the story's slides use; two parts that
 *        hold the same audio are noted.
 *
 * @param[in,out] _state  the driver's state.
 * @return true when done; false when memory runs out.
 */
static
bool
d_internal_digest_media(
    struct dj_internal_articulate* _state
)
{
    // every slide's audio, digested
    for (size_t slide = 1u;
         slide <= d_story_slide_count(_state->story);
         ++slide)
    {
        for (size_t audio = 1u;
             audio <= d_story_audio_count(_state->story,
                                          slide);
             ++audio)
        {
            const char* const part  = d_story_audio_name(_state->story,
                                                         slide,
                                                         audio);
            bool              known = false;

            for (size_t at = 0; at < _state->digest_count; ++at)
            {
                known = ( (known)             ||
                          (strcmp(_state->digests[at].part,
                                  part) == 0) );
            }

            const size_t index = d_zip_find(_state->zip,
                                            part);

            // a part already summed, or not held, is not summed again
            if ( (known) ||
                 (index == D_ZIP_NONE) )
            {
                continue;
            }

            unsigned char* bytes  = NULL;
            size_t         length = 0;

            // audio that cannot be read is passed over
            if (!d_zip_read(_state->zip,
                            index,
                            &bytes,
                            &length,
                            NULL,
                            0))
            {
                continue;
            }

            struct dj_internal_digest* const grown =
                realloc(_state->digests,
                        (_state->digest_count + 1u) * sizeof(*grown));
            char* const copy = d_internal_copy_text(part);

            if ( (!grown) ||
                 (!copy) )
            {
                _state->digests = (grown) ? grown : _state->digests;
                free(copy);
                free(bytes);

                return false;
            }

            d_internal_md5(bytes,
                           length,
                           grown[_state->digest_count].md5);
            grown[_state->digest_count].part = copy;
            _state->digests = grown;
            _state->digest_count++;
            free(bytes);

            const char* const twin =
                d_internal_same_audio(_state,
                                      grown[_state->digest_count - 1u].md5,
                                      copy);

            // the same audio twice: its sounds cannot be told apart
            if (twin)
            {
                char note[512] = {0};

                (void)snprintf(note,
                               sizeof(note),
                               "%s and %s hold the same audio, so a sound "
                               "playing either is listed with the first, and "
                               "neither can be replaced here",
                               twin,
                               copy);
                (void)d_story_note(_state->story,
                                   note);
            }
        }
    }

    return true;
}

/**
 * @brief Records a sound read from a slide, where the model has it.
 *
 * @param[in,out] _state   the driver's state.
 * @param[in]     _slide   the slide's index, from 0.
 * @param[in]     _layer   the layer's index, from 0.
 * @param[in]     _sound   the sound's index, from 0.
 * @param[in]     _asset   the asset's GUID.
 * @param[in]     _media   the media part's name.
 * @param[in]     _start   where it starts, in milliseconds.
 * @param[in]     _length  how long it plays.
 * @return true when recorded; false when memory runs out.
 */
static
bool
d_internal_place(
    struct dj_internal_articulate* _state,
    size_t                         _slide,
    size_t                         _layer,
    size_t                         _sound,
    const char*                    _asset,
    const char*                    _media,
    long                           _start,
    long                           _length
)
{
    struct dj_internal_placed* const grown =
        realloc(_state->placed,
                (_state->placed_count + 1u) * sizeof(*grown));
    char* const media = d_internal_copy_text(_media);

    if ( (!grown) ||
         (!media) )
    {
        _state->placed = (grown) ? grown : _state->placed;
        free(media);

        return false;
    }

    struct dj_internal_placed* const placed = &grown[_state->placed_count];

    memset(placed,
           0,
           sizeof(*placed));
    placed->slide  = _slide;
    placed->layer  = _layer;
    placed->sound  = _sound;
    placed->media  = media;
    placed->start  = _start;
    placed->length = _length;
    (void)snprintf(placed->asset,
                   sizeof(placed->asset),
                   "%s",
                   _asset);
    _state->placed = grown;
    _state->placed_count++;

    return true;
}

/**
 * @brief Each slide's layers and the sounds on them, into the story: a sound
 *        whose asset names no media part the slides use is left out, and noted.
 *
 * @param[in,out] _state  the driver's state.
 * @return true when built; false when memory runs out.
 *
 * Long as each slide's layers and each sound on them are added to the story in
 * turn.
 */
static
bool
d_internal_build_layers(
    struct dj_internal_articulate* _state
)
{
    bool ok = ( (d_internal_read_assets(_state))  &&
                (d_internal_digest_media(_state)) );

    for (size_t slide = 0;
         ( (ok)                               &&
           (slide < _state->slide_part_count) );
         ++slide)
    {
        size_t      length = 0;
        char* const text   = d_internal_read_part(_state->zip,
                                                  _state->slide_parts[slide],
                                                  &length,
                                                  NULL,
                                                  0);

        struct dj_internal_slide_map map = {0};

        // a slide part that cannot be mapped has no layers to show
        if ( (!text) ||
             (!d_internal_map_slide(text,
                                    length,
                                    &map)) )
        {
            free(text);

            continue;
        }

        for (size_t layer = 0;
             ( (ok)                      &&
               (layer < map.layer_count) );
             ++layer)
        {
            const struct dj_internal_layer_map* const each =
                &map.layers[layer];

            ok = (d_story_add_layer(_state->story,
                                    slide,
                                    each->name,
                                    each->length) != D_STORY_NONE);

            for (size_t k = 0;
                 ( (ok)                    &&
                   (k < each->timed_count) );
                 ++k)
            {
                const struct dj_internal_timed* const timed = &each->timed[k];

                // only a sound is audio on a layer
                if (!timed->sound)
                {
                    continue;
                }

                const struct dj_internal_asset* const asset =
                    d_internal_asset_of(_state,
                                        timed->asset);
                const char* const media =
                    ( (asset)          &&
                      (asset->has_md5) )
                        ? d_internal_part_of_digest(_state,
                                                    asset->md5)
                        : NULL;

                // a sound whose media cannot be found is told, not shown
                if (!media)
                {
                    char note[256] = {0};

                    (void)snprintf(note,
                                   sizeof(note),
                                   "a sound on slide %zu plays an asset (%s) "
                                   "whose media part was not found; it is "
                                   "not listed",
                                   slide + 1u,
                                   timed->asset);
                    (void)d_story_note(_state->story,
                                       note);

                    continue;
                }

                const char* const label =
                    ( (asset->display)            &&
                      (asset->display[0] != '\0') )
                        ? asset->display
                        : (timed->name) ? timed->name : "";
                const size_t sound =
                    d_story_add_sound(_state->story,
                                      slide,
                                      layer,
                                      media,
                                      label,
                                      d_internal_caption_of(_state,
                                                            asset->captions),
                                      (timed->start >= 0L) ? timed->start : 0L,
                                      (timed->timed) ? timed->duration : -1L);

                ok = ( (sound != D_STORY_NONE)                  &&
                       (d_internal_place(_state,
                                         slide,
                                         layer,
                                         sound,
                                         timed->asset,
                                         media,
                                         (timed->start >= 0L) ? timed->start
                                                              : 0L,
                                         (timed->timed) ? timed->duration
                                                        : -1L)) );
            }
        }

        d_internal_release_map(&map);
        free(text);
    }

    return ok;
}

// 5.5    Lengths in the model
//------------------------------------------------------------------------------
/**
 * @brief A layer's timeline made long enough to hold what ends at _end, in the
 *        model: never shorter, and to the timeline's step.
 *
 * @param[in,out] _state  the driver's state.
 * @param[in]     _slide  the slide's index, from 0.
 * @param[in]     _layer  the layer's index, from 0.
 * @param[in]     _end    where what it must hold ends, in milliseconds.
 */
static
void
d_internal_lengthen(
    struct dj_internal_articulate* _state,
    size_t                         _slide,
    size_t                         _layer,
    long                           _end
)
{
    const long now  = d_story_layer_length(_state->story,
                                           _slide + 1u,
                                           _layer);
    const long need = d_internal_grid(_end);

    // a timeline already long enough is left as it is
    if ( (now >= 0L) &&
         (need > now) )
    {
        (void)d_story_set_layer_length(_state->story,
                                       _slide,
                                       _layer,
                                       need);
    }

    return;
}

/**
 * @brief The model told of a part's new audio: each sound that plays it as long
 *        as the audio, and its layer long enough; its captions, if it has any,
 *        noted as following the old audio still.
 *
 * @param[in,out] _state     the driver's state.
 * @param[in]     _media     the media part's name.
 * @param[in]     _facts     the new audio's facts.
 * @param[in]     _measured  whether the facts could be measured.
 * @param[in]     _source    the new file's path, as a note names it.
 */
static
void
d_internal_measured(
    struct dj_internal_articulate* _state,
    const char*                    _media,
    const struct dj_audio_facts*   _facts,
    bool                           _measured,
    const char*                    _source
)
{
    for (size_t at = 0; at < _state->placed_count; ++at)
    {
        struct dj_internal_placed* const placed = &_state->placed[at];

        // only the sounds that play the part
        if (strcmp(placed->media,
                   _media) != 0)
        {
            continue;
        }

        const char* const captions  =
            d_story_sound_captions(_state->story,
                                   placed->slide + 1u,
                                   placed->layer,
                                   placed->sound + 1u);
        char              was[160]  = {0};
        char              note[512] = {0};

        // the name a reader knew it by, for the note; now the new file's
        (void)snprintf(was,
                       sizeof(was),
                       "%s",
                       d_story_sound_label(_state->story,
                                           placed->slide + 1u,
                                           placed->layer,
                                           placed->sound + 1u));
        (void)d_story_set_sound_label(_state->story,
                                      placed->slide,
                                      placed->layer,
                                      placed->sound,
                                      d_internal_base_name(_source));

        if (_measured)
        {
            placed->length = (long)_facts->milliseconds;
            (void)d_story_set_sound_length(_state->story,
                                           placed->slide,
                                           placed->layer,
                                           placed->sound,
                                           placed->length);
            d_internal_lengthen(_state,
                                placed->slide,
                                placed->layer,
                                placed->start + placed->length);
        }
        else
        {
            (void)snprintf(note,
                           sizeof(note),
                           "the length of %s could not be read, so the "
                           "timeline of slide %zu.%zu is as it was",
                           _source,
                           d_story_slide_scene(_state->story,
                                               placed->slide + 1u),
                           d_story_slide_number(_state->story,
                                                placed->slide + 1u));
            (void)d_story_note(_state->story,
                               note);
        }

        // captions that described the old audio
        if (captions[0] != '\0')
        {
            (void)snprintf(note,
                           sizeof(note),
                           "slide %zu.%zu: the captions %s were written for "
                           "%s, which %s replaced; check them in Storyline",
                           d_story_slide_scene(_state->story,
                                               placed->slide + 1u),
                           d_story_slide_number(_state->story,
                                                placed->slide + 1u),
                           captions,
                           was,
                           d_internal_base_name(_source));
            (void)d_story_note(_state->story,
                               note);
        }
    }

    return;
}

// 5.6    Adding
//------------------------------------------------------------------------------
/**
 * @brief The addition, not yet saved, that made a media part; NULL for none.
 *
 * @param[in] _state  the driver's state.
 * @param[in] _part   the part's name.
 * @return the addition; NULL for none.
 */
static
struct dj_internal_addition*
d_internal_addition_of(
    struct dj_internal_articulate* _state,
    const char*                    _part
)
{
    for (size_t at = 0; at < _state->addition_count; ++at)
    {
        if ( (!_state->additions[at].applied) &&
             (strcmp(_state->additions[at].part,
                     _part) == 0) )
        {
            return &_state->additions[at];
        }
    }

    return NULL;
}

/**
 * @brief A new media part with the file's bytes, and the sound and the asset a
 *        save will write for it, recorded; the model told of the sound, and of
 *        its layer made long enough.
 *
 * @param[in,out] _state     the driver's state.
 * @param[in]     _slide     the slide's index, from 0.
 * @param[in]     _layer     the layer's index, from 0.
 * @param[in]     _source    the file's path.
 * @param[in]     _bytes     its bytes.
 * @param[in]     _length    how many there are.
 * @param[in]     _start     where it starts, in milliseconds.
 * @param[out]    _problem   receives why it was refused.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true when added; false when refused, `_problem` saying why.
 *
 * Only MP3 is added: it is what a .story keeps its audio as, and the only
 * format its assets are known to describe.
 *
 * Long as each check an added clip needs, and each thing it records, is a step.
 */
static
bool
d_internal_add_audio(
    void*                _state,
    size_t               _slide,
    size_t               _layer,
    const char*          _source,
    const unsigned char* _bytes,
    size_t               _length,
    long                 _start,
    char*                _problem,
    size_t               _capacity
)
{
    struct dj_internal_articulate* const state = _state;
    struct dj_audio_facts                facts = {0};

    // a slide the driver did not read cannot be given audio
    if (_slide >= state->slide_part_count)
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "no such slide part",
                                  NULL);
    }

    // only MP3 audio that can be measured
    if ( (!d_audio_facts(_bytes,
                         _length,
                         &facts)) ||
         (facts.format != D_AUDIO_MP3) )
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  _source,
                                  "not MP3 audio whose length can be read; "
                                  "only MP3 is added");
    }

    unsigned char     md5[16] = {0};
    const char*       twin    = NULL;

    d_internal_md5(_bytes,
                   _length,
                   md5);
    twin = d_internal_same_audio(state,
                                 md5,
                                 NULL);

    // audio the story holds already would be an asset it cannot tell apart
    if (twin)
    {
        char message[320] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "the story holds this audio already, as %s",
                       twin);

        return d_internal_problem(_problem,
                                  _capacity,
                                  _source,
                                  message);
    }

    char name[64] = {0};

    // a media part name the package does not hold yet
    do
    {
        char word[16] = {0};

        d_internal_new_word(state,
                            word,
                            11u);
        (void)snprintf(name,
                       sizeof(name),
                       "story/media/R%s.mp3",
                       word);
    }
    while (d_zip_find(state->zip,
                      name) != D_ZIP_NONE);

    struct dj_internal_addition* const grown =
        realloc(state->additions,
                (state->addition_count + 1u) * sizeof(*grown));

    if (!grown)
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "out of memory",
                                  NULL);
    }

    state->additions = grown;

    struct dj_internal_addition* const addition =
        &grown[state->addition_count];
    char* const full = d_fs_full_path(_source);

    memset(addition,
           0,
           sizeof(*addition));
    addition->slide   = _slide;
    addition->layer   = _layer;
    addition->part    = d_internal_copy_text(name);
    addition->display = d_internal_copy_text(d_internal_base_name(_source));
    addition->source  = d_internal_copy_text((full) ? full : _source);
    addition->start   = _start;
    addition->facts   = facts;
    addition->length  = _length;
    free(full);
    d_internal_md5(_bytes,
                   _length,
                   addition->md5);
    d_internal_new_guid(state,
                        addition->asset);
    d_internal_new_guid(state,
                        addition->version);
    d_internal_new_guid(state,
                        addition->cache);
    d_internal_new_guid(state,
                        addition->sound);
    d_internal_now(addition->added);

    char rel[20] = {0};

    d_internal_new_word(state,
                        rel,
                        16u);

    // the id as Storyline writes them: R and sixteen hex digits
    for (size_t at = 0; at < 16u; ++at)
    {
        rel[at] = "0123456789abcdef"[(unsigned char)rel[at] % 16u];
    }

    (void)snprintf(addition->rel,
                   sizeof(addition->rel),
                   "R%s",
                   rel);

    // the part, then the model's sound
    if ( (!addition->part)     ||
         (!addition->display)  ||
         (!addition->source)   ||
         (!d_zip_add(state->zip,
                     name,
                     _bytes,
                     _length)) )
    {
        free(addition->part);
        free(addition->display);
        free(addition->source);

        return d_internal_problem(_problem,
                                  _capacity,
                                  "out of memory",
                                  NULL);
    }

    state->addition_count++;

    if (!d_internal_set_digest(state,
                               name,
                               md5))
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "out of memory",
                                  NULL);
    }

    const size_t sound = d_story_add_sound(state->story,
                                           _slide,
                                           _layer,
                                           name,
                                           addition->display,
                                           "",
                                           _start,
                                           (long)facts.milliseconds);

    if ( (sound == D_STORY_NONE) ||
         (!d_internal_place(state,
                            _slide,
                            _layer,
                            sound,
                            addition->asset,
                            name,
                            _start,
                            (long)facts.milliseconds)) )
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "out of memory",
                                  NULL);
    }

    d_internal_lengthen(state,
                        _slide,
                        _layer,
                        _start + (long)facts.milliseconds);

    return true;
}

// 5.7    Saving
//------------------------------------------------------------------------------
/**
 * @brief An added clip's asset, as the story part lists its audio: allocated,
 *        or NULL when memory ran out.
 *
 * @param[in] _addition  the addition.
 * @param[in] _cache     the directory of the decoded copies.
 * @return the asset, for the caller to free; NULL when memory ran out.
 *
 * Its decoded copy is Storyline's to make: the props name a file no machine
 * holds yet, beside the copies the course already names where it names one.
 */
static
char*
d_internal_asset_text(
    const struct dj_internal_addition* _addition,
    const char*                        _cache
)
{
    char lower[33]  = {0};
    char upper[33]  = {0};
    char base64[23] = {0};

    d_internal_spell(_addition->md5,
                     lower,
                     upper,
                     base64);

    char* const display = d_internal_escaped(_addition->display);
    char* const source  = d_internal_escaped(_addition->source);
    char* const folder  = d_internal_escaped(_cache);

    const unsigned long long samples = _addition->facts.samples;
    const size_t             size    = 2048u + (2u * strlen((source) ? source
                                                                    : "")) +
                                       strlen((display) ? display : "") +
                                       strlen((folder) ? folder : "");
    char* const              out     = malloc(size);

    if ( (display)  &&
         (source)   &&
         (folder)   &&
         (out) )
    {
        (void)snprintf(out,
                       size,
                       "<audio g=\"%s\" verG=\"%s\" type=\"Mp3\" "
                       "displayName=\"%s\" origFile=\"%s\" source=\"%s\" "
                       "useCnt=\"0\" bytes=\"%zu\" modDT=\"%s\" addDT=\"%s\" "
                       "hasClosedCaptions=\"false\" origBytes=\"%zu\" "
                       "origModDT=\"%s\"><langAltText /><md5Checksum>"
                       "<stream>%s</stream><source>%s</source></md5Checksum>"
                       "<props valid=\"true\" file=\"%s%s.wav\" bytes=\"%llu\" "
                       "channels=\"1\" samples=\"%lu\" bits=\"%llu\" "
                       "sampleCnt=\"%llu\" startPt=\"%lu\" mp3=\"false\" "
                       "origFile=\"%s\" /></audio>",
                       _addition->asset,
                       _addition->version,
                       display,
                       source,
                       source,
                       _addition->length,
                       _addition->added,
                       _addition->added,
                       _addition->length,
                       _addition->added,
                       lower,
                       lower,
                       folder,
                       _addition->cache,
                       (samples * 2ull) + D_INTERNAL_START_POINT,
                       _addition->facts.rate,
                       samples * 2ull,
                       samples,
                       D_INTERNAL_START_POINT,
                       source);
    }

    free(display);
    free(source);
    free(folder);

    if ( (!display)  ||
         (!source)   ||
         (!folder) )
    {
        free(out);

        return NULL;
    }

    return out;
}

/**
 * @brief An added clip's sound, as a layer's shape list holds one: allocated,
 *        or NULL when memory ran out.
 *
 * @param[in,out] _state     the driver's state.
 * @param[in]     _addition  the addition.
 * @param[in]     _z         its place in the layer's order.
 * @param[in]     _width     the slide's width.
 * @param[in]     _height    its height.
 * @return the sound, for the caller to free; NULL when memory ran out.
 *
 * It is placed as Storyline places audio, left of the slide, and plays once, at
 * the volume a new sound has, with no captions.
 *
 * Long as a sound is written as Storyline writes one, attribute by attribute.
 */
static
char*
d_internal_sound_text(
    struct dj_internal_articulate*     _state,
    const struct dj_internal_addition* _addition,
    long                               _z,
    long                               _width,
    long                               _height
)
{
    char guids[11][D_INTERNAL_GUID] = {0};
    char morph[16] = {0};

    for (size_t at = 0; at < 11u; ++at)
    {
        d_internal_new_guid(_state,
                            guids[at]);
    }

    d_internal_new_word(_state,
                        morph,
                        11u);

    char* const  name = d_internal_escaped(_addition->display);
    const size_t size = 4096u + strlen((name) ? name : "");
    char* const  out  = malloc(size);

    if ( (name) &&
         (out) )
    {
        (void)snprintf(
            out,
            size,
            "<sound g=\"%s\" verG=\"%s\" timeManagerVisibilityLocked=\"false\" "
            "typeName=\"\" id=\"-1\" name=\"%s\" state=\"106503\" "
            "zOrder=\"%ld\" editCtx=\"Normal\" initState=\"\" handCur=\"true\" "
            "rot=\"-1\" acc=\"true\" assetG=\"%s\">"
            "<tmProps g=\"%s\" verG=\"%s\" cur=\"0\" min=\"5000\" "
            "visible=\"true\" hideAll=\"false\" />"
            "<tmCtxLst version=\"1\"><sndTmCtx g=\"%s\" verG=\"%s\" "
            "start=\"%ld\" dur=\"%lu\" min=\"250\" max=\"0\" hasMax=\"false\" "
            "alwysShw=\"false\" untilEnd=\"false\" assetStart=\"0\" name=\"\" "
            "audioStart=\"0\" /></tmCtxLst><childLst /><trigLst /><stateLst />"
            "<bG><lineStyle w=\"0\" scale=\"1\" cap=\"def\" join=\"def\" "
            "dash=\"cstm\" cmpnd=\"cstm\"><arrow scale=\"1\"><begin "
            "type=\"def\" sz=\"def\" /><end type=\"def\" sz=\"def\" /></arrow>"
            "</lineStyle><gradOvrlyFill type=\"def\" style=\"def\" "
            "rot=\"none\" angle=\"3.4028235E+38\" blendMode=\"def\" "
            "alpha=\"-1\" scale=\"-1\" reverse=\"none\" "
            "adjustY=\"-2147483648\" overlayFillType=\"Default\"><centerPt "
            "x=\"-1\" y=\"-1\" /><fillRect l=\"0\" t=\"0\" r=\"0\" b=\"0\" />"
            "<stops><stop g=\"%s\" verG=\"%s\" pos=\"0\"><clr><schemeClr "
            "val=\"accent1\" /><tint val=\"66000\" /><satMod val=\"160000\" />"
            "</clr></stop><stop g=\"%s\" verG=\"%s\" pos=\"50\"><clr>"
            "<schemeClr val=\"accent1\" /><tint val=\"44500\" /><satMod "
            "val=\"160000\" /></clr></stop><stop g=\"%s\" verG=\"%s\" "
            "pos=\"100\"><clr><schemeClr val=\"accent1\" /><tint "
            "val=\"23500\" /><satMod val=\"160000\" /></clr></stop></stops>"
            "</gradOvrlyFill><shdw sz=\"-3.4028235E+38\" "
            "blur=\"-3.4028235E+38\" angle=\"-3.4028235E+38\" "
            "dist=\"-3.4028235E+38\"><preset val=\"cstm\" mode=\"cstm\" />"
            "<clr /></shdw></bG><sldSz w=\"%ld\" h=\"%ld\" /><loc l=\"-38\" "
            "t=\"%ld\" r=\"-8\" b=\"%ld\" /><animEffect /><hLink "
            "enabled=\"false\" trigG=\"00000000-0000-0000-0000-000000000000\" "
            "/><propBag><prop><key>morphKey</key><val><str>%s</str></val>"
            "</prop></propBag><dialData dialType=\"None\" "
            "varG=\"00000000-0000-0000-0000-000000000000\" "
            "defVarG=\"00000000-0000-0000-0000-000000000000\" "
            "updateAction=\"drag\" increment=\"1\" rotation=\"180\" "
            "rotationIndicatorOffsetDegrees=\"0\" "
            "indicatorPaintMode=\"Always\"><values start=\"0\" end=\"12\" />"
            "<rotationPoint xOffset=\"0\" yOffset=\"0\" /></dialData>"
            "<langText /><langAltText /><sndProps volume=\"50\" "
            "mute=\"false\" loop=\"false\" playAll=\"false\" "
            "advMode=\"auto\" /></sound>",
            _addition->sound,
            guids[0],
            name,
            _z,
            _addition->asset,
            guids[1],
            guids[2],
            guids[3],
            guids[4],
            _addition->start,
            _addition->facts.milliseconds,
            guids[5],
            guids[6],
            guids[7],
            guids[8],
            guids[9],
            guids[10],
            _width,
            _height,
            (_height > 58L) ? (_height - 58L) : 0L,
            (_height > 29L) ? (_height - 29L) : 29L,
            morph);
    }

    free(name);

    if (!name)
    {
        free(out);

        return NULL;
    }

    return out;
}

/**
 * @brief Whether a save has anything here to write: a replacement not yet
 *        applied, or an addition.
 *
 * @param[in] _state  the driver's state.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_pending(
    const struct dj_internal_articulate* _state
)
{
    for (size_t at = 0; at < _state->change_count; ++at)
    {
        if (!_state->changes[at].applied)
        {
            return true;
        }
    }

    for (size_t at = 0; at < _state->addition_count; ++at)
    {
        if (!_state->additions[at].applied)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief In every XML part: each audio asset of a replaced part takes the new
 *        file's size, name and place, and a decoded copy to be made again; each
 *        added clip's asset is listed after the part's last audio asset, or
 *        first in its media list.
 *
 * @param[in,out] _state    the driver's state.
 * @param[out]    _guids    receives the GUIDs of the replaced parts' assets,
 *                          for the caller to free.
 * @param[out]    _changes  receives each GUID's change, for the caller to free.
 * @param[out]    _count    receives how many there are.
 * @return true when written; false when a part cannot be or memory ran out.
 *
 * The GUIDs of the replaced parts' assets are gathered for the slides.
 *
 * Long as every XML part is rewritten for each replaced part's assets and each
 * added clip's, in one pass.
 *
 * Nested seven deep where each change's GUID is gathered, inside the scan over
 * each part's tags and each change, whose state every level shares.
 */
static
bool
d_internal_write_assets(
    struct dj_internal_articulate* _state,
    char                           (**_guids)[D_INTERNAL_GUID],
    size_t**                       _changes,
    size_t*                        _count
)
{
    bool ok = true;

    for (size_t index = 0;
         ( (ok)                               &&
           (index < d_zip_count(_state->zip)) );
         ++index)
    {
        // only XML parts list assets
        if (!d_internal_ends_with(d_zip_name(_state->zip,
                                             index),
                                  ".xml"))
        {
            continue;
        }

        unsigned char* bytes  = NULL;
        size_t         length = 0;

        if (!d_zip_read(_state->zip,
                        index,
                        &bytes,
                        &length,
                        NULL,
                        0))
        {
            continue;
        }

        const char* const        text  = (const char*)bytes;
        struct dj_internal_edits edits = { NULL, 0, 0, false };
        struct dj_xml            xml   = {0};
        struct dj_xml_token      token = {0};
        struct dj_xml_token      head  = {0};
        struct dj_xml_token      props = {0};

        memset(&head,
               0,
               sizeof(head));
        memset(&props,
               0,
               sizeof(props));
        bool                     inside     = false;
        bool                     in_stream  = false;
        bool                     has_props  = false;
        bool                     has_list   = false;
        unsigned char            md5[16]    = {0};
        bool                     has_md5    = false;
        size_t                   last       = 0;
        size_t                   first      = 0;
        char                     cache[512] = {0};

        cache[0] = '\0';
        d_xml_begin(&xml,
                    text,
                    length);

        while (d_xml_next(&xml,
                          &token))
        {
            if ( (token.kind == D_XML_START)  &&
                 (d_xml_is(&token,
                           "audio"))          &&
                 (d_internal_has_attribute(&token,
                                           "g")) )
            {
                head      = token;
                inside    = true;
                has_props = false;
                has_md5   = false;
            }
            else if ( (inside)                     &&
                      (token.kind == D_XML_START)  &&
                      (d_xml_is(&token,
                                "stream")) )
            {
                in_stream = true;
            }
            else if ( (inside)     &&
                      (in_stream)  &&
                      (token.kind == D_XML_TEXT) )
            {
                has_md5 = d_internal_hex_digest(token.text,
                                                token.text_length,
                                                md5);
            }
            else if ( (inside)                         &&
                      ( (token.kind == D_XML_EMPTY) ||
                        (token.kind == D_XML_START) )  &&
                      (d_xml_is(&token,
                                "props")) )
            {
                props     = token;
                has_props = true;

                char* const file = d_internal_attribute(&token,
                                                        "file");

                // the folder Storyline keeps decoded copies in
                if ( (file)              &&
                     (cache[0] == '\0')  &&
                     (d_internal_base_name(file) != file) )
                {
                    const size_t span = (size_t)(d_internal_base_name(file) -
                                                 file);

                    if (span < sizeof(cache))
                    {
                        memcpy(cache,
                               file,
                               span);
                        cache[span] = '\0';
                    }
                }

                free(file);
            }
            else if (token.kind == D_XML_CLOSE)
            {
                in_stream = ( (in_stream)           &&
                              (!d_xml_is(&token,
                                         "stream")) );

                // an asset ends: is it one replaced?
                if ( (inside) &&
                     (d_xml_is(&token,
                               "audio")) )
                {
                    inside = false;
                    last   = token.end;

                    for (size_t which = 0;
                         ( (has_md5)                      &&
                           (which < _state->change_count) );
                         ++which)
                    {
                        const struct dj_internal_change* const change =
                            &_state->changes[which];

                        if ( (change->applied) ||
                             (memcmp(change->before,
                                     md5,
                                     16u) != 0) )
                        {
                            continue;
                        }

                        char guid[D_INTERNAL_GUID] = {0};

                        d_internal_guid_attribute(&head,
                                                  "g",
                                                  guid);

                        bool known = false;

                        for (size_t at = 0; at < *_count; ++at)
                        {
                            known = ( (known)                        ||
                                      ( (strcmp((*_guids)[at],
                                                guid) == 0)        &&
                                        ((*_changes)[at] == which) ) );
                        }

                        // the asset's GUID, once, for the slides
                        if (!known)
                        {
                            char (*const grown)[D_INTERNAL_GUID] =
                                realloc(*_guids,
                                        (*_count + 1u) *
                                        sizeof(**_guids));
                            size_t* const grown_changes =
                                realloc(*_changes,
                                        (*_count + 1u) *
                                        sizeof(**_changes));

                            if (grown)
                            {
                                *_guids = grown;
                            }

                            if (grown_changes)
                            {
                                *_changes = grown_changes;
                            }

                            if ( (!grown) ||
                                 (!grown_changes) )
                            {
                                edits.failed = true;

                                break;
                            }

                            memcpy((*_guids)[*_count],
                                   guid,
                                   D_INTERNAL_GUID);
                            (*_changes)[*_count] = which;
                            (*_count)++;
                        }

                        // the file's size, name and place
                        d_internal_set_number(&edits,
                                              &head,
                                              text,
                                              "bytes",
                                              change->length);
                        d_internal_set_number(&edits,
                                              &head,
                                              text,
                                              "origBytes",
                                              change->length);

                        if (change->source)
                        {
                            d_internal_set_attribute(&edits,
                                                     &head,
                                                     text,
                                                     "displayName",
                                                     d_internal_base_name(
                                                         change->source));
                            d_internal_set_attribute(&edits,
                                                     &head,
                                                     text,
                                                     "origFile",
                                                     change->source);
                            d_internal_set_attribute(&edits,
                                                     &head,
                                                     text,
                                                     "source",
                                                     change->source);
                        }

                        // the decoded copy: a new name, and the new numbers
                        if ( (has_props) &&
                             (change->measured) )
                        {
                            char  file[600] = {0};
                            char* old       = d_internal_attribute(&props,
                                                                   "file");

                            const unsigned long long samples =
                                change->facts.samples;

                            const long start_point = d_internal_long_attribute(
                                &props,
                                "startPt",
                                (long)D_INTERNAL_START_POINT);

                            (void)snprintf(file,
                                           sizeof(file),
                                           "%.*s%s.wav",
                                           (old) ? (int)(d_internal_base_name(
                                                             old) - old)
                                                 : 0,
                                           (old) ? old : "",
                                           change->cache);
                            free(old);
                            d_internal_set_attribute(&edits,
                                                     &props,
                                                     text,
                                                     "file",
                                                     file);
                            d_internal_set_number(&edits,
                                                  &props,
                                                  text,
                                                  "samples",
                                                  change->facts.rate);
                            d_internal_set_number(&edits,
                                                  &props,
                                                  text,
                                                  "sampleCnt",
                                                  samples);
                            d_internal_set_number(&edits,
                                                  &props,
                                                  text,
                                                  "bits",
                                                  samples * 2ull);
                            d_internal_set_number(&edits,
                                                  &props,
                                                  text,
                                                  "bytes",
                                                  (samples * 2ull) +
                                                  (unsigned long long)
                                                      start_point);
                            d_internal_set_number(&edits,
                                                  &props,
                                                  text,
                                                  "channels",
                                                  1u);

                            if (change->source)
                            {
                                d_internal_set_attribute(&edits,
                                                         &props,
                                                         text,
                                                         "origFile",
                                                         change->source);
                            }
                        }

                        break;
                    }
                }

                // the first media list's end: where an asset goes in a
                // part that has no audio asset yet
                if ( (d_xml_is(&token,
                               "mediaLst")) &&
                     (first == 0) )
                {
                    first = token.start;
                }
            }

            if ( (token.kind == D_XML_START) &&
                 (d_xml_is(&token,
                           "mediaLst")) )
            {
                has_list = true;
            }
        }

        // the added clips' assets, in a part that lists media
        for (size_t at = 0;
             ( (has_list)                    &&
               (at < _state->addition_count) );
             ++at)
        {
            if (_state->additions[at].applied)
            {
                continue;
            }

            char* const asset = d_internal_asset_text(
                                    &_state->additions[at],
                                    (cache[0] != '\0')
                                        ? cache
                                        : "C:\\Temp\\Articulate\\Storyline\\");

            if (!asset)
            {
                edits.failed = true;

                break;
            }

            d_internal_edit(&edits,
                            (last > 0) ? last : first,
                            0u,
                            asset);
            free(asset);
        }

        ok = ( (!edits.failed)                  &&
               (d_internal_apply_edits(_state->zip,
                                       index,
                                       text,
                                       length,
                                       &edits)) );
        d_internal_release_edits(&edits);
        free(bytes);
    }

    return ok;
}

/**
 * @brief One slide part: each sound of a replaced part plays as long as its new
 *        audio; each clip added to it is placed last on its layer; a layer
 *        whose sounds now run past its end is made long enough, to the
 *        timeline's step, and an object it shows to the end is shown to the new
 *        end.
 *
 * @param[in,out] _state    the driver's state.
 * @param[in]     _slide    the slide's index, from 0.
 * @param[in]     _guids    the replaced parts' assets' GUIDs.
 * @param[in]     _changes  each GUID's change.
 * @param[in]     _count    how many there are.
 * @return true when written; false when the part cannot be or memory ran out.
 *
 * Long as each sound, each added clip and each layer's length is rewritten in
 * one pass over the slide part.
 */
static
bool
d_internal_write_slide(
    struct dj_internal_articulate* _state,
    size_t                         _slide,
    char                           (*_guids)[D_INTERNAL_GUID],
    const size_t*                  _changes,
    size_t                         _count
)
{
    const size_t   index  = d_zip_find(_state->zip,
                                       _state->slide_parts[_slide]);
    unsigned char* bytes  = NULL;
    size_t         length = 0;

    // a slide part the package does not hold has nothing to write
    if ( (index == D_ZIP_NONE) ||
         (!d_zip_read(_state->zip,
                      index,
                      &bytes,
                      &length,
                      NULL,
                      0)) )
    {
        return true;
    }

    const char* const            text  = (const char*)bytes;
    struct dj_internal_slide_map map   = {0};
    struct dj_internal_edits     edits = { NULL, 0, 0, false };

    if (!d_internal_map_slide(text,
                              length,
                              &map))
    {
        free(bytes);

        return true;
    }

    for (size_t layer = 0; layer < map.layer_count; ++layer)
    {
        struct dj_internal_layer_map* const each = &map.layers[layer];
        long                                end  = each->length;
        long                                z    = each->top_z;
        bool                                grew = false;

        // the sounds of replaced parts
        for (size_t k = 0; k < each->timed_count; ++k)
        {
            const struct dj_internal_timed* const timed = &each->timed[k];

            for (size_t at = 0;
                 ( (timed->sound) &&
                   (at < _count) );
                 ++at)
            {
                const struct dj_internal_change* const change =
                    &_state->changes[_changes[at]];

                if ( (strcmp(_guids[at],
                             timed->asset) != 0)  ||
                     (!change->measured)          ||
                     (!timed->timed) )
                {
                    continue;
                }

                d_internal_edit_number(&edits,
                                       timed->duration_at,
                                       timed->duration_length,
                                       change->facts.milliseconds);

                const long need =
                    d_internal_grid(((timed->start >= 0L) ? timed->start
                                                          : 0L) +
                                    (long)change->facts.milliseconds);

                end  = (need > end) ? need : end;
                grew = true;
            }
        }

        // the clips added to this layer, gathered into one text
        char*  added = NULL;
        size_t size  = 0;

        for (size_t at = 0; at < _state->addition_count; ++at)
        {
            const struct dj_internal_addition* const addition =
                &_state->additions[at];

            if ( (addition->applied)          ||
                 (addition->slide != _slide)  ||
                 (addition->layer != layer) )
            {
                continue;
            }

            char* const sound =
                d_internal_sound_text(_state,
                                      addition,
                                      ++z,
                                      (map.width > 0L) ? map.width : 1280L,
                                      (map.height > 0L) ? map.height : 720L);
            char* const grown = (sound) ? realloc(added,
                                                  size + strlen(sound) +
                                                  1u)
                                        : NULL;

            if (!grown)
            {
                free(sound);
                edits.failed = true;

                break;
            }

            memcpy(&grown[size],
                   sound,
                   strlen(sound) + 1u);
            size += strlen(sound);
            added = grown;
            free(sound);

            const long need = d_internal_grid(addition->start +
                                              (long)addition->facts
                                                  .milliseconds);

            end  = (need > end) ? need : end;
            grew = true;
        }

        // last on the layer: before its list's end, or in the list an
        // empty one becomes
        if (added)
        {
            if ( (each->list_empty) &&
                 (each->has_list) )
            {
                const size_t whole = size + 32u;
                char* const  list  = malloc(whole);

                if (list)
                {
                    (void)snprintf(list,
                                   whole,
                                   "<shapeLst>%s</shapeLst>",
                                   added);
                    d_internal_edit(&edits,
                                    each->list_at,
                                    each->list_end - each->list_at,
                                    list);
                    free(list);
                }
                else
                {
                    edits.failed = true;
                }
            }
            else if (each->has_list)
            {
                d_internal_edit(&edits,
                                each->list_at,
                                0u,
                                added);
            }
            else
            {
                edits.failed = true;
            }

            free(added);
        }

        // the layer's end, and what is shown to it
        if ( (grew)                &&
             (each->has_length)    &&
             (each->length >= 0L)  &&
             (end > each->length) )
        {
            d_internal_edit_number(&edits,
                                   each->length_at,
                                   each->length_length,
                                   (unsigned long long)end);

            for (size_t k = 0; k < each->timed_count; ++k)
            {
                const struct dj_internal_timed* const timed = &each->timed[k];

                if ( (timed->timed)        &&
                     (timed->until_end)    &&
                     (timed->start >= 0L)  &&
                     ( (timed->start + timed->duration) == each->length ) )
                {
                    d_internal_edit_number(&edits,
                                           timed->duration_at,
                                           timed->duration_length,
                                           (unsigned long long)(end -
                                                                timed->start));
                }
            }
        }
    }

    const bool ok = ( (!edits.failed)                  &&
                      (d_internal_apply_edits(_state->zip,
                                              index,
                                              text,
                                              length,
                                              &edits)) );

    d_internal_release_edits(&edits);
    d_internal_release_map(&map);
    free(bytes);

    return ok;
}

/**
 * @brief Each added clip related from its slide: a media relationship in the
 *        slide's relationship part, made where there is none.
 *
 * @param[in,out] _state  the driver's state.
 * @return true when written; false when a part cannot be or memory ran out.
 *
 * Long as each added clip's relationship is written into its slide's part, made
 * where there is none.
 */
static
bool
d_internal_write_relationships(
    struct dj_internal_articulate* _state
)
{
    bool ok = true;

    for (size_t at = 0;
         ( (ok)                          &&
           (at < _state->addition_count) );
         ++at)
    {
        const struct dj_internal_addition* const addition =
            &_state->additions[at];

        if (addition->applied)
        {
            continue;
        }

        char*       directory = NULL;
        char* const rels      =
            d_internal_rels_of(_state->slide_parts[addition->slide],
                               &directory);

        free(directory);

        if (!rels)
        {
            return false;
        }

        char relationship[256] = {0};

        (void)snprintf(relationship,
                       sizeof(relationship),
                       "<Relationship Type=\"media\" Target=\"/%s\" "
                       "Id=\"%s\" />",
                       addition->part,
                       addition->rel);

        const size_t index = d_zip_find(_state->zip,
                                        rels);

        // a slide with no relationships yet is given its part
        if (index == D_ZIP_NONE)
        {
            char part[512] = {0};

            (void)snprintf(part,
                           sizeof(part),
                           "\xEF\xBB\xBF<?xml version=\"1.0\" "
                           "encoding=\"utf-8\"?><Relationships "
                           "xmlns=\"http://schemas.openxmlformats.org/package/"
                           "2006/relationships\">%s</Relationships>",
                           relationship);
            ok = d_zip_add(_state->zip,
                           rels,
                           (const unsigned char*)part,
                           strlen(part));
            free(rels);

            continue;
        }

        unsigned char* bytes  = NULL;
        size_t         length = 0;

        ok = d_zip_read(_state->zip,
                        index,
                        &bytes,
                        &length,
                        NULL,
                        0);

        if (ok)
        {
            const char* const        text  = (const char*)bytes;
            struct dj_internal_edits edits = { NULL, 0, 0, false };
            struct dj_xml            xml   = {0};
            struct dj_xml_token      token = {0};

            d_xml_begin(&xml,
                        text,
                        length);

            while (d_xml_next(&xml,
                              &token))
            {
                // before the list's end
                if ( (token.kind == D_XML_CLOSE) &&
                     (d_xml_is(&token,
                               "Relationships")) )
                {
                    d_internal_edit(&edits,
                                    token.start,
                                    0u,
                                    relationship);
                }
            }

            ok = ( (edits.count == 1u)              &&
                   (d_internal_apply_edits(_state->zip,
                                           index,
                                           text,
                                           length,
                                           &edits)) );
            d_internal_release_edits(&edits);
        }

        free(bytes);
        free(rels);
    }

    return ok;
}

/**
 * @brief The package's content types given MP3, where an added clip needs it
 *        and the package has none.
 *
 * @param[in,out] _state  the driver's state.
 * @return true when written, or not needed; false when the part cannot be or
 *         memory ran out.
 */
static
bool
d_internal_write_content_types(
    struct dj_internal_articulate* _state
)
{
    bool needed = false;

    for (size_t at = 0; at < _state->addition_count; ++at)
    {
        needed = ( (needed)                         ||
                   (!_state->additions[at].applied) );
    }

    const size_t index = d_zip_find(_state->zip,
                                    "[Content_Types].xml");

    // nothing added, or no content types to give it
    if ( (!needed) ||
         (index == D_ZIP_NONE) )
    {
        return true;
    }

    unsigned char* bytes  = NULL;
    size_t         length = 0;

    if (!d_zip_read(_state->zip,
                    index,
                    &bytes,
                    &length,
                    NULL,
                    0))
    {
        return false;
    }

    const char* const        text  = (const char*)bytes;
    struct dj_internal_edits edits = { NULL, 0, 0, false };
    struct dj_xml            xml   = {0};
    struct dj_xml_token      token = {0};
    bool                     known = false;
    size_t                   after = 0;

    d_xml_begin(&xml,
                text,
                length);

    while (d_xml_next(&xml,
                      &token))
    {
        if ( (token.kind == D_XML_START) &&
             (d_xml_is(&token,
                       "Types")) )
        {
            after = token.end;
        }

        if ( ( (token.kind == D_XML_EMPTY) ||
               (token.kind == D_XML_START) ) &&
             (d_xml_is(&token,
                       "Default")) )
        {
            char* const extension = d_internal_attribute(&token,
                                                         "Extension");

            known = ( (known)                       ||
                      ( (extension)                    &&
                        (d_internal_ends_with(extension,
                                              "mp3"))  &&
                        (strlen(extension) == 3u) ) );
            free(extension);
        }
    }

    if ( (!known) &&
         (after > 0) )
    {
        d_internal_edit(&edits,
                        after,
                        0u,
                        "<Default Extension=\"mp3\" ContentType=\"audio/mp3\" "
                        "/>");
    }

    const bool ok = ( (!edits.failed)                  &&
                      (d_internal_apply_edits(_state->zip,
                                              index,
                                              text,
                                              length,
                                              &edits)) );

    d_internal_release_edits(&edits);
    free(bytes);

    return ok;
}

/**
 * @brief Everything a save writes for sounds, before the checksums are
 *        rewritten: the assets, which name the GUIDs the slides' sounds use;
 *        each slide; the added clips' relationships and content type.
 *
 * @param[in,out] _state     the driver's state.
 * @param[out]    _problem   receives why it failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true when written; false otherwise, `_problem` saying why.
 *
 * The additions are then saved.
 */
static
bool
d_internal_write_sounds(
    struct dj_internal_articulate* _state,
    char*                          _problem,
    size_t                         _capacity
)
{
    // nothing to write leaves the XML as it is
    if (!d_internal_pending(_state))
    {
        return true;
    }

    char   (*guids)[D_INTERNAL_GUID] = NULL;
    size_t* changes                  = NULL;
    size_t  count                    = 0;

    bool ok = d_internal_write_assets(_state,
                                      &guids,
                                      &changes,
                                      &count);

    for (size_t slide = 0;
         ( (ok)                               &&
           (slide < _state->slide_part_count) );
         ++slide)
    {
        ok = d_internal_write_slide(_state,
                                    slide,
                                    guids,
                                    changes,
                                    count);
    }

    ok = ( (ok)                                      &&
           (d_internal_write_relationships(_state))  &&
           (d_internal_write_content_types(_state)) );

    free(guids);
    free(changes);

    // what was written is not written again
    for (size_t at = 0;
         ( (ok)                          &&
           (at < _state->addition_count) );
         ++at)
    {
        _state->additions[at].applied = true;
    }

    return (ok) ? true
                : d_internal_problem(_problem,
                                     _capacity,
                                     "the story's XML could not be changed "
                                     "as the sounds need",
                                     NULL);
}


//==============================================================================
// 6.  THE DRIVER'S OPERATIONS
//==============================================================================

/**
 * @brief Whether a path is a .story file, in any case.
 *
 * @param[in] _path  the path.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_claims(
    const char* _path
)
{
    return d_internal_ends_with(_path,
                                ".story");
}

/**
 * @brief Releases the package and the bookkeeping: the driver's close.
 *
 * @param[in,out] _state  the driver's state; freed.
 */
static
void
d_internal_close(
    void* _state
)
{
    struct dj_internal_articulate* const state = _state;

    if (state)
    {
        for (size_t at = 0; at < state->use_count; ++at)
        {
            free(state->uses[at].part);
        }

        for (size_t at = 0; at < state->change_count; ++at)
        {
            free(state->changes[at].part);
            free(state->changes[at].source);
        }

        for (size_t at = 0; at < state->slide_part_count; ++at)
        {
            free(state->slide_parts[at]);
        }

        for (size_t at = 0; at < state->asset_count; ++at)
        {
            free(state->assets[at].display);
        }

        for (size_t at = 0; at < state->caption_count; ++at)
        {
            free(state->captions[at].display);
        }

        for (size_t at = 0; at < state->digest_count; ++at)
        {
            free(state->digests[at].part);
        }

        for (size_t at = 0; at < state->placed_count; ++at)
        {
            free(state->placed[at].media);
        }

        for (size_t at = 0; at < state->addition_count; ++at)
        {
            free(state->additions[at].part);
            free(state->additions[at].display);
            free(state->additions[at].source);
        }

        d_zip_free(state->zip);
        free(state->uses);
        free(state->changes);
        free(state->slide_parts);
        free(state->assets);
        free(state->captions);
        free(state->digests);
        free(state->placed);
        free(state->additions);
        free(state);
    }

    return;
}

/**
 * @brief Opens the package, counts every media use, finds the slides - by the
 *        scene list, or else by name, saying so - and builds the story from
 *        them: the driver's open.
 *
 * @param[in,out] _story      the story, built.
 * @param[in]     _path       the package's path.
 * @param[out]    _out_state  receives the driver's state.
 * @param[out]    _problem    receives why it failed.
 * @param[in]     _capacity   the size of `_problem`.
 * @return true when opened; false otherwise, `_problem` saying why.
 *
 * Long as the package is opened, its slides found and ordered and its slide
 * parts kept, each a few lines, with the state let go on a failure.
 */
static
bool
d_internal_open(
    struct dj_story* _story,
    const char*      _path,
    void**           _out_state,
    char*            _problem,
    size_t           _capacity
)
{
    struct dj_internal_articulate* const state = calloc(1u,
                                                        sizeof(*state));

    // report the failure rather than opening half a package
    if (!state)
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "out of memory",
                                  NULL);
    }

    state->story = _story;
    state->zip   = d_zip_open(_path,
                              _problem,
                              _capacity);

    struct dj_internal_slide_part* parts = NULL;
    size_t                         count = 0;

    bool ok = ( (state->zip)                          &&
                (d_internal_scene_slides(state->zip,
                                         &parts,
                                         &count,
                                         _problem,
                                         _capacity))  &&
                (d_internal_count_uses(state)) );

    // a scene list that names no slide leaves the slides' names to order them
    if ( (ok) &&
         (count == 0) )
    {
        ok = d_internal_named_slides(state->zip,
                                     &parts,
                                     &count);

        (void)d_story_note(_story,
                           "the scene list named no slides, so the "
                           "slides are in the order of their part "
                           "names (slide1, slide2, ...); check the "
                           "order before saving");
    }

    ok = ( (ok)                      &&
           (d_internal_build(state,
                             parts,
                             count)) );

    // the slide parts are kept, in story order, for the layers and a save
    state->slide_parts = (ok) ? malloc((count + 1u) * sizeof(char*)) : NULL;
    ok                 = ( (ok)                         &&
                           (state->slide_parts != NULL) );

    for (size_t at = 0; at < count; ++at)
    {
        if (ok)
        {
            state->slide_parts[state->slide_part_count++] = parts[at].part;
        }
        else
        {
            free(parts[at].part);
        }
    }

    free(parts);

    ok = ( (ok)                             &&
           (d_internal_build_layers(state)) );

    // a package that could not be read leaves no state
    if (!ok)
    {
        // a reason not yet given is given now
        if ( (_problem)       &&
             (_capacity > 0)  &&
             (_problem[0] == '\0') )
        {
            (void)d_internal_problem(_problem,
                                     _capacity,
                                     "cannot read the story",
                                     _path);
        }

        d_internal_close(state);

        return false;
    }

    *_out_state = state;

    return true;
}

/**
 * @brief The record of a part's replacement, made when the part is first
 *        replaced.
 *
 * @param[in,out] _state     the driver's state.
 * @param[in]     _part      the part's name.
 * @param[in]     _index     the part's index in the package.
 * @param[out]    _problem   receives why it failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return the record; NULL when memory runs out.
 */
static
struct dj_internal_change*
d_internal_change_of(
    struct dj_internal_articulate* _state,
    const char*                    _part,
    size_t                         _index,
    char*                          _problem,
    size_t                         _capacity
)
{
    for (size_t at = 0; at < _state->change_count; ++at)
    {
        // a part replaced before keeps the checksum the XML still holds
        if (strcmp(_state->changes[at].part,
                   _part) == 0)
        {
            struct dj_internal_change* const change = &_state->changes[at];

            // after a save the XML holds the last new checksum instead
            if (change->applied)
            {
                memcpy(change->before,
                       change->after,
                       16u);
                change->applied = false;
            }

            return change;
        }
    }

    unsigned char* bytes  = NULL;
    size_t         length = 0;

    // the bytes being replaced give the checksum the XML holds for them
    if (!d_zip_read(_state->zip,
                    _index,
                    &bytes,
                    &length,
                    _problem,
                    _capacity))
    {
        return NULL;
    }

    struct dj_internal_change* const grown =
        realloc(_state->changes,
                (_state->change_count + 1u) * sizeof(*grown));
    char* const part = malloc(strlen(_part) + 1u);

    // report the failure rather than losing track of a change
    if ( (!grown) ||
         (!part) )
    {
        _state->changes = (grown) ? grown : _state->changes;
        free(part);
        free(bytes);
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 "out of memory",
                                 NULL);

        return NULL;
    }

    struct dj_internal_change* const change = &grown[_state->change_count];

    memset(change,
           0,
           sizeof(*change));
    memcpy(part,
           _part,
           strlen(_part) + 1u);
    change->part = part;
    d_internal_md5(bytes,
                   length,
                   change->before);
    free(bytes);

    // until a replacement succeeds the change rewrites a checksum to itself
    memcpy(change->after,
           change->before,
           16u);

    _state->changes = grown;
    _state->change_count++;

    return change;
}

/**
 * @brief Replaces a media part's bytes, refusing a part another part also uses:
 *        the driver's replace.
 *
 * @param[in,out] _state     the driver's state.
 * @param[in]     _media     the media part's name.
 * @param[in]     _bytes     the new bytes.
 * @param[in]     _length    how many there are.
 * @param[in]     _source    the new file's path.
 * @param[out]    _problem   receives why it was refused.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true when replaced; false otherwise, `_problem` saying why.
 *
 * Long as each check a replacement needs, and each thing it records, is a step.
 */
static
bool
d_internal_replace(
    void*                _state,
    const char*          _media,
    const unsigned char* _bytes,
    size_t               _length,
    const char*          _source,
    char*                _problem,
    size_t               _capacity
)
{
    struct dj_internal_articulate* const state    = _state;
    const size_t                         index    = d_zip_find(state->zip,
                                                               _media);
    struct dj_audio_facts                facts    = {0};
    const bool                           measured = d_audio_facts(_bytes,
                                                                  _length,
                                                                  &facts);

    char* const       full  = (_source) ? d_fs_full_path(_source) : NULL;
    const char* const named = (full) ? full : (_source) ? _source : "";

    struct dj_internal_addition* const added   = d_internal_addition_of(state,
                                                                        _media);
    unsigned char                      md5[16] = {0};

    d_internal_md5(_bytes,
                   _length,
                   md5);

    // a part holding audio another holds too: their assets are one to the XML
    for (size_t at = 0; at < state->digest_count; ++at)
    {
        const char* const twin =
            (strcmp(state->digests[at].part,
                    _media) == 0)
                ? d_internal_same_audio(state,
                                        state->digests[at].md5,
                                        _media)
                : NULL;

        if (twin)
        {
            free(full);

            return d_internal_problem(_problem,
                                      _capacity,
                                      _media,
                                      "holds the same audio as another part, "
                                      "so their sounds cannot be told apart; "
                                      "replace it in Storyline");
        }
    }

    // new audio the story holds already elsewhere: the same, the other way
    if (d_internal_same_audio(state,
                              md5,
                              _media))
    {
        char message[320] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "the story holds this audio already, as %s",
                       d_internal_same_audio(state,
                                             md5,
                                             _media));
        (void)d_internal_problem(_problem,
                                 _capacity,
                                 named,
                                 message);
        free(full);

        return false;
    }

    // a clip added and not yet saved is added again, with these bytes
    if ( (added) &&
         (index != D_ZIP_NONE) )
    {
        const bool  kept    = ( (measured)                     &&
                                (facts.format == D_AUDIO_MP3)  &&
                                (d_zip_replace(state->zip,
                                               index,
                                               _bytes,
                                               _length)) );
        char* const display = d_internal_copy_text(d_internal_base_name(named));
        char* const source  = d_internal_copy_text(named);

        free(full);

        if ( (!kept)     ||
             (!display)  ||
             (!source) )
        {
            free(display);
            free(source);

            return d_internal_problem(_problem,
                                      _capacity,
                                      _media,
                                      "an added clip is replaced only by MP3 "
                                      "audio whose length can be read");
        }

        free(added->display);
        free(added->source);
        added->display = display;
        added->source  = source;
        added->facts   = facts;
        added->length  = _length;
        memcpy(added->md5,
               md5,
               16u);
        (void)d_internal_set_digest(state,
                                    _media,
                                    md5);
        d_internal_measured(state,
                            _media,
                            &facts,
                            true,
                            named);

        return true;
    }

    // a media part the package does not hold cannot be replaced
    if (index == D_ZIP_NONE)
    {
        free(full);

        return d_internal_problem(_problem,
                                  _capacity,
                                  _media,
                                  "the package holds no such part");
    }

    for (size_t at = 0; at < state->use_count; ++at)
    {
        // a part something else also uses would change there too
        if ( (strcmp(state->uses[at].part,
                     _media) == 0) &&
             (state->uses[at].count > 1u) )
        {
            char message[96] = {0};

            (void)snprintf(message,
                           sizeof(message),
                           "used %zu times in the package, so replacing it "
                           "would change them all",
                           state->uses[at].count);
            free(full);

            return d_internal_problem(_problem,
                                      _capacity,
                                      _media,
                                      message);
        }
    }

    struct dj_internal_change* const change = d_internal_change_of(state,
                                                                   _media,
                                                                   index,
                                                                   _problem,
                                                                   _capacity);

    // a replacement whose checksum cannot be tracked is not made
    if ( (!change) ||
         (!d_zip_replace(state->zip,
                         index,
                         _bytes,
                         _length)) )
    {
        free(full);

        return (change) ? d_internal_problem(_problem,
                                             _capacity,
                                             "out of memory",
                                             NULL)
                        : false;
    }

    d_internal_md5(_bytes,
                   _length,
                   change->after);

    // the new audio, measured, and the file it came from, for the save;
    // the name of its decoded copy, made once for every part that lists it
    free(change->source);
    change->source   = d_internal_copy_text(named);
    d_internal_new_guid(state,
                        change->cache);
    change->measured = measured;
    change->facts    = facts;
    change->length   = _length;
    (void)d_internal_set_digest(state,
                                _media,
                                md5);
    d_internal_measured(state,
                        _media,
                        &facts,
                        measured,
                        named);
    free(full);

    return true;
}

/**
 * @brief Rewrites every spelling of one checksum in one part's text, in place:
 *        each spelling of the new checksum is as long as the old one's.
 *
 * @param[in,out] _text    the part's text; rewritten in place.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @param[in]     _change  the replacement.
 * @return how many were rewritten.
 */
static
size_t
d_internal_rewrite(
    char*                            _text,
    size_t                           _length,
    const struct dj_internal_change* _change
)
{
    char before[3][33]     = {0};
    char after[3][33]      = {0};
    char base64_before[23] = {0};
    char base64_after[23]  = {0};

    d_internal_spell(_change->before,
                     before[0],
                     before[1],
                     base64_before);
    d_internal_spell(_change->after,
                     after[0],
                     after[1],
                     base64_after);
    memcpy(before[2],
           base64_before,
           sizeof(base64_before));
    memcpy(after[2],
           base64_after,
           sizeof(base64_after));

    size_t rewritten = 0;

    for (size_t form = 0; form < 3u; ++form)
    {
        const size_t span = strlen(before[form]);

        for (size_t at = 0; (at + span) <= _length; ++at)
        {
            // each copy of the old spelling becomes the new one
            if (memcmp(&_text[at],
                       before[form],
                       span) == 0)
            {
                memcpy(&_text[at],
                       after[form],
                       span);
                rewritten++;
                at += span - 1u;
            }
        }
    }

    return rewritten;
}

/**
 * @brief Rewrites the checksums of every change not yet applied, in every XML
 *        part, and notes a change whose checksum no part holds.
 *
 * @param[in,out] _state     the driver's state.
 * @param[out]    _problem   receives why it failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true when applied; false otherwise, `_problem` saying why.
 *
 * Long as each XML part's changes are applied, then any checksum no part held
 * reported.
 */
static
bool
d_internal_apply_checksums(
    struct dj_internal_articulate* _state,
    char*                          _problem,
    size_t                         _capacity
)
{
    size_t* const found = calloc(_state->change_count + 1u,
                                 sizeof(*found));

    // report the failure rather than saving stale checksums
    if (!found)
    {
        return d_internal_problem(_problem,
                                  _capacity,
                                  "out of memory",
                                  NULL);
    }

    bool ok = true;

    for (size_t at = 0;
         ( (ok)                            &&
           (at < d_zip_count(_state->zip)) );
         ++at)
    {
        // only XML parts record checksums
        if (!d_internal_ends_with(d_zip_name(_state->zip,
                                             at),
                                  ".xml"))
        {
            continue;
        }

        unsigned char* bytes   = NULL;
        size_t         length  = 0;
        size_t         changed = 0;

        ok = d_zip_read(_state->zip,
                        at,
                        &bytes,
                        &length,
                        _problem,
                        _capacity);

        for (size_t which = 0;
             ( (ok)                           &&
               (which < _state->change_count) );
             ++which)
        {
            // a change applied by an earlier save is not applied again
            if (!_state->changes[which].applied)
            {
                const size_t count =
                    d_internal_rewrite((char*)bytes,
                                       length,
                                       &_state->changes[which]);

                found[which] += count;
                changed      += count;
            }
        }

        // a part whose text changed is replaced by its new text
        if ( (ok) &&
             (changed > 0) )
        {
            ok = d_zip_replace(_state->zip,
                               at,
                               bytes,
                               length);
        }

        free(bytes);
    }

    for (size_t which = 0;
         ( (ok)                           &&
           (which < _state->change_count) );
         ++which)
    {
        struct dj_internal_change* const change = &_state->changes[which];

        // a checksum no part held is worth knowing about
        if ( (!change->applied) &&
             (found[which] == 0) )
        {
            char note[512] = {0};

            (void)snprintf(note,
                           sizeof(note),
                           "no checksum of %s was found in the story's XML; "
                           "Storyline may notice that it changed",
                           change->part);
            (void)d_story_note(_state->story,
                               note);
        }

        change->applied = true;
    }

    free(found);

    return ok;
}

/**
 * @brief Writes the sounds, then the checksums, then the package: the driver's
 *        save.
 *
 * @param[in,out] _state     the driver's state.
 * @param[in]     _path      where to save.
 * @param[out]    _problem   receives why it failed.
 * @param[in]     _capacity  the size of `_problem`.
 * @return true when saved; false otherwise, `_problem` saying why.
 */
static
bool
d_internal_save(
    void*       _state,
    const char* _path,
    char*       _problem,
    size_t      _capacity
)
{
    struct dj_internal_articulate* const state = _state;

    return ( (d_internal_write_sounds(state,
                                      _problem,
                                      _capacity))     &&
             (d_internal_apply_checksums(state,
                                         _problem,
                                         _capacity))  &&
             (d_zip_save(state->zip,
                         _path,
                         _problem,
                         _capacity)) );
}

/*
d_articulate_driver
  The descriptor, built once.
*/
const struct dj_story_driver*
d_articulate_driver(void)
{
    static const struct dj_story_driver driver =
    {
        "articulate",
        d_internal_claims,
        d_internal_open,
        d_internal_replace,
        d_internal_add_audio,
        d_internal_save,
        d_internal_close
    };

    return &driver;
}
