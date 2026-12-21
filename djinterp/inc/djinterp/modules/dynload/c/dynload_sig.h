/*******************************************************************************
* djinterp [dynload]                                               dynload_sig.h
*
*   A module's signature: the file beside it, "x.so.djsig" for "x.so", that
* says what the module is and who vouches for it. It is text, nine lines,
* in this order and no other:
*
*     djinterp-module-signature 1
*     name: example
*     version: 1.0.0
*     platform: linux-x86_64
*     abi: 1
*     size: 15880
*     sha512: <128 lowercase hexadecimal digits>
*     key: <64 lowercase hexadecimal digits>
*     signature: <128 lowercase hexadecimal digits>
*
*   The signature is Ed25519, by the key the key line names, over every byte
* before the signature line, its first line included. So it binds the
* module's exact bytes (their size and SHA-512) to its name, its version,
* its platform and the records' ABI: a module cannot be renamed into
* another's place, moved to another platform, or swapped for an older
* signed version where a host asks for a newer one.
*   The format admits one spelling of each signature. A file with another
* line, another order, a carriage return, a capital hexadecimal digit, a
* number with a leading zero, a space too many, or anything after the
* signature line is refused before its signature is checked; and parsing
* reads only the bytes it is given, never more than
* D_CFG_DYNLOAD_SIGNATURE_MAX of them.
*   The header also holds the dynload module's status codes, which every
* function of it returns, since every other header of the module includes
* this one.
*
* HOW TO USE
* ----------
*   A loader parses and verifies (dynload.h does both):
*
*     struct dj_dynload_sig sig;
*
*     d_dynload_sig_parse(text, length, &sig);
*     d_dynload_sig_verify(NULL, text, length, &sig);
*
*   A signing tool with the secret key in hand fills the fields and writes
* (d_dynload_sig_write). One whose key is elsewhere, in a hardware token or
* a key service that signs plain Ed25519, prepares the text to sign, has
* the key's holder sign those bytes as they are, and attaches the 64-byte
* signature it gets back:
*
*     d_dynload_sig_prepare(&sig, prepared, sizeof(prepared), &length);
*     // ... the token or service signs prepared[0 .. length) ...
*     d_dynload_sig_attach(NULL, prepared, length, signature,
*                          text, sizeof(text), &text_length, &sig);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_DYNLOAD_SIGNATURE_MAX and D_CFG_DYNLOAD_MODULE_MAX
* (cfg_dynload.h) bound what a signature may say.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/dynload/c/dynload_sig.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUS
    ------
    1.  Status codes
         1.   D_DYNLOAD_STATUS_OK
         2.   D_DYNLOAD_STATUS_INVALID
         3.   D_DYNLOAD_STATUS_NOT_FOUND
         4.   D_DYNLOAD_STATUS_NO_SIGNATURE
         5.   D_DYNLOAD_STATUS_MALFORMED
         6.   D_DYNLOAD_STATUS_BAD_SIGNATURE
         7.   D_DYNLOAD_STATUS_UNTRUSTED
         8.   D_DYNLOAD_STATUS_DIGEST
         9.   D_DYNLOAD_STATUS_NAME
         10.  D_DYNLOAD_STATUS_VERSION
         11.  D_DYNLOAD_STATUS_PLATFORM
         12.  D_DYNLOAD_STATUS_INSECURE
         13.  D_DYNLOAD_STATUS_TOO_LARGE
         14.  D_DYNLOAD_STATUS_LOAD
         15.  D_DYNLOAD_STATUS_NO_ENTRY
         16.  D_DYNLOAD_STATUS_RECORD
         17.  D_DYNLOAD_STATUS_LAYOUT
         18.  D_DYNLOAD_STATUS_INIT
         19.  D_DYNLOAD_STATUS_BUSY
         20.  D_DYNLOAD_STATUS_RESIDENT
         21.  D_DYNLOAD_STATUS_FULL
         22.  D_DYNLOAD_STATUS_STALE
         23.  D_DYNLOAD_STATUS_UNSUPPORTED
         24.  D_DYNLOAD_STATUS_SYSTEM
         25.  D_DYNLOAD_STATUS_NOT_LOADED
    2.  Names
2.  SIGNATURES
    ----------
    1.  Types
         1.  D_DYNLOAD_SIG_MAGIC
         2.  dj_dynload_sig
    2.  Reading and checking
    3.  Writing, with the key here or elsewhere
3.  VERSIONS
    --------
    1.  Reading and comparing
*/

