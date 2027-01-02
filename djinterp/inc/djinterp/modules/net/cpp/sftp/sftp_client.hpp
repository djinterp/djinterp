/*******************************************************************************
* djinterp [net]                                                 sftp_client.hpp
*
* The C++ interface to the SFTP client.
*   A zero-cost view of sftp_client.h: `client` holds a dj_sftp_client, and
* each member forwards to one C function, inline. Callbacks are templates,
* so any functor or, from C++11, any lambda serves as a sink, a source, or a
* directory walker with no virtual call and no allocation.
*   C++98 is the floor; C++11 only adds: copying is deleted rather than
* hidden, the members are noexcept, and lambdas serve as callbacks. Every
* operation that produces a value also returns it as re_std::expected,
* beside the form that writes it through a reference, at every level. The
* error is scoped in a struct at every level (decision 3.4):
* sftp::DError::no_such_file names a value whose type is sftp::DError::value.
*   Errors are values, never exceptions. A callback must not throw; one that
* does terminates the program rather than unwind through the C client.
* Beneath a failed stream, net_error() is the connection's error and
* ssh_status() the SSH status of a channel the client opened.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/sftp/sftp_client.hpp"
*     sftp::DClient c;
*     std::string text;
*     if (c.open(session) == sftp::DError::none)  // an authenticated
*         c.get("/srv/file", text);              // dj_ssh_session
*   or open over any net.h connection to an SFTP server. Each call that produces
* a value also returns it as re_std::expected.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* the server's limits and the SSH session's options.
*
* CONFIGURATION
* -------------
*   cfg_sftp.h's, through sftp_client.h. Where D_INTERNAL_NET_HAS_INT64 is 0,
* with no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/sftp/sftp_client.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Errors
         1.  DError
         2.  Conversions
    2.  Records
         1.  DAttributes
         2.  DHandle
         3.  DName
    3.  Constants
         1.  Open flags
         2.  Attribute flags
2.  CLIENT
    ------
    1.  Callbacks
         1.  internal::DStringSink
         2.  internal::DStringSource
         3.  internal::context_of
         4.  internal::sink_call
         5.  internal::source_call
         6.  internal::entry_call
    2.  Sessions
         1.  DClient
*/

#ifndef DJINTERP_NET_SFTP_CLIENT_HPP
#define DJINTERP_NET_SFTP_CLIENT_HPP 1

// std
#include <algorithm>  // std::swap (C++98)
#include <cstddef>    // std::size_t
#include <cstring>    // std::memcpy
#include <string>     // std::string
#include <utility>    // std::swap (C++11)
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"             // DIoError
#include "../../c/ssh/ssh_common.h"      // dj_ssh_error
#include "../../c/ssh/ssh_session.h"     // dj_ssh_session
#include "../../c/sftp/sftp_client.h"    // the C client
#include "../../c/sftp/sftp_common.h"    // dj_sftp_error, records, flags
#include "../../config/c/cfg_net.h"      // D_INTERNAL_NET_REQUIRE_BACKENDS


// the value-returning forms, from C++14: re_std's expected.hpp is not valid
// C++11 on every compiler, its expected<void, E> declaring constexpr
// functions that return void
#include "../../c/net_common.h"                    // D_INTERNAL_NET_HAS_INT64
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // uint32_t, uint64_t
#include "../../../../../re_std/cpp/expected/expected.hpp"  // re_std::expected
#include "../../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected

// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

