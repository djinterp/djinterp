/*******************************************************************************
* djinterp [utility]                                          output_packaging.h
*
* How documents leave a run: each as it is, each compressed, or all as the
* entries of one container; what each is named; and the sink that takes each
* named result.
*   This is the C++ output_packaging (cpp/util/output/output_packaging.hpp)
* in C: the pack modes, the suffix a codec adds to a compressed document's
* name, the default naming, the configuration whose defaults are
* cfg_output_packaging.h's knobs, and the two sinks, to disk and to a
* buffer. What drives a set of documents through them is the document
* bundle's (c/util/document/document_bundle.h).
*   A CODEC'S SUFFIX here is the output's own: ".deflate" for raw deflate,
* which the compression kernel's d_codec_suffix leaves without one. A
* container's extension is the kernel's, d_format_suffix.
*   NAMES. Alone in its set, a document is its name and extension; one of
* several is its name, "_", its index from 0, then its extension, so that
* none overwrites another. A configuration's naming function, when it has
* one, decides instead.
*
* HOW TO USE
* ----------
*   Take a configuration from d_output_config_init and change what should
* differ: the pack mode, the codec, the container, their options, the naming
* function, the container's name. Make a sink: d_output_disk_sink over a
* function that turns a name into a path, d_output_buffer_sink over a string,
* or a struct dj_output_sink of the caller's.
*
* OPTIONS
* -------
*   struct dj_output_config: the pack mode, the codec and its options, the
* container and its options, the naming function, and the container's name.
*
* CONFIGURATION
* -------------
*   D_CFG_OUTPUT_PACK, D_CFG_OUTPUT_CODEC and D_CFG_OUTPUT_FORMAT, in
* config/c/util/output/cfg_output_packaging.h: what a new configuration
* holds.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/output/output_packaging.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMING
    ------
    1.  dj_pack_mode
    2.  d_output_codec_suffix
    3.  d_output_default_name
    4.  dj_output_naming_fn
2.  CONFIGURATION
    -------------
    1.  dj_output_config
    2.  d_output_config_init
    3.  d_output_name
3.  SINKS
    -----
    1.  dj_output_sink
    2.  d_output_sink_write
    3.  dj_output_buffer_sink
    4.  d_output_buffer_sink
    5.  dj_output_path_fn
    6.  dj_output_disk_sink
    7.  d_output_disk_sink
*/

#ifndef DJINTERP_C_UTIL_OUTPUT_PACKAGING_H
#define DJINTERP_C_UTIL_OUTPUT_PACKAGING_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"               // framework root
#include "../../dstring.h"                // dj_string
#include "../../../config/c/util/output/cfg_output_packaging.h"  // D_INTERNAL_OUTPUT_*
#include "../archive/archive_common.h"    // dj_format_id, dj_archive_options
#include "../compress/compress_common.h"  // dj_codec_id, dj_compress_options
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  NAMING
//==============================================================================

// 1.1    dj_pack_mode
//------------------------------------------------------------------------------
// dj_pack_mode
//   enum: what a document becomes on its way to the sink. Values are
// pack_mode's, and D_CFG_OUTPUT_PACK's.
enum dj_pack_mode
{
    D_PACK_MODE_NONE     = 0,
    D_PACK_MODE_COMPRESS = 1,
    D_PACK_MODE_ARCHIVE  = 2
};

// 1.2    d_output_codec_suffix
//------------------------------------------------------------------------------
/**
 * @brief Gives the suffix a codec adds to a compressed document's name, as
 *        codec_suffix does; it cannot fail.
 *
 * @param[in] _codec  the codec.
 *
 * @return ".deflate", ".zz", ".gz", ".bz2", ".xz", ".zst", ".lz4" or ".br";
 *         "" for store and a value no codec has. The string is static.
 */
const char*
d_output_codec_suffix(
    enum dj_codec_id _codec
);

// 1.3    d_output_default_name
//------------------------------------------------------------------------------
/**
 * @brief Appends a document's default name to a string, as
 *        default_base_name does: the name and extension when it is alone,
 *        else the name, "_", its index and the extension.
 *
 * @param[in]     _name   the document's logical name; NULL is empty.
 * @param[in]     _ext    its extension, its dot included; NULL is empty.
 * @param[in]     _index  its place in the set, from 0.
 * @param[in]     _total  how many the set holds.
 * @param[in,out] _out    the string.
 *
 * @return 1, or 0 when `_out` is NULL or memory could not be had.
 */
int32_t
d_output_default_name(
    const char*       _name,
    const char*       _ext,
    size_t            _index,
    size_t            _total,
    struct dj_string* _out
);

// 1.4    dj_output_naming_fn
//------------------------------------------------------------------------------
// dj_output_naming_fn
//   type: output_config's naming function: appends a document's file name,
// from its logical name, extension, index and the set's size, to the string;
// 1, or 0 when it failed.
typedef int32_t (*dj_output_naming_fn)(void*             _context,
                                       const char*       _name,
                                       const char*       _ext,
                                       size_t            _index,
                                       size_t            _total,
                                       struct dj_string* _out);


