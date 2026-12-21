/*******************************************************************************
* djinterp [filesys]                                                file_dir.hpp
*
* djinterp::DDirectory - an open directory you can walk with a range-for
* (roadmap Phase 6).
*   This is the first C++ piece with iterator machinery rather than a flat set
* of methods, and it makes the same D4 ownership decision file does, for the
* same reason: a directory handle cannot be shared by copying.
*   THE READDIR TRAP, HANDLED ONCE. file_dir.h is explicit that the entry a
* read returns is BORROWED - it stays valid only until the next read on the
* same handle, and dies with d_dir_close. So DDirectoryEntry does not hold
* that pointer; it COPIES the name the moment it reads it. An entry you keep
* is yours; it does not dangle when the walk moves on.
*   SINGLE PASS. A directory is an input range, walked once. begin() reads the
* first entry from the current position and ++ reads the next; there is no
* going back within a pass. To walk again, call rewind() (or open a fresh
* directory). "." and ".." are skipped, as a C++ directory walk is expected
* to.
*   TWO WAYS IN, ONE ENGINE. read(entry, ec) is the error-code-primary form -
* it returns false at the end OR on a read error, with _ec clear on a clean end
* and set on a real one, so a mid-walk failure is never silently an "end". The
* range-for is the ergonomic form built on the same read: because operator++
* cannot carry an error, a read failure ends the loop and STASHES the reason,
* which last_error()/failed() report after the loop. Either way a failure is
* visible; it is never thrown and never lost.
*   NO OS. Entry types come from d_type via the DT_* constants file_common.h
* guarantees (POSIX numbering, defined portably), the same way this layer uses
* SEEK_SET. There is no platform branch here.
*   ANY WIDTH. DDirectoryEntry carries a name and a type and no inode number,
* so nothing here follows D_FILE_WIDTH: the walk reads with d_dir_read_name,
* which has no width either, and so reads every entry on every build, below
* the 64-bit floor included.
*
* HOW TO USE
* ----------
*   Include it, or dfile.hpp. Open a DDirectory on a path and walk it with a
* range-for; each DDirectoryEntry names an entry and its type.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_file_dir.h's knobs shape the calls
* it makes.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/filesys/file_dir.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DIRECTORY ENTRY
    ---------------
    1.  Construction
    2.  Observers
    3.  Type predicates
    4.  Filling
2.  DIRECTORY ITERATOR
    ------------------
    1.  Construction
    2.  Access and advance
    3.  Comparison
3.  DIRECTORY
    ---------
    1.  Construction and destruction
    2.  Reading
    3.  Range protocol
    4.  Observers
    5.  Implementation
4.  ITERATOR MEMBERS
    ----------------
    1.  Access and advance
5.  FREE FUNCTIONS
    --------------
    1.  Creation
    2.  Removal
*/

#ifndef DJINTERP_FILESYS_FILE_DIR_HPP
#define DJINTERP_FILESYS_FILE_DIR_HPP 1

// std
#include <cerrno>  // errno, EBADF, EINVAL
// djinterp
#include "../djinterp.hpp"          // framework root
#include "file_path.hpp"               // DPath
#include "file_common.hpp"             // DError, the D_* kit
#include "file_stat.hpp"               // DFileKind
#include "../../c/filesys/file_dir.h"  // d_dir_open, d_dir_read_name,
                                       // d_dir_rewind, d_dir_close,
                                       // d_dir_create, d_dir_remove
#include "../../env/env.h"             // D_ENV_LANG_*
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // uint8_t, uint32_t


NS_DJINTERP

// forward declarations
class DDirectory;  // defined in 3; the iterator points at one


//==============================================================================
// 1.  DIRECTORY ENTRY
//==============================================================================

// DDirectoryEntry
//   class: one directory entry. A VALUE - it owns a COPY of the name (the
// readdir buffer it came from is borrowed and short-lived), so it is safe to
// keep and copy. Its type comes from the entry's d_type, which some
// filesystems do not fill in a readdir - type_known() says whether to trust
// the predicates or to status() the path instead.
class DDirectoryEntry
{
public:
    // 1.1    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs an empty entry of unknown type.
     */
    DDirectoryEntry(void)
        : m_type(DT_UNKNOWN)
    {}

    // 1.2    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Returns the entry's name - the filename ALONE, not a full path;
     *        join it onto the directory's path to open it.
     *
     * @return the name, owned by this entry.
     */
    const DPath& name(void) const
    {
        return m_name;
    }

