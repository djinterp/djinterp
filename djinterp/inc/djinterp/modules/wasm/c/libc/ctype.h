/*******************************************************************************
* djinterp [wasm]                                                        ctype.h
*
* ASCII character classes, as the C locale has them.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <ctype.h> as C's own; the program links the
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
* path:      /inc/djinterp/modules/wasm/c/libc/ctype.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_CTYPE_H
#define DJINTERP_C_WASM_LIBC_CTYPE_H 1

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/**
 * @brief As C's, in the C locale: whether `_c` is a decimal digit.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isdigit(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is a hexadecimal digit.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isxdigit(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is a letter.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isalpha(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is a letter or a decimal digit.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isalnum(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is white space: ' ', '\t', '\n',
 *        '\v', '\f' or '\r'.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isspace(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is an upper-case letter.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isupper(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is a lower-case letter.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
islower(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is printing, the space among
 *        them.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isprint(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is printing, but neither a space
 *        nor a letter or digit.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
ispunct(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is printing and not a space.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isgraph(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is a control character.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
iscntrl(
    int _c
);

/**
 * @brief As C's, in the C locale: whether `_c` is a space or a tab.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return nonzero when it is, 0 when it is not.
 */
int
isblank(
    int _c
);

/**
 * @brief As C's, in the C locale: `_c` in upper case.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return the upper-case letter, or `_c` itself for anything else.
 */
int
toupper(
    int _c
);

/**
 * @brief As C's, in the C locale: `_c` in lower case.
 *
 * @param[in] _c  the character, as an unsigned char or EOF.
 * @return the lower-case letter, or `_c` itself for anything else.
 */
int
tolower(
    int _c
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_CTYPE_H
