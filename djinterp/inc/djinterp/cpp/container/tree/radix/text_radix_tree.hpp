/*******************************************************************************
* djinterp [container]                                       text_radix_tree.hpp
*
* DTextRadixTree: a compressed trie keyed by string views.
*   Maps re_std::string_view keys onto Value. Each node carries a compressed
* edge label - the run of bytes between it and its parent - and a 256-slot child
* array indexed by the first byte of the remaining key. On insertion an edge
* splits at the point of first divergence; on erasure a chain of single-child
* nodes merges back.
*   What changed:
*     1. It had no implementation. Thirty-three methods were declared and none
*        defined - no out-of-class definitions anywhere, the only bodies in the
*        file being the node's own constructors. It compiled (declarations do)
*        and could not link. Implemented, in-class.
*     2. The node failed its own node trait. It carried
*            using children = node_type*[D_RADIX_ALPHA_SIZE];   // a type alias
*        under a comment reading "Member type aliases required by is_radix_node
*        detection" - but has_radix_children probes for a data member named
*        children, and the node's data member was called child_ptrs. So
*        is_radix_node<DTextRadixNode<V>> was false, and the comment had it
*        exactly backwards. The array is now the member named `children`; the
*        trait fires.
*     3. std::string_view -> re_std::string_view, so the tree builds at C++14.
*   The two invariants:
*   Address. A node's address is the concatenation of the edge labels from the
* root down to it. The root's edge is empty - the root contributes no label - so
* the root's address is the empty key, and find("") is the root. That is the
* base of the induction, not a special case. keys() recovers every stored
* address by walking and concatenating; round_trips() checks that each one finds
* its way home. The round trip is not a property this container has, it is what
* the container is.
*   Compression. Every node is the root, or terminal, or has at least two
* children. A non-root, non-terminal node with exactly one child is a chain that
* should have been collapsed: its edge and its child's edge should be one edge.
* is_compressed() checks it.
*   And the two invariants are the same invariant. Merging a chain concatenates
* two edge labels into one - it re-brackets the concatenation without changing
* it - and the address is the concatenation. So compression cannot move an
* address, which is exactly why it is allowed. Splitting is the same theorem
* backwards: you split an edge at the meet, |lcp(key, edge)|, which is the one
* place where re-bracketing costs nothing.
*
* HOW TO USE
* ----------
*   Include it and take a DDynTextRadixTree<Value> (or the fixed-pool
* DFixedTextRadixTree), then insert, find and erase by key; keys() and
* round_trips() check what it holds.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++14 it is empty.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/radix/text_radix_tree.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.29
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DRadixChildMap
    --------------
2.  DTextRadixNode
    --------------
3.  radix_storage_signals
    ---------------------
4.  text_radix_tree
    ---------------
    1.  Construction
    2.  Capacity
    3.  Lookup - resolve(address)
    4.  Insertion - SPLIT AT THE MEET
    5.  Erasure - MERGE BACK
    6.  Prefix queries - the reason a trie exists
    7.  Axis declarations
    8.  Iteration - walking the addresses, in order
    9.  The INVARIANTS, made executable
    10. Root
    11. Node allocation
    12. Teardown
    13. Deep copy / move
    14. Descent
    15. The split - at the meet
    16. Insertion
    17. The merge - restore compression
    18. Walks
5.  NAMED SUBTYPES
    --------------
*/

#ifndef DJINTERP_CONTAINER_TREE_RADIX_TEXT_RADIX_TREE_HPP
#define DJINTERP_CONTAINER_TREE_RADIX_TEXT_RADIX_TREE_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <functional>   // std::less
#include <iterator>     // std::forward_iterator_tag
#include <memory>       // std::allocator
#include <new>          // std::bad_alloc
#include <stdexcept>    // std::out_of_range
#include <string>       // std::string
#include <type_traits>  // std::enable_if, std::false_type
#include <vector>       // std::vector
// djinterp
#include "../../../djinterp.hpp"           // framework root
#include "../../../meta/hierarchical.hpp"  // the structure_category tag
#include "./radix_tree_common.hpp"         // DContainerOption, DRadixTerminal
#include "../../container_failure.hpp"     // internal::container_fail
#include "../../../../c/dbit.h"            // d_bit_count_ones64
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                          // uint64_t


NS_DJINTERP


//==============================================================================
// 1.  DRadixChildMap
//==============================================================================
// SEPARATION, AS A CHARACTERISTIC FUNCTION.

// DRadixChildMap
//   struct: the child slots of a text node - 256 possible labels, stored as a
// 256-BIT CHARACTERISTIC FUNCTION plus a densely packed array of only the
// children that exist.
//
//   THE SEPARATION STRUCTURE IS UNCHANGED.  It used to be 256 pointer slots,
// one per byte; it is now 256 BITS, one per byte.  Either way there is exactly
// one place for each label, so two children of one node cannot share a first
// byte - mu_1 is still unrepresentable to violate, not merely unenforced.  The
// table became its own characteristic function, and that is the whole change.
//
//   RANK IS THE BRIDGE.  A byte's position in the packed array is the number of
// present children BELOW it: rank(c) = |{ b < c : b is present }|.  Two
// consequences fall straight out:
//
//     - the packed array is ALWAYS IN BYTE ORDER, because rank is monotone in
//       the byte.  keys() therefore still comes out sorted with no sorting, and
//       an insert at the high end is an append.
//     - every walk is O(fanout), not O(256).  child_count() and sole_child()
//       were 256-iteration scans; they are now O(1).
//
//   And a compressed trie's nodes are NARROW - the compression invariant says
// an internal node has at least two children, and in practice it has about two.
// So the first k_inline of them live in the object and the vast majority of
// nodes never allocate a slot array at all.
template<typename Node>
struct DRadixChildMap
{
    // 256 labels / 64 bits per word
    static D_CONSTEXPR std::size_t k_words = 4u;

    // children held in-object before spilling to the heap
    static D_CONSTEXPR std::size_t k_inline = 4u;

    // THE CHARACTERISTIC FUNCTION. Bit c is set iff a child's edge begins with
    // byte c. One bit per label: separation, in 32 bytes.
    re_std::uint64_t m_bits[k_words];

    // the packed children, in byte order.  Inline while there are few.
    Node*            m_inln[k_inline];
    Node**           m_spill;
    re_std::uint16_t m_count;
    re_std::uint16_t m_cap;

    DRadixChildMap() D_NOEXCEPT
        : m_spill(nullptr),
          m_count(0u),
          m_cap(0u)
    {
        for (std::size_t i = 0u; i < k_words; ++i)
        {
            m_bits[i] = 0u;
        }

        for (std::size_t i = 0u; i < k_inline; ++i)
        {
            m_inln[i] = nullptr;
        }
    }

    ~DRadixChildMap()
    {
        delete[] m_spill;
    }

    DRadixChildMap(
        const DRadixChildMap& _other
    ) = delete;

    DRadixChildMap& operator=(
        const DRadixChildMap& _other
    ) = delete;

    // slots
    //   the packed array, wherever it currently lives.
    Node** slots() D_NOEXCEPT
    {
        return ( (m_spill != nullptr) ? m_spill : m_inln );
    }

    Node* const* slots() const D_NOEXCEPT
    {
        return ( (m_spill != nullptr) ? m_spill : m_inln );
    }

    std::size_t size() const D_NOEXCEPT
    {
        return m_count;
    }

    bool empty() const D_NOEXCEPT
    {
        return (m_count == 0u);
    }

