/*******************************************************************************
* djinterp [utility]                                         document_bundle.hpp
*
* The assembly half of the document-output stack: a bundle collects the
* documents a run produced - each a (logical name, extension, deferred
* producer) - and write() drives them through the output_packaging vocabulary to
* a sink. Content production (state -> byte_blob, in DBindingEnv / the format
* skeletons / test_document) and assembly (bytes -> files / archive, here) are
* the two composing halves of the pipeline:
*
*     DTest state
*        -> [ DBindingEnv + format skeleton ]   one byte_blob per document
*        -> [ DDocumentBundle: collate + name ]  this layer
*        -> [ output_packaging: none|compress|archive ]
*        -> sink (disk or in-memory buffer)
*
*   Deferred producers. A bundle item holds a producer_type
* (std::function<byte_blob()>), not a rendered buffer. Rendering is deferred to
* write() time, so a producer may close over a stack-built template /
* DBindingEnv that has gone out of scope by the time the bytes are wanted, and
* an item that is never written is never rendered. The carrier is std::function
* for parity with the rest of the stack (DBindingEnv's projection_type,
* section's count_fn / refocus_fn are all std::function); producer.hpp's
* pull-based stream type is a different tool, for sequences of values rather
* than a single deferred document.
*
*   The write orchestrator. write(bundle, cfg, sink) renders each item once,
* applies cfg's packaging policy, and hands the result(s) to the sink. In `none`
* / `compress` mode each document is an independent (name, bytes) write; in
* `archive` mode every document becomes an entry of one container and the sink
* receives a single (container name, archive bytes) write. The codec / container
* runtime selectors are dispatched through the compress.hpp / archive.hpp
* internal leaves, so any codec or container the build detected is reachable.
*
*   Non-throwing orchestration. write() returns bool (true iff every document
* rendered, packaged, and wrote) in keeping with the facades' status-returning
* style; it raises nothing of its own. A producer is an arbitrary host closure:
* one that itself throws will propagate (write() does not wrap it), exactly as a
* DBindingEnv projection would - producers are expected to be as well-behaved as
* projections.
*
*   DTest-agnostic. DDocumentBundle names no format, no DTestReport, no
* test_options. A custom DTestKind that adds documents adds bundle items; a
* custom destination is a DOutputSink subclass. Both touch this layer not at
* all.
*
*   Portability. C++17 (it composes output_packaging); self-suppresses below the
* floor.
*
* HOW TO USE
* ----------
*   Add each document as a name, an extension and a producer, then write the
* bundle:
*
*     DDocumentBundle bundle;
*     DOutputConfig   cfg;
*
*     bundle.add("report", "md", []
*                { return byte_blob("# Report\n"); });
*     bool ok = write_to_disk(bundle, cfg,
*                             [](const std::string& _name)
*                             { return "out/" + _name; });
*
*   write_to_buffer and write_custom write to memory or to a caller's
* DOutputSink.
*
* OPTIONS
* -------
*   The DOutputConfig given to each write: pack mode, codec, container and
* naming.
*
* CONFIGURATION
* -------------
*   D_CFG_OUTPUT_PACK, D_CFG_OUTPUT_CODEC and D_CFG_OUTPUT_FORMAT, through
* output_packaging.hpp: the defaults of a DOutputConfig.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/document/document_bundle.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.27
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BUNDLE ITEM
    -----------
2.  DOCUMENT BUNDLE
    ---------------
3.  WRITE ORCHESTRATOR
    ------------------
4.  CONVENIENCE WRITES
    ------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_BUNDLE_HPP
#define DJINTERP_UTIL_DOCUMENT_BUNDLE_HPP 1

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../djinterp.hpp"              // framework root
#include "../output/output_packaging.hpp"  // pack_mode, DOutputConfig,
                                           // sinks, ...
#include "../compress/compress.hpp"        // byte_blob, DPackStatus,
                                           // internal leaves
#include "../archive/archive.hpp"          // DArchiveEntry, entry_list,
                                           // internal leaves


// DDocumentBundle composes output_packaging (C++17); below the floor it
// contributes nothing rather than failing to compile.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_DJINTERP


//==============================================================================
// 1.  BUNDLE ITEM
//==============================================================================

// DBundleItem
//   struct: one document of a run, named for output and rendered on demand.
// `name` + `ext` feed the naming policy (DOutputConfig::naming); `produce` is
// the DEFERRED render that yields the document's bytes when write() asks for
// them.
struct DBundleItem
{
    // producer_type
    //   type: the deferred render - a nullary thunk yielding the document's
    // bytes.  std::function for parity with the rest of the document stack.
    using producer_type = std::function<byte_blob()>;

    // name: the logical name handed to the naming policy (e.g. "report").
    std::string    name;

    // ext: the extension handed to the naming policy (e.g. ".pdf").
    std::string    ext;

    // produce: the deferred render; invoked exactly once, at write() time.
    producer_type  produce;

    /**
     * @brief Constructs an empty item: no name, no extension, no producer.
     */
    DBundleItem()
        : name(),
          ext(),
          produce()
    {}

    /**
     * @brief Constructs an item.
     *
     * @param[in] _name     the document's name.
     * @param[in] _ext      its extension.
     * @param[in] _produce  what renders its bytes.
     */
    DBundleItem(
        std::string   _name,
        std::string   _ext,
        producer_type _produce
    )
        : name(static_cast<std::string&&>(_name)),
          ext(static_cast<std::string&&>(_ext)),
          produce(static_cast<producer_type&&>(_produce))
    {}
};


