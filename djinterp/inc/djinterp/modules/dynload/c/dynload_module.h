/*******************************************************************************
* djinterp [dynload]                                            dynload_module.h
*
*   What a loadable module is: the one header a module's author needs. A
* module is a shared library that exports one function,
* d_dynload_module_entry, returning a record (struct dj_dynload_module) that
* says what the module is, what it offers, and how it starts and stops.
*   What a module offers is interfaces: named, versioned tables, almost
* always of function pointers, which a host looks up by name and version
* (dynload.h, d_dynload_interface). Only C records cross between a module
* and its host, so a module may be written in C or C++, and built with
* another compiler than its host's, as long as both share the layout
* fingerprint below.
*   A module needs nothing from the dynload library: it includes this header
* and links nothing of dynload's.
*   The layout fingerprint. A record carries two words its build computed
* from the sizes of the basic types, the byte order, and
* D_CFG_DYNLOAD_LAYOUT_EXTRA; a host refuses a module whose fingerprint is
* not its own. A version check alone cannot catch a module built with other
* sizes or knobs; this can.
*   Lifetime. A host calls init once, after the module is verified and
* loaded and before any interface is looked up, and fini once, before the
* module is unloaded. Neither may call into the loader that loaded the
* module. A module that cannot be unloaded safely (it starts threads it
* does not stop, or registers handlers with something that outlives it)
* says so with D_DYNLOAD_MODULE_RESIDENT, and is never unloaded.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/dynload/c/dynload_module.h"
*
*     static int greet(const char* who) { ... }
*     static const struct greeter_api API = { greet };
*     static const struct dj_dynload_interface INTERFACES[] =
*     {
*         D_DYNLOAD_INTERFACE("example.greeter", 1u, API)
*     };
*     static const struct dj_dynload_module MODULE =
*         D_DYNLOAD_MODULE("example", "1.0.0", 0u, INTERFACES, 1u,
*                          NULL, NULL);
*
*     D_DYNLOAD_EXPORT
*     const struct dj_dynload_module*
*     d_dynload_module_entry(void)
*     {
*         return &MODULE;
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_DYNLOAD_LAYOUT_EXTRA (cfg_dynload.h), folded into the fingerprint.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/dynload/c/dynload_module.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IDENTITY
    --------
    1.  Constants
         1.  D_DYNLOAD_ABI
         2.  D_DYNLOAD_ENTRY_SYMBOL
         3.  D_DYNLOAD_NAME_MAX
         4.  D_DYNLOAD_VERSION_MAX
         5.  D_DYNLOAD_PLATFORM_MAX
         6.  D_DYNLOAD_MODULE_RESIDENT
    2.  The layout fingerprint
         1.  D_DYNLOAD_LAYOUT_0
         2.  D_DYNLOAD_LAYOUT_1
    3.  Export
         1.  D_DYNLOAD_API
         2.  D_DYNLOAD_EXPORT
2.  RECORDS
    -------
    1.  The host
         1.  D_DYNLOAD_LOG_ERROR
         2.  D_DYNLOAD_LOG_WARNING
         3.  D_DYNLOAD_LOG_INFO
         4.  dj_dynload_host
    2.  Interfaces
         1.  dj_dynload_interface
         2.  D_DYNLOAD_INTERFACE
    3.  The module
         1.  dj_dynload_module
         2.  D_DYNLOAD_MODULE
         3.  dj_dynload_entry_fn
*/

#ifndef DJINTERP_C_DYNLOAD_MODULE_H
#define DJINTERP_C_DYNLOAD_MODULE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"                   // framework root
#include "../../../env/c/env_vendor_attributes.h"  // D_EXPORT, D_IMPORT
#include "../env/env_dynload.h"                    // D_ENV_DYNLOAD_*
#include "../config/c/cfg_dynload.h"               // D_CFG_DYNLOAD_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  IDENTITY
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_DYNLOAD_ABI
//   constant: the records' interface. A host refuses a module of another;
// records grow by their size members, as djinterp's do, without a new one.
#define D_DYNLOAD_ABI             1u

