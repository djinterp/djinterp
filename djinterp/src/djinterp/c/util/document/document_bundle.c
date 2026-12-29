/*******************************************************************************
* djinterp [utility]                                           document_bundle.c
*
* The bundle and its write, as the C++'s: each document named before it is
* made, made once, then packed and handed on.
*   The kernels are driven as the C++'s adapters drive them: compression
* through d_compress_to_sink, a container staged by d_archive_stage_size and
* written by d_archive_create_staged_to_sink, each into a string, so the
* bytes are the same.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_bundle.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_bundle.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // calloc, malloc, realloc, free
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: KERNELS
//==============================================================================

/**
 * @brief A pack sink's write that appends to a string.
 *
 * @param[in,out] _context  the string.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 *
 * @return how many were taken: all, or none when memory could not be had.
 */
static size_t
d_internal_doc_bundle_take(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    if (_size == 0u)
    {
        return 0u;
    }

    return d_string_append_buffer((struct dj_string*)_context,
                                  (const char*)_data,
                                  _size) ? _size : 0u;
}

/**
 * @brief A pack sink over a string.
 *
 * @param[in,out] _out  the string.
 *
 * @return the sink.
 */
static struct dj_pack_sink
d_internal_doc_bundle_sink(
    struct dj_string* _out
)
{
    struct dj_pack_sink sink;  // filled before it is read

    sink.write   = d_internal_doc_bundle_take;
    sink.context = _out;

    return sink;
}

/**
 * @brief Compresses bytes into a string with a codec, as the C++'s
 *        compress_buffer does.
 *
 * @param[in]  _config  the configuration: its codec and options.
 * @param[in]  _in      the bytes.
 * @param[out] _out     the string, empty.
 *
 * @return 1, or 0 when the kernel refused.
 */
static int32_t
d_internal_doc_bundle_compress(
    const struct dj_output_config* _config,
    const struct dj_string*        _in,
    struct dj_string*              _out
)
{
    return (d_compress_to_sink(_config->codec,
                               _in->text,
                               _in->size,
                               &_config->compress_options,
                               d_internal_doc_bundle_sink(_out),
                               NULL) == D_PACK_STATUS_OK) ? 1 : 0;
}

/**
 * @brief Builds a container of entries into a string, as the C++'s
 *        archive_create does: staged, then written.
 *
 * @param[in]  _config   the configuration: its container and options.
 * @param[in]  _entries  the entries; NULL only when there are none.
 * @param[in]  _count    how many.
 * @param[out] _out      the string, empty.
 *
 * @return 1, or 0 when the kernel refused or memory could not be had.
 */
static int32_t
d_internal_doc_bundle_archive(
    const struct dj_output_config* _config,
    const struct dj_archive_entry* _entries,
    size_t                         _count,
    struct dj_string*              _out
)
{
    void*   stage = NULL;
    size_t  need  = 0u;
    int32_t ok    = 0;

    if (d_archive_stage_size(_config->format,
                             _entries,
                             _count,
                             &_config->archive_options,
                             &need) != D_PACK_STATUS_OK)
    {
        return 0;
    }

    if (need != 0u)
    {
        stage = malloc(need);

        if (stage == NULL)
        {
            return 0;
        }
    }

    ok = (d_archive_create_staged_to_sink(_config->format,
                                          _entries,
                                          _count,
                                          &_config->archive_options,
                                          stage,
                                          need,
                                          d_internal_doc_bundle_sink(_out),
                                          NULL) == D_PACK_STATUS_OK) ? 1 : 0;
    free(stage);

    return ok;
}

/**
 * @brief Copies a string, "" for NULL.
 *
 * @param[in] _text  the string, or NULL.
 *
 * @return the copy, or NULL when memory could not be had.
 */
static char*
d_internal_doc_bundle_copy(
    const char* _text
)
{
    const char*  text   = (_text != NULL) ? _text : "";
    const size_t length = strlen(text);
    char*        copy   = (char*)malloc(length + 1u);

    if (copy != NULL)
    {
        memcpy(copy,
               text,
               length + 1u);
    }

    return copy;
}

/**
 * @brief Appends a C string to a string; nothing for "".
 *
 * @param[in,out] _out   the string.
 * @param[in]     _text  the C string.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_bundle_put(
    struct dj_string* _out,
    const char*       _text
)
{
    if (_text[0] == '\0')
    {
        return 1;
    }

    return d_string_append_buffer(_out,
                                  _text,
                                  strlen(_text)) ? 1 : 0;
}


//==============================================================================
// 2.  INTERNAL: THE MODES
//==============================================================================

/**
 * @brief Writes each document alone: named, made, compressed when the
 *        configuration says with its codec's suffix added, handed on.
 *
 * @param[in] _bundle  the bundle, not empty.
 * @param[in] _config  the configuration.
 * @param[in] _sink    the sink.
 *
 * @return 1, or 0 at the first document not made, packed or taken.
 */
