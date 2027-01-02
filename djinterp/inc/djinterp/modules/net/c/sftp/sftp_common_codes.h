/*******************************************************************************
* djinterp [net]                                             sftp_common_codes.h
*
* The values of sftp_common.h's enums, as #defines: dj_sftp_packet_type,
* dj_sftp_status_code, dj_sftp_open_flag, dj_sftp_extension, dj_sftp_error.
* Each value is defined and commented here and nowhere else: sftp_common.h's
* enums take their values from these names. This file includes nothing and
* defines nothing but these names, each ending in _V, so a program can take
* every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/sftp/sftp_common_codes.h"
*     if (value == D_SFTP_FXP_INIT_V)
*         ...
*   or include sftp_common.h, which includes this file.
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/sftp/sftp_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_sftp_packet_type
    -------------------
    1.  D_SFTP_FXP_INIT_V
    2.  D_SFTP_FXP_VERSION_V
    3.  D_SFTP_FXP_OPEN_V
    4.  D_SFTP_FXP_CLOSE_V
    5.  D_SFTP_FXP_READ_V
    6.  D_SFTP_FXP_WRITE_V
    7.  D_SFTP_FXP_LSTAT_V
    8.  D_SFTP_FXP_FSTAT_V
    9.  D_SFTP_FXP_SETSTAT_V
    10. D_SFTP_FXP_FSETSTAT_V
    11. D_SFTP_FXP_OPENDIR_V
    12. D_SFTP_FXP_READDIR_V
    13. D_SFTP_FXP_REMOVE_V
    14. D_SFTP_FXP_MKDIR_V
    15. D_SFTP_FXP_RMDIR_V
    16. D_SFTP_FXP_REALPATH_V
    17. D_SFTP_FXP_STAT_V
    18. D_SFTP_FXP_RENAME_V
    19. D_SFTP_FXP_READLINK_V
    20. D_SFTP_FXP_SYMLINK_V
    21. D_SFTP_FXP_STATUS_V
    22. D_SFTP_FXP_HANDLE_V
    23. D_SFTP_FXP_DATA_V
    24. D_SFTP_FXP_NAME_V
    25. D_SFTP_FXP_ATTRS_V
    26. D_SFTP_FXP_EXTENDED_V
    27. D_SFTP_FXP_EXTENDED_REPLY_V
2.  dj_sftp_status_code
    -------------------
    1.  D_SFTP_FX_OK_V
    2.  D_SFTP_FX_EOF_V
    3.  D_SFTP_FX_NO_SUCH_FILE_V
    4.  D_SFTP_FX_PERMISSION_DENIED_V
    5.  D_SFTP_FX_FAILURE_V
    6.  D_SFTP_FX_BAD_MESSAGE_V
    7.  D_SFTP_FX_NO_CONNECTION_V
    8.  D_SFTP_FX_CONNECTION_LOST_V
    9.  D_SFTP_FX_OP_UNSUPPORTED_V
3.  dj_sftp_open_flag
    -----------------
    1.  D_SFTP_OPEN_READ_V
    2.  D_SFTP_OPEN_WRITE_V
    3.  D_SFTP_OPEN_APPEND_V
    4.  D_SFTP_OPEN_CREATE_V
    5.  D_SFTP_OPEN_TRUNCATE_V
    6.  D_SFTP_OPEN_EXCLUSIVE_V
4.  dj_sftp_extension
    -----------------
    1.  D_SFTP_EXT_POSIX_RENAME_V
    2.  D_SFTP_EXT_STATVFS_V
    3.  D_SFTP_EXT_FSTATVFS_V
    4.  D_SFTP_EXT_HARDLINK_V
    5.  D_SFTP_EXT_FSYNC_V
    6.  D_SFTP_EXT_LSETSTAT_V
    7.  D_SFTP_EXT_LIMITS_V
    8.  D_SFTP_EXT_EXPAND_PATH_V
5.  dj_sftp_error
    -------------
    1.  D_SFTP_OK_V
    2.  D_SFTP_ERROR_EOF_V
    3.  D_SFTP_ERROR_NO_SUCH_FILE_V
    4.  D_SFTP_ERROR_PERMISSION_DENIED_V
    5.  D_SFTP_ERROR_FAILURE_V
    6.  D_SFTP_ERROR_BAD_MESSAGE_V
    7.  D_SFTP_ERROR_NO_CONNECTION_V
    8.  D_SFTP_ERROR_CONNECTION_LOST_V
    9.  D_SFTP_ERROR_UNSUPPORTED_V
    10. D_SFTP_ERROR_INVALID_ARGUMENT_V
    11. D_SFTP_ERROR_OUT_OF_MEMORY_V
    12. D_SFTP_ERROR_PROTOCOL_V
    13. D_SFTP_ERROR_VERSION_V
    14. D_SFTP_ERROR_TRANSPORT_V
    15. D_SFTP_ERROR_STATE_V
    16. D_SFTP_ERROR_MESSAGE_TOO_LARGE_V
*/

