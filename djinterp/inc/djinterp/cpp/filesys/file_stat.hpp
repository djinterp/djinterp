/*******************************************************************************
* djinterp [filesys]                                               file_stat.hpp
*
* djinterp::DFileStatus - what the filesystem knows about a path, captured
* once (roadmap Phase 5).
*   This is the C++ answer to the warning at the top of file_stat.h: the
* convenience predicates each cost a syscall and each can disagree with the
* next if the file changes in between, so the right shape is to stat ONCE and
* read the fields.
*   DFileStatus IS that one stat. Construct it (a single d_file_stat call),
* then ask it as many questions as you like - type, size, timestamps,
* permissions - and every answer describes the SAME snapshot.
* is_regular_file() and size() on one DFileStatus cannot race each other,
* because there is no second syscall between them.
*   The free predicates below - exists(), is_directory(), file_size() - exist
* for the genuine one-question case, and each is honest about being one query.
* When you have more than one question, take a DFileStatus and ask it, not
* three of these.
*   TOCTOU. Every path-based query here is a hazard by construction: what
* status(p) saw and what the next open(p) gets may be two different files.
* When it matters, open the file and call DFile::status() - an fstat on the
* live descriptor, which names one file for its whole lifetime and cannot be
* swapped underneath you. That method lives in file_stream.hpp; this header is
* what it returns.
*   A VALUE, not a resource. DFileStatus owns nothing - it is a struct and an
* enum. It copies freely on every tier, needs no move, and carries none of the
* D_*_ portability kit, because a snapshot has no handle to guard. Its tier
* ladder is therefore FLAT: the same source builds identically on every
* standard, which is the point - not every type needs the ceremony file does.
*   NO OS. Type is read from st_mode with the S_IS* tests file_common.h
* guarantees (defined portably where the platform lacks them), the same way
* this layer uses SEEK_SET and D_LOCK_EX. There is no platform branch here;
* the c/filesys stat module already normalized st_mode.
*   WIDTH. A snapshot holds the C layer's dj_stat_t, so size_type and
* time_type are 64-bit where D_FILE_WIDTH is 64 and 32-bit where it is 32,
* and there a status query fails with EOVERFLOW when a size, a time, a device
* or an inode number does not fit. Where a language level has had to narrow
* the width the rest of the build keeps at 64 (D_FILE_WIDTH_IS_NARROWED),
* DFileStatus and its queries are absent instead, since no level changes what
* a shared type is. What a path NAMES needs no width: DFileKind and the type
* queries ask for the mode alone (d_file_mode), so they answer on every
* build - a file too large for a 32-bit snapshot still exists, and is still
* a regular file.
*
* HOW TO USE
* ----------
*   Include it, or dfile.hpp. Read a path's DFileStatus once and ask it what you
* need; each query of its own would be a call of its own.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_file_stat.h's knobs shape the call
* it makes.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/filesys/file_stat.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.18
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILE KIND
    ---------
    1.  File type
    2.  Classification
2.  TYPE QUERIES
    ------------
    1.  Shared query
    2.  Predicates
3.  FILE STATUS
    -----------
    1.  Types
    2.  Construction
    3.  Type predicates
    4.  Size, times and permissions
    5.  Implementation
4.  STATUS QUERIES
    --------------
    1.  Shared query
    2.  Snapshots
    3.  Size
*/

#ifndef DJINTERP_FILESYS_FILE_STAT_HPP
#define DJINTERP_FILESYS_FILE_STAT_HPP 1

// std
#include <cerrno>  // the codes ENOENT, ENOTDIR and EINVAL
// djinterp
#include "./file_path.hpp"              // DPath
#include "./file_common.hpp"            // DError, the D_* kit
#include "../../c/filesys/file_stat.h"  // d_file_stat, d_file_mode,
                                        // dj_stat_t, S_IS*
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // int32_t to uint64_t


NS_DJINTERP


//==============================================================================
// 1.  FILE KIND
//==============================================================================

