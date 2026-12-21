/*******************************************************************************
* djinterp [utility]                                         compress_detect.hpp
*
* Stream recognition: "what codec produced these bytes?" Magic-byte predicates
* and a detector over them, as a C++ face on compress_common.h's signature
* table.
*
*   Why it is not part of compress.hpp. Detection reads bytes against a constant
* table. It calls no backend, so a caller that only wants to identify a blob - a
* bundler picking an extension, a report writer sniffing an input, a suite
* asserting that another module emitted the framing it claimed - should not have
* to link the codec dispatcher it never invokes. This is the same split
* compress_options.hpp already makes for the option vocabulary, for the same
* reason.
*
*   Linkage, stated plainly. This header is not free of linkage; it requires
* compress_common.c, where the signature table and the walk live. It does not
* require compress.cpp or any codec backend. That is the whole distinction, and
* "header-only" would be the wrong word for it.
*
*   No tags here. The surface is expressed in DCodecId, the kernel enum, not in
* the codecs:: tag types - those are declared in compress.hpp, and including it
* would reintroduce exactly the dependency this header exists to avoid. The
* tag-dispatched spellings (signature_of, has_expected_signature<Codec>) stay in
* the test layer, one thin hop above these.
*
*   store, raw DEFLATE and brotli carry no fixed magic, so they answer 1
* unconditionally. That is a property of the formats, not a shortcut.
*
*   Portability. Target floor is C++98. The effective floor today is C++11, and
* not because of anything in this header - djinterp.hpp gates below it outright
* ("djinterp requires C++11 or later"), so no header that includes it can
* compile at C++98 regardless of what it uses. Nothing here needs C++11 in its
* own right, so this returns to the target floor the day the gate moves.
* Verified building at C++11, C++17 and C++20.
*
* HOW TO USE
* ----------
*   Ask what codec framed a blob:
*
*     DCodecId id;
*
*     if (detect_codec(blob, &id))
*     {
*         // id is the codec
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/compress/compress_detect.hpp
* link(s):   compress_common.c
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMED MAGIC PREDICATES
    ----------------------
2.  GENERAL SIGNATURE QUERY
    -----------------------
3.  DETECTION
    ---------
4.  CHECKSUM
    --------
*/

#ifndef DJINTERP_UTIL_COMPRESS_DETECT_HPP
#define DJINTERP_UTIL_COMPRESS_DETECT_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"                          // framework root
#include "../../../c/util/compress/compress_common.h"  // the signature table


NS_DJINTERP


//==============================================================================
// 1.  NAMED MAGIC PREDICATES
//==============================================================================
//   One per codec that has a fixed framing.  Each forwards to the kernel, so
// the framing rule lives with the codec rather than being restated here.

/**
 * @brief Tells whether leading bytes are the framing a codec emits.
 *
 * @param[in] _codec  the codec.
 * @param[in] _data   the bytes.
 * @param[in] _size   how many; fewer than the signature answers false rather
 *                    than reading past them.
 * @return true if they are.
 */
inline
bool
codec_magic_at(
    enum dj_codec_id _codec,
    const void*      _data,
    std::size_t      _size
)
{
    return (d_codec_signature_matches(_codec,
                                      _data,
                                      _size) != 0);
}

/**
 * @brief Tells whether bytes start with gzip's framing.
 *
 * @param[in] _b  the bytes.
 * @return true if they do.
 */
inline
bool
has_gzip_magic(
    const std::string& _b
)
{ return codec_magic_at(D_CODEC_ID_GZIP,
                        _b.data(),
                        _b.size()); }

/**
 * @brief Tells whether bytes start with zlib's framing.
 *
 * @param[in] _b  the bytes.
 * @return true if they do.
 */
inline
bool
has_zlib_magic(
    const std::string& _b
)
{ return codec_magic_at(D_CODEC_ID_ZLIB,
                        _b.data(),
                        _b.size()); }

/**
 * @brief Tells whether bytes start with bzip2's framing.
 *
 * @param[in] _b  the bytes.
 * @return true if they do.
 */
