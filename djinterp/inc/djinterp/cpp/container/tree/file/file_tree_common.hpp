/*******************************************************************************
* djinterp [container]                                      file_tree_common.hpp
*
* The OS-independent file tree, templated on a scanner policy.
*   This header carries the greatest common subset shared by every
* platform-specific file_tree backend: the payload type, the string pool, the
* (parent, name) hash index, addressing, traversal, filtering, and manual
* mutation. None of this code touches an OS API.
*   The platform seam is a single customization point: a *scanner policy*.
* DFileTreeCore is templated on that policy and exposes a DScanContext to it -
* a narrow interface granting exactly the operations a scanner needs (intern a
* name, link a child, recurse) without exposing core internals. Each OS header
* supplies one scanner policy; the file_tree.hpp umbrella maps an
* DOperatingSystem enum value onto the right policy.
*   What changed, and why:
*     1. It did not compile. full_path(), visit_depth_first(), and
*        visit_breadth_first() reached DArenaNode's links as though they were
*        accessor functions - id->parent(), .last_child(), .prev_sibling(),
*        .next_sibling() - but DArenaNode exposes them as public members, which
*        is how file_tree_path.hpp and file_tree_filter.hpp read them, and how
*        this file itself read .data and (in one place) .first_child. The error
*        is latent because members of a class template are only checked when
*        instantiated; the first call to full_path() is a hard error. Fixed.
*     2. The address did not resolve. full_path(n) walked the parent chain to
*        the root and included the root's own name; resolve(p) starts at the
*        root and descends. They disagreed by exactly one component, so
*        resolve(full_path(n)) == null_file_node, never n. The round trip - the
*        one contract an addressable container owes - was broken for every node
*        in the tree, and it took every path predicate down with it:
*        by_path_prefix("src") could never match, because every full_path began
*        "project/...". The root contributes no label. address() now names a
*        node the way resolve() reads it, and the round trip holds.
*     3. full_path() was also not a path. scan("/home/me/project") kept only the
*        leaf of the scanned path as the root's name and discarded "/home/me",
*        so full_path() returned "project/src/main.cpp" - not an address in this
*        tree, and not a path you could open either. The scan root is now
*        retained, so full_path() is once again an openable filesystem path and
*        address() is the tree-relative name. They are different things and this
*        file no longer conflates them.
*     4. Separation was assumed, never enforced, and silently breakable. The
*        lookup is a map from (parent, name) to one id, written with
*        `m_lookup[key] = id`. Two children of one parent bearing one name
*        therefore did not collide loudly - the second quietly overwrote the
*        first, leaving a node that exists in the arena, hangs in the sibling
*        chain, is walked by every traversal, and cannot be addressed. A real
*        filesystem never hands us that, but add_child() is public and did no
*        check. Insertion now preserves separation by construction.
*     5. depth was the level. visit_depth_first / visit_breadth_first report the
*        distance down from the root, which is the level (lambda); the spec
*        reserves depth for a node's height, measured to its deepest leaf. Both
*        now exist and are named apart.
*   The spec: a file tree is the addressable container. Every other hierarchical
* container has to be told what its labels are. A file tree is born with them: a
* filename is a label, a path is an address, and resolve() is the fold of the
* descent step along a word of labels. This is the addressability axis in its
* native habitat, and that makes its two obligations concrete rather than
* abstract:
*   Separation (mu_1, read sibling-wise). A directory cannot hold two entries of
* one name. That is not our rule, it is the filesystem's, and it is exactly what
* makes a path resolve to at most one file. The tree must not be able to
* represent a violation, or it stops being addressable while still looking fine.
*   The round trip. resolve(address(n)) == n, for every n. round_trips() checks
* it; the whole of section 6.4 exists to keep it true.
*   Filtering. Dropping a directory severs every descent through it, and the
* addresses of everything beneath it cease to resolve. So a selection preserves
* the survivors' addresses if and only if the retained set is prefix-closed
* (ancestor-closed) - and "*.cpp" is not ancestor-closed, since no directory is
* named *.cpp. Keeping only the matching nodes would therefore return a tree
* with no directories and no paths. filter() keeps the ancestor-closure: the
* matches and the directories that lead to them. That is `tree -P '*.cpp'`, and
* it is the only total, addressability-preserving reading. DFileTreeQuery
* (file_tree_filter.hpp) is the other reading - a flat gather that builds no
* tree and so raises no structural question. Both are wanted; they are not the
* same operation.
*   Renaming. A map over names keeps every position, and so keeps every path -
* but only while the names stay apart. A rename that is not injective on
* siblings collides two entries onto one name, and on a filesystem that is not
* an abstraction being violated, it is two files becoming one.
* rename_preserves_separation() decides it before the rename is applied.
*   Case folding (a known, deliberate divergence). The index compares names
* byte-exactly. NTFS and APFS (in its default configuration) fold case, so on
* those hosts "README" and "readme" name one file - the filesystem's labelling
* is coarser than ours. A scan can never hand us both, so the tree stays
* separating; but resolve("readme") will not find "README". The labelling
* function is the filesystem's, not the byte string's, and where the two differ
* this index follows the bytes. find_child() is public so a caller who needs the
* host's folding can descend on their own terms.
*   Contents:
*     - DFileType           kind of filesystem entry
*     - file_entry          fixed-size arena payload (pooled name + type + size)
*     - DScanContext        narrow builder interface handed to a scanner policy
*     - DNullScanner        fallback policy (no OS support; scans nothing)
*     - DFileTreeCore       the OS-independent tree, templated on a scanner
*   Encoding:
*     - All names are stored as UTF-8. Wide-character platforms convert at the
*       scanner boundary before calling DScanContext::intern_child.
*
* HOW TO USE
* ----------
*   Included by file_tree.hpp; a scanner policy fills a DFileTreeCore through
* the DScanContext it is given, and the core does the rest: resolve, address,
* full_path, traversal, filter and mutation.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_tree_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DFileType
    ---------
2.  file_entry
    ----------
3.  NODE STORAGE (arena -> pool)
    ----------------------------
4.  DScanContext
    ------------
5.  DNullScanner
    ------------
6.  DFileTreeCore
    -------------
    1.  The guard
    2.  Axes and options surface
    3.  Construction / scanning
    4.  Addressability
    5.  Name access
    6.  Element access + traversal
    7.  Filterability
    8.  Transformability
    9.  Mutation
    10. Scanner-facing builder (used via DScanContext)
    11. Node creation (was arena.allocate + arena.append_child)
    12. String pool
    13. Addressing helpers
    14. Filter / rename helpers
    15. Hash index
    16. Members
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_TREE_COMMON_HPP
#define DJINTERP_CONTAINER_TREE_FILE_TREE_COMMON_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// only meaningful in C++ mode
#ifndef __cplusplus
    #error "file_tree_common.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// std
#include <cstddef>        // std::size_t
#include <cstring>        // std::strlen, std::memcmp
#include <new>            // placement new into a pool slot
#include <string>         // std::string
#include <type_traits>    // std::enable_if, std::is_base_of
#include <unordered_map>  // std::unordered_map
#include <unordered_set>  // filter()'s keep-set: a pointer indexes nothing
#include <vector>         // std::vector
// djinterp
#include "../../../djinterp.hpp"                    // framework root
#include "../../container_failure.hpp"  // internal::container_fail_alloc
#include "./fs_os.hpp"                              // re-exported:
                                                    // DOperatingSystem
#include "../../../memory/pool.hpp"                 // DPool, DRawPool:
                                                    // the node pool
#include "../../container_options.hpp"              // the nine axes
#include "../../../meta/hierarchical.hpp"           // structure_category
#include "../../../meta/type_traits.hpp"            // clean_t, void_t
#include "../../../functional/function_traits.hpp"  // is_invocable_with
#include "../../../../c/util/dhash.h"               // d_hash_fnv1a64_*
// config
#include "../../../../config/cpp/container/tree/file/cfg_filesys.h"  // D_FILESYS_ENABLE_*
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                          // uint16_t, uint32_t,
                                                          // uint64_t, uintptr_t
//   function_traits.hpp is where is_invocable_with, the one probe this header
// uses, is defined. (functional_common.hpp and predicate.hpp once declared
// two incompatible is_predicate templates and could not share a unit; since
// d5637dd there is one, variadic, in functional_common.hpp, and the file
// tree's filter, which takes predicate.hpp, shares a unit with either.)

NS_DJINTERP


//==============================================================================
// 1.  DFileType
//==============================================================================

// DFileType
//   enum: the kind of filesystem entry a node represents.
enum DFileType : re_std::uint8_t
{
    file_type_unknown   = 0,
    file_type_regular   = 1,
    file_type_directory = 2,
    file_type_symlink   = 3,
    file_type_other     = 4
};


//==============================================================================
// 2.  file_entry
//==============================================================================

// DFileEntry
//   struct: payload stored in each arena node. Names live in a separate string
// pool, referenced by offset + length, keeping the node fixed-size and
// cache-dense. NOTE. A file_entry does NOT carry its name; it carries a
// REFERENCE into the pool. So a predicate over a bare file_entry can test type
// and size but cannot see the name - which is why the useful predicate shape
// here is bool(DFileNodeId), taking the tree along. filter() accepts both (see
// section 6.7).
struct DFileEntry
{
    re_std::uint32_t name_offset;
    re_std::uint16_t name_length;
    DFileType        type;
    re_std::uint8_t  m_pad0;
    re_std::uint64_t size;

    // file_entry (default)
    DFileEntry()
        : name_offset (0),
          name_length (0),
          type        (file_type_unknown),
          m_pad0       (0),
          size        (0)
    {}

    // file_entry (parameterized)
    DFileEntry(
        re_std::uint32_t _name_offset,
        re_std::uint16_t _name_length,
        DFileType        _type,
        re_std::uint64_t _size
    )
        : name_offset (_name_offset),
          name_length (_name_length),
          type        (_type),
          m_pad0       (0),
          size        (_size)
    {}
};


//==============================================================================
// 3.  NODE STORAGE (arena -> pool)
//==============================================================================
//   The index-based arena is GONE.  Nodes now live in a djinterp pool
// (memory/pool.hpp, over the C kernel dj_pool), which vends raw slots
// (acquire()) and never moves one, so a node HANDLE is a POINTER, not a
// dense uint32 index into a vector.
//
//   DFileNodeId therefore changes meaning: it is still the opaque handle every
// caller passes around, resolve() returns, and every bool(DFileNodeId)
// predicate takes - so the public surface survives - but it no longer indexes
// anything. The two places that cared:
//     - lookup_key() seeded the hash with the parent's INDEX; it now seeds with
//       the parent's ADDRESS (uintptr_t).
//     - filter() marked its keep-set in a vector sized by arena.size(); a
//       pointer indexes nothing, so the keep-set is now a hash set.
//
//   AND ONE THING THAT MATTERS FAR MORE THAN EITHER  ->  see the static_assert
// in DFileTreeCore.  A pool is only pointer-stable under SOME block policies.

// DFileNode
//   struct: a node of the tree. Lives in the pool; linked to its neighbours by
// pointer. Was DArenaNode<file_entry>, whose links were dense indices.
struct DFileNode
{
    DFileEntry data;

    DFileNode* parent;
    DFileNode* first_child;
    DFileNode* last_child;
    DFileNode* next_sibling;
    DFileNode* prev_sibling;

    DFileNode()
        : data         (),
          parent       (nullptr),
          first_child  (nullptr),
          last_child   (nullptr),
          next_sibling (nullptr),
          prev_sibling (nullptr)
    {}
};

// DFileNodeId / null_file_node
//   the node HANDLE. A pointer into the pool, not an index.
using DFileNodeId = DFileNode*;

D_STATIC_CONSTEXPR DFileNodeId null_file_node = nullptr;


//==============================================================================
// 4.  DScanContext
//==============================================================================

// forward declarations
// forward declaration so DScanContext can name the core. The trailing option
// pack carries the framework's per-axis options (container_options.hpp) into
// the container; it must appear here or the friendship below names a DIFFERENT
// template and grants nothing.
template<typename    Scanner,
         typename    Pool,
         typename... Options>
class DFileTreeCore;

// DScanContext
//   class: the narrow interface a scanner policy uses to build the tree. It
// owns no state of its own - it is a thin, non-owning view onto a
// DFileTreeCore that exposes exactly two operations: intern_child(parent,
// name, len, type, size) -> DFileNodeId interns the UTF-8 name, allocates a
// node, links it under parent, registers the (parent, name) lookup, and returns
// the new node id. recurse(dir_path, node) re-enters the active scanner policy
// for a child directory. Routed through the context so the policy never needs a
// pointer back to the core or knowledge of its template parameters. Templated
// on the CORE, not the scanner, so a core carrying options is still nameable;
// the scanner is read back off it. Every scanner takes its context as a deduced
// template parameter, so no backend needs to change.
template<typename Core>
class DScanContext
{
public:
    using core_type    = Core;
    using scanner_type = typename Core::scanner_type;

    explicit
    DScanContext(
        core_type& _core
    )
        : m_core(_core)
    {}

    // intern_child
    //   interns a child under _parent and returns its node id. SEPARATION. If
    // _parent already holds a child of this name, that child's id is returned
    // and NO second node is made. A directory cannot hold two entries of one
    // name; permitting it here would create a node that every traversal walks
    // and no address reaches.
    DFileNodeId intern_child(
        DFileNodeId      _parent,
        const char*      _name,
        std::size_t      _len,
        DFileType        _type,
        re_std::uint64_t _size
    )
    {
        return m_core.m_intern_child(_parent,
                                     _name,
                                     _len,
                                     _type,
                                     _size);
    }

    // recurse
    //   descends into a child directory via the active scanner.
    void recurse(
        const std::string& _dir_path,
        DFileNodeId        _node
    )
    {
        scanner_type::scan(*this,
                           _dir_path,
                           _node);

        return;
    }

private:
    core_type& m_core;
};


//==============================================================================
// 5.  DNullScanner
//==============================================================================

// DNullScanner
//   policy: the fallback scanner. Compiles everywhere and scans nothing.
// Selected when a requested DOperatingSystem has no backend compiled into the
// current build, so that DFileTree<DOperatingSystem::X> always instantiates.
struct DNullScanner
{
    // scan
    //   no-op. A null scanner produces a root-only tree.
    template<typename Ctx>
    static
    void scan(
        Ctx&               /*_ctx*/,
        const std::string& /*_dir_path*/,
        DFileNodeId        /*_parent*/
    )
    {
        return;
    }
};