// DFileKind
//   class: what a path names, with no width - the vocabulary DFileStatus, a
// directory entry and the type queries share. It holds no data, so it exists
// on every build, and DFileStatus inherits it.
class DFileKind
{
public:
    // 1.1    File type
    //--------------------------------------------------------------------------
    // file_type
    //   enum: what a path names. A plain (unscoped) enum so it is available
    // unchanged on C++98; enum class would need a portability shim this
    // vocabulary is deliberately without. type_none is "no query has run";
    // not_found is "the query ran and there is nothing there" - a real,
    // useful distinction (a permission error is none, an absent file is
    // not_found).
    enum file_type
    {
        type_none = 0,
        type_not_found,
        type_regular,
        type_directory,
        type_symlink,
        type_block,
        type_character,
        type_fifo,
        type_socket,
        type_unknown
    };

    // 1.2    Classification
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the file type out of a mode word, using the portable S_IS*
     *        tests c/filesys guarantees.
     *
     * @note The one place a mode is interpreted: a snapshot classifies its
     *       own st_mode with it, and the type queries the mode d_file_mode
     *       reports.
     *
     * @param[in] _mode  the mode to classify.
     * @return the matching file type, or type_unknown.
     */
    static
    file_type type_of_mode(
        uint32_t _mode
    )
    {
        // map the mode's file type onto a file_type, one kind at a time
        if (S_ISREG(_mode))
        {
            return type_regular;
        }

        if (S_ISDIR(_mode))
        {
            return type_directory;
        }

        if (S_ISLNK(_mode))
        {
            return type_symlink;
        }

        if (S_ISCHR(_mode))
        {
            return type_character;
        }

        if (S_ISBLK(_mode))
        {
            return type_block;
        }

        if (S_ISFIFO(_mode))
        {
            return type_fifo;
        }

        if (S_ISSOCK(_mode))
        {
            return type_socket;
        }

        return type_unknown;
    }
};


//==============================================================================
// 2.  TYPE QUERIES
//==============================================================================
// what a path names, from its mode alone. Each is one query, following
// symlinks. An absent file is a plain false with no error; a failure to find
// out - a permission problem, say - sets _ec. The mode has no width, so
// these answer on every build: a file too large for a 32-bit snapshot still
// exists, and is still a regular file.

// 2.1    Shared query
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief The shared body of the predicates below, and of the recursion's
     *        classification: what a path names, from its mode alone, so the
     *        answer never hangs on a size or a time fitting D_FILE_WIDTH.
     *
     * @note Absence and failure are told apart exactly as status_query tells
     *       them.
     *
     * @param[in]  _p       the path to query.
     * @param[in]  _follow  true to follow a final symlink to its target.
     * @param[out] _ec      cleared on success and for an absent file; EINVAL
     *                      for an invalid path, otherwise the platform's code.
     * @return the type; type_not_found for an absent file, type_none on
     *         failure.
     */
    inline
    DFileKind::file_type
    type_query(
        const DPath& _p,
        bool         _follow,
        DError&      _ec
    )
    {
        // an invalid path names nothing to query
        if (!_p.valid())
        {
            _ec.assign(EINVAL);

            return DFileKind::type_none;
        }

        uint32_t  mode = 0;
        const int rc   = _follow ? d_file_mode(_p.c_str(),
                                               &mode)
                                 : d_file_mode_nofollow(_p.c_str(),
                                                        &mode);

        // tell absence, which is an answer, from a failure to find out
        if (rc != 0)
        {
            // nothing there is not an error
            if ( (errno == ENOENT) ||
                 (errno == ENOTDIR) )
            {
                _ec.clear();

                return DFileKind::type_not_found;
            }

            _ec = DError::from_errno();

            return DFileKind::type_none;
        }

        _ec.clear();

        return DFileKind::type_of_mode(mode);
    }

NS_END  // internal

// 2.2    Predicates
//------------------------------------------------------------------------------
/**
 * @brief Reports whether a path names anything.
 *
 * @param[in]  _p   the path to test.
 * @param[out] _ec  cleared unless the question could not be answered.
 * @return true when the path exists.
 */