//==============================================================================
// 2.  DOCUMENT BUNDLE
//==============================================================================

// DDocumentBundle
//   class: an ordered, fluently-assembled collection of bundle_items.  The
// bundle carries only logical names and deferred producers; packaging, naming,
// and the destination are decided at write() time by a DOutputConfig and a
// sink, so one bundle can be written several ways.
class DDocumentBundle
{
public:
    // public type aliases

    // item_type
    //   type: one collected document.
    using item_type = DBundleItem;

    // producer_type
    //   type: a document's deferred render (passed through from DBundleItem).
    using producer_type = DBundleItem::producer_type;

    // item_list
    //   type: the ordered item storage.
    using item_list = std::vector<DBundleItem>;

    // size_type
    //   type: the item-count type.
    using size_type = std::size_t;

    // DDocumentBundle
    //   constructor: an empty bundle (no documents).
    DDocumentBundle() = default;

    /**
     * @brief Appends a document.
     *
     * @param[in] _name     its name.
     * @param[in] _ext      its extension.
     * @param[in] _produce  what renders its bytes.
     * @return this bundle, so a whole bundle assembles in one statement.
     */
    DDocumentBundle& add(
        std::string   _name,
        std::string   _ext,
        producer_type _produce
    )
    {
        m_items.emplace_back(static_cast<std::string&&>(_name),
                             static_cast<std::string&&>(_ext),
                             static_cast<producer_type&&>(_produce));

        return *this;
    }

    /**
     * @brief Appends an item already built.
     *
     * @param[in] _item  the item.
     * @return this bundle, for chaining.
     */
    DDocumentBundle& add(
        DBundleItem _item
    )
    {
        m_items.push_back(static_cast<DBundleItem&&>(_item));

        return *this;
    }

    /**
     * @brief Gives the documents collected.
     *
     * @return the items, in the order added.
     */
    D_NODISCARD
    const item_list& items() const D_NOEXCEPT
    {
        return m_items;
    }

    /**
     * @brief Counts the documents in the bundle.
     *
     * @return how many.
     */
    D_NODISCARD
    size_type size() const D_NOEXCEPT
    {
        return m_items.size();
    }

