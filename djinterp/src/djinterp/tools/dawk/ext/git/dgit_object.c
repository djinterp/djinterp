/*******************************************************************************
* djinterp [tools]                                                 dgit_object.c
*
* Definitions for the objects of dgit_repo.h: reading, naming and parsing.
*   An object is looked for in each store in turn - the repository's own
* directory of objects, then its alternates, as objects/info/alternates and
* GIT_ALTERNATE_OBJECT_DIRECTORIES name them - loose first, then in each
* pack. A loose object is a zlib stream of its header and content, checked
* against its name. A pack's index is read whole, and an object found in it
* by its first byte's range and a binary search; the pack itself is read at
* places, an object's bytes from its place to the next object's. A delta is
* applied to its base, found back along the pack or by name, a chain of
* them walked to its first base and applied outward; bases are kept, a few
* hundred by place, so the deltas of a walk through history do not inflate
* the same base again and again.
*   Nothing of a pack or its index is taken at its word: a table, a place or
* a size past the file it is in is refused, and so is a chain of deltas that
* comes round to where it began.
*   Parsing is git's, and as lenient: a commit's tree, parents, author and
* committer, encoding and message; a tag's object, type, name and tagger;
* a tree's entries in order.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/ext/git/dgit_object.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.20
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./dgit_internal.h"  // corresponding header: dj_git_repo layout
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, calloc, realloc, free, getenv, qsort
#include <string.h>  // memchr, memcmp, memcpy, memmove, memset, strchr,
                     // strcmp, strlen, strncmp
// djinterp
#include "../../../../../../inc/djinterp/tools/dawk/dfs.h"  // d_fs_names
#include "../../../../../../inc/djinterp/tools/dawk/ext/git/dgit_repo.h"  // dj_git_object
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t,
                                                             // uint32_t,
                                                             // uint64_t,
                                                             // int64_t


// D_INTERNAL_ALTERNATE_DEPTH
//   constant: how deep alternates of alternates go, as git allows them.
#define D_INTERNAL_ALTERNATE_DEPTH 5u

// D_INTERNAL_CACHE_MOST
//   constant: the largest object kept as a delta's base.
#define D_INTERNAL_CACHE_MOST  (1u << 20)
// D_INTERNAL_CACHE_TOTAL
//   constant: the most bytes all the kept bases may hold.
#define D_INTERNAL_CACHE_TOTAL (64u << 20)

// D_INTERNAL_OFS_DELTA
//   constant: a pack's type of a delta whose base is back along the pack.
#define D_INTERNAL_OFS_DELTA 6u
// D_INTERNAL_REF_DELTA
//   constant: a pack's type of a delta whose base is named.
#define D_INTERNAL_REF_DELTA 7u

// D_INTERNAL_NESTED_MOST
//   constant: how many bases outside their delta's pack are read one within
//   another. A pack git keeps holds every base of its own deltas, so more is
//   a ring that runs through packs.
#define D_INTERNAL_NESTED_MOST 64u


//==============================================================================
// 1.  TYPES
//==============================================================================

// dj_internal_type_names
//   constant: the types' names, by git's numbers.
static const char* const dj_internal_type_names[5] =
{
    "", "commit", "tree", "blob", "tag"
};

/*
d_git_object_type_name
  A table of the names, by type.
*/
const char*
d_git_object_type_name(
    enum dj_git_object_type _type
)
{
    return ( (_type >= D_GIT_OBJECT_COMMIT) &&
             (_type <= D_GIT_OBJECT_TAG) )
           ? dj_internal_type_names[_type]
           : "";
}

/*
d_git_object_type_named
  The table of the names, searched.
*/
enum dj_git_object_type
d_git_object_type_named(
    const char* _name
)
{
    // each type's name
    for (unsigned at = D_GIT_OBJECT_COMMIT; at <= D_GIT_OBJECT_TAG; ++at)
    {
        // the name, whole
        if ( (_name) &&
             (strcmp(_name,
                     dj_internal_type_names[at]) == 0) )
        {
            return (enum dj_git_object_type)at;
        }
    }

    return D_GIT_OBJECT_NONE;
}

/*
d_git_object_release
  The bytes freed, the object zeroed.
*/
void
d_git_object_release(
    struct dj_git_object* _object
)
{
    // nothing to release
    if (!_object)
    {
        return;
    }

    free(_object->data);
    memset(_object,
           0,
           sizeof(*_object));

    return;
}

/**
 * @brief An object's header as git hashes it: its type's name, a space, its
 *        size in decimal, and a NUL; its length.
 *
 * @param[in]  _type      the object's type.
 * @param[in]  _size      its size.
 * @param[out] _out       receives the header.
 * @param[in]  _capacity  the size of `_out`.
 * @return the header's length, its NUL among it.
 */
static
size_t
d_internal_header(
    enum dj_git_object_type _type,
    size_t                  _size,
    char*                   _out,
    size_t                  _capacity
)
{
    const int written = snprintf(_out,
                                 _capacity,
                                 "%s %zu",
                                 d_git_object_type_name(_type),
                                 _size);

    return (written > 0) ? ((size_t)written + 1u) : 0u;
}

/*
d_git_repo_hash_object
  The header, then the content, fed to the repository's hash.
*/
void
d_git_repo_hash_object(
    const struct dj_git_repo* _repo,
    enum dj_git_object_type   _type,
    const void*               _data,
    size_t                    _size,
    struct dj_git_oid*        _out
)
{
    char               header[64] = {0};
    const size_t       length     = d_internal_header(_type,
                                                      _size,
                                                      header,
                                                      sizeof(header));
    struct dj_git_hash hash       = {0};

    memset(_out,
           0,
           sizeof(*_out));
    d_git_hash_begin(&hash,
                     (_repo) ? _repo->hash : D_GIT_HASH_SHA1);
    d_git_hash_feed(&hash,
                    header,
                    length);
    d_git_hash_feed(&hash,
                    _data,
                    _size);
    d_git_hash_end(&hash,
                   _out->bytes);

    return;
}


//==============================================================================
// 2.  STORES
//==============================================================================

/**
 * @brief A name in hex, terminated, of the repository's length.
 *
 * @param[in,out] _repo  the repository.
 * @param[in]     _oid   the object's name.
 * @param[out]    _out   receives the text, terminated.
 */
static
void
d_internal_hex(
    const struct dj_git_repo* _repo,
    const struct dj_git_oid*  _oid,
    char*                     _out
)
{
    d_git_repo_hex(_repo,
                   _oid,
                   _out);

    return;
}

/**
 * @brief A store of objects more, unless one of the same path is there already.
 *
 * @param[in,out] _repo  the repository.
 * @param[in]     _path  the store's objects directory.
 * @return true when added, or there already; false when memory runs out.
 */
static
bool
d_internal_store_add(
    struct dj_git_repo* _repo,
    const char*         _path
)
{
    // one of the same path, which an alternate may name again
    for (size_t at = 0u; at < _repo->store_count; ++at)
    {
        // the same
        if (strcmp(_repo->stores[at].path,
                   _path) == 0)
        {
            return true;
        }
    }

    struct dj_git_store* const grown = realloc(_repo->stores,
                                               (_repo->store_count + 1u)
                                                   * sizeof(*grown));

    // memory that ran out
    if (!grown)
    {
        return false;
    }

    _repo->stores = grown;

    struct dj_git_store* const store  = &_repo->stores[_repo->store_count];
    const size_t               length = strlen(_path);

    memset(store,
           0,
           sizeof(*store));
    store->path = malloc(length + 1u);

    // the path kept
    if (!store->path)
    {
        return false;
    }

    memcpy(store->path,
           _path,
           length + 1u);
    ++_repo->store_count;

    return true;
}

/**
 * @brief A path relative to a directory, made whole: as it is when absolute.
 *
 * @param[in] _directory  the directory.
 * @param[in] _path       the path.
 * @return the path, for the caller to free; NULL when memory runs out.
 */
static
char*
d_internal_resolve_path(
    const char* _directory,
    const char* _path
)
{
    // absolute: as it is
    if ( (_path[0] == '/')     ||
         ( (_path[0] != '\0') &&
           (_path[1] == ':') ) )
    {
        return d_git_path_join("",
                               _path);
    }

    return d_git_path_join(_directory,
                           _path);
}

// dj_internal_raw_object
//   struct: an object's type and bytes, allocated.
struct dj_internal_raw_object
{
    enum dj_git_object_type type;
    uint8_t*                data;
    size_t                  size;
};

// forward declarations
/**
 * @brief Adds the stores an objects directory's info/alternates names, and
 *        theirs, no deeper than git goes.
 *
 * @param[in,out] _repo     the repository.
 * @param[in]     _objects  the objects directory.
 * @param[in]     _depth    how many alternates deep it is.
 * @return true when every store was added, or there were none; false when
 *         memory runs out.
 */
static
bool
d_internal_alternates(
    struct dj_git_repo* _repo,
    const char*         _objects,
    unsigned            _depth
);

/**
 * @brief An object, by name, from the first store that has it: loose there,
 *        then in each of its packs.
 *
 * @param[in,out] _repo  the repository.
 * @param[in]     _oid   the object's name.
 * @param[out]    _out   receives the object.
 * @return true when read; false when no store has it, or it is unsound, the
 *         repository saying why.
 */
static
bool
d_internal_read_any(
    struct dj_git_repo*            _repo,
    const struct dj_git_oid*       _oid,
    struct dj_internal_raw_object* _out
);

/**
 * @brief One line of an alternates file: a comment, a path in C's quotes, or a
 *        path; relative to the objects directory that names it.
 *
 * @param[in,out] _repo     the repository.
 * @param[in]     _objects  the objects directory that names it.
 * @param[in]     _line     the line.
 * @param[in]     _length   its length.
 * @param[in]     _depth    how many alternates deep it is.
 * @return true when added, or there was nothing to add; false when memory runs
 *         out.
 */
static
bool
d_internal_alternate_line(
    struct dj_git_repo* _repo,
    const char*         _objects,
    const char*         _line,
    size_t              _length,
    unsigned            _depth
)
{
    struct dj_git_buffer path = {0};
    size_t               used = 0u;

    memset(&path,
           0,
           sizeof(path));

    // a comment, or nothing
    if ( (_length == 0u) ||
         (_line[0] == '#') )
    {
        return true;
    }

    // a quoted path, unquoted; any other as it is
    if ( (_line[0] != '"') ||
         (!d_git_text_unquote(&path,
                              _line,
                              _length,
                              &used)) )
    {
        d_git_buffer_free(&path);
        (void)d_git_buffer_add(&path,
                               _line,
                               _length);
    }

    char* const whole = (path.text) ? d_internal_resolve_path(_objects,
                                                              path.text)
                                    : NULL;
    const bool  added = ( (whole)                        &&
                          (d_internal_store_add(_repo,
                                                whole))  &&
                          (d_internal_alternates(_repo,
                                                 whole,
                                                 _depth + 1u)) );

    free(whole);
    d_git_buffer_free(&path);

    return added;
}

/**
 * @brief Adds the stores an objects directory's info/alternates names, and
 *        theirs, no deeper than git goes.
 *
 * @param[in,out] _repo     the repository.
 * @param[in]     _objects  the objects directory.
 * @param[in]     _depth    how many alternates deep it is.
 * @return true when every store was added, or there were none; false when
 *         memory runs out.
 */