inline
bool
exists(
    const DPath& _p,
    DError&      _ec
)
{
    const DFileKind::file_type t = internal::type_query(_p,
                                                          true,
                                                          _ec);

    return ( (t != DFileKind::type_none) &&
             (t != DFileKind::type_not_found) );
}

/**
 * @brief Reports whether a path names an ordinary file.
 *
 * @param[in]  _p   the path to test.
 * @param[out] _ec  cleared unless the question could not be answered.
 * @return true for a regular file.
 */
inline
bool
is_regular_file(
    const DPath& _p,
    DError&      _ec
)
{
    return internal::type_query(_p,
                                true,
                                _ec) == DFileKind::type_regular;
}

/**
 * @brief Reports whether a path names a directory.
 *
 * @param[in]  _p   the path to test.
 * @param[out] _ec  cleared unless the question could not be answered.
 * @return true for a directory.
 */
inline
bool
is_directory(
    const DPath& _p,
    DError&      _ec
)
{
    return internal::type_query(_p,
                                true,
                                _ec) == DFileKind::type_directory;
}

// DFileStatus and its queries carry a width; where this level has had to
// narrow it, they are absent rather than a different type (see the banner)
#if !D_FILE_WIDTH_IS_NARROWED


//==============================================================================
// 3.  FILE STATUS
//==============================================================================

// DFileStatus
//   class: one filesystem snapshot of one path. A value type - copy it, store
// it, compare its fields; it holds no handle. Its vocabulary of kinds is
// DFileKind's, inherited, so DFileStatus::type_regular still names it.
class DFileStatus : public DFileKind
{
public:
    // 3.1    Types
    //--------------------------------------------------------------------------
    // size_type / time_type
    //   type: the snapshot's byte count and its Unix seconds, at the C layer's
    // D_FILE_WIDTH - the types of dj_stat_t's st_size and st_modified.
#if (D_FILE_WIDTH == 64)
    typedef uint64_t size_type;
    typedef int64_t  time_type;
#else
    typedef uint32_t size_type;
    typedef int32_t  time_type;
#endif  // D_FILE_WIDTH == 64

    // 3.2    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs an empty snapshot: type_none, no query behind it.
     */
    DFileStatus(void)
        : m_type(type_none),
          m_stat()
    {}

    /**
     * @brief Constructs a snapshot from a filled stat buffer, as the queries
     *        in section 4 do.
     *
     * @note The type is computed from st_mode once, here, so every predicate
     *       below is a comparison rather than another mask.
     *
     * @param[in] _buf  the filled buffer; copied.
     */
    explicit
    DFileStatus(
        const struct dj_stat_t& _buf
    )
        : m_type(type_of_mode(_buf.st_mode)),
          m_stat(_buf)
    {}

    /**
     * @brief Constructs a snapshot that carries only a type and no data - for
     *        type_none and type_not_found, which have no fields to report.
     *
     * @param[in] _type  the type to report.
     */
    explicit
    DFileStatus(
        file_type _type
    )
        : m_type(_type),
          m_stat()
    {}

    // 3.3    Type predicates
    //--------------------------------------------------------------------------
    /**
     * @brief Reports what the path names, as one value.
     *
     * @return the file type.
     */
    file_type type(void) const
    {
        return m_type;
    }

    /**
     * @brief Reports whether the path names something.
     *
     * @return false for both "not there" and "no query yet"; read type() to
     *         tell those apart.
     */
    bool exists(void) const
    {
        return ( (m_type != type_none) &&
                 (m_type != type_not_found) );
    }

    /**
     * @brief Says whether the snapshot's file is a regular file; it cannot
     *        fail.
     *
     * @return `true` when it is.
     */
    bool is_regular_file(void) const
    {
        return m_type == type_regular;
    }

    /**
     * @brief Says whether the snapshot's file is a directory; it cannot fail.
     *
     * @return `true` when it is.
     */
    bool is_directory(void) const
    {
        return m_type == type_directory;
    }

    /**
     * @brief Says whether the snapshot's file is a symbolic link; it cannot
     *        fail.
     *
     * @return `true` when it is.
     */
    bool is_symlink(void) const
    {
        return m_type == type_symlink;
    }