// 1.1.2
// D_DYNLOAD_ENTRY_SYMBOL
//   constant: the name of the function every module exports.
#define D_DYNLOAD_ENTRY_SYMBOL    "d_dynload_module_entry"

// 1.1.3
// D_DYNLOAD_NAME_MAX
//   constant: the longest module name: a lowercase letter, then lowercase
// letters, digits and '_', 64 in all. An interface's name may hold '.' too.
#define D_DYNLOAD_NAME_MAX        64u

// 1.1.4
// D_DYNLOAD_VERSION_MAX
//   constant: the longest version text, MAJOR.MINOR.PATCH, each part a
// decimal number of at most 9 digits.
#define D_DYNLOAD_VERSION_MAX     32u

// 1.1.5
// D_DYNLOAD_PLATFORM_MAX
//   constant: the longest platform name a signature may give.
#define D_DYNLOAD_PLATFORM_MAX    48u

// 1.1.6
// D_DYNLOAD_MODULE_RESIDENT
//   constant: a module flag: once loaded, the module stays until the
// process ends; d_dynload_unload refuses it, and fini is never called.
#define D_DYNLOAD_MODULE_RESIDENT 0x1u

// 1.2    The layout fingerprint
//------------------------------------------------------------------------------
// 1.2.1
// D_DYNLOAD_LAYOUT_0
//   constant: the fingerprint's first word: the sizes of a pointer, size_t,
// long and int, a byte each.
#define D_DYNLOAD_LAYOUT_0                                                     \
    ( (uint32_t)sizeof(void*)          |                                       \
      ((uint32_t)sizeof(size_t) << 8)  |                                       \
      ((uint32_t)sizeof(long) << 16)   |                                       \
      ((uint32_t)sizeof(int) << 24) )

// 1.2.2
// D_DYNLOAD_LAYOUT_1
//   constant: the fingerprint's second word: the byte order, the sizes of
// double and of a function pointer, and D_CFG_DYNLOAD_LAYOUT_EXTRA in the
// high half.
#define D_DYNLOAD_LAYOUT_1                                                     \
    ( ((uint32_t)D_ENV_ARCH_ENDIAN & 0xFu)                     |               \
      (((uint32_t)sizeof(double) & 0xFu) << 4)                 |               \
      (((uint32_t)sizeof(void (*)(void)) & 0xFFu) << 8)        |               \
      (((uint32_t)D_INTERNAL_DYNLOAD_LAYOUT_EXTRA & 0xFFFFu) << 16) )

// 1.3    Export
//------------------------------------------------------------------------------
// 1.3.1
// D_DYNLOAD_API
//   macro: marks a function of the dynload library for export, when the
// library is built shared (env_vendor_attributes.h, 6.1.4).
#if defined(D_DYNLOAD_SHARED)
    #if defined(D_DYNLOAD_BUILDING)
        #define D_DYNLOAD_API D_EXPORT
    #else
        #define D_DYNLOAD_API D_IMPORT
    #endif
#else
    #define D_DYNLOAD_API
#endif

// 1.3.2
// D_DYNLOAD_EXPORT
//   macro: marks a module's entry function: C linkage, exported from the
// module's shared library whatever its default visibility.
#define D_DYNLOAD_EXPORT D_EXTERN_C D_EXPORT


//==============================================================================
// 2.  RECORDS
//==============================================================================

// 2.1    The host
//------------------------------------------------------------------------------
// 2.1.1
// D_DYNLOAD_LOG_ERROR
//   constant: a log line's level: something failed.
#define D_DYNLOAD_LOG_ERROR   1u

// 2.1.2
// D_DYNLOAD_LOG_WARNING
//   constant: a log line's level: something is wrong but not fatal.
#define D_DYNLOAD_LOG_WARNING 2u

