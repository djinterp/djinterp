/*******************************************************************************
* djinterp [test]                                                    archive.hpp
*
* An instrumented stand-in for cpp/util/archive/archive.hpp, for test_pack.
*   The archive side's companion to pack_facade/compress.hpp. It stands in for
* the production archive facade when a test build defines
* DTEST_PACK_USE_FACADE_DOUBLE: cpp/util/archive/archive.hpp then includes this
* double in place of itself (the owner's ruling of 2026.10.02), so a unit never
* holds both. It keeps an include guard of its own, from its path.
*
*   It gives exactly the surface test_pack.hpp uses (entry, entry_list, the
* formats:: tags, try_archive<> and format_is_writable<>), but records an
* archive rather than making one: try_archive<Tag> writes the line
*
*     A|<tag>|<count>|<first entry name>
*
* into _out and returns fmt_stat<Tag>(), a status slot for each format that
* the tests steer. byte_blob and status come from the compress double beside
* it, as in the production tree, where archive.hpp includes compress.hpp. Its
* names are production's, which it must mirror.
*
*   The tags recorded are the names the tests expect, like an enum's: "tar_gz"
* and "sevenzip", not production's format_traits::name() ("tar.gz" and "7z"),
* on purpose: the double records the selector, not the extension on disk.
*
*   The hooks. fmt_stat<Tag>() is a status slot for each format, status_ok
* until a test assigns it, to force that format's outcome;
* reset_format_hooks() puts every slot back to status_ok.
*
*   It includes only <string>, <vector> and <sstream> and the djinterp core,
* which env.h gates, so it compiles at every level env.h reports (C++98 on);
* the entry count is written through std::ostringstream.
*
* HOW TO USE
* ----------
*   Nothing to include by hand: a test build that defines
* DTEST_PACK_USE_FACADE_DOUBLE has it in place of
* cpp/util/archive/archive.hpp.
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
* path:      /inc/djinterp/modules/test/cpp/pack_facade/archive.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.20
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRIES
    -------
2.  FORMATS
    -------
    1.  The tags
    2.  format_id
    3.  Their labels
3.  THE HOOKS
    ---------
4.  RECORDING
    ---------
5.  THE RUNTIME LEAVES
    ------------------
*/

#ifndef DJINTERP_TEST_PACK_FACADE_ARCHIVE_HPP
#define DJINTERP_TEST_PACK_FACADE_ARCHIVE_HPP 1

