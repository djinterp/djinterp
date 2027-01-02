/*******************************************************************************
* djinterp [text]                                          markdown_template.hpp
*
* Templated Markdown block / inline / document facades and the bundled default
* backend.
*   Mirrors the templating pattern of `xml_template.hpp` and `html_template.hpp`
* but targets markdown's bipartite content model (blocks containing inlines,
* blocks containing blocks).
*
*   Storage model. For the default backend, blocks and inlines share a single
* underlying storage type (`internal::DDefaultNode`) carrying both `block_kind`
* and `inline_kind` discriminators plus optional fields for url / title /
* language / heading level / list metadata / etc. This keeps the backend simple
* and avoids a sum-type machinery dependency. Real backends (cmark, md4c, maddy)
* are free to use distinct types - the trait layer detects them structurally.
*
*   Facades:
*     - `DMarkdownBlock<Backend>`    wraps `Backend::block_type`
*     - `DMarkdownInline<Backend>`   wraps `Backend::inline_type`
*     - `DMarkdownDocument<Backend>` holds a `Backend::document_type`
*       by value and exposes the four render targets.
*
*   Zero overhead. The block/inline facades hold a single pointer to the backend
* node. They do not own the storage and do not add data members beyond that
* pointer.
*
*   Rendering. `DMarkdownDocument` exposes:
*     - render_to_markdown (round-trip to source)
*     - render_to_html     (HTML5 fragment)
*     - render_to_xml      (CommonMark XML AST format)
*     - render_to_plaintext
*   The default backend implements all four; adapter backends may override or
* rely on the default emission walking the AST.
*   Markdown is written to read back as the same tree: text escapes every
* character CommonMark gives a meaning, '<' and '&' included; code spans and
* fences outnumber the backticks or tildes inside them; destinations go in angle
* brackets when they must; an ordered list is numbered from its start; an item's
* later lines are indented to its content's column; a list right after another
* of its kind takes the other marker, so the two stay apart. Two code spans side
* by side can't be written apart: Markdown reads their backticks as one run.
*   A table is a pipe table where the document's flavour reads them, and an HTML
* block under CommonMark, which has no tables; a document may choose one form
* (set_table_form; D_CFG_MARKDOWN_TABLES its default). A table no pipe table
* holds - no header row or two, a row longer than the header, a line break in a
* cell - is HTML in every form. A cell's '|' is escaped wherever it would end
* the cell; a cell's outer spaces are lost, as GFM trims them.
*   HTML follows CommonMark's and GFM's: tight items without paragraphs,
* destinations percent-encoded, header cells as th, and a column's alignment on
* its cells. A list is tight only where Markdown can write it tight: an item
* with two paragraphs makes its list loose, in every rendering.
*
* HOW TO USE
* ----------
*   Make a document, add blocks with inlines under them, and render it:
*
*     using B = markdown::DMarkdownDefaultBackend;
*     auto doc = markdown::make_markdown_document<B>();
*     auto h   = markdown::make_heading<B>(1);
*
*     h->add_inline(markdown::make_text<B>("Results"));
*     doc.root_block().add_block(std::move(h));
*     std::string md   = doc.render_to_markdown();
*     std::string html = doc.render_to_html();
*
* OPTIONS
* -------
*   The flavour, given to make_markdown_document; the table form, set_table_form
* on a document.
*
* CONFIGURATION
* -------------
*   D_CFG_MARKDOWN_TABLES (config/cpp/text/cfg_text.h), the table form a new
* document writes: BY_FLAVOR (the default), PIPE or HTML.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/markdown/markdown_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEFAULT BACKEND STORAGE
    -----------------------
2.  BLOCKS (DMarkdownBlock<Backend>)
    --------------------------------
3.  INLINES (DMarkdownInline<Backend>)
    ----------------------------------
4.  INTERNAL EMISSION HELPERS
    -------------------------
5.  DOCUMENTS (DMarkdownDocument<Backend>)
    --------------------------------------
6.  THE DEFAULT BACKEND (DMarkdownDefaultBackend)
    ---------------------------------------------
7.  FREE HELPERS / FACTORIES
    ------------------------
*/

#ifndef DJINTERP_TEXT_MARKDOWN_TEMPLATE_HPP
#define DJINTERP_TEXT_MARKDOWN_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cctype>       // std::isxdigit, std::isalnum
#include <cstddef>      // std::size_t
#include <cstring>      // std::strchr
#include <memory>       // std::unique_ptr
#include <ostream>      // std::ostream
#include <sstream>      // std::ostringstream
#include <string>       // std::string, std::to_string
#include <type_traits>  // std::is_same
#include <utility>      // std::move
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"                   // framework root
#include "../../../config/cpp/text/cfg_text.h"  // D_CFG_MARKDOWN_TABLES
#include "../detached.hpp"                      // DDetached,
                                                // the factories' handles
#include "./markdown.hpp"                       // DMarkdownBlockKind,
                                                // DMarkdownInlineKind,
                                                // the markdown vocabulary


NS_DJINTERP

NS_MARKDOWN


//==============================================================================
// 1.  DEFAULT BACKEND STORAGE
//==============================================================================

NS_END  // markdown
NS_INTERNAL

    // DMarkdownDefaultNode
    //   struct: bundled in-memory storage type used by the
    // default backend for both blocks and inlines. Carries
    // both kind discriminators plus the union of all fields
    // every standard kind needs. Blocks set `is_block = true`
    // and use `block_kind`; inlines set `is_block = false` and
    // use `inline_kind`. A single struct keeps the default
    // backend trivially simple.
    struct DMarkdownDefaultNode
    {
        // discrimination
        bool                                    is_block      = true;
        ::djinterp::markdown::DMarkdownBlockKind   block_kind  =
            ::djinterp::markdown::DMarkdownBlockKind::unknown;
        ::djinterp::markdown::DMarkdownInlineKind  inline_kind =
            ::djinterp::markdown::DMarkdownInlineKind::unknown;

        // common content
        std::string                             text;

        // link / image / autolink fields
        std::string                             url;
        std::string                             title;
        std::string                             alt_text;

        // code-block fields
        std::string                             language;
        std::string                             info_string;
        char                                    fence_char    = '`';
        unsigned                                fence_length  = 3;

        // heading fields
        int                                     heading_level = 0;
        ::djinterp::markdown::DMarkdownHeadingStyle heading_style =
            ::djinterp::markdown::DMarkdownHeadingStyle::atx;

        // list fields
        bool                                    list_ordered  = false;
        int                                     list_start    = 1;
        bool                                    list_loose    = false;
        char                                    list_bullet   = '-';
        bool                                    is_task       = false;
        bool                                    task_checked  = false;

        // table fields
        std::vector<::djinterp::markdown::DMarkdownTableAlignment>
                                                column_alignments;

        // tree
        std::vector<std::unique_ptr<DMarkdownDefaultNode>> children;
        DMarkdownDefaultNode*                              parent = D_NULLPTR;
    };

    // DMarkdownDefaultDocument
    //   struct: bundled in-memory storage type for documents.
    // Holds the root block subtree plus the document-level
    // flavor tag.
    struct DMarkdownDefaultDocument
    {
        ::djinterp::markdown::DMarkdownFlavor   flavor =
            ::djinterp::markdown::DMarkdownFlavor::commonmark;
        std::unique_ptr<DMarkdownDefaultNode>  root;
    };

NS_END  // internal
NS_MARKDOWN

// forward declarations
template<typename Backend>
class DMarkdownInline;


//==============================================================================
// 2.  BLOCKS (DMarkdownBlock<Backend>)
//==============================================================================

// DMarkdownBlock
//   class: thin facade over a backend block storage node. Holds
// only a raw pointer to the node; does not own the storage.
template<typename Backend>
class DMarkdownBlock
{
public:
    // node_type
    //   type: the backend's block storage type.
    using node_type = typename Backend::block_type;

    /// constructors

    /**
     * @brief Constructs an empty facade, over no block.
     */
    DMarkdownBlock()
        : m_node(D_NULLPTR)
    {}

    /**
     * @brief Constructs a facade over a backend block, which it does not own.
     *
     * @param[in] _node  the block.
     */
    explicit
    DMarkdownBlock(
        node_type* _node
    )
        : m_node(_node)
    {}

    /// identity

    /**
     * @brief Tells whether the facade is over a block.
     *
     * @return true if it is.
     */
    bool valid() const
    {
        return (m_node != D_NULLPTR);
    }

    /**
     * @brief Gives the backend block.
     *
     * @return the block, or null.
     */
    node_type* backend_handle() const
    {
        return m_node;
    }

    /// kind

    /**
     * @brief Gives the block's kind.
     *
     * @return the kind; unknown for an empty facade.
     */
    DMarkdownBlockKind block_kind() const
    {
        return (m_node != D_NULLPTR) ? m_node->block_kind
                                     : DMarkdownBlockKind::unknown;
    }

    /**
     * @brief Gives the block's kind, as block_kind() does.
     *
     * @return the kind.
     */
    DMarkdownBlockKind get_block_kind() const
    {
        return this->block_kind();
    }

    /**
     * @brief Tells whether the block is a heading.
     *
     * @return true if it is.
     */
    bool is_heading() const
    {
        return is_heading_block_kind(this->block_kind());
    }

    /**
     * @brief Tells whether the block is code: indented, fenced, or math.
     *
     * @return true if it is.
     */
    bool is_code() const
    {
        return is_code_block_kind(this->block_kind());
    }

    /**
     * @brief Tells whether the block is a list, ordered or unordered.
     *
     * @return true if it is.
     */
    bool is_list() const
    {
        return is_list_block_kind(this->block_kind());
    }

    /**
     * @brief Tells whether the block belongs to the table model.
     *
     * @return true if it does.
     */
    bool is_table() const
    {
        return is_table_block_kind(this->block_kind());
    }

    /**
     * @brief Tells whether the block contains other blocks.
     *
     * @return true if it does.
     */
    bool is_container() const
    {
        return is_container_block_kind(this->block_kind());
    }

    /**
     * @brief Tells whether the block is a leaf, holding no blocks.
     *
     * @return true if it is.
     */
    bool is_leaf() const
    {
        return is_leaf_block_kind(this->block_kind());
    }

    /// content access

    /**
     * @brief Gives the block's raw text, which only a code, HTML or raw block
     *        has.
     *
     * @return the text; empty for an empty facade.
     */
    const DMarkdownString& text() const
    {
        return (m_node != D_NULLPTR) ? m_node->text : m_empty();
    }

    /**
     * @brief Gives the block's raw text, as text() does.
     *
     * @return the text.
     */
    const DMarkdownString& get_text() const
    {
        return this->text();
    }

    /**
     * @brief Sets the block's raw text; does nothing on an empty facade.
     *
     * @param[in] _text  the text.
     */
    void set_text(
        const DMarkdownString& _text
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->text = _text;
        }