    /**
     * @brief Tells whether no document has been added.
     *
     * @return true if none has.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return m_items.empty();
    }

private:
    item_list m_items;
};


//==============================================================================
// 3.  WRITE ORCHESTRATOR
//==============================================================================

NS_INTERNAL

/**
 * @brief Compresses bytes with a codec chosen at run time, through
 *        compress.hpp's dispatch leaf.
 *
 * @param[in]  _codec  the codec.
 * @param[in]  _in     the bytes.
 * @param[in]  _opt    the options.
 * @param[out] _out    the compressed bytes.
 * @return the facade's status.
 */
D_NODISCARD inline
DPackStatus
dispatch_compress(
    DCodecId                _codec,
    const byte_blob&        _in,
    const DCompressOptions& _opt,
    byte_blob&              _out
)
{
    return internal::compress_buffer(_codec,
                                     _in.data(),
                                     _in.size(),
                                     _opt,
                                     _out);
}

/**
 * @brief Builds a container of entries in a format chosen at run time, through
 *        archive.hpp's dispatch leaf; an empty list passes a null base with a
 *        count of 0, as an empty vector must not be indexed.
 *
 * @param[in]  _format   the format.
 * @param[in]  _entries  the entries.
 * @param[in]  _opt      the options.
 * @param[out] _out      the container's bytes.
 * @return the facade's status.
 */
D_NODISCARD inline
DPackStatus
dispatch_archive(
    format_id              _format,
    const entry_list&      _entries,
    const DArchiveOptions& _opt,
    byte_blob&             _out
)
{
    const DArchiveEntry* _first =
        _entries.empty() ? static_cast<const DArchiveEntry*>(0) : &_entries[0];

    return internal::archive_create(_format,
                                    _first,
                                    _entries.size(),
                                    _opt,
                                    _out);
}

/**
 * @brief Names one document under a configuration's naming policy, or
 *        default_base_name where the policy is unset.
 *
 * @param[in] _cfg    the configuration.
 * @param[in] _name   the document's name.
 * @param[in] _ext    its extension.
 * @param[in] _index  its index in the run, from 0.
 * @param[in] _total  how many documents the run writes.
 * @return the file name.
 */
D_NODISCARD inline
std::string
resolve_name(
    const DOutputConfig& _cfg,
    const std::string&   _name,
    const std::string&   _ext,
    std::size_t          _index,
    std::size_t          _total
)
{
    if (!_cfg.naming)
    {
        return default_base_name(_name,
                                 _ext,
                                 _index,
                                 _total);
    }

    return _cfg.naming(_name,
                       _ext,
                       _index,
                       _total);
}

NS_END  // internal

/**
 * @brief Renders a bundle, packages it as a configuration says, and writes the
 *        result to a sink; an empty bundle succeeds and writes nothing.
 *
 * @note In none mode, each item is rendered, named and written. In compress
 *       mode, as in none, but each item's bytes go through cfg.codec and its
 *       name gains the codec's suffix. In archive mode, each item becomes an
 *       entry, named by the policy, of one container in cfg.format, and the
 *       sink takes a single write: archive_name plus the format's extension,
 *       and the container's bytes.
 *
 * @note Each producer is called once. write() throws nothing of its own; a
 *       producer that throws propagates.
 *
 * @param[in]     _bundle  the bundle.
 * @param[in]     _cfg     the configuration.
 * @param[in,out] _sink    the sink.
 * @return true if every document rendered, packaged and wrote; false at the
 *         first sink refusal or facade error.
 */
D_NODISCARD inline
bool
write(
    const DDocumentBundle& _bundle,
    const DOutputConfig&   _cfg,
    DOutputSink&           _sink
)
{
    const DDocumentBundle::item_list& _items = _bundle.items();
    const std::size_t                 _total = _items.size();
    std::size_t                       _i     = 0;

    // an empty bundle writes nothing and succeeds
    if (_total == std::size_t(0))
    {
        return true;
    }

    // archive: every document is an entry of one container
    if (_cfg.pack == pack_mode::archive)
    {
        entry_list  _entries;
        byte_blob   _blob;
        DPackStatus _s = status_ok;

        _entries.reserve(_total);

        for (_i = 0; _i < _total; ++_i)
        {
            DArchiveEntry _e;
            _e.name = internal::resolve_name(_cfg,
                                             _items[_i].name,
                                             _items[_i].ext,
                                             _i,
                                             _total);
            _e.data = _items[_i].produce();   // deferred render (once)

            _entries.push_back(static_cast<DArchiveEntry&&>(_e));
        }

        _s = internal::dispatch_archive(_cfg.format,
                                        _entries,
                                        _cfg.archive_opts,
                                        _blob);

        // a backend / availability failure aborts the run's write
        if (_s != status_ok)
        {
            return false;
        }

        // the lone container is named from cfg, extension by its format
        return _sink.write_item(_cfg.archive_name
                                    + format_extension(_cfg.format),
                                _blob);
    }

    // none / compress: each document is an independent write
    for (_i = 0; _i < _total; ++_i)
    {
        std::string _name = internal::resolve_name(_cfg,
                                                   _items[_i].name,
                                                   _items[_i].ext,
                                                   _i,
                                                   _total);
        byte_blob _bytes = _items[_i].produce();   // deferred render (once)

        if (_cfg.pack == pack_mode::compress)
        {
            byte_blob _packed;
            DPackStatus _s = internal::dispatch_compress(_cfg.codec,
                                                         _bytes,
                                                         _cfg.compress_opts,
                                                         _packed);

            // a backend / availability failure aborts the run's write
            if (_s != status_ok)
            {
                return false;
            }

            _name += codec_suffix(_cfg.codec);
            _bytes = static_cast<byte_blob&&>(_packed);
        }

        // a sink rejection aborts the run's write
        if (!_sink.write_item(_name,
                              _bytes))
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 4.  CONVENIENCE WRITES
//==============================================================================

/**
 * @brief Writes a bundle to disk as a configuration says, through a
 *        DDiskOutputSink.
 *
 * @param[in] _bundle  the bundle.
 * @param[in] _cfg     the configuration.
 * @param[in] _path    the policy from a file name to its path.
 * @return what write() returns.
 */
D_NODISCARD inline
bool
write_to_disk(
    const DDocumentBundle&    _bundle,
    const DOutputConfig&      _cfg,
    DDiskOutputSink::path_fn _path
)
{
    DDiskOutputSink _sink(static_cast<DDiskOutputSink::path_fn&&>(_path));

    return write(_bundle,
                 _cfg,
                 _sink);
}

/**
 * @brief Writes a bundle into a buffer as a configuration says, through a
 *        DBufferOutputSink.
 *
 * @param[in]     _bundle     the bundle.
 * @param[in]     _cfg        the configuration.
 * @param[in,out] _out        the buffer.
 * @param[in]     _separator  what goes between documents, in none and compress
 *                            modes; archive mode writes one container.
 * @return what write() returns.
 */
D_NODISCARD inline
bool
write_to_buffer(
    const DDocumentBundle& _bundle,
    const DOutputConfig&   _cfg,
    byte_blob&             _out,
    const std::string&     _separator = std::string()
)
{
    DBufferOutputSink _sink(_out,
                            _separator);

    return write(_bundle,
                 _cfg,
                 _sink);
}

/**
 * @brief Writes a bundle to a caller's sink as a configuration says: write()
 *        under a name, beside the disk and buffer forms.
 *
 * @param[in]     _bundle  the bundle.
 * @param[in]     _cfg     the configuration.
 * @param[in,out] _sink    the sink.
 * @return what write() returns.
 */
D_NODISCARD inline
bool
write_custom(
    const DDocumentBundle& _bundle,
    const DOutputConfig&   _cfg,
    DOutputSink&           _sink
)
{
    return write(_bundle,
                 _cfg,
                 _sink);
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_UTIL_DOCUMENT_BUNDLE_HPP