// std
#include <cstddef>  // std::size_t
#include <sstream>  // std::ostringstream
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp (in angle brackets, so the double does not depend on where it is;
// the compress double beside it is reached by its own name)
#include <djinterp/cpp/djinterp.hpp>                       // framework root
#include <djinterp/cpp/util/archive/archive_options.hpp>  // DArchiveOptions
#include "compress.hpp"                                    // byte_blob,
                                                           // DPackStatus

NS_DJINTERP


//==============================================================================
// 1.  ENTRIES
//==============================================================================

// entry
//   struct: one member of an archive. The recorder reads only name, data and
// is_directory; production's other fields are carried so the surface matches
// and callers compile unchanged.
struct DArchiveEntry
{
    /**
     * @brief Makes an empty entry: a file, with the default mode and time.
     */
    DArchiveEntry()
        : is_directory(false),
          mode(0),
          mtime(0)
    {}

    std::string  name;          // its path in the archive
    byte_blob    data;          // its contents; not read for a directory
    bool         is_directory;  // a directory, with no data
    unsigned int mode;          // its Unix permission bits; 0 for a default
    long         mtime;         // its time in Unix epoch seconds; 0 for now
};

// entry_list
//   type: archive entries, in order.
typedef std::vector<DArchiveEntry> entry_list;


//==============================================================================
// 2.  FORMATS
//==============================================================================

// 2.1    The tags
//------------------------------------------------------------------------------
// formats
//   namespace: the formats' tags, as production's.
namespace formats
{
    // zip
    //   struct: the tag of a ZIP container.
    struct zip
    {};

    // tar
    //   struct: the tag of a ustar container.
    struct tar
    {};

    // gz
    //   struct: the tag of one gzip stream.
    struct gz
    {};

    // tar_gz
    //   struct: the tag of a tar wrapped in gzip.
    struct tar_gz
    {};

    // sevenzip
    //   struct: the tag of a 7z container.
    struct sevenzip
    {};

    // rar
    //   struct: the tag of a RAR container.
    struct rar
    {};

}  // namespace formats

// 2.2    format_id
//------------------------------------------------------------------------------
// format_id
//   enum: the format chosen at run time, as production's dispatch leaves
// (internal::archive_create, internal::archive_extract) take it. The
// document_bundle and output_packaging layer chooses a container at run time
// by this id, not by the formats:: tags, so the double mirrors production's
// enum here, in production's order: gz before tar_gz, the very mismatch of
// ordinals against DTestArchiveFormat that test_output_config guards against
// with a switch by value. A plain enum, as in the real facade.
enum format_id
{
    format_id_zip = 0,   // formats::zip
    format_id_tar,       // formats::tar
    format_id_gz,        // formats::gz
    format_id_tar_gz,    // formats::tar_gz
    format_id_sevenzip,  // formats::sevenzip
    format_id_rar        // formats::rar
};

// 2.3    Their labels
//------------------------------------------------------------------------------
NS_INTERNAL

    // format_label
    //   trait: the short id a format's tag is recorded by, a specialization
    // for each tag. These are the ids the tests expect ("tar_gz",
    // "sevenzip"), not production's format_traits::name() ("tar.gz", "7z").
    // The primary is not defined, so an unknown tag does not compile.
    template<typename Format>
    struct format_label;

    // format_label specialization (zip)
    //   trait: "zip".
    template<>
    struct format_label<formats::zip>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "zip".
         */
        static
        const char* name()
        {
            return "zip";
        }
    };

    // format_label specialization (tar)
    //   trait: "tar".
    template<>
    struct format_label<formats::tar>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "tar".
         */
        static
        const char* name()
        {
            return "tar";
        }
    };

    // format_label specialization (gz)
    //   trait: "gz".
    template<>
    struct format_label<formats::gz>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "gz".
         */
        static
        const char* name()
        {
            return "gz";
        }
    };

    // format_label specialization (tar_gz)
    //   trait: "tar_gz".
    template<>
    struct format_label<formats::tar_gz>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "tar_gz".
         */
        static
        const char* name()
        {
            return "tar_gz";
        }
    };

    // format_label specialization (sevenzip)
    //   trait: "sevenzip".
    template<>
    struct format_label<formats::sevenzip>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "sevenzip".
         */
        static
        const char* name()
        {
            return "sevenzip";
        }
    };

    // format_label specialization (rar)
    //   trait: "rar".
    template<>
    struct format_label<formats::rar>
    {
        /**
         * @brief Gives the tag's id.
         *
         * @return "rar".
         */
        static
        const char* name()
        {
            return "rar";
        }
    };

NS_END  // internal


//==============================================================================
// 3.  THE HOOKS
//==============================================================================

/**
 * @brief Gives the status slot of `Format`, status_ok until a test assigns
 *        it, to force that format's outcome.
 *
 * @tparam Format  the format's tag.
 * @return the slot; each format has one for the program's life.
 *
 * try_archive<Format> and format_is_writable<Format> both read it.
 */
template<typename Format>
DPackStatus&
fmt_stat()
{
    static DPackStatus s = status_ok;

    return s;
}

/**
 * @brief Puts every format's status slot back to status_ok, undoing what an
 *        earlier test forced.
 */
