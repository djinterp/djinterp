/*******************************************************************************
* re_std [system_error]                                                 errc.hpp
*
* the errc scoped enumeration (re-export), and a class in its place at C++98:
*   errc is a C++11 scoped enumeration whose enumerators mirror the POSIX
*   errno constants and which is the canonical error_code_enum recognised by
*   make_error_code. The runtime's category machinery is written for std's, so
*   from C++11 re_std re-exports std::errc.
*
*   AT C++98 IT IS A CLASS around an enumeration, for <charconv>, whose results
* hold one: errc::invalid_argument, a comparison, a switch and errc(), which
* means no error, are written as they are above. An enumerator is there where
* <cerrno> has its number, as in the standard libraries; value_too_large always.
*
* HOW TO USE
* ----------
*   Include this header for re_std::errc, part of re_std's <system_error>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/system_error/errc.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_SYSTEM_ERROR_ERRC_HPP
#define RE_STD_SYSTEM_ERROR_ERRC_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <system_error>  // errc


namespace re_std
{

    // errc
    //   enum: identity-preserving re-export of the std::errc scoped enum.
    using ::std::errc;

}  // re_std

#else

// std
#include <cerrno>  // EINVAL, ERANGE and the rest

namespace re_std
{

// errc
//   class: std's enumeration of the same name, as C++98 can write it.
class errc
{
public:
    // code
    //   enum: the errors, by the numbers <cerrno> gives them.
    enum code
    {
#ifdef EAFNOSUPPORT
        address_family_not_supported = EAFNOSUPPORT,
#endif
#ifdef EADDRINUSE
        address_in_use = EADDRINUSE,
#endif
#ifdef EADDRNOTAVAIL
        address_not_available = EADDRNOTAVAIL,
#endif
#ifdef EISCONN
        already_connected = EISCONN,
#endif
#ifdef E2BIG
        argument_list_too_long = E2BIG,
#endif
#ifdef EDOM
        argument_out_of_domain = EDOM,
#endif
#ifdef EFAULT
        bad_address = EFAULT,
#endif
#ifdef EBADF
        bad_file_descriptor = EBADF,
#endif
#ifdef EBADMSG
        bad_message = EBADMSG,
#endif
#ifdef EPIPE
        broken_pipe = EPIPE,
#endif
#ifdef ECONNABORTED
        connection_aborted = ECONNABORTED,
#endif
#ifdef EALREADY
        connection_already_in_progress = EALREADY,
#endif
#ifdef ECONNREFUSED
        connection_refused = ECONNREFUSED,
#endif
#ifdef ECONNRESET
        connection_reset = ECONNRESET,
#endif
#ifdef EXDEV
        cross_device_link = EXDEV,
#endif
#ifdef EDESTADDRREQ
        destination_address_required = EDESTADDRREQ,
#endif
#ifdef EBUSY
        device_or_resource_busy = EBUSY,
#endif
#ifdef ENOTEMPTY
        directory_not_empty = ENOTEMPTY,
#endif
#ifdef ENOEXEC
        executable_format_error = ENOEXEC,
#endif
#ifdef EEXIST
        file_exists = EEXIST,
#endif
#ifdef EFBIG
        file_too_large = EFBIG,
#endif
#ifdef ENAMETOOLONG
        filename_too_long = ENAMETOOLONG,
#endif
#ifdef ENOSYS
        function_not_supported = ENOSYS,
#endif
#ifdef EHOSTUNREACH
        host_unreachable = EHOSTUNREACH,
#endif
#ifdef EIDRM
        identifier_removed = EIDRM,
#endif
#ifdef EILSEQ
        illegal_byte_sequence = EILSEQ,
#endif
#ifdef ENOTTY
        inappropriate_io_control_operation = ENOTTY,
#endif
#ifdef EINTR
        interrupted = EINTR,
#endif
#ifdef EINVAL
        invalid_argument = EINVAL,
#endif
#ifdef ESPIPE
        invalid_seek = ESPIPE,
#endif
#ifdef EIO
        io_error = EIO,
#endif
#ifdef EISDIR
        is_a_directory = EISDIR,
#endif
#ifdef EMSGSIZE
        message_size = EMSGSIZE,
#endif
#ifdef ENETDOWN
        network_down = ENETDOWN,
#endif
#ifdef ENETRESET
        network_reset = ENETRESET,
#endif
#ifdef ENETUNREACH
        network_unreachable = ENETUNREACH,
#endif
#ifdef ENOBUFS
        no_buffer_space = ENOBUFS,
#endif
#ifdef ECHILD
        no_child_process = ECHILD,
#endif
#ifdef ENOLINK
        no_link = ENOLINK,
#endif
#ifdef ENOLCK
        no_lock_available = ENOLCK,
#endif
#ifdef ENODATA
        no_message_available = ENODATA,
#endif
#ifdef ENOMSG
        no_message = ENOMSG,
#endif
#ifdef ENOPROTOOPT
        no_protocol_option = ENOPROTOOPT,
#endif
#ifdef ENOSPC
        no_space_on_device = ENOSPC,
#endif
#ifdef ENOSR
        no_stream_resources = ENOSR,
#endif
#ifdef ENXIO
        no_such_device_or_address = ENXIO,
#endif
#ifdef ENODEV
        no_such_device = ENODEV,
#endif
#ifdef ENOENT
        no_such_file_or_directory = ENOENT,
#endif
#ifdef ESRCH
        no_such_process = ESRCH,
#endif
#ifdef ENOTDIR
        not_a_directory = ENOTDIR,
#endif
#ifdef ENOTSOCK
        not_a_socket = ENOTSOCK,
#endif
#ifdef ENOSTR
        not_a_stream = ENOSTR,
#endif
#ifdef ENOTCONN
        not_connected = ENOTCONN,
#endif
#ifdef ENOMEM
        not_enough_memory = ENOMEM,
#endif
#ifdef ENOTSUP
        not_supported = ENOTSUP,
#endif
#ifdef ECANCELED
        operation_canceled = ECANCELED,
#endif
#ifdef EINPROGRESS
        operation_in_progress = EINPROGRESS,
#endif
#ifdef EPERM
        operation_not_permitted = EPERM,
#endif
#ifdef EOPNOTSUPP
        operation_not_supported = EOPNOTSUPP,
#endif
#ifdef EWOULDBLOCK
        operation_would_block = EWOULDBLOCK,
#endif
#ifdef EOWNERDEAD
        owner_dead = EOWNERDEAD,
#endif
#ifdef EACCES
        permission_denied = EACCES,
#endif
#ifdef EPROTO
        protocol_error = EPROTO,
#endif
#ifdef EPROTONOSUPPORT
        protocol_not_supported = EPROTONOSUPPORT,
#endif
#ifdef EROFS
        read_only_file_system = EROFS,
#endif
#ifdef EDEADLK
        resource_deadlock_would_occur = EDEADLK,
#endif
#ifdef EAGAIN
        resource_unavailable_try_again = EAGAIN,
#endif
#ifdef ERANGE
        result_out_of_range = ERANGE,
#endif
#ifdef ENOTRECOVERABLE
        state_not_recoverable = ENOTRECOVERABLE,
#endif
#ifdef ETIME
        stream_timeout = ETIME,
#endif
#ifdef ETXTBSY
        text_file_busy = ETXTBSY,
#endif
#ifdef ETIMEDOUT
        timed_out = ETIMEDOUT,
#endif
#ifdef ENFILE
        too_many_files_open_in_system = ENFILE,
#endif
#ifdef EMFILE
        too_many_files_open = EMFILE,
#endif
#ifdef EMLINK
        too_many_links = EMLINK,
#endif
#ifdef ELOOP
        too_many_symbolic_link_levels = ELOOP,
#endif
#ifdef EPROTOTYPE
        wrong_protocol_type = EPROTOTYPE,
#endif
#ifdef EOVERFLOW
        value_too_large = EOVERFLOW
#else
        value_too_large = 132
#endif
    };

    /**
     * @brief Makes the value that means no error.
     */
    errc()
        : m_code(static_cast<code>(0))
    {}

    /**
     * @brief Makes the value of an error.
     *
     * @param[in] _code  the error.
     */
    errc(
        code _code
    )
        : m_code(_code)
    {}

    /**
     * @brief Gives the error, for a comparison or a switch.
     *
     * @return the error; 0 for none.
     */
    operator code() const
    {
        return m_code;
    }

private:
    code m_code;
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SYSTEM_ERROR_ERRC_HPP
