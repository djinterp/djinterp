/*******************************************************************************
* djinterp [wasm]                                                       string.h
*
* The <string.h> functions djinterp's portable modules use, for a wasm32
* build that has no C library of its own.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <string.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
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
* requires:  C99 <--> C23
* path:      /inc/djinterp/modules/wasm/c/libc/string.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_STRING_H
#define DJINTERP_C_WASM_LIBC_STRING_H 1

#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/**
 * @brief As C's: copies bytes between blocks that do not overlap.
 *
 * @param[out] _dst   where the bytes go.
 * @param[in]  _src   where they come from.
 * @param[in]  _size  their count.
 * @return `_dst`.
 */
void*
memcpy(
    void*       _dst,
    const void* _src,
    size_t      _size
);

/**
 * @brief As C's: copies bytes between blocks that may overlap.
 *
 * @param[out] _dst   where the bytes go.
 * @param[in]  _src   where they come from.
 * @param[in]  _size  their count.
 * @return `_dst`.
 */
void*
memmove(
    void*       _dst,
    const void* _src,
    size_t      _size
);

/**
 * @brief As C's: sets every byte of a block.
 *
 * @param[out] _dst   the block.
 * @param[in]  _byte  the value, converted to an unsigned char.
 * @param[in]  _size  the block's size in bytes.
 * @return `_dst`.
 */
void*
memset(
    void*  _dst,
    int    _byte,
    size_t _size
);

/**
 * @brief As C's: compares two blocks byte by byte.
 *
 * @param[in] _a     the first.
 * @param[in] _b     the second.
 * @param[in] _size  the count of bytes compared.
 * @return below, at or above 0 as `_a` sorts before, with or after `_b`, its
 *         bytes read as unsigned char.
 */
int
memcmp(
    const void* _a,
    const void* _b,
    size_t      _size
);

/**
 * @brief As C's: finds a byte in a block.
 *
 * @param[in] _block  the block.
 * @param[in] _byte   the value, converted to an unsigned char.
 * @param[in] _size   the block's size in bytes.
 * @return its first place, or `NULL`.
 */
void*
memchr(
    const void* _block,
    int         _byte,
    size_t      _size
);

/**
 * @brief As C's: a string's length.
 *
 * @param[in] _text  the string.
 * @return the count of bytes before its NUL.
 */
size_t
strlen(
    const char* _text
);

/**
 * @brief As C's: compares two strings.
 *
 * @param[in] _a  the first.
 * @param[in] _b  the second.
 * @return below, at or above 0 as `_a` sorts before, with or after `_b`.
 */
int
strcmp(
    const char* _a,
    const char* _b
);

/**
 * @brief As C's: compares at most `_size` bytes of two strings.
 *
 * @param[in] _a     the first.
 * @param[in] _b     the second.
 * @param[in] _size  the most bytes compared.
 * @return below, at or above 0 as `_a` sorts before, with or after `_b`.
 */
int
strncmp(
    const char* _a,
    const char* _b,
    size_t      _size
);

/**
 * @brief As C's: finds a character's first place in a string.
 *
 * @param[in] _text  the string.
 * @param[in] _c     the character; its NUL is found too.
 * @return its first place, or `NULL`.
 */
char*
strchr(
    const char* _text,
    int         _c
);

/**
 * @brief As C's: finds a character's last place in a string.
 *
 * @param[in] _text  the string.
 * @param[in] _c     the character; its NUL is found too.
 * @return its last place, or `NULL`.
 */
char*
strrchr(
    const char* _text,
    int         _c
);

/**
 * @brief As C's: finds a string within another.
 *
 * @param[in] _text  the string searched.
 * @param[in] _part  the string looked for.
 * @return its first place, `_text` for an empty `_part`, or `NULL`.
 */
char*
strstr(
    const char* _text,
    const char* _part
);

/**
 * @brief As C's: the length of a string's start made only of a set's
 *        characters.
 *
 * @param[in] _text  the string.
 * @param[in] _set   the set.
 * @return that length.
 */
size_t
strspn(
    const char* _text,
    const char* _set
);

/**
 * @brief As C's: the length of a string's start made of none of a set's
 *        characters.
 *
 * @param[in] _text  the string.
 * @param[in] _set   the set.
 * @return that length.
 */
size_t
strcspn(
    const char* _text,
    const char* _set
);

/**
 * @brief As C's: finds the first of a set's characters in a string.
 *
 * @param[in] _text  the string.
 * @param[in] _set   the set.
 * @return its place, or `NULL`.
 */
char*
strpbrk(
    const char* _text,
    const char* _set
);

/**
 * @brief As C's: an error number's message.
 *
 * @param[in] _errno  the number.
 * @return the message; "Unknown error N" for a number that is none of them,
 *         held until the next such call.
 */
char*
strerror(
    int _errno
);

/**
 * @brief As C's: copies a string and its NUL.
 *
 * @param[out] _dst  where it goes, with room for it.
 * @param[in]  _src  the string.
 * @return `_dst`.
 */
char*
strcpy(
    char*       _dst,
    const char* _src
);

/**
 * @brief As C's: copies at most `_size` bytes of a string, then NULs to
 *        `_size`.
 *
 * @param[out] _dst   where it goes.
 * @param[in]  _src   the string.
 * @param[in]  _size  the bytes written.
 * @return `_dst`.
 */
char*
strncpy(
    char*       _dst,
    const char* _src,
    size_t      _size
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_STRING_H
