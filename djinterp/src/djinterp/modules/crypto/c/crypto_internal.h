/*******************************************************************************
* djinterp [crypto]                                            crypto_internal.h
*
*   What the crypto module's sources share and its users do not see: the
* builtin provider, the operating system's random bytes, the self-tests,
* the table of system tools and the way their libraries are opened.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROVIDERS
    ---------
    1.  Origins
         1.  D_INTERNAL_CRYPTO_ORIGIN_BUILTIN
         2.  D_INTERNAL_CRYPTO_ORIGIN_CUSTOM
         3.  D_INTERNAL_CRYPTO_NONE
    2.  The builtin provider
    3.  Self-tests
2.  SYSTEM TOOLS
    ------------
    1.  The table
         1.  dj_crypto_internal_tool
    2.  Opening libraries
    3.  The tools
3.  RANDOMNESS
    ----------
    1.  The operating system's bytes
*/

#ifndef DJINTERP_C_CRYPTO_INTERNAL_H
#define DJINTERP_C_CRYPTO_INTERNAL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"               // framework root
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"  // dj_crypto_provider
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  PROVIDERS
//==============================================================================

// 1.1    Origins
//------------------------------------------------------------------------------
// A context's origin[] says where each provider came from, so that fini
// closes each as it was opened: a system tool's origin is its index in the
// tool table plus 1.

// 1.1.1
// D_INTERNAL_CRYPTO_ORIGIN_BUILTIN
//   constant: djinterp's own provider.
#define D_INTERNAL_CRYPTO_ORIGIN_BUILTIN 0u

// 1.1.2
// D_INTERNAL_CRYPTO_ORIGIN_CUSTOM
//   constant: a provider a program added.
#define D_INTERNAL_CRYPTO_ORIGIN_CUSTOM  0x100u

// 1.1.3
// D_INTERNAL_CRYPTO_NONE
//   constant: no provider, in a context's chosen[].
#define D_INTERNAL_CRYPTO_NONE           0xFFFFFFFFu

// 1.2    The builtin provider
//------------------------------------------------------------------------------

/**
 * @brief Gives djinterp's own provider.
 *
 * @return a static record, never NULL.
 */
const struct dj_crypto_provider*
d_crypto_internal_builtin(void);

/**
 * @brief Gives the algorithms djinterp's own provider serves on this
 *        platform: every one, but random where the platform has no source.
 *
 * @return a mask of D_CRYPTO_ALG_BIT values.
 */
uint32_t
d_crypto_internal_builtin_algorithms(void);

// 1.3    Self-tests
//------------------------------------------------------------------------------

/**
 * @brief Runs the known-answer tests of each algorithm asked for.
 *
 * @param[in] _provider    the provider.
 * @param[in] _algorithms  the algorithms to test, a mask.
 * @return the mask of those it answered every test of correctly.
 */
uint32_t
d_crypto_internal_selftest(
    const struct dj_crypto_provider* _provider,
    uint32_t                         _algorithms
);

/**
 * @brief Checks that a provider's record is in shape: its ABI, its size,
 *        its name, and a function for each operation of each algorithm it
 *        offers.
 *
 * @param[in] _provider  the record.
 * @return true when it is.
 */
bool
d_crypto_internal_provider_valid(
    const struct dj_crypto_provider* _provider
);


//==============================================================================
// 2.  SYSTEM TOOLS
//==============================================================================

// 2.1    The table
//------------------------------------------------------------------------------
// 2.1.1
// dj_crypto_internal_tool
//   type: a system tool: whether this build includes it, and how to open it
// into a provider record and close it again.
struct dj_crypto_internal_tool
{
    const char* name;      // the provider's name
    int         compiled;  // 0 where the build leaves it out
    int       (*open)(struct dj_crypto_provider* _provider);
    void      (*close)(struct dj_crypto_provider* _provider);
};

/**
 * @brief Gives the table of system tools, the operating system's own first.
 *
 * @param[out] _count  where to put the number of entries.
 * @return the table.
 */
const struct dj_crypto_internal_tool*
d_crypto_internal_tools(
    size_t* _count
);

// 2.2    Opening libraries
//------------------------------------------------------------------------------

/**
 * @brief Opens the first of a list of libraries that opens.
 *
 * @param[in]  _names   the names, in order.
 * @param[in]  _count   how many.
 * @param[out] _handle  where to put the library's handle.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_UNSUPPORTED where none
 *         opens, or the platform opens no library.
 */
int
d_crypto_internal_library_open(
    const char* const* _names,
    size_t             _count,
    void**             _handle
);

/**
 * @brief Finds a function in an open library.
 *
 * @param[in]  _handle    the library.
 * @param[in]  _name      the function's name.
 * @param[out] _function  the function pointer's storage.
 * @param[in]  _size      its size, which must be a function pointer's.
 * @return 1 when found, 0 when not (and the storage is zeroed).
 *
 * The address is copied into the pointer's storage, as the CLI kit does,
 * so that no object pointer is converted to a function pointer.
 */
int
d_crypto_internal_library_symbol(
    void*       _handle,
    const char* _name,
    void*       _function,
    size_t      _size
);

/**
 * @brief Closes a library.
 *
 * @param[in] _handle  the library; may be NULL.
 */
void
d_crypto_internal_library_close(
    void* _handle
);

// 2.3    The tools
//------------------------------------------------------------------------------
// Each opens its tool into a provider record, allocating the state the
// record's self points to, or returns D_CRYPTO_STATUS_UNSUPPORTED where
// the tool is not here; close frees that state and closes the library.

int
d_crypto_internal_openssl_open(
    struct dj_crypto_provider* _provider
);

void
d_crypto_internal_openssl_close(
    struct dj_crypto_provider* _provider
);

int
d_crypto_internal_sodium_open(
    struct dj_crypto_provider* _provider
);

void
d_crypto_internal_sodium_close(
    struct dj_crypto_provider* _provider
);

int
d_crypto_internal_cng_open(
    struct dj_crypto_provider* _provider
);

void
d_crypto_internal_cng_close(
    struct dj_crypto_provider* _provider
);

int
d_crypto_internal_commoncrypto_open(
    struct dj_crypto_provider* _provider
);

void
d_crypto_internal_commoncrypto_close(
    struct dj_crypto_provider* _provider
);


//==============================================================================
// 3.  RANDOMNESS
//==============================================================================

// 3.1    The operating system's bytes
//------------------------------------------------------------------------------

/**
 * @brief Fills a buffer from the operating system's generator
 *        (env_crypto.h, D_ENV_CRYPTO_RANDOM).
 *
 * @param[out] _out   the buffer.
 * @param[in]  _size  its size.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_UNSUPPORTED where there is
 *         no source; D_CRYPTO_STATUS_SYSTEM where it failed.
 */
int
d_crypto_internal_os_random(
    unsigned char* _out,
    size_t         _size
);


#endif  // DJINTERP_C_CRYPTO_INTERNAL_H