static
bool
d_internal_alternates(
    struct dj_git_repo* _repo,
    const char*         _objects,
    unsigned            _depth
)
{
    // deep enough
    if (_depth > D_INTERNAL_ALTERNATE_DEPTH)
    {
        return true;
    }

    char* const path   = d_git_path_join(_objects,
                                         "info/alternates");
    size_t      length = 0u;
    char* const text   = (path) ? d_git_file_read(path,
                                                  &length) : NULL;
    bool        added  = true;

    free(path);

    // each line
    for (size_t at = 0u;
         ( (text)   &&
           (added)  &&
           (at < length) );)
    {
        const char* const end  = memchr(&text[at],
                                        '\n',
                                        length - at);
        const size_t      stop = (end) ? (size_t)(end - text) : length;
        size_t            size = stop - at;

        // a `\r` before the `\n` is the ending's
        if ( (size > 0u) &&
             (text[at + size - 1u] == '\r') )
        {
            --size;
        }

        added = d_internal_alternate_line(_repo,
                                          _objects,
                                          &text[at],
                                          size,
                                          _depth);
        at    = stop + 1u;
    }

    free(text);

    return added;
}

/**
 * @brief The stores GIT_ALTERNATE_OBJECT_DIRECTORIES names, apart by colons -
 *        semicolons on Windows.
 *
 * @param[in,out] _repo       the repository.
 * @param[in]     _separator  what separates the paths.
 * @return true when every store was added; false when memory runs out.
 */
static
bool
d_internal_environment_alternates(
    struct dj_git_repo* _repo,
    char                _separator
)
{
    const char* at    = getenv("GIT_ALTERNATE_OBJECT_DIRECTORIES");
    bool        added = true;

    // each path
    while ( (at)           &&
            (*at != '\0')  &&
            (added) )
    {
        const char* const end  = strchr(at,
                                        _separator);
        const size_t      size = (end) ? (size_t)(end - at) : strlen(at);
        char* const       path = malloc(size + 1u);

        // the path alone
        if (path)
        {
            memcpy(path,
                   at,
                   size);
            path[size] = '\0';
        }

        added = ( (path) &&
                  ( (size == 0u) ||
                    ( (d_internal_store_add(_repo,
                                            path)) &&
                      (d_internal_alternates(_repo,
                                             path,
                                             1u)) ) ) );
        free(path);
        at = (end) ? (end + 1) : NULL;
    }

    return added;
}

#if defined(_WIN32)

/**
 * @brief What separates the paths of a list in the environment: `;` on Windows.
 *
 * @return `;` on Windows; `:` elsewhere.
 */
static
char
d_internal_list_separator(void)
{
    return ';';
}

#else

/*
d_internal_list_separator
  What separates the paths of a list in the environment: `:` on POSIX.
*/
static
char
d_internal_list_separator(void)
{
    return ':';
}

#endif  // _WIN32

/**
 * @brief The stores, found the first time an object is wanted: the repository's
 *        own - GIT_OBJECT_DIRECTORY's, when it is set - then its alternates.
 *
 * @param[in,out] _repo  the repository.
 * @return true when found; false when there are none, the repository saying
 *         why.
 */
static
bool
d_internal_stores(
    struct dj_git_repo* _repo
)
{
    // found already
    if (_repo->store_count > 0u)
    {
        return true;
    }

    const char* const named = getenv("GIT_OBJECT_DIRECTORY");
    char* const       own   = ( (named)            &&
                                (named[0] != '\0') )
                              ? d_git_path_join("",
                                                named)
                              : d_git_path_join(_repo->common_dir,
                                                "objects");
    const char        sep   = d_internal_list_separator();
    const bool        found = ( (own)                        &&
                                (d_internal_store_add(_repo,
                                                      own))  &&
                                (d_internal_alternates(_repo,
                                                       own,
                                                       1u))  &&
                                (d_internal_environment_alternates(_repo,
                                                                   sep)) );

    free(own);

    return (found) ? true : d_git_repo_fail(_repo,
                                            "out of memory",
                                            NULL);
}

/*
d_git_stores_release
  Each store's packs closed and freed, then the stores and the bases kept.
*/
void
d_git_stores_release(
    struct dj_git_repo* _repo
)
{
    // each store's packs
    for (size_t at = 0u; at < _repo->store_count; ++at)
    {
        struct dj_git_store* const store = &_repo->stores[at];

        // each pack
        for (size_t pack = 0u; pack < store->pack_count; ++pack)
        {
            d_git_file_close(store->packs[pack].file);
            free(store->packs[pack].path);
            free(store->packs[pack].idx);
            free(store->packs[pack].sorted);
        }

        free(store->packs);
        free(store->path);
    }

    // the bases kept
    for (size_t at = 0u; at < D_GIT_CACHE_SLOTS; ++at)
    {
        free(_repo->cache[at].data);
    }

    free(_repo->stores);
    _repo->stores      = NULL;
    _repo->store_count = 0u;
    _repo->cache_bytes = 0u;
    memset(_repo->cache,
           0,
           sizeof(_repo->cache));

    return;
}


//==============================================================================
// 3.  PACK INDEXES
//==============================================================================

/**
 * @brief Four bytes read big-endian.
 *
 * @param[in] _bytes  the bytes.
 * @return the word.
 */
static
uint32_t
d_internal_be32(
    const uint8_t* _bytes
)
{
    return ((uint32_t)_bytes[0] << 24) |
           ((uint32_t)_bytes[1] << 16) |
           ((uint32_t)_bytes[2] << 8)  |
           (uint32_t)_bytes[3];
}

/**
 * @brief Eight bytes read big-endian.
 *
 * @param[in] _bytes  the bytes.
 * @return the word.
 */
static
uint64_t
d_internal_be64(
    const uint8_t* _bytes
)
{
    return ((uint64_t)d_internal_be32(_bytes) << 32) |
           (uint64_t)d_internal_be32(&_bytes[4]);
}

/**
 * @brief Where an index's tables are, by its version: 2, after its magic, with
 *        names, checksums, places and places past 4 GiB in tables of their own;
 *        1, a place before each name.
 *
 * @param[in,out] _pack  the pack; its tables placed.
 * @param[in]     _hash  the length of a name, in bytes.
 * @return true when laid out; false for an index too short for what it says.
 */
static
bool
d_internal_index_layout(
    struct dj_git_pack* _pack,
    size_t              _hash
)
{
    static const uint8_t magic[4] = { 0xFFu, 't', 'O', 'c' };
    const bool           two      = ( (_pack->idx_length >= 8u) &&
                                      (memcmp(_pack->idx,
                                              magic,
                                              4u) == 0) );
    const uint8_t* const fanout   = &_pack->idx[(two) ? 8u : 0u];
    const size_t         head     = ((two) ? 8u : 0u) + 1024u;

    // the fanout's room, and version 2's number
    if ( (_pack->idx_length < (head + (2u * _hash))) ||
         ( (two)                                   &&
           (d_internal_be32(&_pack->idx[4]) != 2u) ) )
    {
        return false;
    }

    _pack->version = (two) ? 2u : 1u;
    _pack->count   = d_internal_be32(&fanout[255u * 4u]);

    // what the tables of fixed size and the trailer take, in 64 bits, where
    // no count can wrap the sum
    const uint64_t each  = _hash + ((two) ? 8u : 4u);
    const uint64_t whole = head + (_pack->count * each) + (2u * _hash);

    // an index too short for its count
    if (_pack->idx_length < whole)
    {
        return false;
    }

    // version 1: a place and a name, together
    if (!two)
    {
        _pack->oids   = &_pack->idx[head + 4u];
        _pack->stride = 4u + _hash;

        return true;
    }

    const size_t count = _pack->count;

    _pack->oids        = &_pack->idx[head];
    _pack->stride      = _hash;
    _pack->offsets     = &_pack->idx[head + (count * _hash) + (count * 4u)];
    _pack->large       = &_pack->offsets[count * 4u];
    _pack->large_count = (_pack->idx_length - (size_t)whole) / 8u;

    return true;
}

/**
 * @brief One pack: its index read and laid out, the pack's path beside it,
 *        ".pack" for ".idx"; the pack opened when an object is first read from
 *        it.
 *
 * @param[in,out] _repo      the repository.
 * @param[in,out] _store     the store; the pack added.
 * @param[in]     _pack_dir  the pack directory.
 * @param[in]     _idx_name  the index's name.
 * @return true when loaded, or passed over; false when memory runs out.
 *
 * An index that does not read is passed over, as git passes one over, and so
 * is one whose pack is not beside it, as an interrupted gc can leave one: git
 * reads its objects from the packs that hold them, and so does dgit.
 */
static
bool
d_internal_pack_load(
    struct dj_git_repo*  _repo,
    struct dj_git_store* _store,
    const char*          _pack_dir,
    const char*          _idx_name
)
{
    char* const             idx_path = d_git_path_join(_pack_dir,
                                                       _idx_name);
    struct dj_git_pack      pack     = {0};
    struct dj_git_buffer    path     = {0};
    struct dj_git_file_info info     = {0};

    memset(&pack,
           0,
           sizeof(pack));
    memset(&path,
           0,
           sizeof(path));

    // the index's path
    if (!idx_path)
    {
        return false;
    }

    (void)d_git_buffer_add(&path,
                           idx_path,
                           strlen(idx_path) - 4u);
    (void)d_git_buffer_add_text(&path,
                                ".pack");
    pack.path = d_git_buffer_take(&path);
    pack.idx  = (uint8_t*)d_git_file_read(idx_path,
                                          &pack.idx_length);
    free(idx_path);

    // an index that reads, with its pack beside it, and is laid out as it says
    if ( (!pack.path)               ||
         (!d_git_file_info(pack.path,
                           &info))  ||
         (!pack.idx)                ||
         (!d_internal_index_layout(&pack,
                                   d_git_repo_hash_size(_repo))) )
    {
        const bool memory = (!pack.path);

        free(pack.idx);
        free(pack.path);

        return !memory;
    }

    struct dj_git_pack* const grown = realloc(_store->packs,
                                              (_store->pack_count + 1u)
                                                  * sizeof(*grown));

    // room for one more
    if (!grown)
    {
        free(pack.idx);
        free(pack.path);

        return false;
    }

    _store->packs                     = grown;
    _store->packs[_store->pack_count] = pack;
    ++_store->pack_count;

    return true;
}

/**
 * @brief Orders names, so packs are searched in the same order each time.
 *
 * @param[in] _left   the one name.
 * @param[in] _right  the other.
 * @return less than 0 when `_left` goes first, as qsort reads it.
 */
static
int
d_internal_compare_names(
    const void* _left,
    const void* _right
)
{
    return strcmp(*(const char* const*)_left,
                  *(const char* const*)_right);
}

/**
 * @brief A store's packs, read the first time an object is looked for in it:
 *        each .idx in its pack directory.
 *
 * @param[in,out] _repo   the repository.
 * @param[in,out] _store  the store.
 * @return true when read; false when none could be, the repository saying why.
 */
static
bool
d_internal_packs(
    struct dj_git_repo*  _repo,
    struct dj_git_store* _store
)
{
    // read already
    if (_store->packs_read)
    {
        return true;
    }

    char* const pack_dir = d_git_path_join(_store->path,
                                           "pack");
    char**      names    = NULL;
    size_t      count    = 0u;
    bool        loaded   = true;

    _store->packs_read = true;

    // the directory's names, ordered
    if ( (pack_dir)            &&
         (d_fs_names(pack_dir,
                     &names,
                     &count))  &&
         (count > 1u) )
    {
        qsort(names,
              count,
              sizeof(*names),
              d_internal_compare_names);
    }

    // each index
    for (size_t at = 0u;
         ( (loaded)     &&
           (at < count) );
         ++at)
    {
        const size_t length = strlen(names[at]);

        // a name of an index
        if ( (length > 4u) &&
             (strcmp(&names[at][length - 4u],
                     ".idx") == 0) )
        {
            loaded = d_internal_pack_load(_repo,
                                          _store,
                                          pack_dir,
                                          names[at]);
        }
    }

    d_fs_names_free(names,
                    count);
    free(pack_dir);

    return (loaded) ? true : d_git_repo_fail(_repo,
                                             "out of memory",
                                             NULL);
}

