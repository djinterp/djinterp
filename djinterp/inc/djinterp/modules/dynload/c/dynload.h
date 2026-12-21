/*******************************************************************************
* djinterp [dynload]                                                   dynload.h
*
*   Loading signed djinterp modules at run time, and unloading them. A
* loader (struct dj_dynload) holds a program's trusted keys, the directories
* it looks in, and the modules it has loaded, each counted by the
* references taken to it.
*   Loading. d_dynload_load finds a module's file, "NAME" plus the
* platform's suffix, in the first directory that has one (a file found but
* refused is never passed over for a later directory), and its signature
* beside it (dynload_sig.h). Before a byte of the module runs:
*     - the signature is read and parsed strictly, its name must be the one
*       asked for, its platform and ABI the host's, and its key one of the
*       program's;
*     - the signature must verify;
*     - the module is read once, through a descriptor the loader opened
*       without following a link, and its size and SHA-512 must be the
*       signed ones;
*     - those exact bytes are what the system's loader loads
*       (cfg_dynload.h, D_CFG_DYNLOAD_STAGE, says how).
* Then the module's record must have the host's ABI and layout fingerprint
* and the signed name and version, and its init must succeed. A load that
* fails at any step leaves nothing behind.
*   Unloading. Every load and every d_dynload_acquire is a reference;
* d_dynload_release drops one. d_dynload_unload calls the module's fini and
* unloads it, but only once no reference is held: a module in use is never
* unloaded under its user. A loader made with D_DYNLOAD_AUTO_UNLOAD unloads
* a module as its last reference is released. Unloading hands the module
* back to the system's loader, which frees it unless something else holds
* it or it was linked not to be unloaded (-z nodelete, or C++'s unique
* symbols); such a module stays in memory, and under the path method it is
* not loaded again from the same path (D_DYNLOAD_STATUS_LOAD), since the
* system's loader would give back the old copy rather than the file read.
*   References. A reference names a loader's slot and its generation, which
* changes when the slot's module is unloaded; so a reference kept after its
* module is gone is refused with D_DYNLOAD_STATUS_STALE, never followed.
*   Threads. Every operation takes the loader's lock, so one loader may be
* used from any number of threads. A module's init and fini run under it,
* and must not call into the same loader.
*   What a signature does not cover: the libraries a module itself links
* (its DT_NEEDED entries, its import table) are found by the system's
* loader as for any library. A module that needs others brings them
* signed, as modules of their own, or links them statically.
*
* HOW TO USE
* ----------
*     static const struct dj_dynload_key KEYS[] =
*     {
*         { "release", { 0x3d, 0x40, ... } }
*     };
*     static const char* const DIRS[] = { "/usr/lib/myprogram/modules" };
*     struct dj_dynload_options options;
*     struct dj_dynload_slot    room[8];
*     struct dj_dynload         loader;
*     struct dj_dynload_ref     ref;
*
*     d_dynload_options_init(&options);
*     options.keys            = KEYS;
*     options.key_count       = 1;
*     options.directories     = DIRS;
*     options.directory_count = 1;
*     d_dynload_init(&loader, &options, room, 8);
*
*     if (d_dynload_load(&loader, "example", NULL, &ref) ==
*         D_DYNLOAD_STATUS_OK)
*     {
*         const struct greeter_api* api =
*             d_dynload_interface(&ref, "example.greeter", 1u,
*                                 sizeof(struct greeter_api));
*         ...
*         d_dynload_release(&ref);
*     }
*
*     d_dynload_unload(&loader, "example");
*     d_dynload_fini(&loader);
*
* OPTIONS
* -------
*   A loader's options (struct dj_dynload_options): its trusted keys, its
* directories, the crypto context that verifies (crypto.h), the host record
* modules receive, and D_DYNLOAD_AUTO_UNLOAD. A request (struct
* dj_dynload_request) may name a module's file directly, ask for a minimum
* version, and give room for a message saying why a load failed.
*
* CONFIGURATION
* -------------
*   cfg_dynload.h: D_CFG_DYNLOAD_STAGE, the limits on files and paths, and
* D_CFG_DYNLOAD_LAYOUT_EXTRA.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/dynload/c/dynload.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LOADER
    ----------
    1.  Options
         1.  D_DYNLOAD_AUTO_UNLOAD
         2.  dj_dynload_key
         3.  dj_dynload_options
    2.  State
         1.  dj_dynload_slot
         2.  dj_dynload
         3.  dj_dynload_ref
    3.  Making and finishing a loader
2.  MODULES
    -------
    1.  Requests and answers
         1.  dj_dynload_request
         2.  dj_dynload_info
    2.  Loading
    3.  References
    4.  Using a module
    5.  Unloading
*/

