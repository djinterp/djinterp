/*******************************************************************************
* djinterp [utility]                                         document_writer.hpp
*
* Builds a document tree incrementally through stable, position-holding cursors.
*   The tree is stored in a flat, append-only arena (`std::vector<DDocNode>`); a
* cursor is `{arena, dj_index}` - a comonadic focus into that arena. Because the
* arena only ever grows, an index never invalidates: appending elsewhere may
* reallocate the vector's memory, but a node at index `i` is still at index `i`,
* so a cursor stays anchored to its node for the writer's whole life. That is
* what lets several cursors be held at once and written to in any interleaving -
* the canonical "X inline and in a List-of-X section" case.
*
*   Document order vs write order. A node's place in the output is fixed by the
* tree, not by when it was written. Build the skeleton once, capture a cursor
* per region, then stream into each region in whatever order data arrives; the
* single serialisation fold (`DDocumentPrinter` over `document()`) emits each
* region in its structural slot. Write order and document order are fully
* decoupled.
*
*   Protocol bridge. `document()` returns a `DDocView` - a lightweight,
* read-only view over the arena that satisfies the XML node protocol (name /
* kind / text / attributes / children). So the generic `DDocumentPrinter` (and
* any protocol-generic consumer) serialises an arena-built document through the
* exact same code path as a pugixml or libxml++ document. The writer owns
* building; the node protocol is the meeting point with reading/printing.
*
*   This header depends only on `xml.hpp` (for `DXmlString` / `DXmlNodeKind`);
* it does not depend on the printer - serialisation is a separate concern
* applied to `document()`.
*
*   Requires C++17 (fold expressions in the fan-out helpers); self-suppresses
* below it.
*
* HOW TO USE
* ----------
*   Make a root, keep a cursor per region, and write into them in any order:
*
*     DDocumentWriter w;
*     DCursor         body = w.root("report");
*     DCursor         list = body.append_child("items");
*
*     body.append_child("title").text("Nightly");
*     list.append_child("item").text("first");
*     std::string xml = node_to_string(w.document());
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/document_writer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.18
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ARENA NODE
    ----------
2.  NODE VIEW (protocol bridge)
    ---------------------------
3.  CURSOR
    ------
4.  DOCUMENT WRITER
    ---------------
5.  FAN-OUT HELPERS
    ---------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_WRITER_HPP
#define DJINTERP_UTIL_DOCUMENT_WRITER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::unique_ptr
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"      // framework root
#include "../../text/xml/xml.hpp"  // DXmlString, DXmlNodeKind

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


NS_DJINTERP

// forward declarations
class DDocView;


//==============================================================================
// 1.  ARENA NODE
//==============================================================================

// k_none
//   constant: the sentinel `dj_index` meaning "no node" (no parent, no child,
// no sibling). `dj_index` is the framework's signed index type.
D_CONSTEXPR_VAR dj_index k_none = -1;

// DDocAttribute
//   type: a single attribute as a (name, value) pair.
using DDocAttribute = std::pair<DXmlString, DXmlString>;

// DDocNode
//   struct: one cell of the document arena. Children are held by the
// left-child / right-sibling index encoding (`first_child` + `next_sibling`),
// with `last_child` cached so appending a child is O(1). Every link is a
// `dj_index` into the owning arena, so nothing here is a pointer that could
// dangle on reallocation.
struct DDocNode
{
    DXmlString    name;
    DXmlString    text;
    DXmlNodeKind  kind         = DXmlNodeKind::element;

    dj_index       parent       = k_none;
    dj_index       first_child  = k_none;
    dj_index       last_child   = k_none;
    dj_index       next_sibling = k_none;

    std::vector<DDocAttribute> attributes;
};

// DDocArena
//   type: the flat, append-only node store. Indices into it are stable for
// the arena's lifetime.
using DDocArena = std::vector<DDocNode>;


//==============================================================================
// 2.  NODE VIEW (protocol bridge)
//==============================================================================

// DAttributeView
//   class: a read-only view of one arena attribute. Exposes `name()` and
// `value()`, satisfying the XML attribute protocol.
class DAttributeView
{
public:
    /**
     * @brief Constructs a view of one attribute.
     *
     * @param[in] _attribute  the attribute, a name and value pair; must outlive
     *                        the view.
     */
    explicit
    DAttributeView(
        const DDocAttribute* _attribute
    )
        : m_attribute(_attribute)
    {}

    /**
     * @brief Gives the attribute's name.
     *
     * @return the name.
     */
    D_NODISCARD
    const DXmlString& name() const
    {
        return m_attribute->first;
    }

    /**
     * @brief Gives the attribute's value.
     *
     * @return the value.
     */
    D_NODISCARD
    const DXmlString& value() const
    {
        return m_attribute->second;
    }