        return;
    }

    /// heading

    /**
     * @brief Gives a heading's level.
     *
     * @return 1 to 6; 0 for an empty facade.
     */
    int heading_level() const
    {
        return (m_node != D_NULLPTR) ? m_node->heading_level : 0;
    }

    /**
     * @brief Gives a heading's level, as heading_level() does.
     *
     * @return the level.
     */
    int get_heading_level() const
    {
        return this->heading_level();
    }

    /// code blocks

    /**
     * @brief Gives a code block's language.
     *
     * @return the language; empty for an empty facade.
     */
    const DMarkdownString& language() const
    {
        return (m_node != D_NULLPTR) ? m_node->language : m_empty();
    }

    /**
     * @brief Gives a code block's language, as language() does.
     *
     * @return the language.
     */
    const DMarkdownString& get_language() const
    {
        return this->language();
    }

    /**
     * @brief Gives a fenced code block's info string, the whole of what follows
     *        its opening fence.
     *
     * @return the info string; empty for an empty facade.
     */
    const DMarkdownString& info_string() const
    {
        return (m_node != D_NULLPTR) ? m_node->info_string : m_empty();
    }

    /// lists

    /**
     * @brief Tells whether a list is ordered.
     *
     * @return true if it is; false for an empty facade.
     */
    bool is_ordered() const
    {
        return (m_node != D_NULLPTR) ? m_node->list_ordered : false;
    }

    /**
     * @brief Gives an ordered list's first number.
     *
     * @return the number; 1 for an empty facade.
     */
    int list_start() const
    {
        return (m_node != D_NULLPTR) ? m_node->list_start : 1;
    }

    /**
     * @brief Tells whether a list says it is loose.
     *
     * @return true if it does; false for an empty facade.
     */
    bool is_loose() const
    {
        return (m_node != D_NULLPTR) ? m_node->list_loose : false;
    }

    /**
     * @brief Makes a list loose, a blank line between its items and each item's
     *        text a paragraph, or tight; does nothing on an empty facade.
     *
     * @param[in] _loose  true for loose.
     */
    void set_loose(
        bool _loose
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->list_loose = _loose;
        }

        return;
    }

    /// task list items

    /**
     * @brief Tells whether a list item has a task's box, as GFM's do.
     *
     * @return true if it has; false for an empty facade.
     */
    bool is_task() const
    {
        return (m_node != D_NULLPTR) ? m_node->is_task : false;
    }

    /**
     * @brief Tells whether a task's box is ticked.
     *
     * @return true if it is; false for an empty facade.
     */
    bool is_checked() const
    {
        return (m_node != D_NULLPTR) ? m_node->task_checked : false;
    }

    /**
     * @brief Gives a list item a task's box; does nothing on an empty facade.
     *
     * @param[in] _checked  true for a ticked box.
     */
    void set_task(
        bool _checked
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->is_task      = true;
            m_node->task_checked = _checked;
        }

        return;
    }

    /**
     * @brief Takes a list item's box away, making it a plain item; does nothing
     *        on an empty facade.
     */
    void clear_task()
    {
        if (m_node != D_NULLPTR)
        {
            m_node->is_task      = false;
            m_node->task_checked = false;
        }

        return;
    }

    /// tables

    /**
     * @brief Gives a table's alignments, by column.
     *
     * @return the alignments; none for an empty facade.
     */
    const std::vector<DMarkdownTableAlignment>& column_alignments() const
    {
        return (m_node != D_NULLPTR) ? m_node->column_alignments
                                     : m_empty_alignments();
    }

    /**
     * @brief Sets a table's alignment for each column, from the first; a column
     *        past the last given is unaligned.
     *
     * @param[in] _alignments  the alignments.
     */
    void set_column_alignments(
        const std::vector<DMarkdownTableAlignment>& _alignments
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->column_alignments = _alignments;
        }

        return;
    }

    /**
     * @brief Sets one column's alignment, counted from 0; the columns before it
     *        with none yet are unaligned.
     *
     * @param[in] _column     the column.
     * @param[in] _alignment  its alignment.
     */
    void set_column_alignment(
        std::size_t             _column,
        DMarkdownTableAlignment _alignment
    )
    {
        if (m_node == D_NULLPTR)
        {
            return;
        }

        if (m_node->column_alignments.size() <= _column)
        {
            m_node->column_alignments.resize(_column + 1u,
                                             DMarkdownTableAlignment::none);
        }

        m_node->column_alignments[_column] = _alignment;

        return;
    }

    /// children

    /**
     * @brief Counts the block's children.
     *
     * @return how many; 0 for an empty facade.
     */
    std::size_t child_count() const
    {
        return (m_node != D_NULLPTR) ? m_node->children.size() : 0;
    }

    /**
     * @brief Gives a facade over a child block.
     *
     * @param[in] _index  the child's index.
     * @return the facade; empty where the index is out of range or the facade
     *         is empty.
     */
    DMarkdownBlock<Backend> block_child_at(
        std::size_t _index
    ) const
    {
        if ( (m_node == D_NULLPTR) ||
             (_index >= m_node->children.size()) )
        {
            return DMarkdownBlock<Backend>();
        }

        return DMarkdownBlock<Backend>(m_node->children[_index].get());
    }

    /**
     * @brief Makes the block a factory made this block's last child, taking it
     *        from its handle.
     *
     * @note Only a handle is taken, so a block already in a tree cannot be
     *       given a second parent.
     *
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade; empty, the handle keeping its block, where
     *         this block or the handle is empty, or this block is the handle's
     *         or lies under it.
     */
    DMarkdownBlock<Backend> add_block(
        DDetached<DMarkdownBlock<Backend>>&& _child
    )
    {
        return DMarkdownBlock<Backend>(
            ::djinterp::internal::detached_access::adopt(m_node,
                                                         _child));
    }

    /**
     * @brief Gives a facade over an inline child, of a block whose body is
     *        inlines: a paragraph, a heading, a table cell.
     *
     * @param[in] _index  the child's index.
     * @return the facade; empty where the index is out of range or the facade
     *         is empty.
     */
    DMarkdownInline<Backend> inline_child_at(
        std::size_t _index
    ) const
    {
        if ( (m_node == D_NULLPTR) ||
             (_index >= m_node->children.size()) )
        {
            return DMarkdownInline<Backend>();
        }

        return DMarkdownInline<Backend>(m_node->children[_index].get());
    }

    /**
     * @brief Makes the inline a factory made the last of this block's inline
     *        content, taking it from its handle: how text gets into a
     *        paragraph, a heading or a table cell.
     *
     * @note Refused as add_block is. It needs a backend whose blocks and
     *       inlines are one node type, as the default backend's are.
     *
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade, or an empty one where refused.
     */
    DMarkdownInline<Backend> add_inline(
        DDetached<DMarkdownInline<Backend>>&& _child
    )
    {
        D_STATIC_ASSERT((std::is_same<typename Backend::inline_type,
                                      typename Backend::block_type>::value),
                        "add_inline needs a backend whose blocks and "
                        "inlines share one node type");

        return DMarkdownInline<Backend>(
            ::djinterp::internal::detached_access::adopt(m_node,
                                                         _child));
    }

private:
    /**
     * @brief Gives the empty string an empty facade's accessors return.
     *
     * @return the empty string.
     */
    static
    const DMarkdownString& m_empty()
    {
        static const DMarkdownString e;

        return e;
    }

    /**
     * @brief Gives the empty list column_alignments() returns for an empty
     *        facade.
     *
     * @return the empty list.
     */
    static
    const std::vector<DMarkdownTableAlignment>& m_empty_alignments()
    {
        static const std::vector<DMarkdownTableAlignment> e;

        return e;
    }

    // m_node
    //   field: raw pointer to the backend storage node.
    // Non-owning - the storage is owned by the document or by
    // the parent block via unique_ptr.
    node_type*  m_node;
};


//==============================================================================
// 3.  INLINES (DMarkdownInline<Backend>)
//==============================================================================

// DMarkdownInline
//   class: thin facade over a backend inline storage node.
// Same shape as `DMarkdownBlock` but exposes inline-specific
// accessors.
template<typename Backend>
class DMarkdownInline
{
public:
    using node_type = typename Backend::inline_type;

    /**
     * @brief Constructs an empty facade, over no inline.
     */
    DMarkdownInline()
        : m_node(D_NULLPTR)
    {}

    /**
     * @brief Constructs a facade over a backend inline, which it does not own.
     *
     * @param[in] _node  the inline.
     */
    explicit
    DMarkdownInline(
        node_type* _node
    )
        : m_node(_node)
    {}

    /// identity

    /**
     * @brief Tells whether the facade is over an inline.
     *
     * @return true if it is.
     */
    bool valid() const
    {
        return (m_node != D_NULLPTR);
    }

    /**
     * @brief Gives the backend inline.
     *
     * @return the inline, or null.
     */
    node_type* backend_handle() const
    {
        return m_node;
    }

    /// kind

    /**
     * @brief Gives the inline's kind.
     *
     * @return the kind; unknown for an empty facade.
     */
    DMarkdownInlineKind inline_kind() const
    {
        return (m_node != D_NULLPTR) ? m_node->inline_kind
                                     : DMarkdownInlineKind::unknown;
    }

    /**
     * @brief Gives the inline's kind, as inline_kind() does.
     *
     * @return the kind.
     */
    DMarkdownInlineKind get_inline_kind() const
    {
        return this->inline_kind();
    }

    /**
     * @brief Tells whether the inline holds no nested inlines.
     *
     * @return true if it holds none.
     */
    bool is_atomic() const
    {
        return is_atomic_inline_kind(this->inline_kind());
    }

    /**
     * @brief Tells whether the inline wraps other inlines.
     *
     * @return true if it does.
     */
    bool is_container() const
    {
        return is_container_inline_kind(this->inline_kind());
    }

    /**
     * @brief Tells whether the inline is emphasis of some sort.
     *
     * @return true if it is.
     */
    bool is_emphasis() const
    {
        return is_emphasis_inline_kind(this->inline_kind());
    }

    /**
     * @brief Tells whether the inline is a link or an autolink.
     *
     * @return true if it is.
     */
    bool is_link() const
    {
        return is_link_inline_kind(this->inline_kind());
    }

    /**
     * @brief Tells whether the inline is an image.
     *
     * @return true if it is.
     */
    bool is_image() const
    {
        return is_image_inline_kind(this->inline_kind());
    }

    /**
     * @brief Tells whether the inline is a line break, soft or hard.
     *
     * @return true if it is.
     */
    bool is_break() const
    {
        return is_break_inline_kind(this->inline_kind());
    }

    /// content access

    /**
     * @brief Gives the inline's text.
     *
     * @return the text; empty for an empty facade.
     */
    const DMarkdownString& text() const
    {
        return (m_node != D_NULLPTR) ? m_node->text : m_empty();
    }

    /**
     * @brief Gives the inline's text, as text() does.
     *
     * @return the text.
     */
    const DMarkdownString& get_text() const
    {
        return this->text();
    }

    /**
     * @brief Sets the inline's text; does nothing on an empty facade.
     *
     * @param[in] _text  the text.
     */
    void set_text(
        const DMarkdownString& _text
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->text = _text;
        }

