/*******************************************************************************
* djinterp [parse]                                                 cross_ref.hpp
*
* DCrossRef: which nodes, in which trees, stand for one entity.
*   Trees that are owned apart - a parser's symbols, a file tree, a document's
* tree, the changes between two of them - each hold their own node for the same
* function or file. The nodes share the entity's stable id, and the index maps
* it to each (domain, node) pair that carries it, and each pair back to it.
*   The index is apart from the arenas: it holds integers alone, never a
* reference or a pointer into one, so an arena may reallocate freely. A node
* that an arena frees is unbound by its owner.
*
* HOW TO USE
* ----------
*   bind a stable id to a node in a domain, or bind_arena every live node of an
* arena at once; find an id's bindings, or find_in_domain its first node in one
* domain; stable_id_of goes back from a node to its id; unbind or unbind_domain
* what an arena drops:
*     DCrossRef index;
*     index.bind_arena(domain::symbol, context.symbols());
*     const DNodeId node = index.find_in_domain(id, domain::symbol);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Compiles from C++17; below it this file
* is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/cross_ref.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOMAINS
    -------
    1.  The identifier
         1.  DDomainId
    2.  The well-known domains
         1.  domain
2.  THE INDEX
    ---------
    1.  A binding
         1.  DCrossRefEntry
    2.  The index
         1.  DCrossRef
*/

#ifndef DJINTERP_PARSE_PARSERS_CPP_CROSS_REF_HPP
#define DJINTERP_PARSE_PARSERS_CPP_CROSS_REF_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but core/container/arena/arena.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>        // std::ptrdiff_t, std::size_t
#include <unordered_map>  // std::unordered_map
#include <vector>         // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"               // framework root
#include "../../../../../cpp/container/arena/arena.hpp"  // DNodeArena, DNodeId,
                                                         // null_node
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // uint16_t, uint64_t


NS_DJINTERP


//==============================================================================
// 1.  DOMAINS
//==============================================================================

// 1.1    The identifier
//------------------------------------------------------------------------------
// 1.1.1
// DDomainId
//   type: which subsystem's arena a node belongs to.
typedef re_std::uint16_t DDomainId;

// 1.2    The well-known domains
//------------------------------------------------------------------------------
// 1.2.1
// domain
//   constants: the domains djinterp names. A program's own begin at user_base.
namespace domain
{
    constexpr DDomainId file_system = 0x0001;
    constexpr DDomainId symbol      = 0x0002;
    constexpr DDomainId wiki        = 0x0003;
    constexpr DDomainId diff        = 0x0004;

    // user_base
    //   constant: the first DDomainId a program may give a domain of its own.
    constexpr DDomainId user_base   = 0x0100;
}


//==============================================================================
// 2.  THE INDEX
//==============================================================================

// 2.1    A binding
//------------------------------------------------------------------------------
// 2.1.1
// DCrossRefEntry
//   struct: one node that stands for an entity: its domain, and its id in that
// domain's arena.
struct DCrossRefEntry
{
    DDomainId m_domain;
    DNodeId   m_id;

    /**
     * @brief Makes a binding to no node, in no domain.
     */
    DCrossRefEntry() D_NOEXCEPT
        : m_domain(0),
          m_id(null_node)
    {
    }

    /**
     * @brief Makes a binding to a node.
     *
     * @param[in] _domain  the node's domain.
     * @param[in] _id      its id there.
     */
    DCrossRefEntry(
        DDomainId _domain,
        DNodeId   _id
    ) D_NOEXCEPT
        : m_domain(_domain),
          m_id(_id)
    {
    }

    /**
     * @brief Whether two bindings are to one node.
     *
     * @param[in] _other  the other binding.
     * @return `true` when the domain and the id are the same.
     */
    D_NODISCARD
    bool operator==(
        const DCrossRefEntry& _other
    ) const D_NOEXCEPT
    {
        return ( (m_domain == _other.m_domain) &&
                 (m_id == _other.m_id) );
    }