#ifndef DJINTERP_C_DYNLOAD_SIG_H
#define DJINTERP_C_DYNLOAD_SIG_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"           // framework root
#include "../../crypto/c/crypto.h"         // dj_crypto
#include "./dynload_module.h"              // D_DYNLOAD_API, _MAX sizes
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  STATUS
//==============================================================================
// Every function of the dynload module that can fail returns one of these:
// zero for success, a negative number for each reason it did not. A load
// that fails for any reason leaves nothing loaded and nothing referenced.

// 1.1    Status codes
//------------------------------------------------------------------------------
// 1.1.1
// D_DYNLOAD_STATUS_OK
//   constant: the call did what it was asked.
#define D_DYNLOAD_STATUS_OK            0

// 1.1.2
// D_DYNLOAD_STATUS_INVALID
//   constant: an argument was out of shape: a null pointer, a name that is not
// a module's, a loader that is not live.
#define D_DYNLOAD_STATUS_INVALID       (-1)

// 1.1.3
// D_DYNLOAD_STATUS_NOT_FOUND
//   constant: no directory holds the module's file.
#define D_DYNLOAD_STATUS_NOT_FOUND     (-2)

// 1.1.4
// D_DYNLOAD_STATUS_NO_SIGNATURE
//   constant: the module's file is there, its signature file is not.
#define D_DYNLOAD_STATUS_NO_SIGNATURE  (-3)

// 1.1.5
// D_DYNLOAD_STATUS_MALFORMED
//   constant: a signature, or a version, is not in its one form.
#define D_DYNLOAD_STATUS_MALFORMED     (-4)

// 1.1.6
// D_DYNLOAD_STATUS_BAD_SIGNATURE
//   constant: the signature does not verify under the key it names.
#define D_DYNLOAD_STATUS_BAD_SIGNATURE (-5)

// 1.1.7
// D_DYNLOAD_STATUS_UNTRUSTED
//   constant: the signature's key is not one the program trusts.
#define D_DYNLOAD_STATUS_UNTRUSTED     (-6)

// 1.1.8
// D_DYNLOAD_STATUS_DIGEST
//   constant: the module's bytes are not the ones signed: another size, or
// another SHA-512.
#define D_DYNLOAD_STATUS_DIGEST        (-7)

// 1.1.9
// D_DYNLOAD_STATUS_NAME
//   constant: the signed name, the name asked for and the record's name are
// not all the same.
#define D_DYNLOAD_STATUS_NAME          (-8)

// 1.1.10
// D_DYNLOAD_STATUS_VERSION
//   constant: the module's version is older than the one asked for, or the
// record's is not the signed one.
#define D_DYNLOAD_STATUS_VERSION       (-9)

// 1.1.11
// D_DYNLOAD_STATUS_PLATFORM
//   constant: the module is signed for another platform or records' ABI.
#define D_DYNLOAD_STATUS_PLATFORM      (-10)

// 1.1.12
// D_DYNLOAD_STATUS_INSECURE
//   constant: a file is a link, or not a regular file, or a file or a
// directory above it can be changed by someone the loader does not trust.
#define D_DYNLOAD_STATUS_INSECURE      (-11)

// 1.1.13
// D_DYNLOAD_STATUS_TOO_LARGE
//   constant: a file is larger than its limit, or a path longer than
// D_CFG_DYNLOAD_PATH_MAX.
#define D_DYNLOAD_STATUS_TOO_LARGE     (-12)

// 1.1.14
// D_DYNLOAD_STATUS_LOAD
//   constant: the system's loader refused the module.
#define D_DYNLOAD_STATUS_LOAD          (-13)

// 1.1.15
// D_DYNLOAD_STATUS_NO_ENTRY
//   constant: the module exports no entry function, or it gave no record.
#define D_DYNLOAD_STATUS_NO_ENTRY      (-14)

// 1.1.16
// D_DYNLOAD_STATUS_RECORD
//   constant: the module's record is out of shape.
#define D_DYNLOAD_STATUS_RECORD        (-15)

// 1.1.17
// D_DYNLOAD_STATUS_LAYOUT
//   constant: the module's layout fingerprint is not the host's.
#define D_DYNLOAD_STATUS_LAYOUT        (-16)

// 1.1.18
// D_DYNLOAD_STATUS_INIT
//   constant: the module's init refused.
#define D_DYNLOAD_STATUS_INIT          (-17)

// 1.1.19
// D_DYNLOAD_STATUS_BUSY
//   constant: the module is still referenced, and cannot be unloaded.
#define D_DYNLOAD_STATUS_BUSY          (-18)

// 1.1.20
// D_DYNLOAD_STATUS_RESIDENT
//   constant: the module is resident, and is never unloaded.
#define D_DYNLOAD_STATUS_RESIDENT      (-19)

