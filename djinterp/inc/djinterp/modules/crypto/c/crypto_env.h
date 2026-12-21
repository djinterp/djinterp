/*******************************************************************************
* djinterp [crypto]                                                 crypto_env.h
*
*   What cryptographic tools the machine a program runs on has: the run-time
* half of env_crypto.h, which says only what a build can try. A probe opens
* each system tool this build includes, records its version and the
* algorithms it offers, runs the self-tests a context would, and closes it
* again; djinterp's own provider is tested too, and listed first.
*   A report is plain data, and d_crypto_env_format writes it as a short
* table, as `dkey env` prints it.
*
* HOW TO USE
* ----------
*     struct dj_crypto_env_report report;
*     char                        text[2048];
*
*     d_crypto_env_probe(&report);
*     d_crypto_env_format(&report, text, sizeof(text), NULL);
*     fputs(text, stdout);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The tools listed and their order come from cfg_crypto.h and
* env_crypto.h; this header adds no knob.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/crypto/c/crypto_env.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REPORTS
    -------
    1.  Types
         1.  D_CRYPTO_ENV_TOOLS_MAX
         2.  D_CRYPTO_ENV_VERSION_MAX
         3.  dj_crypto_env_tool
         4.  dj_crypto_env_report
    2.  Probing
    3.  Writing
*/

#ifndef DJINTERP_C_CRYPTO_ENV_H
#define DJINTERP_C_CRYPTO_ENV_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./crypto_common.h"      // D_CRYPTO_API
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  REPORTS
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// D_CRYPTO_ENV_TOOLS_MAX
//   constant: the tools one report holds: djinterp's own and the system's.
#define D_CRYPTO_ENV_TOOLS_MAX   8u

// 1.1.2
// D_CRYPTO_ENV_VERSION_MAX
//   constant: the room for a tool's version text, its terminator included;
// a longer text is cut.
#define D_CRYPTO_ENV_VERSION_MAX 64u

// 1.1.3
// dj_crypto_env_tool
//   type: what a probe found of one tool.
struct dj_crypto_env_tool
{
    const char* name;      // "builtin", "openssl", ...
    uint32_t    compiled;  // 1 where this build includes it
    uint32_t    present;   // 1 where it opened on this machine
    uint32_t    offered;   // the algorithms it offers, a mask
    uint32_t    passed;    // those whose self-tests it passed
    char        version[D_CRYPTO_ENV_VERSION_MAX];  // or empty
};

// 1.1.4
// dj_crypto_env_report
//   type: what a probe found of all of them.
struct dj_crypto_env_report
{
    uint32_t                  size;     // sizeof(struct dj_crypto_env_report)
    uint32_t                  count;    // tools listed
    uint32_t                  backend;  // the build's default backend
    uint32_t                  reserved; // 0
    const char*               random;   // the operating system's source
    const char*               loader;   // how libraries are opened
    struct dj_crypto_env_tool tools[D_CRYPTO_ENV_TOOLS_MAX];
};

// 1.2    Probing
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Finds what cryptographic tools this machine has.
 *
 * @note Each system tool is opened, self-tested and closed again; nothing
 *       stays open after the call.
 *
 * @param[out] _report  the report.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a null report.
 */
D_CRYPTO_API
int
d_crypto_env_probe(
    struct dj_crypto_env_report* _report
);

// 1.3    Writing
//------------------------------------------------------------------------------

/**
 * @brief Writes a report as a short table, NUL-terminated.
 *
 * @param[in]  _report    the report.
 * @param[out] _out       the room for the text; may be NULL with a
 *                        capacity of 0, to learn the size.
 * @param[in]  _capacity  its size.
 * @param[out] _needed    where to put the text's length without its
 *                        terminator; may be NULL.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_SIZE where the room is too
 *         small, the text then cut at the room's end; or
 *         D_CRYPTO_STATUS_INVALID for a null report.
 */
D_CRYPTO_API
int
d_crypto_env_format(
    const struct dj_crypto_env_report* _report,
    char*                              _out,
    size_t                             _capacity,
    size_t*                            _needed
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CRYPTO_ENV_H