    // test
    //   is byte _c present? One bit lookup.
    bool test(
        unsigned char _c
    ) const D_NOEXCEPT
    {
        return ( ( m_bits[_c >> 6] >>
                   static_cast<re_std::uint64_t>(_c & 63u) ) &
                 static_cast<re_std::uint64_t>(1) ) != 0u;
    }

    // rank
    //   how many present children come BEFORE byte _c. This is the packed
    // index, and its monotonicity is why the array stays sorted.
    std::size_t rank(
        unsigned char _c
    ) const D_NOEXCEPT
    {
        std::size_t w = static_cast<std::size_t>(_c >> 6);
        std::size_t r = 0u;

        for (std::size_t i = 0u; i < w; ++i)
        {
            r += d_bit_count_ones64(m_bits[i]);
        }

        unsigned b = static_cast<unsigned>(_c & 63u);

        // a shift by 64 is undefined; b == 0 means no bits below it in the word
        re_std::uint64_t mask =
            ( (b == 0u)
                  ? static_cast<re_std::uint64_t>(0)
                  : ( (~static_cast<re_std::uint64_t>(0)) >> (64u - b) ) );

        r += d_bit_count_ones64(m_bits[w] & mask);

        return r;
    }

    // get
    //   the child whose edge begins with byte _c, or null.
    Node* get(
        unsigned char _c
    ) const D_NOEXCEPT
    {
        return ( test(_c) ? slots()[rank(_c)] : nullptr );
    }

    // sole
    //   the only child, or null when there is not exactly one. O(1) now; it
    // used to scan 256 slots.
    Node* sole() const D_NOEXCEPT
    {
        return ( (m_count == 1u) ? slots()[0] : nullptr );
    }

    // set
    //   attach _p under byte _c, inserting or overwriting. Insertion keeps the
    // packed array in byte order by construction.
    void set(
        unsigned char _c,
        Node*         _p
    )
    {
        std::size_t r = rank(_c);

        if (test(_c))
        {
            slots()[r] = _p;   // overwrite: the label was already taken

            return;
        }

        m_reserve(static_cast<std::size_t>(m_count) + 1u);

        Node** s = slots();

        for (std::size_t i = m_count; i > r; --i)
        {
            s[i] = s[i - 1u];
        }

        s[r] = _p;

        m_bits[_c >> 6] |=
            ( static_cast<re_std::uint64_t>(1) <<
              static_cast<re_std::uint64_t>(_c & 63u) );

        ++m_count;

        return;
    }

    // erase
    //   detach byte _c. The array closes up, staying packed and sorted.
    void erase(
        unsigned char _c
    ) D_NOEXCEPT
    {
        if (!test(_c))
        {
            return;
        }

        std::size_t r = rank(_c);
        Node**     s = slots();

        for (std::size_t i = r; (i + 1u) < m_count; ++i)
        {
            s[i] = s[i + 1u];
        }

        m_bits[_c >> 6] &=
            ~( static_cast<re_std::uint64_t>(1) <<
               static_cast<re_std::uint64_t>(_c & 63u) );

        --m_count;

        return;
    }

    // clear
    //   drop every label. Does not free the spill array - the node may be
    // about to be refilled from a pool slot.
    void clear() D_NOEXCEPT
    {
        for (std::size_t i = 0u; i < k_words; ++i)
        {
            m_bits[i] = 0u;
        }

        m_count = 0u;

        return;
    }

    // adopt
    //   take everything from _o, leaving it empty. Used by the edge split (the
    // whole subtree moves down) and by the move constructor.
    void adopt(
        DRadixChildMap& _o
    ) D_NOEXCEPT
    {
        delete[] m_spill;

        for (std::size_t i = 0u; i < k_words; ++i)
        {
            m_bits[i]   = _o.m_bits[i];
            _o.m_bits[i] = 0u;
        }

        m_count = _o.m_count;

        if (_o.m_spill != nullptr)
        {
            m_spill = _o.m_spill;   // steal the array
            m_cap   = _o.m_cap;
        }
        else
        {
            m_spill = nullptr;
            m_cap   = 0u;

            for (std::size_t i = 0u; i < _o.m_count; ++i)
            {
                m_inln[i] = _o.m_inln[i];
            }
        }

        _o.m_spill = nullptr;
        _o.m_cap   = 0u;
        _o.m_count = 0u;

        return;
    }

private:
    // m_reserve
    //   grow the packed array to hold _n children, spilling out of the object
    // when it no longer fits.
    void m_reserve(
        std::size_t _n
    )
    {
        if ( (_n <= k_inline) &&
             (m_spill == nullptr) )
        {
            return;   // still fits in the object
        }

        if ( (m_spill != nullptr) &&
             (_n <= m_cap) )
        {
            return;
        }

        std::size_t ncap = ( (m_cap != 0u) ? (m_cap * 2u) : (k_inline * 2u) );

        while (ncap < _n)
        {
            ncap *= 2u;
        }

        if (ncap > radix_alpha_size)
        {
            ncap = radix_alpha_size;
        }

        Node** fresh = new Node*[ncap];
        Node** old   = slots();

        for (std::size_t i = 0u; i < m_count; ++i)
        {
            fresh[i] = old[i];
        }

        delete[] m_spill;

        m_spill = fresh;
        m_cap   = static_cast<re_std::uint16_t>(ncap);

        return;
    }
};


//==============================================================================
// 2.  DTextRadixNode
//==============================================================================

// DTextRadixNode
//   struct: one node. Carries the compressed edge label from its parent, an
// optional terminal value, and 256 child slots indexed by the first byte of
// the remaining key.
//
//   THE CHILD ARRAY IS THE SEPARATION STRUCTURE. One slot per byte means two
// children of one node cannot begin with the same byte - mu_1 is not enforced
// here, it is unrepresentable to violate. That is why a descent never
// backtracks: the next byte of the key picks the only child that could match.
template<typename Value>
struct DTextRadixNode
    : public DRadixNodeBase<DTextRadixNode<Value>>
{
    using value_type = Value;
    using node_type  = DTextRadixNode<Value>;

    // the compressed edge label from the parent to this node. The root's is
    // EMPTY - the root contributes no label.
    std::string m_edge;

    // the mapped value.  present == false at a waypoint.
    DRadixTerminal<Value> m_terminal;

    // THE MEMBER has_radix_children PROBES FOR. It used to be called
    // child_ptrs, with a *type alias* named `children` beside it - so the
    // trait never fired and is_radix_node<DTextRadixNode<V>> was false.
    //   It used to be 256 POINTER SLOTS - 2048 bytes, 97% of the node,
    // whether the node had two children or none. It is now 256 BITS plus only
    // the children that exist. Same separation, same one-place-per-label: the
    // lookup table simply became its own characteristic function.
    DRadixChildMap<node_type> children;

    DTextRadixNode()
        : DRadixNodeBase<node_type>(),
          m_edge(),
          m_terminal(),
          children()
    {}

    explicit
    DTextRadixNode(
        re_std::string_view _edge_label,
        bool                _is_terminal = false
    )
        : DRadixNodeBase<node_type>(),
          m_edge(_edge_label.data(),
                 _edge_label.size()),
          m_terminal(),
          children()
    {
        this->m_is_terminal = _is_terminal;
    }

    // deep copy is a tree-level operation (m_copy_subtree); a node cannot copy
    // itself without copying everything below it.
    DTextRadixNode(
        const DTextRadixNode& _other
    ) = delete;

    DTextRadixNode& operator=(
        const DTextRadixNode& _other
    ) = delete;

    // These three were 256-iteration scans. The map answers all of them in
    // O(1).
    void clear_children() D_NOEXCEPT
    {
        children.clear();

        return;
    }

    std::size_t child_count() const D_NOEXCEPT
    {
        return children.size();
    }

    node_type* sole_child() const D_NOEXCEPT
    {
        return children.sole();
    }
};