static int32_t
d_internal_doc_bundle_alone(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    const struct dj_output_sink*   _sink
)
{
    const struct dj_doc_bundle_item* item   = NULL;
    struct dj_string                 name   = { 0u, NULL, 0u };
    struct dj_string                 bytes  = { 0u, NULL, 0u };
    struct dj_string                 packed = { 0u, NULL, 0u };
    struct dj_string*                result = &bytes;
    size_t                           i      = 0u;
    int32_t                          ok     = 1;

    for (i = 0u; i < _bundle->count; ++i)
    {
        item = &_bundle->items[i];
        d_string_clear(&name);
        d_string_clear(&bytes);
        d_string_clear(&packed);
        result = &bytes;
        ok     = ( (d_output_name(_config,
                                  item->name,
                                  item->ext,
                                  i,
                                  _bundle->count,
                                  &name)) &&
                   (item->produce(item->context,
                                  &bytes)) ) ? 1 : 0;

        if ( (ok) &&
             (_config->pack == (int32_t)D_PACK_MODE_COMPRESS) )
        {
            ok     = ( (d_internal_doc_bundle_compress(_config,
                                                       &bytes,
                                                       &packed)) &&
                       (d_internal_doc_bundle_put(
                           &name,
                           d_output_codec_suffix(_config->codec))) ) ? 1 : 0;
            result = &packed;
        }

        if ( (!ok) ||
             (!d_output_sink_write(_sink,
                                   (name.text != NULL) ? name.text : "",
                                   result->text,
                                   result->size)) )
        {
            ok = 0;

            break;
        }
    }

    d_string_free_contents(&name);
    d_string_free_contents(&bytes);
    d_string_free_contents(&packed);

    return ok;
}

/**
 * @brief Names and makes each document as an entry, as the C++'s entry
 *        lowers: empty spans NULL, not a directory, no mode, no time.
 *
 * @param[in]  _bundle   the bundle.
 * @param[in]  _config   the configuration.
 * @param[out] _names    a string per document, empty.
 * @param[out] _bodies   a string per document, empty.
 * @param[out] _entries  an entry per document.
 *
 * @return 1, or 0 at the first document not named or made.
 */
static int32_t
d_internal_doc_bundle_entries(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    struct dj_string*              _names,
    struct dj_string*              _bodies,
    struct dj_archive_entry*       _entries
)
{
    const struct dj_doc_bundle_item* item = NULL;
    size_t                           i    = 0u;

    for (i = 0u; i < _bundle->count; ++i)
    {
        item = &_bundle->items[i];

        if ( (!d_output_name(_config,
                             item->name,
                             item->ext,
                             i,
                             _bundle->count,
                             &_names[i])) ||
             (!item->produce(item->context,
                             &_bodies[i])) )
        {
            return 0;
        }

        _entries[i].name.data    = (_names[i].size != 0u) ? _names[i].text
                                                          : NULL;
        _entries[i].name.length  = _names[i].size;
        _entries[i].data.data    = (_bodies[i].size != 0u) ? _bodies[i].text
                                                           : NULL;
        _entries[i].data.size    = _bodies[i].size;
        _entries[i].is_directory = 0;
        _entries[i].mode         = 0u;
        _entries[i].mtime        = 0;
    }

    return 1;
}

/**
 * @brief Writes every document into one container: each named and made as
 *        an entry, the container built, then handed on under its name and
 *        its format's extension.
 *
 * @param[in] _bundle  the bundle, not empty.
 * @param[in] _config  the configuration.
 * @param[in] _sink    the sink.
 *
 * @return 1, or 0 when a document was not made, the container not built,
 *         or the sink did not take it.
 */
static int32_t
d_internal_doc_bundle_container(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    const struct dj_output_sink*   _sink
)
{
    const size_t             n       = _bundle->count;
    struct dj_string*        names   = NULL;
    struct dj_string*        bodies  = NULL;
    struct dj_archive_entry* entries = NULL;
    struct dj_string         blob    = { 0u, NULL, 0u };
    struct dj_string         name    = { 0u, NULL, 0u };
    size_t                   i       = 0u;
    int32_t                  ok      = 0;

    names   = (struct dj_string*)calloc(n,
                                        sizeof(*names));
    bodies  = (struct dj_string*)calloc(n,
                                        sizeof(*bodies));
    entries = (struct dj_archive_entry*)calloc(n,
                                               sizeof(*entries));
    ok      = ( (names != NULL)                                    &&
                (bodies != NULL)                                   &&
                (entries != NULL)                                  &&
                (d_internal_doc_bundle_entries(_bundle,
                                               _config,
                                               names,
                                               bodies,
                                               entries))           &&
                (d_internal_doc_bundle_archive(_config,
                                               entries,
                                               n,
                                               &blob))             &&
                (d_internal_doc_bundle_put(
                    &name,
                    (_config->archive_name != NULL) ? _config->archive_name
                                                    : "archive"))  &&
                (d_internal_doc_bundle_put(
                    &name,
                    d_format_suffix(_config->format)))             &&
                (d_output_sink_write(_sink,
                                     (name.text != NULL) ? name.text : "",
                                     blob.text,
                                     blob.size)) ) ? 1 : 0;

    for (i = 0u; i < n; ++i)
    {
        if (names != NULL)
        {
            d_string_free_contents(&names[i]);
        }

        if (bodies != NULL)
        {
            d_string_free_contents(&bodies[i]);
        }
    }

    free(names);
    free(bodies);
    free(entries);
    d_string_free_contents(&blob);
    d_string_free_contents(&name);

    return ok;
}