namespace djinterp
{
namespace net
{
namespace sftp
{


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Errors
//------------------------------------------------------------------------------
// 1.1.1
// DError
//   enum: why an operation failed; `none` is success. An enum class from
// C++11, and below it a class scoping a plain enumeration, which converts to
// it for `switch` and comparison. The values are dj_sftp_error's, whose
// documentation in sftp_common.h describes each.
struct DError
{
    enum value
    {
        none              = D_SFTP_OK,
        eof               = D_SFTP_ERROR_EOF,
        no_such_file      = D_SFTP_ERROR_NO_SUCH_FILE,
        permission_denied = D_SFTP_ERROR_PERMISSION_DENIED,
        failure           = D_SFTP_ERROR_FAILURE,
        bad_message       = D_SFTP_ERROR_BAD_MESSAGE,
        no_connection     = D_SFTP_ERROR_NO_CONNECTION,
        connection_lost   = D_SFTP_ERROR_CONNECTION_LOST,
        unsupported       = D_SFTP_ERROR_UNSUPPORTED,
        invalid_argument  = D_SFTP_ERROR_INVALID_ARGUMENT,
        out_of_memory     = D_SFTP_ERROR_OUT_OF_MEMORY,
        protocol          = D_SFTP_ERROR_PROTOCOL,
        version           = D_SFTP_ERROR_VERSION,
        transport         = D_SFTP_ERROR_TRANSPORT,
        state             = D_SFTP_ERROR_STATE,
        message_too_large = D_SFTP_ERROR_MESSAGE_TOO_LARGE
    };
};

// 1.1.2
// Conversions
//   to_c and from_c cross to and from dj_sftp_error; error_string describes
// an error in a short static English phrase; to_net gives the DIoError it
// maps to, by the rules net.h gives with dj_net_error.
/**
 * @brief An error as the C kernel spells it.
 *
 * @param[in] _error  the error.
 * @return the dj_sftp_error of the same value.
 */
inline
::dj_sftp_error
to_c(
    DError::value _error
) D_NOEXCEPT
{
    return static_cast< ::dj_sftp_error>(static_cast<int>(_error));
}

/**
 * @brief A C kernel's error under its C++ name.
 *
 * @param[in] _error  the error.
 * @return the DError::value of the same value.
 */
inline
DError::value
from_c(
    ::dj_sftp_error _error
) D_NOEXCEPT
{
    return static_cast<DError::value>(_error);
}

/**
 * @brief Describes an error in a short, static English phrase.
 *
 * @param[in] _error  the error.
 * @return the phrase, never NULL.
 */
inline
const char*
error_string(
    DError::value _error
) D_NOEXCEPT
{
    return ::d_sftp_error_string(to_c(_error));
}

/**
 * @brief The DIoError an error maps to, by the rules net.h gives with
 *        dj_net_error.
 *
 * @param[in] _error  the error.
 * @return the DIoError.
 */
inline
DIoError::value
to_net(
    DError::value _error
) D_NOEXCEPT
{
    return net::from_c(::d_sftp_error_to_net(to_c(_error)));
}

// 1.2    Records
//------------------------------------------------------------------------------
// the C records themselves: plain data, with nothing a wrapper would add.

// 1.2.1
// DAttributes
//   type: a file's attributes; `flags` says which fields are present.
typedef ::dj_sftp_attributes DAttributes;

// 1.2.2
// DHandle
//   type: an open file or directory, as the server names it.
typedef ::dj_sftp_handle DHandle;

// 1.2.3
// DName
//   type: a directory entry: its name, a display line, and its attributes;
// its text is borrowed, valid only during the callback that receives it.
typedef ::dj_sftp_name DName;

// 1.3    Constants
//------------------------------------------------------------------------------
// 1.3.1
// Open flags
//   constants: the pflags of open_file, combined with `|`.
const uint32_t OPEN_READ      = D_SFTP_OPEN_READ;
const uint32_t OPEN_WRITE     = D_SFTP_OPEN_WRITE;
const uint32_t OPEN_APPEND    = D_SFTP_OPEN_APPEND;
const uint32_t OPEN_CREATE    = D_SFTP_OPEN_CREATE;
const uint32_t OPEN_TRUNCATE  = D_SFTP_OPEN_TRUNCATE;
const uint32_t OPEN_EXCLUSIVE = D_SFTP_OPEN_EXCLUSIVE;

// 1.3.2
// Attribute flags
//   constants: the fields present in an attributes record's `flags`.
const uint32_t ATTR_SIZE        = D_SFTP_ATTR_SIZE;
const uint32_t ATTR_UIDGID      = D_SFTP_ATTR_UIDGID;
const uint32_t ATTR_PERMISSIONS = D_SFTP_ATTR_PERMISSIONS;
const uint32_t ATTR_ACMODTIME   = D_SFTP_ATTR_ACMODTIME;


//==============================================================================
// 2.  CLIENT
//==============================================================================

// 2.1    Callbacks
//------------------------------------------------------------------------------
// A sink is called as `error sink(const char* data, std::size_t size)` for
// each piece of a download, in file order; a source as `error source(char*
// buffer, std::size_t capacity, std::size_t& size)`, setting `size` to the
// bytes written and 0 at the end; a directory walker as `error walk(const
// sftp::DName& entry)`. Each returns DError::none to go on. Every member
// taking one has a `const` overload too, so a callback written in place
// binds as well as a named one.
namespace internal
{