D_INLINE
void
reset_format_hooks()
{
    fmt_stat<formats::zip>()      = status_ok;
    fmt_stat<formats::tar>()      = status_ok;
    fmt_stat<formats::gz>()       = status_ok;
    fmt_stat<formats::tar_gz>()   = status_ok;
    fmt_stat<formats::sevenzip>() = status_ok;
    fmt_stat<formats::rar>()      = status_ok;

    return;
}


//==============================================================================
// 4.  RECORDING
//==============================================================================

/**
 * @brief Records an archive asked for instead of making it.
 *
 * @warning Allocates.
 *
 * @tparam Format  the format's tag.
 * @param[in]  _items  the entries.
 * @param[out] _out    "A|<tag>|<count>|<first entry name>" when the slot is
 *                     status_ok; otherwise emptied.
 * @param[in]  _opt    the container's knobs, taken and not recorded.
 * @return fmt_stat<Format>().
 *
 * It never throws.
 */
template<typename Format>
DPackStatus
try_archive(
    const entry_list&      _items,
    byte_blob&             _out,
    const DArchiveOptions& _opt = DArchiveOptions()
)
{
    const DPackStatus  s = fmt_stat<Format>();
    std::ostringstream rec;

    // the knobs are not recorded, on purpose
    (void)_opt;

    // a format forced to fail records nothing and leaves _out empty
    if (s != status_ok)
    {
        _out.clear();

        return s;
    }

    rec << "A|"
        << internal::format_label<Format>::name()
        << "|" << _items.size()
        << "|" << ( _items.empty() ? std::string() : _items[0].name );
    _out = rec.str();

    return s;
}

/**
 * @brief Says a format is writable exactly when its status slot is
 *        status_ok, so the routers that ask are steered by the same hook.
 *
 * @tparam Format  the format's tag.
 * @return `true` when the slot is status_ok.
 */
template<typename Format>
bool
format_is_writable()
{
    return (fmt_stat<Format>() == status_ok);
}


//==============================================================================
// 5.  THE RUNTIME LEAVES
//==============================================================================
//   production's facade routes a format chosen at run time through these
// internal leaves, and document_bundle::dispatch_archive calls
// archive_create itself. As on the compress side, the output and
// document_bundle suites compile against this double, so it carries these
// leaves too. archive_create records the same line try_archive writes
// ("A|<id>|<count>|<first entry name>") through the same status slot, so
// both ways of choosing one format compare alike, and fmt_stat<> and
// reset_format_hooks() steer both.