    /**
     * @brief Whether two bindings are to different nodes.
     *
     * @param[in] _other  the other binding.
     * @return `true` when the domain or the id differs.
     */
    D_NODISCARD
    bool operator!=(
        const DCrossRefEntry& _other
    ) const D_NOEXCEPT
    {
        return !(*this == _other);
    }
};

// 2.2    The index
//------------------------------------------------------------------------------
// 2.2.1
// DCrossRef
//   class: maps an entity's stable id to every node that stands for it, in the
// order they were bound, and each node back to its entity. A node stands for
// one entity at a time; an entity may have several nodes in one domain, as a
// function declared twice has.
class DCrossRef
{
public:
    /**
     * @brief Binds a node to an entity.
     *
     * @note Binding a pair again to the entity it has does nothing; binding it
     *       to another entity takes it from the first.
     *
     * @param[in] _stable_id  the entity.
     * @param[in] _domain     the node's domain.
     * @param[in] _id         its id there.
     * @post the vector find gave for either entity may be invalid.
     */
    void bind(
        re_std::uint64_t _stable_id,
        DDomainId        _domain,
        DNodeId          _id
    )
    {
        const re_std::uint64_t key   = m_reverse_key(_domain,
                                                     _id);
        const auto             bound = m_reverse.find(key);

        // a node that is bound already
        if (bound != m_reverse.end())
        {
            // to this entity: there is nothing to do
            if (bound->second == _stable_id)
            {
                return;
            }

            unbind(_domain,
                   _id);
        }

        m_forward[_stable_id].push_back(DCrossRefEntry(_domain,
                                                       _id));
        m_reverse[key] = _stable_id;

        return;
    }

    /**
     * @brief Binds every live node of an arena to its own stable id.
     *
     * @param[in] _domain  the arena's domain.
     * @param[in] _arena   the arena.
     */
    template<typename Payload,
             typename LinkPolicy,
             typename Allocator>
    void bind_arena(
        DDomainId                                         _domain,
        const DNodeArena<Payload, LinkPolicy, Allocator>& _arena
    )
    {
        // each slot; a freed one holds no node
        for (std::size_t at = 0u; at < _arena.arena_size(); ++at)
        {
            const DNodeId id = static_cast<DNodeId>(at);

            // a node that is there to be found
            if (_arena[id].alive)
            {
                bind(_arena[id].stable_id,
                     _domain,
                     id);
            }
        }

        return;
    }

    /**
     * @brief Takes a node from its entity; one bound to none is let be.
     *
     * @param[in] _domain  the node's domain.
     * @param[in] _id      its id there.
     * @post the vector find gave for the entity is invalid when this was its
     *       last node.
     */
    void unbind(
        DDomainId _domain,
        DNodeId   _id
    )
    {
        const auto bound = m_reverse.find(m_reverse_key(_domain,
                                                        _id));

        // bound to nothing
        if (bound == m_reverse.end())
        {
            return;
        }

        const auto                   entity = m_forward.find(bound->second);
        const DCrossRefEntry         target(_domain,
                                            _id);
        std::vector<DCrossRefEntry>& nodes  = entity->second;

        // its one entry among the entity's, the others kept in order
        for (std::size_t at = 0u; at < nodes.size(); ++at)
        {
            if (nodes[at] == target)
            {
                nodes.erase(nodes.begin() +
                            static_cast<std::ptrdiff_t>(at));

                break;
            }
        }

        // an entity with no node left is no longer known
        if (nodes.empty())
        {
            m_forward.erase(entity);
        }

        m_reverse.erase(bound);

        return;
    }

