/*******************************************************************************
* djinterp [net]                                                       cfg_tls.h
*
* Build-time configuration for the TLS modules.
*   Buffer sizing, the policy floor every configuration is validated against,
* and the engine enables for the modules derived from the common kernel.
*
*   targets:  net/tls/tls.h -> D_INTERNAL_TLS_IO_BUFFER,
*             D_INTERNAL_TLS_PINS_MAX, D_INTERNAL_TLS_ALLOW_LEGACY,
*             D_INTERNAL_TLS_KEYLOG, D_INTERNAL_TLS_OPENSSL
*   requires: cfg_common.h; env/net/ssl/env_ssl.h (engine defaults)
*
* HOW TO USE
* ----------
*   Not included by a caller: dconfig.h includes it, and so does tls.h. Set a
* knob before the first of them, with -D, in cfg_custom.h or in the including
* file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A dj_tls_config chooses
* within these bounds, its min_version, pin_count and keylog among them.
*
* CONFIGURATION
* -------------
*   D_CFG_TLS_IO_BUFFER: each session's staging buffer, and the most it reads
* from its transport at once, 8192 bytes. D_CFG_TLS_PINS_MAX: the fingerprints
* one configuration may pin, 4, from 1 to 64. D_CFG_TLS_ALLOW_LEGACY: 0, the
* default, refuses TLS 1.0 and 1.1 as a minimum with D_TLS_ERROR_INSECURE.
* D_CFG_TLS_KEYLOG: 0, the default, refuses a configuration that sets keylog
* with D_TLS_ERROR_UNSUPPORTED. D_CFG_TLS_OPENSSL: build the OpenSSL-family
* engine, by default wherever OpenSSL 1.1.0 or later, LibreSSL or BoringSSL is
* installed (D_ENV_SSL_CAN_OPENSSL).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/config/c/tls/cfg_tls.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KERNEL
    ------
    1.  Buffering
         1.  D_CFG_TLS_IO_BUFFER
         2.  D_CFG_TLS_PINS_MAX
    2.  Policy
         1.  D_CFG_TLS_ALLOW_LEGACY
         2.  D_CFG_TLS_KEYLOG
2.  ENGINES
    -------
    1.  Environment-defaulted enables
         1.  D_CFG_TLS_OPENSSL
3.  VALIDATION
    ----------
    1.  Knob validation
4.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_TLS_IO_BUFFER
         2.  D_INTERNAL_TLS_PINS_MAX
         3.  D_INTERNAL_TLS_ALLOW_LEGACY
         4.  D_INTERNAL_TLS_KEYLOG
         5.  D_INTERNAL_TLS_OPENSSL
*/

#ifndef DJINTERP_CONFIG_C_NET_TLS_CFG_TLS_H
#define DJINTERP_CONFIG_C_NET_TLS_CFG_TLS_H 1

// djinterp
#include "../../../../../config/cfg_common.h"    // D_CFG_IS_BOOL, D_CFG_NORM
#include "../../../env/ssl/env_ssl.h"            // D_ENV_SSL_CAN_OPENSSL


//==============================================================================
// 1.  KERNEL
//==============================================================================
// knobs read by the common kernel, net/tls/tls.h. They size its buffers and
// fix the policy floor every configuration is validated against; none depends
// on a TLS library.

// 1.1    Buffering
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_TLS_IO_BUFFER
//   brief: capacity in bytes of each session's outbound staging buffer, and
// the most a session reads from its transport in one call, through a stack
// buffer of the same size. Default 8192, which moves the longest TLS record
// (18437 bytes with its header) in three calls. A server holding many idle
// sessions may lower it; a bulk transfer may raise it. Must lie in
// [512, 65536].
#ifndef D_CFG_TLS_IO_BUFFER
#   define D_CFG_TLS_IO_BUFFER 8192
#endif  // D_CFG_TLS_IO_BUFFER

// 1.1.2
// D_CFG_TLS_PINS_MAX
//   brief: how many certificate fingerprints one configuration may pin. Default
// 4: the current certificate, its successor, and spares. Each pin costs 32
// bytes in every dj_tls_config and dj_tls_context. Must lie in [1, 64].
#ifndef D_CFG_TLS_PINS_MAX
#   define D_CFG_TLS_PINS_MAX 4
#endif  // D_CFG_TLS_PINS_MAX

// 1.2    Policy
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_TLS_ALLOW_LEGACY
//   brief: permit TLS 1.0 and 1.1 as a configuration's minimum version (1),
// or refuse such configurations with D_TLS_ERROR_INSECURE (0, the default).
// RFC 8996 deprecates both versions. A build that must reach old servers opts
// in here, and even then each configuration must ask for them explicitly.
// SSL 3.0 is refused regardless (RFC 7568), with the same code. (Until
// 2026.10.31 both refusals reported D_TLS_ERROR_UNSUPPORTED, which says the
// build cannot, not that it will not.)
#ifndef D_CFG_TLS_ALLOW_LEGACY
#   define D_CFG_TLS_ALLOW_LEGACY 0
#endif  // D_CFG_TLS_ALLOW_LEGACY

