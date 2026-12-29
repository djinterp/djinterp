/*******************************************************************************
* djinterp [parse]                                                 cross_ref.hpp
*
*   Not in the stable set of 0.9.0: this header declares DCrossRefEntry's
* constructors and operators and every DCrossRef member but bind_arena, and
* nothing in the tree defines them, so a program that calls one, bind_arena
* included (it calls bind), does not link. It stays where it is, out of the
* release's promises, until they are defined; it may change before then.
*
* Cross-reference index:
*   This header defines a type-erased cross-reference index that maps
* stable identity keys to (domain, node_id) pairs across multiple
* arenas.  It is the bridge between independently-owned arenas — the
* parser's symbol tree, the extension's diff tree, the wiki's document
* tree — enabling O(1) lookup from a logical entity to all of its
* physical representations.
*
* Contents:
*   - domain_id         domain classifier
*   - cross_ref_entry   single (domain, node_id) binding
*   - cross_ref         the index itself
*
* Design:
*   The index is intentionally decoupled from `DNodeArena`.  It
* stores only integer identifiers and does not hold references or
* pointers into any arena.  This means arenas can reallocate freely
* without invalidating the index.  The cost is one hash-map lookup per
* cross-reference query — acceptable for the wiki/sync paths where it
* is used, and never on the hot parse loop.
*
* HOW TO USE
* ----------
*   bind a stable id to a (domain, node id) pair in each arena that holds the
* entity, or bind_arena a whole arena at once; find an id's bindings, or
* find_in_domain its node in one domain; unbind or unbind_domain when an arena
* drops it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The index holds only
* integers, so arenas may reallocate freely.
*
* CONFIGURATION
* -------------
*   Compiles from C++17; below it this file is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/cross_ref.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_CPP_CROSS_REF_HPP
#define DJINTERP_PARSE_PARSERS_CPP_CROSS_REF_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but core/container/arena/arena.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>        // std::size_t
#include <unordered_map>  // std::unordered_map
#include <vector>         // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"               // framework root
#include "../../../../../cpp/container/arena/arena.hpp"  // node_id
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                             // uint64_t


NS_DJINTERP

// ================================================================
//  DDomainId
// ================================================================

// DDomainId
//   typedef: identifies which subsystem (arena) a node belongs
// to.
typedef re_std::uint16_t DDomainId;

// ================================================================
//  well-known domains
// ================================================================

namespace domain
{
    constexpr DDomainId file_system = 0x0001;
    constexpr DDomainId symbol      = 0x0002;
    constexpr DDomainId wiki        = 0x0003;
    constexpr DDomainId diff        = 0x0004;

    // user_base
    //   constant: starting domain_id for user-defined domains.
    constexpr DDomainId user_base   = 0x0100;
};

// ================================================================
//  DCrossRefEntry
// ================================================================

// DCrossRefEntry
//   struct: a single binding from a logical entity to a physical
// node within a specific domain's arena.
struct DCrossRefEntry
{
    DDomainId   m_domain;
    DNodeId     m_id;

    DCrossRefEntry();

    DCrossRefEntry(
        DDomainId _domain,
        DNodeId   _id
    );

    bool operator==(
        const DCrossRefEntry& _other
    ) const;
    bool operator!=(
        const DCrossRefEntry& _other
    ) const;
};

// ================================================================
//  DCrossRef
// ================================================================

// DCrossRef
//   class: maps stable_id -> all (domain, node_id) pairs
// representing that logical entity across all arenas.
class DCrossRef
{
public:

    // registration
    void bind(
        re_std::uint64_t _stable_id,
        DDomainId        _domain,
        DNodeId          _id
    );
    void unbind(
        DDomainId _domain,
        DNodeId   _id
    );

    // forward lookup: stable_id -> entries
    const std::vector<DCrossRefEntry>* find(
        re_std::uint64_t _stable_id
    ) const;
    DNodeId find_in_domain(
        re_std::uint64_t _stable_id,
        DDomainId        _domain
    ) const;

    // reverse lookup: (domain, node_id) -> stable_id
    re_std::uint64_t stable_id_of(
        DDomainId _domain,
        DNodeId   _id
    ) const;

    // bulk operations
    void unbind_domain(
        DDomainId _domain
    );
    void clear();
    std::size_t size() const;

    // arena convenience — template, stays in header
    template<typename Payload>
    void bind_arena(
        DDomainId                  _domain,
        const DNodeArena<Payload>& _arena
    )
    {
        for (std::size_t i = 0; i < _arena.size(); ++i)
        {
            DNodeId id = static_cast<DNodeId>(i);

            bind(_arena[id].stable_id,
                 _domain,
                 id);
        }

        return;
    }

private:

    D_STATIC
    re_std::uint64_t m_make_reverse_key(
        DDomainId _domain,
        DNodeId   _id
    );

    std::unordered_map<
        re_std::uint64_t,
        std::vector<DCrossRefEntry>
    > m_forward;

    std::unordered_map<
        re_std::uint64_t,
        re_std::uint64_t
    > m_reverse;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSERS_CPP_CROSS_REF_HPP