        return;
    }

    /// link / image accessors

    /**
     * @brief Gives a link's or an image's destination.
     *
     * @return the URL; empty for an empty facade.
     */
    const DMarkdownString& url() const
    {
        return (m_node != D_NULLPTR) ? m_node->url : m_empty();
    }

    /**
     * @brief Gives the destination, as url() does.
     *
     * @return the URL.
     */
    const DMarkdownString& get_url() const
    {
        return this->url();
    }

    /**
     * @brief Gives a link's or an image's title.
     *
     * @return the title; empty for an empty facade.
     */
    const DMarkdownString& title() const
    {
        return (m_node != D_NULLPTR) ? m_node->title : m_empty();
    }

    /**
     * @brief Gives the title, as title() does.
     *
     * @return the title.
     */
    const DMarkdownString& get_title() const
    {
        return this->title();
    }

    /**
     * @brief Gives an image's alternative text.
     *
     * @return the text; empty for an empty facade.
     */
    const DMarkdownString& alt_text() const
    {
        return (m_node != D_NULLPTR) ? m_node->alt_text : m_empty();
    }

    /**
     * @brief Gives the alternative text, as alt_text() does.
     *
     * @return the text.
     */
    const DMarkdownString& get_alt_text() const
    {
        return this->alt_text();
    }

    /**
     * @brief Sets a link's or an image's destination; does nothing on an empty
     *        facade.
     *
     * @param[in] _v  the URL.
     */
    void set_url(
        const DMarkdownString& _v
    )
    {
        if (m_node)
        {
            m_node->url   = _v;
        }

        return;
    }

    /**
     * @brief Sets a link's or an image's title; does nothing on an empty
     *        facade.
     *
     * @param[in] _v  the title.
     */
    void set_title(
        const DMarkdownString& _v
    )
    {
        if (m_node)
        {
            m_node->title = _v;
        }

        return;
    }

    /**
     * @brief Sets an image's alternative text; does nothing on an empty facade.
     *
     * @param[in] _v  the text.
     */
    void set_alt(
        const DMarkdownString& _v
    )
    {
        if (m_node)
        {
            m_node->alt_text = _v;
        }

        return;
    }

    /// children (for container inlines)

    /**
     * @brief Counts the inline's children.
     *
     * @return how many; 0 for an empty facade.
     */
    std::size_t child_count() const
    {
        return (m_node != D_NULLPTR) ? m_node->children.size() : 0;
    }

    /**
     * @brief Gives a facade over a child inline.
     *
     * @param[in] _index  the child's index.
     * @return the facade; empty where the index is out of range or the facade
     *         is empty.
     */
    DMarkdownInline<Backend> inline_child_at(
        std::size_t _index
    ) const
    {
        if ( (m_node == D_NULLPTR) ||
             (_index >= m_node->children.size()) )
        {
            return DMarkdownInline<Backend>();
        }

        return DMarkdownInline<Backend>(m_node->children[_index].get());
    }

    /**
     * @brief Makes the inline a factory made this inline's last child, inside
     *        emphasis, strong or a link, taking it from its handle; refused as
     *        DMarkdownBlock::add_block is.
     *
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade, or an empty one where refused.
     */
    DMarkdownInline<Backend> add_inline(
        DDetached<DMarkdownInline<Backend>>&& _child
    )
    {
        return DMarkdownInline<Backend>(
            ::djinterp::internal::detached_access::adopt(m_node,
                                                         _child));
    }

private:
    /**
     * @brief Gives the empty string an empty facade's accessors return.
     *
     * @return the empty string.
     */
    static
    const DMarkdownString& m_empty()
    {
        static const DMarkdownString e;

        return e;
    }

    node_type*  m_node;
};

// DMarkdownDetachedBlock
//   type: the handle Markdown's block factories return, owning a block made
// outside a tree until DMarkdownBlock::add_block takes it.
template<typename Backend>
using DMarkdownDetachedBlock = DDetached<DMarkdownBlock<Backend>>;

// DMarkdownDetachedInline
//   type: the handle Markdown's inline factories return, owning an inline
// made outside a tree until an add_inline takes it.
template<typename Backend>
using DMarkdownDetachedInline = DDetached<DMarkdownInline<Backend>>;


//==============================================================================
// 4.  INTERNAL EMISSION HELPERS
//==============================================================================