// 2.1.3
// D_DYNLOAD_LOG_INFO
//   constant: a log line's level: something a user may want to know.
#define D_DYNLOAD_LOG_INFO    3u

// 2.1.4
// dj_dynload_host
//   type: what a host gives each module's init and fini: who it is, and the
// services it offers. log may be null; a module that logs checks first.
// context is the host's own, for log and for any service a program adds
// behind it.
struct dj_dynload_host
{
    uint32_t    abi;       // D_DYNLOAD_ABI
    uint32_t    size;      // sizeof(struct dj_dynload_host), as built
    const char* version;   // djinterp's version, D_VERSION_STRING
    const char* platform;  // D_ENV_DYNLOAD_PLATFORM
    void*       context;   // the host's own
    void      (*log)(void*       _context,
                     uint32_t    _level,
                     const char* _module,
                     const char* _text);
};

// 2.2    Interfaces
//------------------------------------------------------------------------------
// 2.2.1
// dj_dynload_interface
//   type: one interface a module offers: its name ("example.greeter",
// lowercase letters, digits, '_' and '.'), its version, and its table, with
// the table's size, so that a host built against a shorter table still
// finds the members it knows.
struct dj_dynload_interface
{
    uint32_t    size;        // sizeof(struct dj_dynload_interface)
    uint32_t    abi;         // the interface's own version
    const char* name;        // its name
    const void* table;       // its table
    uint32_t    table_size;  // sizeof the table
    uint32_t    reserved;    // 0
};

// 2.2.2
// D_DYNLOAD_INTERFACE
//   macro: an initializer for a dj_dynload_interface over a table object.
#define D_DYNLOAD_INTERFACE(_name, _abi, _table)                               \
    { (uint32_t)sizeof(struct dj_dynload_interface),                           \
      (_abi),                                                                  \
      (_name),                                                                 \
      (const void*)&(_table),                                                  \
      (uint32_t)sizeof(_table),                                                \
      0u }

// 2.3    The module
//------------------------------------------------------------------------------
// 2.3.1
// dj_dynload_module
//   type: a module's record. Its name and version must be the ones its
// signature gives. init may be null; where it is not, it returns 0 for
// success, and anything else refuses the load, after which fini is not
// called. state is the module's own, given back to fini.
struct dj_dynload_module
{
    uint32_t                           abi;              // D_DYNLOAD_ABI
    uint32_t                           size;             // sizeof the record
    uint32_t                           layout[2];        // the fingerprint
    const char*                        name;             // "example"
    const char*                        version;          // "1.0.0"
    uint32_t                           flags;            // D_DYNLOAD_MODULE_*
    uint32_t                           interface_count;  // entries
    const struct dj_dynload_interface* interfaces;       // or null

    int  (*init)(const struct dj_dynload_host* _host, void** _state);
    void (*fini)(const struct dj_dynload_host* _host, void* _state);
};

// 2.3.2
// D_DYNLOAD_MODULE
//   macro: an initializer for a module's record, its ABI, size and
// fingerprint filled in by this build.
#define D_DYNLOAD_MODULE(_name,                                                \
                         _version,                                             \
                         _flags,                                               \
                         _interfaces,                                          \
                         _count,                                               \
                         _init,                                                \
                         _fini)                                                \
    { D_DYNLOAD_ABI,                                                           \
      (uint32_t)sizeof(struct dj_dynload_module),                              \
      { D_DYNLOAD_LAYOUT_0, D_DYNLOAD_LAYOUT_1 },                              \
      (_name),                                                                 \
      (_version),                                                              \
      (_flags),                                                                \
      (_count),                                                                \
      (_interfaces),                                                           \
      (_init),                                                                 \
      (_fini) }

// 2.3.3
// dj_dynload_entry_fn
//   type: the entry function every module exports as
// D_DYNLOAD_ENTRY_SYMBOL.
typedef const struct dj_dynload_module* (*dj_dynload_entry_fn)(void);


#endif  // DJINTERP_C_DYNLOAD_MODULE_H