// 1.2.2
// D_CFG_TLS_KEYLOG
//   brief: honour dj_tls_config.keylog (1), or refuse configurations that set
// it with D_TLS_ERROR_UNSUPPORTED (0, the default). A key log records the
// secrets that decrypt a session, in the NSS key-log format packet analyzers
// read. It is a debugging aid, and a build must ask for it.
#ifndef D_CFG_TLS_KEYLOG
#   define D_CFG_TLS_KEYLOG 0
#endif  // D_CFG_TLS_KEYLOG


//==============================================================================
// 2.  ENGINES
//==============================================================================
// which engines - the derived modules binding the kernel to a TLS library -
// are built. Each defaults to what env_ssl.h detected; forcing one on where
// the environment cannot support it is an error in section 3.

// 2.1    Environment-defaulted enables
//------------------------------------------------------------------------------
// 2.1.1
// D_CFG_TLS_OPENSSL
//   brief: build the OpenSSL-family engine (1) or not (0). Defaults to
// D_ENV_SSL_CAN_OPENSSL: on wherever OpenSSL 1.1.0 or later, LibreSSL, or
// BoringSSL is installed.
#ifndef D_CFG_TLS_OPENSSL
#   define D_CFG_TLS_OPENSSL D_ENV_SSL_CAN_OPENSSL
#endif  // D_CFG_TLS_OPENSSL


//==============================================================================
// 3.  VALIDATION
//==============================================================================

// 3.1    Knob validation
//------------------------------------------------------------------------------
#if ( (D_CFG_NORM(D_CFG_TLS_IO_BUFFER) < 512) ||                               \
      (D_CFG_NORM(D_CFG_TLS_IO_BUFFER) > 65536) )
#   error "cfg_tls: D_CFG_TLS_IO_BUFFER must lie in [512, 65536]"
#endif

#if ( (D_CFG_NORM(D_CFG_TLS_PINS_MAX) < 1) ||                                  \
      (D_CFG_NORM(D_CFG_TLS_PINS_MAX) > 64) )
#   error "cfg_tls: D_CFG_TLS_PINS_MAX must lie in [1, 64]"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TLS_ALLOW_LEGACY)
#   error "cfg_tls: D_CFG_TLS_ALLOW_LEGACY must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TLS_KEYLOG)
#   error "cfg_tls: D_CFG_TLS_KEYLOG must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TLS_OPENSSL)
#   error "cfg_tls: D_CFG_TLS_OPENSSL must be 0 or 1"
#endif

#if ( (D_CFG_IS_ON(D_CFG_TLS_OPENSSL)) &&                                      \
      (!D_ENV_SSL_CAN_OPENSSL) )
#   error "cfg_tls: D_CFG_TLS_OPENSSL requires an OpenSSL-family library"
#endif


//==============================================================================
// 4.  RESOLVED VALUES
//==============================================================================
// the effective values modules read. Module code reads these, never the
// D_CFG_TLS_* knobs directly.

// 4.1    Effective values
//------------------------------------------------------------------------------
// 4.1.1
// D_INTERNAL_TLS_IO_BUFFER
//   value: the resolved staging-buffer and read-chunk size, in bytes.
#define D_INTERNAL_TLS_IO_BUFFER    D_CFG_NORM(D_CFG_TLS_IO_BUFFER)

// 4.1.2
// D_INTERNAL_TLS_PINS_MAX
//   value: the resolved pin capacity of a configuration.
#define D_INTERNAL_TLS_PINS_MAX     D_CFG_NORM(D_CFG_TLS_PINS_MAX)

// 4.1.3
// D_INTERNAL_TLS_ALLOW_LEGACY
//   value: 1 if TLS 1.0 and 1.1 may be configured.
#define D_INTERNAL_TLS_ALLOW_LEGACY D_CFG_NORM(D_CFG_TLS_ALLOW_LEGACY)

// 4.1.4
// D_INTERNAL_TLS_KEYLOG
//   value: 1 if key logging may be configured.
#define D_INTERNAL_TLS_KEYLOG       D_CFG_NORM(D_CFG_TLS_KEYLOG)

// 4.1.5
// D_INTERNAL_TLS_OPENSSL
//   value: 1 if the OpenSSL-family engine is built.
#define D_INTERNAL_TLS_OPENSSL      D_CFG_NORM(D_CFG_TLS_OPENSSL)


#endif  // DJINTERP_CONFIG_C_NET_TLS_CFG_TLS_H