NS_END  // markdown
NS_INTERNAL

    // DMarkdownNodePtrs
    //   type: a node's children, as the default backend holds them.
    typedef std::vector<std::unique_ptr<DMarkdownDefaultNode>>
        DMarkdownNodePtrs;

    /// escaping

    /**
     * @brief Writes text with &, <, >, the double quote and the apostrophe
     *        escaped for HTML.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    inline
    void
    markdown_html_escape_helper(
        std::ostream&      _out,
        const std::string& _in
    )
    {
        const std::size_t   n = _in.size();
        for (std::size_t i = 0; i < n; ++i)
        {
            const char c = _in[i];
            switch (c)
            {
                case '&':   _out << "&amp;";  break;
                case '<':   _out << "&lt;";   break;
                case '>':   _out << "&gt;";   break;
                case '"':   _out << "&quot;"; break;
                case '\'':  _out << "&#39;";  break;
                default:    _out << c;        break;
            }
        }

        return;
    }

    /**
     * @brief Writes text escaped for a double-quoted HTML attribute's value.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    inline
    void
    markdown_html_attr_escape_helper(
        std::ostream&      _out,
        const std::string& _in
    )
    {
        markdown_html_escape_helper(_out,
                                    _in);

        return;
    }

    /**
     * @brief Writes text with CommonMark's special characters
     *        backslash-escaped, '<' and '&' among them, so text never reads
     *        back as HTML or as an entity.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    inline
    void
    markdown_md_escape_helper(
        std::ostream&      _out,
        const std::string& _in
    )
    {
        const std::size_t   n = _in.size();
        for (std::size_t i = 0; i < n; ++i)
        {
            const char c = _in[i];
            switch (c)
            {
                case '\\': case '`':  case '*':  case '_':
                case '{':  case '}':  case '[':  case ']':
                case '(':  case ')':  case '#':  case '+':
                case '-':  case '.':  case '!':  case '>':
                case '|':  case '~':  case '<':  case '&':
                    _out << '\\' << c;
                    break;
                default:
                    _out << c;
                    break;
            }
        }

        return;
    }

    /**
     * @brief Writes a destination as an href or a src: percent-encoded as
     *        CommonMark's renderers normalise it, then escaped as an
     *        attribute's value.
     *
     * @note Every byte but letters, digits and ;/?:@&=+$,-_.!~*'()# becomes
     *       %XX; a %XX already there is kept.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _url  the destination.
     */
    inline
    void
    markdown_url_encode_helper(
        std::ostream&      _out,
        const std::string& _url
    )
    {
        static const char* const HEX_DIGITS = "0123456789ABCDEF";
        static const char* const KEPT_MARKS = ";/?:@&=+$,-_.!~*'()#";
        std::string              encoded;

        for (std::size_t i = 0; i < _url.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(_url[i]);
            const bool escape =
                ( (c == '%')                                                &&
                  (i + 2 < _url.size())                                     &&
                  (std::isxdigit(static_cast<unsigned char>(_url[i + 1])))  &&
                  (std::isxdigit(static_cast<unsigned char>(_url[i + 2]))) );

            if ( (escape)           ||
                 (std::isalnum(c))  ||
                 ( (c != 0) &&
                   (std::strchr(KEPT_MARKS,
                                c) != D_NULLPTR) ) )
            {
                encoded += static_cast<char>(c);
                continue;
            }

            encoded += '%';
            encoded += HEX_DIGITS[c >> 4];
            encoded += HEX_DIGITS[c & 0x0F];
        }

        markdown_html_escape_helper(_out,
                                    encoded);

        return;
    }

    /**
     * @brief Measures the longest run of a character in text.
     *
     * @param[in] _in  the text.
     * @param[in] _c   the character.
     * @return the run's length.
     */
    inline
    std::size_t
    markdown_longest_run_helper(
        const std::string& _in,
        char               _c
    )
    {
        std::size_t longest = 0;
        std::size_t run     = 0;
        for (std::size_t i = 0; i < _in.size(); ++i)
        {
            run     = (_in[i] == _c) ? (run + 1) : 0;
            longest = (run > longest) ? run : longest;
        }

        return longest;
    }

    /**
     * @brief Drops text's trailing newlines.
     *
     * @param[in] _in  the text.
     * @return the text without them.
     */
    inline
    std::string
    markdown_trim_newlines_helper(
        const std::string& _in
    )
    {
        std::size_t end = _in.size();
        while ( (end > 0) &&
                (_in[end - 1] == '\n') )
        {
            --end;
        }

        return _in.substr(0,
                          end);
    }

    /**
     * @brief Tells whether a block can follow a paragraph on the next line, in
     *        a tight list item, without joining it: CommonMark lets a bullet
     *        list, an ordered list starting at 1, a fence, an ATX heading or a
     *        block quote interrupt a paragraph.
     *
     * @param[in] _node  the block.
     * @return true if it can.
     */
    inline
    bool
    markdown_interrupts_helper(
        const DMarkdownDefaultNode& _node
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        return ( (_node.block_kind == K::unordered_list)     ||
                 ( (_node.block_kind == K::ordered_list) &&
                   (_node.list_start == 1) )                 ||
                 (_node.block_kind == K::fenced_code_block)  ||
                 (_node.block_kind == K::block_quote)        ||
                 (is_heading_block_kind(_node.block_kind)) );
    }

    /**
     * @brief Tells whether a list is written tight: unless it says it is loose,
     *        while every block in each item can follow the one before it on the
     *        next line.
     *
     * @note Two paragraphs in an item need a blank line between them, which
     *       CommonMark reads as loose, so such a list is written loose in every
     *       rendering.
     *
     * @param[in] _list  the list.
     * @return true for tight.
     */
    inline
    bool
    markdown_is_tight_helper(
        const DMarkdownDefaultNode& _list
    )
    {
        if (_list.list_loose)
        {
            return false;
        }

        for (std::size_t i = 0; i < _list.children.size(); ++i)
        {
            const DMarkdownDefaultNode* const item = _list.children[i].get();
            bool                              any  = false;

            for (std::size_t j = 0;
                 ( (item != D_NULLPTR) &&
                   (j < item->children.size()) );
                 ++j)
            {
                if (!item->children[j])
                {
                    continue;
                }

                if ( (any) &&
                     (!markdown_interrupts_helper(*item->children[j])) )
                {
                    return false;
                }

                any = true;
            }
        }

        return true;
    }

    /// HTML

    /**
     * @brief Gives the HTML element an inline that wraps other inlines is
     *        written as, such as em for emphasis.
     *
     * @param[in] _kind  the inline's kind.
     * @return the element's name, or null for an inline that is not such a
     *         wrapper.
     */
    inline
    const char*
    markdown_inline_tag_helper(
        ::djinterp::markdown::DMarkdownInlineKind _kind
    )
    {
        using K = ::djinterp::markdown::DMarkdownInlineKind;

        return (_kind == K::emphasis)      ? "em"
             : (_kind == K::strong)        ? "strong"
             : (_kind == K::strikethrough) ? "del"
             : (_kind == K::highlight)     ? "mark"
             : (_kind == K::subscript)     ? "sub"
             : (_kind == K::superscript)   ? "sup"
             : (_kind == K::underline)     ? "u"
             :                               D_NULLPTR;
    }

    /**
     * @brief Declares the inline emitter ahead of its definition, as inlines
     *        nest.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the inline.
     */
    void
    markdown_emit_inline_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    );

    /**
     * @brief Writes a node's inline children in HTML.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the node.
     */
    inline
    void
    markdown_emit_inlines_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            if (_node.children[i])
            {
                markdown_emit_inline_html_helper(_out,
                                                 *_node.children[i]);
            }
        }

        return;
    }

    /**
     * @brief Writes a link, an image or an autolink in HTML.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the inline.
     */
    inline
    void
    markdown_emit_link_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        using K = ::djinterp::markdown::DMarkdownInlineKind;

        const bool image = (_node.inline_kind == K::image);
        const bool email = (_node.inline_kind == K::autolink_email);

        _out << (image ? "<img src=\"" : "<a href=\"")
             << (email ? "mailto:" : "");
        markdown_url_encode_helper(_out,
                                   _node.url);
        _out << '"';
        if (image)
        {
            _out << " alt=\"";
            markdown_html_attr_escape_helper(_out,
                                             _node.alt_text);
            _out << '"';
        }

        if (!_node.title.empty())
        {
            _out << " title=\"";
            markdown_html_attr_escape_helper(_out,
                                             _node.title);
            _out << '"';
        }

        if (image)
        {
            _out << " />";

            return;
        }

        _out << '>';
        if (_node.inline_kind == K::link)
        {
            markdown_emit_inlines_html_helper(_out,
                                              _node);
        }
        else
        {
            markdown_html_escape_helper(_out,
                                        _node.url);
        }

        _out << "</a>";

        return;
    }

    /**
     * @brief Writes an inline subtree under HTML's emission rules.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the inline.
     */
    inline
    void
    markdown_emit_inline_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        using K = ::djinterp::markdown::DMarkdownInlineKind;

        const char* const tag = markdown_inline_tag_helper(_node.inline_kind);

        if (tag != D_NULLPTR)
        {
            _out << '<' << tag << '>';
            markdown_emit_inlines_html_helper(_out,
                                              _node);
            _out << "</" << tag << '>';

            return;
        }

        switch (_node.inline_kind)
        {
            case K::soft_break:
                _out << '\n';
                break;
            case K::hard_break:
            case K::hard_line_break:
                _out << "<br />\n";
                break;
            case K::code_span:
                _out << "<code>";
                markdown_html_escape_helper(_out,
                                            _node.text);
                _out << "</code>";
                break;
            case K::link:
            case K::image:
            case K::autolink:
            case K::autolink_email:
                markdown_emit_link_html_helper(_out,
                                               _node);
                break;
            case K::html_inline:
            case K::entity:
                _out << _node.text;
                break;
            case K::math_inline:
                _out << "<span class=\"math inline\">";
                markdown_html_escape_helper(_out,
                                            _node.text);
                _out << "</span>";
                break;
            default:
                // text, and the kinds with no element of their own
                markdown_html_escape_helper(_out,
                                            _node.text);
                break;
        }

        return;
    }

    /**
     * @brief Declares the block emitter ahead of its definition, as blocks
     *        nest.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the block.
     */
    void
    markdown_emit_block_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    );

    /**
     * @brief Writes a node's block children in HTML.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the node.
     */
    inline
    void
    markdown_emit_blocks_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            if (_node.children[i])
            {
                markdown_emit_block_html_helper(_out,
                                                *_node.children[i]);
            }
        }

        return;
    }

    /**
     * @brief Writes one list item in HTML.
     *
     * @note In a tight list a paragraph is written as its inlines alone, as
     *       CommonMark has it, <li>text</li>, and any other block starts a new
     *       line, as cmark's does: a pre straight after the li, and a block
     *       after inlines.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _item   the item.
     * @param[in]     _tight  true in a tight list.
     */
    inline
    void
    markdown_emit_item_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _item,
        bool                        _tight
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        // a loose item's blocks start after its tag's line break
        bool line_start = !_tight;

        _out << "<li>";
        if (_item.is_task)
        {
            _out << "<input type=\"checkbox\" disabled"
                 << (_item.task_checked ? " checked" : "") << " /> ";
        }

        if (!_tight)
        {
            _out << '\n';
        }

        for (std::size_t i = 0; i < _item.children.size(); ++i)
        {
            const DMarkdownDefaultNode* const child = _item.children[i].get();

            if (child == D_NULLPTR)
            {
                continue;
            }

            if ( (_tight) &&
                 (child->block_kind == K::paragraph) )
            {
                markdown_emit_inlines_html_helper(_out,
                                                  *child);
                line_start = false;
                continue;
            }

            if (!line_start)
            {
                _out << '\n';
            }

            markdown_emit_block_html_helper(_out,
                                            *child);
            line_start = true;
        }

        _out << "</li>\n";

        return;
    }

    /**
     * @brief Writes an ordered or unordered list, and its items, in HTML.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _list  the list.
     */
    inline
    void
    markdown_emit_list_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _list
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        const bool ordered = (_list.block_kind == K::ordered_list);
        const bool tight   = markdown_is_tight_helper(_list);

        _out << (ordered ? "<ol" : "<ul");
        if ( (ordered) &&
             (_list.list_start != 1) )
        {
            _out << " start=\"" << _list.list_start << '"';
        }

        _out << ">\n";
        for (std::size_t i = 0; i < _list.children.size(); ++i)
        {
            const DMarkdownDefaultNode* const child = _list.children[i].get();

            if (child == D_NULLPTR)
            {
                continue;
            }

            if ( (child->block_kind == K::list_item) ||
                 (child->block_kind == K::task_list_item) )
            {
                markdown_emit_item_html_helper(_out,
                                               *child,
                                               tight);
            }
            else
            {
                markdown_emit_block_html_helper(_out,
                                                *child);
            }
        }

        _out << (ordered ? "</ol>\n" : "</ul>\n");

        return;
    }

    /**
     * @brief Writes a table row in HTML, as GFM does: header cells as th, body
     *        cells as td, each with its column's alignment.
     *
     * @param[in,out] _out     the stream.
     * @param[in]     _table   the table.
     * @param[in]     _row     the row.
     * @param[in]     _header  true for the header's row.
     */
    inline
    void
    markdown_emit_row_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _table,
        const DMarkdownDefaultNode& _row,
        bool                        _header
    )
    {
        using A = ::djinterp::markdown::DMarkdownTableAlignment;

        const char* const cell = _header ? "th" : "td";
        std::size_t       column = 0;

        _out << "<tr>\n";
        for (std::size_t i = 0; i < _row.children.size(); ++i)
        {
            if (!_row.children[i])
            {
                continue;
            }

            const A align = (column < _table.column_alignments.size())
                                ? _table.column_alignments[column]
                                : A::none;
            _out << '<' << cell
                 << ( (align == A::left)   ? " align=\"left\""
                    : (align == A::center) ? " align=\"center\""
                    : (align == A::right)  ? " align=\"right\""
                    :                        "" )
                 << '>';
            markdown_emit_inlines_html_helper(_out,
                                              *_row.children[i]);
            _out << "</" << cell << ">\n";
            ++column;
        }

        _out << "</tr>\n";

        return;
    }

    /**
     * @brief Writes a table section's rows in HTML, or a row standing in the
     *        table itself.
     *
     * @param[in,out] _out      the stream.
     * @param[in]     _table    the table.
     * @param[in]     _section  the section, or the row.
     * @param[in]     _header   true for the header section.
     */
    inline
    void
    markdown_emit_rows_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _table,
        const DMarkdownDefaultNode& _section,
        bool                        _header
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        if (_section.block_kind == K::table_row)
        {
            markdown_emit_row_html_helper(_out,
                                          _table,
                                          _section,
                                          _header);

            return;
        }

        for (std::size_t i = 0; i < _section.children.size(); ++i)
        {
            if (_section.children[i])
            {
                markdown_emit_row_html_helper(_out,
                                              _table,
                                              *_section.children[i],
                                              _header);
            }
        }

        return;
    }

    /**
     * @brief Writes a table in HTML: its header section as thead, and its body
     *        section, with any row standing in the table, as tbody.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _table  the table.
     */
    inline
    void
    markdown_emit_table_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _table
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        _out << "<table>\n";
        for (std::size_t i = 0; i < _table.children.size(); ++i)
        {
            const DMarkdownDefaultNode* const part = _table.children[i].get();

            if (part == D_NULLPTR)
            {
                continue;
            }

            const bool header = (part->block_kind == K::table_header);
            _out << (header ? "<thead>\n" : "<tbody>\n");
            markdown_emit_rows_html_helper(_out,
                                           _table,
                                           *part,
                                           header);
            _out << (header ? "</thead>\n" : "</tbody>\n");
        }

        _out << "</table>\n";

        return;
    }

    /**
     * @brief Writes a code block in HTML, its language as a class.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the block.
     */
    inline
    void
    markdown_emit_code_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        _out << "<pre><code";
        if (!_node.language.empty())
        {
            _out << " class=\"language-";
            markdown_html_attr_escape_helper(_out,
                                             _node.language);
            _out << '"';
        }

        _out << '>';
        markdown_html_escape_helper(_out,
                                    _node.text);
        _out << "</code></pre>\n";

        return;
    }

    /**
     * @brief Writes a block subtree under HTML's emission rules, recursing into
     *        a container's children.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the block.
     */
    inline
    void
    markdown_emit_block_html_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        switch (_node.block_kind)
        {
            case K::heading_1: case K::heading_2: case K::heading_3:
            case K::heading_4: case K::heading_5: case K::heading_6:
            {
                const int lvl = heading_level_from_kind(_node.block_kind);
                _out << "<h" << lvl << '>';
                markdown_emit_inlines_html_helper(_out,
                                                  _node);
                _out << "</h" << lvl << ">\n";
                break;
            }
            case K::paragraph:
                _out << "<p>";
                markdown_emit_inlines_html_helper(_out,
                                                  _node);
                _out << "</p>\n";
                break;
            case K::thematic_break:
                _out << "<hr />\n";
                break;
            case K::indented_code_block:
            case K::fenced_code_block:
                markdown_emit_code_html_helper(_out,
                                               _node);
                break;
            case K::block_quote:
                _out << "<blockquote>\n";
                markdown_emit_blocks_html_helper(_out,
                                                 _node);
                _out << "</blockquote>\n";
                break;
            case K::ordered_list:
            case K::unordered_list:
                markdown_emit_list_html_helper(_out,
                                               _node);
                break;
            case K::list_item:
            case K::task_list_item:
                markdown_emit_item_html_helper(_out,
                                               _node,
                                               false);
                break;
            case K::table:
                markdown_emit_table_html_helper(_out,
                                                _node);
                break;
            case K::html_block:
            case K::raw_block:
                _out << _node.text;
                if ( (!_node.text.empty()) &&
                     (_node.text.back() != '\n') )
                {
                    _out << '\n';
                }

                break;
            case K::math_block:
                _out << "<div class=\"math display\">";
                markdown_html_escape_helper(_out,
                                            _node.text);
                _out << "</div>\n";
                break;
            default:
                // the document, and kinds with no element of their own
                markdown_emit_blocks_html_helper(_out,
                                                 _node);
                break;
        }

        return;
    }

    /// Markdown

    /**
     * @brief Writes a code span whose backticks outnumber any run of them
     *        inside it, padded with a space where the content starts or ends
     *        with a backtick, or both starts and ends with a space.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _code  the code.
     */
    inline
    void
    markdown_emit_code_span_md_helper(
        std::ostream&      _out,
        const std::string& _code
    )
    {
        const std::string fence(markdown_longest_run_helper(_code,
                                                            '`') + 1,
                                '`');
        const bool        blank = (_code.find_first_not_of(' ') ==
                                   std::string::npos);
        const bool        pad   = ( (!_code.empty()) &&
                                    ( (_code[0] == '`')                 ||
                                      (_code[_code.size() - 1] == '`')  ||
                                      ( (_code[0] == ' ')                 &&
                                        (_code[_code.size() - 1] == ' ')  &&
                                        (!blank) ) ) );

        _out << fence << (pad ? " " : "") << _code << (pad ? " " : "")
             << fence;

        return;
    }

    /**
     * @brief Writes a link's destination: as it is, or in angle brackets with
     *        '<', '>' and '\' escaped, where it is empty or holds a space, a
     *        parenthesis, an angle bracket or a backslash.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _url  the destination.
     */
    inline
    void
    markdown_emit_destination_md_helper(
        std::ostream&      _out,
        const std::string& _url
    )
    {
        if ( (!_url.empty()) &&
             (_url.find_first_of(" ()<>\\") == std::string::npos) )
        {
            _out << _url;

            return;
        }

        _out << '<';
        for (std::size_t i = 0; i < _url.size(); ++i)
        {
            const char c = _url[i];
            if ( (c == '<')  ||
                 (c == '>')  ||
                 (c == '\\') )
            {
                _out << '\\';
            }

            _out << c;
        }

        _out << '>';

        return;
    }

    /**
     * @brief Writes a link's title, if it has one, quoted, with '"' and '\'
     *        escaped.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _title  the title.
     */
    inline
    void
    markdown_emit_title_md_helper(
        std::ostream&      _out,
        const std::string& _title
    )
    {
        if (_title.empty())
        {
            return;
        }

        _out << " \"";
        for (std::size_t i = 0; i < _title.size(); ++i)
        {
            if ( (_title[i] == '"') ||
                 (_title[i] == '\\') )
            {
                _out << '\\';
            }

            _out << _title[i];
        }

        _out << '"';

        return;
    }

    /**
     * @brief Writes an inline subtree as Markdown that reads back the same.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the inline.
     */
    inline
    void
    markdown_emit_inline_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        using K = ::djinterp::markdown::DMarkdownInlineKind;

        const char* const mark = (_node.inline_kind == K::emphasis) ? "*"
                               : (_node.inline_kind == K::strong)   ? "**"
                               : (_node.inline_kind == K::strikethrough)
                                                                    ? "~~"
                               : (_node.inline_kind == K::link)     ? "["
                               :                                      D_NULLPTR;

        if (mark != D_NULLPTR)
        {
            _out << mark;
            for (std::size_t i = 0; i < _node.children.size(); ++i)
            {
                if (_node.children[i])
                {
                    markdown_emit_inline_md_helper(_out,
                                                   *_node.children[i]);
                }
            }

            if (_node.inline_kind != K::link)
            {
                _out << mark;

                return;
            }

            _out << "](";
            markdown_emit_destination_md_helper(_out,
                                                _node.url);
            markdown_emit_title_md_helper(_out,
                                          _node.title);
            _out << ')';

            return;
        }

        switch (_node.inline_kind)
        {
            case K::text:
                markdown_md_escape_helper(_out,
                                          _node.text);
                break;
            case K::soft_break:        _out << '\n';     break;
            case K::hard_break:        _out << "  \n";   break;
            case K::hard_line_break:   _out << "\\\n";   break;
            case K::code_span:
                markdown_emit_code_span_md_helper(_out,
                                                  _node.text);
                break;
            case K::image:
                _out << "![";
                markdown_md_escape_helper(_out,
                                          _node.alt_text);
                _out << "](";
                markdown_emit_destination_md_helper(_out,
                                                    _node.url);
                markdown_emit_title_md_helper(_out,
                                              _node.title);
                _out << ')';
                break;
            case K::autolink:
            case K::autolink_email:
                _out << '<' << _node.url << '>';
                break;
            case K::math_inline:
                _out << '$' << _node.text << '$';
                break;
            default:
                // html_inline, and kinds with no syntax of their own
                _out << _node.text;
                break;
        }

        return;
    }

    /**
     * @brief Writes a fenced code block whose fence outnumbers any run of its
     *        character in the code, so no line of the code can close it.
     *
     * @note A backtick fence becomes a tilde fence where the info string holds
     *       a backtick, which a backtick fence cannot carry.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the block.
     */
    inline
    void
    markdown_emit_fenced_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        const std::string& info   = (!_node.info_string.empty())
                                        ? _node.info_string
                                        : _node.language;
        const char         symbol =
            ( (_node.fence_char == '~') ||
              (info.find('`') != std::string::npos) ) ? '~' : '`';
        std::size_t        length = (_node.fence_length > 3)
                                        ? _node.fence_length
                                        : 3;
        const std::size_t  inside = markdown_longest_run_helper(_node.text,
                                                                symbol);

        if (inside >= length)
        {
            length = inside + 1;
        }

        const std::string fence(length,
                                symbol);

        _out << fence << info << '\n' << _node.text;
        if ( (!_node.text.empty()) &&
             (_node.text.back() != '\n') )
        {
            _out << '\n';
        }

        _out << fence << "\n\n";

        return;
    }

    /**
     * @brief Writes text a line at a time, each line after a prefix.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _text   the text.
     * @param[in]     _first  the first line's prefix.
     * @param[in]     _rest   each later line's, where the line is not empty.
     * @param[in]     _blank  an empty line's.
     */
    inline
    void
    markdown_emit_prefixed_md_helper(
        std::ostream&      _out,
        const std::string& _text,
        const std::string& _first,
        const std::string& _rest,
        const std::string& _blank
    )
    {
        std::size_t start = 0;

        for (;;)
        {
            const std::size_t nl   = _text.find('\n',
                                                start);
            const std::string line = _text.substr(start,
                                                  (nl == std::string::npos)
                                                      ? std::string::npos
                                                      : (nl - start));

            _out << ( (start == 0)   ? _first
                    : line.empty()   ? _blank
                    :                  _rest )
                 << line << '\n';
            if (nl == std::string::npos)
            {
                break;
            }

            start = nl + 1;
        }

        return;
    }

    /**
     * @brief Declares the Markdown block emitter ahead of its definition, as
     *        blocks nest.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the block.
     * @param[in]     _pipe  true to write a table as a pipe table where it can
     *                       be one.
     */
    void
    markdown_emit_block_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node,
        bool                        _pipe
    );

    /**
     * @brief Writes a node's inline children as Markdown.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the node.
     */
    inline
    void
    markdown_emit_inlines_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            if (_node.children[i])
            {
                markdown_emit_inline_md_helper(_out,
                                               *_node.children[i]);
            }
        }

        return;
    }

    /**
     * @brief Gives an unordered list's bullet: its first item's, where that is
     *        '-', '+' or '*'; CommonMark gives a list one bullet, so the first
     *        item's is every item's.
     *
     * @param[in] _list  the list.
     * @return the bullet; '-' otherwise.
     */
    inline
    char
    markdown_list_bullet_helper(
        const DMarkdownDefaultNode& _list
    )
    {
        for (std::size_t i = 0; i < _list.children.size(); ++i)
        {
            if (_list.children[i])
            {
                const char c = _list.children[i]->list_bullet;

                return ( (c == '+') ||
                         (c == '*') ) ? c : '-';
            }
        }

        return '-';
    }

    /**
     * @brief Declares the Markdown list emitter ahead of its definition, as
     *        lists nest.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _list  the list.
     * @param[in]     _mark  the bullet or the number's delimiter.
     * @param[in]     _pipe  true to write tables as pipe tables where they can
     *                       be.
     */
    void
    markdown_emit_list_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _list,
        char                        _mark,
        bool                        _pipe
    );

    /**
     * @brief Renders a container's blocks as Markdown, a text each, as
     *        CommonMark would read them back.
     *
     * @note A list straight after a list of its kind takes the other marker,
     *       '*' or '-', ')' or '.', so the two stay two lists; an indented code
     *       block after a list is preceded by cmark's "<!-- end list -->", so
     *       it does not join the list's last item.
     *
     * @param[in] _node  the container.
     * @param[in] _pipe  how a table is written, as
     *                   markdown_emit_table_md_helper says.
     * @return the blocks' texts.
     */
    inline
    std::vector<std::string>
    markdown_render_children_md_helper(
        const DMarkdownDefaultNode& _node,
        bool                        _pipe
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        std::vector<std::string>    out;
        const DMarkdownDefaultNode* previous = D_NULLPTR;
        char                        bullet   = 0;
        char                        delim    = 0;

        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            const DMarkdownDefaultNode* const child = _node.children[i].get();
            std::ostringstream                one;

            if (child == D_NULLPTR)
            {
                continue;
            }

            const bool after = ( (previous != D_NULLPTR) &&
                                 (previous->block_kind == child->block_kind) );
            if (child->block_kind == K::unordered_list)
            {
                const char first = markdown_list_bullet_helper(*child);
                bullet = ( (after) &&
                           (first == bullet) ) ? ((first == '-') ? '*' : '-')
                                               : first;
                markdown_emit_list_md_helper(one,
                                             *child,
                                             bullet,
                                             _pipe);
            }
            else if (child->block_kind == K::ordered_list)
            {
                delim = ( (after) &&
                          (delim == '.') ) ? ')' : '.';
                markdown_emit_list_md_helper(one,
                                             *child,
                                             delim,
                                             _pipe);
            }
            else
            {
                if ( (child->block_kind == K::indented_code_block)  &&
                     (previous != D_NULLPTR)                        &&
                     (is_list_block_kind(previous->block_kind)) )
                {
                    out.push_back("<!-- end list -->\n\n");
                }

                markdown_emit_block_md_helper(one,
                                              *child,
                                              _pipe);
            }

            out.push_back(one.str());
            previous = child;
        }

        return out;
    }

    /**
     * @brief Writes one list item: its marker, a task's box, and its blocks,
     *        every later line indented to the content's column so it stays in
     *        the item.
     *
     * @note In a tight list each block follows the one before it on the next
     *       line; in a loose one, after a blank line.
     *
     * @param[in,out] _out     the stream.
     * @param[in]     _item    the item.
     * @param[in]     _marker  its marker.
     * @param[in]     _tight   true in a tight list.
     * @param[in]     _pipe    true to write tables as pipe tables where they
     *                         can be.
     */
    inline
    void
    markdown_emit_item_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _item,
        const std::string&          _marker,
        bool                        _tight,
        bool                        _pipe
    )
    {
        const std::vector<std::string> blocks =
            markdown_render_children_md_helper(_item,
                                               _pipe);
        std::string                    body;

        for (std::size_t i = 0; i < blocks.size(); ++i)
        {
            if (i > 0)
            {
                body += _tight ? "\n" : "\n\n";
            }

            body += markdown_trim_newlines_helper(blocks[i]);
        }

        std::string first = _marker;
        if (_item.is_task)
        {
            first += _item.task_checked ? "[x] " : "[ ] ";
        }

        markdown_emit_prefixed_md_helper(_out,
                                         body,
                                         first,
                                         std::string(_marker.size(),
                                                     ' '),
                                         "");

        return;
    }

    /**
     * @brief Writes a list's items, each with its marker: an ordered list's
     *        numbers, from its start, with a delimiter, or every item with a
     *        bullet. A loose list puts a blank line between items, and every
     *        list ends with one.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _list  the list.
     * @param[in]     _mark  the delimiter, or the bullet.
     * @param[in]     _pipe  true to write tables as pipe tables where they can
     *                       be.
     */
    inline
    void
    markdown_emit_list_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _list,
        char                        _mark,
        bool                        _pipe
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        const bool ordered = (_list.block_kind == K::ordered_list);
        const bool tight   = markdown_is_tight_helper(_list);
        long       number  = (_list.list_start > 0) ? _list.list_start : 0;
        bool       first   = true;

        for (std::size_t i = 0; i < _list.children.size(); ++i)
        {
            const DMarkdownDefaultNode* const item = _list.children[i].get();

            if (item == D_NULLPTR)
            {
                continue;
            }

            if ( (!first) &&
                 (!tight) )
            {
                _out << '\n';
            }

            markdown_emit_item_md_helper(
                _out,
                *item,
                ordered ? (std::to_string(number++) + _mark + ' ')
                        : (std::string(1,
                                       _mark) + ' '),
                tight,
                _pipe);
            first = false;
        }

        _out << '\n';

        return;
    }

    /// tables

    /**
     * @brief Gathers a table's rows in the order a pipe table needs: its
     *        header's one row first, then each body's rows and each row
     *        standing in the table.
     *
     * @param[in]  _table  the table.
     * @param[out] _rows   the rows.
     * @return false for any other shape: no header, two, a header of more or
     *         fewer than one row, or a row before the header.
     */
    inline
    bool
    markdown_table_rows_md_helper(
        const DMarkdownDefaultNode&               _table,
        std::vector<const DMarkdownDefaultNode*>& _rows
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        _rows.clear();
        for (std::size_t i = 0; i < _table.children.size(); ++i)
        {
            const DMarkdownDefaultNode* const part = _table.children[i].get();
            const std::size_t                 had  = _rows.size();

            if (part == D_NULLPTR)
            {
                continue;
            }

            if ( (part->block_kind == K::table_row) ||
                 (part->block_kind == K::table_header) )
            {
                if ( (part->block_kind == K::table_header) == (had != 0u) )
                {
                    return false;
                }
            }

            if (part->block_kind == K::table_row)
            {
                _rows.push_back(part);
                continue;
            }

            for (std::size_t j = 0; j < part->children.size(); ++j)
            {
                if (part->children[j])
                {
                    _rows.push_back(part->children[j].get());
                }
            }

            if ( (part->block_kind == K::table_header) &&
                 (_rows.size() != 1u) )
            {
                return false;
            }

            if ( (had == 0u) &&
                 (part->block_kind != K::table_header) )
            {
                return false;
            }
        }

        return !_rows.empty();
    }

    /**
     * @brief Writes one cell's inlines as a pipe table does, on one line,
     *        escaping every '|' that would end the cell: one in a code span, a
     *        destination or HTML, which the text's escaping does not reach.
     *
     * @note A '|' after an odd run of backslashes is escaped already.
     *
     * @param[in]  _cell  the cell.
     * @param[out] _text  the cell's text.
     * @return false for a cell holding a line break, which a pipe table cannot.
     */
    inline
    bool
    markdown_table_cell_md_helper(
        const DMarkdownDefaultNode& _cell,
        std::string&                _text
    )
    {
        std::ostringstream one;
        std::size_t        slashes = 0;

        markdown_emit_inlines_md_helper(one,
                                        _cell);
        const std::string written = one.str();

        _text.clear();
        for (std::size_t i = 0; i < written.size(); ++i)
        {
            const char c = written[i];

            if ( (c == '\n') ||
                 (c == '\r') )
            {
                return false;
            }

            if ( (c == '|') &&
                 ((slashes % 2u) == 0u) )
            {
                _text += '\\';
            }

            slashes = (c == '\\') ? (slashes + 1u) : 0u;
            _text  += c;
        }

        return true;
    }

    /**
     * @brief Writes one row of a pipe table, its own cells then empty ones to
     *        the width.
     *
     * @param[in,out] _out      the stream.
     * @param[in]     _cells    the cells.
     * @param[in]     _columns  the table's width.
     */
    inline
    void
    markdown_emit_table_row_md_helper(
        std::ostream&                   _out,
        const std::vector<std::string>& _cells,
        std::size_t                     _columns
    )
    {
        _out << '|';
        for (std::size_t i = 0; i < _columns; ++i)
        {
            _out << ' ' << ((i < _cells.size()) ? _cells[i] : "") << " |";
        }

        _out << '\n';

        return;
    }

    /**
     * @brief Writes a table: with `_pipe`, a pipe table where one can hold it,
     *        its header row, a delimiter row with each column's alignment, then
     *        its rows, a short one filled with empty cells; otherwise an HTML
     *        table, which CommonMark keeps as a block. A blank line ends it.
     *
     * @note A table a pipe table cannot hold is one the two helpers above
     *       refuse, or one with a row wider than its header.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _table  the table.
     * @param[in]     _pipe   true for a pipe table where it can be one.
     */
    inline
    void
    markdown_emit_table_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _table,
        bool                        _pipe
    )
    {
        using A = ::djinterp::markdown::DMarkdownTableAlignment;

        std::vector<const DMarkdownDefaultNode*> rows;
        std::vector<std::vector<std::string>>    cells;
        bool ok = ( (_pipe) &&
                    (markdown_table_rows_md_helper(_table,
                                                   rows)) );

        // every cell written first: one that can't be refuses them all
        for (std::size_t r = 0;
             ( (ok) &&
               (r < rows.size()) );
             ++r)
        {
            cells.push_back(std::vector<std::string>());
            for (std::size_t c = 0;
                 ( (ok) &&
                   (c < rows[r]->children.size()) );
                 ++c)
            {
                if (rows[r]->children[c])
                {
                    cells[r].push_back(std::string());
                    ok = markdown_table_cell_md_helper(*rows[r]->children[c],
                                                       cells[r].back());
                }
            }

            ok = ( (ok)                 &&
                   (!cells[0].empty())  &&
                   (cells[r].size() <= cells[0].size()) );
        }

        if (!ok)
        {
            markdown_emit_table_html_helper(_out,
                                            _table);
            _out << '\n';

            return;
        }

        const std::size_t columns = cells[0].size();

        markdown_emit_table_row_md_helper(_out,
                                          cells[0],
                                          columns);
        _out << '|';
        for (std::size_t c = 0; c < columns; ++c)
        {
            const A align = (c < _table.column_alignments.size())
                                ? _table.column_alignments[c]
                                : A::none;
            _out << ( (align == A::left)   ? " :--- |"
                    : (align == A::center) ? " :---: |"
                    : (align == A::right)  ? " ---: |"
                    :                        " --- |" );
        }

        _out << '\n';
        for (std::size_t r = 1; r < cells.size(); ++r)
        {
            markdown_emit_table_row_md_helper(_out,
                                              cells[r],
                                              columns);
        }

        _out << '\n';

        return;
    }

    /**
     * @brief Joins what a container's blocks are written as.
     *
     * @param[in] _node  the container.
     * @param[in] _pipe  how a table is written, as
     *                   markdown_emit_table_md_helper says.
     * @return the blocks' texts, one after another.
     */
    inline
    std::string
    markdown_join_children_md_helper(
        const DMarkdownDefaultNode& _node,
        bool                        _pipe
    )
    {
        std::string joined;

        for (const std::string& block :
             markdown_render_children_md_helper(_node,
                                                _pipe))
        {
            joined += block;
        }

        return joined;
    }

    /**
     * @brief Writes a block subtree as Markdown that reads back the same.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the block.
     * @param[in]     _pipe  true to write a table as a pipe table where it can
     *                       be one, else as HTML.
     */
    inline
    void
    markdown_emit_block_md_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node,
        bool                        _pipe
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        switch (_node.block_kind)
        {
            case K::heading_1: case K::heading_2: case K::heading_3:
            case K::heading_4: case K::heading_5: case K::heading_6:
                _out << std::string(
                    static_cast<std::size_t>(
                        heading_level_from_kind(_node.block_kind)),
                    '#')
                     << ' ';
                markdown_emit_inlines_md_helper(_out,
                                                _node);
                _out << "\n\n";
                break;
            case K::paragraph:
                markdown_emit_inlines_md_helper(_out,
                                                _node);
                _out << "\n\n";
                break;
            case K::thematic_break:
                _out << "***\n\n";
                break;
            case K::fenced_code_block:
                markdown_emit_fenced_md_helper(_out,
                                               _node);
                break;
            case K::indented_code_block:
                markdown_emit_prefixed_md_helper(
                    _out,
                    markdown_trim_newlines_helper(_node.text),
                    "    ",
                    "    ",
                    "");
                _out << '\n';
                break;
            case K::block_quote:
                markdown_emit_prefixed_md_helper(
                    _out,
                    markdown_trim_newlines_helper(
                        markdown_join_children_md_helper(_node,
                                                         _pipe)),
                    "> ",
                    "> ",
                    ">");
                _out << '\n';
                break;
            case K::ordered_list:
                markdown_emit_list_md_helper(_out,
                                             _node,
                                             '.',
                                             _pipe);
                break;
            case K::unordered_list:
                markdown_emit_list_md_helper(_out,
                                             _node,
                                             markdown_list_bullet_helper(_node),
                                             _pipe);
                break;
            case K::list_item:
            case K::task_list_item:
                markdown_emit_item_md_helper(_out,
                                             _node,
                                             "- ",
                                             true,
                                             _pipe);
                break;
            case K::table:
                markdown_emit_table_md_helper(_out,
                                              _node,
                                              _pipe);
                break;
            case K::html_block:
            case K::raw_block:
                _out << markdown_trim_newlines_helper(_node.text) << "\n\n";
                break;
            case K::math_block:
                _out << "$$\n" << markdown_trim_newlines_helper(_node.text)
                     << "\n$$\n\n";
                break;
            default:
                // the document, and kinds with no syntax of their own
                _out << markdown_join_children_md_helper(_node,
                                                         _pipe);
                break;
        }

        return;
    }

    /// plain text

    /**
     * @brief Writes a subtree's text with all formatting stripped: an image as
     *        its alternative text, an autolink as its address.
     *
     * @note A block's text ends its line; a table's cells are separated by
     *       tabs, and its rows end their lines.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the node.
     */
    inline
    void
    markdown_emit_block_plaintext_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        using K = ::djinterp::markdown::DMarkdownBlockKind;

        using I = ::djinterp::markdown::DMarkdownInlineKind;

        const bool row = ( (_node.is_block) &&
                           (_node.block_kind == K::table_row) );
        const I    ik  = _node.inline_kind;

        _out << _node.text;
        if ( (!_node.is_block) &&
             (ik == I::image) )
        {
            _out << _node.alt_text;
        }
        else if ( (!_node.is_block) &&
                  ( (ik == I::autolink) ||
                    (ik == I::autolink_email) ) )
        {
            _out << _node.url;
        }

        for (std::size_t i = 0, cells = 0; i < _node.children.size(); ++i)
        {
            if (!_node.children[i])
            {
                continue;
            }

            if ( (row) &&
                 (cells++ > 0) )
            {
                _out << '\t';
            }

            markdown_emit_block_plaintext_helper(_out,
                                                 *_node.children[i]);
        }

        if (!_node.is_block)
        {
            return;
        }

        // a code block's text ends its own last line
        const K    k     = _node.block_kind;
        const bool ended = ( (!_node.text.empty()) &&
                             (_node.text[_node.text.size() - 1] == '\n') );
        if ( (k == K::paragraph)         ||
             (is_heading_block_kind(k))  ||
             (k == K::thematic_break)    ||
             (k == K::table_row)         ||
             ( (is_code_block_kind(k)) &&
               (!ended) ) )
        {
            _out << '\n';
        }

        return;
    }

    /// CommonMark XML

    /**
     * @brief Writes XML character data or an attribute's value, with '&', '<',
     *        '>' and '"' as entities.
     *
     * @param[in,out] _out  the stream.
     * @param[in]     _in   the text.
     */
    inline
    void
    markdown_xml_escape_helper(
        std::ostream&      _out,
        const std::string& _in
    )
    {
        for (std::size_t i = 0; i < _in.size(); ++i)
        {
            switch (_in[i])
            {
                case '&':  _out << "&amp;";  break;
                case '<':  _out << "&lt;";   break;
                case '>':  _out << "&gt;";   break;
                case '"':  _out << "&quot;"; break;
                default:   _out << _in[i];   break;
            }
        }

        return;
    }

    /**
     * @brief Gives a node's element name in CommonMark's XML: cmark's names for
     *        CommonMark's kinds, and the kind's own name for an extension, such
     *        as table, table_row, strikethrough or math_inline.
     *
     * @param[in] _node  the node.
     * @return the name.
     */
    inline
    const char*
    markdown_xml_name_helper(
        const DMarkdownDefaultNode& _node
    )
    {
        using B = ::djinterp::markdown::DMarkdownBlockKind;
        using I = ::djinterp::markdown::DMarkdownInlineKind;

        if (_node.is_block)
        {
            const B k = _node.block_kind;

            return (k == B::document)            ? "document"
                 : is_heading_block_kind(k)      ? "heading"
                 : (k == B::paragraph)           ? "paragraph"
                 : (k == B::thematic_break)      ? "thematic_break"
                 : ( (is_code_block_kind(k)) &&
                     (k != B::math_block) )
                                                 ? "code_block"
                 : (k == B::block_quote)         ? "block_quote"
                 : is_list_block_kind(k)         ? "list"
                 : is_list_item_block_kind(k)    ? "item"
                 : (k == B::html_block)          ? "html_block"
                 : (k == B::table)               ? "table"
                 : (k == B::table_header)        ? "table_header"
                 : (k == B::table_body)          ? "table_body"
                 : (k == B::table_row)           ? "table_row"
                 : (k == B::table_cell)          ? "table_cell"
                 : (k == B::math_block)          ? "math_block"
                 :                                 "custom_block";
        }

        const I k = _node.inline_kind;

        return (k == I::text)            ? "text"
             : (k == I::soft_break)      ? "softbreak"
             : is_break_inline_kind(k)   ? "linebreak"
             : (k == I::emphasis)        ? "emph"
             : (k == I::strong)          ? "strong"
             : (k == I::strikethrough)   ? "strikethrough"
             : (k == I::code_span)       ? "code"
             : is_link_inline_kind(k)    ? "link"
             : (k == I::image)           ? "image"
             : (k == I::html_inline)     ? "html_inline"
             : (k == I::math_inline)     ? "math_inline"
             :                             "custom_inline";
    }

    /**
     * @brief Writes a node's attributes in CommonMark's XML: a heading's level;
     *        a list's type, start, delimiter and tightness; a code block's
     *        info; a link's or an image's destination and title; a task item's
     *        state.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the node.
     */
    inline
    void
    markdown_emit_xml_attributes_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node
    )
    {
        using B = ::djinterp::markdown::DMarkdownBlockKind;
        using I = ::djinterp::markdown::DMarkdownInlineKind;

        if (!_node.is_block)
        {
            const I k = _node.inline_kind;
            if ( (is_link_inline_kind(k)) ||
                 (k == I::image) )
            {
                _out << " destination=\""
                     << ((k == I::autolink_email) ? "mailto:" : "");
                markdown_xml_escape_helper(_out,
                                           _node.url);
                _out << "\" title=\"";
                markdown_xml_escape_helper(_out,
                                           _node.title);
                _out << '"';
            }

            return;
        }

        const B k = _node.block_kind;
        if (k == B::document)
        {
            _out << " xmlns=\"http://commonmark.org/xml/1.0\"";
        }
        else if (is_heading_block_kind(k))
        {
            _out << " level=\"" << heading_level_from_kind(k) << '"';
        }
        else if (is_list_block_kind(k))
        {
            if (k == B::ordered_list)
            {
                _out << " type=\"ordered\" start=\"" << _node.list_start
                     << "\" delim=\"period\"";
            }
            else
            {
                _out << " type=\"bullet\"";
            }

            _out << " tight=\""
                 << (markdown_is_tight_helper(_node) ? "true" : "false")
                 << '"';
        }
        else if ( (is_code_block_kind(k))  &&
                  (k != B::math_block)     &&
                  ( (!_node.info_string.empty()) ||
                    (!_node.language.empty()) ) )
        {
            _out << " info=\"";
            markdown_xml_escape_helper(
                _out,
                (!_node.info_string.empty()) ? _node.info_string
                                             : _node.language);
            _out << '"';
        }
        else if (_node.is_task)
        {
            _out << " task=\"" << (_node.task_checked ? "checked" : "open")
                 << '"';
        }

        return;
    }

    /**
     * @brief Gives the text a node carries in CommonMark's XML as its character
     *        data.
     *
     * @param[in] _node  the node.
     * @return the text, or null for a node whose children are its content.
     */
    inline
    const std::string*
    markdown_xml_literal_helper(
        const DMarkdownDefaultNode& _node
    )
    {
        using I = ::djinterp::markdown::DMarkdownInlineKind;

        if (_node.is_block)
        {
            const unsigned raw = ::djinterp::markdown::mbc_code |
                                 ::djinterp::markdown::mbc_raw;

            return ((markdown_category_for_block_kind(_node.block_kind) & raw)
                    != 0u)
                       ? &_node.text
                       : D_NULLPTR;
        }

        const I k = _node.inline_kind;
        if ( (k == I::autolink) ||
             (k == I::autolink_email) )
        {
            return &_node.url;
        }

        return ( (k == I::image)                ||
                 (is_container_inline_kind(k))  ||
                 (is_break_inline_kind(k)) ) ? D_NULLPTR : &_node.text;
    }

    /**
     * @brief Writes a node and its subtree in CommonMark's XML, indented two
     *        spaces a level as cmark writes it.
     *
     * @note A node's text is kept as it is, under xml:space="preserve"; an
     *       autolink's address and an image's alternative text are written as
     *       text children.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _node   the node.
     * @param[in]     _depth  its depth.
     */
    inline
    void
    markdown_emit_block_xml_helper(
        std::ostream&               _out,
        const DMarkdownDefaultNode& _node,
        std::size_t                 _depth
    )
    {
        using I = ::djinterp::markdown::DMarkdownInlineKind;

        const std::string        indent(2 * _depth,
                                        ' ');
        const char* const        name    = markdown_xml_name_helper(_node);
        const std::string* const literal = markdown_xml_literal_helper(_node);
        const bool               auto_ =
            ( (!_node.is_block) &&
              ( (_node.inline_kind == I::autolink) ||
                (_node.inline_kind == I::autolink_email) ) );
        const bool               image   = ( (!_node.is_block) &&
                                             (_node.inline_kind == I::image) );

        _out << indent << '<' << name;
        markdown_emit_xml_attributes_helper(_out,
                                            _node);
        if ( (literal != D_NULLPTR) &&
             (!auto_) )
        {
            _out << " xml:space=\"preserve\">";
            markdown_xml_escape_helper(_out,
                                       *literal);
            _out << "</" << name << ">\n";

            return;
        }

        if ( (!auto_)  &&
             (!image)  &&
             (_node.children.empty()) )
        {
            _out << " />\n";

            return;
        }

        _out << ">\n";
        if ( (auto_) ||
             ( (image) &&
               (!_node.alt_text.empty()) ) )
        {
            _out << indent << "  <text xml:space=\"preserve\">";
            markdown_xml_escape_helper(_out,
                                       auto_ ? _node.url : _node.alt_text);
            _out << "</text>\n";
        }

        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            if (_node.children[i])
            {
                markdown_emit_block_xml_helper(_out,
                                               *_node.children[i],
                                               _depth + 1);
            }
        }

        _out << indent << "</" << name << ">\n";

        return;
    }

