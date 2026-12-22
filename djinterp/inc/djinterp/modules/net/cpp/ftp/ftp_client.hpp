/*******************************************************************************
* djinterp [net]                                                  ftp_client.hpp
*
* The C++ interface to the FTP client.
*   A zero-cost view of ftp_client.h: `client` holds a dj_ftp_client, and each
* member forwards to one C function, inline. The members live in
* internal::DClientBase, over whatever client a class holds, so FTPS's
* client (ftps.hpp) shares them. Callbacks are templates, so any
* functor - or, from C++11, any lambda - serves as a sink or a source with
* no virtual call and no allocation.
*   C++98 is the floor; C++11 only adds: copying is deleted rather than hidden,
* the members are noexcept, and lambdas serve as callbacks. The enumerations
* are scoped in structs at every level (decision 3.4), so ftp::DError::timed_out
* names a value whose type is ftp::DError::value, the same at every level.
*   Errors are values, never exceptions, so the interface works under
* -fno-exceptions. A callback must not throw: the C client beneath it cannot
* unwind, so the trampolines are declared not to throw, and a throw from a
* callback terminates the program.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/ftp/ftp_client.hpp"
*     ftp::DOptions o;
*     o.user("anna").password(secret);
*     ftp::DClient c(o);
*     std::string text;
*     if (c.connect("ftp.example.com") == ftp::DError::none &&
*         c.login() == ftp::DError::none)
*         c.retrieve("/pub/file", text);
*     c.quit();
*   The client closes when destroyed. Any functor, or from C++11 any lambda,
* serves as a sink or source.
*
* OPTIONS
* -------
*   Each client's ftp::DOptions, whose setters chain: user, password and
* account, security and require_security, protection and clear_control,
* data_mode and ignore_pasv_address, verify_peer and verify_host, use_utf8, and
* the three timeouts. They and the security and data modes they take are in a
* header of their own, ftp_client_options.hpp, which this one includes.
*
* CONFIGURATION
* -------------
*   cfg_ftp.h's, through ftp_client.h. Where D_INTERNAL_NET_HAS_INT64 is 0, with
* no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/ftp/ftp_client.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Errors
         1.  DError
         2.  Conversions
2.  CLIENT
    ------
    1.  Callbacks
         1.  internal::DStringSink
         2.  internal::DStringSource
         3.  internal::context_of
         4.  internal::sink_call
         5.  internal::source_call
    2.  Sessions
         1.  internal::DClientBase
         2.  DClient
*/