#ifndef DJINTERP_C_NET_SFTP_COMMON_CODES_H
#define DJINTERP_C_NET_SFTP_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_sftp_packet_type
//==============================================================================
// dj_sftp_packet_type's values (sftp_common.h, 2.1.1).

// 1.1
// D_SFTP_FXP_INIT_V
//   value: SSH_FXP_INIT: the client's first packet, with its version
// (draft-ietf-secsh-filexfer-02, 4).
#define D_SFTP_FXP_INIT_V            1

// 1.2
// D_SFTP_FXP_VERSION_V
//   value: SSH_FXP_VERSION: the server's answer to INIT, with its version and
// extensions (draft-ietf-secsh-filexfer-02, 4).
#define D_SFTP_FXP_VERSION_V         2

// 1.3
// D_SFTP_FXP_OPEN_V
//   value: SSH_FXP_OPEN: open or create a file (draft-ietf-secsh-filexfer-02,
// 6.3).
#define D_SFTP_FXP_OPEN_V            3

// 1.4
// D_SFTP_FXP_CLOSE_V
//   value: SSH_FXP_CLOSE: close a file or directory handle
// (draft-ietf-secsh-filexfer-02, 6.3).
#define D_SFTP_FXP_CLOSE_V           4

// 1.5
// D_SFTP_FXP_READ_V
//   value: SSH_FXP_READ: read from an open file (draft-ietf-secsh-filexfer-02,
// 6.4).
#define D_SFTP_FXP_READ_V            5

// 1.6
// D_SFTP_FXP_WRITE_V
//   value: SSH_FXP_WRITE: write to an open file (draft-ietf-secsh-filexfer-02,
// 6.4).
#define D_SFTP_FXP_WRITE_V           6

// 1.7
// D_SFTP_FXP_LSTAT_V
//   value: SSH_FXP_LSTAT: a file's attributes, not following a symbolic link
// (draft-ietf-secsh-filexfer-02, 6.8).
#define D_SFTP_FXP_LSTAT_V           7

// 1.8
// D_SFTP_FXP_FSTAT_V
//   value: SSH_FXP_FSTAT: an open file's attributes
// (draft-ietf-secsh-filexfer-02, 6.8).
#define D_SFTP_FXP_FSTAT_V           8

// 1.9
// D_SFTP_FXP_SETSTAT_V
//   value: SSH_FXP_SETSTAT: set a file's attributes
// (draft-ietf-secsh-filexfer-02, 6.9).
#define D_SFTP_FXP_SETSTAT_V         9

// 1.10
// D_SFTP_FXP_FSETSTAT_V
//   value: SSH_FXP_FSETSTAT: set an open file's attributes
// (draft-ietf-secsh-filexfer-02, 6.9).
#define D_SFTP_FXP_FSETSTAT_V        10