//==============================================================================
// 3.  radix_storage_signals
//==============================================================================
// SPEAKING THE TRAIT SYSTEM'S LANGUAGE.

// radix_storage_signals
//   The trait layer does not read our k_fixed flag; it reads STRUCTURAL
// SIGNALS, and we were emitting the wrong ones.
//
//     bounded_container_traits: bounded <=> extent | tuple_size |
//                               static_bounds | (capacity() && !reserve())
//
// We exposed capacity() and no reserve(), so a DYNAMIC tree - which has no
// capacity at all - was classified BOUNDED.  A false positive on the axis that
// says whether kappa < infinity.
//
//     container_storage_traits: static  <=> extent | tuple_size
//                               dynamic <=> allocator_type | reserve()
//
// We had neither, so container_memory_discipline resolved to UNKNOWN for every
// tree.
//
// The two cases genuinely differ, so the signals must too. Inherited, so each
// tree emits exactly the ones true of it: fixed -> extent -> bounded, static
// storage, discipline NONE (the node slab IS the container's footprint) dynamic
// -> allocator_type -> unbounded, dynamic storage, discipline INDIVIDUAL
// (per-node new)
// forward declarations
template<bool        Fixed,
         typename    Node,
         std::size_t Capacity>
struct radix_storage_signals;

template<typename    Node,
         std::size_t Capacity>
struct radix_storage_signals<true, Node, Capacity>
{
    // the compile-time fixed-capacity convention.  kappa = Capacity < inf.
    static D_CONSTEXPR std::size_t extent = Capacity;
};

template<typename    Node,
         std::size_t Capacity>
struct radix_storage_signals<false, Node, Capacity>
{
    // a per-node general-purpose heap: the INDIVIDUAL discipline, and the
    // signal that says the cells are acquired rather than inline.
    using allocator_type = std::allocator<Node>;
};


//==============================================================================
// 4.  text_radix_tree
//==============================================================================

template<typename         Value,
         std::size_t      Capacity = 0,
         DContainerOption Flags    = DContainerOption::none>