NS_END  // internal
NS_MARKDOWN


//==============================================================================
// 5.  DOCUMENTS (DMarkdownDocument<Backend>)
//==============================================================================

// DMarkdownDocument
//   class: facade over the backend's storage document type plus
// flavor metadata. Owns the storage by value and exposes the
// four render targets.
template<typename Backend>
class DMarkdownDocument
{
public:
    using backend_type  = Backend;
    using document_type = typename Backend::document_type;
    using node_type     = typename Backend::block_type;
    using block_facade  = DMarkdownBlock<Backend>;

    /// constructors

    /**
     * @brief Constructs an empty document, through the backend's factory.
     */
    DMarkdownDocument()
        : m_doc(Backend::make_markdown_document())
    {}

    /**
     * @brief Constructs an empty document of a flavour.
     *
     * @param[in] _flavor  the flavour.
     */
    explicit
    DMarkdownDocument(
        DMarkdownFlavor _flavor
    )
        : m_doc(Backend::make_markdown_document())
    {
        m_doc.flavor = _flavor;
    }

    /**
     * @brief Constructs a document over a storage document already built.
     *
     * @param[in] _doc  the storage document, taken over.
     */
    explicit
    DMarkdownDocument(
        document_type&& _doc
    )
        : m_doc(std::move(_doc))
    {}