// 1.11
// D_SFTP_FXP_OPENDIR_V
//   value: SSH_FXP_OPENDIR: open a directory to read its names
// (draft-ietf-secsh-filexfer-02, 6.7).
#define D_SFTP_FXP_OPENDIR_V         11

// 1.12
// D_SFTP_FXP_READDIR_V
//   value: SSH_FXP_READDIR: the next names of an open directory
// (draft-ietf-secsh-filexfer-02, 6.7).
#define D_SFTP_FXP_READDIR_V         12

// 1.13
// D_SFTP_FXP_REMOVE_V
//   value: SSH_FXP_REMOVE: remove a file (draft-ietf-secsh-filexfer-02, 6.5).
#define D_SFTP_FXP_REMOVE_V          13

// 1.14
// D_SFTP_FXP_MKDIR_V
//   value: SSH_FXP_MKDIR: make a directory (draft-ietf-secsh-filexfer-02,
// 6.6).
#define D_SFTP_FXP_MKDIR_V           14

// 1.15
// D_SFTP_FXP_RMDIR_V
//   value: SSH_FXP_RMDIR: remove a directory (draft-ietf-secsh-filexfer-02,
// 6.6).
#define D_SFTP_FXP_RMDIR_V           15

// 1.16
// D_SFTP_FXP_REALPATH_V
//   value: SSH_FXP_REALPATH: a path made canonical and absolute
// (draft-ietf-secsh-filexfer-02, 6.11).
#define D_SFTP_FXP_REALPATH_V        16

// 1.17
// D_SFTP_FXP_STAT_V
//   value: SSH_FXP_STAT: a file's attributes, following symbolic links
// (draft-ietf-secsh-filexfer-02, 6.8).
#define D_SFTP_FXP_STAT_V            17

// 1.18
// D_SFTP_FXP_RENAME_V
//   value: SSH_FXP_RENAME: rename a file; an existing target is an error
// (draft-ietf-secsh-filexfer-02, 6.5).
#define D_SFTP_FXP_RENAME_V          18

// 1.19
// D_SFTP_FXP_READLINK_V
//   value: SSH_FXP_READLINK: the target of a symbolic link
// (draft-ietf-secsh-filexfer-02, 6.10).
#define D_SFTP_FXP_READLINK_V        19

// 1.20
// D_SFTP_FXP_SYMLINK_V
//   value: SSH_FXP_SYMLINK: make a symbolic link; OpenSSH's server takes the
// two paths in the other order, as its PROTOCOL file says
// (draft-ietf-secsh-filexfer-02, 6.10).
#define D_SFTP_FXP_SYMLINK_V         20

// 1.21
// D_SFTP_FXP_STATUS_V
//   value: SSH_FXP_STATUS: the server's reply with a status code and message
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FXP_STATUS_V          101

// 1.22
// D_SFTP_FXP_HANDLE_V
//   value: SSH_FXP_HANDLE: the server's reply with a handle
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FXP_HANDLE_V          102

// 1.23
// D_SFTP_FXP_DATA_V
//   value: SSH_FXP_DATA: the server's reply with the bytes read
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FXP_DATA_V            103

// 1.24
// D_SFTP_FXP_NAME_V
//   value: SSH_FXP_NAME: the server's reply with names and their attributes
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FXP_NAME_V            104

// 1.25
// D_SFTP_FXP_ATTRS_V
//   value: SSH_FXP_ATTRS: the server's reply with attributes
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FXP_ATTRS_V           105

// 1.26
// D_SFTP_FXP_EXTENDED_V
//   value: SSH_FXP_EXTENDED: a request a vendor defines, named by a string
// (draft-ietf-secsh-filexfer-02, 8).
#define D_SFTP_FXP_EXTENDED_V        200

// 1.27
// D_SFTP_FXP_EXTENDED_REPLY_V
//   value: SSH_FXP_EXTENDED_REPLY: the server's reply to an EXTENDED request
// (draft-ietf-secsh-filexfer-02, 8).
#define D_SFTP_FXP_EXTENDED_REPLY_V  201