#ifndef DJINTERP_C_DYNLOAD_H
#define DJINTERP_C_DYNLOAD_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"           // framework root
#include "../../../c/sync/dmutex.h"        // dj_mutex_t
#include "../../crypto/c/crypto.h"         // dj_crypto
#include "./dynload_module.h"              // dj_dynload_module, _host
#include "./dynload_sig.h"                 // D_DYNLOAD_STATUS_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  THE LOADER
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// D_DYNLOAD_AUTO_UNLOAD
//   constant: a loader flag: a module is unloaded as soon as its last
// reference is released, unless it is resident.
#define D_DYNLOAD_AUTO_UNLOAD 0x1u

// 1.1.2
// dj_dynload_key
//   type: a key the program trusts: its name, for messages and reports, and
// its Ed25519 public key.
struct dj_dynload_key
{
    const char*   name;                                // "release"
    unsigned char key[D_CRYPTO_ED25519_PUBLIC_BYTES];  // the public key
};

// 1.1.3
// dj_dynload_options
//   type: what a loader is made with. The arrays and strings it points to
// are the caller's, and must outlive the loader.
struct dj_dynload_options
{
    uint32_t                      size;             // sizeof, as built
    uint32_t                      flags;            // D_DYNLOAD_AUTO_UNLOAD
    const struct dj_dynload_key*  keys;             // the trusted keys
    uint32_t                      key_count;        // how many
    uint32_t                      directory_count;  // how many directories
    const char* const*            directories;      // where modules are
    const struct dj_crypto*       crypto;           // or null: djinterp's
                                                    // own
    const struct dj_dynload_host* host;             // or null: the loader's
                                                    // own record
};

// 1.2    State
//------------------------------------------------------------------------------
// 1.2.1
// dj_dynload_slot
//   type: room for one loaded module. A loader is given an array of them
// and keeps its modules there; their members are the loader's.
struct dj_dynload_slot
{
    uint32_t                        state;             // empty or loaded
    uint32_t                        generation;        // changes on unload
    uint32_t                        refs;              // references held
    uint32_t                        key;               // the key's index
    uint32_t                        version_parts[3];  // the version
    int32_t                         stage;             // the memory file it
                                                       // was loaded from,
                                                       // or -1
    void*                           library;           // the system's handle
    const struct dj_dynload_module* record;            // the module's record
    void*                           module_state;      // what init gave
    char                            name[D_DYNLOAD_NAME_MAX + 1u];
    char                            version[D_DYNLOAD_VERSION_MAX + 1u];
    char                            path[D_CFG_DYNLOAD_PATH_MAX];
};

// 1.2.2
// dj_dynload
//   type: a loader. Made by d_dynload_init, finished by d_dynload_fini; not
// copied or moved while live.
struct dj_dynload
{
    uint32_t                  size;      // sizeof(struct dj_dynload)
    uint32_t                  live;      // 1 between init and fini
    uint32_t                  capacity;  // slots
    uint32_t                  reserved;  // 0
    struct dj_dynload_options options;   // as given
    struct dj_dynload_host    host;      // the record modules receive
    struct dj_dynload_slot*   slots;     // the caller's room
    dj_mutex_t                lock;      // over everything above
};

// 1.2.3
// dj_dynload_ref
//   type: a reference to a loaded module.
struct dj_dynload_ref
{
    struct dj_dynload* loader;      // whose
    uint32_t           slot;        // which
    uint32_t           generation;  // the slot's, when it was taken
};

// 1.3    Making and finishing a loader
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Fills options with their defaults: no keys, no directories,
 *        djinterp's own crypto, the loader's own host record, no flags.
 *
 * @param[out] _options  the options.
 */
D_DYNLOAD_API
void
d_dynload_options_init(
    struct dj_dynload_options* _options
);

/**
 * @brief Makes a loader.
 *
 * @param[out] _loader    the loader.
 * @param[in]  _options   its options, copied; the arrays they point to are
 *                        not.
 * @param[in]  _room      the slots it keeps modules in.
 * @param[in]  _capacity  how many; at least 1.
 * @return D_DYNLOAD_STATUS_OK; D_DYNLOAD_STATUS_INVALID for a null
 *         argument, no room, options out of shape (a key with no name, a
 *         directory that is null); D_DYNLOAD_STATUS_SYSTEM where the lock
 *         cannot be made.
 * @post On success the loader is live and must be finished.
 */
D_DYNLOAD_API
int
d_dynload_init(
    struct dj_dynload*               _loader,
    const struct dj_dynload_options* _options,
    struct dj_dynload_slot*          _room,
    uint32_t                         _capacity
);

/**
 * @brief Finishes a loader: unloads every module no one references.
 *
 * @note A resident module is not unloaded or finished: it stays in the
 *       process, which the loader no longer tracks.
 *
 * @param[in,out] _loader  the loader.
 * @return D_DYNLOAD_STATUS_OK, after which the loader is not live;
 *         D_DYNLOAD_STATUS_BUSY where a module is still referenced, in
 *         which case the loader stays live with that module, and fini may
 *         be called again once its references are released;
 *         D_DYNLOAD_STATUS_INVALID for a loader that is not live.
 */
D_DYNLOAD_API
int
d_dynload_fini(
    struct dj_dynload* _loader
);

D_EXTERN_C_END


//==============================================================================
// 2.  MODULES
//==============================================================================