private:
    const DDocAttribute* m_attribute;
};

// DAttributeRange
//   class: an iterable over a node's attributes, yielding `DAttributeView`s.
class DAttributeRange
{
public:
    /**
     * @brief Constructs a range over a node's attributes.
     *
     * @param[in] _attributes  the attributes; must outlive the range.
     */
    explicit
    DAttributeRange(
        const std::vector<DDocAttribute>* _attributes
    )
        : m_attributes(_attributes)
    {}

    // iterator
    //   class: walks the range's attributes in order.
    class iterator
    {
    public:
        /**
         * @brief Constructs an iterator at one attribute.
         *
         * @param[in] _attributes  the attributes.
         * @param[in] _index       the attribute's index.
         */
        iterator(
            const std::vector<DDocAttribute>* _attributes,
            std::size_t                       _index
        )
            : m_attributes(_attributes),
              m_index(_index)
        {}

        /**
         * @brief Gives a view of the attribute the iterator is at.
         *
         * @return the view.
         */
        D_NODISCARD
        DAttributeView operator*() const
        {
            return DAttributeView(&(*m_attributes)[m_index]);
        }

        /**
         * @brief Moves to the next attribute.
         *
         * @return this iterator.
         */
        iterator& operator++()
        {
            ++m_index;

            return *this;
        }

        /**
         * @brief Compares two iterators' positions.
         *
         * @param[in] _other  the other iterator, over the same attributes.
         * @return true if they are at different attributes.
         */
        D_NODISCARD
        bool operator!=(
            const iterator& _other
        ) const
        {
            return m_index != _other.m_index;
        }

    private:
        const std::vector<DDocAttribute>* m_attributes;
        std::size_t                       m_index;
    };

    /**
     * @brief Gives an iterator at the first attribute.
     *
     * @return the iterator.
     */
    D_NODISCARD
    iterator begin() const
    {
        return iterator(m_attributes,
                        0);
    }

    /**
     * @brief Gives an iterator one past the last attribute.
     *
     * @return the iterator.
     */
    D_NODISCARD
    iterator end() const
    {
        return iterator(m_attributes,
                        m_attributes->size());
    }

private:
    const std::vector<DDocAttribute>* m_attributes;
};

// DChildRange
//   class: an iterable over a node's children, walking the sibling chain
// (first_child -> next_sibling -> ... -> k_none) and yielding a `DDocView`
// for each. Declared before DDocView and completed inline once DDocView is
// defined (see below the class).
class DChildRange
{
public:
    /**
     * @brief Constructs a range over a node's children, through their sibling
     *        chain.
     *
     * @param[in] _arena  the arena the nodes live in.
     * @param[in] _first  the first child's index, or the chain's end where
     *                    there is none.
     */
    DChildRange(
        const DDocArena* _arena,
        dj_index         _first
    )
        : m_arena(_arena),
          m_first(_first)
    {}

    // iterator
    //   class: walks the range's children in order.
    class iterator
    {
    public:
        /**
         * @brief Constructs an iterator at one child.
         *
         * @param[in] _arena  the arena the nodes live in.
         * @param[in] _node   the child's index.
         */
        iterator(
            const DDocArena* _arena,
            dj_index         _node
        )
            : m_arena(_arena),
              m_node(_node)
        {}

        /**
         * @brief Gives a view of the child the iterator is at; defined once
         *        DDocView is complete.
         *
         * @return the view.
         */
        D_NODISCARD
        DDocView operator*() const;                  // completed after DDocView