#ifndef DJINTERP_NET_FTP_CLIENT_HPP
#define DJINTERP_NET_FTP_CLIENT_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memcpy
#include <string>   // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"             // DIoError; dj_net_error, through it
#include "../../c/ftp/ftp_client.h"      // the C client
#include "../../c/ftp/ftp_command.h"     // dj_ftp_command
#include "../../c/ftp/ftp_common.h"      // dj_ftp_error, d_ftp_error_string
#include "../../c/ftp/ftp_listing.h"     // dj_ftp_listing_format
#include "../../c/ftp/ftp_options.h"     // dj_ftp_options, dj_ftp_data_mode
#include "../../c/ftp/ftp_reply.h"       // dj_ftp_reply
#include "../../c/ftp/ftp_security.h"    // dj_ftp_security, dj_ftp_protection
#include "../../c/ftp/ftp_transfer.h"    // dj_ftp_data_type
#include "./ftp_client_options.hpp"      // DOptions, DSecurity, DDataMode
#include "../../c/net_common.h"          // D_INTERNAL_NET_HAS_INT64
#include "../../config/c/cfg_net.h"      // D_INTERNAL_NET_REQUIRE_BACKENDS
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // uint16_t, uint32_t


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
namespace ftp
{


//==============================================================================
// 1.  VOCABULARY
//==============================================================================
// each enumeration is scoped in a struct at every level (decision 3.4): the
// enumerators are spelled type::enumerator, the type is type::value, and
// each value is its C counterpart's.

// 1.1    Errors
//------------------------------------------------------------------------------
// 1.1.1
// DError
//   enum: why an operation failed; `none` is success. The values are
// dj_ftp_error's, whose documentation in ftp_common.h describes each.
struct DError
{
    enum value
    {
        none                 = D_FTP_OK,
        invalid_argument     = D_FTP_ERROR_INVALID_ARGUMENT,
        buffer_too_small     = D_FTP_ERROR_BUFFER_TOO_SMALL,
        malformed            = D_FTP_ERROR_MALFORMED,
        unsupported          = D_FTP_ERROR_UNSUPPORTED,
        out_of_memory        = D_FTP_ERROR_OUT_OF_MEMORY,
        resolve              = D_FTP_ERROR_RESOLVE,
        connect              = D_FTP_ERROR_CONNECT,
        timed_out            = D_FTP_ERROR_TIMED_OUT,
        closed               = D_FTP_ERROR_CLOSED,
        tls                  = D_FTP_ERROR_TLS,
        service_unavailable  = D_FTP_ERROR_SERVICE_UNAVAILABLE,
        data_connection      = D_FTP_ERROR_DATA_CONNECTION,
        transfer_aborted     = D_FTP_ERROR_TRANSFER_ABORTED,
        file_unavailable     = D_FTP_ERROR_FILE_UNAVAILABLE,
        local_error          = D_FTP_ERROR_LOCAL_ERROR,
        insufficient_storage = D_FTP_ERROR_INSUFFICIENT_STORAGE,
        command_unrecognized = D_FTP_ERROR_COMMAND_UNRECOGNIZED,
        syntax               = D_FTP_ERROR_SYNTAX,
        not_implemented      = D_FTP_ERROR_NOT_IMPLEMENTED,
        bad_sequence         = D_FTP_ERROR_BAD_SEQUENCE,
        protocol_unsupported = D_FTP_ERROR_PROTOCOL_UNSUPPORTED,
        login_denied         = D_FTP_ERROR_LOGIN_DENIED,
        account_required     = D_FTP_ERROR_ACCOUNT_REQUIRED,
        page_type_unknown    = D_FTP_ERROR_PAGE_TYPE_UNKNOWN,
        name_not_allowed     = D_FTP_ERROR_NAME_NOT_ALLOWED,
        security             = D_FTP_ERROR_SECURITY,
        rejected             = D_FTP_ERROR_REJECTED,
        unexpected_reply     = D_FTP_ERROR_UNEXPECTED_REPLY,
        unknown              = D_FTP_ERROR_UNKNOWN
    };
};

// 1.1.2
// Conversions
//   to_c and from_c cross to and from dj_ftp_error; error_string describes
// an error in a short static English phrase; to_net gives the DIoError it
// maps to, by the rules net.h gives with dj_net_error.
/**
 * @brief An error under its C name.
 *
 * @param[in] _error  the error.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
::dj_ftp_error
to_c(
    DError::value _error
) D_NOEXCEPT
{
    return static_cast< ::dj_ftp_error>(static_cast<int>(_error));
}

/**
 * @brief A C error under its C++ name.
 *
 * @param[in] _error  the error.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
DError::value
from_c(
    ::dj_ftp_error _error
) D_NOEXCEPT
{
    return static_cast<DError::value>(_error);
}

/**
 * @brief Describes an error in a short, static English phrase.
 *
 * @param[in] _error  the error.
 * @return the phrase; never NULL.
 */
inline
const char*
error_string(
    DError::value _error
) D_NOEXCEPT
{
    return ::d_ftp_error_string(to_c(_error));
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
    return net::from_c(::d_ftp_error_to_net(to_c(_error)));
}


//==============================================================================
// 2.  CLIENT
//==============================================================================

// 2.1    Callbacks
//------------------------------------------------------------------------------
// A sink is called as `error sink(const char* data, std::size_t size)` for
// each piece of a download, and returns DError::none to continue; a source
// as `error source(char* buffer, std::size_t capacity, std::size_t& size)`,
// setting `size` to the bytes it wrote and 0 at the end of the data. The
// trampolines below adapt either to the C client's callbacks. Each member
// taking one has a `const` overload too, so a callback written in place -
// a temporary functor, or an unnamed lambda - binds as well as a named one.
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
     *        written through; const is restored by the trampoline's Sink.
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
    //   function: the dj_ftp_sink_fn for a Sink, whose address is the context;
    // Sink may be const-qualified.
    /**
     * @brief The dj_ftp_sink_fn for a Sink, whose address is the context.
     *
     * @param[in] _context  the Sink, which may be const.
     * @param[in] _data     the bytes.
     * @param[in] _size     how many.
     * @return the Sink's error, as C's.
     */
    template<typename Sink>
    ::dj_ftp_error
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
    //   function: the dj_ftp_source_fn for a Source, whose address is the
    // context; Source may be const-qualified.
    /**
     * @brief The dj_ftp_source_fn for a Source, whose address is the context.
     *
     * @param[in]  _context   the Source, which may be const.
     * @param[out] _buffer    takes the next bytes.
     * @param[in]  _capacity  its room.
     * @param[out] _out_size  how many it took, 0 at the end.
     * @return the Source's error, as C's.
     */
    template<typename Source>
    ::dj_ftp_error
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

}  // namespace internal