// 2.1    Requests and answers
//------------------------------------------------------------------------------
// 2.1.1
// dj_dynload_request
//   type: what a load may ask beyond a name. Every member may be zero.
struct dj_dynload_request
{
    uint32_t    size;          // sizeof(struct dj_dynload_request)
    uint32_t    reserved;      // 0
    const char* path;          // the module's file, instead of a search
    const char* min_version;   // the oldest version taken, or null
    char*       message;       // room for why a load failed, or null
    size_t      message_size;  // its size
};

// 2.1.2
// dj_dynload_info
//   type: what a loader knows of a loaded module. The strings are the
// loader's, and valid while a reference to the module is held.
struct dj_dynload_info
{
    const char* name;     // its name
    const char* version;  // its version
    const char* path;     // the file it was loaded from
    const char* key;      // the name of the key that signed it
    uint32_t    refs;     // references held
    uint32_t    flags;    // its record's D_DYNLOAD_MODULE_* flags
};

// 2.2    Loading
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Loads a module, or takes another reference to it where it is
 *        loaded.
 *
 * @param[in,out] _loader   the loader.
 * @param[in]     _name     the module's name.
 * @param[in]     _request  what else is asked; may be NULL.
 * @param[out]    _ref      the reference, zeroed on failure.
 * @return D_DYNLOAD_STATUS_OK, or the status of the first check that
 *         failed (dynload_sig.h, 1.1); where the request has room, a
 *         message there says why, naming the file.
 * @post On success the caller holds a reference and must release it.
 */
D_DYNLOAD_API
int
d_dynload_load(
    struct dj_dynload*               _loader,
    const char*                      _name,
    const struct dj_dynload_request* _request,
    struct dj_dynload_ref*           _ref
);

// 2.3    References
//------------------------------------------------------------------------------

/**
 * @brief Takes another reference to a loaded module.
 *
 * @param[in]  _ref   a reference held.
 * @param[out] _copy  the new reference, zeroed on failure.
 * @return D_DYNLOAD_STATUS_OK, D_DYNLOAD_STATUS_STALE, or
 *         D_DYNLOAD_STATUS_INVALID.
 * @post On success the caller holds one more reference.
 */
D_DYNLOAD_API
int
d_dynload_acquire(
    const struct dj_dynload_ref* _ref,
    struct dj_dynload_ref*       _copy
);

/**
 * @brief Releases a reference, and zeroes it.
 *
 * @param[in,out] _ref  the reference.
 * @return D_DYNLOAD_STATUS_OK, D_DYNLOAD_STATUS_STALE, or
 *         D_DYNLOAD_STATUS_INVALID.
 * @post Every pointer the reference gave (interfaces, info) may be invalid
 *       once no reference to the module is held.
 */
D_DYNLOAD_API
int
d_dynload_release(
    struct dj_dynload_ref* _ref
);

// 2.4    Using a module
//------------------------------------------------------------------------------

/**
 * @brief Finds an interface a module offers.
 *
 * @param[in] _ref       a reference held.
 * @param[in] _name      the interface's name.
 * @param[in] _abi       its version, which must be the module's exactly.
 * @param[in] _min_size  the table's size the caller needs, at most the
 *                       module's.
 * @return the table, valid while a reference is held; NULL where the
 *         reference is stale or the module offers no such interface.
 */
D_DYNLOAD_API
const void*
d_dynload_interface(
    const struct dj_dynload_ref* _ref,
    const char*                  _name,
    uint32_t                     _abi,
    size_t                       _min_size
);

/**
 * @brief Describes a loaded module.
 *
 * @param[in]  _ref   a reference held.
 * @param[out] _info  the description.
 * @return D_DYNLOAD_STATUS_OK, D_DYNLOAD_STATUS_STALE, or
 *         D_DYNLOAD_STATUS_INVALID.
 */
D_DYNLOAD_API
int
d_dynload_info(
    const struct dj_dynload_ref* _ref,
    struct dj_dynload_info*      _info
);

/**
 * @brief Counts the modules a loader holds.
 *
 * @param[in] _loader  the loader.
 * @return how many; 0 for a loader that is not live.
 */
D_DYNLOAD_API
uint32_t
d_dynload_count(
    struct dj_dynload* _loader
);

// 2.5    Unloading
//------------------------------------------------------------------------------

/**
 * @brief Finishes and unloads a module no one references.
 *
 * @param[in,out] _loader  the loader.
 * @param[in]     _name    the module's name.
 * @return D_DYNLOAD_STATUS_OK; D_DYNLOAD_STATUS_BUSY while references are
 *         held; D_DYNLOAD_STATUS_RESIDENT for a resident module;
 *         D_DYNLOAD_STATUS_NOT_LOADED where none of the name is loaded;
 *         D_DYNLOAD_STATUS_INVALID.
 * @post On success every reference to the module is stale.
 */
D_DYNLOAD_API
int
d_dynload_unload(
    struct dj_dynload* _loader,
    const char*        _name
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DYNLOAD_H