    // 2.1.1
    // internal::DStringSink
    //   class: a sink that appends to a string.
    class DStringSink
    {
    public:
        /**
         * @brief Makes a sink that appends what it is given to a string.
         *
         * @param[in,out] _out  the string, borrowed for the sink's lifetime.
         */
        explicit
        DStringSink(
            std::string& _out
        ) D_NOEXCEPT
            : m_out(&_out)
        {}

        /**
         * @brief Appends the data to the string.
         *
         * @param[in] _data  the data.
         * @param[in] _size  the data's length, in bytes.
         * @return DError::none.
         */
        DError::value operator()(
            const char* _data,
            std::size_t _size
        )
        {
            m_out->append(_data,
                          _size);

            return DError::none;
        }

    private:
        std::string* m_out;
    };

    // 2.1.2
    // internal::DStringSource
    //   class: a source that supplies a string's bytes, in order.
    class DStringSource
    {
    public:
        /**
         * @brief Makes a source that supplies a string's bytes, in order, from
         *        the first.
         *
         * @param[in] _data  the string, borrowed for the source's lifetime.
         */
        explicit
        DStringSource(
            const std::string& _data
        ) D_NOEXCEPT
            : m_data(&_data),
              m_offset(0u)
        {}

        /**
         * @brief Supplies the next bytes, as many as fit.
         *
         * @param[out] _buffer    receives the bytes.
         * @param[in]  _capacity  the buffer's capacity, in bytes.
         * @param[out] _size      receives how many were supplied; 0 at the end.
         * @return DError::none.
         */
        DError::value operator()(
            char*        _buffer,
            std::size_t  _capacity,
            std::size_t& _size
        ) D_NOEXCEPT
        {
            const std::size_t left = m_data->size() - m_offset;

            _size = (left < _capacity) ? left : _capacity;

            // a round with bytes left copies them
            if (_size > 0u)
            {
                std::memcpy(_buffer,
                            m_data->data() + m_offset,
                            _size);
            }

            m_offset += _size;

            return DError::none;
        }

    private:
        const std::string* m_data;
        std::size_t        m_offset;
    };

    // 2.1.3
    /**
     * @brief A callback's address as the C client's context, which is never
     *        written through; const is restored by the trampoline's type.
     *
     * @param[in] _callback  the callback.
     * @return its address.
     */
    template<typename Callback>
    void*
    context_of(
        Callback& _callback
    ) D_NOEXCEPT
    {
        return const_cast<void*>(static_cast<const void*>(&_callback));
    }

    // 2.1.4
    // internal::sink_call
    //   function: the dj_sftp_sink_fn for a Sink, whose address is the
    // context; Sink may be const-qualified.
    /**
     * @brief The dj_sftp_sink_fn for a Sink, whose address is the context.
     *
     * @param[in] _context  the Sink, which may be const.
     * @param[in] _data     the bytes.
     * @param[in] _size     how many.
     * @return the Sink's error, as C's.
     */
    template<typename Sink>
    ::dj_sftp_error
    sink_call(
        void*       _context,
        const void* _data,
        std::size_t _size
    ) D_NOEXCEPT
    {
        Sink& sink = *static_cast<Sink*>(_context);

        return to_c(sink(static_cast<const char*>(_data),
                         _size));
    }

    // 2.1.5
    // internal::source_call
    //   function: the dj_sftp_source_fn for a Source, whose address is the
    // context; Source may be const-qualified.
    /**
     * @brief The dj_sftp_source_fn for a Source, whose address is the context.
     *
     * @param[in]  _context   the Source, which may be const.
     * @param[out] _buffer    takes the next bytes.
     * @param[in]  _capacity  its room.
     * @param[out] _out_size  how many it took, 0 at the end.
     * @return the Source's error, as C's.
     */
    template<typename Source>
    ::dj_sftp_error
    source_call(
        void*        _context,
        void*        _buffer,
        std::size_t  _capacity,
        std::size_t* _out_size
    ) D_NOEXCEPT
    {
        Source& source = *static_cast<Source*>(_context);

        return to_c(source(static_cast<char*>(_buffer),
                           _capacity,
                           *_out_size));
    }

