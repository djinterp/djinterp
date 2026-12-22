/*******************************************************************************
* djinterp [test]                                                   compress.hpp
*
* An instrumented stand-in for cpp/util/compress/compress.hpp, for test_pack.
*   It stands in for the production compression facade when a test build
* defines DTEST_PACK_USE_FACADE_DOUBLE: cpp/util/compress/compress.hpp then
* includes this double in place of itself (the owner's ruling of 2026.10.02),
* so wherever a unit reaches the facade it has the double, and never both. It
* keeps an include guard of its own, from its path.
*
*   It gives exactly the surface test_pack.hpp uses (byte_blob, status, the
* codecs:: tags, try_compress<> and codec_is_available<>), but records rather
* than compresses: try_compress<Tag> writes the line
*
*     C|<tag>|<opt.level>|<payload>
*
* into _out and returns codec_stat<Tag>(), a status slot for each codec that
* the tests steer, so every choice of route the code under test makes becomes
* a plain string the tests read straight back. Its names are production's,
* which it must mirror.
*
*   The hooks, the controls it adds over the real facade. codec_stat<Tag>() is
* a status slot for each codec, status_ok until a test assigns it, to force
* that codec's outcome; reset_codec_hooks() puts every slot back to
* status_ok.
*
*   It includes only <string> and <sstream> and the djinterp core, which
* env.h gates, so it compiles at every level env.h reports (C++98 on): the
* level is written through std::ostringstream, not C++11's std::to_string,
* and nothing else past C++98 is used.
*
* HOW TO USE
* ----------
*   Nothing to include by hand: a test build that defines
* DTEST_PACK_USE_FACADE_DOUBLE has it in place of
* cpp/util/compress/compress.hpp.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   DTEST_PACK_USE_FACADE_DOUBLE, which only the test_pack suite sets.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/pack_facade/compress.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.20
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SHARED TYPES
    ----------------
2.  CODECS
    ------
    1.  The tags
    2.  DCodecId
    3.  Their labels
3.  THE HOOKS
    ---------
4.  RECORDING
    ---------
5.  THE RUNTIME LEAVES
    ------------------
*/

#ifndef DJINTERP_TEST_PACK_FACADE_COMPRESS_HPP
#define DJINTERP_TEST_PACK_FACADE_COMPRESS_HPP 1

// std
#include <cstddef>  // std::size_t
#include <sstream>  // std::ostringstream
#include <string>   // std::string
// djinterp (in angle brackets, so the double does not depend on where it is:
// a relative include would resolve against this file's folder, not the tree)
#include <djinterp/cpp/djinterp.hpp>                         // framework root
#include <djinterp/cpp/util/compress/compress_options.hpp>  // the options

NS_DJINTERP


//==============================================================================
// 1.  THE SHARED TYPES
//==============================================================================

// byte_blob
//   type: a binary blob: std::string, as in the production facade, so the
// recorded surface matches to the byte.
typedef std::string byte_blob;

// DPackStatus
//   enum: what each call that does not throw returns. The values mirror the
// production facade's, so a forced status compares equal across the two.
enum DPackStatus
{
    status_ok = 0,            // it succeeded
    status_unavailable,       // the codec is not built in
    status_invalid_argument,  // an input broke a precondition
    status_buffer_error,      // an allocation or a size overflowed
    status_backend_error,     // a backend library reported an error
    status_unsupported        // valid, but not done here
};


//==============================================================================
// 2.  CODECS
//==============================================================================

// 2.1    The tags
//------------------------------------------------------------------------------
// codecs
//   namespace: the codecs' tags, as production's.
namespace codecs
{
    // store
    //   struct: the tag of no compression: the bytes copied as they are.
    struct store
    {};

    // deflate
    //   struct: the tag of a raw DEFLATE stream (RFC 1951).
    struct deflate
    {};

    // zlib
    //   struct: the tag of DEFLATE wrapped in zlib (RFC 1950).
    struct zlib
    {};

    // gzip
    //   struct: the tag of DEFLATE wrapped in gzip (RFC 1952).
    struct gzip
    {};

    // bzip2
    //   struct: the tag of a bzip2 (.bz2) stream.
    struct bzip2
    {};