class DTextRadixTree
    : public radix_storage_signals<
          container_option_has(radix_tree_option_resolve(Flags,
                                                         Capacity),
                               DContainerOption::fixed_size),
          DTextRadixNode<Value>,
          Capacity>
{
private:
    // --- option resolution --------------------------------------------
    static D_CONSTEXPR DContainerOption k_resolved =
        radix_tree_option_resolve(Flags,
                                  Capacity);

    D_STATIC_ASSERT(container_option_axis_valid(Flags),
                    "container_option: at most one flag per axis.");

    D_STATIC_ASSERT(!container_option_has(k_resolved,
                                          DContainerOption::compile_time),
                    "compile_time mutability is handled by "
                    "text_radix_tree_ct.");

    static D_CONSTEXPR bool k_writable =
        container_option_has(k_resolved,
                             DContainerOption::writable);
    static D_CONSTEXPR bool k_immutable =
        container_option_has(k_resolved,
                             DContainerOption::immutable);
    static D_CONSTEXPR bool k_ordered =
        container_option_has(k_resolved,
                             DContainerOption::ordered);
    static D_CONSTEXPR bool k_unordered =
        container_option_has(k_resolved,
                             DContainerOption::unordered);
    static D_CONSTEXPR bool k_fixed =
        container_option_has(k_resolved,
                             DContainerOption::fixed_size);
    static D_CONSTEXPR bool k_dynamic =
        container_option_has(k_resolved,
                             DContainerOption::dynamic_size);

    using node_type = DTextRadixNode<Value>;

    // fixed_node_pool
    //   a slab of Capacity nodes. Slot 0 is ALWAYS the root, so the root
    // exists from construction and its address - the empty key - is always
    // resolvable.
    struct fixed_node_pool
    {
        node_type   m_nodes[(Capacity > 0u) ? Capacity : 1u];
        bool        m_used [(Capacity > 0u) ? Capacity : 1u];
        std::size_t m_count;
    };

    // dynamic_storage
    //   the root is heap-allocated and always present, for the same reason.
    struct dynamic_storage
    {
        node_type*  m_root;
        std::size_t m_count;
    };

    using storage_type = typename std::conditional<
                             k_fixed,
                             fixed_node_pool,
                             dynamic_storage>::type;

public:
    using value_type      = Value;
    using key_type        = re_std::string_view;
    using pointer         = Value*;
    using const_pointer   = const Value*;
    using reference       = Value&;
    using const_reference = const Value&;
    using difference_type = std::ptrdiff_t;
    using size_type       = std::size_t;

    using options_type = DContainerOption;
    static D_CONSTEXPR DContainerOption option_flags = k_resolved;

    static D_CONSTEXPR bool is_writable  = k_writable;
    static D_CONSTEXPR bool is_immutable = k_immutable;
    static D_CONSTEXPR bool is_ordered   = k_ordered;
    static D_CONSTEXPR bool is_fixed     = k_fixed;
    static D_CONSTEXPR bool is_dynamic   = k_dynamic;

    // the framework's axes. multiplicity is UNIQUE: one key, at most one
    // value. That is what makes the key an ADDRESS.
    static D_CONSTEXPR DContainerStructure axis_structure =
        radix_axis_structure;
    static D_CONSTEXPR DContainerMultiplicity axis_multiplicity =
        radix_axis_multiplicity;

    // 4.1    Construction
    //--------------------------------------------------------------------------
    DTextRadixTree()
        : m_store(),
          m_count(0u)
    {
        m_init_root();
    }

    DTextRadixTree(
        const DTextRadixTree& _other
    )
        : m_store(),
          m_count(0u)
    {
        m_init_root();

        node_type* src = _other.m_root_ptr();
        node_type* dst = m_root_ptr();

        dst->m_edge        = src->m_edge;
        dst->m_terminal    = src->m_terminal;
        dst->m_is_terminal = src->m_is_terminal;

        m_copy_children(src,
                        dst);

        m_count = _other.m_count;
    }

    DTextRadixTree(
        DTextRadixTree&& _other
    ) D_NOEXCEPT
        : m_store(),
          m_count(0u)
    {
        m_init_root();

        m_move_from(static_cast<DTextRadixTree&&>(_other));
    }

    ~DTextRadixTree()
    {
        m_destroy_all();
    }

    DTextRadixTree& operator=(
        const DTextRadixTree& _other
    )
    {
        if (this != &_other)
        {
            DTextRadixTree tmp(_other);

            m_swap_with(tmp);
        }

        return *this;
    }

    DTextRadixTree& operator=(
        DTextRadixTree&& _other
    ) D_NOEXCEPT
    {
        if (this != &_other)
        {
            m_destroy_children(m_root_ptr());

            m_root_ptr()->m_terminal    = DRadixTerminal<Value>();
            m_root_ptr()->m_is_terminal = false;
            m_count                     = 0u;

            m_move_from(static_cast<DTextRadixTree&&>(_other));
        }

        return *this;
    }

    // 4.2    Capacity
    //--------------------------------------------------------------------------
    size_type size() const D_NOEXCEPT
    {
        return m_count;
    }

    bool empty() const D_NOEXCEPT
    {
        return (m_count == 0u);
    }

    // capacity
    //   FIXED TREES ONLY. It used to exist unconditionally, and
    // bounded_container_traits reads "capacity() and no reserve()" as
    // "compile-time fixed capacity" - so a dynamic tree, whose capacity()
    // only ever returned 0, was reported BOUNDED. A dynamic radix tree has no
    // capacity; the honest thing is not to answer.
    template<bool F                                = k_fixed,
             typename std::enable_if<F, int>::type = 0>
    size_type capacity() const D_NOEXCEPT
    {
        return Capacity;
    }

    // 4.3    Lookup - resolve(address)
    //--------------------------------------------------------------------------
    // find
    //   THE RESOLVE. Descend from the root, consuming the key one edge at a
    // time; the node you land on is the one the key names. Returns null when
    // the key names no stored value - including when it names a WAYPOINT (a
    // node that exists only because something below it does).
    const_pointer find(
        key_type _key
    ) const D_NOEXCEPT
    {
        const node_type* n = m_find_node(_key);

        if ( (n == nullptr) ||
             (!n->m_terminal.m_present) )
        {
            return nullptr;
        }

        return &n->m_terminal.m_value;
    }

    template<bool W                                = k_writable,
             typename std::enable_if<W, int>::type = 0>
    pointer find(
        key_type _key
    ) D_NOEXCEPT
    {
        node_type* n = m_find_node(_key);

        if ( (n == nullptr) ||
             (!n->m_terminal.m_present) )
        {
            return nullptr;
        }

        return &n->m_terminal.m_value;
    }

    bool contains(
        key_type _key
    ) const D_NOEXCEPT
    {
        return (find(_key) != nullptr);
    }

    const_reference at(
        key_type _key
    ) const
    {
        const_pointer p = find(_key);

        if (p == nullptr)
        {
            internal::container_fail<std::out_of_range>(
                "text_radix_tree::at: key not found");
        }

        return *p;
    }

    template<bool W                                = k_writable,
             typename std::enable_if<W, int>::type = 0>
    reference at(
        key_type _key
    )
    {
        pointer p = find<true>(_key);

        if (p == nullptr)
        {
            internal::container_fail<std::out_of_range>(
                "text_radix_tree::at: key not found");
        }

        return *p;
    }

    // 4.4    Insertion - SPLIT AT THE MEET
    //--------------------------------------------------------------------------
    // insert
    //   inserts or OVERWRITES. Returns true when the key was new.
    template<bool W                                = k_writable,
             typename std::enable_if<W, int>::type = 0>
    bool insert(
        key_type          _key,
        const value_type& _value
    )
    {
        return m_insert_impl(_key,
                             _value,
                             true);
    }

    template<bool W                                = k_writable,
             typename std::enable_if<W, int>::type = 0>
    bool insert(
        key_type     _key,
        value_type&& _value
    )
    {
        return m_insert_impl(_key,
                             static_cast<value_type&&>(_value),
                             true);
    }

    // try_insert
    //   inserts only when the key is new. Returns false, and changes nothing,
    // when it is already there.
    template<bool W                                = k_writable,
             typename std::enable_if<W, int>::type = 0>
    bool try_insert(
        key_type          _key,
        const value_type& _value
    )
    {
        return m_insert_impl(_key,
                             _value,
                             false);
    }

    // 4.5    Erasure - MERGE BACK
    //--------------------------------------------------------------------------
    // erase
    //   removes the key. Then RESTORES COMPRESSION: a node left with no
    // children and no value is dropped, and a node left with exactly one child
    // and no value is merged into it. The merge concatenates two edge labels
    // into one, which re-brackets the address without changing it - so no
    // surviving key moves. Returns true when a key was removed.
    template<bool W                                = k_writable,
             typename std::enable_if<W, int>::type = 0>
    bool erase(
        key_type _key
    )
    {
        node_type* n = m_find_node(_key);

        if ( (n == nullptr) ||
             (!n->m_terminal.m_present) )
        {
            return false;
        }

        n->m_terminal    = DRadixTerminal<Value>();
        n->m_is_terminal = false;

        --m_count;

        m_recompress(n);

        return true;
    }

    template<bool W                                = k_writable,
             typename std::enable_if<W, int>::type = 0>
    void clear() D_NOEXCEPT
    {
        node_type* r = m_root_ptr();

        m_destroy_children(r);

        r->m_terminal    = DRadixTerminal<Value>();
        r->m_is_terminal = false;
        m_count          = 0u;

        return;
    }

    // 4.6    Prefix queries - the reason a trie exists
    //--------------------------------------------------------------------------
    // has_prefix
    //   is any stored key extended by _prefix? A prefix names a SUBTREE, and
    // that is the whole point of the prefix order: everything below a node
    // shares its address as a prefix.
    bool has_prefix(
        key_type _prefix
    ) const D_NOEXCEPT
    {
        return (m_find_prefix_root(_prefix) != nullptr);
    }

    // count_with_prefix
    //   how many stored keys begin with _prefix - the size of the subtree the
    // prefix names.
    size_type count_with_prefix(
        key_type _prefix
    ) const D_NOEXCEPT
    {
        const node_type* n = m_find_prefix_root(_prefix);

        return ( (n == nullptr) ? 0u : m_count_terminals(n) );
    }

    // longest_match
    //   the length of the longest stored key that is a PREFIX OF _key. The
    // deepest terminal on the descent path - which is a meet, again: the
    // greatest stored address below-or-equal _key in the prefix order.
    size_type longest_match(
        key_type _key
    ) const D_NOEXCEPT
    {
        const node_type* n    = m_root_ptr();
        std::size_t      pos  = 0u;
        std::size_t      best = 0u;

        if (n->m_terminal.m_present)
        {
            // the empty key is stored, and it is a prefix of everything
            best = 0u;
        }

        for (;;)
        {
            if (pos >= _key.size())
            {
                break;
            }

            unsigned char c = static_cast<unsigned char>(_key[pos]);

            const node_type* child = n->children.get(c);

            if (child == nullptr)
            {
                break;
            }

            re_std::string_view rest(_key.data() + pos,
                                     _key.size() - pos);
            re_std::string_view edge(child->m_edge.data(),
                                     child->m_edge.size());

            DTextPrefixMatchResult r = text_prefix_compare(rest,
                                                           edge);

            if (!r.m_edge_consumed)
            {
                break;   // the edge diverges: the descent stops here
            }

            pos += child->m_edge.size();
            n    = child;

            if (n->m_terminal.m_present)
            {
                best = pos;
            }
        }

        return best;
    }

    // 4.7    Axis declarations
    //--------------------------------------------------------------------------
    // what the structural probes cannot see.
    //   Three axes read this container WRONG, and on each the framework already
    // supplies the opt-in.  Measured against std::map (the reference ordered
    // associative), the tree agreed on capacity, storage, memory, order,
    // iteration and mutability - and disagreed on exactly these three.

    // SORTEDNESS. sortedness_of said `unordered` - "no comparator, sortedness
    // not applicable". But sorted enumeration is the DEFINING PROPERTY of a
    // radix tree: rank is monotone in the label, so the packed children are in
    // label order, so a preorder walk emits the keys sorted. Nothing sorts
    // them. std::map declares key_compare and reads `monotone`; so must this.
    // Without it, admits_sorted_enumeration was FALSE - the one thing the
    // structure is for was invisible.
    using key_compare = std::less<key_type>;

    // MULTIPLICITY. multiplicity_kind_of fell through to `unbounded_multiset`:
    // it probes insert(value_type) for a pair<iterator,bool>, and a radix
    // tree's insert takes (key, value) - two arguments - so the probe cannot
    // fire. The container was therefore claiming it admits DUPLICATE KEYS. It
    // cannot: the key IS the address, one node per address, and insert
    // OVERWRITES. m = 1. The static `DMultiplicity` constant is the documented
    // authoritative override for exactly this - a bound with no structural
    // tell.
    static D_CONSTEXPR std::size_t multiplicity = 1u;

    // STRUCTURE. structure_kind_of said `DFlat`. has_node_summand wants a
    // node_type that is ITSELF container-shaped, and container_depth walks the
    // value_type chain - which here is just Value, so depth 1. Neither probe
    // can see that a TRIE NESTS. This is precisely what the hierarchical tag
    // is documented for: "asserts nesting the chain cannot expose".
    using structure_category = DHierarchical;

    // 4.8    Iteration - walking the addresses, in order
    //--------------------------------------------------------------------------
    //   THE TREES HAD NO begin()/end(), AND THAT WAS NOT A COSMETIC GAP.  Two
    // thirds of the trait system keys on iterability:
    //
    //     is_copyable_container   = is_iterable_container && copy_constructible
    //     is_container_filterable, is_filter_source, is_range_constructible,
    //     is_range_insertable, the transform and merge traits ...
    //
    // all of it goes through begin()/end().  A container without them is not
    // "slightly less convenient"; it is INVISIBLE to the framework - every one
    // of those traits reported false, and none of them was wrong to.
    //
    //   The walk is DFS PREORDER over the children in byte order, which is
    // exactly ADDRESS ORDER: the packed child array is sorted by rank, a node's
    // address extends its parent's, so preorder emits the keys sorted.  Nothing
    // is sorted to make that true.
    //
    //   And the successor needs NO STACK.  Parent pointers plus rank() give it
    // in two moves: descend to the first child, or climb until a next sibling
    // exists - and rank(edge[0]) IS my index among my parent's children, so
    // "the next sibling" is one array step.

    class const_iterator
    {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = Value;
        using reference         = const Value&;
        using pointer           = const Value*;
        using difference_type   = std::ptrdiff_t;

        const_iterator() D_NOEXCEPT
            : m_root(nullptr),
              m_cur(nullptr)
        {}

        const_iterator(
            const node_type* _root,
            const node_type* _cur
        ) D_NOEXCEPT
            : m_root(_root),
              m_cur(_cur)
        {}

        reference operator*() const D_NOEXCEPT
        {
            return m_cur->m_terminal.m_value;
        }

        pointer operator->() const D_NOEXCEPT
        {
            return &m_cur->m_terminal.m_value;
        }

        // key
        //   the ADDRESS of the node we are sitting on, recovered by walking to
        // the root and concatenating the edge labels in reverse. The iterator
        // stores no key - it does not need to. The address is in the tree.
        std::string key() const
        {
            std::string      out;
            const node_type* n = m_cur;

            while ( (n != nullptr) &&
                    (n != m_root) )
            {
                out.insert(0u,
                           n->m_edge);
                n = n->parent;
            }

            return out;
        }

        const_iterator& operator++()
        {
            do
            {
                m_cur = m_next_dfs(m_cur,
                                   m_root);
            }
            while ( (m_cur != nullptr) &&
                    (!m_cur->m_terminal.m_present) );

            return *this;
        }

        const_iterator operator++(
            int
        )
        {
            const_iterator t = *this;

            ++(*this);

            return t;
        }

        bool operator==(
            const const_iterator& _o
        ) const D_NOEXCEPT
        {
            return (m_cur == _o.m_cur);
        }

        bool operator!=(
            const const_iterator& _o
        ) const D_NOEXCEPT
        {
            return (m_cur != _o.m_cur);
        }

    private:
        const node_type* m_root;
        const node_type* m_cur;

        // m_next_dfs the preorder successor. Descend to the first child if
        // there is one;
        // otherwise climb, and at each parent ask whether I have a next
        // sibling. rank(my first byte) is my own index, so the sibling is index
        // + 1.
        static
        const node_type* m_next_dfs(
            const node_type* _n,
            const node_type* _root
        ) D_NOEXCEPT
        {
            if (_n == nullptr)
            {
                return nullptr;
            }

            if (_n->children.size() > 0u)
            {
                return _n->children.slots()[0];   // byte order: the least label
            }

            while (_n != _root)
            {
                const node_type* p = _n->parent;

                unsigned char c = static_cast<unsigned char>(_n->m_edge[0]);

                std::size_t mine = p->children.rank(c);   // MY index

                if ((mine + 1u) < p->children.size())
                {
                    return p->children.slots()[mine + 1u];
                }

                _n = p;
            }

            return nullptr;
        }
    };

    using iterator = const_iterator;

    const_iterator begin() const D_NOEXCEPT
    {
        const node_type* r = m_root_ptr();

        if (r->m_terminal.m_present)
        {
            return const_iterator(r,
                                  r);  // the EMPTY key lives at the root
        }

        const_iterator i(r,
                         r);

        ++i;

        return i;
    }

    const_iterator end() const D_NOEXCEPT
    {
        return const_iterator(m_root_ptr(),
                              nullptr);
    }

    const_iterator cbegin() const D_NOEXCEPT
    {
        return begin();
    }

    const_iterator cend() const D_NOEXCEPT
    {
        return end();
    }

    /**
     * @brief Whether two trees hold the same keys with equal values.
     *
     * @note    As with std::map's: the order they were inserted in, and what
     *          either has reserved, make no difference. Needs Value's ==.
     *
     * @param[in] _other  the other tree.
     * @return `true` if every key of one is in the other with an equal value.
     */
    D_NODISCARD
    bool operator==(
        const DTextRadixTree& _other
    ) const
    {
        const_iterator at    = begin();
        const_iterator other = _other.begin();

        if (size() != _other.size())
        {
            return false;
        }

        for (; at != end(); ++at, ++other)
        {
            if ( (!(at.key() == other.key())) ||
                 (!(*at == *other)) )
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Whether two trees differ in a key or a value.
     *
     * @param[in] _other  the other tree.
     * @return `true` if they are not equal.
     */
    D_NODISCARD
    bool operator!=(
        const DTextRadixTree& _other
    ) const
    {
        return !(*this == _other);
    }

    // 4.9    The INVARIANTS, made executable
    //--------------------------------------------------------------------------
    // keys
    //   every stored key, recovered by WALKING AND CONCATENATING the edge
    // labels. This is address recovery: a node's address IS the concatenation
    // of the labels from the root, and this reconstructs it from the structure
    // rather than remembering it. In byte order, so the result is sorted.
    std::vector<std::string> keys() const
    {
        std::vector<std::string> out;
        std::string              acc;

        m_collect_keys(m_root_ptr(),
                       acc,
                       out);

        return out;
    }

    // round_trips
    //   THE CONTRACT. Every address recovered from the structure resolves back
    // to the node it was recovered from. find(key_of(n)) == n, for every n.
    bool round_trips() const D_NOEXCEPT
    {
        std::vector<std::string> ks = keys();

        if (ks.size() != m_count)
        {
            return false;   // the structure holds a different number of keys
        }                   // than we think we stored

        for (std::size_t i = 0u; i < ks.size(); ++i)
        {
            re_std::string_view k(ks[i].data(),
                                  ks[i].size());

            if (find(k) == nullptr)
            {
                return false;
            }
        }

        return true;
    }

    // is_compressed
    //   THE COMPRESSION INVARIANT. Every node is the root, or terminal, or has
    // at least two children. A non-root, non-terminal node with exactly one
    // child is a chain that should have been collapsed.
    bool is_compressed() const D_NOEXCEPT
    {
        return m_check_compressed(m_root_ptr(),
                                  true);
    }

    // node_count
    //   how many nodes the tree occupies. Compression is what keeps this near
    // the number of keys rather than the number of BYTES in them.
    size_type node_count() const D_NOEXCEPT
    {
        return m_count_nodes(m_root_ptr());
    }

private:
    storage_type m_store;
    size_type    m_count;

    // 4.10   Root
    //--------------------------------------------------------------------------
    node_type* m_root_ptr() const D_NOEXCEPT
    {
        return m_root_ptr_impl(
                   typename std::integral_constant<bool, k_fixed>::type());
    }

    node_type* m_root_ptr_impl(
        std::true_type /*_fixed*/
    ) const D_NOEXCEPT
    {
        return const_cast<node_type*>(&m_store.m_nodes[0]);
    }

    node_type* m_root_ptr_impl(
        std::false_type /*_fixed*/
    ) const D_NOEXCEPT
    {
        return m_store.m_root;
    }

    void m_init_root()
    {
        m_init_root_impl(
            typename std::integral_constant<bool, k_fixed>::type());

        return;
    }

    void m_init_root_impl(
        std::true_type /*_fixed*/
    )
    {
        for (std::size_t i = 0u;
             i < ((Capacity > 0u) ? Capacity : 1u);
             ++i)
        {
            m_store.m_used[i] = false;
        }

        m_store.m_used[0]  = true;   // slot 0 is ALWAYS the root
        m_store.m_count    = 1u;
        m_store.m_nodes[0].m_edge.clear();
        m_store.m_nodes[0].m_terminal    = DRadixTerminal<Value>();
        m_store.m_nodes[0].m_is_terminal = false;
        m_store.m_nodes[0].parent        = nullptr;
        m_store.m_nodes[0].children.clear();

        return;
    }

    void m_init_root_impl(
        std::false_type /*_fixed*/
    )
    {
        m_store.m_root  = new node_type();
        m_store.m_count = 1u;

        return;
    }

    // 4.11   Node allocation
    //--------------------------------------------------------------------------
    node_type* m_allocate_node(
        re_std::string_view _edge,
        bool                _is_terminal
    )
    {
        return m_allocate_node_impl(
                   _edge,
                   _is_terminal,
                   typename std::integral_constant<bool, k_fixed>::type());
    }

    node_type* m_allocate_node_impl(
        re_std::string_view _edge,
        bool                _is_terminal,
        std::true_type      /*_fixed*/
    )
    {
        for (std::size_t i = 1u; i < Capacity; ++i)   // 0 is the root
        {
            if (!m_store.m_used[i])
            {
                node_type& n = m_store.m_nodes[i];

                n.m_edge.assign(_edge.data(),
                                _edge.size());
                n.m_terminal    = DRadixTerminal<Value>();
                n.m_is_terminal = _is_terminal;
                n.parent        = nullptr;
                n.children.clear();

                m_store.m_used[i] = true;
                ++m_store.m_count;

                return &n;
            }
        }

        internal::container_fail_alloc();
    }

    node_type* m_allocate_node_impl(
        re_std::string_view _edge,
        bool                _is_terminal,
        std::false_type     /*_fixed*/
    )
    {
        node_type* n = new node_type(_edge,
                                     _is_terminal);

        ++m_store.m_count;

        return n;
    }

    void m_free_node(
        node_type* _node
    ) D_NOEXCEPT
    {
        m_free_node_impl(
            _node,
            typename std::integral_constant<bool, k_fixed>::type());

        return;
    }

    void m_free_node_impl(
        node_type*     _node,
        std::true_type /*_fixed*/
    ) D_NOEXCEPT
    {
        std::size_t i = static_cast<std::size_t>(_node - &m_store.m_nodes[0]);

        if (i == 0u)
        {
            return;   // never free the root
        }

        _node->m_edge.clear();
        _node->m_terminal    = DRadixTerminal<Value>();
        _node->m_is_terminal = false;
        _node->parent        = nullptr;
        _node->children.clear();

        m_store.m_used[i] = false;
        --m_store.m_count;

        return;
    }

    void m_free_node_impl(
        node_type*      _node,
        std::false_type /*_fixed*/
    ) D_NOEXCEPT
    {
        delete _node;
        --m_store.m_count;

        return;
    }

    // 4.12   Teardown
    //--------------------------------------------------------------------------
    void m_destroy_children(
        node_type* _node
    ) D_NOEXCEPT
    {
        node_type* const* kids = _node->children.slots();
        std::size_t       n    = _node->children.size();

        for (std::size_t i = 0u; i < n; ++i)
        {
            m_destroy_subtree(kids[i]);
        }

        _node->children.clear();

        return;
    }

    void m_destroy_subtree(
        node_type* _node
    ) D_NOEXCEPT
    {
        if (_node == nullptr)
        {
            return;
        }

        m_destroy_children(_node);
        m_free_node(_node);

        return;
    }

    void m_destroy_all() D_NOEXCEPT
    {
        node_type* r = m_root_ptr();

        if (r == nullptr)
        {
            return;
        }

        m_destroy_children(r);

        m_destroy_root_impl(
            typename std::integral_constant<bool, k_fixed>::type());

        return;
    }

    void m_destroy_root_impl(
        std::true_type /*_tag*/
    ) D_NOEXCEPT
    {
        return;
    }

    void m_destroy_root_impl(
        std::false_type /*_tag*/
    ) D_NOEXCEPT
    {
        delete m_store.m_root;
        m_store.m_root = nullptr;

        return;
    }

    // 4.13   Deep copy / move
    //--------------------------------------------------------------------------
    void m_copy_children(
        const node_type* _src,
        node_type*       _dst
    )
    {
        node_type* const* kids = _src->children.slots();
        std::size_t       n    = _src->children.size();

        // the packed array is already in byte order, so every set() below
        // lands at the end - an append, not an insertion.
        for (std::size_t i = 0u; i < n; ++i)
        {
            unsigned char c = static_cast<unsigned char>(kids[i]->m_edge[0]);

            _dst->children.set(c,
                               m_copy_subtree(kids[i],
                                              _dst));
        }

        return;
    }

    node_type* m_copy_subtree(
        const node_type* _src,
        node_type*       _parent
    )
    {
        re_std::string_view e(_src->m_edge.data(),
                              _src->m_edge.size());

        node_type* n = m_allocate_node(e,
                                       _src->m_is_terminal);

        n->m_terminal = _src->m_terminal;
        n->parent     = _parent;

        m_copy_children(_src,
                        n);

        return n;
    }

    // m_move_from steals _other's children. A fixed pool cannot be stolen from
    // (the nodes live inside the object), so that case deep-copies and clears
    // the source - which is what a move must do when the storage is in-object.
    void m_move_from(
        DTextRadixTree&& _other
    )
    {
        node_type* src = _other.m_root_ptr();
        node_type* dst = m_root_ptr();

        dst->m_terminal    = src->m_terminal;
        dst->m_is_terminal = src->m_is_terminal;

        m_move_children_impl(
            src,
            dst,
            _other,
            typename std::integral_constant<bool, k_fixed>::type());

        m_count = _other.m_count;

        _other.m_reset_after_move();

        return;
    }

    void m_move_children_impl(
        node_type*      _src,
        node_type*      _dst,
        DTextRadixTree& /*_other*/,
        std::true_type  /*_fixed*/
    )
    {
        // storage inside the node cannot be taken, only copied
        m_copy_children(_src,
                        _dst);

        return;
    }

    void m_move_children_impl(
        node_type*      _src,
        node_type*      _dst,
        DTextRadixTree& _other,
        std::false_type /*_fixed*/
    )
    {
        _dst->children.adopt(_src->children);   // steal the whole map

        node_type* const* kids = _dst->children.slots();
        std::size_t       n    = _dst->children.size();

        for (std::size_t i = 0u; i < n; ++i)
        {
            kids[i]->parent = _dst;
        }

        m_store.m_count += (_other.m_store.m_count - 1u);
        _other.m_store.m_count = 1u;

        return;
    }

    void m_reset_after_move() D_NOEXCEPT
    {
        node_type* r = m_root_ptr();

        m_destroy_children(r);

        r->m_terminal    = DRadixTerminal<Value>();
        r->m_is_terminal = false;
        m_count          = 0u;

        return;
    }

    void m_swap_with(
        DTextRadixTree& _other
    )
    {
        // a fixed pool is in-object, so a pointer swap is not available; the
        // copy-and-swap idiom degrades to a copy either way.
        node_type* r = m_root_ptr();

        m_destroy_children(r);

        r->m_terminal    = _other.m_root_ptr()->m_terminal;
        r->m_is_terminal = _other.m_root_ptr()->m_is_terminal;

        m_copy_children(_other.m_root_ptr(),
                        r);

        m_count = _other.m_count;

        return;
    }

    // 4.14   Descent
    //--------------------------------------------------------------------------
    // m_find_node
    //   the node whose ADDRESS is exactly _key, or null. This is resolve: fold
    // the descent step along the key, one edge at a time.
    node_type* m_find_node(
        key_type _key
    ) const D_NOEXCEPT
    {
        node_type*  n   = m_root_ptr();
        std::size_t pos = 0u;

        while (pos < _key.size())
        {
            unsigned char c = static_cast<unsigned char>(_key[pos]);

            node_type* child = n->children.get(c);

            if (child == nullptr)
            {
                return nullptr;
            }

            re_std::string_view rest(_key.data() + pos,
                                     _key.size() - pos);
            re_std::string_view edge(child->m_edge.data(),
                                     child->m_edge.size());

            DTextPrefixMatchResult r = text_prefix_compare(rest,
                                                           edge);

            // The edge must be FULLY consumed to step past it. If it is not,
            // the key either diverges from it or ends inside it - and a key
            // that ends inside an edge names no node at all, because the edge
            // is one label, not a run of them.
            if (!r.m_edge_consumed)
            {
                return nullptr;
            }

            pos += child->m_edge.size();
            n    = child;
        }

        return n;
    }

    // m_find_prefix_root
    //   the node whose subtree holds exactly the keys extended by _prefix.
    // Unlike m_find_node, the prefix MAY end inside an edge - a prefix names a
    // set of addresses, not one address, and the set is the subtree hanging
    // below the edge it ends inside.
    node_type* m_find_prefix_root(
        key_type _prefix
    ) const D_NOEXCEPT
    {
        node_type*  n   = m_root_ptr();
        std::size_t pos = 0u;

        while (pos < _prefix.size())
        {
            unsigned char c = static_cast<unsigned char>(_prefix[pos]);

            node_type* child = n->children.get(c);

            if (child == nullptr)
            {
                return nullptr;
            }

            re_std::string_view rest(_prefix.data() + pos,
                                     _prefix.size() - pos);
            re_std::string_view edge(child->m_edge.data(),
                                     child->m_edge.size());

            DTextPrefixMatchResult r = text_prefix_compare(rest,
                                                           edge);

            if (r.m_edge_consumed)
            {
                pos += child->m_edge.size();
                n    = child;

                continue;
            }

            // the prefix ran out INSIDE this edge. If it is a prefix of the
            // edge, the whole subtree below matches; otherwise nothing does.
            return ( r.m_key_consumed ? child : nullptr );
        }

        return n;
    }

    // 4.15   The split - at the meet
    //--------------------------------------------------------------------------
    // m_split_edge
    //   splits _node's edge at _split_pos - which the caller has computed as
    // |lcp(key, edge)|, THE MEET - and returns the node at which a key with
    // remainder _remaining_key should terminate.
    //
    //   Before:      parent --[abcdef]--> node(subtree)
    //   After:       parent --[abc]-----> node --[def]--> lower(subtree)
    //                                        \--[xyz]--> branch   (if any)
    //
    //   The subtree, the terminal value, and the children all move DOWN to
    //   `lower`; `node` keeps only the shared prefix and becomes a waypoint.
    // Every address below is unchanged, because abc + def == abcdef: the split
    // RE-BRACKETS the concatenation without changing it. That is the only
    // reason this is allowed, and it is why the split point must be the meet.
    node_type* m_split_edge(
        node_type*          _node,
        std::size_t         _split_pos,
        re_std::string_view _remaining_key
    )
    {
        // the lower half keeps everything that was below the split
        re_std::string_view lower_edge(_node->m_edge.data() + _split_pos,
                                       _node->m_edge.size() - _split_pos);

        //   Every node, and the lower half's copy of the terminal, comes
        // before the tree changes: a fixed tree that is full throws bad_alloc
        // from the second allocation, and the tree must still be the tree it
        // was, every node compressed and none of the slab lost.
        node_type* lower  = m_allocate_node(lower_edge,
                                            _node->m_is_terminal);
        node_type* branch = nullptr;

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
        try
        {
            if (!_remaining_key.empty())
            {
                branch = m_allocate_node(_remaining_key,
                                         true);
            }

            lower->m_terminal = _node->m_terminal;
        }
        catch (...)
        {
            if (branch != nullptr)
            {
                m_free_node(branch);
            }

            m_free_node(lower);

            throw;
        }
#else
        if (!_remaining_key.empty())
        {
            branch = m_allocate_node(_remaining_key,
                                     true);
        }

        lower->m_terminal = _node->m_terminal;
#endif  // D_ENV_CPP98_HAS_EXCEPTION

        lower->parent = _node;

        // the WHOLE subtree moves down, in one adopt
        lower->children.adopt(_node->children);

        {
            node_type* const* kids = lower->children.slots();
            std::size_t       n    = lower->children.size();

            for (std::size_t i = 0u; i < n; ++i)
            {
                kids[i]->parent = lower;
            }
        }

        // the upper half keeps only the shared prefix, and becomes a waypoint
        _node->m_edge.resize(_split_pos);
        _node->m_terminal    = DRadixTerminal<Value>();
        _node->m_is_terminal = false;
        _node->children.clear();

        unsigned char lc = static_cast<unsigned char>(lower->m_edge[0]);

        _node->children.set(lc,
                            lower);

        // and the new key branches off here
        if (branch == nullptr)
        {
            return _node;   // the key ends exactly at the meet
        }

        branch->parent = _node;

        unsigned char bc = static_cast<unsigned char>(_remaining_key[0]);

        _node->children.set(bc,
                            branch);

        return branch;
    }

    // 4.16   Insertion
    //--------------------------------------------------------------------------
    template<typename FwdValue>
    bool m_insert_impl(
        key_type   _key,
        FwdValue&& _value,
        bool       _overwrite
    )
    {
        node_type*  n   = m_root_ptr();
        std::size_t pos = 0u;

        for (;;)
        {
            if (pos >= _key.size())
            {
                // the key ends HERE. Either this node already holds it, or it
                // becomes a terminal.
                if (n->m_terminal.m_present)
                {
                    if (!_overwrite)
                    {
                        return false;
                    }

                    n->m_terminal.m_value =
                        static_cast<FwdValue&&>(_value);

                    return false;   // not a new key
                }

                n->m_terminal.m_present = true;
                n->m_terminal.m_value   = static_cast<FwdValue&&>(_value);
                n->m_is_terminal        = true;

                ++m_count;

                return true;
            }

            unsigned char c = static_cast<unsigned char>(_key[pos]);

            node_type* child = n->children.get(c);

            re_std::string_view rest(_key.data() + pos,
                                     _key.size() - pos);

            if (child == nullptr)
            {
                // nothing starts with this byte: the whole remainder becomes
                // one compressed edge. This is compression, on the way in.
                node_type* leaf = m_allocate_node(rest,
                                                  true);

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
                try
                {
                    leaf->m_terminal.m_value = static_cast<FwdValue&&>(_value);
                }
                catch (...)
                {
                    m_free_node(leaf);

                    throw;
                }
#else
                leaf->m_terminal.m_value = static_cast<FwdValue&&>(_value);
#endif  // D_ENV_CPP98_HAS_EXCEPTION

                leaf->m_terminal.m_present = true;
                leaf->parent               = n;

                n->children.set(c,
                                leaf);

                ++m_count;

                return true;
            }

            re_std::string_view edge(child->m_edge.data(),
                                     child->m_edge.size());

            DTextPrefixMatchResult r = text_prefix_compare(rest,
                                                           edge);

            if (r.m_edge_consumed)
            {
                // the edge matches entirely: step past it and carry on
                pos += child->m_edge.size();
                n    = child;

                continue;
            }

            // THE EDGE DIVERGES.  Split it at the meet, and terminate the new
            // key at (or below) the split point.  r.m_common_len is |lcp|, and
            // it is >= 1 because the first byte matched by construction.
            re_std::string_view tail(rest.data() + r.m_common_len,
                                     rest.size() - r.m_common_len);

            node_type* target = m_split_edge(child,
                                             r.m_common_len,
                                             tail);

            if (target->m_terminal.m_present)
            {
                if (!_overwrite)
                {
                    return false;
                }

                target->m_terminal.m_value =
                    static_cast<FwdValue&&>(_value);

                return false;
            }

            target->m_terminal.m_present = true;
            target->m_terminal.m_value   = static_cast<FwdValue&&>(_value);
            target->m_is_terminal        = true;

            ++m_count;

            return true;
        }
    }

    // 4.17   The merge - restore compression
    //--------------------------------------------------------------------------
    // m_recompress
    //   walks UP from a node that just lost its value, restoring the
    // invariant: every node is the root, or terminal, or has at least two
    // children.
    //
    //   Two repairs, and both preserve every surviving address:
    //     - a leaf with no value is DROPPED (it named nothing and led nowhere)
    //     - a valueless node with one child is MERGED into it: the two edge
    //       labels concatenate. abc + def == abcdef. The address is the
    //       concatenation, so it does not move.
    void m_recompress(
        node_type* _node
    ) D_NOEXCEPT
    {
        node_type* n = _node;

        while ( (n != nullptr) &&
                (n != m_root_ptr()) )
        {
            node_type* parent = n->parent;

            if (n->m_terminal.m_present)
            {
                break;   // it still holds a key: it stays, and so do its edges
            }

            std::size_t kids = n->child_count();

            if (kids == 0u)
            {
                // a leaf with no value: it names nothing.  Drop it.
                unsigned char c = static_cast<unsigned char>(n->m_edge[0]);

                parent->children.erase(c);

                m_free_node(n);

                n = parent;

                continue;
            }

            if (kids == 1u)
            {
                // one child, no value: a chain.  MERGE.
                node_type* kid = n->sole_child();

                // the concatenation - this is the whole of the theorem
                std::string merged = n->m_edge + kid->m_edge;

                unsigned char c = static_cast<unsigned char>(n->m_edge[0]);

                kid->m_edge = merged;
                kid->parent = parent;

                parent->children.set(c,
                                     kid);

                n->clear_children();

                m_free_node(n);
            }

            break;   // >= 2 children: the invariant holds from here up
        }

        return;
    }

    // 4.18   Walks
    //--------------------------------------------------------------------------
    void m_collect_keys(
        const node_type*          _node,
        std::string&              _acc,
        std::vector<std::string>& _out
    ) const
    {
        if (_node->m_terminal.m_present)
        {
            _out.push_back(_acc);
        }

        // byte order, for free: rank is monotone in the byte, so the packed
        // array IS sorted. keys() comes out sorted without sorting.
        node_type* const* kids = _node->children.slots();
        std::size_t       n    = _node->children.size();

        for (std::size_t i = 0u; i < n; ++i)
        {
            std::size_t before = _acc.size();

            _acc += kids[i]->m_edge;               // the CONCATENATION

            m_collect_keys(kids[i],
                           _acc,
                           _out);

            _acc.resize(before);
        }

        return;
    }

    size_type m_count_terminals(
        const node_type* _node
    ) const D_NOEXCEPT
    {
        size_type n = ( _node->m_terminal.m_present ? 1u : 0u );

        node_type* const* kids = _node->children.slots();
        std::size_t       kn   = _node->children.size();

        for (std::size_t i = 0u; i < kn; ++i)
        {
            n += m_count_terminals(kids[i]);
        }

        return n;
    }

    size_type m_count_nodes(
        const node_type* _node
    ) const D_NOEXCEPT
    {
        size_type n = 1u;

        node_type* const* kids = _node->children.slots();
        std::size_t       kn   = _node->children.size();

        for (std::size_t i = 0u; i < kn; ++i)
        {
            n += m_count_nodes(kids[i]);
        }

        return n;
    }

    bool m_check_compressed(
        const node_type* _node,
        bool             _is_root
    ) const D_NOEXCEPT
    {
        if ( (!_is_root)                     &&
             (!_node->m_terminal.m_present)  &&
             (_node->child_count() < 2u) )
        {
            return false;   // a chain that should have been collapsed
        }

        node_type* const* kids = _node->children.slots();
        std::size_t       n    = _node->children.size();

        for (std::size_t i = 0u; i < n; ++i)
        {
            if (!m_check_compressed(kids[i],
                                    false))
            {
                return false;
            }
        }

        return true;
    }
};


//==============================================================================
// 5.  NAMED SUBTYPES
//==============================================================================

// DDynTextRadixTree
//   heap-backed, writable, unbounded.
template<typename Value>
using DDynTextRadixTree =
    DTextRadixTree<Value, 0,
                    DContainerOption::writable |
                    DContainerOption::dynamic_size>;

// DFixedTextRadixTree
//   a slab of Capacity nodes; insertion throws bad_alloc when exhausted.
template<typename    Value,
         std::size_t Capacity>
using DFixedTextRadixTree =
    DTextRadixTree<Value, Capacity,
                    DContainerOption::writable |
                    DContainerOption::fixed_size>;

// DImmutableTextRadixTree
//   read-only: the mutators are SFINAE'd away.
template<typename Value>
using DImmutableTextRadixTree =
    DTextRadixTree<Value, 0,
                    DContainerOption::immutable |
                    DContainerOption::dynamic_size>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_RADIX_TEXT_RADIX_TREE_HPP