    // 2.1.6
    // internal::entry_call
    //   function: the dj_sftp_entry_fn for a Walker, whose address is the
    // context; Walker may be const-qualified.
    /**
     * @brief The dj_sftp_entry_fn for a Walker, whose address is the context.
     *
     * @param[in] _context  the Walker, which may be const.
     * @param[in] _entry    the entry.
     * @return the Walker's error, as C's.
     */
    template<typename Walker>
    ::dj_sftp_error
    entry_call(
        void*                 _context,
        const ::dj_sftp_name* _entry
    ) D_NOEXCEPT
    {
        Walker& walker = *static_cast<Walker*>(_context);

        return to_c(walker(*_entry));
    }

}  // namespace internal

// 2.2    Sessions
//------------------------------------------------------------------------------
// 2.2.1
// DClient
//   class: an SFTP session over an SSH session, or over any net.h
// connection - a C++ net::DConnection through net.hpp's
// DCConnectionAdapter. Every member blocks, as the C client does,
// and reports its outcome as an error; the destructor closes the session.
// The C client holds pointers into itself, so a client can be neither
// copied nor moved: hold it where it is made, or on the heap.
class DClient
{
private:
    // text_fn
    //   type: the C form of realpath and readlink.
    typedef ::dj_sftp_error (*text_fn)(::dj_sftp_client*,
                                       const char*,
                                       char*,
                                       size_t);

public:
    /**
     * @brief Makes a closed client.
     */
    DClient() D_NOEXCEPT
    {
        ::d_sftp_client_init(&m_client);
    }

    /**
     * @brief Ends the session, if one is open.
     */
    ~DClient()
    {
        ::d_sftp_client_close(&m_client);
    }

    /**
     * @brief Starts SFTP on an authenticated SSH session.
     *
     * @param[in,out] _session  the session, which must outlive the client.
     * @return DError::none, or the error, as d_sftp_client_open's.
     */
    DError::value open(
        ::dj_ssh_session& _session
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_open(&m_client,
                                           &_session));
    }

    /**
     * @brief Starts SFTP over a connection already carrying it.
     *
     * @param[in,out] _connection  the connection, which must outlive the
     *                             client's use of it.
     * @return DError::none, or the error, as d_sftp_client_open_connection's.
     */
    DError::value open(
        ::dj_net_connection* _connection
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_open_connection(&m_client,
                                                      _connection));
    }

    /**
     * @brief Ends the session, closing a channel it opened.
     */
    void close() D_NOEXCEPT
    {
        ::d_sftp_client_close(&m_client);

        return;
    }

    /**
     * @brief Asks for a path's canonical absolute form.
     *
     * @param[in]  _path  the path.
     * @param[out] _out   the form.
     * @return DError::none, or the error, as d_sftp_client_realpath's.
     */
    DError::value realpath(
        const char*  _path,
        std::string& _out
    )
    {
        return text_of(&::d_sftp_client_realpath,
                       _path,
                       _out);
    }

    /**
     * @brief Reads a path's attributes, following a final link.
     *
     * @param[in]  _path  the path.
     * @param[out] _out   the attributes.
     * @return DError::none, or the error, as d_sftp_client_stat's.
     */
    DError::value stat(
        const char*  _path,
        DAttributes& _out
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_stat(&m_client,
                                           _path,
                                           &_out));
    }