        /**
         * @brief Moves to the next sibling.
         *
         * @return this iterator.
         */
        iterator& operator++()
        {
            m_node = (*m_arena)[static_cast<std::size_t>(m_node)].next_sibling;

            return *this;
        }

        /**
         * @brief Compares two iterators' positions.
         *
         * @param[in] _other  the other iterator, over the same arena.
         * @return true if they are at different nodes.
         */
        D_NODISCARD
        bool operator!=(
            const iterator& _other
        ) const
        {
            return m_node != _other.m_node;
        }

    private:
        const DDocArena* m_arena;
        dj_index         m_node;
    };

    /**
     * @brief Gives an iterator at the first child.
     *
     * @return the iterator.
     */
    D_NODISCARD
    iterator begin() const
    {
        return iterator(m_arena,
                        m_first);
    }

    /**
     * @brief Gives an iterator one past the last child.
     *
     * @return the iterator.
     */
    D_NODISCARD
    iterator end() const
    {
        return iterator(m_arena,
                        k_none);
    }

private:
    const DDocArena* m_arena;
    dj_index         m_first;
};

// DDocView
//   class: a read-only view of one arena node that satisfies the XML node
// protocol - name / kind / text / attributes / children. This is the
// bridge that lets `DDocumentPrinter` serialise an arena-built document.
class DDocView
{
public:
    /**
     * @brief Constructs a read-only view of one node.
     *
     * @param[in] _arena  the arena the node lives in; must outlive the view.
     * @param[in] _node   the node's index.
     */
    DDocView(
        const DDocArena* _arena,
        dj_index         _node
    )
        : m_arena(_arena),
          m_node(_node)
    {}

    /**
     * @brief Gives the node's name.
     *
     * @return the name.
     */
    D_NODISCARD
    const DXmlString& name() const
    {
        return m_at().name;
    }

    /**
     * @brief Gives the node's text content.
     *
     * @return the text.
     */
    D_NODISCARD
    const DXmlString& text() const
    {
        return m_at().text;
    }

    /**
     * @brief Gives the node's kind.
     *
     * @return the kind.
     */
    D_NODISCARD
    DXmlNodeKind kind() const
    {
        return m_at().kind;
    }

    /**
     * @brief Gives the node's attributes, in the order they were added.
     *
     * @return a range over them.
     */
    D_NODISCARD
    DAttributeRange attributes() const
    {
        return DAttributeRange(&m_at().attributes);
    }

    /**
     * @brief Gives the node's children, in order.
     *
     * @return a range over them.
     */
    D_NODISCARD
    DChildRange children() const
    {
        return DChildRange(m_arena,
                           m_at().first_child);
    }

private:
    /**
     * @brief Gives the node viewed.
     *
     * @return the node.
     */
    const DDocNode& m_at() const
    {
        return (*m_arena)[static_cast<std::size_t>(m_node)];
    }

    const DDocArena* m_arena;
    dj_index         m_node;
};

/**
 * @brief Gives a view of the child the iterator is at; defined here, now that
 *        DDocView is complete.
 *
 * @return the view.
 */
inline
DDocView DChildRange::iterator::operator*() const
{
    return DDocView(m_arena,
                    m_node);
}


//==============================================================================
// 3.  CURSOR
//==============================================================================

// DCursor
//   class: a position-holding handle into a document arena - `{arena,
// dj_index}`, ~16 bytes, trivially copyable. A cursor names a node and stays
// valid for the arena's life, so many cursors can be held at once and
// written to in any order. Building operations mutate the arena (through the
// borrowed pointer) but never move the handle itself.
//
//   append_child : add a child under the focus, return the focus (chain
//                  siblings: c.append_child("a").append_child("b") ...).
//   open_child   : add a child, return the CHILD's cursor (descend/configure).
//   append       : add a sibling after the focus, return the new sibling.
//   text / attr  : set the focus's text / add an attribute, return the focus.
class DCursor
{
public:
    /**
     * @brief Constructs a cursor at one node.
     *
     * @param[in,out] _arena  the arena the node lives in; must outlive the
     *                        cursor.
     * @param[in]     _node   the node's index.
     */
    DCursor(
        DDocArena* _arena,
        dj_index   _node
    )
        : m_arena(_arena),
          m_node(_node)
    {}

