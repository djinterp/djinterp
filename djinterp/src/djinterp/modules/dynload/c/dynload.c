/*******************************************************************************
* djinterp [dynload]                                                   dynload.c
*
*   The loader (dynload.h): its slots and their references, the order of a
* load's checks, and unloading. The platform's part, opening files and
* handing bytes to the system's loader, is dynload_file.c's.
*   A load holds the loader's lock from its first check to its last, so two
* loads of one name cannot race, and a module's init runs before any other
* thread can find it. A slot's generation starts at 1 and changes each time
* its module is unloaded, so a reference, which carries the generation it
* was taken in, cannot reach a later module in the same slot.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/dynload/c/dynload.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/dynload/c/dynload.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "./dynload_internal.h"                      // files, libraries
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// D_INTERNAL_DYNLOAD_EMPTY, D_INTERNAL_DYNLOAD_LOADED
//   constant: a slot's states.
#define D_INTERNAL_DYNLOAD_EMPTY  0u
#define D_INTERNAL_DYNLOAD_LOADED 1u

// D_INTERNAL_DYNLOAD_SEPARATOR
//   constant: what joins a directory and a file's name.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #define D_INTERNAL_DYNLOAD_SEPARATOR "\\"
#else
    #define D_INTERNAL_DYNLOAD_SEPARATOR "/"
#endif

/*
d_dynload_status_name
  A switch over dynload_sig.h's codes.
*/
const char*
d_dynload_status_name(
    int _status
)
{
    switch (_status)
    {
        case D_DYNLOAD_STATUS_OK:            return "ok";
        case D_DYNLOAD_STATUS_INVALID:       return "invalid argument";
        case D_DYNLOAD_STATUS_NOT_FOUND:     return "not found";
        case D_DYNLOAD_STATUS_NO_SIGNATURE:  return "no signature";
        case D_DYNLOAD_STATUS_MALFORMED:     return "malformed signature";
        case D_DYNLOAD_STATUS_BAD_SIGNATURE: return "bad signature";
        case D_DYNLOAD_STATUS_UNTRUSTED:     return "untrusted key";
        case D_DYNLOAD_STATUS_DIGEST:        return "module does not match "
                                                    "its signature";
        case D_DYNLOAD_STATUS_NAME:          return "wrong name";
        case D_DYNLOAD_STATUS_VERSION:       return "wrong version";
        case D_DYNLOAD_STATUS_PLATFORM:      return "wrong platform";
        case D_DYNLOAD_STATUS_INSECURE:      return "insecure file";
        case D_DYNLOAD_STATUS_TOO_LARGE:     return "too large";
        case D_DYNLOAD_STATUS_LOAD:          return "load failed";
        case D_DYNLOAD_STATUS_NO_ENTRY:      return "no entry";
        case D_DYNLOAD_STATUS_RECORD:        return "bad record";
        case D_DYNLOAD_STATUS_LAYOUT:        return "wrong layout";
        case D_DYNLOAD_STATUS_INIT:          return "init failed";
        case D_DYNLOAD_STATUS_BUSY:          return "busy";
        case D_DYNLOAD_STATUS_RESIDENT:      return "resident";
        case D_DYNLOAD_STATUS_FULL:          return "no room";
        case D_DYNLOAD_STATUS_STALE:         return "stale reference";
        case D_DYNLOAD_STATUS_UNSUPPORTED:   return "unsupported";
        case D_DYNLOAD_STATUS_SYSTEM:        return "system failure";
        case D_DYNLOAD_STATUS_NOT_LOADED:    return "not loaded";
        default:                             break;
    }

    return "unknown status";
}

/*
d_internal_dynload_say
  snprintf cuts what does not fit and always terminates.
*/
void
d_internal_dynload_say(
    char*       _message,
    size_t      _message_size,
    const char* _what,
    const char* _detail
)
{
    if ( (!_message) ||
         (_message_size == 0) )
    {
        return;
    }

    if (_detail)
    {
        (void)snprintf(_message, _message_size, "%s: %s", _what, _detail);
    }
    else
    {
        (void)snprintf(_message, _message_size, "%s", _what);
    }

    return;
}

/**
 * @brief Measures a string a module gives, never reading past a limit.
 *
 * @param[in] _s    the string.
 * @param[in] _max  the limit.
 * @return its length, or _max + 1 where it is longer than the limit.
 */
static size_t
d_internal_dynload_bounded(
    const char* _s,
    size_t      _max
)
{
    size_t length = 0;

    while ( (length <= _max) &&
            (_s[length] != '\0') )
    {
        ++length;
    }

    return length;
}