    /**
     * @brief Reads a path's attributes, not following a final link.
     *
     * @param[in]  _path  the path.
     * @param[out] _out   the attributes.
     * @return DError::none, or the error, as d_sftp_client_lstat's.
     */
    DError::value lstat(
        const char*  _path,
        DAttributes& _out
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_lstat(&m_client,
                                            _path,
                                            &_out));
    }

    /**
     * @brief Sets the attributes whose flags are present.
     *
     * @param[in] _path        the path.
     * @param[in] _attributes  the attributes.
     * @return DError::none, or the error, as d_sftp_client_setstat's.
     */
    DError::value setstat(
        const char*        _path,
        const DAttributes& _attributes
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_setstat(&m_client,
                                              _path,
                                              &_attributes));
    }

    /**
     * @brief Deletes a file.
     *
     * @param[in] _path  the path.
     * @return DError::none, or the error, as d_sftp_client_remove's.
     */
    DError::value remove(
        const char* _path
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_remove(&m_client,
                                             _path));
    }

    /**
     * @brief Moves a file.
     *
     * @param[in] _from     the path.
     * @param[in] _to       its new path.
     * @param[in] _replace  whether to overwrite an existing target, where the
     *                      server offers posix-rename@openssh.com.
     * @return DError::none, or the error, as d_sftp_client_rename's.
     */
    DError::value rename(
        const char* _from,
        const char* _to,
        bool        _replace = false
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_rename(&m_client,
                                             _from,
                                             _to,
                                             _replace));
    }

    /**
     * @brief Reads a symbolic link's target.
     *
     * @param[in]  _path  the path.
     * @param[out] _out   the target.
     * @return DError::none, or the error, as d_sftp_client_readlink's.
     */
    DError::value readlink(
        const char*  _path,
        std::string& _out
    )
    {
        return text_of(&::d_sftp_client_readlink,
                       _path,
                       _out);
    }

    /**
     * @brief Makes `_link` a symbolic link to `_target`.
     *
     * @param[in] _target  the link's target.
     * @param[in] _link    the link's path.
     * @return DError::none, or the error, as d_sftp_client_symlink's.
     */
    DError::value symlink(
        const char* _target,
        const char* _link
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_symlink(&m_client,
                                              _target,
                                              _link));
    }

    /**
     * @brief Makes a directory.
     *
     * @param[in] _path        the path.
     * @param[in] _attributes  its attributes, or NULL for the server's
     *                         defaults.
     * @return DError::none, or the error, as d_sftp_client_mkdir's.
     */
    DError::value mkdir(
        const char*        _path,
        const DAttributes* _attributes = NULL
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_mkdir(&m_client,
                                            _path,
                                            _attributes));
    }

    /**
     * @brief Removes an empty directory.
     *
     * @param[in] _path  the path.
     * @return DError::none, or the error, as d_sftp_client_rmdir's.
     */
    DError::value rmdir(
        const char* _path
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_rmdir(&m_client,
                                            _path));
    }

    /**
     * @brief Calls a walker for each entry of a directory, "." and ".."
     *        included, as the server sends them.
     *
     * @param[in]     _path    the path.
     * @param[in,out] _walker  takes each entry; its error stops the listing.
     * @return DError::none, or the error, as d_sftp_client_list's.
     */
    template<typename Walker>
    DError::value list(
        const char* _path,
        Walker&     _walker
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_list(&m_client,
                                           _path,
                                           &internal::entry_call<Walker>,
                                           internal::context_of(_walker)));
    }

    /**
     * @brief Calls a const walker for each entry of a directory, "." and ".."
     *        included, as the server sends them.
     *
     * @param[in] _path    the path.
     * @param[in] _walker  takes each entry; its error stops the listing.
     * @return DError::none, or the error, as d_sftp_client_list's.
     */
    template<typename Walker>
    DError::value list(
        const char*   _path,
        const Walker& _walker
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_list(&m_client,
                                           _path,
                                           &internal::entry_call<const Walker>,
                                           internal::context_of(_walker)));
    }

    /**
     * @brief Opens a file with OPEN_* flags.
     *
     * @param[in]  _path        the path.
     * @param[in]  _flags       OPEN_* flags.
     * @param[in]  _attributes  for a file OPEN_CREATE makes, its attributes, or
     *                          NULL.
     * @param[out] _out         the handle, which close_file must close.
     * @return DError::none, or the error, as d_sftp_client_open_file's.
     */
    DError::value open_file(
        const char*        _path,
        uint32_t           _flags,
        const DAttributes* _attributes,
        DHandle&           _out
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_open_file(&m_client,
                                                _path,
                                                _flags,
                                                _attributes,
                                                &_out));
    }

    /**
     * @brief Closes an open file.
     *
     * @param[in] _handle  the handle.
     * @return DError::none, or the error, as d_sftp_client_close_file's.
     */
    DError::value close_file(
        const DHandle& _handle
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_close_file(&m_client,
                                                 &_handle));
    }

    /**
     * @brief Reads up to `_capacity` bytes at an offset.
     *
     * @param[in]  _handle    the handle.
     * @param[in]  _offset    where to read.
     * @param[out] _buffer    where the bytes go.
     * @param[in]  _capacity  its room.
     * @param[out] _out_read  how many came.
     * @return DError::none; DError::eof past the end; or the error, as
     *         d_sftp_client_read's.
     */
    DError::value read(
        const DHandle& _handle,
        uint64_t       _offset,
        void*          _buffer,
        std::size_t    _capacity,
        std::size_t&   _out_read
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_read(&m_client,
                                           &_handle,
                                           _offset,
                                           _buffer,
                                           _capacity,
                                           &_out_read));
    }

    /**
     * @brief Writes all of the data at an offset, pipelined.
     *
     * @param[in] _handle  the handle.
     * @param[in] _offset  where to write.
     * @param[in] _data    the bytes.
     * @param[in] _size    how many.
     * @return DError::none, or the error, as d_sftp_client_write's.
     */
    DError::value write(
        const DHandle& _handle,
        uint64_t       _offset,
        const void*    _data,
        std::size_t    _size
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_write(&m_client,
                                            &_handle,
                                            _offset,
                                            _data,
                                            _size));
    }

    /**
     * @brief Reads an open file's attributes.
     *
     * @param[in]  _handle  the handle.
     * @param[out] _out     the attributes.
     * @return DError::none, or the error, as d_sftp_client_fstat's.
     */
    DError::value fstat(
        const DHandle& _handle,
        DAttributes&   _out
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_fstat(&m_client,
                                            &_handle,
                                            &_out));
    }

    /**
     * @brief Flushes an open file to stable storage, where the server offers
     *        fsync@openssh.com.
     *
     * @param[in] _handle  the handle.
     * @return DError::none, or the error, as d_sftp_client_fsync's.
     */
    DError::value fsync(
        const DHandle& _handle
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_fsync(&m_client,
                                            &_handle));
    }

    /**
     * @brief Downloads a whole file into a sink, pipelined.
     *
     * @param[in]     _path  the path.
     * @param[in,out] _sink  takes the data, in order.
     * @return DError::none, or the error, as d_sftp_client_get's.
     */
    template<typename Sink>
    DError::value get(
        const char* _path,
        Sink&       _sink
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_get(&m_client,
                                          _path,
                                          &internal::sink_call<Sink>,
                                          internal::context_of(_sink)));
    }

    /**
     * @brief Downloads a whole file into a const sink, pipelined.
     *
     * @param[in] _path  the path.
     * @param[in] _sink  takes the data, in order.
     * @return DError::none, or the error, as d_sftp_client_get's.
     */
    template<typename Sink>
    DError::value get(
        const char* _path,
        const Sink& _sink
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_get(&m_client,
                                          _path,
                                          &internal::sink_call<const Sink>,
                                          internal::context_of(_sink)));
    }

    /**
     * @brief Downloads a whole file onto the end of a string.
     *
     * @param[in]     _path  the path.
     * @param[in,out] _out   appended to.
     * @return DError::none, or the error, as d_sftp_client_get's.
     */
    DError::value get(
        const char*  _path,
        std::string& _out
    ) D_NOEXCEPT
    {
        internal::DStringSink sink(_out);

        return get(_path,
                   sink);
    }

    /**
     * @brief Uploads a whole file from a source, pipelined, creating or
     *        truncating it.
     *
     * @param[in]     _path        the path.
     * @param[in,out] _source      gives the data, in order.
     * @param[in]     _attributes  for a file it creates, its attributes, or
     *                             NULL.
     * @return DError::none, or the error, as d_sftp_client_put's.
     */
    template<typename Source>
    DError::value put(
        const char*        _path,
        Source&            _source,
        const DAttributes* _attributes = NULL
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_put(&m_client,
                                          _path,
                                          _attributes,
                                          &internal::source_call<Source>,
                                          internal::context_of(_source)));
    }

    /**
     * @brief Uploads a whole file from a const source, pipelined, creating or
     *        truncating it.
     *
     * @param[in] _path        the path.
     * @param[in] _source      gives the data, in order.
     * @param[in] _attributes  for a file it creates, its attributes, or NULL.
     * @return DError::none, or the error, as d_sftp_client_put's.
     */
    template<typename Source>
    DError::value put(
        const char*        _path,
        const Source&      _source,
        const DAttributes* _attributes = NULL
    ) D_NOEXCEPT
    {
        return from_c(::d_sftp_client_put(&m_client,
                                          _path,
                                          _attributes,
                                          &internal::source_call<const Source>,
                                          internal::context_of(_source)));
    }

    /**
     * @brief Uploads a string's bytes as a whole file.
     *
     * @param[in] _path        the path.
     * @param[in] _data        the bytes.
     * @param[in] _attributes  for a file it creates, its attributes, or NULL.
     * @return DError::none, or the error, as d_sftp_client_put's.
     */
    DError::value put(
        const char*        _path,
        const std::string& _data,
        const DAttributes* _attributes = NULL
    ) D_NOEXCEPT
    {
        internal::DStringSource source(_data);

        return put(_path,
                   source,
                   _attributes);
    }

    // a string that is not const binds here: to the template above it would
    // bind more tightly, as a callback
    /**
     * @brief Uploads a non-const string's bytes as a whole file: here, not as a
     *        callback.
     *
     * @param[in] _path        the path.
     * @param[in] _data        the bytes.
     * @param[in] _attributes  for a file it creates, its attributes, or NULL.
     * @return DError::none, or the error, as d_sftp_client_put's.
     */
    DError::value put(
        const char*        _path,
        std::string&       _data,
        const DAttributes* _attributes = NULL
    ) D_NOEXCEPT
    {
        return put(_path,
                   static_cast<const std::string&>(_data),
                   _attributes);
    }

    // value-returning forms - each returns what the reference form writes,
    // or the error, as re_std::expected at every level
    /**
     * @brief Asks for a path's canonical absolute form.
     *
     * @param[in] _path  the path.
     * @return what the reference form writes, or its error.
     */
    re_std::expected<std::string, DError::value> realpath(
        const char* _path
    )
    {
        std::string out;

        return value_or_error(realpath(_path,
                                       out),
                              out);
    }

    /**
     * @brief Reads a path's attributes, following a final link.
     *
     * @param[in] _path  the path.
     * @return what the reference form writes, or its error.
     */
    re_std::expected<DAttributes, DError::value> stat(
        const char* _path
    ) D_NOEXCEPT
    {
        DAttributes out = DAttributes();

        return value_or_error(stat(_path,
                                   out),
                              out);
    }

    /**
     * @brief Reads a path's attributes, not following a final link.
     *
     * @param[in] _path  the path.
     * @return what the reference form writes, or its error.
     */
    re_std::expected<DAttributes, DError::value> lstat(
        const char* _path
    ) D_NOEXCEPT
    {
        DAttributes out = DAttributes();

        return value_or_error(lstat(_path,
                                    out),
                              out);
    }

    /**
     * @brief Reads a symbolic link's target.
     *
     * @param[in] _path  the path.
     * @return what the reference form writes, or its error.
     */
    re_std::expected<std::string, DError::value> readlink(
        const char* _path
    )
    {
        std::string out;

        return value_or_error(readlink(_path,
                                       out),
                              out);
    }

    /**
     * @brief Opens a file with OPEN_* flags.
     *
     * @param[in] _path        the path.
     * @param[in] _flags       OPEN_* flags.
     * @param[in] _attributes  for a file OPEN_CREATE makes, its attributes, or
     *                         NULL.
     * @return the handle, which close_file must close; or the error.
     */
    re_std::expected<DHandle, DError::value> open_file(
        const char*        _path,
        uint32_t           _flags,
        const DAttributes* _attributes = D_NULLPTR
    ) D_NOEXCEPT
    {
        DHandle out = DHandle();

        return value_or_error(open_file(_path,
                                        _flags,
                                        _attributes,
                                        out),
                              out);
    }

    /**
     * @brief Reads up to `_capacity` bytes at an offset.
     *
     * @param[in]  _handle    the handle.
     * @param[in]  _offset    where to read.
     * @param[out] _buffer    where the bytes go.
     * @param[in]  _capacity  its room.
     * @return how many came, or the error: DError::eof past the end.
     */
    re_std::expected<std::size_t, DError::value> read(
        const DHandle& _handle,
        uint64_t       _offset,
        void*          _buffer,
        std::size_t    _capacity
    ) D_NOEXCEPT
    {
        std::size_t count = 0u;

        return value_or_error(read(_handle,
                                   _offset,
                                   _buffer,
                                   _capacity,
                                   count),
                              count);
    }

    /**
     * @brief Reads an open file's attributes.
     *
     * @param[in] _handle  the handle.
     * @return what the reference form writes, or its error.
     */
    re_std::expected<DAttributes, DError::value> fstat(
        const DHandle& _handle
    ) D_NOEXCEPT
    {
        DAttributes out = DAttributes();

        return value_or_error(fstat(_handle,
                                    out),
                              out);
    }

    // state - O(1) reads of the session
    /**
     * @brief Whether a session is open.
     *
     * @return true while one is.
     */
    bool is_open() const D_NOEXCEPT
    {
        return m_client.open;
    }

    /**
     * @brief The protocol version the session speaks.
     *
     * @return 3, once the version exchange is done.
     */
    uint32_t version() const D_NOEXCEPT
    {
        return m_client.version;
    }

    /**
     * @brief The extensions the server announced.
     *
     * @return their D_SFTP_EXT_* bits.
     */
    uint32_t extensions() const D_NOEXCEPT
    {
        return m_client.extensions;
    }

    /**
     * @brief The code of the last status the server sent.
     *
     * @return the code.
     */
    uint32_t status_code() const D_NOEXCEPT
    {
        return m_client.status_code;
    }

    /**
     * @brief The message of the last status the server sent.
     *
     * @return the message, held by the client.
     */
    const char* status_message() const D_NOEXCEPT
    {
        return m_client.status_message;
    }

    /**
     * @brief The connection's error behind ERROR_TRANSPORT and
     *        ERROR_CONNECTION_LOST.
     *
     * @return the dj_net_error.
     */
    ::dj_net_error net_error() const D_NOEXCEPT
    {
        return m_client.net_error;
    }

    /**
     * @brief The client's own channel's status, behind the connection's error.
     *
     * @return the dj_ssh_error.
     */
    ::dj_ssh_error ssh_status() const D_NOEXCEPT
    {
        return m_client.ssh_status;
    }

    /**
     * @brief The dj_sftp_client beneath, for what has no member here.
     *
     * @return the C client, valid as long as this one.
     */
    ::dj_sftp_client& c_client() D_NOEXCEPT
    {
        return m_client;
    }

    /**
     * @brief The dj_sftp_client beneath, read-only.
     *
     * @return the C client, valid as long as this one.
     */
    const ::dj_sftp_client& c_client() const D_NOEXCEPT
    {
        return m_client;
    }