    // xz
    //   struct: the tag of an xz or lzma stream.
    struct xz
    {};

    // zstd
    //   struct: the tag of a Zstandard stream.
    struct zstd
    {};

    // lz4
    //   struct: the tag of an LZ4 frame stream.
    struct lz4
    {};

    // brotli
    //   struct: the tag of a Brotli stream.
    struct brotli
    {};

}  // namespace codecs

// 2.2    DCodecId
//------------------------------------------------------------------------------
// DCodecId
//   enum: the codec chosen at run time, as production's dispatch leaves
// (internal::compress_buffer, internal::decompress_buffer) take it. The
// document_bundle and output_packaging layer chooses a codec at run time by
// this id, not by the codecs:: tags, so the double mirrors production's enum
// here, in production's order. A plain enum, as in the real facade.
enum DCodecId
{
    codec_id_store = 0,  // codecs::store
    codec_id_deflate,    // codecs::deflate
    codec_id_zlib,       // codecs::zlib
    codec_id_gzip,       // codecs::gzip
    codec_id_bzip2,      // codecs::bzip2
    codec_id_xz,         // codecs::xz
    codec_id_zstd,       // codecs::zstd
    codec_id_lz4,        // codecs::lz4
    codec_id_brotli      // codecs::brotli
};

// 2.3    Their labels
//------------------------------------------------------------------------------
NS_INTERNAL

    // codec_label
    //   trait: the short id a codec's tag is recorded by, a specialization for
    // each tag. The primary is not defined, so an unknown tag does not
    // compile, as with production's codec_traits.
    template<typename Codec>
    struct codec_label;

    // codec_label specialization (store)
    //   trait: "store".
    template<>
    struct codec_label<codecs::store>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "store".
         */
        static
        const char* name()
        {
            return "store";
        }
    };

    // codec_label specialization (deflate)
    //   trait: "deflate".
    template<>
    struct codec_label<codecs::deflate>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "deflate".
         */
        static
        const char* name()
        {
            return "deflate";
        }
    };

    // codec_label specialization (zlib)
    //   trait: "zlib".
    template<>
    struct codec_label<codecs::zlib>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "zlib".
         */
        static
        const char* name()
        {
            return "zlib";
        }
    };

    // codec_label specialization (gzip)
    //   trait: "gzip".
    template<>
    struct codec_label<codecs::gzip>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "gzip".
         */
        static
        const char* name()
        {
            return "gzip";
        }
    };

    // codec_label specialization (bzip2)
    //   trait: "bzip2".
    template<>
    struct codec_label<codecs::bzip2>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "bzip2".
         */
        static
        const char* name()
        {
            return "bzip2";
        }
    };

    // codec_label specialization (xz)
    //   trait: "xz".
    template<>
    struct codec_label<codecs::xz>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "xz".
         */
        static
        const char* name()
        {
            return "xz";
        }
    };

    // codec_label specialization (zstd)
    //   trait: "zstd".
    template<>
    struct codec_label<codecs::zstd>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "zstd".
         */
        static
        const char* name()
        {
            return "zstd";
        }
    };

    // codec_label specialization (lz4)
    //   trait: "lz4".
    template<>
    struct codec_label<codecs::lz4>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "lz4".
         */
        static
        const char* name()
        {
            return "lz4";
        }
    };

    // codec_label specialization (brotli)
    //   trait: "brotli".
    template<>
    struct codec_label<codecs::brotli>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "brotli".
         */
        static
        const char* name()
        {
            return "brotli";
        }
    };

NS_END  // internal


//==============================================================================
// 3.  THE HOOKS
//==============================================================================

/**
 * @brief Gives the status slot of `Codec`, status_ok until a test assigns it,
 *        to force that codec's outcome.
 *
 * @tparam Codec  the codec's tag.
 * @return the slot; each codec has one for the program's life.
 *
 * try_compress<Codec> and codec_is_available<Codec> both read it.
 */
template<typename Codec>
DPackStatus&
codec_stat()
{
    static DPackStatus s = status_ok;

    return s;
}

/**
 * @brief Puts every codec's status slot back to status_ok, undoing what an
 *        earlier test forced.
 */