//==============================================================================
// 2.  dj_sftp_status_code
//==============================================================================
// dj_sftp_status_code's values (sftp_common.h, 2.1.2).

// 2.1
// D_SFTP_FX_OK_V
//   value: SSH_FX_OK: the operation succeeded (draft-ietf-secsh-filexfer-02,
// 7).
#define D_SFTP_FX_OK_V                 0

// 2.2
// D_SFTP_FX_EOF_V
//   value: SSH_FX_EOF: end of file, or no more names in the directory
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_EOF_V                1

// 2.3
// D_SFTP_FX_NO_SUCH_FILE_V
//   value: SSH_FX_NO_SUCH_FILE: a file that should exist does not
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_NO_SUCH_FILE_V       2

// 2.4
// D_SFTP_FX_PERMISSION_DENIED_V
//   value: SSH_FX_PERMISSION_DENIED: the user lacks the permission the
// operation needs (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_PERMISSION_DENIED_V  3

// 2.5
// D_SFTP_FX_FAILURE_V
//   value: SSH_FX_FAILURE: a generic failure, where no other code fits
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_FAILURE_V            4

// 2.6
// D_SFTP_FX_BAD_MESSAGE_V
//   value: SSH_FX_BAD_MESSAGE: a badly formatted packet, or a protocol
// incompatibility (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_BAD_MESSAGE_V        5

// 2.7
// D_SFTP_FX_NO_CONNECTION_V
//   value: SSH_FX_NO_CONNECTION: a pseudo-error, meaning the client has no
// connection to the server (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_NO_CONNECTION_V      6

// 2.8
// D_SFTP_FX_CONNECTION_LOST_V
//   value: SSH_FX_CONNECTION_LOST: a pseudo-error, meaning the connection to
// the server was lost (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_CONNECTION_LOST_V    7

// 2.9
// D_SFTP_FX_OP_UNSUPPORTED_V
//   value: SSH_FX_OP_UNSUPPORTED: the server does not support the operation
// (draft-ietf-secsh-filexfer-02, 7).
#define D_SFTP_FX_OP_UNSUPPORTED_V     8


//==============================================================================
// 3.  dj_sftp_open_flag
//==============================================================================
// dj_sftp_open_flag's values (sftp_common.h, 2.1.3).

// 3.1
// D_SFTP_OPEN_READ_V
//   value: open for reading.
#define D_SFTP_OPEN_READ_V       0x01

// 3.2
// D_SFTP_OPEN_WRITE_V
//   value: open for writing.
#define D_SFTP_OPEN_WRITE_V      0x02

// 3.3
// D_SFTP_OPEN_APPEND_V
//   value: every write goes to the end.
#define D_SFTP_OPEN_APPEND_V     0x04

// 3.4
// D_SFTP_OPEN_CREATE_V
//   value: create the file if it is missing.
#define D_SFTP_OPEN_CREATE_V     0x08

// 3.5
// D_SFTP_OPEN_TRUNCATE_V
//   value: empty an existing file.
#define D_SFTP_OPEN_TRUNCATE_V   0x10

// 3.6
// D_SFTP_OPEN_EXCLUSIVE_V
//   value: with CREATE: fail if the file exists.
#define D_SFTP_OPEN_EXCLUSIVE_V  0x20


//==============================================================================
// 4.  dj_sftp_extension
//==============================================================================
// dj_sftp_extension's values (sftp_common.h, 2.1.4).

// 4.1
// D_SFTP_EXT_POSIX_RENAME_V
//   value: posix-rename@openssh.com.
#define D_SFTP_EXT_POSIX_RENAME_V  0x0001

// 4.2
// D_SFTP_EXT_STATVFS_V
//   value: statvfs@openssh.com.
#define D_SFTP_EXT_STATVFS_V       0x0002

// 4.3
// D_SFTP_EXT_FSTATVFS_V
//   value: fstatvfs@openssh.com.
#define D_SFTP_EXT_FSTATVFS_V      0x0004