// 2.2    Sessions
//------------------------------------------------------------------------------
namespace internal
{

// 2.2.1
// internal::DClientBase
//   class template: the members of a client session - connect, login, then
// commands and transfers, then quit - over the dj_ftp_client that Derived's
// c_client() gives. Every member blocks, as the C client does, and reports
// its outcome as an error. ftp::DClient derives from it, and so does FTPS's.
template<typename Derived>
class DClientBase
{
public:
    /**
     * @brief Connects and reads the greeting, securing the control connection
     *        as the options ask.
     *
     * @param[in] _host  the host.
     * @param[in] _port  the port; 0 picks 21, or 990 for implicit security.
     * @return DError::none, or the error, as d_ftp_client_connect's.
     */
    DError::value connect(
        const char* _host,
        uint16_t    _port = 0u
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_connect(&this->c(),
                                             _host,
                                             _port));
    }

    /**
     * @brief Connects and reads the greeting, securing the control connection
     *        as the options ask.
     *
     * @param[in] _host  the host.
     * @param[in] _port  the port; 0 picks 21, or 990 for implicit security.
     * @return DError::none, or the error, as d_ftp_client_connect's.
     */
    DError::value connect(
        const std::string& _host,
        uint16_t           _port = 0u
    ) D_NOEXCEPT
    {
        return connect(_host.c_str(),
                       _port);
    }

    /**
     * @brief Logs in: USER, PASS and ACCT as asked; secured, PBSZ and PROT.
     *
     * @return DError::none, or the error, as d_ftp_client_login's.
     */
    DError::value login() D_NOEXCEPT
    {
        return from_c(::d_ftp_client_login(&this->c()));
    }