D_INLINE
void
reset_codec_hooks()
{
    codec_stat<codecs::store>()   = status_ok;
    codec_stat<codecs::deflate>() = status_ok;
    codec_stat<codecs::zlib>()    = status_ok;
    codec_stat<codecs::gzip>()    = status_ok;
    codec_stat<codecs::bzip2>()   = status_ok;
    codec_stat<codecs::xz>()      = status_ok;
    codec_stat<codecs::zstd>()    = status_ok;
    codec_stat<codecs::lz4>()     = status_ok;
    codec_stat<codecs::brotli>()  = status_ok;

    return;
}


//==============================================================================
// 4.  RECORDING
//==============================================================================

/**
 * @brief Records a compression asked for instead of doing it.
 *
 * @warning Allocates.
 *
 * @tparam Codec  the codec's tag.
 * @param[in]  _in   the payload.
 * @param[out] _out  "C|<tag>|<opt.level>|<payload>" when the slot is
 *                   status_ok; otherwise emptied, as production leaves _out
 *                   unusable on a status that is not ok.
 * @param[in]  _opt  the options; their level is recorded.
 * @return codec_stat<Codec>().
 *
 * It never throws.
 */
template<typename Codec>
DPackStatus
try_compress(
    const byte_blob&        _in,
    byte_blob&              _out,
    const DCompressOptions& _opt = DCompressOptions()
)
{
    const DPackStatus  s = codec_stat<Codec>();
    std::ostringstream rec;

    // a codec forced to fail records nothing and leaves _out empty
    if (s != status_ok)
    {
        _out.clear();

        return s;
    }

    rec << "C|"
        << internal::codec_label<Codec>::name()
        << "|" << _opt.level
        << "|" << _in;
    _out = rec.str();

    return s;
}

/**
 * @brief Says a codec is there exactly when its status slot is status_ok, so
 *        the routers that ask are steered by the same hook.
 *
 * @tparam Codec  the codec's tag.
 * @return `true` when the slot is status_ok.
 */
template<typename Codec>
bool
codec_is_available()
{
    return (codec_stat<Codec>() == status_ok);
}


//==============================================================================
// 5.  THE RUNTIME LEAVES
//==============================================================================
//   production's facade routes a codec chosen at run time through these
// internal leaves, and document_bundle::dispatch_compress calls
// compress_buffer itself. They are not part of test_pack's surface of tags,
// but the output and document_bundle suites compile against the double, so
// it carries them too. They record the same line try_compress writes
// ("C|<id>|<opt.level>|<payload>", and "D|<id>|<payload>" for the inverse)
// through the same status slot, so both ways of choosing one codec compare to
// the byte, and codec_stat<> and reset_codec_hooks() steer both.