/**
 * @brief The index of a name among a pack's, by the range its first byte's
 *        fanout gives and a binary search within it; D_GIT_REPO_NONE for none.
 *
 * @param[in] _pack  the pack.
 * @param[in] _oid   the object's name.
 * @param[in] _hash  the length of a name, in bytes.
 * @return the name's index; D_GIT_REPO_NONE for none.
 */
static
size_t
d_internal_pack_find(
    const struct dj_git_pack* _pack,
    const struct dj_git_oid*  _oid,
    size_t                    _hash
)
{
    const uint8_t* const fanout = &_pack->idx[(_pack->version == 2u) ? 8u : 0u];
    const unsigned       first  = _oid->bytes[0];
    size_t               low    = (first == 0u)
                                  ? 0u
                                  : d_internal_be32(&fanout[(first - 1u) * 4u]);
    size_t               high   = d_internal_be32(&fanout[first * 4u]);

    // halving the range
    while ( (low < high) &&
            (high <= _pack->count) )
    {
        const size_t middle = low + ((high - low) / 2u);
        const int    order  = memcmp(&_pack->oids[middle * _pack->stride],
                                     _oid->bytes,
                                     _hash);

        // the name, or a half
        if (order == 0)
        {
            return middle;
        }
        else if (order < 0)
        {
            low = middle + 1u;
        }
        else
        {
            high = middle;
        }
    }

    return D_GIT_REPO_NONE;
}

/**
 * @brief Where in the pack an object of its index begins: a place of 4 bytes,
 *        or, its top bit set, one of 8 from the table of large places.
 *
 * @param[in]  _pack   the pack.
 * @param[in]  _index  the object's index.
 * @param[out] _out    receives the place.
 * @return true when the index gives one; false for a large place past the end
 *         of its table.
 */
static
bool
d_internal_pack_offset(
    const struct dj_git_pack* _pack,
    size_t                    _index,
    uint64_t*                 _out
)
{
    // version 1 keeps the place before the name
    if (_pack->version == 1u)
    {
        *_out = d_internal_be32(&_pack->oids[_index * _pack->stride] - 4);

        return true;
    }

    const uint32_t small = d_internal_be32(&_pack->offsets[_index * 4u]);
    const size_t   large = small & 0x7FFFFFFFu;

    // a place of 4 bytes
    if (small == large)
    {
        *_out = small;

        return true;
    }

    // a large place, within its table
    if (large >= _pack->large_count)
    {
        return false;
    }

    *_out = d_internal_be64(&_pack->large[large * 8u]);

    return true;
}

/**
 * @brief Orders places in a pack.
 *
 * @param[in] _left   the one place.
 * @param[in] _right  the other.
 * @return less than 0 when `_left` goes first, as qsort reads it.
 */
static
int
d_internal_compare_offsets(
    const void* _left,
    const void* _right
)
{
    const uint64_t left  = *(const uint64_t*)_left;
    const uint64_t right = *(const uint64_t*)_right;

    return (left < right) ? -1 : ( (left > right) ? 1 : 0 );
}

/**
 * @brief Every object's place in a pack, in order, so that each object's end is
 *        the next one's start.
 *
 * @param[in,out] _pack  the pack, room made for its places.
 * @return true when the index gives them all; false otherwise.
 */
static
bool
d_internal_pack_sort(
    struct dj_git_pack* _pack
)
{
    // each place
    for (size_t at = 0u; at < _pack->count; ++at)
    {
        // one the index does not have
        if (!d_internal_pack_offset(_pack,
                                    at,
                                    &_pack->sorted[at]))
        {
            return false;
        }
    }

    qsort(_pack->sorted,
          _pack->count,
          sizeof(*_pack->sorted),
          d_internal_compare_offsets);

    return true;
}

/**
 * @brief The pack opened, its header checked against its index, and every
 *        object's place in order.
 *
 * @param[in,out] _repo  the repository.
 * @param[in,out] _pack  the pack.
 * @return true when open; false otherwise, the repository saying why.
 */
static
bool
d_internal_pack_open(
    struct dj_git_repo* _repo,
    struct dj_git_pack* _pack
)
{
    // opened already
    if (_pack->file)
    {
        return true;
    }

    const size_t hash       = d_git_repo_hash_size(_repo);
    uint8_t      header[12] = {0};

    _pack->file   = d_git_file_open(_pack->path,
                                    &_pack->file_size);
    _pack->sorted = malloc(((size_t)_pack->count + 1u)
                           * sizeof(*_pack->sorted));

    // the pack, its header and trailer, and its places
    if ( (!_pack->file)                                 ||
         (!_pack->sorted)                               ||
         (_pack->file_size < (12u + hash))              ||
         (!d_git_file_read_at(_pack->file,
                              0u,
                              header,
                              12u))                     ||
         (memcmp(header,
                 "PACK",
                 4u) != 0)                              ||
         (d_internal_be32(&header[8]) != _pack->count)  ||
         (!d_internal_pack_sort(_pack)) )
    {
        d_git_file_close(_pack->file);
        free(_pack->sorted);
        _pack->file   = NULL;
        _pack->sorted = NULL;

        return d_git_repo_fail(_repo,
                               "cannot read pack",
                               _pack->path);
    }

    return true;
}

/**
 * @brief Where the object at a place ends: at the next object's place, or the
 *        pack's trailer.
 *
 * @param[in] _pack    the pack.
 * @param[in] _offset  the object's place in the pack.
 * @param[in] _hash    the length of a name, in bytes.
 * @return where it ends.
 */
static
uint64_t
d_internal_pack_end(
    const struct dj_git_pack* _pack,
    uint64_t                  _offset,
    size_t                    _hash
)
{
    const uint64_t trailer = _pack->file_size - _hash;
    size_t         low     = 0u;
    size_t         high    = _pack->count;

    // the first place past this one
    while (low < high)
    {
        const size_t middle = low + ((high - low) / 2u);

        // past it, or not
        if (_pack->sorted[middle] > _offset)
        {
            high = middle;
        }
        else
        {
            low = middle + 1u;
        }
    }

    return ( (low < _pack->count) &&
             (_pack->sorted[low] < trailer) )
           ? _pack->sorted[low]
           : trailer;
}


//==============================================================================
// 4.  PACKED OBJECTS
//==============================================================================

// dj_internal_entry
//   struct: one object of a pack, its header read: its type - a delta's
//   among them - the size it inflates to, where its stream begins and
//   ends, and a delta's base: a place back along the pack, or a name.
struct dj_internal_entry
{
    unsigned          type;
    uint64_t          size;
    uint64_t          offset;
    uint64_t          stream;
    uint64_t          end;
    uint64_t          base_offset;
    struct dj_git_oid base_oid;
};

/**
 * @brief An object's header at a place in a pack: its type and size, the size
 *        seven bits a byte after the first four; then a delta's base - a place
 *        back, in git's offset encoding, or a name.
 *
 * @param[in]  _repo    the repository.
 * @param[in]  _pack    the pack.
 * @param[in]  _offset  the object's place in the pack.
 * @param[out] _out     receives the header.
 * @return true when read; false for one git would not read.
 *
 * Long as a pack entry's header - its type, its size, and its base, by offset
 * or by name - is read in one pass.
 */
static
bool
d_internal_entry_header(
    const struct dj_git_repo* _repo,
    const struct dj_git_pack* _pack,
    uint64_t                  _offset,
    struct dj_internal_entry* _out
)
{
    const size_t   hash     = d_git_repo_hash_size(_repo);
    uint8_t        head[64] = {0};
    const uint64_t end      = d_internal_pack_end(_pack,
                                                  _offset,
                                                  hash);
    const size_t   want     = ((end - _offset) < sizeof(head))
                            ? (size_t)(end - _offset)
                            : sizeof(head);
    size_t         at       = 0u;

    memset(_out,
           0,
           sizeof(*_out));

    // the header's bytes
    if ( (end <= _offset) ||
         (!d_git_file_read_at(_pack->file,
                              _offset,
                              head,
                              want)) )
    {
        return false;
    }

    _out->offset = _offset;
    _out->end    = end;
    _out->type   = (head[0] >> 4) & 7u;
    _out->size   = head[0] & 15u;

    // the size's further bytes
    for (unsigned shift = 4u; ( (head[at] & 0x80u) != 0u ); shift += 7u)
    {
        // a header that runs on too long
        if ( (++at >= want) ||
             (shift > 57u) )
        {
            return false;
        }

        _out->size |= (uint64_t)(head[at] & 0x7Fu) << shift;
    }

    ++at;

    // a delta's base: a place back, or a name
    if (_out->type == D_INTERNAL_OFS_DELTA)
    {
        uint64_t back = head[at] & 0x7Fu;

        // each further byte, one more added before the shift
        while ( (head[at] & 0x80u) != 0u )
        {
            // a place that runs on too long
            if (++at >= want)
            {
                return false;
            }

            back = ((back + 1u) << 7) | (head[at] & 0x7Fu);
        }

        ++at;

        // a base before this object
        if ( (back == 0u) ||
             (back > _offset) )
        {
            return false;
        }

        _out->base_offset = _offset - back;
    }
    else if (_out->type == D_INTERNAL_REF_DELTA)
    {
        // the name, whole
        if ((at + hash) > want)
        {
            return false;
        }

        memcpy(_out->base_oid.bytes,
               &head[at],
               hash);
        at += hash;
    }

    _out->stream = _offset + at;

    return ( (_out->type != 0u)  &&
             (_out->type != 5u)  &&
             (_out->stream < end) );
}

/**
 * @brief An object's stream, read and inflated to the size its header says.
 *
 * @param[in]  _pack   the pack.
 * @param[in]  _entry  the object's header.
 * @param[out] _out    receives the bytes; nothing when it fails.
 * @return true when inflated to its size; false otherwise.
 */
static
bool
d_internal_entry_inflate(
    const struct dj_git_pack*       _pack,
    const struct dj_internal_entry* _entry,
    struct dj_git_inflated*         _out
)
{
    const uint64_t most   = (size_t)-1 / 2u;
    const uint64_t length = _entry->end - _entry->stream;
    uint8_t* const bytes  = ( (length > 0u)     &&
                              (length <= most)  &&
                              (_entry->size <= most) )
                            ? malloc((size_t)length)
                            : NULL;

    memset(_out,
           0,
           sizeof(*_out));

    // the stream's bytes
    if ( (!bytes) ||
         (!d_git_file_read_at(_pack->file,
                              _entry->stream,
                              bytes,
                              (size_t)length)) )
    {
        free(bytes);

        return false;
    }

    const bool inflated = d_git_inflate(bytes,
                                        (size_t)length,
                                        (size_t)_entry->size,
                                        _out);

    free(bytes);

    // an object of nothing inflates to nothing
    if ( (inflated) &&
         (!_out->bytes) )
    {
        _out->bytes = malloc(1u);
    }

    // one that did not inflate, or not to its size, leaves nothing
    if ( (!inflated)     ||
         (!_out->bytes)  ||
         (_out->length != _entry->size) )
    {
        free(_out->bytes);
        memset(_out,
               0,
               sizeof(*_out));

        return false;
    }

    return true;
}

/**
 * @brief A delta's size, seven bits a byte, least significant first.
 *
 * @param[in]     _delta   the delta.
 * @param[in]     _length  its length.
 * @param[in,out] _at      where to read; moved past the size.
 * @param[out]    _out     receives the size.
 * @return true when read; false past its end, or for one past 64 bits.
 */
