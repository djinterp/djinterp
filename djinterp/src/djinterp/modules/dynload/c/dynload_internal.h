/*******************************************************************************
* djinterp [dynload]                                          dynload_internal.h
*
*   What the dynload module's sources share and its users do not see: the
* platform layer (dynload_file.c), which opens files without following
* links, reads and hashes a module once, and hands exactly those bytes to
* the system's loader; and the message helper every step reports through.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/dynload/c/dynload_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILES
    -----
    1.  Types
         1.  D_INTERNAL_DYNLOAD_METHOD_MEMORY
         2.  D_INTERNAL_DYNLOAD_METHOD_PATH
         3.  dj_internal_dynload_file
    2.  Finding and reading
    3.  A module's file
2.  LIBRARIES
    ---------
    1.  Opening, finding, closing
3.  MESSAGES
    --------
    1.  Saying why
*/

#ifndef DJINTERP_C_DYNLOAD_INTERNAL_H
#define DJINTERP_C_DYNLOAD_INTERNAL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"                  // framework root
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"     // dj_crypto
#include "../../../../../inc/djinterp/modules/dynload/c/dynload.h"   // statuses
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FILES
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// D_INTERNAL_DYNLOAD_METHOD_MEMORY
//   constant: the module's bytes are staged in a sealed memory file.
#define D_INTERNAL_DYNLOAD_METHOD_MEMORY 0u

// 1.1.2
// D_INTERNAL_DYNLOAD_METHOD_PATH
//   constant: the system's loader opens the module's checked path.
#define D_INTERNAL_DYNLOAD_METHOD_PATH   1u

// 1.1.3
// dj_internal_dynload_file
//   type: a module's file, open: its descriptor or handle, its size, the
// memory file it is staged in, and the path the system's loader is given.
struct dj_internal_dynload_file
{
    int      fd;          // POSIX: the module's descriptor, or -1
    int      stage;       // POSIX: the memory file, or -1
    void*    handle;      // Windows: the module's handle, or NULL
    size_t   size;        // the file's size
    uint32_t method;      // D_INTERNAL_DYNLOAD_METHOD_*
    uint32_t reserved;    // 0
    char     load_path[D_CFG_DYNLOAD_PATH_MAX];  // what the loader opens
};

// 1.2    Finding and reading
//------------------------------------------------------------------------------

/**
 * @brief Tells whether a path names anything, without following a link.
 *
 * @param[in] _path  the path.
 * @return 1 when it does, 0 when nothing is there, -1 when it cannot be
 *         told (a permission refused, say).
 */
int
d_internal_dynload_exists(
    const char* _path
);

/**
 * @brief Reads a small regular file whole: a signature.
 *
 * @param[in]  _path          the path; a link is refused.
 * @param[out] _out           the room.
 * @param[in]  _capacity      its size, the most read.
 * @param[out] _length        where to put the bytes read.
 * @param[out] _message       room for why it failed, or NULL.
 * @param[in]  _message_size  its size.
 * @return D_DYNLOAD_STATUS_OK, _NOT_FOUND, _INSECURE, _TOO_LARGE or
 *         _SYSTEM.
 */
int
d_internal_dynload_read_text(
    const char* _path,
    char*       _out,
    size_t      _capacity,
    size_t*     _length,
    char*       _message,
    size_t      _message_size
);

// 1.3    A module's file
//------------------------------------------------------------------------------

/**
 * @brief Opens a module's file and chooses how it will be loaded.
 *
 * @param[in]  _path          the path; a link is refused.
 * @param[in]  _max           the largest size taken.
 * @param[out] _file          the open file.
 * @param[out] _message       room for why it failed, or NULL.
 * @param[in]  _message_size  its size.
 * @return D_DYNLOAD_STATUS_OK, _NOT_FOUND, _INSECURE, _TOO_LARGE, _SYSTEM.
 * @post On success the file must be closed.
 */
int
d_internal_dynload_open(
    const char*                      _path,
    size_t                           _max,
    struct dj_internal_dynload_file* _file,
    char*                            _message,
    size_t                           _message_size
);

/**
 * @brief Reads a module's file once, hashing it with SHA-512 and staging it
 *        where its method stages it.
 *
 * @param[in,out] _file          the open file.
 * @param[in]     _crypto        the context, or NULL.
 * @param[out]    _digest        D_CRYPTO_SHA512_BYTES of room.
 * @param[out]    _message       room for why it failed, or NULL.
 * @param[in]     _message_size  its size.
 * @return D_DYNLOAD_STATUS_OK; D_DYNLOAD_STATUS_DIGEST where the file's
 *         length changed while it was read; D_DYNLOAD_STATUS_SYSTEM.
 */
int
d_internal_dynload_digest(
    struct dj_internal_dynload_file* _file,
    const struct dj_crypto*          _crypto,
    unsigned char*                   _digest,
    char*                            _message,
    size_t                           _message_size
);

/**
 * @brief Closes a module's file and its memory file.
 *
 * @param[in,out] _file  the file; may be closed already.
 */
void
d_internal_dynload_close(
    struct dj_internal_dynload_file* _file
);


//==============================================================================
// 2.  LIBRARIES
//==============================================================================

// 2.1    Opening, finding, closing
//------------------------------------------------------------------------------

/**
 * @brief Hands a read and verified module to the system's loader.
 *
 * @param[in,out] _file          the file, digested; it stays open until
 *                               the library is.
 * @param[out]    _library       the library's handle.
 * @param[out]    _stage         the memory file it was loaded from, which
 *                               is kept open while it is loaded, or -1.
 * @param[out]    _message       room for why it failed, or NULL.
 * @param[in]     _message_size  its size.
 * @return D_DYNLOAD_STATUS_OK, _INSECURE (the file is no longer the one
 *         read), _LOAD (the system's loader refused it, or already holds
 *         another module by its name) or _SYSTEM.
 * @post On success the memory file, *_stage, belongs to the library, and
 *       is closed with it.
 */
int
d_internal_dynload_library_open(
    struct dj_internal_dynload_file* _file,
    void**                           _library,
    int*                             _stage,
    char*                            _message,
    size_t                           _message_size
);

/**
 * @brief Finds a function in a loaded module.
 *
 * @param[in]  _library   the library.
 * @param[in]  _name      the function's name.
 * @param[out] _function  the function pointer's storage.
 * @param[in]  _size      its size.
 * @return 1 when found, 0 otherwise.
 */
int
d_internal_dynload_library_symbol(
    void*       _library,
    const char* _name,
    void*       _function,
    size_t      _size
);

/**
 * @brief Unloads a library, and closes the memory file it was loaded from.
 *
 * @param[in] _library  the library; may be NULL.
 * @param[in] _stage    its memory file, or -1.
 */
void
d_internal_dynload_library_close(
    void* _library,
    int   _stage
);


//==============================================================================
// 3.  MESSAGES
//==============================================================================

// 3.1    Saying why
//------------------------------------------------------------------------------

/**
 * @brief Writes "WHAT: DETAIL" into a message's room, cut to fit.
 *
 * @param[out] _message       the room, or NULL to write nothing.
 * @param[in]  _message_size  its size.
 * @param[in]  _what          what happened.
 * @param[in]  _detail        what it happened to, or NULL.
 */
void
d_internal_dynload_say(
    char*       _message,
    size_t      _message_size,
    const char* _what,
    const char* _detail
);


#endif  // DJINTERP_C_DYNLOAD_INTERNAL_H