    /**
     * @brief Adds a child element to the focus, as its last child.
     *
     * @param[in] _name  the child's name.
     * @return this cursor, still at the focus, so siblings chain.
     */
    DCursor& append_child(
        DXmlString _name
    )
    {
        const dj_index _child = m_add(static_cast<DXmlString&&>(_name),
                                      m_node);
        m_link_child(m_node,
                     _child);

        return *this;
    }

    /**
     * @brief Adds a child element to the focus, as its last child, to descend
     *        into.
     *
     * @param[in] _name  the child's name.
     * @return a cursor at the child.
     */
    D_NODISCARD
    DCursor open_child(
        DXmlString _name
    )
    {
        const dj_index _child = m_add(static_cast<DXmlString&&>(_name),
                                      m_node);
        m_link_child(m_node,
                     _child);

        return DCursor(m_arena,
                       _child);
    }

    /**
     * @brief Adds a sibling element right after the focus.
     *
     * @param[in] _name  the sibling's name.
     * @return a cursor at the sibling.
     */
    D_NODISCARD
    DCursor append(
        DXmlString _name
    )
    {
        const dj_index _parent = m_at(m_node).parent;
        const dj_index _sibling = m_add(static_cast<DXmlString&&>(_name),
                                        _parent);

        // splice _sibling in after m_node (references taken AFTER m_add, which
        // may have reallocated the arena).
        DDocNode& _focus = m_at(m_node);
        m_at(_sibling).next_sibling = _focus.next_sibling;
        _focus.next_sibling         = _sibling;
        if (_parent != k_none)
        {
            DDocNode& _p = m_at(_parent);
            if (_p.last_child == m_node)
            {
                _p.last_child = _sibling;
            }
        }

        return DCursor(m_arena,
                       _sibling);
    }

    /**
     * @brief Sets the focus's text content.
     *
     * @param[in] _text  the text.
     * @return this cursor, at the focus.
     */
    DCursor& text(
        DXmlString _text
    )
    {
        m_at(m_node).text = static_cast<DXmlString&&>(_text);

        return *this;
    }

    /**
     * @brief Appends an attribute to the focus.
     *
     * @param[in] _name   the attribute's name.
     * @param[in] _value  its value.
     * @return this cursor, at the focus.
     */
    DCursor& attr(
        DXmlString _name,
        DXmlString _value
    )
    {
        m_at(m_node).attributes.emplace_back(static_cast<DXmlString&&>(_name),
                                             static_cast<DXmlString&&>(_value));

        return *this;
    }

    /**
     * @brief Sets the focus's node kind.
     *
     * @param[in] _kind  the kind.
     * @return this cursor, at the focus.
     */
    DCursor& kind(
        DXmlNodeKind _kind
    )
    {
        m_at(m_node).kind = _kind;

        return *this;
    }

    /**
     * @brief Gives a read-only view of the focus.
     *
     * @return the view.
     */
    D_NODISCARD
    DDocView view() const
    {
        return DDocView(m_arena,
                        m_node);
    }

    /**
     * @brief Gives the focus's index in the arena, its stable identity.
     *
     * @return the index.
     */
    D_NODISCARD
    dj_index index() const
    {
        return m_node;
    }

private:
    /**
     * @brief Gives a node of the arena.
     *
     * @param[in] _node  the node's index.
     * @return the node.
     */
    DDocNode& m_at(
        dj_index _node
    )
    {
        return (*m_arena)[static_cast<std::size_t>(_node)];
    }

    /**
     * @brief Appends a fresh element node to the arena.
     *
     * @note It may reallocate the arena, so a caller fetches any reference
     *       again after it.
     *
     * @param[in] _name    the element's name.
     * @param[in] _parent  its parent's index.
     * @return the new node's index.
     */
    dj_index m_add(
        DXmlString _name,
        dj_index   _parent
    )
    {
        const dj_index _index = static_cast<dj_index>(m_arena->size());
        m_arena->emplace_back();
        DDocNode& _node = m_at(_index);
        _node.name   = static_cast<DXmlString&&>(_name);
        _node.parent = _parent;

        return _index;
    }