//==============================================================================
// 3.  THE BUNDLE
//==============================================================================

/*
d_doc_bundle_init
  No items.
*/
void
d_doc_bundle_init(
    struct dj_doc_bundle* _bundle
)
{
    memset(_bundle,
           0,
           sizeof(*_bundle));

    return;
}

/*
d_doc_bundle_free
  The names and extensions, then the items.
*/
void
d_doc_bundle_free(
    struct dj_doc_bundle* _bundle
)
{
    size_t i = 0u;

    if (_bundle == NULL)
    {
        return;
    }

    for (i = 0u; i < _bundle->count; ++i)
    {
        free(_bundle->items[i].name);
        free(_bundle->items[i].ext);
    }

    free(_bundle->items);
    memset(_bundle,
           0,
           sizeof(*_bundle));

    return;
}

/*
d_doc_bundle_add
  DDocumentBundle::add.
*/
int32_t
d_doc_bundle_add(
    struct dj_doc_bundle* _bundle,
    const char*           _name,
    const char*           _ext,
    dj_doc_producer_fn    _produce,
    void*                 _context
)
{
    struct dj_doc_bundle_item* grown    = NULL;
    struct dj_doc_bundle_item  item;  // filled before it is read
    size_t                     capacity = 0u;

    if ( (_bundle == NULL) ||
         (_produce == NULL) )
    {
        return 0;
    }

    if (_bundle->count == _bundle->capacity)
    {
        capacity = (_bundle->capacity == 0u) ? 8u : (_bundle->capacity * 2u);
        grown    = (struct dj_doc_bundle_item*)realloc(
            _bundle->items,
            capacity * sizeof(*grown));

        if (grown == NULL)
        {
            return 0;
        }

        _bundle->items    = grown;
        _bundle->capacity = capacity;
    }

    item.name    = d_internal_doc_bundle_copy(_name);
    item.ext     = d_internal_doc_bundle_copy(_ext);
    item.produce = _produce;
    item.context = _context;

    if ( (item.name == NULL) ||
         (item.ext == NULL) )
    {
        free(item.name);
        free(item.ext);

        return 0;
    }

    _bundle->items[_bundle->count] = item;
    ++_bundle->count;

    return 1;
}

/*
d_doc_bundle_count
  DDocumentBundle::size.
*/
size_t
d_doc_bundle_count(
    const struct dj_doc_bundle* _bundle
)
{
    return _bundle->count;
}


//==============================================================================
// 4.  WRITING
//==============================================================================

/*
d_doc_bundle_write
  write: nothing for nothing; a container, or each alone.
*/
int32_t
d_doc_bundle_write(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    const struct dj_output_sink*   _sink
)
{
    const struct dj_output_config defaults = d_output_config_init();
    const struct dj_output_config* config  = (_config != NULL) ? _config
                                                               : &defaults;

    if ( (_bundle == NULL) ||
         (_sink == NULL) )
    {
        return 0;
    }

    if (_bundle->count == 0u)
    {
        return 1;
    }

    if (config->pack == (int32_t)D_PACK_MODE_ARCHIVE)
    {
        return d_internal_doc_bundle_container(_bundle,
                                               config,
                                               _sink);
    }

    return d_internal_doc_bundle_alone(_bundle,
                                       config,
                                       _sink);
}

/*
d_doc_bundle_write_to_disk
  write_to_disk.
*/
int32_t
d_doc_bundle_write_to_disk(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    dj_output_path_fn              _path,
    void*                          _context
)
{
    struct dj_output_disk_sink  disk;  // filled before it is read
    const struct dj_output_sink sink = d_output_disk_sink(&disk,
                                                          _path,
                                                          _context);

    return d_doc_bundle_write(_bundle,
                              _config,
                              &sink);
}

/*
d_doc_bundle_write_to_buffer
  write_to_buffer.
*/
int32_t
d_doc_bundle_write_to_buffer(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    struct dj_string*              _out,
    const char*                    _separator
)
{
    struct dj_output_buffer_sink buffer;  // filled before it is read
    const struct dj_output_sink  sink = d_output_buffer_sink(&buffer,
                                                             _out,
                                                             _separator);

    return d_doc_bundle_write(_bundle,
                              _config,
                              &sink);
}