inline
bool
has_bzip2_magic(
    const std::string& _b
)
{ return codec_magic_at(D_CODEC_ID_BZIP2,
                        _b.data(),
                        _b.size()); }

/**
 * @brief Tells whether bytes start with xz's framing.
 *
 * @param[in] _b  the bytes.
 * @return true if they do.
 */
inline
bool
has_xz_magic(
    const std::string& _b
)
{ return codec_magic_at(D_CODEC_ID_XZ,
                        _b.data(),
                        _b.size()); }

/**
 * @brief Tells whether bytes start with zstd's framing.
 *
 * @param[in] _b  the bytes.
 * @return true if they do.
 */
inline
bool
has_zstd_magic(
    const std::string& _b
)
{ return codec_magic_at(D_CODEC_ID_ZSTD,
                        _b.data(),
                        _b.size()); }

/**
 * @brief Tells whether bytes start with an LZ4 frame's magic.
 *
 * @param[in] _b  the bytes.
 * @return true if they do.
 */
inline
bool
has_lz4_frame_magic(
    const std::string& _b
)
{ return codec_magic_at(D_CODEC_ID_LZ4,
                        _b.data(),
                        _b.size()); }


//==============================================================================
// 2.  GENERAL SIGNATURE QUERY
//==============================================================================

/**
 * @brief Tells whether bytes carry the framing a codec must emit.
 *
 * @param[in] _codec  the codec.
 * @param[in] _blob   the bytes.
 * @return true if they do.
 */
inline
bool
codec_signature_matches(
    enum dj_codec_id   _codec,
    const std::string& _blob
)
{
    return codec_magic_at(_codec,
                          _blob.data(),
                          _blob.size());
}

/**
 * @brief Gives how many leading bytes a codec's signature occupies.
 *
 * @param[in] _codec  the codec.
 * @return the count; zero for a codec with no fixed magic.
 */
inline
int
codec_signature_length(
    enum dj_codec_id _codec
)
{
    return d_codec_signature_length(_codec);
}


//==============================================================================
// 3.  DETECTION
//==============================================================================
//   The kernel tries the codecs in an order that puts longer, more specific
// signatures first, so a blob is not claimed by a shorter prefix.

/**
 * @brief Identifies the codec that framed bytes.
 *
 * @note Stored, raw DEFLATE and Brotli streams carry no magic, so a false
 *       answer means no framing was found, never that the bytes are not a
 *       stream.
 *
 * @param[in]  _data       the bytes.
 * @param[in]  _size       how many.
 * @param[out] _out_codec  the codec; untouched when nothing matches.
 * @return true if a codec matched.
 */
inline
bool
detect_codec(
    const void*       _data,
    std::size_t       _size,
    enum dj_codec_id* _out_codec
)
{
    return (d_codec_detect(_data,
                           _size,
                           _out_codec) != 0);
}

/**
 * @brief Identifies the codec that framed bytes.
 *
 * @param[in]  _blob       the bytes.
 * @param[out] _out_codec  the codec; untouched when nothing matches.
 * @return true if a codec matched.
 */
inline
bool
detect_codec(
    const std::string& _blob,
    enum dj_codec_id*  _out_codec
)
{
    return detect_codec(_blob.data(),
                        _blob.size(),
                        _out_codec);
}


//==============================================================================
// 4.  CHECKSUM
//==============================================================================
//   Here rather than in the archive layer because BOTH need it: the gzip
// trailer carries a CRC32 of the uncompressed data, and every ZIP local header
// and central-directory record carries one per entry.  IEEE 802.3, reflected
// polynomial 0xEDB88320; seed a fresh run with 0.

/**
 * @brief Continues a CRC-32 over bytes, through the kernel.
 *
 * @param[in] _seed  the CRC so far; 0 to start.
 * @param[in] _data  the bytes.
 * @return the CRC.
 */
inline
unsigned long
pack_crc32(
    unsigned long      _seed,
    const std::string& _data
)
{
    return (unsigned long)d_pack_crc32((uint32_t)_seed,
                                       _data.data(),
                                       _data.size());
}

NS_END  // djinterp


#endif  // DJINTERP_UTIL_COMPRESS_DETECT_HPP