    /// flavor

    /**
     * @brief Gives the document's flavour.
     *
     * @return the flavour.
     */
    DMarkdownFlavor flavor() const
    {
        return m_doc.flavor;
    }

    /**
     * @brief Gives the document's flavour, as flavor() does.
     *
     * @return the flavour.
     */
    DMarkdownFlavor get_flavor() const
    {
        return m_doc.flavor;
    }

    /**
     * @brief Sets the document's flavour.
     *
     * @param[in] _flavor  the flavour.
     */
    void set_flavor(
        DMarkdownFlavor _flavor
    )
    {
        m_doc.flavor = _flavor;

        return;
    }

    /// table form

    /**
     * @brief Gives how render_to_markdown writes a table.
     *
     * @return the form; D_CFG_MARKDOWN_TABLES's for a new document.
     */
    DMarkdownTableForm table_form() const
    {
        return m_table_form;
    }

    /**
     * @brief Sets how render_to_markdown writes a table: a pipe table where the
     *        flavour has them, by_flavor, or one form whatever the flavour.
     *
     * @param[in] _form  the form.
     */
    void set_table_form(
        DMarkdownTableForm _form
    )
    {
        m_table_form = _form;

        return;
    }

    /**
     * @brief Tells whether render_to_markdown writes a pipe table, for a table
     *        one can hold: the form says pipe, or by_flavor and the flavour has
     *        them.
     *
     * @return true if it does.
     */
    bool writes_pipe_tables() const
    {
        return ( (m_table_form == DMarkdownTableForm::pipe) ||
                 ( (m_table_form == DMarkdownTableForm::by_flavor) &&
                   (markdown_flavor_has_pipe_tables(m_doc.flavor)) ) );
    }

