/*******************************************************************************
* djinterp [utility]                                          output_packaging.c
*
* Output packaging's names, configuration and sinks, as the C++'s are.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/output/output_packaging.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/output/output_packaging.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // FILE, fwrite, snprintf
#include <string.h>  // memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


// D_INTERNAL_OUTPUT_NUMBER
//   constant: room for an index spelled in full.
#define D_INTERNAL_OUTPUT_NUMBER  32u

// dj_internal_output_codec_suffixes
//   the suffixes, indexed by dj_codec_id: codec_suffix's.
static const char* const dj_internal_output_codec_suffixes[] =
{
    "", ".deflate", ".zz", ".gz", ".bz2", ".xz", ".zst", ".lz4", ".br"
};

/**
 * @brief Appends a C string to a string; nothing for NULL or "".
 *
 * @param[in,out] _out   the string.
 * @param[in]     _text  the C string.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_output_put(
    struct dj_string* _out,
    const char*       _text
)
{
    if ( (_text == NULL) ||
         (_text[0] == '\0') )
    {
        return 1;
    }

    return d_string_append_buffer(_out,
                                  _text,
                                  strlen(_text)) ? 1 : 0;
}

/**
 * @brief The buffer sink's function: the separator after the first result,
 *        then the bytes.
 *
 * @param[in,out] _context  the buffer sink's state.
 * @param[in]     _name     the file name, unused.
 * @param[in]     _bytes    the bytes.
 * @param[in]     _size     how many.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_output_buffer_write(
    void*       _context,
    const char* _name,
    const void* _bytes,
    size_t      _size
)
{
    struct dj_output_buffer_sink* buffer =
        (struct dj_output_buffer_sink*)_context;

    (void)_name;

    if ( ( (buffer->count != 0u) &&
           (!d_internal_output_put(buffer->out,
                                   buffer->separator)) ) ||
         ( (_size != 0u) &&
           (!d_string_append_buffer(buffer->out,
                                    (const char*)_bytes,
                                    _size)) ) )
    {
        return 0;
    }

    ++buffer->count;

    return 1;
}

/**
 * @brief The disk sink's function: the bytes to the file at the name's
 *        path, made or emptied first.
 *
 * @param[in] _context  the disk sink's state.
 * @param[in] _name     the file name.
 * @param[in] _bytes    the bytes.
 * @param[in] _size     how many.
 *
 * @return 1 when the file opened, took every byte and closed, else 0.
 */
static int32_t
d_internal_output_disk_write(
    void*       _context,
    const char* _name,
    const void* _bytes,
    size_t      _size
)
{
    const struct dj_output_disk_sink* disk =
        (const struct dj_output_disk_sink*)_context;
    struct dj_string                  path = { 0u, NULL, 0u };
    FILE*                             file = NULL;
    int32_t                           ok   = 1;

    ok = (disk->path != NULL)
             ? disk->path(disk->context,
                          _name,
                          &path)
             : d_internal_output_put(&path,
                                     _name);

    if (ok)
    {
        file = d_file_open_stream((path.text != NULL) ? path.text : "",
                                  "wb");
        ok   = (file != NULL) ? 1 : 0;
    }

    if ( (ok) &&
         (_size != 0u) )
    {
        ok = (fwrite(_bytes,
                     1u,
                     _size,
                     file) == _size) ? 1 : 0;
    }

    if ( (file != NULL) &&
         (d_file_close_stream(file) != 0) )
    {
        ok = 0;
    }

    d_string_free_contents(&path);

    return ok;
}

/*
d_output_codec_suffix
  codec_suffix.
*/
const char*
d_output_codec_suffix(
    enum dj_codec_id _codec
)
{
    const int index = (int)_codec;

    if ( (index < 0) ||
         ((size_t)index >= (sizeof(dj_internal_output_codec_suffixes) /
                            sizeof(dj_internal_output_codec_suffixes[0]))) )
    {
        return "";
    }

    return dj_internal_output_codec_suffixes[index];
}

/*
d_output_default_name
  default_base_name.
*/
int32_t
d_output_default_name(
    const char*       _name,
    const char*       _ext,
    size_t            _index,
    size_t            _total,
    struct dj_string* _out
)
{
    if (_out == NULL)
    {
        return 0;
    }

    if (!d_internal_output_put(_out,
                               _name))
    {
        return 0;
    }

    if (_total > 1u)
    {
        char number[D_INTERNAL_OUTPUT_NUMBER];  // filled before it is read

        (void)snprintf(number,
                       sizeof(number),
                       "_%zu",
                       _index);

        if (!d_internal_output_put(_out,
                                   number))
        {
            return 0;
        }
    }

    return d_internal_output_put(_out,
                                 _ext);
}

/*
d_output_config_init
  output_config's constructor.
*/
struct dj_output_config
d_output_config_init(void)
{
    struct dj_output_config config;  // filled before it is read

    memset(&config,
           0,
           sizeof(config));
    config.pack   = (int32_t)D_INTERNAL_OUTPUT_PACK;
    config.codec  = (enum dj_codec_id)D_INTERNAL_OUTPUT_CODEC;
    config.format = (enum dj_format_id)D_INTERNAL_OUTPUT_FORMAT;
    d_compress_options_init(&config.compress_options);
    d_archive_options_init(&config.archive_options);
    config.naming         = NULL;
    config.naming_context = NULL;
    config.archive_name   = "archive";

    return config;
}

/*
d_output_name
  resolve_name: the configuration's naming, or the default.
*/
int32_t
d_output_name(
    const struct dj_output_config* _config,
    const char*                    _name,
    const char*                    _ext,
    size_t                         _index,
    size_t                         _total,
    struct dj_string*              _out
)
{
    if (_config->naming == NULL)
    {
        return d_output_default_name(_name,
                                     _ext,
                                     _index,
                                     _total,
                                     _out);
    }

    return _config->naming(_config->naming_context,
                           (_name != NULL) ? _name : "",
                           (_ext != NULL) ? _ext : "",
                           _index,
                           _total,
                           _out);
}

/*
d_output_sink_write
  output_sink::write_item.
*/
int32_t
d_output_sink_write(
    const struct dj_output_sink* _sink,
    const char*                  _name,
    const void*                  _bytes,
    size_t                       _size
)
{
    if ( (_sink == NULL) ||
         (_sink->write_item == NULL) )
    {
        return 0;
    }

    return _sink->write_item(_sink->context,
                             (_name != NULL) ? _name : "",
                             _bytes,
                             _size) ? 1 : 0;
}

/*
d_output_buffer_sink
  buffer_output_sink's constructor.
*/
struct dj_output_sink
d_output_buffer_sink(
    struct dj_output_buffer_sink* _buffer,
    struct dj_string*             _out,
    const char*                   _separator
)
{
    struct dj_output_sink sink;  // filled before it is read

    _buffer->out       = _out;
    _buffer->separator = _separator;
    _buffer->count     = 0u;
    sink.write_item    = d_internal_output_buffer_write;
    sink.context       = _buffer;

    return sink;
}

/*
d_output_disk_sink
  disk_output_sink's constructor.
*/
struct dj_output_sink
d_output_disk_sink(
    struct dj_output_disk_sink* _disk,
    dj_output_path_fn           _path,
    void*                       _context
)
{
    struct dj_output_sink sink;  // filled before it is read

    _disk->path     = _path;
    _disk->context  = _context;
    sink.write_item = d_internal_output_disk_write;
    sink.context    = _disk;

    return sink;
}