    /**
     * @brief Reports whether the readdir reported a usable type.
     *
     * @return false when the predicates below are all false and the real
     *         type must come from a status() on the joined path.
     */
    bool type_known(void) const
    {
        return m_type != DT_UNKNOWN;
    }

    // 1.3    Type predicates
    //--------------------------------------------------------------------------

    /**
     * @brief Says whether the entry is a regular file, as the readdir reported
     *        it.
     *
     * @return `true` when it is; `false` too when the readdir did not report a
     *         kind (type_known() is `false`).
     */
    bool is_regular_file(void) const
    {
        return m_type == DT_REG;
    }

    /**
     * @brief Says whether the entry is a directory, as the readdir reported it.
     *
     * @return `true` when it is; `false` too when the readdir did not report a
     *         kind (type_known() is `false`).
     */
    bool is_directory(void) const
    {
        return m_type == DT_DIR;
    }

    /**
     * @brief Says whether the entry is a symbolic link, as the readdir reported
     *        it.
     *
     * @return `true` when it is; `false` too when the readdir did not report a
     *         kind (type_known() is `false`).
     */
    bool is_symlink(void) const
    {
        return m_type == DT_LNK;
    }

    /**
     * @brief Says whether the entry is a block device, as the readdir reported
     *        it.
     *
     * @return `true` when it is; `false` too when the readdir did not report a
     *         kind (type_known() is `false`).
     */
    bool is_block_file(void) const
    {
        return m_type == DT_BLK;
    }

    /**
     * @brief Says whether the entry is a character device, as the readdir
     *        reported it.
     *
     * @return `true` when it is; `false` too when the readdir did not report a
     *         kind (type_known() is `false`).
     */
    bool is_character_file(void) const
    {
        return m_type == DT_CHR;
    }

    /**
     * @brief Says whether the entry is a FIFO (a named pipe), as the readdir
     *        reported it.
     *
     * @return `true` when it is; `false` too when the readdir did not report a
     *         kind (type_known() is `false`).
     */
    bool is_fifo(void) const
    {
        return m_type == DT_FIFO;
    }

    /**
     * @brief Says whether the entry is a socket, as the readdir reported it.
     *
     * @return `true` when it is; `false` too when the readdir did not report a
     *         kind (type_known() is `false`).
     */
    bool is_socket(void) const
    {
        return m_type == DT_SOCK;
    }

    /**
     * @brief Reports the type in DFileKind's vocabulary - DFileStatus's too -
     *        for callers already speaking it.
     *
     * @note An unreported d_type maps to type_none, meaning "readdir did not
     *       say" - distinct from type_unknown, which would be "it exists and
     *       is none of the named kinds".
     *
     * @return the matching file type, or type_none.
     */
    DFileKind::file_type type(void) const
    {
        // translate the readdir's DT_* value
        switch (m_type)
        {
            case DT_REG:
            {
                return DFileKind::type_regular;
            }
            case DT_DIR:
            {
                return DFileKind::type_directory;
            }
            case DT_LNK:
            {
                return DFileKind::type_symlink;
            }
            case DT_CHR:
            {
                return DFileKind::type_character;
            }
            case DT_BLK:
            {
                return DFileKind::type_block;
            }
            case DT_FIFO:
            {
                return DFileKind::type_fifo;
            }
            case DT_SOCK:
            {
                return DFileKind::type_socket;
            }
            default:
            {
                return DFileKind::type_none;
            }
        }
    }

    // 1.4    Filling
    //--------------------------------------------------------------------------
    /**
     * @brief Fills this entry from a readdir result, COPYING the name so
     *        nothing here points into the handle's borrowed entry. Used by
     *        directory.
     *
     * @param[in] _name  the entry's name; only borrowed.
     * @param[in] _type  the entry's DT_* type.
     */
    void assign(
        const char* _name,
        uint8_t     _type
    )
    {
        m_name = DPath(_name);
        m_type = _type;

        return;
    }

private:
    DPath   m_name;
    uint8_t m_type;
};


//==============================================================================
// 2.  DIRECTORY ITERATOR
//==============================================================================

// DDirectoryIterator
//   class: a single-pass input cursor over a directory. NON-OWNING - it holds
// a pointer to the directory (which owns the handle), not the handle itself,
// so copying an iterator is cheap and copies share the one walk. A null
// directory pointer is the end sentinel; begin() reads the first entry and ++
// reads the next, nulling the pointer when the walk is exhausted so it
// compares equal to end().
class DDirectoryIterator
{
public:
    // 2.1    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs the end sentinel.
     */
    DDirectoryIterator(void)
        : m_dir(0)
    {}