    /// root access

    /**
     * @brief Gives a facade over the document's root block.
     *
     * @return the facade.
     */
    block_facade root_block() const
    {
        return block_facade(m_doc.root.get());
    }

    /**
     * @brief Gives the storage document, read-only.
     *
     * @return the document.
     */
    const document_type& backend_document() const
    {
        return m_doc;
    }

    /// rendering

    /**
     * @brief Writes the document as Markdown that reads back the same under
     *        CommonMark; a GFM or Pandoc extension falls back to CommonMark's
     *        equivalent where it can. A table is a pipe table or HTML, as
     *        table_form says.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_markdown(
        std::ostream& _out
    ) const
    {
        if (m_doc.root)
        {
            ::djinterp::internal::markdown_emit_block_md_helper(
                                      _out,
                                      *m_doc.root,
                                      this->writes_pipe_tables());
        }

        return;
    }

    /**
     * @brief Writes the document as Markdown to a string.
     *
     * @return the Markdown.
     */
    DMarkdownString render_to_markdown() const
    {
        std::ostringstream  oss;
        this->render_to_markdown(oss);

        return oss.str();
    }

    /**
     * @brief Writes the document as an HTML5 fragment.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_html(
        std::ostream& _out
    ) const
    {
        if (m_doc.root)
        {
            ::djinterp::internal::markdown_emit_block_html_helper(_out,
                                                                  *m_doc.root);
        }

        return;
    }

    /**
     * @brief Writes the document as an HTML5 fragment to a string.
     *
     * @return the HTML.
     */
    DMarkdownString render_to_html() const
    {
        std::ostringstream  oss;
        this->render_to_html(oss);

        return oss.str();
    }