    /**
     * @brief Sends one command that neither changes the session's state nor
     *        opens a data connection: CWD, MKD, DELE, SIZE, MDTM, NOOP and the
     *        like.
     *
     * @param[in] _command   the command.
     * @param[in] _argument  its argument, or NULL.
     * @return DError::none, or the error, as d_ftp_client_command's.
     */
    DError::value command(
        ::dj_ftp_command _command,
        const char*      _argument = NULL
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_command(&this->c(),
                                             _command,
                                             _argument));
    }

    /**
     * @brief Downloads a file into a sink.
     *
     * @param[in]     _path  the file's path.
     * @param[in,out] _sink  takes the data, in order.
     * @return DError::none, or the error, as d_ftp_client_retrieve's.
     */
    template<typename Sink>
    DError::value retrieve(
        const char* _path,
        Sink&       _sink
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_retrieve(&this->c(),
                                              _path,
                                              &internal::sink_call<Sink>,
                                              internal::context_of(_sink)));
    }

    /**
     * @brief Downloads a file into a const sink.
     *
     * @param[in] _path  the file's path.
     * @param[in] _sink  takes the data, in order.
     * @return DError::none, or the error, as d_ftp_client_retrieve's.
     */
    template<typename Sink>
    DError::value retrieve(
        const char* _path,
        const Sink& _sink
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_retrieve(&this->c(),
                                              _path,
                                              &internal::sink_call<const Sink>,
                                              internal::context_of(_sink)));
    }

    /**
     * @brief Downloads a file onto the end of a string.
     *
     * @param[in]     _path  the file's path.
     * @param[in,out] _out   appended to.
     * @return DError::none, or the error, as d_ftp_client_retrieve's.
     */
    DError::value retrieve(
        const char*  _path,
        std::string& _out
    ) D_NOEXCEPT
    {
        internal::DStringSink sink(_out);

        return retrieve(_path,
                        sink);
    }

    /**
     * @brief Uploads a file from a source.
     *
     * @param[in]     _path    the file's path.
     * @param[in,out] _source  gives the data, in order.
     * @return DError::none, or the error, as d_ftp_client_store's.
     */
    template<typename Source>
    DError::value store(
        const char* _path,
        Source&     _source
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_store(&this->c(),
                                           _path,
                                           &internal::source_call<Source>,
                                           internal::context_of(_source)));
    }

    /**
     * @brief Uploads a file from a const source.
     *
     * @param[in] _path    the file's path.
     * @param[in] _source  gives the data, in order.
     * @return DError::none, or the error, as d_ftp_client_store's.
     */
    template<typename Source>
    DError::value store(
        const char*   _path,
        const Source& _source
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_store(&this->c(),
                                           _path,
                                           &internal::source_call<const Source>,
                                           internal::context_of(_source)));
    }

    /**
     * @brief Uploads a string's bytes as a file.
     *
     * @param[in] _path  the file's path.
     * @param[in] _data  the bytes.
     * @return DError::none, or the error, as d_ftp_client_store's.
     */
    DError::value store(
        const char*        _path,
        const std::string& _data
    ) D_NOEXCEPT
    {
        internal::DStringSource source(_data);

        return store(_path,
                     source);
    }

    // a string that is not const binds here: to the template above it would
    // bind more tightly, as a callback
    /**
     * @brief Uploads a non-const string's bytes as a file: here, not as a
     *        callback.
     *
     * @param[in] _path  the file's path.
     * @param[in] _data  the bytes.
     * @return DError::none, or the error, as d_ftp_client_store's.
     */
    DError::value store(
        const char*  _path,
        std::string& _data
    ) D_NOEXCEPT
    {
        return store(_path,
                     static_cast<const std::string&>(_data));
    }

    /**
     * @brief Lists a directory into a sink.
     *
     * @param[in]     _path        the directory's path, or NULL.
     * @param[in,out] _sink        takes the listing, in order.
     * @param[out]    _out_format  the format chosen, MLSD where FEAT offered
     *                             it, LIST otherwise; may be NULL.
     * @return DError::none, or the error, as d_ftp_client_list's.
     */
    template<typename Sink>
    DError::value list(
        const char*              _path,
        Sink&                    _sink,
        ::dj_ftp_listing_format* _out_format = NULL
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_list(&this->c(),
                                          _path,
                                          &internal::sink_call<Sink>,
                                          internal::context_of(_sink),
                                          _out_format));
    }

    /**
     * @brief Lists a directory into a const sink.
     *
     * @param[in]  _path        the directory's path, or NULL.
     * @param[in]  _sink        takes the listing, in order.
     * @param[out] _out_format  the format chosen, MLSD where FEAT offered it,
     *                          LIST otherwise; may be NULL.
     * @return DError::none, or the error, as d_ftp_client_list's.
     */
    template<typename Sink>
    DError::value list(
        const char*              _path,
        const Sink&              _sink,
        ::dj_ftp_listing_format* _out_format = NULL
    ) D_NOEXCEPT
    {
        return from_c(::d_ftp_client_list(&this->c(),
                                          _path,
                                          &internal::sink_call<const Sink>,
                                          internal::context_of(_sink),
                                          _out_format));
    }

    /**
     * @brief Lists a directory onto the end of a string.
     *
     * @param[in]     _path        the directory's path, or NULL.
     * @param[in,out] _out         appended to.
     * @param[out]    _out_format  the format chosen, MLSD where FEAT offered
     *                             it, LIST otherwise; may be NULL.
     * @return DError::none, or the error, as d_ftp_client_list's.
     */
    DError::value list(
        const char*              _path,
        std::string&             _out,
        ::dj_ftp_listing_format* _out_format = NULL
    ) D_NOEXCEPT
    {
        internal::DStringSink sink(_out);

        return list(_path,
                    sink,
                    _out_format);
    }

    /**
     * @brief Sends QUIT, then closes every connection in order.
     *
     * @return DError::none, or the error, as d_ftp_client_quit's.
     */
    DError::value quit() D_NOEXCEPT
    {
        return from_c(::d_ftp_client_quit(&this->c()));
    }

    /**
     * @brief Closes every connection, sending nothing.
     */
    void close() D_NOEXCEPT
    {
        ::d_ftp_client_close(&this->c());

        return;
    }

    // state - O(1) reads of the session
    /**
     * @brief Whether the control connection is up.
     *
     * @return true while it is.
     */
    bool connected() const D_NOEXCEPT
    {
        return this->c().connected;
    }

    /**
     * @brief Whether the login was accepted.
     *
     * @return true once it was.
     */
    bool logged_in() const D_NOEXCEPT
    {
        return this->c().logged_in;
    }

    /**
     * @brief The last reply's code.
     *
     * @return the code.
     */
    unsigned reply_code() const D_NOEXCEPT
    {
        return this->c().reply.code;
    }

    /**
     * @brief The last reply's text.
     *
     * @return a copy of the text.
     */
    std::string reply_text() const
    {
        return std::string(this->c().reply.text.data,
                           this->c().reply.text.length);
    }

    /**
     * @brief The last reply, as the C kernel read it.
     *
     * @return the reply, valid until the next command.
     */
    const ::dj_ftp_reply& reply() const D_NOEXCEPT
    {
        return this->c().reply;
    }

    /**
     * @brief The features the server announced.
     *
     * @return their D_FTP_FEATURE_* bits.
     */
    uint32_t features() const D_NOEXCEPT
    {
        return this->c().features;
    }

    /**
     * @brief The data protection in force.
     *
     * @return the level.
     */
    ftp::DProtection::value protection() const D_NOEXCEPT
    {
        return from_c(this->c().protection);
    }

    /**
     * @brief Whether the control connection runs over TLS.
     *
     * @return true when it does.
     */
    bool control_secured() const D_NOEXCEPT
    {
        return this->c().control.secured;
    }

    /**
     * @brief The security layer's status for the last ERROR_TLS.
     *
     * @return the status; 0 for none.
     */
    int32_t security_status() const D_NOEXCEPT
    {
        return this->c().security_status;
    }

    /**
     * @brief The connection's error behind the last transport failure.
     *
     * @return the dj_net_error.
     */
    ::dj_net_error net_error() const D_NOEXCEPT
    {
        return this->c().net_error;
    }