    /**
     * @brief Takes every node of a domain from its entity, as when its arena is
     *        built again.
     *
     * @param[in] _domain  the domain.
     */
    void unbind_domain(
        DDomainId _domain
    )
    {
        std::vector<DNodeId> nodes;

        // the domain's nodes first, since unbinding changes the map walked
        for (const auto& bound : m_reverse)
        {
            if (static_cast<DDomainId>(bound.first >> 32) == _domain)
            {
                nodes.push_back(static_cast<DNodeId>(bound.first &
                                                     0xFFFFFFFFu));
            }
        }

        for (const DNodeId id : nodes)
        {
            unbind(_domain,
                   id);
        }

        return;
    }

    /**
     * @brief Forgets every binding.
     */
    void clear()
    {
        m_forward.clear();
        m_reverse.clear();

        return;
    }

    /**
     * @brief The nodes that stand for an entity.
     *
     * @param[in] _stable_id  the entity.
     * @return its nodes, in the order they were bound, until the next bind or
     *         unbind; NULL when it has none.
     */
    D_NODISCARD
    const std::vector<DCrossRefEntry>* find(
        re_std::uint64_t _stable_id
    ) const
    {
        const auto entity = m_forward.find(_stable_id);

        return (entity != m_forward.end()) ? &entity->second
                                           : D_NULLPTR;
    }

    /**
     * @brief The first node that stands for an entity in one domain.
     *
     * @param[in] _stable_id  the entity.
     * @param[in] _domain     the domain.
     * @return the node bound first there, or null_node.
     */
    D_NODISCARD
    DNodeId find_in_domain(
        re_std::uint64_t _stable_id,
        DDomainId        _domain
    ) const
    {
        const std::vector<DCrossRefEntry>* const nodes = find(_stable_id);

        // an entity no node stands for
        if (nodes == D_NULLPTR)
        {
            return null_node;
        }

        // the first of the domain's
        for (const DCrossRefEntry& node : *nodes)
        {
            if (node.m_domain == _domain)
            {
                return node.m_id;
            }
        }

        return null_node;
    }

    /**
     * @brief Whether a node is bound to an entity.
     *
     * @param[in] _domain  the node's domain.
     * @param[in] _id      its id there.
     * @return `true` when it is; a node's stable id may be any number, 0 among
     *         them, so this and not stable_id_of tells an unbound one.
     */
    D_NODISCARD
    bool is_bound(
        DDomainId _domain,
        DNodeId   _id
    ) const
    {
        return (m_reverse.find(m_reverse_key(_domain,
                                             _id)) != m_reverse.end());
    }

    /**
     * @brief The entity a node stands for.
     *
     * @param[in] _domain  the node's domain.
     * @param[in] _id      its id there.
     * @return the entity's stable id; 0 when the node is bound to none.
     */
    D_NODISCARD
    re_std::uint64_t stable_id_of(
        DDomainId _domain,
        DNodeId   _id
    ) const
    {
        const auto bound = m_reverse.find(m_reverse_key(_domain,
                                                        _id));

        return (bound != m_reverse.end()) ? bound->second
                                          : 0u;
    }

    /**
     * @brief How many entities have a node.
     *
     * @return the count of stable ids bound, not of nodes.
     */
    D_NODISCARD
    std::size_t size() const D_NOEXCEPT
    {
        return m_forward.size();
    }

private:
    /**
     * @brief A node's key in the map back to entities: its domain above its id.
     *
     * @param[in] _domain  the node's domain.
     * @param[in] _id      its id there.
     * @return the key.
     */
    static
    re_std::uint64_t m_reverse_key(
        DDomainId _domain,
        DNodeId   _id
    ) D_NOEXCEPT
    {
        return ( (static_cast<re_std::uint64_t>(_domain) << 32) |
                 static_cast<re_std::uint64_t>(_id) );
    }

    std::unordered_map<re_std::uint64_t,
                       std::vector<DCrossRefEntry>> m_forward;
    std::unordered_map<re_std::uint64_t,
                       re_std::uint64_t>            m_reverse;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSERS_CPP_CROSS_REF_HPP