NS_INTERNAL

    /**
     * @brief Gives the short id of a codec chosen at run time, as
     *        codec_label<Tag>::name() does for a tag.
     *
     * @param[in] _id  the codec.
     * @return its id, or "?" for none of them.
     */
    D_INLINE
    const char*
    codec_id_label(
        DCodecId _id
    )
    {
        switch (_id)
        {
            case codec_id_store:
            {
                return "store";
            }

            case codec_id_deflate:
            {
                return "deflate";
            }

            case codec_id_zlib:
            {
                return "zlib";
            }

            case codec_id_gzip:
            {
                return "gzip";
            }

            case codec_id_bzip2:
            {
                return "bzip2";
            }

            case codec_id_xz:
            {
                return "xz";
            }

            case codec_id_zstd:
            {
                return "zstd";
            }

            case codec_id_lz4:
            {
                return "lz4";
            }

            case codec_id_brotli:
            {
                return "brotli";
            }

            default:
            {
                return "?";
            }
        }
    }

    /**
     * @brief Gives the status slot of a codec chosen at run time: the same
     *        slot as its tag's, so reset_codec_hooks() and codec_stat<Tag>()
     *        steer the runtime dispatch too.
     *
     * @param[in] _id  the codec.
     * @return its slot; store's for one not known.
     */
    D_INLINE
    DPackStatus&
    codec_id_stat(
        DCodecId _id
    )
    {
        switch (_id)
        {
            case codec_id_deflate:
            {
                return codec_stat<codecs::deflate>();
            }

            case codec_id_zlib:
            {
                return codec_stat<codecs::zlib>();
            }

            case codec_id_gzip:
            {
                return codec_stat<codecs::gzip>();
            }

            case codec_id_bzip2:
            {
                return codec_stat<codecs::bzip2>();
            }

            case codec_id_xz:
            {
                return codec_stat<codecs::xz>();
            }

            case codec_id_zstd:
            {
                return codec_stat<codecs::zstd>();
            }

            case codec_id_lz4:
            {
                return codec_stat<codecs::lz4>();
            }

            case codec_id_brotli:
            {
                return codec_stat<codecs::brotli>();
            }

            case codec_id_store:
            default:
            {
                return codec_stat<codecs::store>();
            }
        }
    }

    /**
     * @brief The runtime dispatch's leaf that compresses: it records instead.
     *
     * @warning Allocates.
     *
     * @param[in]  _id   the codec.
     * @param[in]  _in   the payload; null only with `_n` 0.
     * @param[in]  _n    its size.
     * @param[in]  _opt  the options; their level is recorded.
     * @param[out] _out  "C|<id>|<opt.level>|<payload>" when the slot is
     *                   status_ok; otherwise emptied.
     * @return the slot's status, or status_invalid_argument for a null
     *         payload with a size.
     *
     * Its signature is production's internal::compress_buffer's, exactly.
     */
    D_INLINE
    DPackStatus
    compress_buffer(
        DCodecId                _id,
        const char*             _in,
        std::size_t             _n,
        const DCompressOptions& _opt,
        byte_blob&              _out
    )
    {
        DPackStatus s = status_ok;

        // the pointer and the size checked, as production's leaf checks them
        if ( (_in == 0) &&
             (_n  != 0) )
        {
            _out.clear();

            return status_invalid_argument;
        }

        s = codec_id_stat(_id);

        // a codec forced to fail records nothing and leaves _out empty
        if (s != status_ok)
        {
            _out.clear();

            return s;
        }

        {
            std::ostringstream rec;

            rec << "C|"
                << codec_id_label(_id)
                << "|" << _opt.level
                << "|" << ( _in ? std::string(_in,
                                              _n)
                                : std::string() );
            _out = rec.str();
        }

        return s;
    }

    /**
     * @brief The runtime dispatch's leaf that decompresses: it records
     *        instead.
     *
     * @warning Allocates.
     *
     * @param[in]  _id   the codec.
     * @param[in]  _in   the stream; null only with `_n` 0.
     * @param[in]  _n    its size.
     * @param[out] _out  "D|<id>|<payload>" when the slot is status_ok;
     *                   otherwise emptied.
     * @return the slot's status, or status_invalid_argument for a null stream
     *         with a size.
     *
     * Its signature is production's internal::decompress_buffer's, exactly.
     */
    D_INLINE
    DPackStatus
    decompress_buffer(
        DCodecId    _id,
        const char* _in,
        std::size_t _n,
        byte_blob&  _out
    )
    {
        DPackStatus s = status_ok;

        // null bytes are valid only when there are none
        if ( (_in == 0) &&
             (_n  != 0) )
        {
            _out.clear();

            return status_invalid_argument;
        }

        s = codec_id_stat(_id);

        // a codec forced to fail records nothing
        if (s != status_ok)
        {
            _out.clear();

            return s;
        }

        {
            std::ostringstream rec;

            rec << "D|"
                << codec_id_label(_id)
                << "|" << ( _in ? std::string(_in,
                                              _n)
                                : std::string() );
            _out = rec.str();
        }

        return s;
    }

    /**
     * @brief Says whether a codec chosen at run time is there: in the double,
     *        exactly when its status slot is status_ok, as production's
     *        internal::codec_available answers.
     *
     * @param[in] _id  the codec.
     * @return `true` when its slot is status_ok.
     */
    D_INLINE
    bool
    codec_available(
        DCodecId _id
    )
    {
        return (codec_id_stat(_id) == status_ok);
    }

NS_END  // internal

NS_END  // djinterp


#endif  // DJINTERP_TEST_PACK_FACADE_COMPRESS_HPP