protected:
    /**
     * @brief Makes the base of a client; the derived class owns the C client.
     */
    DClientBase() D_NOEXCEPT
    {}

    /**
     * @brief Destroys the base; the derived class closes the C client.
     */
    ~DClientBase()
    {}

    /**
     * @brief The C client beneath, the derived class's.
     *
     * @return the C client.
     */
    ::dj_ftp_client& c() D_NOEXCEPT
    {
        return static_cast<Derived*>(this)->c_client();
    }

    /**
     * @brief The C client beneath, the derived class's, read-only.
     *
     * @return the C client.
     */
    const ::dj_ftp_client& c() const D_NOEXCEPT
    {
        return static_cast<const Derived*>(this)->c_client();
    }
};

}  // namespace internal

// 2.2.2
// DClient
//   class: a plain FTP session, its members internal::DClientBase's; the
// destructor closes whatever is open, sending nothing. The C client holds
// pointers into itself, so a client can be neither copied nor moved: hold
// it where it is made, or on the heap. FTPS is ftps::DClient's (ftps.hpp).
class DClient : public internal::DClientBase<DClient>
{
public:
    /**
     * @brief Makes a closed client with the kernel's default options.
     */
    DClient() D_NOEXCEPT
    {
        ::d_ftp_client_init(&m_client,
                            NULL);
    }

    /**
     * @brief Makes a closed client with the options.
     *
     * @param[in] _options  the options, copied.
     */
    explicit
    DClient(
        const ftp::DOptions& _options
    ) D_NOEXCEPT
    {
        ::d_ftp_client_init(&m_client,
                            &_options.c_options());
    }

    /**
     * @brief Closes every connection, if any is open.
     */
    ~DClient()
    {
        ::d_ftp_client_close(&m_client);
    }

    /**
     * @brief The dj_ftp_client beneath, for what has no member here.
     *
     * @return the C client, valid as long as this one.
     */
    ::dj_ftp_client& c_client() D_NOEXCEPT
    {
        return m_client;
    }

    /**
     * @brief The dj_ftp_client beneath, read-only.
     *
     * @return the C client, valid as long as this one.
     */
    const ::dj_ftp_client& c_client() const D_NOEXCEPT
    {
        return m_client;
    }

private:
    D_DELETED_FN(DClient(const DClient&))
    D_DELETED_FN(DClient& operator=(const DClient&))

    ::dj_ftp_client m_client;
};

}  // namespace ftp
}  // namespace net
}  // namespace djinterp

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "ftp_client.hpp: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_FTP_CLIENT_HPP