    /**
     * @brief Attaches a node as the last child of another, in constant time.
     *
     * @param[in] _parent  the parent's index.
     * @param[in] _child   the child's index.
     */
    void m_link_child(
        dj_index _parent,
        dj_index _child
    )
    {
        DDocNode& _p = m_at(_parent);
        if (_p.first_child == k_none)
        {
            _p.first_child = _child;
            _p.last_child  = _child;
        }
        else
        {
            m_at(_p.last_child).next_sibling = _child;
            _p.last_child                    = _child;
        }

        return;
    }

    DDocArena* m_arena;
    dj_index   m_node;
};


//==============================================================================
// 4.  DOCUMENT WRITER
//==============================================================================

// DDocumentWriter
//   class: owns the document arena and hands out cursors. The arena lives
// behind a `unique_ptr` so the writer stays movable WITHOUT moving the arena
// storage - a cursor borrows `arena()` and remains valid as long as the
// writer lives (iterator-like). Call `root(name)` once to create the root and
// obtain the first cursor; `document()` returns a protocol view of the root
// for serialisation.
class DDocumentWriter
{
public:
    /**
     * @brief Constructs a writer with an empty arena.
     */
    DDocumentWriter()
        : m_arena(new DDocArena())
    {}

    /**
     * @brief Creates the root element; called once, before any other building.
     *
     * @param[in] _name  the root's name.
     * @return a cursor at the root.
     */
    DCursor root(
        DXmlString _name
    )
    {
        const dj_index _index = static_cast<dj_index>(m_arena->size());
        m_arena->emplace_back();
        DDocNode& _node = (*m_arena)[static_cast<std::size_t>(_index)];
        _node.name   = static_cast<DXmlString&&>(_name);
        _node.parent = k_none;

        return DCursor(m_arena.get(),
                       _index);
    }

    /**
     * @brief Gives a read-only view of the root, for printing.
     *
     * @return the view.
     */
    D_NODISCARD
    DDocView document() const
    {
        return DDocView(m_arena.get(),
                        0);
    }

    /**
     * @brief Gives a cursor at a node by its stable index, such as one saved
     *        earlier.
     *
     * @param[in] _index  the node's index.
     * @return the cursor.
     */
    D_NODISCARD
    DCursor at(
        dj_index _index
    )
    {
        return DCursor(m_arena.get(),
                       _index);
    }

    /**
     * @brief Counts the nodes built so far.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t node_count() const
    {
        return m_arena->size();
    }

    /**
     * @brief Gives the underlying store, for advanced use and interop.
     *
     * @return the arena.
     */
    D_NODISCARD
    const DDocArena& arena() const
    {
        return *m_arena;
    }

private:
    std::unique_ptr<DDocArena> m_arena;
};


//==============================================================================
// 5.  FAN-OUT HELPERS
//==============================================================================

/**
 * @brief Adapts a cursor and a renderer into an event consumer: each call
 *        appends render(event) as the text of a fresh child element under the
 *        head.
 *
 * @note The head is captured by value, a cheap and stable handle, and keeps
 *       appending under the same node.
 *
 * @tparam    Render    a callable from an event to text.
 * @param[in] _head     the cursor the children go under.
 * @param[in] _element  each child's element name.
 * @param[in] _render   the renderer.
 * @return a sink, void(const Event&).
 */
template<typename Render>
D_NODISCARD
auto
to_head(
    DCursor    _head,
    DXmlString _element,
    Render     _render
)
{
    return [_head, _element, _render](const auto& _event) mutable
    {
        _head.open_child(_element).text(_render(_event));
    };
}

/**
 * @brief Fans one input out to several sinks, the tee pattern; consumers::tee
 *        in spirit, here so the document side stands alone.
 *
 * @tparam    Sinks   the sinks' types.
 * @param[in] _sinks  the sinks.
 * @return a sink that calls every one, in order, with each input.
 */
template<typename... Sinks>
D_NODISCARD
auto
broadcast(
    Sinks... _sinks
)
{
    return [_sinks...](const auto& _input) mutable
    {
        ( _sinks(_input), ... );
    };
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_WRITER_HPP