/**
 * @brief Checks a module's name, as the signature's reader does.
 *
 * @param[in] _name  the name.
 * @return true when it is a lowercase letter, then lowercase letters,
 *         digits and '_', at most D_DYNLOAD_NAME_MAX in all.
 */
static bool
d_internal_dynload_name_valid(
    const char* _name
)
{
    const size_t length = d_internal_dynload_bounded(_name, D_DYNLOAD_NAME_MAX);
    size_t       i;

    if ( (length == 0)                  ||
         (length > D_DYNLOAD_NAME_MAX)  ||
         (_name[0] < 'a')               ||
         (_name[0] > 'z') )
    {
        return false;
    }

    for (i = 1; i < length; ++i)
    {
        const char c = _name[i];

        if ( !( (c >= 'a') && (c <= 'z') )  &&
             !( (c >= '0') && (c <= '9') )  &&
             (c != '_') )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Checks an interface's name: lowercase letters, digits, '_' and
 *        '.', from 1 to D_DYNLOAD_NAME_MAX.
 *
 * @param[in] _name  the name.
 * @return true when it is one.
 */
static bool
d_internal_dynload_interface_name_valid(
    const char* _name
)
{
    const size_t length = d_internal_dynload_bounded(_name, D_DYNLOAD_NAME_MAX);
    size_t       i;

    if ( (length == 0) ||
         (length > D_DYNLOAD_NAME_MAX) )
    {
        return false;
    }

    for (i = 0; i < length; ++i)
    {
        const char c = _name[i];

        if ( !( (c >= 'a') && (c <= 'z') )  &&
             !( (c >= '0') && (c <= '9') )  &&
             (c != '_')                     &&
             (c != '.') )
        {
            return false;
        }
    }

    return true;
}

/*
d_dynload_options_init
  Zeroes, with the size set.
*/
void
d_dynload_options_init(
    struct dj_dynload_options* _options
)
{
    if (!_options)
    {
        return;
    }

    memset(_options, 0, sizeof(*_options));
    _options->size = (uint32_t)sizeof(*_options);

    return;
}

/*
d_dynload_init
  The options are checked whole before anything is made: every key named,
every directory there, the host record of this ABI.
*/
int
d_dynload_init(
    struct dj_dynload*               _loader,
    const struct dj_dynload_options* _options,
    struct dj_dynload_slot*          _room,
    uint32_t                         _capacity
)
{
    if ( (!_loader)                                         ||
         (!_options)                                        ||
         (!_room)                                           ||
         (_capacity == 0)                                   ||
         (_options->size < (uint32_t)sizeof(*_options))     ||
         ( (_options->key_count > 0) &&
           (!_options->keys) )                              ||
         ( (_options->directory_count > 0) &&
           (!_options->directories) )                       ||
         ((_options->flags & ~D_DYNLOAD_AUTO_UNLOAD) != 0)  ||
         ( (_options->host) &&
           ( (_options->host->abi != D_DYNLOAD_ABI) ||
             (_options->host->size <
              (uint32_t)sizeof(struct dj_dynload_host)) ) ) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    uint32_t i;

    for (i = 0; i < _options->key_count; ++i)
    {
        if (!_options->keys[i].name)
        {
            return D_DYNLOAD_STATUS_INVALID;
        }
    }

    for (i = 0; i < _options->directory_count; ++i)
    {
        if (!_options->directories[i])
        {
            return D_DYNLOAD_STATUS_INVALID;
        }
    }

    memset(_loader, 0, sizeof(*_loader));
    memset(_room, 0, sizeof(*_room) * _capacity);

    if (d_mutex_init(&_loader->lock) != 0)
    {
        return D_DYNLOAD_STATUS_SYSTEM;
    }

    for (i = 0; i < _capacity; ++i)
    {
        _room[i].generation = 1;
    }

    _loader->size     = (uint32_t)sizeof(*_loader);
    _loader->capacity = _capacity;
    _loader->options  = *_options;
    _loader->slots    = _room;

    // the host record modules receive
    if (_options->host)
    {
        _loader->host = *_options->host;
    }
    else
    {
        _loader->host.abi      = D_DYNLOAD_ABI;
        _loader->host.size     = (uint32_t)sizeof(_loader->host);
        _loader->host.version  = D_VERSION_STRING;
        _loader->host.platform = D_ENV_DYNLOAD_PLATFORM;
    }

    _loader->live = 1;

    return D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Finds a loaded module's slot by name. The lock is held.
 *
 * @param[in] _loader  the loader.
 * @param[in] _name    the name.
 * @return its index, or the capacity where none is loaded.
 */
static uint32_t
d_internal_dynload_find(
    const struct dj_dynload* _loader,
    const char*              _name
)
{
    uint32_t i;

    for (i = 0; i < _loader->capacity; ++i)
    {
        if ( (_loader->slots[i].state == D_INTERNAL_DYNLOAD_LOADED) &&
             (strcmp(_loader->slots[i].name, _name) == 0) )
        {
            return i;
        }
    }

    return _loader->capacity;
}

/**
 * @brief Finishes and unloads a slot's module, and empties the slot. The
 *        lock is held, and no reference is.
 *
 * @param[in,out] _loader  the loader.
 * @param[in,out] _slot    the slot.
 */
static void
d_internal_dynload_drop(
    struct dj_dynload*      _loader,
    struct dj_dynload_slot* _slot
)
{
    const uint32_t generation = _slot->generation;

    if ( (_slot->record) &&
         (_slot->record->fini) )
    {
        _slot->record->fini(&_loader->host, _slot->module_state);
    }

    d_internal_dynload_library_close(_slot->library, (int)_slot->stage);
    memset(_slot, 0, sizeof(*_slot));

    // never 0, so a zeroed reference is never current
    _slot->generation = (generation == 0xFFFFFFFFu) ? 1u : (generation + 1u);

    return;
}

/**
 * @brief Finds a reference's slot, if the reference is current. The lock is
 *        held.
 *
 * @param[in] _ref  the reference.
 * @return the slot, or NULL for a stale one.
 */
static struct dj_dynload_slot*
d_internal_dynload_slot_of(
    const struct dj_dynload_ref* _ref
)
{
    struct dj_dynload* loader = _ref->loader;

    if ( (_ref->slot >= loader->capacity)                                ||
         (loader->slots[_ref->slot].state != D_INTERNAL_DYNLOAD_LOADED)  ||
         (loader->slots[_ref->slot].generation != _ref->generation) )
    {
        return NULL;
    }

    return &loader->slots[_ref->slot];
}

/*
d_dynload_fini
  Every unreferenced module is unloaded; a resident one is forgotten,
neither finished nor unloaded. If any is still referenced the loader stays
live, with those modules, and fini may be called again.
*/
int
d_dynload_fini(
    struct dj_dynload* _loader
)
{
    if ( (!_loader) ||
         (!_loader->live) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    uint32_t busy = 0;
    uint32_t i;

    (void)d_mutex_lock(&_loader->lock);

    for (i = 0; i < _loader->capacity; ++i)
    {
        struct dj_dynload_slot* slot = &_loader->slots[i];

        if (slot->state != D_INTERNAL_DYNLOAD_LOADED)
        {
            continue;
        }

        if (slot->refs > 0)
        {
            busy += 1;
        }
        else if ((slot->record->flags & D_DYNLOAD_MODULE_RESIDENT) != 0)
        {
            const uint32_t generation = slot->generation;

            // forgotten, not finished: its library stays in the process
            memset(slot, 0, sizeof(*slot));
            slot->generation = (generation == 0xFFFFFFFFu) ? 1u
                                                           : (generation + 1u);
        }
        else
        {
            d_internal_dynload_drop(_loader, slot);
        }
    }

    (void)d_mutex_unlock(&_loader->lock);

    if (busy > 0)
    {
        return D_DYNLOAD_STATUS_BUSY;
    }

    (void)d_mutex_destroy(&_loader->lock);
    _loader->live = 0;

    return D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Joins a directory, a module's name and the suffix into a path.
 *
 * @param[out] _out        room for the path.
 * @param[in]  _capacity   its size.
 * @param[in]  _directory  the directory.
 * @param[in]  _name       the module's name.
 * @return 1 when it fits, 0 when it does not.
 */
static int
d_internal_dynload_join(
    char*       _out,
    size_t      _capacity,
    const char* _directory,
    const char* _name
)
{
    const size_t length    = strlen(_directory);
    const int    separator = ( (length > 0) &&
                               ( (_directory[length - 1u] == '/') ||
                                 (_directory[length - 1u] == '\\') ) )
                                 ? 0
                                 : 1;
    const int    written   = snprintf(_out,
                                      _capacity,
                                      "%s%s%s%s",
                                      _directory,
                                      separator ? D_INTERNAL_DYNLOAD_SEPARATOR
                                                : "",
                                      _name,
                                      D_ENV_DYNLOAD_SUFFIX);

    return ( (written > 0) &&
             ((size_t)written < _capacity) ) ? 1 : 0;
}

/**
 * @brief Finds a module's file: the request's path, or the first directory
 *        that has one. A file that is there but is not a file to load stops
 *        the search; it is never passed over for a later directory.
 *
 * @param[in]  _loader   the loader.
 * @param[in]  _name     the module's name.
 * @param[in]  _request  the request, or NULL.
 * @param[out] _path     room for the path, D_CFG_DYNLOAD_PATH_MAX.
 * @param[out] _message  room for why, or NULL.
 * @param[in]  _size     its size.
 * @return D_DYNLOAD_STATUS_OK, _NOT_FOUND, _TOO_LARGE or _SYSTEM.
 */
static int
d_internal_dynload_locate(
    const struct dj_dynload*         _loader,
    const char*                      _name,
    const struct dj_dynload_request* _request,
    char*                            _path,
    char*                            _message,
    size_t                           _size
)
{
    uint32_t i;

    if ( (_request) &&
         (_request->path) )
    {
        const size_t length = strlen(_request->path);

        if (length >= D_CFG_DYNLOAD_PATH_MAX)
        {
            d_internal_dynload_say(_message, _size, "path too long",
                                   _request->path);

            return D_DYNLOAD_STATUS_TOO_LARGE;
        }

        memcpy(_path, _request->path, length + 1u);

        return D_DYNLOAD_STATUS_OK;
    }

    for (i = 0; i < _loader->options.directory_count; ++i)
    {
        if (!d_internal_dynload_join(_path,
                                     D_CFG_DYNLOAD_PATH_MAX,
                                     _loader->options.directories[i],
                                     _name))
        {
            d_internal_dynload_say(_message, _size, "path too long",
                                   _loader->options.directories[i]);

            return D_DYNLOAD_STATUS_TOO_LARGE;
        }

        const int there = d_internal_dynload_exists(_path);

        if (there > 0)
        {
            return D_DYNLOAD_STATUS_OK;
        }

        if (there < 0)
        {
            d_internal_dynload_say(_message, _size, "cannot look for", _path);

            return D_DYNLOAD_STATUS_SYSTEM;
        }
    }

    d_internal_dynload_say(_message, _size, "no module named", _name);

    return D_DYNLOAD_STATUS_NOT_FOUND;
}

/**
 * @brief Reads, parses and verifies a module's signature, and checks it
 *        against the request and the program's keys.
 *
 * @param[in]  _loader   the loader.
 * @param[in]  _name     the name asked for.
 * @param[in]  _request  the request, or NULL.
 * @param[in]  _path     the module's path.
 * @param[out] _sig      the signature's fields.
 * @param[out] _key      the trusted key's index.
 * @param[out] _message  room for why, or NULL.
 * @param[in]  _size     its size.
 * @return D_DYNLOAD_STATUS_OK, or the status of the check that failed.
 */
static int
d_internal_dynload_signature(
    const struct dj_dynload*         _loader,
    const char*                      _name,
    const struct dj_dynload_request* _request,
    const char*                      _path,
    struct dj_dynload_sig*           _sig,
    uint32_t*                        _key,
    char*                            _message,
    size_t                           _size
)
{
    char     sig_path[D_CFG_DYNLOAD_PATH_MAX];
    char     text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    size_t   length = 0;
    uint32_t i;

    if (snprintf(sig_path, sizeof(sig_path), "%s%s", _path,
                 D_ENV_DYNLOAD_SIGNATURE_SUFFIX) >= (int)sizeof(sig_path))
    {
        d_internal_dynload_say(_message, _size, "path too long", _path);

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    int status = d_internal_dynload_read_text(sig_path, text, sizeof(text),
                                              &length, _message, _size);

    if (status == D_DYNLOAD_STATUS_NOT_FOUND)
    {
        d_internal_dynload_say(_message, _size, "no signature", sig_path);

        return D_DYNLOAD_STATUS_NO_SIGNATURE;
    }

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    if (d_dynload_sig_parse(text, length, _sig) != D_DYNLOAD_STATUS_OK)
    {
        d_internal_dynload_say(_message, _size, "malformed signature",
                               sig_path);

        return D_DYNLOAD_STATUS_MALFORMED;
    }

    // what it names, before what it proves
    if (strcmp(_sig->name, _name) != 0)
    {
        d_internal_dynload_say(_message, _size,
                               "signed for another name", sig_path);

        return D_DYNLOAD_STATUS_NAME;
    }

    if ( (strcmp(_sig->platform, _loader->host.platform) != 0) ||
         (_sig->abi != D_DYNLOAD_ABI) )
    {
        d_internal_dynload_say(_message, _size,
                               "signed for another platform or ABI",
                               sig_path);

        return D_DYNLOAD_STATUS_PLATFORM;
    }

    *_key = _loader->options.key_count;

    for (i = 0; i < _loader->options.key_count; ++i)
    {
        if (memcmp(_loader->options.keys[i].key, _sig->key,
                   sizeof(_sig->key)) == 0)
        {
            *_key = i;

            break;
        }
    }

    if (*_key == _loader->options.key_count)
    {
        d_internal_dynload_say(_message, _size, "signed by an untrusted key",
                               sig_path);

        return D_DYNLOAD_STATUS_UNTRUSTED;
    }

    status = d_dynload_sig_verify(_loader->options.crypto, text, length,
                                  _sig);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        d_internal_dynload_say(_message, _size,
                               "the signature does not verify", sig_path);

        return D_DYNLOAD_STATUS_BAD_SIGNATURE;
    }

    // the oldest version taken
    if ( (_request) &&
         (_request->min_version) )
    {
        uint32_t least[3];

        if (d_dynload_version_parse(_request->min_version, least) !=
            D_DYNLOAD_STATUS_OK)
        {
            d_internal_dynload_say(_message, _size,
                                   "malformed minimum version",
                                   _request->min_version);

            return D_DYNLOAD_STATUS_INVALID;
        }

        if (d_dynload_version_compare(_sig->version_parts, least) < 0)
        {
            d_internal_dynload_say(_message, _size,
                                   "older than the version asked for",
                                   _sig->version);

            return D_DYNLOAD_STATUS_VERSION;
        }
    }

    return D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Checks a module's record against its signature and the host.
 *
 * @param[in]  _record   the record, or NULL.
 * @param[in]  _sig      the signature.
 * @param[out] _message  room for why, or NULL.
 * @param[in]  _size     its size.
 * @return D_DYNLOAD_STATUS_OK, _NO_ENTRY, _RECORD, _LAYOUT, _NAME or
 *         _VERSION.
 */
static int
d_internal_dynload_record(
    const struct dj_dynload_module* _record,
    const struct dj_dynload_sig*    _sig,
    char*                           _message,
    size_t                          _size
)
{
    uint32_t i;
    uint32_t j;

    if (!_record)
    {
        d_internal_dynload_say(_message, _size, "the module gave no record",
                               _sig->name);

        return D_DYNLOAD_STATUS_NO_ENTRY;
    }

    if ( (_record->abi != D_DYNLOAD_ABI)                               ||
         (_record->size < (uint32_t)sizeof(struct dj_dynload_module))  ||
         ((_record->flags & ~D_DYNLOAD_MODULE_RESIDENT) != 0)          ||
         (!_record->name)                                              ||
         (!_record->version)                                           ||
         (_record->interface_count >
          (uint32_t)D_INTERNAL_DYNLOAD_INTERFACES_MAX)                 ||
         ( (_record->interface_count > 0) &&
           (!_record->interfaces) ) )
    {
        d_internal_dynload_say(_message, _size, "the module's record is "
                               "out of shape", _sig->name);

        return D_DYNLOAD_STATUS_RECORD;
    }

    if ( (_record->layout[0] != D_DYNLOAD_LAYOUT_0) ||
         (_record->layout[1] != D_DYNLOAD_LAYOUT_1) )
    {
        d_internal_dynload_say(_message, _size, "the module was built with "
                               "another layout", _sig->name);

        return D_DYNLOAD_STATUS_LAYOUT;
    }

    if ( (d_internal_dynload_bounded(_record->name, D_DYNLOAD_NAME_MAX) >
          D_DYNLOAD_NAME_MAX) ||
         (strcmp(_record->name, _sig->name) != 0) )
    {
        d_internal_dynload_say(_message, _size, "the module's record names "
                               "another module", _sig->name);

        return D_DYNLOAD_STATUS_NAME;
    }

    if ( (d_internal_dynload_bounded(_record->version,
                                     D_DYNLOAD_VERSION_MAX) >
          D_DYNLOAD_VERSION_MAX) ||
         (strcmp(_record->version, _sig->version) != 0) )
    {
        d_internal_dynload_say(_message, _size, "the module's record gives "
                               "another version", _sig->name);

        return D_DYNLOAD_STATUS_VERSION;
    }

    // each interface in shape, and no name twice
    for (i = 0; i < _record->interface_count; ++i)
    {
        const struct dj_dynload_interface* face = &_record->interfaces[i];

        if ( (face->size < (uint32_t)sizeof(struct dj_dynload_interface))  ||
             (!face->name)                                                 ||
             (!d_internal_dynload_interface_name_valid(face->name))        ||
             (!face->table)                                                ||
             (face->table_size == 0) )
        {
            d_internal_dynload_say(_message, _size, "an interface is out of "
                                   "shape", _sig->name);

            return D_DYNLOAD_STATUS_RECORD;
        }

        for (j = 0; j < i; ++j)
        {
            if (strcmp(_record->interfaces[j].name, face->name) == 0)
            {
                d_internal_dynload_say(_message, _size, "an interface is "
                                       "listed twice", face->name);

                return D_DYNLOAD_STATUS_RECORD;
            }
        }
    }

    return D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Opens, hashes, compares and loads a module's file, then checks its
 *        record and runs its init. The lock is held.
 *
 * @param[in,out] _loader   the loader.
 * @param[in,out] _slot     an empty slot.
 * @param[in]     _path     the module's path.
 * @param[in]     _sig      its verified signature.
 * @param[out]    _message  room for why, or NULL.
 * @param[in]     _size     its size.
 * @return D_DYNLOAD_STATUS_OK, or the status of the step that failed.
 */
static int
d_internal_dynload_bring(
    struct dj_dynload*           _loader,
    struct dj_dynload_slot*      _slot,
    const char*                  _path,
    const struct dj_dynload_sig* _sig,
    char*                        _message,
    size_t                       _size
)
{
    struct dj_internal_dynload_file file;
    unsigned char                   digest[D_CRYPTO_SHA512_BYTES];
    void*                           library = NULL;
    int                             stage   = -1;

    int status = d_internal_dynload_open(_path,
                                         (size_t)D_INTERNAL_DYNLOAD_MODULE_MAX,
                                         &file,
                                         _message,
                                         _size);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    // the exact bytes signed: their size, then their hash
    if (file.size != _sig->size)
    {
        d_internal_dynload_close(&file);
        d_internal_dynload_say(_message, _size, "the module's size is not "
                               "the signed one", _path);

        return D_DYNLOAD_STATUS_DIGEST;
    }

    status = d_internal_dynload_digest(&file, _loader->options.crypto,
                                       digest, _message, _size);

    if (status == D_DYNLOAD_STATUS_OK)
    {
        if (!d_crypto_equal(digest, _sig->digest, sizeof(digest)))
        {
            d_internal_dynload_say(_message, _size, "the module's bytes are "
                                   "not the signed ones", _path);
            status = D_DYNLOAD_STATUS_DIGEST;
        }
        else
        {
            status = d_internal_dynload_library_open(&file, &library,
                                                     &stage, _message,
                                                     _size);
        }
    }

    d_internal_dynload_close(&file);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    dj_dynload_entry_fn entry = NULL;

    if (!d_internal_dynload_library_symbol(library,
                                           D_DYNLOAD_ENTRY_SYMBOL,
                                           &entry,
                                           sizeof(entry)))
    {
        d_internal_dynload_library_close(library, stage);
        d_internal_dynload_say(_message, _size, "the module exports no "
                               D_DYNLOAD_ENTRY_SYMBOL, _path);

        return D_DYNLOAD_STATUS_NO_ENTRY;
    }

    const struct dj_dynload_module* record = entry();

    status = d_internal_dynload_record(record, _sig, _message, _size);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        d_internal_dynload_library_close(library, stage);

        return status;
    }

    void* module_state = NULL;

    if ( (record->init) &&
         (record->init(&_loader->host, &module_state) != 0) )
    {
        d_internal_dynload_library_close(library, stage);
        d_internal_dynload_say(_message, _size, "the module's init refused",
                               _sig->name);

        return D_DYNLOAD_STATUS_INIT;
    }

    _slot->library      = library;
    _slot->stage        = (int32_t)stage;
    _slot->record       = record;
    _slot->module_state = module_state;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_load
  A module already loaded gains a reference, if its version is new enough;
otherwise the checks run in dynload.h's order, under the lock, and a module
that passes them all is put in a free slot with one reference.
*/
int
d_dynload_load(
    struct dj_dynload*               _loader,
    const char*                      _name,
    const struct dj_dynload_request* _request,
    struct dj_dynload_ref*           _ref
)
{
    if (_ref)
    {
        memset(_ref, 0, sizeof(*_ref));
    }

    char*        message = NULL;
    const size_t size    = ( (_request) &&
                             (_request->message) ) ? _request->message_size
                                                   : 0;

    if ( (_request) &&
         (_request->size >= (uint32_t)sizeof(*_request)) )
    {
        message = _request->message;
    }

    if ( (message) &&
         (size > 0) )
    {
        message[0] = '\0';
    }

    if ( (!_loader)                               ||
         (!_loader->live)                         ||
         (!_ref)                                  ||
         (!_name)                                 ||
         (!d_internal_dynload_name_valid(_name))  ||
         ( (_request) &&
           (_request->size < (uint32_t)sizeof(*_request)) ) )
    {
        d_internal_dynload_say(message, size, "invalid argument", _name);

        return D_DYNLOAD_STATUS_INVALID;
    }

    if (D_ENV_DYNLOAD_LOADER == D_ENV_DYNLOAD_LOADER_NONE)
    {
        d_internal_dynload_say(message, size,
                               "this platform loads no modules", NULL);

        return D_DYNLOAD_STATUS_UNSUPPORTED;
    }

    (void)d_mutex_lock(&_loader->lock);

    uint32_t index  = d_internal_dynload_find(_loader, _name);
    int      status = D_DYNLOAD_STATUS_OK;

    // loaded: one more reference, if it is new enough
    if (index < _loader->capacity)
    {
        struct dj_dynload_slot* slot = &_loader->slots[index];
        uint32_t                least[3];

        if ( (_request) &&
             (_request->min_version) )
        {
            if (d_dynload_version_parse(_request->min_version, least) !=
                D_DYNLOAD_STATUS_OK)
            {
                status = D_DYNLOAD_STATUS_INVALID;
            }
            else if (d_dynload_version_compare(slot->version_parts, least) < 0)
            {
                status = D_DYNLOAD_STATUS_VERSION;
            }
        }

        if (status == D_DYNLOAD_STATUS_OK)
        {
            slot->refs      += 1;
            _ref->loader     = _loader;
            _ref->slot       = index;
            _ref->generation = slot->generation;
        }
        else
        {
            d_internal_dynload_say(message, size,
                                   "the loaded version will not do", _name);
        }

        (void)d_mutex_unlock(&_loader->lock);

        return status;
    }

    // a free slot
    for (index = 0; index < _loader->capacity; ++index)
    {
        if (_loader->slots[index].state == D_INTERNAL_DYNLOAD_EMPTY)
        {
            break;
        }
    }

    if (index == _loader->capacity)
    {
        (void)d_mutex_unlock(&_loader->lock);
        d_internal_dynload_say(message, size, "no room for", _name);

        return D_DYNLOAD_STATUS_FULL;
    }

    struct dj_dynload_slot* slot = &_loader->slots[index];
    struct dj_dynload_sig   sig;
    uint32_t                key  = 0;
    char                    path[D_CFG_DYNLOAD_PATH_MAX];

    status = d_internal_dynload_locate(_loader, _name, _request, path,
                                       message, size);

    if (status == D_DYNLOAD_STATUS_OK)
    {
        status = d_internal_dynload_signature(_loader, _name, _request, path,
                                              &sig, &key, message, size);
    }

    if (status == D_DYNLOAD_STATUS_OK)
    {
        status = d_internal_dynload_bring(_loader, slot, path, &sig,
                                          message, size);
    }

    if (status == D_DYNLOAD_STATUS_OK)
    {
        slot->state = D_INTERNAL_DYNLOAD_LOADED;
        slot->refs  = 1;
        slot->key   = key;
        memcpy(slot->version_parts, sig.version_parts,
               sizeof(slot->version_parts));
        memcpy(slot->name, sig.name, sizeof(slot->name));
        memcpy(slot->version, sig.version, sizeof(slot->version));
        memcpy(slot->path, path, sizeof(slot->path));

        _ref->loader     = _loader;
        _ref->slot       = index;
        _ref->generation = slot->generation;
    }

    (void)d_mutex_unlock(&_loader->lock);

    return status;
}

/*
d_dynload_acquire
  One more reference to a current slot.
*/
int
d_dynload_acquire(
    const struct dj_dynload_ref* _ref,
    struct dj_dynload_ref*       _copy
)
{
    if (_copy)
    {
        memset(_copy, 0, sizeof(*_copy));
    }

    if ( (!_ref)          ||
         (!_copy)         ||
         (!_ref->loader)  ||
         (!_ref->loader->live) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    struct dj_dynload* loader = _ref->loader;

    (void)d_mutex_lock(&loader->lock);

    struct dj_dynload_slot* slot = d_internal_dynload_slot_of(_ref);

    if (!slot)
    {
        (void)d_mutex_unlock(&loader->lock);

        return D_DYNLOAD_STATUS_STALE;
    }

    slot->refs += 1;
    *_copy      = *_ref;
    (void)d_mutex_unlock(&loader->lock);

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_release
  One reference fewer; under D_DYNLOAD_AUTO_UNLOAD the last takes the module
with it, unless it is resident.
*/
int
d_dynload_release(
    struct dj_dynload_ref* _ref
)
{
    if ( (!_ref)          ||
         (!_ref->loader)  ||
         (!_ref->loader->live) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    struct dj_dynload* loader = _ref->loader;

    (void)d_mutex_lock(&loader->lock);

    struct dj_dynload_slot* slot = d_internal_dynload_slot_of(_ref);

    if ( (!slot) ||
         (slot->refs == 0) )
    {
        (void)d_mutex_unlock(&loader->lock);
        memset(_ref, 0, sizeof(*_ref));

        return D_DYNLOAD_STATUS_STALE;
    }

    slot->refs -= 1;

    if ( (slot->refs == 0)                                       &&
         ((loader->options.flags & D_DYNLOAD_AUTO_UNLOAD) != 0)  &&
         ((slot->record->flags & D_DYNLOAD_MODULE_RESIDENT) == 0) )
    {
        d_internal_dynload_drop(loader, slot);
    }

    (void)d_mutex_unlock(&loader->lock);
    memset(_ref, 0, sizeof(*_ref));

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_interface
  A name and an ABI that match exactly, and a table at least as large as
the caller needs.
*/
const void*
d_dynload_interface(
    const struct dj_dynload_ref* _ref,
    const char*                  _name,
    uint32_t                     _abi,
    size_t                       _min_size
)
{
    if ( (!_ref)          ||
         (!_name)         ||
         (!_ref->loader)  ||
         (!_ref->loader->live) )
    {
        return NULL;
    }

    struct dj_dynload* loader = _ref->loader;
    const void*        table  = NULL;

    (void)d_mutex_lock(&loader->lock);

    const struct dj_dynload_slot* slot = d_internal_dynload_slot_of(_ref);

    if (slot)
    {
        uint32_t i;

        for (i = 0; i < slot->record->interface_count; ++i)
        {
            const struct dj_dynload_interface* face =
                &slot->record->interfaces[i];

            if ( (strcmp(face->name, _name) == 0)  &&
                 (face->abi == _abi)               &&
                 ((size_t)face->table_size >= _min_size) )
            {
                table = face->table;

                break;
            }
        }
    }

    (void)d_mutex_unlock(&loader->lock);

    return table;
}

/*
d_dynload_info
  The slot's own strings, and the key's name from the program's keys.
*/
int
d_dynload_info(
    const struct dj_dynload_ref* _ref,
    struct dj_dynload_info*      _info
)
{
    if ( (!_ref)          ||
         (!_info)         ||
         (!_ref->loader)  ||
         (!_ref->loader->live) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    struct dj_dynload* loader = _ref->loader;

    memset(_info, 0, sizeof(*_info));
    (void)d_mutex_lock(&loader->lock);

    const struct dj_dynload_slot* slot = d_internal_dynload_slot_of(_ref);

    if (!slot)
    {
        (void)d_mutex_unlock(&loader->lock);

        return D_DYNLOAD_STATUS_STALE;
    }

    _info->name    = slot->name;
    _info->version = slot->version;
    _info->path    = slot->path;
    _info->key     = loader->options.keys[slot->key].name;
    _info->refs    = slot->refs;
    _info->flags   = slot->record->flags;
    (void)d_mutex_unlock(&loader->lock);

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_count
  The loaded slots.
*/
uint32_t
d_dynload_count(
    struct dj_dynload* _loader
)
{
    if ( (!_loader) ||
         (!_loader->live) )
    {
        return 0;
    }

    uint32_t count = 0;
    uint32_t i;

    (void)d_mutex_lock(&_loader->lock);

    for (i = 0; i < _loader->capacity; ++i)
    {
        if (_loader->slots[i].state == D_INTERNAL_DYNLOAD_LOADED)
        {
            count += 1;
        }
    }

    (void)d_mutex_unlock(&_loader->lock);

    return count;
}

/*
d_dynload_unload
  Only a module with no reference and no resident flag; its fini runs, its
library is closed, and its slot's generation moves on.
*/
int
d_dynload_unload(
    struct dj_dynload* _loader,
    const char*        _name
)
{
    if ( (!_loader)        ||
         (!_loader->live)  ||
         (!_name)          ||
         (!d_internal_dynload_name_valid(_name)) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    (void)d_mutex_lock(&_loader->lock);

    const uint32_t index  = d_internal_dynload_find(_loader, _name);
    int            status = D_DYNLOAD_STATUS_OK;

    if (index == _loader->capacity)
    {
        status = D_DYNLOAD_STATUS_NOT_LOADED;
    }
    else if (_loader->slots[index].refs > 0)
    {
        status = D_DYNLOAD_STATUS_BUSY;
    }
    else if ((_loader->slots[index].record->flags &
              D_DYNLOAD_MODULE_RESIDENT) != 0)
    {
        status = D_DYNLOAD_STATUS_RESIDENT;
    }
    else
    {
        d_internal_dynload_drop(_loader, &_loader->slots[index]);
    }

    (void)d_mutex_unlock(&_loader->lock);

    return status;
}