static
bool
d_internal_varint(
    const uint8_t* _delta,
    size_t         _length,
    size_t*        _at,
    uint64_t*      _out
)
{
    *_out = 0u;

    // seven bits a byte, until a byte without its top bit
    for (unsigned shift = 0u; shift < 64u; shift += 7u)
    {
        // a delta that ends within it
        if (*_at >= _length)
        {
            return false;
        }

        const uint8_t byte = _delta[(*_at)++];

        *_out |= (uint64_t)(byte & 0x7Fu) << shift;

        // the last byte
        if ((byte & 0x80u) == 0u)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief A delta's copy: which of up to four bytes of place and three of size
 *        follow, by the command's bits; a size of 0 is 64 KiB.
 *
 * @param[in]     _delta       the delta.
 * @param[in]     _length      its length.
 * @param[in,out] _at          where to read; moved past the copy.
 * @param[in]     _command     the command.
 * @param[out]    _out_offset  receives the place in the base.
 * @param[out]    _out_size    receives the size.
 * @return true when read; false past its end.
 */
static
bool
d_internal_delta_copy(
    const uint8_t* _delta,
    size_t         _length,
    size_t*        _at,
    uint8_t        _command,
    uint64_t*      _out_offset,
    uint64_t*      _out_size
)
{
    *_out_offset = 0u;
    *_out_size   = 0u;

    // the place's bytes, then the size's, each present when its bit is
    for (unsigned bit = 0u; bit < 7u; ++bit)
    {
        // a byte not present
        if ((_command & (1u << bit)) == 0u)
        {
            continue;
        }

        // a delta that ends within it
        if (*_at >= _length)
        {
            return false;
        }

        const uint64_t byte = _delta[(*_at)++];

        // a place's byte, or a size's
        if (bit < 4u)
        {
            *_out_offset |= byte << (bit * 8u);
        }
        else
        {
            *_out_size |= byte << ((bit - 4u) * 8u);
        }
    }

    *_out_size = (*_out_size == 0u) ? 0x10000u : *_out_size;

    return true;
}

/**
 * @brief A delta applied to its base, as git's patch_delta applies one: the
 *        base's size and the result's, then copies from the base and inserts of
 *        the delta's own bytes, until the result is its size.
 *
 * @param[in]  _base       the base.
 * @param[in]  _base_size  its size.
 * @param[in]  _delta      the delta.
 * @param[in]  _length     its length.
 * @param[out] _out        receives the result.
 * @return true when applied; false for a delta that does not fit its base, or
 *         when memory runs out.
 *
 * Long as a delta's two sizes and its copies and inserts are read in one loop,
 * each checked.
 */
static
bool
d_internal_delta_apply(
    const uint8_t*                 _base,
    size_t                         _base_size,
    const uint8_t*                 _delta,
    size_t                         _length,
    struct dj_internal_raw_object* _out
)
{
    // the most a byte of the delta can give: a copy of its base, 16 MiB at a
    // time
    const uint64_t each        = (_base_size > 0xFFFFFFu)
                                 ? 0xFFFFFFu
                                 : ( (_base_size > 0u) ? _base_size : 1u );
    size_t         at          = 0u;
    uint64_t       base_size   = 0u;
    uint64_t       result_size = 0u;

    // the sizes, the base's as it is, the result's one the delta can fill
    if ( (!d_internal_varint(_delta,
                             _length,
                             &at,
                             &base_size))             ||
         (!d_internal_varint(_delta,
                             _length,
                             &at,
                             &result_size))           ||
         (base_size != _base_size)                    ||
         (result_size > (uint64_t)((size_t)-1 / 2u))  ||
         ((result_size / each) > (uint64_t)(_length - at)) )
    {
        return false;
    }

    uint8_t* const out    = malloc((size_t)result_size + 1u);
    size_t         filled = 0u;

    // room for the result
    if (!out)
    {
        return false;
    }

    // each command
    while (at < _length)
    {
        const uint8_t command = _delta[at++];
        uint64_t      offset  = 0u;
        uint64_t      size    = command;

        // a copy from the base, an insert, or a command that is none
        if ( (command & 0x80u) != 0u )
        {
            // its place and size, within the base and the result
            if ( (!d_internal_delta_copy(_delta,
                                         _length,
                                         &at,
                                         command,
                                         &offset,
                                         &size))  ||
                 ((offset + size) > _base_size)   ||
                 ((filled + size) > result_size) )
            {
                free(out);

                return false;
            }

            memcpy(&out[filled],
                   &_base[offset],
                   (size_t)size);
        }
        else if ( (command == 0u)          ||
                  ((at + size) > _length)  ||
                  ((filled + size) > result_size) )
        {
            free(out);

            return false;
        }
        else
        {
            memcpy(&out[filled],
                   &_delta[at],
                   (size_t)size);
            at += (size_t)size;
        }

        filled += (size_t)size;
    }

    // the result its size
    if (filled != result_size)
    {
        free(out);

        return false;
    }

    out[filled] = '\0';
    _out->data  = out;
    _out->size  = filled;

    return true;
}

/**
 * @brief The slot a place's base is kept in.
 *
 * @param[in] _store   the store's index.
 * @param[in] _pack    the pack's index.
 * @param[in] _offset  the place.
 * @return the slot.
 */
static
size_t
d_internal_cache_slot(
    size_t   _store,
    size_t   _pack,
    uint64_t _offset
)
{
    const uint64_t mixed = (_offset * 0x9E3779B97F4A7C15u)
                           ^ ((uint64_t)_store << 40)
                           ^ ((uint64_t)_pack << 20);

    return (size_t)(mixed >> 56) % D_GIT_CACHE_SLOTS;
}

/**
 * @brief A base kept for a place, copied; false for none.
 *
 * @param[in]  _repo    the repository.
 * @param[in]  _store   the store's index.
 * @param[in]  _pack    the pack's index in its store.
 * @param[in]  _offset  the object's place in the pack.
 * @param[out] _out     receives the copy.
 * @return true when one is kept; false for none, or when memory runs out.
 */
static
bool
d_internal_cache_find(
    const struct dj_git_repo*      _repo,
    size_t                         _store,
    size_t                         _pack,
    uint64_t                       _offset,
    struct dj_internal_raw_object* _out
)
{
    const struct dj_git_cached* const cached =
        &_repo->cache[d_internal_cache_slot(_store,
                                            _pack,
                                            _offset)];

    // the place's
    if ( (!cached->data)            ||
         (cached->store != _store)  ||
         (cached->pack != _pack)    ||
         (cached->offset != _offset) )
    {
        return false;
    }

    _out->data = malloc(cached->size + 1u);

    // room for the copy
    if (!_out->data)
    {
        return false;
    }

    memcpy(_out->data,
           cached->data,
           cached->size + 1u);
    _out->type = cached->type;
    _out->size = cached->size;

    return true;
}

/**
 * @brief Keeps a base for its place, in place of what its slot held, unless it
 *        is too large to keep.
 *
 * @param[in,out] _repo    the repository.
 * @param[in]     _store   the store's index.
 * @param[in]     _pack    the pack's index in its store.
 * @param[in]     _offset  the object's place in the pack.
 * @param[in]     _object  the object.
 */
static
void
d_internal_cache_keep(
    struct dj_git_repo*                  _repo,
    size_t                               _store,
    size_t                               _pack,
    uint64_t                             _offset,
    const struct dj_internal_raw_object* _object
)
{
    struct dj_git_cached* const cached =
        &_repo->cache[d_internal_cache_slot(_store,
                                            _pack,
                                            _offset)];

    const size_t after = _repo->cache_bytes - ( (cached->data) ? cached->size
                                                               : 0u )
                         + _object->size;

    // too large to keep, alone or with the rest
    if ( (_object->size > D_INTERNAL_CACHE_MOST) ||
         (after > D_INTERNAL_CACHE_TOTAL) )
    {
        return;
    }

    uint8_t* const copy = malloc(_object->size + 1u);

    // memory that ran out keeps nothing
    if (!copy)
    {
        return;
    }

    memcpy(copy,
           _object->data,
           _object->size + 1u);
    free(cached->data);
    _repo->cache_bytes = after;
    cached->store  = _store;
    cached->pack   = _pack;
    cached->offset = _offset;
    cached->type   = _object->type;
    cached->data   = copy;
    cached->size   = _object->size;

    return;
}

/**
 * @brief Where a delta's base is in the delta's own pack: back along it, or
 *        where its index has the name.
 *
 * @param[in]  _pack   the pack.
 * @param[in]  _entry  the delta's header.
 * @param[in]  _hash   the length of a name, in bytes.
 * @param[out] _out    receives the place.
 * @return true when the pack has it; false for a name it does not.
 */
static
bool
d_internal_base_place(
    const struct dj_git_pack*       _pack,
    const struct dj_internal_entry* _entry,
    size_t                          _hash,
    uint64_t*                       _out
)
{
    // a place back along the pack
    if (_entry->type == D_INTERNAL_OFS_DELTA)
    {
        *_out = _entry->base_offset;

        return true;
    }

    const size_t index = d_internal_pack_find(_pack,
                                              &_entry->base_oid,
                                              _hash);

    return ( (index != D_GIT_REPO_NONE) &&
             (d_internal_pack_offset(_pack,
                                     index,
                                     _out)) );
}

/**
 * @brief The base of a delta that names one its own pack does not have, read
 *        from wherever it is.
 *
 * @param[in,out] _repo   the repository.
 * @param[in]     _entry  the delta's header.
 * @param[out]    _out    receives the base.
 * @return true when read; false otherwise, the repository saying why.
 */
static
bool
d_internal_delta_base(
    struct dj_git_repo*             _repo,
    const struct dj_internal_entry* _entry,
    struct dj_internal_raw_object*  _out
)
{
    // bases that lead through packs without end
    if (_repo->nested >= D_INTERNAL_NESTED_MOST)
    {
        return d_git_repo_fail(_repo,
                               "a delta's bases run through too many packs",
                               NULL);
    }

    ++_repo->nested;

    const bool read = d_internal_read_any(_repo,
                                          &_entry->base_oid,
                                          _out);

    --_repo->nested;

    return read;
}

/**
 * @brief A chain of deltas applied outward from their base: each one's delta
 *        inflated and applied to what the one before it made, each result kept
 *        as a base for what comes after.
 *
 * @param[in,out] _repo    the repository.
 * @param[in]     _store   the store's index.
 * @param[in]     _pack    the pack's index in its store.
 * @param[in]     _chain   the deltas, the base's first.
 * @param[in]     _count   how many.
 * @param[in,out] _object  the base; the result in its place.
 * @return true when read; false otherwise, the repository saying why.
 */
static
bool
d_internal_chain_apply(
    struct dj_git_repo*             _repo,
    size_t                          _store,
    size_t                          _pack,
    const struct dj_internal_entry* _chain,
    size_t                          _count,
    struct dj_internal_raw_object*  _object
)
{
    struct dj_git_pack* const pack = &_repo->stores[_store].packs[_pack];

    // from the base outward
    for (size_t at = _count; at-- > 0u;)
    {
        struct dj_git_inflated        delta  = {0};
        struct dj_internal_raw_object result = {0};

        memset(&result,
               0,
               sizeof(result));

        // the delta, inflated and applied
        if ( (!d_internal_entry_inflate(pack,
                                        &_chain[at],
                                        &delta)) ||
             (!d_internal_delta_apply(_object->data,
                                      _object->size,
                                      delta.bytes,
                                      delta.length,
                                      &result)) )
        {
            free(delta.bytes);

            return d_git_repo_fail(_repo,
                                   "bad delta in pack",
                                   pack->path);
        }

        free(delta.bytes);
        free(_object->data);
        result.type = _object->type;
        *_object    = result;
        d_internal_cache_keep(_repo,
                              _store,
                              _pack,
                              _chain[at].offset,
                              _object);
    }

    return true;
}

/**
 * @brief Room for one more delta in a chain.
 *
 * @param[in,out] _chain     the chain; replaced when it grows.
 * @param[in]     _count     how many it holds.
 * @param[in,out] _capacity  how many it has room for.
 * @return true when there is room; false when memory runs out.
 */
static
bool
d_internal_chain_grow(
    struct dj_internal_entry** _chain,
    size_t                     _count,
    size_t*                    _capacity
)
{
    // room left
    if (_count < *_capacity)
    {
        return true;
    }

    const size_t                    wanted = (*_capacity > 0u)
                                             ? (*_capacity * 2u)
                                             : 16u;
    struct dj_internal_entry* const grown  = realloc(*_chain,
                                                     wanted * sizeof(*grown));

    // memory that ran out
    if (!grown)
    {
        return false;
    }

    *_chain    = grown;
    *_capacity = wanted;

    return true;
}

/**
 * @brief The object at a place in a pack: its deltas walked back, place by
 *        place, to a base, then applied outward.
 *
 * @param[in,out] _repo    the repository.
 * @param[in]     _store   the store's index.
 * @param[in]     _pack    the pack's index in its store.
 * @param[in]     _offset  the object's place in the pack.
 * @param[out]    _out     receives the object.
 * @return true when read; false otherwise, the repository saying why.
 *
 * A base named is looked for in the same pack, then read by name, which may
 * lead to another. A chain of more deltas than the pack has objects has come
 * round to where it was.
 *
 * Long as a chain of deltas is followed to its base, from the cache or the
 * pack, before it is applied.
 */
static
bool
d_internal_packed_at(
    struct dj_git_repo*            _repo,
    size_t                         _store,
    size_t                         _pack,
    uint64_t                       _offset,
    struct dj_internal_raw_object* _out
)
{
    struct dj_git_pack* const pack     = &_repo->stores[_store].packs[_pack];
    const size_t              hash     = d_git_repo_hash_size(_repo);
    struct dj_internal_entry* chain    = NULL;
    size_t                    count    = 0u;
    size_t                    capacity = 0u;
    uint64_t                  at       = _offset;
    bool                      based    = false;

    memset(_out,
           0,
           sizeof(*_out));

    // back along the deltas, until a base
    while (!based)
    {
        struct dj_internal_entry entry = {0};

        // one kept, or the entry's header
        if (d_internal_cache_find(_repo,
                                  _store,
                                  _pack,
                                  at,
                                  _out))
        {
            break;
        }
        else if ( (count > pack->count)               ||
                  (!d_internal_entry_header(_repo,
                                            pack,
                                            at,
                                            &entry))  ||
                  (!d_internal_chain_grow(&chain,
                                          count,
                                          &capacity)) )
        {
            free(chain);

            return d_git_repo_fail(_repo,
                                   "bad object in pack",
                                   pack->path);
        }

        // a delta goes back; an object of its own is the base
        if (entry.type >= D_INTERNAL_OFS_DELTA)
        {
            chain[count++] = entry;

            // a base of this pack goes on; one from elsewhere ends the walk
            if (d_internal_base_place(pack,
                                      &entry,
                                      hash,
                                      &at))
            {
                continue;
            }

            // the base from elsewhere, read
            if (!d_internal_delta_base(_repo,
                                       &entry,
                                       _out))
            {
                free(chain);

                return false;
            }

            break;
        }

        struct dj_git_inflated inflated = {0};

        // the base itself
        if (!d_internal_entry_inflate(pack,
                                      &entry,
                                      &inflated))
        {
            free(chain);

            return d_git_repo_fail(_repo,
                                   "bad object in pack",
                                   pack->path);
        }

        _out->type = (enum dj_git_object_type)entry.type;
        _out->data = inflated.bytes;
        _out->size = inflated.length;
        d_internal_cache_keep(_repo,
                              _store,
                              _pack,
                              at,
                              _out);
        based      = true;
    }

    const bool applied = d_internal_chain_apply(_repo,
                                                _store,
                                                _pack,
                                                chain,
                                                count,
                                                _out);

    free(chain);

    // a chain that would not apply leaves nothing
    if (!applied)
    {
        free(_out->data);
        memset(_out,
               0,
               sizeof(*_out));
    }

    return applied;
}


//==============================================================================
// 5.  LOOSE OBJECTS
//==============================================================================

/**
 * @brief Where a loose object would be: its name's first two digits a
 *        directory, the rest the file.
 *
 * @param[in] _repo     the repository.
 * @param[in] _objects  the objects directory.
 * @param[in] _oid      the object's name.
 * @return the path, for the caller to free; NULL when memory runs out.
 */
static
char*
d_internal_loose_path(
    const struct dj_git_repo* _repo,
    const char*               _objects,
    const struct dj_git_oid*  _oid
)
{
    char hex[(2u * D_GIT_OID_MOST) + 2u] = {0};

    d_internal_hex(_repo,
                   _oid,
                   hex);
    memmove(&hex[3],
            &hex[2],
            strlen(&hex[2]) + 1u);
    hex[2] = '/';

    return d_git_path_join(_objects,
                           hex);
}

/**
 * @brief A loose object's header, "type size" and a NUL: its type, its size,
 *        and how long it is; false for one git would not read.
 *
 * @param[in]  _bytes     the object's bytes, inflated.
 * @param[in]  _length    how many.
 * @param[out] _out_type  receives the type.
 * @param[out] _out_size  receives the size.
 * @param[out] _out_used  receives the header's length.
 * @return true when read; false for one git would not read.
 */
static
bool
d_internal_loose_header(
    const uint8_t*           _bytes,
    size_t                   _length,
    enum dj_git_object_type* _out_type,
    size_t*                  _out_size,
    size_t*                  _out_used
)
{
    const uint8_t* const space    = memchr(_bytes,
                                           ' ',
                                           (_length < 16u)
                                           ? _length
                                           : 16u);
    const uint8_t* const nul      = memchr(_bytes,
                                           '\0',
                                           (_length < 64u)
                                           ? _length
                                           : 64u);
    char                 type[16] = {0};

    // a type, a space, digits, and a NUL
    if ( (!space)       ||
         (!nul)         ||
         (nul < space)  ||
         ((size_t)(space - _bytes) >= sizeof(type)) )
    {
        return false;
    }

    memcpy(type,
           _bytes,
           (size_t)(space - _bytes));
    type[space - _bytes] = '\0';
    *_out_type = d_git_object_type_named(type);
    *_out_size = 0u;

    // the size, in decimal
    for (const uint8_t* at = space + 1; at < nul; ++at)
    {
        // a digit
        if ( (*at < '0')  ||
             (*at > '9')  ||
             (*_out_size > ((size_t)-1 / 10u)) )
        {
            return false;
        }

        *_out_size = (*_out_size * 10u) + (size_t)(*at - '0');
    }

    *_out_used = (size_t)(nul - _bytes) + 1u;

    return ( (*_out_type != D_GIT_OBJECT_NONE) &&
             (nul > (space + 1)) );
}

/**
 * @brief A loose object of a store: inflated, its header read, its size as the
 *        header says, its name the hash of all it is.
 *
 * @param[in,out] _repo       the repository.
 * @param[in]     _objects    the objects directory.
 * @param[in]     _oid        the object's name.
 * @param[out]    _out        receives the object.
 * @param[out]    _out_there  receives whether there is a file of it.
 * @return true when read; false when it is not there, nothing said, or is
 *         unsound, the repository saying why.
 */
static
bool
d_internal_loose_read(
    struct dj_git_repo*            _repo,
    const char*                    _objects,
    const struct dj_git_oid*       _oid,
    struct dj_internal_raw_object* _out,
    bool*                          _out_there
)
{
    char* const            path     = d_internal_loose_path(_repo,
                                                            _objects,
                                                            _oid);
    size_t                 length   = 0u;
    uint8_t* const         bytes    = (path) ? (uint8_t*)d_git_file_read(
        path,
        &length)
                                    : NULL;
    struct dj_git_inflated inflated = {0};

    free(path);
    *_out_there = (bytes != NULL);

    // not there
    if (!bytes)
    {
        return false;
    }

    const bool        read  = d_git_inflate(bytes,
                                            length,
                                            0u,
                                            &inflated);
    size_t            size  = 0u;
    size_t            used  = 0u;
    struct dj_git_oid named = {0};

    free(bytes);

    // a stream, a header, and the size it says
    if ( (!read)                            ||
         (!d_internal_loose_header(inflated.bytes,
                                   inflated.length,
                                   &_out->type,
                                   &size,
                                   &used))  ||
         ((used + size) != inflated.length) )
    {
        free(inflated.bytes);

        return d_git_repo_fail(_repo,
                               "loose object is corrupt",
                               NULL);
    }

    d_git_repo_hash_object(_repo,
                           _out->type,
                           &inflated.bytes[used],
                           size,
                           &named);

    // the name it hashes to
    if (!d_git_repo_same_oid(_repo,
                             &named,
                             _oid))
    {
        free(inflated.bytes);

        return d_git_repo_fail(_repo,
                               "loose object does not hash to its "
                               "name",
                               NULL);
    }

    memmove(inflated.bytes,
            &inflated.bytes[used],
            size);

    uint8_t* const data = realloc(inflated.bytes,
                                  size + 1u);

    _out->data = (data) ? data : inflated.bytes;
    _out->data[size] = '\0';
    _out->size = size;

    return true;
}


//==============================================================================
// 6.  READING
//==============================================================================

/**
 * @brief An object, by name, from the first store that has it: loose there,
 *        then in each of its packs.
 *
 * @param[in,out] _repo  the repository.
 * @param[in]     _oid   the object's name.
 * @param[out]    _out   receives the object.
 * @return true when read; false when no store has it, or it is unsound, the
 *         repository saying why.
 */
static
bool
d_internal_read_any(
    struct dj_git_repo*            _repo,
    const struct dj_git_oid*       _oid,
    struct dj_internal_raw_object* _out
)
{
    const size_t hash = d_git_repo_hash_size(_repo);

    memset(_out,
           0,
           sizeof(*_out));

    // the stores found
    if (!d_internal_stores(_repo))
    {
        return false;
    }

    // each store in turn
    for (size_t store = 0u; store < _repo->store_count; ++store)
    {
        bool there = false;

        // loose
        if ( (d_internal_loose_read(_repo,
                                    _repo->stores[store].path,
                                    _oid,
                                    _out,
                                    &there)) ||
             (there) )
        {
            return ( (there)              &&
                     (_out->data != NULL) );
        }

        // the store's packs
        if (!d_internal_packs(_repo,
                              &_repo->stores[store]))
        {
            return false;
        }

        // each pack
        for (size_t pack = 0u; pack < _repo->stores[store].pack_count; ++pack)
        {
            struct dj_git_pack* const record =
                &_repo->stores[store].packs[pack];
            const size_t              index  = d_internal_pack_find(record,
                                                                    _oid,
                                                                    hash);
            uint64_t                  offset = 0u;

            // the object's place, read
            if (index != D_GIT_REPO_NONE)
            {
                return ( (d_internal_pack_open(_repo,
                                               record))     &&
                         (d_internal_pack_offset(record,
                                                 index,
                                                 &offset))  &&
                         (d_internal_packed_at(_repo,
                                               store,
                                               pack,
                                               offset,
                                               _out)) );
            }
        }
    }

    return d_git_repo_fail(_repo,
                           "no such object",
                           NULL);
}

/*
d_git_repo_read
  d_internal_read_any, its bytes handed over.
*/
bool
d_git_repo_read(
    struct dj_git_repo*      _repo,
    const struct dj_git_oid* _oid,
    struct dj_git_object*    _out
)
{
    struct dj_internal_raw_object raw = {0};

    memset(_out,
           0,
           sizeof(*_out));

    // a repository and a name
    if ( (!_repo) ||
         (!_oid) )
    {
        return false;
    }

    // the object, of a type there is
    if ( (!d_internal_read_any(_repo,
                               _oid,
                               &raw))      ||
         (raw.type < D_GIT_OBJECT_COMMIT)  ||
         (raw.type > D_GIT_OBJECT_TAG) )
    {
        free(raw.data);

        // a failure says why
        if (_repo->problem[0] == '\0')
        {
            (void)d_git_repo_fail(_repo,
                                  "no such object",
                                  NULL);
        }

        return false;
    }

    _out->type = raw.type;
    _out->data = raw.data;
    _out->size = raw.size;

    return true;
}

/*
d_git_repo_has
  Each store searched, loose then packed, without reading the object.
*/
bool
d_git_repo_has(
    struct dj_git_repo*      _repo,
    const struct dj_git_oid* _oid
)
{
    const size_t hash = d_git_repo_hash_size(_repo);

    // a repository, a name, and the stores
    if ( (!_repo)  ||
         (!_oid)   ||
         (!d_internal_stores(_repo)) )
    {
        return false;
    }

    // each store, loose then packed
    for (size_t store = 0u; store < _repo->store_count; ++store)
    {
        char* const             path  =
            d_internal_loose_path(_repo,
                                  _repo->stores[store].path,
                                  _oid);
        struct dj_git_file_info info  = {0};
        const bool              loose = ( (path)                   &&
                                          (d_git_file_info(path,
                                                           &info)) );

        free(path);

        // loose, or the store's packs read
        if (loose)
        {
            return true;
        }
        else if (!d_internal_packs(_repo,
                                   &_repo->stores[store]))
        {
            return false;
        }

        // each pack's index
        for (size_t pack = 0u; pack < _repo->stores[store].pack_count; ++pack)
        {
            // the name among it
            if (d_internal_pack_find(&_repo->stores[store].packs[pack],
                                     _oid,
                                     hash) != D_GIT_REPO_NONE)
            {
                return true;
            }
        }
    }

    return false;
}


//==============================================================================
// 7.  PARSING
//==============================================================================

/**
 * @brief A name in hex at the start of text, of the repository's length.
 *
 * @param[in]  _repo    the repository.
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 * @param[out] _out     receives the name.
 * @return true when read; false otherwise.
 */
static
bool
d_internal_parse_name(
    const struct dj_git_repo* _repo,
    const char*               _text,
    size_t                    _length,
    struct dj_git_oid*        _out
)
{
    const size_t size                            = d_git_repo_hash_size(_repo);
    char         hex[(2u * D_GIT_OID_MOST) + 1u] = {0};

    // the digits there
    if (_length < (size * 2u))
    {
        return false;
    }

    memcpy(hex,
           _text,
           size * 2u);
    hex[size * 2u] = '\0';

    return d_git_repo_parse_hex(_repo,
                                hex,
                                _out);
}

/**
 * @brief An author, committer or tagger, as git's split_ident_line reads one:
 *        the name before ` <`, the address between the angles, then the time
 *        and the zone.
 *
 * @param[in]  _text    the text.
 * @param[in]  _length  the length of `_text`, in bytes.
 * @param[out] _out     receives the result.
 *
 * Long as git's split_ident_line is, which it follows: the name, the address,
 * the time and the zone.
 */
static
void
d_internal_parse_person(
    const char*           _text,
    size_t                _length,
    struct dj_git_person* _out
)
{
    const char* const open  = memchr(_text,
                                     '<',
                                     _length);
    const char* const close = (open) ? memchr(open,
                                              '>',
                                              _length
                                                  - (size_t)(open - _text))
                                     : NULL;

    memset(_out,
           0,
           sizeof(*_out));

    // an address in angles
    if (!close)
    {
        _out->name        = _text;
        _out->name_length = _length;

        return;
    }

    size_t name = (size_t)(open - _text);

    // the spaces before the angle are not the name's
    while ( (name > 0u) &&
            (_text[name - 1u] == ' ') )
    {
        --name;
    }

    _out->name         = _text;
    _out->name_length  = name;
    _out->email        = open + 1;
    _out->email_length = (size_t)(close - open) - 1u;

    const char* at   = close + 1;
    const char* end  = _text + _length;
    bool        fits = true;

    // the spaces before the time
    while ( (at < end) &&
            (*at == ' ') )
    {
        ++at;
    }

    // the time's digits; one past 64 bits reads as 0, as git reads it
    while ( (at < end)    &&
            (*at >= '0')  &&
            (*at <= '9') )
    {
        const int digit = *at - '0';

        fits       = ( (fits) &&
                       (_out->time <= ((INT64_MAX - digit) / 10)) );
        _out->time = (fits) ? ((_out->time * 10) + digit) : 0;
        ++at;
    }

    // the spaces before the zone
    while ( (at < end) &&
            (*at == ' ') )
    {
        ++at;
    }

    // a zone: a sign and four digits
    if ( ((end - at) >= 5) &&
         ( (*at == '+') ||
           (*at == '-') ) )
    {
        const int hours   = ((at[1] - '0') * 10) + (at[2] - '0');
        const int minutes = ((at[3] - '0') * 10) + (at[4] - '0');

        _out->offset = ((*at == '-') ? -1 : 1) * ((hours * 60) + minutes);
        memcpy(_out->zone,
               at,
               5u);
        _out->zone[5] = '\0';
    }

    return;
}

/**
 * @brief The next header line of a commit or tag from `*_at`: its key and
 *        value, `*_at` moved past it and the lines that continue it, which
 *        begin with a space.
 *
 * @param[in]     _object            the commit or tag.
 * @param[in,out] _at                where to read; moved past the line and
 *                                   those that continue it.
 * @param[out]    _out_value         receives the value.
 * @param[out]    _out_value_length  receives the value's length.
 * @param[out]    _out_key           receives the key, terminated.
 * @param[in]     _key_capacity      the size of `_out_key`.
 * @return true for a line; false at the blank line that ends the headers, or
 *         the content's end.
 */
static
bool
d_internal_header_line(
    const struct dj_git_object* _object,
    size_t*                     _at,
    const char**                _out_value,
    size_t*                     _out_value_length,
    char*                       _out_key,
    size_t                      _key_capacity
)
{
    const char* const text   = (const char*)_object->data;
    const size_t      length = _object->size;

    // the headers' end
    if ( (*_at >= length) ||
         (text[*_at] == '\n') )
    {
        return false;
    }

    const char* const line  = &text[*_at];
    const char* const end   = memchr(line,
                                     '\n',
                                     length - *_at);
    const size_t      size  = (end) ? (size_t)(end - line)
                                    : (length - *_at);
    const char* const space = memchr(line,
                                     ' ',
                                     size);
    const size_t      key   = (space) ? (size_t)(space - line) : size;

    // the key, as much as fits
    memcpy(_out_key,
           line,
           (key < _key_capacity) ? key : (_key_capacity - 1u));
    _out_key[(key < _key_capacity) ? key : (_key_capacity - 1u)] = '\0';
    *_out_value        = (space) ? (space + 1) : (line + size);
    *_out_value_length = (space) ? (size - key - 1u) : 0u;
    *_at              += size + ((end) ? 1u : 0u);

    // the lines that continue it
    while ( (*_at < length) &&
            (text[*_at] == ' ') )
    {
        const char* const next = memchr(&text[*_at],
                                        '\n',
                                        length - *_at);

        *_at = (next) ? ((size_t)(next - text) + 1u) : length;
    }

    return true;
}

/**
 * @brief One header of a commit kept: its tree, a parent, its author, committer
 *        and encoding; any other passed over.
 *
 * @param[in]     _repo    the repository.
 * @param[in]     _key     the key.
 * @param[in]     _value   the value.
 * @param[in]     _length  its length.
 * @param[in,out] _out     the commit; the header kept.
 * @return true when kept; false for one git would not read, or when memory runs
 *         out.
 */
static
bool
d_internal_commit_header(
    const struct dj_git_repo* _repo,
    const char*               _key,
    const char*               _value,
    size_t                    _length,
    struct dj_git_commit*     _out
)
{
    // each header git reads
    if (strcmp(_key,
               "tree") == 0)
    {
        return d_internal_parse_name(_repo,
                                     _value,
                                     _length,
                                     &_out->tree);
    }
    else if (strcmp(_key,
                    "parent") == 0)
    {
        struct dj_git_oid* const grown = realloc(_out->parents,
                                                 (_out->parent_count + 1u)
                                                     * sizeof(*grown));

        // room, and the name
        if (!grown)
        {
            return false;
        }

        _out->parents = grown;

        return ( (d_internal_parse_name(_repo,
                                        _value,
                                        _length,
                                        &_out->parents[_out->parent_count])) &&
                 (++_out->parent_count > 0u) );
    }
    else if (strcmp(_key,
                    "author") == 0)
    {
        d_internal_parse_person(_value,
                                _length,
                                &_out->author);
    }
    else if (strcmp(_key,
                    "committer") == 0)
    {
        d_internal_parse_person(_value,
                                _length,
                                &_out->committer);
    }
    else if (strcmp(_key,
                    "encoding") == 0)
    {
        _out->encoding        = _value;
        _out->encoding_length = _length;
    }

    return true;
}

/*
d_git_repo_parse_commit
  Each header line kept by d_internal_commit_header; the message what follows
the blank line.
*/
bool
d_git_repo_parse_commit(
    const struct dj_git_repo*   _repo,
    const struct dj_git_object* _object,
    struct dj_git_commit*       _out
)
{
    size_t      at      = 0u;
    const char* value   = NULL;
    size_t      length  = 0u;
    char        key[16] = {0};
    bool        tree    = false;

    memset(_out,
           0,
           sizeof(*_out));

    // a commit's content
    if ( (!_object)                              ||
         (_object->type != D_GIT_OBJECT_COMMIT)  ||
         (strncmp((const char*)_object->data,
                  "tree ",
                  5u) != 0) )
    {
        return false;
    }

    // each header
    while (d_internal_header_line(_object,
                                  &at,
                                  &value,
                                  &length,
                                  key,
                                  sizeof(key)))
    {
        tree = ( (tree)                ||
                 (strcmp(key,
                         "tree") == 0) );

        // one that will not parse
        if (!d_internal_commit_header(_repo,
                                      key,
                                      value,
                                      length,
                                      _out))
        {
            d_git_commit_release(_out);

            return false;
        }
    }

    // the message, after the blank line
    at                   += (at < _object->size) ? 1u : 0u;
    _out->message         = (const char*)&_object->data[at];
    _out->message_length  = _object->size - at;

    return tree;
}

/*
d_git_commit_release
  The parents freed, the commit zeroed.
*/
void
d_git_commit_release(
    struct dj_git_commit* _commit
)
{
    // nothing to release
    if (!_commit)
    {
        return;
    }

    free(_commit->parents);
    memset(_commit,
           0,
           sizeof(*_commit));

    return;
}

/*
d_git_repo_parse_tag
  Its object, type, tag and tagger read from its headers; the message what
follows the blank line.
*/
bool
d_git_repo_parse_tag(
    const struct dj_git_repo*   _repo,
    const struct dj_git_object* _object,
    struct dj_git_tag*          _out
)
{
    size_t      at       = 0u;
    const char* value    = NULL;
    size_t      length   = 0u;
    char        key[16]  = {0};
    char        type[16] = {0};
    bool        object   = false;

    memset(_out,
           0,
           sizeof(*_out));

    // a tag's content
    if ( (!_object) ||
         (_object->type != D_GIT_OBJECT_TAG) )
    {
        return false;
    }

    // each header
    while (d_internal_header_line(_object,
                                  &at,
                                  &value,
                                  &length,
                                  key,
                                  sizeof(key)))
    {
        // the object, its type, the name, the tagger
        if (strcmp(key,
                   "object") == 0)
        {
            object = d_internal_parse_name(_repo,
                                           value,
                                           length,
                                           &_out->object);
        }
        else if ( (strcmp(key,
                          "type") == 0) &&
                  (length < sizeof(type)) )
        {
            memcpy(type,
                   value,
                   length);
            type[length] = '\0';
            _out->type   = d_git_object_type_named(type);
        }
        else if (strcmp(key,
                        "tag") == 0)
        {
            _out->name        = value;
            _out->name_length = length;
        }
        else if (strcmp(key,
                        "tagger") == 0)
        {
            _out->has_tagger = true;
            d_internal_parse_person(value,
                                    length,
                                    &_out->tagger);
        }
    }

    at                   += (at < _object->size) ? 1u : 0u;
    _out->message         = (const char*)&_object->data[at];
    _out->message_length  = _object->size - at;

    return ( (object) &&
             (_out->type != D_GIT_OBJECT_NONE) );
}

/*
d_git_repo_tree_next
  Mode in octal, a space, a name and its NUL, then the raw name.
*/
bool
d_git_repo_tree_next(
    const struct dj_git_repo*   _repo,
    const struct dj_git_object* _tree,
    size_t*                     _at,
    struct dj_git_tree_entry*   _out
)
{
    const size_t      hash   = d_git_repo_hash_size(_repo);
    const char* const text   = (_tree) ? (const char*)_tree->data : NULL;
    const size_t      length = (_tree) ? _tree->size : 0u;

    memset(_out,
           0,
           sizeof(*_out));

    // an entry left
    if ( (!text) ||
         (*_at >= length) )
    {
        return false;
    }

    size_t at = *_at;

    // the mode, in octal, to its space
    while ( (at < length)      &&
            (text[at] >= '0')  &&
            (text[at] <= '7') )
    {
        _out->mode = (_out->mode << 3) | (uint32_t)(text[at] - '0');
        ++at;
    }

    // a space, a name, its NUL, and the name's bytes
    if ( (at == *_at)    ||
         (at >= length)  ||
         (text[at] != ' ') )
    {
        return false;
    }

    const char* const name = &text[at + 1u];
    const char* const nul  = memchr(name,
                                    '\0',
                                    length - at - 1u);

    // a name of something, and a whole name after it
    if ( (!nul)         ||
         (nul == name)  ||
         ((size_t)(nul - text) + 1u + hash > length) )
    {
        return false;
    }

    _out->name        = name;
    _out->name_length = (size_t)(nul - name);
    memcpy(_out->oid.bytes,
           nul + 1,
           hash);
    *_at = (size_t)(nul - text) + 1u + hash;

    return true;
}

/*
d_git_tree_find
  Each name of the path looked for in its tree in turn.
*/
bool
d_git_tree_find(
    struct dj_git_repo*      _repo,
    const struct dj_git_oid* _tree,
    const char*              _path,
    struct dj_git_oid*       _out,
    uint32_t*                _out_mode
)
{
    struct dj_git_oid at   = *_tree;
    const char*       name = _path;

    // each name of the path
    while (*name != '\0')
    {
        const char* const        slash  = strchr(name,
                                                 '/');
        const size_t             length = (slash) ? (size_t)(slash - name)
                                            : strlen(name);
        struct dj_git_object     tree   = {0};
        struct dj_git_tree_entry entry  = {0};
        size_t                   offset = 0u;
        bool                     found  = false;

        // an empty name is passed over
        if (length == 0u)
        {
            name = (slash) ? (slash + 1) : (name + length);

            continue;
        }

        // the tree there
        if ( (!d_git_repo_read(_repo,
                               &at,
                               &tree)) ||
             (tree.type != D_GIT_OBJECT_TREE) )
        {
            d_git_object_release(&tree);

            return false;
        }

        // its entry of the name
        while ( (!found) &&
                (d_git_repo_tree_next(_repo,
                                      &tree,
                                      &offset,
                                      &entry)) )
        {
            found = ( (entry.name_length == length) &&
                      (memcmp(entry.name,
                              name,
                              length) == 0) );
        }

        d_git_object_release(&tree);

        // the entry, a tree when more of the path follows
        if ( (!found)                    ||
             ( (slash)             &&
               (slash[1] != '\0')  &&
               (entry.mode != 040000u) ) )
        {
            return false;
        }

        at        = entry.oid;
        *_out_mode = entry.mode;
        name       = (slash) ? (slash + 1) : (name + length);
    }

    *_out = at;

    return true;
}


//==============================================================================
// 8.  PREFIXES
//==============================================================================

// dj_internal_prefix
//   struct: a prefix being looked for: its bytes, the length in hex
//   digits, and what has been found - the first name, and whether
//   another differs from it.
struct dj_internal_prefix
{
    struct dj_git_oid bytes;
    size_t            digits;
    struct dj_git_oid first;
    size_t            found;
};

/**
 * @brief Whether a name begins with the prefix's digits.
 *
 * @param[in] _prefix  the prefix.
 * @param[in] _name    the name.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_prefix_matches(
    const struct dj_internal_prefix* _prefix,
    const uint8_t*                   _name
)
{
    const size_t whole = _prefix->digits / 2u;

    // the whole bytes, then a last half
    if (memcmp(_name,
               _prefix->bytes.bytes,
               whole) != 0)
    {
        return false;
    }

    return ( ((_prefix->digits % 2u) == 0u) ||
             ((_name[whole] & 0xF0u)
                  == (_prefix->bytes.bytes[whole] & 0xF0u)) );
}

/**
 * @brief A name the prefix matches, counted once however many places hold it.
 *
 * @param[in,out] _repo    the repository.
 * @param[in,out] _prefix  the prefix.
 * @param[in]     _oid     the object's name.
 */
static
void
d_internal_prefix_found(
    const struct dj_git_repo*  _repo,
    struct dj_internal_prefix* _prefix,
    const struct dj_git_oid*   _oid
)
{
    // the first, or one that differs from it
    if (_prefix->found == 0u)
    {
        _prefix->first = *_oid;
        _prefix->found = 1u;
    }
    else if (!d_git_repo_same_oid(_repo,
                                  &_prefix->first,
                                  _oid))
    {
        _prefix->found = 2u;
    }

    return;
}

/**
 * @brief The loose names of a store the prefix matches: its first two digits a
 *        directory, the rest each file's name.
 *
 * @param[in]     _repo     the repository.
 * @param[in]     _objects  the objects directory.
 * @param[in,out] _prefix   the prefix; what is found kept.
 */
static
void
d_internal_prefix_loose(
    const struct dj_git_repo*  _repo,
    const char*                _objects,
    struct dj_internal_prefix* _prefix
)
{
    static const char digits[]     = "0123456789abcdef";
    char              directory[3] = {0};

    directory[0] = digits[_prefix->bytes.bytes[0] >> 4];
    directory[1] = digits[_prefix->bytes.bytes[0] & 15u];
    directory[2] = '\0';

    char* const path  = d_git_path_join(_objects,
                                        directory);
    char**      names = NULL;
    size_t      count = 0u;

    // the directory's names
    if ( (!path) ||
         (!d_fs_names(path,
                      &names,
                      &count)) )
    {
        free(path);

        return;
    }

    // each a name in hex, the rest of an object's
    for (size_t at = 0u;
         ( (_prefix->found < 2u) &&
           (at < count) );
         ++at)
    {
        char              hex[(2u * D_GIT_OID_MOST) + 1u] = {0};
        struct dj_git_oid oid                             = {0};

        (void)snprintf(hex,
                       sizeof(hex),
                       "%s%s",
                       directory,
                       names[at]);

        // a name, which the prefix matches
        if ( (d_git_repo_parse_hex(_repo,
                                   hex,
                                   &oid)) &&
             (d_internal_prefix_matches(_prefix,
                                        oid.bytes)) )
        {
            d_internal_prefix_found(_repo,
                                    _prefix,
                                    &oid);
        }
    }

    d_fs_names_free(names,
                    count);
    free(path);

    return;
}

/**
 * @brief The names of a pack the prefix matches: from the first not before the
 *        prefix, by binary search, while they match.
 *
 * @param[in,out] _repo    the repository.
 * @param[in]     _pack    the pack's index in its store.
 * @param[in]     _prefix  the prefix.
 */
static
void
d_internal_prefix_pack(
    const struct dj_git_repo*  _repo,
    const struct dj_git_pack*  _pack,
    struct dj_internal_prefix* _prefix
)
{
    const size_t hash = d_git_repo_hash_size(_repo);
    size_t       low  = 0u;
    size_t       high = _pack->count;

    // the first name not before the prefix's bytes
    while (low < high)
    {
        const size_t middle = low + ((high - low) / 2u);

        // before it, or not
        if (memcmp(&_pack->oids[middle * _pack->stride],
                   _prefix->bytes.bytes,
                   hash) < 0)
        {
            low = middle + 1u;
        }
        else
        {
            high = middle;
        }
    }

    // each that matches
    for (size_t at = low;
         ( (_prefix->found < 2u)  &&
           (at < _pack->count)    &&
           (d_internal_prefix_matches(_prefix,
                                      &_pack->oids[at * _pack->stride])) );
         ++at)
    {
        struct dj_git_oid oid = {0};

        memset(&oid,
               0,
               sizeof(oid));
        memcpy(oid.bytes,
               &_pack->oids[at * _pack->stride],
               hash);
        d_internal_prefix_found(_repo,
                                _prefix,
                                &oid);
    }

    return;
}

/**
 * @brief Every store searched for the prefix, loose and packed, until two names
 *        are found.
 *
 * @param[in,out] _repo    the repository.
 * @param[in,out] _prefix  the prefix; what is found kept.
 * @return true when searched; false when the stores cannot be.
 */
static
bool
d_internal_prefix_search(
    struct dj_git_repo*        _repo,
    struct dj_internal_prefix* _prefix
)
{
    // the stores
    if (!d_internal_stores(_repo))
    {
        return false;
    }

    // each store
    for (size_t store = 0u;
         ( (_prefix->found < 2u)        &&
           (store < _repo->store_count) );
         ++store)
    {
        d_internal_prefix_loose(_repo,
                                _repo->stores[store].path,
                                _prefix);

        // its packs
        if (!d_internal_packs(_repo,
                              &_repo->stores[store]))
        {
            return false;
        }

        // each pack
        for (size_t pack = 0u;
             ( (_prefix->found < 2u) &&
               (pack < _repo->stores[store].pack_count) );
             ++pack)
        {
            d_internal_prefix_pack(_repo,
                                   &_repo->stores[store].packs[pack],
                                   _prefix);
        }
    }

    return true;
}

/**
 * @brief A prefix read from hex digits: whole bytes, and a last half; the rest
 *        of its bytes 0, so a search begins at the first name it could match.
 *
 * @param[in]  _hex     the digits.
 * @param[in]  _length  how many.
 * @param[out] _out     receives the prefix.
 * @return true when read; false for a byte that is not a hex digit.
 */
static
bool
d_internal_prefix_of(
    const char*                _hex,
    size_t                     _length,
    struct dj_internal_prefix* _out
)
{
    memset(_out,
           0,
           sizeof(*_out));
    _out->digits = _length;

    // each digit, in either case
    for (size_t at = 0u; at < _length; ++at)
    {
        const char c     = _hex[at];
        const int  worth = ( (c >= '0') &&
                             (c <= '9') ) ? (c - '0')
                         : ( (c >= 'a') &&
                             (c <= 'f') ) ? (c - 'a' + 10)
                         : ( (c >= 'A') &&
                             (c <= 'F') ) ? (c - 'A' + 10)
                         : -1;

        // a digit that is not one
        if (worth < 0)
        {
            return false;
        }

        _out->bytes.bytes[at / 2u] |= (uint8_t)(((at % 2u) == 0u)
                                                ? (worth << 4)
                                                : worth);
    }

    return true;
}

/*
d_git_repo_prefix_find
  d_internal_prefix_search, which stops once two names are found.
*/
bool
d_git_repo_prefix_find(
    struct dj_git_repo* _repo,
    const char*         _hex,
    size_t              _length,
    struct dj_git_oid*  _out
)
{
    struct dj_internal_prefix prefix = {0};

    // a prefix in hex, searched for
    if ( (!d_internal_prefix_of(_hex,
                                _length,
                                &prefix)) ||
         (!d_internal_prefix_search(_repo,
                                    &prefix)) )
    {
        return false;
    }

    // one name alone
    if (prefix.found != 1u)
    {
        return d_git_repo_fail(_repo,
                               (prefix.found == 0u)
                               ? "no object of that prefix"
                               : "short object ID is ambiguous",
                               NULL);
    }

    *_out = prefix.first;

    return true;
}

/**
 * @brief One file of a multi-pack index: how many objects it names, added to
 *        _objects, and the names of the packs it covers, each ended by its NUL,
 *        added to _names.
 *
 * @param[in,out] _repo     the repository.
 * @param[in]     _path     the file's path.
 * @param[in,out] _objects  the count of objects; added to.
 * @param[in,out] _names    the packs' names; added to.
 * @return true when read; false for a file that is not one, or not of this
 *         repository's hash, which git sets aside as if it were not there.
 */
static
bool
d_internal_midx_layer(
    struct dj_git_repo*   _repo,
    const char*           _path,
    uint64_t*             _objects,
    struct dj_git_buffer* _names
)
{
    size_t         length = 0u;
    uint8_t* const data   = (uint8_t*)d_git_file_read(_path,
                                                      &length);
    const uint8_t* fanout = NULL;
    const uint8_t* names  = NULL;
    size_t         size   = 0u;
    const unsigned hash   = (d_git_repo_hash_size(_repo) == 32u) ? 2u : 1u;

    // the header: its signature, a version git reads, the repository's hash
    if ( (data)               &&
         (length >= 12u)      &&
         (memcmp(data,
                 "MIDX",
                 4u) == 0)    &&
         ( (data[4] == 1u) ||
           (data[4] == 2u) )  &&
         (data[5] == hash) )
    {
        const size_t chunks = data[6];

        // the table of chunks: an id and a place each, then one past the
        // last, whose place ends the chunk before it
        for (size_t at = 0u;
             ( (at < chunks) &&
               ((12u + ((at + 2u) * 12u)) <= length) );
             ++at)
        {
            const uint8_t* const entry = &data[12u + (at * 12u)];
            const uint64_t       place = d_internal_be64(&entry[4]);
            const uint64_t       end   = d_internal_be64(&entry[16]);

            // a chunk within the file
            if ( (place > end) ||
                 (end > length) )
            {
                break;
            }

            // the fanout, whose last count is every object's
            if ( (memcmp(entry,
                         "OIDF",
                         4u) == 0) &&
                 ((end - place) == 1024u) )
            {
                fanout = &data[place];
            }
            else if (memcmp(entry,
                            "PNAM",
                            4u) == 0)
            {
                names = &data[place];
                size  = (size_t)(end - place);
            }
        }
    }

    const bool read = ( (fanout) &&
                        (names) );

    // what it names, and the packs it covers
    if (read)
    {
        *_objects += d_internal_be32(&fanout[255u * 4u]);
        (void)d_git_buffer_add(_names,
                               (const char*)names,
                               size);
        (void)d_git_buffer_add_char(_names,
                                    '\0');
    }

    free(data);

    return read;
}

/**
 * @brief The layers of an incremental multi-pack index, read in the order its
 *        chain names them, oldest first; as git, the layers that read before
 *        the first that does not.
 *
 * @param[in,out] _repo      the repository.
 * @param[in]     _pack_dir  the pack directory.
 * @param[in,out] _objects   the count of objects; added to.
 * @param[in,out] _names     the packs' names; added to.
 * @return true when a layer was read; false for no chain, or no layer read.
 */
static
bool
d_internal_midx_chain(
    struct dj_git_repo*   _repo,
    const char*           _pack_dir,
    uint64_t*             _objects,
    struct dj_git_buffer* _names
)
{
    char* const directory = d_git_path_join(_pack_dir,
                                            "multi-pack-index.d");
    char* const chain     = (directory)
                            ? d_git_path_join(directory,
                                              "multi-pack-index-chain")
                            : NULL;
    size_t      length    = 0u;
    char* const text      = (chain) ? d_git_file_read(chain,
                                                      &length) : NULL;
    size_t      layers    = 0u;

    // each layer's name, a line each
    for (char* line = text;
         ( (line)          &&
           (*line != '\0') );)
    {
        char* const end  = strchr(line,
                                  '\n');
        char* const next = (end) ? (end + 1) : (line + strlen(line));

        // the line alone
        if (end)
        {
            *end = '\0';
        }

        struct dj_git_buffer name = {0};

        memset(&name,
               0,
               sizeof(name));
        (void)d_git_buffer_add_text(&name,
                                    "multi-pack-index-");
        (void)d_git_buffer_add_text(&name,
                                    line);
        (void)d_git_buffer_add_text(&name,
                                    ".midx");

        char* const leaf = d_git_buffer_take(&name);
        char* const path = (leaf) ? d_git_path_join(directory,
                                                    leaf) : NULL;
        const bool  read = ( (path) &&
                             (d_internal_midx_layer(_repo,
                                                    path,
                                                    _objects,
                                                    _names)) );

        free(path);
        free(leaf);

        // the layers before one that does not read
        if (!read)
        {
            break;
        }

        ++layers;
        line = next;
    }

    free(text);
    free(chain);
    free(directory);

    return (layers > 0u);
}

/**
 * @brief A store's multi-pack index, as git loads it: pack/multi-pack-index,
 *        or, without one, the chain in pack/multi-pack-index.d; how many
 *        objects it names, and the packs it covers.
 *
 * @param[in,out] _repo     the repository.
 * @param[in]     _store    the store.
 * @param[in,out] _objects  the count of objects; added to.
 * @param[in,out] _names    the packs' names; added to.
 * @return true when found; false for none, or with core.multiPackIndex false.
 */
static
bool
d_internal_midx(
    struct dj_git_repo*        _repo,
    const struct dj_git_store* _store,
    uint64_t*                  _objects,
    struct dj_git_buffer*      _names
)
{
    bool              set   = false;
    bool              use   = true;
    const char* const value = d_git_repo_config(_repo,
                                                "core.multiPackIndex",
                                                &set);

    // set aside
    if ( (set)                    &&
         (d_git_text_bool(value,
                          &use))  &&
         (!use) )
    {
        return false;
    }

    char* const pack_dir = d_git_path_join(_store->path,
                                           "pack");
    char* const single   = (pack_dir)
                           ? d_git_path_join(pack_dir,
                                             "multi-pack-index")
                           : NULL;
    bool        found    = ( (single) &&
                             (d_internal_midx_layer(_repo,
                                                    single,
                                                    _objects,
                                                    _names)) );

    // the chain, where there is no single file
    if ( (!found) &&
         (pack_dir) )
    {
        found = d_internal_midx_chain(_repo,
                                      pack_dir,
                                      _objects,
                                      _names);
    }

    free(single);
    free(pack_dir);

    return found;
}

/**
 * @brief Whether a pack is among those a multi-pack index covers: its index's
 *        name, pack-<name>.idx, among the index's names.
 *
 * @param[in] _names  the index's packs' names.
 * @param[in] _pack   the pack.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_midx_covers(
    const struct dj_git_buffer* _names,
    const struct dj_git_pack*   _pack
)
{
    const char*       base = _pack->path;

    // the path's last name, after either separator
    for (const char* at = _pack->path; *at != '\0'; ++at)
    {
        if ( (*at == '/') ||
             (*at == '\\') )
        {
            base = at + 1;
        }
    }

    const size_t      whole = strlen(base);
    const size_t      stem  = (whole > 5u) ? (whole - 5u) : 0u;  // no ".pack"

    // each name the index holds
    for (size_t at = 0u; at < _names->length; )
    {
        const char* const name   = &_names->text[at];
        const size_t      length = strlen(name);

        // pack-<name>.idx
        if ( (stem > 0u)            &&
             (length == stem + 4u)  &&
             (memcmp(name,
                     base,
                     stem) == 0)    &&
             (strcmp(&name[stem],
                     ".idx") == 0) )
        {
            return true;
        }

        at += length + 1u;
    }

    return false;
}

/**
 * @brief The length core.abbrev's auto gives, as git's find_unique_abbrev
 *        counts it: half the bits of how many objects the packs hold, rounded
 *        up, but no fewer than 7.
 *
 * @param[in,out] _repo  the repository.
 * @return the length.
 *
 * A store's multi-pack index counts for the packs it covers, each object once,
 * and the packs it does not cover count as they are, as git 2.53 and later
 * count them; git before 2.53 counted a covered pack again once it had opened
 * it.
 */
static
size_t
d_internal_auto_abbrev(
    struct dj_git_repo* _repo
)
{
    uint64_t count = 0u;

    // every pack's objects
    for (size_t store = 0u;
         ( (d_internal_stores(_repo))   &&
           (store < _repo->store_count) );
         ++store)
    {
        // the store's packs
        if (!d_internal_packs(_repo,
                              &_repo->stores[store]))
        {
            break;
        }

        struct dj_git_buffer covered = {0};
        uint64_t             named   = 0u;

        memset(&covered,
               0,
               sizeof(covered));

        const bool midx = d_internal_midx(_repo,
                                          &_repo->stores[store],
                                          &named,
                                          &covered);

        count += (midx) ? named : 0u;

        // each pack's count, but those the index covers
        for (size_t pack = 0u; pack < _repo->stores[store].pack_count; ++pack)
        {
            if ( (!midx) ||
                 (!d_internal_midx_covers(&covered,
                                          &_repo->stores[store].packs[pack])) )
            {
                count += _repo->stores[store].packs[pack].count;
            }
        }

        d_git_buffer_free(&covered);
    }

    unsigned bits = 0u;

    // the highest bit set, from 0
    while ( (count >> (bits + 1u)) != 0u )
    {
        ++bits;
    }

    const size_t length = ((size_t)bits + 2u) / 2u;

    return (length < 7u) ? 7u : length;
}

/**
 * @brief The length to begin abbreviating at: the one asked for, or
 *        core.abbrev's - a number, "auto", or "no" for the whole name.
 *
 * @param[in,out] _repo   the repository.
 * @param[in]     _least  the length asked for; 0 for core.abbrev's.
 * @return the length.
 */
static
size_t
d_internal_least_abbrev(
    struct dj_git_repo* _repo,
    size_t              _least
)
{
    bool              set   = false;
    const char* const value = d_git_repo_config(_repo,
                                                "core.abbrev",
                                                &set);
    int64_t           count = 0;
    const size_t      most  = d_git_repo_hash_size(_repo) * 2u;

    // asked for, or a setting
    if (_least > 0u)
    {
        return (_least > most) ? most : _least;
    }
    else if ( (set)    &&
              (value)  &&
              (strcmp(value,
                      "no") == 0) )
    {
        return most;
    }
    else if ( (set)                     &&
              (value)                   &&
              (d_git_text_int(value,
                              &count))  &&
              (count >= 4) )
    {
        return ((size_t)count > most) ? most : (size_t)count;
    }

    return d_internal_auto_abbrev(_repo);
}

/*
d_git_repo_abbreviate
  Longer, from the least length, until the prefix names this object alone.
*/
bool
d_git_repo_abbreviate(
    struct dj_git_repo*      _repo,
    const struct dj_git_oid* _oid,
    size_t                   _least,
    char*                    _out
)
{
    const size_t most = d_git_repo_hash_size(_repo) * 2u;

    char hex[(2u * D_GIT_OID_MOST) + 1u] = {0};

    d_git_repo_hex(_repo,
                   _oid,
                   hex);

    // longer, until it names this object alone
    for (size_t length = d_internal_least_abbrev(_repo,
                                                 _least);
         length <= most;
         ++length)
    {
        struct dj_internal_prefix prefix = {0};

        // a prefix that names one object, or none yet
        if ( (!d_internal_prefix_of(hex,
                                    length,
                                    &prefix)) ||
             (!d_internal_prefix_search(_repo,
                                        &prefix)) )
        {
            return false;
        }

        // this one alone, or nothing at all of it
        if (prefix.found <= 1u)
        {
            memcpy(_out,
                   hex,
                   length);
            _out[length] = '\0';

            return true;
        }
    }

    memcpy(_out,
           hex,
           most + 1u);

    return true;
}