    /**
     * @brief Constructs a cursor over a directory whose current entry has
     *        already been read.
     *
     * @param[in] _dir  the directory to walk; borrowed, not owned.
     */
    explicit
    DDirectoryIterator(
        DDirectory* _dir
    )
        : m_dir(_dir)
    {}

    // 2.2    Access and advance
    //--------------------------------------------------------------------------

    /**
     * @brief Gives the current entry; the cursor must not be at the end.
     *
     * @return the entry, valid until the next step.
     */
    const DDirectoryEntry& operator*(void) const;

    /**
     * @brief Gives the current entry, for member access; the cursor must not be
     *        at the end.
     *
     * @return the entry, valid until the next step.
     */
    const DDirectoryEntry* operator->(void) const;

    /**
     * @brief Steps to the next entry; at the last, or on an error, the cursor
     *        becomes the end, and the directory keeps the error
     *        (DDirectory::last_error).
     *
     * @return this cursor.
     */
    DDirectoryIterator& operator++(void);

    // 2.3    Comparison
    //--------------------------------------------------------------------------

    /**
     * @brief Says whether two cursors are equal: both walk the same directory,
     *        or both are at the end.
     *
     * @param[in] _o  the other cursor.
     * @return `true` when they are equal.
     */
    bool operator==(
        const DDirectoryIterator& _o
    ) const
    {
        return m_dir == _o.m_dir;
    }

    /**
     * @brief Says whether two cursors differ, as `!(*this == _o)`.
     *
     * @param[in] _o  the other cursor.
     * @return `true` when they differ.
     */
    bool operator!=(
        const DDirectoryIterator& _o
    ) const
    {
        return m_dir != _o.m_dir;
    }

private:
    DDirectory* m_dir;
};


//==============================================================================
// 3.  DIRECTORY
//==============================================================================

// DDirectory
//   class: an open directory. Owns the dj_dir_t*; non-copyable on every tier,
// movable on C++11+ (the same D4 rule as file). Walk it with read() or
// range-for.
class DDirectory
{
    friend class DDirectoryIterator;

public:
    // 3.1    Construction and destruction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a directory that has nothing open; is_open() is
     *        false.
     */
    DDirectory(void)
        : m_dir(0),
          m_at_end(false)
    {}

    /**
     * @brief Opens a directory for walking.
     *
     * @param[in]  _path  the directory to open.
     * @param[out] _ec    cleared on success; EINVAL for an invalid path,
     *                    otherwise the platform's code.
     * @post is_open() reports whether the directory opened.
     */
    explicit
    DDirectory(
        const DPath& _path,
        DError&      _ec
    )
        : m_dir(0),
          m_at_end(false)
    {
        // an invalid path names nothing to open
        if (!_path.valid())
        {
            _ec.assign(EINVAL);

            return;
        }

        m_dir = d_dir_open(_path.c_str());

        // c/filesys reports why the open failed through errno
        if (!m_dir)
        {
            _ec = DError::from_errno();

            return;
        }

        _ec.clear();
    }