NS_INTERNAL

    /**
     * @brief Gives the short id of a format chosen at run time ("tar_gz",
     *        "sevenzip" and the rest, as the tests expect), as
     *        format_label<Tag> does for a tag.
     *
     * @param[in] _format  the format.
     * @return its id, or "?" for none of them.
     */
    D_INLINE
    const char*
    format_id_label(
        format_id _format
    )
    {
        switch (_format)
        {
            case format_id_zip:
            {
                return "zip";
            }

            case format_id_tar:
            {
                return "tar";
            }

            case format_id_gz:
            {
                return "gz";
            }

            case format_id_tar_gz:
            {
                return "tar_gz";
            }

            case format_id_sevenzip:
            {
                return "sevenzip";
            }

            case format_id_rar:
            {
                return "rar";
            }

            default:
            {
                return "?";
            }
        }
    }

    /**
     * @brief Gives the status slot of a format chosen at run time: the same
     *        slot as its tag's, so reset_format_hooks() and fmt_stat<Tag>()
     *        steer the runtime dispatch too.
     *
     * @param[in] _format  the format.
     * @return its slot; zip's for one not known.
     */
    D_INLINE
    DPackStatus&
    format_id_stat(
        format_id _format
    )
    {
        switch (_format)
        {
            case format_id_tar:
            {
                return fmt_stat<formats::tar>();
            }

            case format_id_gz:
            {
                return fmt_stat<formats::gz>();
            }

            case format_id_tar_gz:
            {
                return fmt_stat<formats::tar_gz>();
            }

            case format_id_sevenzip:
            {
                return fmt_stat<formats::sevenzip>();
            }

            case format_id_rar:
            {
                return fmt_stat<formats::rar>();
            }

            case format_id_zip:
            default:
            {
                return fmt_stat<formats::zip>();
            }
        }
    }

    /**
     * @brief The runtime dispatch's leaf that makes an archive: it records
     *        one instead.
     *
     * @warning Allocates.
     *
     * @param[in]  _format  the format.
     * @param[in]  _items   the entries; null only with `_count` 0.
     * @param[in]  _count   how many.
     * @param[in]  _opt     the container's knobs, taken and not recorded.
     * @param[out] _out     "A|<id>|<count>|<first entry name>" when the slot
     *                      is status_ok; otherwise emptied.
     * @return the slot's status, or status_invalid_argument for null entries
     *         with a count.
     *
     * Its signature is production's internal::archive_create's, exactly.
     */
    D_INLINE
    DPackStatus
    archive_create(
        format_id              _format,
        const DArchiveEntry*           _items,
        std::size_t            _count,
        const DArchiveOptions& _opt,
        byte_blob&             _out
    )
    {
        DPackStatus s = status_ok;

        // the knobs are not recorded, as in try_archive
        (void)_opt;

        // null entries are valid only when there are none
        if ( (_items == 0) &&
             (_count != 0) )
        {
            _out.clear();

            return status_invalid_argument;
        }

        s = format_id_stat(_format);

        // a format forced to fail records nothing and leaves _out empty
        if (s != status_ok)
        {
            _out.clear();

            return s;
        }

        {
            std::ostringstream rec;

            rec << "A|"
                << format_id_label(_format)
                << "|" << _count
                << "|" << ( ( (_items != 0) &&
                              (_count != 0) )
                                ? _items[0].name
                                : std::string() );
            _out = rec.str();
        }

        return s;
    }

    /**
     * @brief The runtime dispatch's leaf that extracts: one made-up entry,
     *        named the format's id and holding the input, so a caller can see
     *        what was asked.
     *
     * @warning Allocates.
     *
     * @param[in]  _format  the format.
     * @param[in]  _in      the bytes; null only with `_n` 0.
     * @param[in]  _n       how many.
     * @param[out] _out     the one entry when the slot is status_ok;
     *                      otherwise emptied.
     * @return the slot's status, or status_invalid_argument for null bytes
     *         with a count.
     *
     * Its signature is production's internal::archive_extract's, exactly.
     */
    D_INLINE
    DPackStatus
    archive_extract(
        format_id   _format,
        const char* _in,
        std::size_t _n,
        entry_list& _out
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

        s = format_id_stat(_format);

        // a format forced to fail gives nothing
        if (s != status_ok)
        {
            _out.clear();

            return s;
        }

        {
            DArchiveEntry e = DArchiveEntry();

            e.name = format_id_label(_format);
            e.data = ( _in ? byte_blob(_in,
                                       _n)
                           : byte_blob() );

            _out.clear();
            _out.push_back(e);
        }

        return s;
    }

    /**
     * @brief Says whether a format chosen at run time can be written: in the
     *        double, exactly when its status slot is status_ok, as
     *        production's internal::format_can_write answers.
     *
     * @param[in] _format  the format.
     * @return `true` when its slot is status_ok.
     */
    D_INLINE
    bool
    format_can_write(
        format_id _format
    )
    {
        return (format_id_stat(_format) == status_ok);
    }

    /**
     * @brief Says whether a format chosen at run time can be read: in the
     *        double, exactly when its status slot is status_ok (one slot
     *        serves both), as production's internal::format_can_read answers.
     *
     * @param[in] _format  the format.
     * @return `true` when its slot is status_ok.
     */
    D_INLINE
    bool
    format_can_read(
        format_id _format
    )
    {
        return (format_id_stat(_format) == status_ok);
    }

NS_END  // internal

NS_END  // djinterp


#endif  // DJINTERP_TEST_PACK_FACADE_ARCHIVE_HPP