//==============================================================================
// 6.  DFileTreeCore
//==============================================================================

// DFileTreeCore
//   class: the OS-independent file tree. Holds the arena, the string pool, the
// scan root, and the (parent, name) hash index, and implements everything that
// does not require an OS call: ADDRESSING, name access, traversal, filtering,
// renaming, and manual mutation. Directory population is delegated to the
// Scanner policy through a DScanContext.
//
//   Options... is a TRAILING pack carrying the framework's per-axis options
// (container_options.hpp), so every existing instantiation keeps compiling
// untouched.
template<typename    Scanner,
         typename    Pool    = ::djinterp::DPool<DFileNode>,
         typename... Options>
class DFileTreeCore
    : public DOptionsContainerBase<Options...>
{
private:
    using option_base = DOptionsContainerBase<Options...>;

public:
    using scanner_type = Scanner;
    using pool_type    = clean_t<Pool>;
    using node_type    = DFileNode;
    using context_type = DScanContext<DFileTreeCore>;

    // 6.1    The guard
    //--------------------------------------------------------------------------
    // Read this one.
    //   Every link in this tree - parent, first_child, last_child, and both
    // sibling pointers - is a RAW POINTER into the pool, and so is every
    // DFileNodeId the caller is holding. So the pool must never move a slot.
    //
    //   The djinterp pool (memory/pool.hpp, over the C kernel dj_pool) grows
    // by taking another block from its source and never moves a slot: every
    // block holds the same number of slots, and only the table of blocks is
    // ever reallocated. So any djinterp pool will do, and the guard checks
    // that the Pool IS one - a pool of some other kind that grew by moving
    // its storage would turn every link, every DFileNodeId you are holding
    // and the root itself into dangling pointers, and would usually appear to
    // work while it did.
    D_STATIC_ASSERT(
        (std::is_base_of<DRawPool, pool_type>::value),
        "file_tree stores every node link and every DFileNodeId as a raw "
        "pointer into the pool, so the pool must never move a slot. Use a "
        "djinterp pool (memory/pool.hpp): it grows by taking another block and "
        "never moves a slot.");

    // value_type
    //   the PAYLOAD, as the container traits mean it. Declared so
    // has_native_filter / has_native_transform can form their probe
    // expressions; see section 6.7 for why a payload predicate can see a node's
    // type and size but not its NAME.
    using value_type = DFileEntry;

    // level_type
    //   the LEVEL (lambda) of a node: its distance from the root, which is the
    // length of its address. Named apart from any "depth" because the spec's
    // DEPTH is a node's HEIGHT, and the two are different numbers on one node.
    using level_type = std::size_t;

    // keep_set
    //   the set filter() marks its ancestor-closure into. It was a vector
    // indexed by DFileNodeId; a DFileNodeId is a pointer now and indexes
    // nothing.
    using keep_set = std::unordered_set<DFileNodeId>;

    friend class DScanContext<DFileTreeCore>;

    // 6.2    Axes and options surface
    //--------------------------------------------------------------------------
    // structure_category
    //   the OPT-IN structure tag (structure/hierarchical.hpp) that
    // hierarchical_container_traits consults. A file tree is the hierarchical
    // container; this states it outright so no heuristic has to infer it.
    using structure_category = DHierarchical;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    using typename option_base::options_type;

    static constexpr DContainerStructure axis_structure =
        DContainerStructure::hierarchical;   // not configurable

    static constexpr DContainerOrdering axis_ordering =
        container_axis_value_v<options_type,
                               DContainerAxis::ordering,
                               DContainerOrdering::ordered>;

    static constexpr DContainerBounds axis_bounds =
        container_axis_value_v<options_type,
                               DContainerAxis::bounds,
                               DContainerBounds::unbounded>;

    // MULTIPLICITY. Unique, and this is the axis that matters most here: a
    // directory cannot hold two entries of one name. That restriction IS mu_1
    // read sibling-wise, it IS what makes a path resolve to at most one file,
    // and it is enforced on insertion rather than hoped for.
    static constexpr DContainerMultiplicity axis_multiplicity =
        container_axis_value_v<options_type,
                               DContainerAxis::multiplicity,
                               DContainerMultiplicity::unique>;

    static constexpr DContainerStorageKind axis_storage_kind =
        container_axis_value_v<options_type,
                               DContainerAxis::storage_kind,
                               DContainerStorageKind::dynamic_storage>;

    static constexpr DContainerThreadSafety axis_thread_safety =
        container_axis_value_v<options_type,
                               DContainerAxis::thread_safety,
                               DContainerThreadSafety::none>;

    static constexpr DContainerBacking axis_backing =
        container_axis_value_v<options_type,
                               DContainerAxis::backing,
                               DContainerBacking::fundamental>;

    static constexpr DContainerIterability axis_iterability =
        container_axis_value_v<options_type,
                               DContainerAxis::iterability,
                               DContainerIterability::iterable>;

    D_STATIC_ASSERT((container_axis_value_v<options_type,
                                            DContainerAxis::structure,
                                            DContainerStructure::hierarchical>
                         == DContainerStructure::hierarchical),
                    "file_tree is hierarchical by construction: "
                    "container_opt_structure<flat> cannot be honoured.");

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    // 6.3    Construction / scanning
    //--------------------------------------------------------------------------
    DFileTreeCore()
        : m_pool       (),
          m_root       (nullptr),
          m_size       (0),
          m_names      (),
          m_lookup     (),
          m_root_path  ()
    {}

    // scan
    //   populates the tree from the directory at _path using the bound scanner
    // policy. Clears existing content first. Returns the root DFileNodeId, or
    // null_file_node on failure.
    //
    //   The SCANNED PATH IS RETAINED (m_root_path). It used to be thrown away
    // - only the leaf survived, as the root's name - which left full_path()
    // unable to name a file on disk.
    DFileNodeId scan(
        const char* _path
    )
    {
        clear();

        m_root_path = std::string(_path);

        DFileEntry root_entry = m_make_entry(_path,
                                             file_type_directory,
                                             0);

        m_root = m_new_node(root_entry);

        DFileNodeId root = m_root;

        context_type ctx(*this);
        Scanner::scan(ctx,
                      m_root_path,
                      root);

        return root;
    }

    // scan (std::string overload)
    DFileNodeId scan(
        const std::string& _path
    )
    {
        return scan(_path.c_str());
    }

    // 6.4    Addressability
    //--------------------------------------------------------------------------
    //   A filename is a LABEL.  A path is an ADDRESS.  resolve() is the DESCENT
    // STEP folded along a word of labels.  The three obligations:
    //
    //     SEPARATION   no directory holds two entries of one name.  Enforced on
    //                  insertion (see intern_child), so it cannot be violated.
    // THE ROOT contributes NO LABEL. |address(n)| == level(n), which is exactly
    // what resolve() consumes. ROUND TRIP resolve(address(n)) == n, for every
    // n. round_trips() checks it.

    // root
    //   the scan root, or null_file_node when the tree is empty. It is always
    // arena index 0: clear() empties the arena and scan() allocates the root
    // first.
    DFileNodeId root() const
    {
        return m_root;
    }

    // root_path the path that was scanned - "/home/me/project", not "project".
    // Retained so full_path() can name a file on disk.
    const std::string& root_path() const
    {
        return m_root_path;
    }

    // find_child THE DESCENT STEP: the child of _parent bearing _name, or
    // null_file_node. One step of resolution, and the whole of it. O(1) through
    // the index, verified against the pool so a hash collision cannot produce a
    // false positive. PUBLIC. It used to be private, which left a caller with
    // no way to take a single step - and no way to descend on a host whose name
    // comparison is not ours (see the case-folding note in the banner).
    DFileNodeId find_child(
        DFileNodeId _parent,
        const char* _name,
        std::size_t _len
    ) const
    {
        if (_parent == null_file_node)
        {
            return null_file_node;
        }

        re_std::uint64_t key = m_lookup_key(_parent,
                                            _name,
                                            _len);

        auto it = m_lookup.find(key);

        if (it == m_lookup.end())
        {
            return null_file_node;
        }

        const DFileEntry& e = it->second->data;

        if (e.name_length != static_cast<re_std::uint16_t>(_len))
        {
            return null_file_node;
        }

        if (std::memcmp(m_names.data() + e.name_offset,
                        _name,
                        _len) != 0)
        {
            return null_file_node;
        }

        return it->second;
    }

    // find_child (std::string overload)
    DFileNodeId find_child(
        DFileNodeId        _parent,
        const std::string& _name
    ) const
    {
        return find_child(_parent,
                          _name.c_str(),
                          _name.size());
    }

    // contains_child
    //   true if _parent already holds a child named _name. The separation test
    // at one directory, which is what add_child consults.
    bool contains_child(
        DFileNodeId        _parent,
        const std::string& _name
    ) const
    {
        return (find_child(_parent,
                           _name.c_str(),
                           _name.size()) !=
                null_file_node);
    }

    // resolve the node an ADDRESS names, or null_file_node. Resolution is the
    // descent step FOLDED along the label word, one level per component,
    // starting at _root. Both '/' and '\\' are accepted as separators; empty
    // components are skipped, so a leading, trailing, or doubled separator is
    // harmless. resolve(address(n)) == n. That is the contract, and
    // round_trips() checks it.
    DFileNodeId resolve(
        const char* _path,
        DFileNodeId _root = null_file_node
    ) const
    {
        DFileNodeId current = ( (_root == null_file_node) ? root() : _root );

        if (current == null_file_node)
        {
            return null_file_node;
        }

        const char* p   = _path;
        const char* end = _path + std::strlen(_path);

        while ( (p < end) &&
                (current != null_file_node) )
        {
            while ( (p < end) &&
                    ( (*p == '/') ||
                      (*p == '\\') ) )
            {
                ++p;
            }

            if (p >= end)
            {
                break;
            }

            const char* comp_start = p;

            while ( (p < end)    &&
                    (*p != '/')  &&
                    (*p != '\\') )
            {
                ++p;
            }

            std::size_t comp_len = static_cast<std::size_t>(p - comp_start);

            if (comp_len == 0)
            {
                continue;
            }

            current = find_child(current,
                                 comp_start,
                                 comp_len);
        }

        return current;
    }

    // resolve (std::string overload)
    DFileNodeId resolve(
        const std::string& _path,
        DFileNodeId        _root = null_file_node
    ) const
    {
        return resolve(_path.c_str(),
                       _root);
    }

    // address
    //   addr(_id): the word of LABELS from the root down to _id, rendered with
    // _sep. THE ROOT CONTRIBUTES NO LABEL - addressing starts from it, it is
    // not a step taken - so the word has exactly level(_id) components, which
    // is exactly what resolve() consumes. resolve(address(n)) == n for every n
    // in the tree. The root's own address is the EMPTY word, and resolve("")
    // is the root. That is not a degenerate case to be patched around; it is
    // the base of the induction, and the thing the old full_path() got wrong.
    std::string address(
        DFileNodeId _id,
        char        _sep = '/'
    ) const
    {
        std::vector<DFileNodeId> chain;

        m_collect_labels(_id,
                         chain);

        std::string result;

        for (std::size_t i = chain.size(); i > 0; --i)
        {
            const DFileEntry& e = chain[i - 1]->data;

            if (!result.empty())
            {
                result += _sep;
            }

            result.append(m_names.data() + e.name_offset,
                          e.name_length);
        }

        return result;
    }

    // full_path
    //   the path of _id ON DISK: root_path() joined to address(_id). This is
    // what you open, print, or hand to a shell.
    //
    //   It is NOT an address in this tree, and it does not resolve() - the
    // scan root is not a node's label, it is where the tree begins. Those are
    // two different jobs and this file used to do neither: full_path()
    // returned "project/src/main.cpp", which named no file on disk AND
    // resolved to nothing. Use address() to name a node; use this to name a
    // file.
    std::string full_path(
        DFileNodeId _id,
        char        _sep = '/'
    ) const
    {
        std::string rel = address(_id,
                                  _sep);

        if (m_root_path.empty())
        {
            return rel;
        }

        if (rel.empty())
        {
            return m_root_path;
        }

        std::string result = m_root_path;

        // don't double the separator on a root path that ends in one
        char back = result[result.size() - 1];

        if ( (back != '/') &&
             (back != '\\') )
        {
            result += _sep;
        }

        result += rel;

        return result;
    }

    // round_trips
    //   true if resolve(address(_id)) == _id - the addressability contract,
    // made executable. It holds for every node of a separating tree, and
    // insertion keeps this tree separating, so it holds always. Provided
    // because a contract you cannot check is a hope.
    bool round_trips(
        DFileNodeId _id
    ) const
    {
        if (_id == null_file_node)
        {
            return false;
        }

        return (resolve(address(_id)) == _id);
    }

    // is_addressable
    //   true if EVERY node round-trips. An audit, not a hope: it should be
    // vacuously true, because intern_child refuses to create the node that
    // would falsify it. O(n * level).
    bool is_addressable() const
    {
        DFileNodeId r = root();

        if (r == null_file_node)
        {
            return true;
        }

        // walk the TREE. There is no dense index to sweep any more, and a
        // sweep of the POOL would visit freed slots that are not nodes.
        bool ok = true;

        visit_depth_first(r,
                          [&](DFileNodeId _id, level_type)
                          {
                              if (!round_trips(_id))
                              {
                                  ok = false;
                              }
                          });

        return ok;
    }

    // level
    //   the LEVEL (lambda) of _id: the number of parent links up to the root,
    // which is at level 0. This is the length of the node's ADDRESS, and it is
    // the number visit_depth_first / visit_breadth_first report. O(level).
    level_type level(
        DFileNodeId _id
    ) const
    {
        level_type n = 0;
        DFileNodeId    c = _id;

        if (c == null_file_node)
        {
            return 0;
        }

        while (c->parent != null_file_node)
        {
            c = c->parent;
            ++n;
        }

        return n;
    }

    // height
    //   the HEIGHT of _id: the longest descent below it, in links. A file has
    // height 0; so does an empty directory. THIS is what the spec calls DEPTH,
    // and the tree had no way to ask for it. O(subtree).
    level_type height(
        DFileNodeId _id
    ) const
    {
        if (_id == null_file_node)
        {
            return 0;
        }

        level_type best = 0;

        for (DFileNodeId c = _id->first_child;
             c != null_file_node;
             c = c->next_sibling)
        {
            level_type h = height(c) + 1;

            if (h > best)
            {
                best = h;
            }
        }

        return best;
    }

    // height
    //   the height of the whole tree.
    level_type height() const
    {
        return height(root());
    }

    // parent
    //   the parent of _id, or null_file_node at the root.
    DFileNodeId parent(
        DFileNodeId _id
    ) const
    {
        return ( (_id == null_file_node) ? null_file_node : _id->parent );
    }

    // is_ancestor true if _ancestor is a STRICT ancestor of _descendant. By
    // the spec this is the PREFIX ORDER: addr(_ancestor) is a proper prefix of
    // addr(_descendant).
    bool is_ancestor(
        DFileNodeId _ancestor,
        DFileNodeId _descendant
    ) const
    {
        if ( (_ancestor   == null_file_node)  ||
             (_descendant == null_file_node)  ||
             (_ancestor   == _descendant) )
        {
            return false;
        }

        DFileNodeId c = _descendant->parent;

        while (c != null_file_node)
        {
            if (c == _ancestor)
            {
                return true;
            }

            c = c->parent;
        }

        return false;
    }

    // lca the lowest common ancestor of _a and _b - the MEET of their
    // addresses in the prefix order, the longest common prefix of the two
    // words. In a single-rooted tree the meet ALWAYS exists (at worst the
    // empty word, the root), so this cannot fail for two nodes of one tree.
    DFileNodeId lca(
        DFileNodeId _a,
        DFileNodeId _b
    ) const
    {
        if ( (_a == null_file_node) ||
             (_b == null_file_node) )
        {
            return null_file_node;
        }

        level_type la = level(_a);
        level_type lb = level(_b);

        DFileNodeId ca = _a;
        DFileNodeId cb = _b;

        // equalise levels: a common prefix is no longer than the shorter word
        while (la > lb)
        {
            ca = ca->parent;
            --la;
        }
        while (lb > la)
        {
            cb = cb->parent;
            --lb;
        }

        while (ca != cb)
        {
            if ( (ca == null_file_node) ||
                 (cb == null_file_node) )
            {
                return null_file_node;
            }

            ca = ca->parent;
            cb = cb->parent;
        }

        return ca;
    }

    // 6.5    Name access
    //--------------------------------------------------------------------------
    // name
    //   the pooled name pointer for _id. Valid until the next mutation.
    // Optionally writes the length to _length.
    const char* name(
        DFileNodeId  _id,
        std::size_t* _length = nullptr
    ) const
    {
        const DFileEntry& e = _id->data;

        if (_length != nullptr)
        {
            *_length = e.name_length;
        }

        return m_names.data() + e.name_offset;
    }

    // name_str
    //   the name of _id as a std::string.
    std::string name_str(
        DFileNodeId _id
    ) const
    {
        const DFileEntry& e = _id->data;

        return m_names.substr(e.name_offset,
                              e.name_length);
    }

    // name_pool
    //   the backing string pool. file_tree_path.hpp binds its component policy
    // to this; it had no way to reach it before.
    const std::string& name_pool() const
    {
        return m_names;
    }

    // 6.6    Element access + traversal
    //--------------------------------------------------------------------------
    // operator[]
    //   dereferences the handle. Kept so file_tree_path.hpp and
    // file_tree_filter.hpp read a node the same way they always did; a
    // DFileNodeId is simply a pointer now, so this is the indirection the
    // arena used to do.
    node_type& operator[](
        DFileNodeId _id
    )
    {
        return *_id;
    }

    const node_type& operator[](
        DFileNodeId _id
    ) const
    {
        return *_id;
    }

    std::size_t size() const
    {
        return m_size;
    }

    bool empty() const
    {
        return (m_root == nullptr);
    }

    // pool
    //   the backing store. Replaces nodes(): there is no indexable arena to
    // hand out any more, and a caller who wants to walk every node should walk
    // the TREE (visit_depth_first) rather than the storage - the pool may
    // hold freed slots that are not nodes.
    const pool_type& pool() const
    {
        return m_pool;
    }

    pool_type& pool()
    {
        return m_pool;
    }

    // visit_depth_first
    //   invokes _fn(DFileNodeId, level) in pre-order.
    //
    //   The second argument is the LEVEL - the distance DOWN FROM THE ROOT,
    // and the length of the node's address. It is not the depth; see height().
    template<typename Fn>
    void visit_depth_first(
        DFileNodeId _root,
        Fn          _fn
    ) const
    {
        if ( (_root == null_file_node) ||
             (empty()) )
        {
            return;
        }

        struct frame
        {
            DFileNodeId m_id;
            level_type m_level;
        };

        std::vector<frame> stack;
        stack.push_back({ _root, 0 });

        while (!stack.empty())
        {
            frame f = stack.back();
            stack.pop_back();

            _fn(f.m_id,
                f.m_level);

            // push right-to-left so the leftmost child is popped first
            DFileNodeId c = f.m_id->last_child;

            while (c != null_file_node)
            {
                stack.push_back({ c, f.m_level + 1 });
                c = c->prev_sibling;
            }
        }

        return;
    }

    // visit_breadth_first
    //   invokes _fn(DFileNodeId, level) in level order - the strata L_0, L_1,
    // ...
    template<typename Fn>
    void visit_breadth_first(
        DFileNodeId _root,
        Fn          _fn
    ) const
    {
        if ( (_root == null_file_node) ||
             (empty()) )
        {
            return;
        }

        struct frame
        {
            DFileNodeId m_id;
            level_type m_level;
        };

        std::vector<frame> queue;
        queue.push_back({ _root, 0 });

        std::size_t scan_head = 0;

        while (scan_head < queue.size())
        {
            frame f = queue[scan_head];
            ++scan_head;

            _fn(f.m_id,
                f.m_level);

            DFileNodeId c = f.m_id->first_child;

            while (c != null_file_node)
            {
                queue.push_back({ c, f.m_level + 1 });
                c = c->next_sibling;
            }
        }

        return;
    }

    // 6.7    Filterability
    //--------------------------------------------------------------------------
    //   READ THIS BEFORE USING IT.  Dropping a DIRECTORY severs every descent
    // through it, and the addresses of everything beneath it cease to resolve.
    // A selection preserves the survivors' addresses IF AND ONLY IF the
    // retained set is PREFIX-CLOSED (ancestor-closed) - and "*.cpp" is not
    // ancestor closed, because no directory is named *.cpp. Keeping only the
    // nodes that match would hand you a tree with no directories and no paths.
    // So the naive reading is not offered. Two are: filter(p) const. A NEW TREE
    // holding the ANCESTOR-CLOSURE of the matching set: the matches, AND THE
    // DIRECTORIES THAT LEAD TO THEM. Prefix-closed by construction, so every
    // survivor keeps its address and full_path() still names it on disk. This
    // is `tree -P '*.cpp'`. select(p) a flat gather of the matching ids. Builds
    // no tree, so it raises no structural question. This is `find -name`, and
    // it is what DFileTreeQuery (file_tree_filter.hpp) does at greater length.
    // Both are wanted. They are not the same operation, and the difference is
    // not a matter of taste - one of them preserves addressability and the
    // other does not build a tree to preserve it in. TWO PREDICATE SHAPES. A
    // file_entry carries a name OFFSET, not a name, so a predicate over a bare
    // payload can test type and size but CANNOT SEE THE NAME. The useful shape
    // is therefore bool(DFileNodeId) - it takes the tree along. Both are
    // accepted, disjointly: bool(DFileNodeId) the useful one; sees names,
    // paths, levels bool(const file_entry&) the payload one - and the shape the
    // framework's native_filter_helper probes for, which is what makes this
    // container's filter strategy NATIVE

    // filter (node-predicate form)
    //   const: a NEW TREE holding the ANCESTOR-CLOSURE of {n : _pred(n)} - a
    // node is kept if it, or anything beneath it, matches. This tree is not
    // touched; the result carries the same root_path, so its full_path() still
    // names files on disk.
    //
    //   PREFIX-CLOSED, and therefore ADDRESSABILITY-PRESERVING: if a node is
    // kept then so is every one of its ancestors - an ancestor of a match is
    // itself an ancestor of a match - so every survivor's path is intact in
    // the result and its address still resolves there. When nothing matches,
    // the closure is empty and so is the result.
    template<typename Pred,
             typename std::enable_if<
                 is_invocable_with<Pred, DFileNodeId>::value,
                 int>::type = 0>
    DFileTreeCore filter(
        Pred _pred
    ) const
    {
        DFileTreeCore out;

        DFileNodeId r = root();

        if (r == null_file_node)
        {
            return out;
        }

        // 1. mark the closure bottom-up. Whether a node survives is a question
        // about its DESCENDANTS, so they must be settled first. The arena has
        // no free list, so we decide BEFORE building rather than building and
        // undoing.
        //   A DFileNodeId is a POINTER now, so it indexes nothing: the keep-set
        // that used to be a vector sized by arena.size() is a hash set.
        keep_set keep;

        m_mark_closure(r,
                       _pred,
                       keep);

        if (keep.find(r) == keep.end())
        {
            return out;   // nothing matched: the closure is empty
        }

        // 2. build the survivors, root-first, so every parent exists before
        // its children are interned under it.
        out.m_root_path = m_root_path;

        const DFileEntry& re = r->data;

        DFileEntry root_entry =
            out.m_pool_entry(m_names.data() + re.name_offset,
                             re.name_length,
                             re.type,
                             re.size);

        out.m_root = out.m_new_node(root_entry);

        DFileNodeId nr = out.m_root;

        m_copy_kept(r,
                    nr,
                    out,
                    keep);

        return out;
    }

    // filter (payload-predicate form)
    //   the shape has_native_filter / has_filter_method probe for: a CONST
    // member taking bool(const value_type&) and yielding a RESULT. Satisfying
    // it is what makes this container's filter strategy NATIVE.
    //
    //   Note what it can and cannot ask: a file_entry knows its type and size,
    // and does NOT know its name. For anything that reads a name, use the
    // bool(DFileNodeId) form above.
    template<typename Pred,
             typename std::enable_if<
                 ( !is_invocable_with<Pred, DFileNodeId>::value &&
                   is_invocable_with<Pred, const DFileEntry&>::value ),
                 int>::type = 0>
    DFileTreeCore filter(
        Pred _pred
    ) const
    {
        return filter([&_pred](DFileNodeId _id) -> bool
                      {
                          return _pred(_id->data);
                      });
    }

    // select
    //   the ids whose node satisfies _pred, in pre-order. A read: no tree is
    // built and no address moves. The container in its is_filter_source
    // reading.
    template<typename Pred,
             typename std::enable_if<
                 is_invocable_with<Pred, DFileNodeId>::value,
                 int>::type = 0>
    std::vector<DFileNodeId> select(
        Pred _pred
    ) const
    {
        std::vector<DFileNodeId> out;

        visit_depth_first(root(),
                          [&](DFileNodeId _id, level_type)
                          {
                              if (_pred(_id))
                              {
                                  out.push_back(_id);
                              }
                          });

        return out;
    }

    // count_if
    //   how many nodes satisfy _pred. A read.
    template<typename Pred,
             typename std::enable_if<
                 is_invocable_with<Pred, DFileNodeId>::value,
                 int>::type = 0>
    std::size_t count_if(
        Pred _pred
    ) const
    {
        std::size_t n = 0;

        visit_depth_first(root(),
                          [&](DFileNodeId _id, level_type)
                          {
                              if (_pred(_id))
                              {
                                  ++n;
                              }
                          });

        return n;
    }

    // 6.8    Transformability
    //--------------------------------------------------------------------------
    // rename_preserves_separation
    //   true if applying _fn to every name would leave the children of every
    // directory bearing DISTINCT names - that is, if the rename would NOT
    // cost this tree its addressability.
    //
    //   THIS IS THE ONE TO READ. A map keeps every position and so keeps every
    // path, but only while the labels stay APART. A rename that is not
    // injective ON SIBLINGS collides two entries onto one name - and here
    // that is not an abstraction being violated, it is TWO FILES BECOMING ONE.
    // The spec records this as the loss of mu_1 under transformation; on a
    // filesystem it is a data-loss bug. Ask BEFORE renaming, not after. O(n *
    // k) with a set per directory.
    template<typename Fn>
    bool rename_preserves_separation(
        Fn _fn
    ) const
    {
        DFileNodeId r = root();

        if (r == null_file_node)
        {
            return true;
        }

        bool ok = true;

        visit_depth_first(
            r,
            [&](DFileNodeId _id, level_type)
            {
                if (!ok)
                {
                    return;
                }

                // would this directory's children still bear distinct names?
                std::vector<std::string> seen;

                for (DFileNodeId c = _id->first_child;
                     c != null_file_node;
                     c = c->next_sibling)
                {
                    std::string mapped = _fn(name_str(c));

                    for (std::size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i] == mapped)
                        {
                            ok = false;

                            return;
                        }
                    }

                    seen.push_back(mapped);
                }
            });

        return ok;
    }

    // rename
    //   const: a NEW TREE of the SAME SHAPE, every name rewritten to
    // _fn(name). Every position is kept, so every path carries over -
    // PROVIDED the rename separates. Ask rename_preserves_separation() first;
    // where it says no, two
    // siblings collide and the second is dropped rather than silently
    // shadowing the first (see intern_child), so the result is smaller than
    // the source and says so through size().
    template<typename Fn,
             typename std::enable_if<
                 is_invocable_with<Fn, const std::string&>::value,
                 int>::type = 0>
    DFileTreeCore rename(
        Fn _fn
    ) const
    {
        DFileTreeCore out;

        DFileNodeId r = root();

        if (r == null_file_node)
        {
            return out;
        }

        out.m_root_path = m_root_path;

        const DFileEntry& re = r->data;

        std::string  rn = _fn(name_str(r));
        DFileEntry   root_entry = out.m_pool_entry(rn.c_str(),
                                                   rn.size(),
                                                   re.type,
                                                   re.size);

        out.m_root = out.m_new_node(root_entry);

        DFileNodeId nr = out.m_root;

        m_copy_renamed(r,
                       nr,
                       out,
                       _fn);

        return out;
    }

    // transform
    //   const: a NEW TREE of the SAME SHAPE, every PAYLOAD rewritten to
    // _fn(entry). The names are the tree's labels and are NOT touched here -
    // that is rename()'s job, and the reason it is a separate operation is
    // that renaming can break separation while re-typing and re-sizing cannot.
    //
    //   This is the shape has_native_transform probes for.
    template<typename Fn,
             typename std::enable_if<
                 is_invocable_with<Fn, const DFileEntry&>::value,
                 int>::type = 0>
    DFileTreeCore transform(
        Fn _fn
    ) const
    {
        DFileTreeCore out;

        DFileNodeId r = root();

        if (r == null_file_node)
        {
            return out;
        }

        out.m_root_path = m_root_path;

        const DFileEntry& re = r->data;

        DFileEntry mapped = _fn(re);

        DFileEntry root_entry =
            out.m_pool_entry(m_names.data() + re.name_offset,
                             re.name_length,
                             mapped.type,
                             mapped.size);

        out.m_root = out.m_new_node(root_entry);

        DFileNodeId nr = out.m_root;

        m_copy_transformed(r,
                           nr,
                           out,
                           _fn);

        return out;
    }

    // 6.9    Mutation
    //--------------------------------------------------------------------------
    // clear
    //   resets the tree to an empty state.
    void clear()
    {
        // file_node is trivially destructible, so releasing the slots is
        // enough; release() returns every block to the source.
        m_pool.release();
        m_root = nullptr;
        m_size = 0;
        m_names.clear();
        m_lookup.clear();
        m_root_path.clear();

        return;
    }

    // add_child
    //   inserts a child under _parent and returns its id. SEPARATION IS AN
    // INVARIANT, NOT A HOPE. If _parent already holds a child of this name,
    // THE EXISTING ID IS RETURNED and no second node is made - a
    // directory cannot hold two entries of one name, and the old code, which
    // wrote `m_lookup[key] = id`, did not so much reject the duplicate as
    // create a node that every traversal walked and no address could reach.
    // Use contains_child() first if you need to tell "created" from "already
    // there".
    DFileNodeId add_child(
        DFileNodeId      _parent,
        const char*      _name,
        DFileType        _type,
        re_std::uint64_t _size = 0
    )
    {
        return m_intern_child(_parent,
                              _name,
                              std::strlen(_name),
                              _type,
                              _size);
    }

