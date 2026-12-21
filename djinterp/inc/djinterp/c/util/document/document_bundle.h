/*******************************************************************************
* djinterp [utility]                                           document_bundle.h
*
* The documents a run made, collected under their names, and written through
* output packaging to a sink: each as it is, each compressed, or all in one
* container.
*   This is the C++ DDocumentBundle and its write (cpp/util/document/
* document_bundle.hpp) in C, and a suite holds the two to the same names and
* bytes at the sink in every mode.
*   A DOCUMENT IS PRODUCED WHEN IT IS WRITTEN. An item holds a logical name,
* an extension and a producer, which appends the document's bytes to a
* string when the write asks for them, once; a document never written is
* never made. A producer that fails ends the write.
*   THE WRITE. With no packing or with compression, each document is named
* by the configuration, compressed with its codec when it says, the codec's
* suffix then added to the name, and handed to the sink alone. In a
* container, each document is an entry named by the configuration, and the
* sink is handed one thing: the container's name with its extension, and its
* bytes. The compression and archive kernels do the work, as they do for the
* C++. The write stops at the first document the kernels or the sink refuse.
* A bundle with nothing in it writes nothing, and succeeds.
*   NOTHING IN IT NAMES A FORMAT, a report or a test: a caller adds items,
* and a destination is a sink.
*
* HOW TO USE
* ----------
*   Start a struct dj_doc_bundle with d_doc_bundle_init; add documents with
* d_doc_bundle_add, each a name, an extension and a dj_doc_producer_fn; write
* with d_doc_bundle_write to a sink, d_doc_bundle_write_to_disk or
* d_doc_bundle_write_to_buffer, under a configuration from
* d_output_config_init; end with d_doc_bundle_free.
*
* OPTIONS
* -------
*   The output configuration of each write.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Output packaging's knobs set a new
* configuration's defaults.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_bundle.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_doc_producer_fn
    2.  dj_doc_bundle_item
    3.  dj_doc_bundle
2.  THE BUNDLE
    ----------
    1.  d_doc_bundle_init
    2.  d_doc_bundle_free
    3.  d_doc_bundle_add
    4.  d_doc_bundle_count
3.  WRITING
    -------
    1.  d_doc_bundle_write
    2.  d_doc_bundle_write_to_disk
    3.  d_doc_bundle_write_to_buffer
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_BUNDLE_H
#define DJINTERP_C_UTIL_DOCUMENT_BUNDLE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"              // framework root
#include "../../dstring.h"               // dj_string
#include "../output/output_packaging.h"  // dj_output_config, dj_output_sink
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    dj_doc_producer_fn
//------------------------------------------------------------------------------
// dj_doc_producer_fn
//   type: DBundleItem's producer: appends a document's bytes to the string;
// 1, or 0 when it failed.
typedef int32_t (*dj_doc_producer_fn)(void*             _context,
                                      struct dj_string* _out);

// 1.2    dj_doc_bundle_item
//------------------------------------------------------------------------------
// dj_doc_bundle_item
//   struct: DBundleItem: a document's logical name and extension, owned, and
// its producer with what it is given.
struct dj_doc_bundle_item
{
    char*              name;
    char*              ext;
    dj_doc_producer_fn produce;
    void*              context;
};

// 1.3    dj_doc_bundle
//------------------------------------------------------------------------------
// dj_doc_bundle
//   struct: DDocumentBundle: the items, in the order they were added. Its
// members are its own.
struct dj_doc_bundle
{
    struct dj_doc_bundle_item* items;
    size_t                     count;
    size_t                     capacity;
};


//==============================================================================
// 2.  THE BUNDLE
//==============================================================================

// 2.1    d_doc_bundle_init
//------------------------------------------------------------------------------
/**
 * @brief Starts a bundle, empty; it cannot fail.
 *
 * @param[out] _bundle  the bundle.
 */
void
d_doc_bundle_init(
    struct dj_doc_bundle* _bundle
);

// 2.2    d_doc_bundle_free
//------------------------------------------------------------------------------
/**
 * @brief Releases a bundle's items; their producers are not called; it
 *        cannot fail.
 *
 * @param[in,out] _bundle  the bundle, or NULL.
 */
void
d_doc_bundle_free(
    struct dj_doc_bundle* _bundle
);

// 2.3    d_doc_bundle_add
//------------------------------------------------------------------------------
/**
 * @brief Appends a document, its name and extension copied.
 *
 * @param[in,out] _bundle   the bundle.
 * @param[in]     _name     its logical name, such as "report"; NULL is "".
 * @param[in]     _ext      its extension, such as ".pdf"; NULL is "".
 * @param[in]     _produce  its producer.
 * @param[in]     _context  what the producer is given.
 *
 * @return 1, or 0 when `_bundle` or `_produce` is NULL or memory could not
 *         be had.
 */
int32_t
d_doc_bundle_add(
    struct dj_doc_bundle* _bundle,
    const char*           _name,
    const char*           _ext,
    dj_doc_producer_fn    _produce,
    void*                 _context
);

// 2.4    d_doc_bundle_count
//------------------------------------------------------------------------------
/**
 * @brief Gives how many documents a bundle holds; it cannot fail.
 *
 * @param[in] _bundle  the bundle.
 *
 * @return the count.
 */
size_t
d_doc_bundle_count(
    const struct dj_doc_bundle* _bundle
);


//==============================================================================
// 3.  WRITING
//==============================================================================

// 3.1    d_doc_bundle_write
//------------------------------------------------------------------------------
/**
 * @brief Produces each document, packs the set as the configuration says,
 *        and hands each result to the sink, as the header describes.
 *
 * @param[in] _bundle  the bundle.
 * @param[in] _config  the configuration, or NULL for d_output_config_init's.
 * @param[in] _sink    the sink.
 *
 * @return 1 when every document was made, packed and taken; 0 at the first
 *         that was not, or when `_bundle` or `_sink` is NULL.
 */
int32_t
d_doc_bundle_write(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    const struct dj_output_sink*   _sink
);

// 3.2    d_doc_bundle_write_to_disk
//------------------------------------------------------------------------------
/**
 * @brief d_doc_bundle_write to files: a disk sink over the path function.
 *
 * @param[in] _bundle   the bundle.
 * @param[in] _config   the configuration, or NULL.
 * @param[in] _path     turns a file name into its path, or NULL for the
 *                      name itself.
 * @param[in] _context  what the path function is given.
 *
 * @return as d_doc_bundle_write.
 */
int32_t
d_doc_bundle_write_to_disk(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    dj_output_path_fn              _path,
    void*                          _context
);

// 3.3    d_doc_bundle_write_to_buffer
//------------------------------------------------------------------------------
/**
 * @brief d_doc_bundle_write to one string: a buffer sink, with a separator
 *        between documents written alone.
 *
 * @param[in]     _bundle     the bundle.
 * @param[in]     _config     the configuration, or NULL.
 * @param[in,out] _out        the string.
 * @param[in]     _separator  what goes between results, or NULL.
 *
 * @return as d_doc_bundle_write.
 */
int32_t
d_doc_bundle_write_to_buffer(
    const struct dj_doc_bundle*    _bundle,
    const struct dj_output_config* _config,
    struct dj_string*              _out,
    const char*                    _separator
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_BUNDLE_H