    /**
     * @brief Closes the handle.
     *
     * @note A destructor cannot report a close error, so it is dropped.
     *
     * @post Every entry reference obtained through an iterator is invalid.
     */
    ~DDirectory(void)
    {
        // nothing to close for a directory that never opened
        if (m_dir)
        {
            (void)d_dir_close(m_dir);
        }
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Moves the handle, and the walk's state, into a new directory.
     *        C++11 and later.
     *
     * @param[in,out] _other  the directory to move from; it owns nothing
     *                        afterwards.
     */
    DDirectory(
        DDirectory&& _other
    ) D_NOEXCEPT
        : m_dir(_other.m_dir),
          m_current(static_cast<DDirectoryEntry&&>(_other.m_current)),
          m_at_end(_other.m_at_end),
          m_error(_other.m_error)
    {
        _other.m_dir    = 0;
        _other.m_at_end = false;
    }

    /**
     * @brief Move-assigns, closing the handle this directory held first.
     *
     * @param[in,out] _other  the directory to move from; it owns nothing
     *                        afterwards.
     * @return `*this`.
     */
    DDirectory& operator=(
        DDirectory&& _other
    ) D_NOEXCEPT
    {
        // a self-move leaves the directory as it was
        if (this != &_other)
        {
            // close what this directory held before taking the other's
            if (m_dir)
            {
                (void)d_dir_close(m_dir);
            }

            m_dir     = _other.m_dir;
            m_current = static_cast<DDirectoryEntry&&>(_other.m_current);
            m_at_end  = _other.m_at_end;
            m_error   = _other.m_error;

            _other.m_dir    = 0;
            _other.m_at_end = false;
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    // 3.2    Reading
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the next entry: the form that never confuses an error for
     *        an ending.
     *
     * @param[out] _out  receives the entry on success.
     * @param[out] _ec   clear on success and at a clean end; set on a read
     *                   failure, and EBADF when nothing is open.
     * @return true with `_out` filled; false at the end of the walk OR on a
     *         read error, which `_ec` tells apart.
     */
    bool read(
        DDirectoryEntry& _out,
        DError&          _ec
    )
    {
        // a closed directory has nothing to read
        if (!m_dir)
        {
            _ec.assign(EBADF);

            return false;
        }

        read_next();

        // the end of the walk, clean or not
        if (m_at_end)
        {
            _ec = m_error;   // clear on a clean end, set on error

            return false;
        }

        _out = m_current;
        _ec.clear();

        return true;
    }

    /**
     * @brief Returns to the first entry, to walk again.
     *
     * @param[out] _ec  cleared on success; EBADF when nothing is open,
     *                  otherwise the platform's code.
     * @return true on success.
     * @post The error a previous walk stashed is cleared.
     */
    bool rewind(
        DError& _ec
    )
    {
        // a closed directory has nothing to rewind
        if (!m_dir)
        {
            _ec.assign(EBADF);

            return false;
        }

        // c/filesys reports a failed rewind through errno
        if (d_dir_rewind(m_dir) != 0)
        {
            _ec = DError::from_errno();

            return false;
        }

        m_at_end = false;
        m_error.clear();
        _ec.clear();

        return true;
    }

    // 3.3    Range protocol
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the first entry from the current position - single pass -
     *        and returns a cursor at it.
     *
     * @note A read error during iteration ends the loop; last_error() reports
     *       it afterwards.
     *
     * @return a cursor at the first entry, or end() when there is none.
     */
    DDirectoryIterator begin(void)
    {
        // an open directory reads its first entry; a closed one is empty
        if (m_dir)
        {
            read_next();
        }
        else
        {
            m_at_end = true;
        }

        return DDirectoryIterator(m_at_end ? 0 : this);
    }

    /**
     * @brief Returns the end sentinel.
     *
     * @return the end sentinel.
     */
    DDirectoryIterator end(void)
    {
        return DDirectoryIterator();
    }

    // 3.4    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Reports whether a directory is open for walking.
     *
     * @return true when one is open.
     */
    bool is_open(void) const
    {
        return m_dir != 0;
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Reports whether a directory is open for walking, as is_open()
     *        does.
     *
     * @note From C++11, as an explicit conversion; below, is_open() is the
     *       spelling (decision 3.2).
     *
     * @return true when one is open.
     */
    D_EXPLICIT_BOOL
    operator bool(void) const
    {
        return m_dir != 0;
    }
#endif

    /**
     * @brief Gives the error the last walk ended on; a clean walk leaves it
     *        clear.
     *
     * @return the error, the directory's own.
     */
    const DError& last_error(void) const
    {
        return m_error;
    }

    /**
     * @brief Says whether the last walk ended on an error.
     *
     * @return `true` when last_error() holds one.
     */
    bool failed(void) const
    {
        return m_error.failed();
    }

private:
    // 3.5    Implementation
    //--------------------------------------------------------------------------
    /**
     * @brief Advances to the next real entry, skipping "." and "..".
     *
     * @note A NULL from the readdir with errno clear is a clean end, and with
     *       errno set a failure - the classic readdir distinction, made once,
     *       here.
     *
     * @post At the end of the walk m_at_end is set; on a genuine readdir error
     *       m_error also records the errno.
     */
    void read_next(void)
    {
        const char* name = 0;
        uint8_t     type = DT_UNKNOWN;

        // take entries until one is not "." or ".."
        for (;;)
        {
            errno = 0;
            name  = d_dir_read_name(m_dir,
                                    &type);

            // the end of the walk, or a failure
            if (!name)
            {
                m_at_end = true;

                // a set errno means the read failed rather than ran out
                if (errno != 0)
                {
                    m_error = DError::from_errno();
                }

                return;
            }

            // a real entry ends the search
            if (!is_dot(name))
            {
                break;
            }
        }

        m_current.assign(name,
                         type);

        // a name that could not be kept ends the walk: an entry without one
        // would send a caller to an invalid path
        if (!m_current.name().valid())
        {
            m_at_end = true;
            m_error.assign(ENOMEM);
        }

        return;
    }

    /**
     * @brief Reports whether a name is "." or "..", the two entries a walk
     *        skips.
     *
     * @param[in] _name  the entry's name.
     * @return true for "." and "..".
     */
    static
    bool is_dot(
        const char* _name
    )
    {
        return ( (_name[0] == '.') &&
                 ( (_name[1] == '\0') ||
                   ( (_name[1] == '.') &&
                     (_name[2] == '\0') ) ) );
    }

    // never copyable - two owners would double-close the handle
    D_DELETED_FN(DDirectory(const DDirectory& _other))
    D_DELETED_FN(DDirectory& operator=(const DDirectory& _other))

    struct dj_dir_t* m_dir;
    DDirectoryEntry m_current;
    bool            m_at_end;
    DError          m_error;
};


//==============================================================================
// 4.  ITERATOR MEMBERS
//==============================================================================
// DDirectoryIterator's members that need directory complete.

// 4.1    Access and advance
//------------------------------------------------------------------------------
/**
 * @brief Returns the current entry.
 *
 * @pre The cursor is not end().
 * @return the entry, owned by the directory.
 * @post The reference is valid until the next advance.
 */
inline
const DDirectoryEntry&
DDirectoryIterator::operator*(void) const
{
    return m_dir->m_current;
}

/**
 * @brief Returns the current entry, for member access.
 *
 * @pre The cursor is not end().
 * @return the entry, owned by the directory.
 */
inline
const DDirectoryEntry*
DDirectoryIterator::operator->(void) const
{
    return &m_dir->m_current;
}

/**
 * @brief Advances to the next entry, becoming end() when the walk is
 *        exhausted or a read fails.
 *
 * @pre The cursor is not end().
 * @return `*this`.
 */
inline
DDirectoryIterator&
DDirectoryIterator::operator++(void)
{
    m_dir->read_next();

    // an exhausted walk turns this cursor into the end sentinel
    if (m_dir->m_at_end)
    {
        m_dir = 0;
    }

    return *this;
}


//==============================================================================
// 5.  FREE FUNCTIONS
//==============================================================================

// 5.1    Creation
//------------------------------------------------------------------------------
/**
 * @brief Makes one directory.
 *
 * @note Its parents must already exist - that is what d_dir_create does;
 *       d_dir_create_parents would make the chain. An existing path is
 *       reported as-is, so the caller can check for EEXIST.
 *
 * @param[in]  _p   the directory to create.
 * @param[out] _ec  cleared on success; EINVAL for an invalid path, otherwise
 *                  the platform's code.
 * @return true on success.
 */
inline
bool
create_directory(
    const DPath& _p,
    DError&      _ec
)
{
    // an invalid path names nothing to create
    if (!_p.valid())
    {
        _ec.assign(EINVAL);

        return false;
    }

    // c/filesys creates the directory, or reports through errno
    if (d_dir_create(_p.c_str(),
                     (uint32_t)0777) != 0)
    {
        _ec = DError::from_errno();

        return false;
    }

    _ec.clear();

    return true;
}

// 5.2    Removal
//------------------------------------------------------------------------------
/**
 * @brief Removes one EMPTY directory.
 *
 * @note It does not walk and delete: the platform refuses a non-empty one
 *       (ENOTEMPTY), reported through `_ec`. remove_all, in
 *       file_recursive.hpp, empties a tree.
 *
 * @param[in]  _p   the directory to remove.
 * @param[out] _ec  cleared on success; EINVAL for an invalid path, otherwise
 *                  the platform's code.
 * @return true on success.
 */
inline
bool
remove_directory(
    const DPath& _p,
    DError&      _ec
)
{
    // an invalid path names nothing to remove
    if (!_p.valid())
    {
        _ec.assign(EINVAL);

        return false;
    }

    // c/filesys removes the directory, or reports through errno
    if (d_dir_remove(_p.c_str()) != 0)
    {
        _ec = DError::from_errno();

        return false;
    }

    _ec.clear();

    return true;
}

NS_END  // djinterp


#endif  // DJINTERP_FILESYS_FILE_DIR_HPP