private:

    // 6.10   Scanner-facing builder (used via DScanContext)
    //--------------------------------------------------------------------------
    // intern_child
    //   interns _name, allocates a node, links it under _parent, and registers
    // the lookup. The single mutation primitive shared by add_child and every
    // OS scanner.
    //
    //   The separation check costs ONE index probe, which is the same probe
    // the registration would have done anyway. In exchange, the tree cannot
    // hold an unaddressable node. That trade is not close.
    DFileNodeId m_intern_child(
        DFileNodeId      _parent,
        const char*      _name,
        std::size_t      _len,
        DFileType        _type,
        re_std::uint64_t _size
    )
    {
        if (_parent == null_file_node)
        {
            return null_file_node;
        }

        // SEPARATION. A second child of this name would be unreachable by
        // address; it is not created.
        DFileNodeId existing = find_child(_parent,
                                          _name,
                                          _len);

        if (existing != null_file_node)
        {
            return existing;
        }

        DFileEntry entry = m_pool_entry(_name,
                                        _len,
                                        _type,
                                        _size);

        DFileNodeId id = m_new_node(entry);

        m_link_child(_parent,
                     id);
        m_lookup.emplace(m_lookup_key(_parent,
                                      _name,
                                      _len),
                         id);

        return id;
    }

    // 6.11   Node creation (was arena.allocate + arena.append_child)
    //--------------------------------------------------------------------------
    // new_node
    //   acquires a slot from the pool, constructs a file_node in it, returns
    // the handle. The one place a node comes into being.
    DFileNodeId m_new_node(
        const DFileEntry& _entry
    )
    {
        void* slot = m_pool.acquire();

        if (slot == nullptr)
        {
            internal::container_fail_alloc();
        }

        DFileNodeId n = ::new (slot) DFileNode();

        n->data = _entry;

        ++m_size;

        return n;
    }

    // link_child
    //   appends _child to _parent's sibling list. Was arena.append_child.
    void m_link_child(
        DFileNodeId _parent,
        DFileNodeId _child
    )
    {
        _child->parent = _parent;

        if (_parent->first_child == nullptr)
        {
            _parent->first_child = _child;
            _parent->last_child  = _child;
        }
        else
        {
            DFileNodeId last = _parent->last_child;

            last->next_sibling   = _child;
            _child->prev_sibling = last;
            _parent->last_child  = _child;
        }

        return;
    }

    // 6.12   String pool
    //--------------------------------------------------------------------------
    // pool_entry
    //   appends _name to the pool and returns a file_entry referencing it. The
    // one place a name enters the pool.
    DFileEntry m_pool_entry(
        const char*      _name,
        std::size_t      _len,
        DFileType        _type,
        re_std::uint64_t _size
    )
    {
        re_std::uint32_t offset = static_cast<re_std::uint32_t>(m_names.size());

        m_names.append(_name,
                       _len);

        return DFileEntry(offset,
                          static_cast<re_std::uint16_t>(_len),
                          _type,
                          _size);
    }

    // make_entry
    //   creates a file_entry for the LEAF component of _name (the scan root's
    // own name: "project" out of "/home/me/project") and pools that leaf. The
    // rest of the scanned path is not a label - it is where the tree begins
    // - and is kept in m_root_path.
    DFileEntry m_make_entry(
        const char*      _name,
        DFileType        _type,
        re_std::uint64_t _size
    )
    {
        const char* leaf = _name;
        const char* p    = _name;

        while (*p != '\0')
        {
            if ( (*p == '/') ||
                 (*p == '\\') )
            {
                leaf = p + 1;
            }

            ++p;
        }

        std::size_t len = static_cast<std::size_t>(p - leaf);

        // trailing separator (e.g. "/foo/bar/").
        if ( (len == 0) &&
             (leaf > _name) )
        {
            const char* comp = _name;

            for (const char* s = _name; s < (p - 1); ++s)
            {
                if ( (*s == '/') ||
                     (*s == '\\') )
                {
                    comp = s + 1;
                }
            }

            leaf = comp;
            len  = static_cast<std::size_t>(p - leaf);

            if ( (len > 0) &&
                 ( (leaf[len - 1] == '/') ||
                   (leaf[len - 1] == '\\') ) )
            {
                --len;
            }
        }

        return m_pool_entry(leaf,
                            len,
                            _type,
                            _size);
    }

    // 6.13   Addressing helpers
    //--------------------------------------------------------------------------
    // collect_labels
    //   fills _out with the chain from _id UP TO BUT NOT INCLUDING the root,
    // so it holds exactly level(_id) entries - the components of the ADDRESS,
    // leaf first. Empty for the root, whose address is the empty word. THE
    // ROOT IS EXCLUDED. Including it is the bug this file carried: it made the
    // word one component longer than resolve() reads, so nothing round tripped.
    void m_collect_labels(
        DFileNodeId               _id,
        std::vector<DFileNodeId>& _out
    ) const
    {
        DFileNodeId r = root();
        DFileNodeId c = _id;

        while ( (c != null_file_node) &&
                (c != r) )
        {
            _out.push_back(c);

            c = c->parent;
        }

        // _id was not in this tree: it has no address here
        if (c == null_file_node)
        {
            _out.clear();
        }

        return;
    }

    // 6.14   Filter / rename helpers
    //--------------------------------------------------------------------------
    // mark_closure sets _keep[n] for every n in the ANCESTOR-CLOSURE of {n :
    // _pred(n)} over _id's subtree, and returns whether _id itself is in it.
    // Bottom-up, because whether a node survives is a question about its
    // descendants.
    template<typename Pred>
    bool m_mark_closure(
        DFileNodeId _id,
        Pred&       _pred,
        keep_set&   _keep
    ) const
    {
        bool any = false;

        for (DFileNodeId c = _id->first_child;
             c != null_file_node;
             c = c->next_sibling)
        {
            if (m_mark_closure(c,
                               _pred,
                               _keep))
            {
                any = true;
            }
        }

        bool k = ( (any) ||
                   (_pred(_id)) );

        if (k)
        {
            _keep.insert(_id);
        }

        return k;
    }

    // copy_kept
    //   interns every kept child of _src under _dst in _out, and recurses.
    // Root-first, so a parent always exists before its children.
    void m_copy_kept(
        DFileNodeId     _src,
        DFileNodeId     _dst,
        DFileTreeCore&  _out,
        const keep_set& _keep
    ) const
    {
        for (DFileNodeId c = _src->first_child;
             c != null_file_node;
             c = c->next_sibling)
        {
            if (_keep.find(c) == _keep.end())
            {
                continue;
            }

            const DFileEntry& e = c->data;

            DFileNodeId d = _out.m_intern_child(_dst,
                                                m_names.data() + e.name_offset,
                                                e.name_length,
                                                e.type,
                                                e.size);

            m_copy_kept(c,
                        d,
                        _out,
                        _keep);
        }

        return;
    }

    // copy_renamed
    //   clones _src's children into _out under _dst, mapping every name
    // through _fn. Where _fn collides two siblings, intern_child returns the
    // first and the second is not created - the collision is a separation
    // failure and is not represented.
    template<typename Fn>
    void m_copy_renamed(
        DFileNodeId    _src,
        DFileNodeId    _dst,
        DFileTreeCore& _out,
        Fn&            _fn
    ) const
    {
        for (DFileNodeId c = _src->first_child;
             c != null_file_node;
             c = c->next_sibling)
        {
            const DFileEntry& e = c->data;

            std::string rn = _fn(name_str(c));

            DFileNodeId d = _out.m_intern_child(_dst,
                                                rn.c_str(),
                                                rn.size(),
                                                e.type,
                                                e.size);

            m_copy_renamed(c,
                           d,
                           _out,
                           _fn);
        }

        return;
    }

    // copy_transformed
    //   clones _src's children into _out under _dst, mapping every PAYLOAD
    // through _fn while keeping the names, and hence the shape and the
    // addresses.
    template<typename Fn>
    void m_copy_transformed(
        DFileNodeId    _src,
        DFileNodeId    _dst,
        DFileTreeCore& _out,
        Fn&            _fn
    ) const
    {
        for (DFileNodeId c = _src->first_child;
             c != null_file_node;
             c = c->next_sibling)
        {
            const DFileEntry& e = c->data;

            DFileEntry mapped = _fn(e);

            DFileNodeId d = _out.m_intern_child(_dst,
                                                m_names.data() + e.name_offset,
                                                e.name_length,
                                                mapped.type,
                                                mapped.size);

            m_copy_transformed(c,
                               d,
                               _out,
                               _fn);
        }

        return;
    }

    // 6.15   Hash index
    //--------------------------------------------------------------------------
    // lookup_key
    //   FNV-1a over the name, seeded with the parent index.
    D_STATIC_INLINE
    re_std::uint64_t m_lookup_key(
        DFileNodeId _parent,
        const char* _name,
        std::size_t _len
    )
    {
        // the parent used to be a dense index; it is a pointer now, so the
        // seed is its address, folded into the basis whole.
        const re_std::uint64_t seed =
            d_hash_fnv1a64_fold(D_HASH_FNV1A64_BASIS,
                                static_cast<re_std::uint64_t>(
                                    reinterpret_cast<re_std::uintptr_t>(
                                        _parent)));

        return d_hash_fnv1a64_bytes(seed,
                                    _name,
                                    _len);
    }

    // 6.16   Members
    //--------------------------------------------------------------------------
    pool_type                                  m_pool;
    DFileNodeId                                    m_root;
    std::size_t                                m_size;
    std::string                                m_names;
    std::unordered_map<re_std::uint64_t, DFileNodeId> m_lookup;
    std::string                                m_root_path;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_TREE_COMMON_HPP