    /**
     * @brief Says whether the snapshot's file is a block device; it cannot
     *        fail.
     *
     * @return `true` when it is.
     */
    bool is_block_file(void) const
    {
        return m_type == type_block;
    }

    /**
     * @brief Says whether the snapshot's file is a character device; it cannot
     *        fail.
     *
     * @return `true` when it is.
     */
    bool is_character_file(void) const
    {
        return m_type == type_character;
    }

    /**
     * @brief Says whether the snapshot's file is a FIFO (a named pipe); it
     *        cannot fail.
     *
     * @return `true` when it is.
     */
    bool is_fifo(void) const
    {
        return m_type == type_fifo;
    }

    /**
     * @brief Says whether the snapshot's file is a socket; it cannot fail.
     *
     * @return `true` when it is.
     */
    bool is_socket(void) const
    {
        return m_type == type_socket;
    }

    /**
     * @brief Reports whether the path exists but is none of the named kinds.
     *
     * @return true for type_unknown.
     */
    bool is_other(void) const
    {
        return m_type == type_unknown;
    }

    // 3.4    Size, times and permissions
    //--------------------------------------------------------------------------
    /**
     * @brief Reports the size field of the snapshot, in bytes.
     *
     * @note Meaningful for a regular file; for anything else it is whatever
     *       the platform put there, which is why the free file_size() refuses
     *       a non-regular file.
     *
     * @return the size, in bytes.
     */
    size_type size(void) const
    {
        return m_stat.st_size;
    }

    /**
     * @brief Gives when the file's contents last changed, as the snapshot saw
     *        it.
     *
     * @return the time, in Unix seconds.
     */
    time_type modified_time(void) const
    {
        return m_stat.st_modified;
    }

    /**
     * @brief Gives when the file was last read, as the snapshot saw it.
     *
     * @return the time, in Unix seconds.
     */
    time_type access_time(void) const
    {
        return m_stat.st_accessed;
    }

    /**
     * @brief Gives when the file's metadata last changed, as the snapshot saw
     *        it.
     *
     * @return the time, in Unix seconds; 0 on a platform with no such time.
     */
    time_type change_time(void) const
    {
        return m_stat.st_changed;
    }

    /**
     * @brief Gives when the file was made, as the snapshot saw it.
     *
     * @return the time, in Unix seconds; 0 where the platform does not report
     *         it, which means "not reported", not the epoch. It never falls
     *         back to change_time.
     */
    time_type creation_time(void) const
    {
        return m_stat.st_created;
    }

    /**
     * @brief Reports the permission bits: the low nine of the mode, rwx for
     *        user, group and other.
     *
     * @return the permission bits.
     */
    uint32_t permissions(void) const
    {
        return m_stat.st_mode & (uint32_t)0777;
    }

    /**
     * @brief Reports the full mode word, type bits and all, for a caller who
     *        wants to apply its own S_IS* or permission masks.
     *
     * @return the mode.
     */
    uint32_t mode(void) const
    {
        return m_stat.st_mode;
    }

    /**
     * @brief Reports how many names this file has.
     *
     * @return the hard-link count.
     */
    uint32_t hard_links(void) const
    {
        return m_stat.st_nlink;
    }

    /**
     * @brief Returns the raw captured buffer, for the fields this class does
     *        not surface (uid, gid, dev, ino, the sub-second parts).
     *
     * @return the buffer, owned by this snapshot.
     */
    const struct dj_stat_t& native(void) const
    {
        return m_stat;
    }

private:
    // 3.5    Implementation
    //--------------------------------------------------------------------------
    file_type       m_type;
    struct dj_stat_t m_stat;
};


//==============================================================================
// 4.  STATUS QUERIES
//==============================================================================
// each is one stat. At D_FILE_WIDTH 32 a value the snapshot cannot hold fails
// the query with EOVERFLOW, as d_file_stat32 does.