private:
    D_DELETED_FN(DClient(const DClient&))
    D_DELETED_FN(DClient& operator=(const DClient&))

    /**
     * @brief Runs a text-producing call into a string, doubling the room from 4
     *        KiB while the answer does not fit, up to 1 MiB.
     *
     * @param[in]  _call  the C call: realpath or readlink.
     * @param[in]  _path  the path it is given.
     * @param[out] _out   receives the answer, up to its terminator.
     * @return DError::none, or the error the call ended with.
     */
    DError::value text_of(
        text_fn      _call,
        const char*  _path,
        std::string& _out
    )
    {
        std::string    room(4096u,
                            '\0');
        ::dj_sftp_error result = _call(&m_client,
                                       _path,
                                       &room[0],
                                       room.size());

        // a longer answer gets a larger room
        while ( (result == D_SFTP_ERROR_MESSAGE_TOO_LARGE) &&
                (room.size() < 1048576u) )
        {
            room.resize(room.size() * 2u);
            result = _call(&m_client,
                           _path,
                           &room[0],
                           room.size());
        }

        // the answer, up to its terminator
        if (result == D_SFTP_OK)
        {
            _out.assign(room.c_str());
        }

        return from_c(result);
    }

    /**
     * @brief A value on success, the error otherwise.
     *
     * @param[in]     _error  the reference form's error.
     * @param[in,out] _value  the value, swapped in rather than copied.
     * @return the value, or the error.
     */
    template<typename Value>
    static
    re_std::expected<Value, DError::value> value_or_error(
        DError::value _error,
        Value&        _value
    )
    {
        // a failure carries only its error
        if (_error != DError::none)
        {
            return re_std::unexpected<DError::value>(_error);
        }

        re_std::expected<Value, DError::value> result;

        using std::swap;
        swap(*result,
             _value);

        return result;
    }

    ::dj_sftp_client m_client;
};

}  // namespace sftp
}  // namespace net
}  // namespace djinterp

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "sftp_client.hpp: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_SFTP_CLIENT_HPP