//==============================================================================
// 2.  CONFIGURATION
//==============================================================================

// 2.1    dj_output_config
//------------------------------------------------------------------------------
// dj_output_config
//   struct: output_config: the pack mode; the codec compress mode uses and
// its options; the container archive mode uses and its options; the naming
// function and what it is given, NULL for the default naming; and the
// container's name, before its extension, NULL for "archive".
struct dj_output_config
{
    int32_t                    pack;
    enum dj_codec_id           codec;
    enum dj_format_id          format;
    struct dj_compress_options compress_options;
    struct dj_archive_options  archive_options;
    dj_output_naming_fn        naming;
    void*                      naming_context;
    const char*                archive_name;
};

// 2.2    d_output_config_init
//------------------------------------------------------------------------------
/**
 * @brief Gives a configuration with the knobs' defaults: their pack mode,
 *        codec and container, each kernel's default options, the default
 *        naming, and "archive"; it cannot fail.
 *
 * @return the configuration.
 */
struct dj_output_config
d_output_config_init(void);

// 2.3    d_output_name
//------------------------------------------------------------------------------
/**
 * @brief Appends a document's file name under a configuration: its naming
 *        function's, or the default.
 *
 * @param[in]     _config  the configuration.
 * @param[in]     _name    the document's logical name; NULL is empty.
 * @param[in]     _ext     its extension; NULL is empty.
 * @param[in]     _index   its place in the set, from 0.
 * @param[in]     _total   how many the set holds.
 * @param[in,out] _out     the string.
 *
 * @return 1, or 0 when memory could not be had or the naming failed.
 */
int32_t
d_output_name(
    const struct dj_output_config* _config,
    const char*                    _name,
    const char*                    _ext,
    size_t                         _index,
    size_t                         _total,
    struct dj_string*              _out
);


//==============================================================================
// 3.  SINKS
//==============================================================================

// 3.1    dj_output_sink
//------------------------------------------------------------------------------
// dj_output_sink
//   struct: output_sink: what takes each named result, a file name and its
// bytes, 1 when it took them, and what it is given.
struct dj_output_sink
{
    int32_t (*write_item)(void*       _context,
                          const char* _name,
                          const void* _bytes,
                          size_t      _size);
    void*   context;
};

// 3.2    d_output_sink_write
//------------------------------------------------------------------------------
/**
 * @brief Hands a named result to a sink.
 *
 * @param[in] _sink   the sink.
 * @param[in] _name   the file name.
 * @param[in] _bytes  the bytes; NULL only when there are none.
 * @param[in] _size   how many.
 *
 * @return 1 when the sink took them, 0 when it did not or has no function.
 */
int32_t
d_output_sink_write(
    const struct dj_output_sink* _sink,
    const char*                  _name,
    const void*                  _bytes,
    size_t                       _size
);

// 3.3    dj_output_buffer_sink
//------------------------------------------------------------------------------
// dj_output_buffer_sink
//   struct: buffer_output_sink's state: the string every result is appended
// to, the separator put between results, NULL for none, and how many it has
// taken. The string and separator are borrowed.
struct dj_output_buffer_sink
{
    struct dj_string* out;
    const char*       separator;
    size_t            count;
};

// 3.4    d_output_buffer_sink
//------------------------------------------------------------------------------
/**
 * @brief Sets up a buffer sink, none taken, and gives the sink over it; it
 *        cannot fail. The buffer sink must outlive the sink.
 *
 * @param[out] _buffer     the buffer sink's state.
 * @param[in]  _out        the string to append to.
 * @param[in]  _separator  what goes between results, or NULL.
 *
 * @return the sink.
 */
struct dj_output_sink
d_output_buffer_sink(
    struct dj_output_buffer_sink* _buffer,
    struct dj_string*             _out,
    const char*                   _separator
);

// 3.5    dj_output_path_fn
//------------------------------------------------------------------------------
// dj_output_path_fn
//   type: disk_output_sink's path function: appends the path a file name is
// written to; 1, or 0 when it failed.
typedef int32_t (*dj_output_path_fn)(void*             _context,
                                     const char*       _name,
                                     struct dj_string* _path);

// 3.6    dj_output_disk_sink
//------------------------------------------------------------------------------
// dj_output_disk_sink
//   struct: disk_output_sink's state: the path function, NULL to write each
// file under its own name, and what it is given.
struct dj_output_disk_sink
{
    dj_output_path_fn path;
    void*             context;
};

// 3.7    d_output_disk_sink
//------------------------------------------------------------------------------
/**
 * @brief Sets up a disk sink and gives the sink over it; it cannot fail.
 *        Each result is written to its path in binary, the file made or
 *        emptied first. The disk sink must outlive the sink.
 *
 * @param[out] _disk     the disk sink's state.
 * @param[in]  _path     the path function, or NULL.
 * @param[in]  _context  what it is given.
 *
 * @return the sink.
 */
struct dj_output_sink
d_output_disk_sink(
    struct dj_output_disk_sink* _disk,
    dj_output_path_fn           _path,
    void*                       _context
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_OUTPUT_PACKAGING_H