// 4.4
// D_SFTP_EXT_HARDLINK_V
//   value: hardlink@openssh.com.
#define D_SFTP_EXT_HARDLINK_V      0x0008

// 4.5
// D_SFTP_EXT_FSYNC_V
//   value: fsync@openssh.com.
#define D_SFTP_EXT_FSYNC_V         0x0010

// 4.6
// D_SFTP_EXT_LSETSTAT_V
//   value: lsetstat@openssh.com.
#define D_SFTP_EXT_LSETSTAT_V      0x0020

// 4.7
// D_SFTP_EXT_LIMITS_V
//   value: limits@openssh.com.
#define D_SFTP_EXT_LIMITS_V        0x0040

// 4.8
// D_SFTP_EXT_EXPAND_PATH_V
//   value: expand-path@openssh.com.
#define D_SFTP_EXT_EXPAND_PATH_V   0x0080


//==============================================================================
// 5.  dj_sftp_error
//==============================================================================
// dj_sftp_error's values (sftp_common.h, 2.2.1).

// 5.1
// D_SFTP_OK_V
//   value: success.
#define D_SFTP_OK_V                       0

// 5.2
// D_SFTP_ERROR_EOF_V
//   value: end of file or directory.
#define D_SFTP_ERROR_EOF_V                1

// 5.3
// D_SFTP_ERROR_NO_SUCH_FILE_V
//   value: the path does not exist.
#define D_SFTP_ERROR_NO_SUCH_FILE_V       2

// 5.4
// D_SFTP_ERROR_PERMISSION_DENIED_V
//   value: the server refused access.
#define D_SFTP_ERROR_PERMISSION_DENIED_V  3

// 5.5
// D_SFTP_ERROR_FAILURE_V
//   value: the server's catch-all.
#define D_SFTP_ERROR_FAILURE_V            4

// 5.6
// D_SFTP_ERROR_BAD_MESSAGE_V
//   value: the server misread a request.
#define D_SFTP_ERROR_BAD_MESSAGE_V        5

// 5.7
// D_SFTP_ERROR_NO_CONNECTION_V
//   value: the server has no connection.
#define D_SFTP_ERROR_NO_CONNECTION_V      6

// 5.8
// D_SFTP_ERROR_CONNECTION_LOST_V
//   value: the connection ended.
#define D_SFTP_ERROR_CONNECTION_LOST_V    7

// 5.9
// D_SFTP_ERROR_UNSUPPORTED_V
//   value: the server or client cannot.
#define D_SFTP_ERROR_UNSUPPORTED_V        8

// 5.10
// D_SFTP_ERROR_INVALID_ARGUMENT_V
//   value: an argument is unusable.
#define D_SFTP_ERROR_INVALID_ARGUMENT_V   0x100

// 5.11
// D_SFTP_ERROR_OUT_OF_MEMORY_V
//   value: an allocation failed.
#define D_SFTP_ERROR_OUT_OF_MEMORY_V      0x101

// 5.12
// D_SFTP_ERROR_PROTOCOL_V
//   value: a malformed or stray packet.
#define D_SFTP_ERROR_PROTOCOL_V           0x102

// 5.13
// D_SFTP_ERROR_VERSION_V
//   value: the server is older than 3.
#define D_SFTP_ERROR_VERSION_V            0x103

// 5.14
// D_SFTP_ERROR_TRANSPORT_V
//   value: the stream failed.
#define D_SFTP_ERROR_TRANSPORT_V          0x104

// 5.15
// D_SFTP_ERROR_STATE_V
//   value: not open, or already open.
#define D_SFTP_ERROR_STATE_V              0x105

// 5.16
// D_SFTP_ERROR_MESSAGE_TOO_LARGE_V
//   value: beyond a packet or buffer.
#define D_SFTP_ERROR_MESSAGE_TOO_LARGE_V  0x106


#endif  // DJINTERP_C_NET_SFTP_COMMON_CODES_H