// 1.1.21
// D_DYNLOAD_STATUS_FULL
//   constant: the loader has no room for another module.
#define D_DYNLOAD_STATUS_FULL          (-20)

// 1.1.22
// D_DYNLOAD_STATUS_STALE
//   constant: a reference to a module that has since been unloaded.
#define D_DYNLOAD_STATUS_STALE         (-21)

// 1.1.23
// D_DYNLOAD_STATUS_UNSUPPORTED
//   constant: the platform loads no module at run time.
#define D_DYNLOAD_STATUS_UNSUPPORTED   (-22)

// 1.1.24
// D_DYNLOAD_STATUS_SYSTEM
//   constant: a call into the operating system failed.
#define D_DYNLOAD_STATUS_SYSTEM        (-23)

// 1.1.25
// D_DYNLOAD_STATUS_NOT_LOADED
//   constant: no module of the name is loaded.
#define D_DYNLOAD_STATUS_NOT_LOADED    (-24)

// 1.2    Names
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Names a status code, for messages.
 *
 * @param[in] _status  a D_DYNLOAD_STATUS_* value.
 * @return a static string, such as "bad signature"; "unknown status" for a
 *         value that is none of them.
 */
D_DYNLOAD_API
const char*
d_dynload_status_name(
    int _status
);

D_EXTERN_C_END


//==============================================================================
// 2.  SIGNATURES
//==============================================================================

// 2.1    Types
//------------------------------------------------------------------------------
// 2.1.1
// D_DYNLOAD_SIG_MAGIC
//   constant: a signature's first line, without its newline.
#define D_DYNLOAD_SIG_MAGIC "djinterp-module-signature 1"

// 2.1.2
// dj_dynload_sig
//   type: a signature's fields, as read or to be written.
struct dj_dynload_sig
{
    char          name[D_DYNLOAD_NAME_MAX + 1u];
    char          version[D_DYNLOAD_VERSION_MAX + 1u];
    char          platform[D_DYNLOAD_PLATFORM_MAX + 1u];
    uint32_t      version_parts[3];  // MAJOR, MINOR, PATCH
    uint32_t      abi;               // the records' ABI
    size_t        size;              // the module's size in bytes
    unsigned char digest[D_CRYPTO_SHA512_BYTES];
    unsigned char key[D_CRYPTO_ED25519_PUBLIC_BYTES];
    unsigned char signature[D_CRYPTO_ED25519_SIGNATURE_BYTES];
    size_t        signed_length;     // the bytes the signature covers
};

// 2.2    Reading and checking
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Reads a signature's text, strictly.
 *
 * @param[in]  _text    the text; it need not be NUL-terminated.
 * @param[in]  _length  its length in bytes.
 * @param[out] _sig     the fields; zeroed where the text is refused.
 * @return D_DYNLOAD_STATUS_OK, D_DYNLOAD_STATUS_MALFORMED for a text that
 *         is not in exactly the form above, or D_DYNLOAD_STATUS_INVALID for
 *         a null argument.
 */
D_DYNLOAD_API
int
d_dynload_sig_parse(
    const char*            _text,
    size_t                 _length,
    struct dj_dynload_sig* _sig
);

/**
 * @brief Verifies a parsed signature over the text it was read from.
 *
 * @note It does not ask whether the key is trusted: the loader does, with
 *       its program's keys.
 *
 * @param[in] _crypto  the context, or NULL for djinterp's own.
 * @param[in] _text    the text d_dynload_sig_parse read.
 * @param[in] _length  its length.
 * @param[in] _sig     the fields it read.
 * @return D_DYNLOAD_STATUS_OK, D_DYNLOAD_STATUS_BAD_SIGNATURE, or
 *         D_DYNLOAD_STATUS_INVALID for a null argument or fields that do
 *         not belong to the text.
 */
D_DYNLOAD_API
int
d_dynload_sig_verify(
    const struct dj_crypto*      _crypto,
    const char*                  _text,
    size_t                       _length,
    const struct dj_dynload_sig* _sig
);

// 2.3    Writing, with the key here or elsewhere
//------------------------------------------------------------------------------

/**
 * @brief Writes and signs a signature's text.
 *
 * @note The written text is read back and verified before the call
 *       returns, so a text it gives is one a loader accepts.
 *
 * @param[in]     _crypto    the context, or NULL for djinterp's own.
 * @param[in,out] _sig       the fields: name, version, platform, abi, size
 *                           and digest are read; key, signature,
 *                           version_parts and signed_length are written.
 * @param[in]     _seed      the signing key's secret,
 *                           D_CRYPTO_ED25519_SEED_BYTES bytes.
 * @param[out]    _out       the room for the text.
 * @param[in]     _capacity  its size; D_CFG_DYNLOAD_SIGNATURE_MAX is
 *                           always enough.
 * @param[out]    _length    where to put the text's length.
 * @return D_DYNLOAD_STATUS_OK; D_DYNLOAD_STATUS_MALFORMED for a field out of
 *         shape; D_DYNLOAD_STATUS_TOO_LARGE where the room is too small;
 *         D_DYNLOAD_STATUS_SYSTEM where signing failed;
 *         D_DYNLOAD_STATUS_INVALID for a null argument.
 */