    /**
     * @brief Writes the document with all formatting stripped.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_plaintext(
        std::ostream& _out
    ) const
    {
        if (m_doc.root)
        {
            ::djinterp::internal::markdown_emit_block_plaintext_helper(
                                      _out,
                                      *m_doc.root);
        }

        return;
    }

    /**
     * @brief Writes the document with all formatting stripped, to a string.
     *
     * @return the text.
     */
    DMarkdownString render_to_plaintext() const
    {
        std::ostringstream  oss;
        this->render_to_plaintext(oss);

        return oss.str();
    }

    /**
     * @brief Writes the document in CommonMark's XML, as cmark writes it: an
     *        element a node, indented two spaces a level, text kept as it is.
     *
     * @note A kind CommonMark lacks is written under its own name: table,
     *       strikethrough, math_inline and the like.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_xml(
        std::ostream& _out
    ) const
    {
        _out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
             << "<!DOCTYPE document SYSTEM \"CommonMark.dtd\">\n";
        if (m_doc.root)
        {
            ::djinterp::internal::markdown_emit_block_xml_helper(_out,
                                                                 *m_doc.root,
                                                                 0);
        }

        return;
    }

    /**
     * @brief Writes the document in CommonMark's XML, to a string.
     *
     * @return the XML.
     */
    DMarkdownString render_to_xml() const
    {
        std::ostringstream  oss;
        this->render_to_xml(oss);

        return oss.str();
    }

private:
    // m_doc
    //   field: backend storage document, held by value.
    document_type       m_doc;
    // m_table_form
    //   field: how render_to_markdown writes a table.
    DMarkdownTableForm  m_table_form = static_cast<DMarkdownTableForm>(
                            D_CFG_NORM(D_CFG_MARKDOWN_TABLES));
};


//==============================================================================
// 6.  THE DEFAULT BACKEND (DMarkdownDefaultBackend)
//==============================================================================

// DMarkdownDefaultBackend
//   struct: bundled in-memory backend for the markdown facades.
// Uses a single underlying storage type for both blocks and
// inlines (`internal::DMarkdownDefaultNode`) carrying both
// kind discriminators plus the union of all per-kind fields.
struct DMarkdownDefaultBackend
{
    using markdown_backend_tag =
        ::djinterp::markdown::DMarkdownDefaultBackendTag;

    using block_type    = ::djinterp::internal::DMarkdownDefaultNode;
    using inline_type   = ::djinterp::internal::DMarkdownDefaultNode;
    using document_type = ::djinterp::internal::DMarkdownDefaultDocument;

    /**
     * @brief Makes an empty storage document, with a root `document` block
     *        ready for children.
     *
     * @return the document.
     */
    static
    document_type make_markdown_document()
    {
        document_type   d;
        d.flavor = DMarkdownFlavor::commonmark;
        std::unique_ptr<block_type> root(new block_type);
        root->is_block   = true;
        root->block_kind = DMarkdownBlockKind::document;
        d.root           = std::move(root);

        return d;
    }
};


//==============================================================================
// 7.  FREE HELPERS / FACTORIES
//==============================================================================

/**
 * @brief Makes an empty document facade for a backend.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _flavor  the flavour.
 * @return the document.
 */
template<typename Backend>
inline
DMarkdownDocument<Backend>
make_markdown_document(
    DMarkdownFlavor _flavor = DMarkdownFlavor::commonmark
)
{
    return DMarkdownDocument<Backend>(_flavor);
}

/**
 * @brief Makes a free paragraph.
 *
 * @note Like every factory below, it gives the node in a handle,
 *       DMarkdownDetachedBlock, or DMarkdownDetachedInline for an inline, which
 *       frees it unless add_block or add_inline takes it; get() gives its
 *       facade, to build under it first.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_paragraph()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block   = true;
    n->block_kind = DMarkdownBlockKind::paragraph;

    return made;
}

/**
 * @brief Makes a free heading.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _level   the level, clamped to 1 to 6.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_heading(
    int _level
)
{
    if (_level < 1)
    {
        _level = 1;
    }

    if (_level > 6)
    {
        _level = 6;
    }

    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block      = true;
    n->block_kind    = heading_kind_from_level(_level);
    n->heading_level = _level;

    return made;
}

/**
 * @brief Makes a free fenced code block.
 *
 * @tparam    Backend    the document's backend.
 * @param[in] _code      the code.
 * @param[in] _language  its language; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_fenced_code_block(
    const DMarkdownString& _code,
    const DMarkdownString& _language = DMarkdownString()
)
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = true;
    n->block_kind  = DMarkdownBlockKind::fenced_code_block;
    n->text        = _code;
    n->language    = _language;
    n->info_string = _language;

    return made;
}

/**
 * @brief Makes a free thematic break.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_thematic_break()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block   = true;
    n->block_kind = DMarkdownBlockKind::thematic_break;

    return made;
}

/**
 * @brief Makes a free block quote.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_block_quote()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block   = true;
    n->block_kind = DMarkdownBlockKind::block_quote;

    return made;
}

/**
 * @brief Makes a free list.
 *
 * @tparam    Backend   the document's backend.
 * @param[in] _ordered  true for an ordered list.
 * @param[in] _start    an ordered list's first number.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_list(
    bool _ordered = false,
    int  _start = 1
)
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block     = true;
    n->block_kind   = _ordered ? DMarkdownBlockKind::ordered_list
                               : DMarkdownBlockKind::unordered_list;
    n->list_ordered = _ordered;
    n->list_start   = _start;

    return made;
}

/**
 * @brief Makes a free list item.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_list_item()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = true;
    n->block_kind  = DMarkdownBlockKind::list_item;
    n->list_bullet = D_MARKDOWN_DEFAULT_BULLET;

    return made;
}

/**
 * @brief Makes a free GFM table, whose children are a header, from
 *        make_table_header, then a body, from make_table_body, each holding
 *        rows.
 *
 * @tparam    Backend      the document's backend.
 * @param[in] _alignments  an alignment for each column, from the first; a
 *                         column past the last given is unaligned.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_table(
    const std::vector<DMarkdownTableAlignment>& _alignments =
        std::vector<DMarkdownTableAlignment>()
)
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block          = true;
    n->block_kind        = DMarkdownBlockKind::table;
    n->column_alignments = _alignments;

    return made;
}

/**
 * @brief Makes a free table header: the section holding a table's first row,
 *        whose cells head their columns.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_table_header()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block   = true;
    n->block_kind = DMarkdownBlockKind::table_header;

    return made;
}

/**
 * @brief Makes a free table body: the section holding a table's other rows.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_table_body()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block   = true;
    n->block_kind = DMarkdownBlockKind::table_body;

    return made;
}

/**
 * @brief Makes a free table row, to hold cells.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_table_row()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block   = true;
    n->block_kind = DMarkdownBlockKind::table_row;

    return made;
}

/**
 * @brief Makes a free table cell, whose content is inlines, through add_inline.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedBlock<Backend>
make_table_cell()
{
    using node_t = typename Backend::block_type;
    DMarkdownDetachedBlock<Backend> made =
        DMarkdownDetachedBlock<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block   = true;
    n->block_kind = DMarkdownBlockKind::table_cell;

    return made;
}

/**
 * @brief Makes a free text inline.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _text    its text.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_text(
    const DMarkdownString& _text
)
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::text;
    n->text        = _text;

    return made;
}

/**
 * @brief Makes a free emphasis inline.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_emphasis()
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::emphasis;

    return made;
}

/**
 * @brief Makes a free strong inline.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_strong()
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::strong;

    return made;
}

/**
 * @brief Makes a free code span.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _code    its code.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_code_span(
    const DMarkdownString& _code
)
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::code_span;
    n->text        = _code;

    return made;
}

/**
 * @brief Makes a free link, whose text is its inline children.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _url     its destination.
 * @param[in] _title   its title; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_link(
    const DMarkdownString& _url,
    const DMarkdownString& _title = DMarkdownString()
)
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::link;
    n->url         = _url;
    n->title       = _title;

    return made;
}

/**
 * @brief Makes a free image.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _url     its source.
 * @param[in] _alt     its alternative text.
 * @param[in] _title   its title; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_image(
    const DMarkdownString& _url,
    const DMarkdownString& _alt = DMarkdownString(),
    const DMarkdownString& _title = DMarkdownString()
)
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::image;
    n->url         = _url;
    n->alt_text    = _alt;
    n->title       = _title;

    return made;
}

/**
 * @brief Makes a free autolink.
 *
 * @tparam    Backend  the document's backend.
 * @param[in] _url     its address.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_autolink(
    const DMarkdownString& _url
)
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::autolink;
    n->url         = _url;

    return made;
}

/**
 * @brief Makes a free hard line break.
 *
 * @tparam Backend  the document's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DMarkdownDetachedInline<Backend>
make_hard_break()
{
    using node_t = typename Backend::inline_type;
    DMarkdownDetachedInline<Backend> made =
        DMarkdownDetachedInline<Backend>::make();
    node_t* n = made.backend_handle();
    n->is_block    = false;
    n->inline_kind = DMarkdownInlineKind::hard_break;

    return made;
}

NS_END  // markdown
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_MARKDOWN_TEMPLATE_HPP