// 4.1    Shared query
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief The shared body of status() and symlink_status(); the only
     *        difference between them is whether a symlink is followed.
     *
     * @note An absent file (ENOENT or ENOTDIR) is reported as type_not_found
     *       with NO error, because successfully learning a file is not there
     *       is not a failure; any other errno - a permission problem, say -
     *       is a real error and yields type_none with `_ec` set. This mirrors
     *       what a std::filesystem status query does with its error_code.
     *
     * @param[in]  _p       the path to query.
     * @param[in]  _follow  true to follow a final symlink to its target.
     * @param[out] _ec      cleared on success and for an absent file; EINVAL
     *                      for an invalid path, EOVERFLOW at D_FILE_WIDTH 32
     *                      for a value dj_stat_t cannot hold, otherwise the
     *                      platform's code.
     * @return the snapshot.
     */
    inline
    DFileStatus
    status_query(
        const DPath& _p,
        bool         _follow,
        DError&      _ec
    )
    {
        // an invalid path names nothing to query
        if (!_p.valid())
        {
            _ec.assign(EINVAL);

            return DFileStatus();
        }

        struct dj_stat_t buf = dj_stat_t();
        const int       rc  = _follow ? d_file_stat(_p.c_str(),
                                                    &buf)
                                      : d_file_stat_nofollow(_p.c_str(),
                                                             &buf);

        // tell absence, which is an answer, from a failure to find out
        if (rc != 0)
        {
            // nothing there is not an error
            if ( (errno == ENOENT) ||
                 (errno == ENOTDIR) )
            {
                _ec.clear();

                return DFileStatus(DFileStatus::type_not_found);
            }

            _ec = DError::from_errno();

            return DFileStatus();
        }

        _ec.clear();

        return DFileStatus(buf);
    }

NS_END  // internal

// 4.2    Snapshots
//------------------------------------------------------------------------------
/**
 * @brief Snapshots a path, FOLLOWING a final symlink to its target: the usual
 *        question, "what is at this path".
 *
 * @param[in]  _p   the path to query.
 * @param[out] _ec  cleared on success and for an absent file; set otherwise,
 *                  EOVERFLOW at D_FILE_WIDTH 32 included.
 * @return the snapshot; type_not_found for an absent file.
 */
inline
DFileStatus
status(
    const DPath& _p,
    DError&      _ec
)
{
    return internal::status_query(_p,
                                  true,
                                  _ec);
}

/**
 * @brief Snapshots a path WITHOUT following a final symlink, so a symlink
 *        reports as type_symlink rather than as whatever it points at.
 *
 * @param[in]  _p   the path to query.
 * @param[out] _ec  cleared on success and for an absent file; set otherwise.
 * @return the snapshot; type_not_found for an absent file.
 */
inline
DFileStatus
symlink_status(
    const DPath& _p,
    DError&      _ec
)
{
    return internal::status_query(_p,
                                  false,
                                  _ec);
}

// 4.3    Size
//------------------------------------------------------------------------------
/**
 * @brief Reports the size of a regular file, in bytes - one stat, following
 *        symlinks.
 *
 * @param[in]  _p   the file to measure.
 * @param[out] _ec  cleared on success; ENOENT for an absent file, EINVAL for
 *                  a directory or special file (whose st_size is not a byte
 *                  count), EOVERFLOW at D_FILE_WIDTH 32 for a file whose
 *                  status does not fit, otherwise the platform's code.
 * @return the size; 0 on failure, so a 0 with a cleared `_ec` always came
 *         from a real, empty file.
 */
inline
DFileStatus::size_type
file_size(
    const DPath& _p,
    DError&      _ec
)
{
    const DFileStatus s = status(_p,
                                 _ec);

    // the query itself failed
    if (_ec.failed())
    {
        return 0;
    }

    // nothing there to measure
    if (!s.exists())
    {
        _ec.assign(ENOENT);

        return 0;
    }

    // only a regular file's size is a byte count
    if (!s.is_regular_file())
    {
        _ec.assign(EINVAL);

        return 0;
    }

    _ec.clear();

    return s.size();
}

#endif  // !D_FILE_WIDTH_IS_NARROWED

NS_END  // djinterp


#endif  // DJINTERP_FILESYS_FILE_STAT_HPP