D_DYNLOAD_API
int
d_dynload_sig_write(
    const struct dj_crypto* _crypto,
    struct dj_dynload_sig*  _sig,
    const unsigned char*    _seed,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _length
);

/**
 * @brief Writes the part of a signature's text that is signed: its first
 *        eight lines, through the key's, for a signer elsewhere to sign as
 *        they stand.
 *
 * @param[in]  _sig       the fields: name, version, platform, abi, size,
 *                        digest and key are read; nothing else.
 * @param[out] _out       the room for the text, NUL-terminated.
 * @param[in]  _capacity  its size; D_CFG_DYNLOAD_SIGNATURE_MAX is always
 *                        enough.
 * @param[out] _length    where to put the text's length.
 * @return D_DYNLOAD_STATUS_OK; D_DYNLOAD_STATUS_MALFORMED for a field out of
 *         shape; D_DYNLOAD_STATUS_TOO_LARGE where the room is too small;
 *         D_DYNLOAD_STATUS_INVALID for a null argument.
 */
D_DYNLOAD_API
int
d_dynload_sig_prepare(
    const struct dj_dynload_sig* _sig,
    char*                        _out,
    size_t                       _capacity,
    size_t*                      _length
);

/**
 * @brief Completes a prepared text with a signature made elsewhere, then
 *        reads the whole back and verifies it, as a loader will.
 *
 * @note It does not ask whether the key the text names is trusted, or
 *       whether the module's bytes are the ones the text describes: the
 *       caller checks both, as the loader does.
 *
 * @param[in]  _crypto            the context, or NULL for djinterp's own.
 * @param[in]  _prepared          the text d_dynload_sig_prepare wrote.
 * @param[in]  _prepared_length   its length.
 * @param[in]  _signature         the Ed25519 signature of exactly those
 *                                bytes, D_CRYPTO_ED25519_SIGNATURE_BYTES.
 * @param[out] _out               the room for the whole text,
 *                                NUL-terminated; not _prepared's.
 * @param[in]  _capacity          its size; D_CFG_DYNLOAD_SIGNATURE_MAX is
 *                                always enough.
 * @param[out] _length            where to put the whole text's length.
 * @param[out] _sig               where to put the fields read back, or
 *                                NULL.
 * @return D_DYNLOAD_STATUS_OK; D_DYNLOAD_STATUS_MALFORMED where the
 *         prepared text is not exactly what d_dynload_sig_prepare writes;
 *         D_DYNLOAD_STATUS_BAD_SIGNATURE where the signature does not
 *         verify with the key the text names; D_DYNLOAD_STATUS_TOO_LARGE
 *         where the room is too small; D_DYNLOAD_STATUS_INVALID for a null
 *         argument.
 * @post On failure the room holds nothing of the text.
 */
D_DYNLOAD_API
int
d_dynload_sig_attach(
    const struct dj_crypto* _crypto,
    const char*             _prepared,
    size_t                  _prepared_length,
    const unsigned char*    _signature,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _length,
    struct dj_dynload_sig*  _sig
);

D_EXTERN_C_END


//==============================================================================
// 3.  VERSIONS
//==============================================================================

// 3.1    Reading and comparing
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Reads a version, MAJOR.MINOR.PATCH, strictly: each part 1 to 9
 *        decimal digits, with no leading zero but in "0".
 *
 * @param[in]  _text   the text, NUL-terminated.
 * @param[out] _parts  three numbers.
 * @return D_DYNLOAD_STATUS_OK, D_DYNLOAD_STATUS_MALFORMED, or
 *         D_DYNLOAD_STATUS_INVALID for a null argument.
 */
D_DYNLOAD_API
int
d_dynload_version_parse(
    const char* _text,
    uint32_t*   _parts
);

/**
 * @brief Compares two versions, part by part.
 *
 * @param[in] _a  three numbers.
 * @param[in] _b  three numbers.
 * @return less than 0, 0, or more than 0, as _a is older than, the same
 *         as, or newer than _b.
 */
D_DYNLOAD_API
int
d_dynload_version_compare(
    const uint32_t* _a,
    const uint32_t* _b
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DYNLOAD_SIG_H
