/*******************************************************************************
* djinterp [test]                                                  test_tree.hpp
*
* DTestTree, the framework's default test container.
*   DTestTree is one implementation of the test container contract
* (test_container.hpp). Using it is not compulsory, as any container meeting
* the least rung of the contract will do, but it is the framework's reference
* and is tuned for the common case.
*
*   Its shape. DTestTree pairs a set of test kinds with a forest of root test
* objects: { kinds ; the forest }. The forest is one backing tree
* (nary_tree<Element> by default) whose root node is the formal model's
* implied conjunctive root: the test roots in sequence (the queue) are its
* children, and the run succeeds when every root does. The conjunctive root
* is made on first use and is an ordinary node in the walk; the owning
* handler derives its status from its children as it evaluates.
*
*   Kinds and rank. The kinds are any range of DTestKind records
* (std::vector<DTestKind> by default; a DTestKindSet<C> works as well, as
* test_kind.hpp's queries take either). They are metadata held beside the
* tree, never nodes in it. Insertion goes through those queries: append_child
* refuses a child under a parent whose kind is a leaf, and otherwise keeps
* rank monotonic with can_be_child_of(kinds, child, parent). Top-level roots
* (add_root) are free, as the conjunctive root takes any sequence. ValidateRank
* set false compiles the checks out.
*
*   The run surface. Counts by status (count_passed, count_failed,
* count_skipped, count_pending, all_passed, any_failed) sum node status over
* the forest. A DTestObject has no rank or identity of its own: the kind set
* gives rank and whether a node is a leaf, and the handler gives address and
* depth during the walk.
*
*   DTestTree hands all storage to its backing forest and adds the kinds, the
* rank-checked build surface and the run surface on top. It is a template so
* a caller may vary the element, the forest and the kind container, each with
* a default; test_defaults.hpp has the aliases for the common combinations,
* once DBasicTest and the framework's default kinds are there.
*
*   It replaces the old DTestTree overlay, and folds in the detection the
* retired test_tree_traits.hpp and test_tree_concepts.hpp did: only
* is_test_tree, which recognizes this template, is left, as a trait and a
* C++20 concept.
*
*   C++17 or later, as nary_tree.hpp, which this header reaches, is; below it
* this header is empty. The `_v` companions are from C++14 and the concept
* from C++20.
*
* HOW TO USE
* ----------
*     DTestTree<DBasicTest> tree(default_test_kinds());
*
*     auto* root = tree.add_root(make_test(0,
*                                          true));
*
*     tree.append_child(root,
*                       make_test(1,
*                                 true));
*
*   Seed a tree with a kind set, then append nodes; append_child refuses a
* node whose rank does not fit under its parent.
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
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_tree.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.17
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TEST TREE
    -------------
    1.  DTestTree
2.  DETECTION
    ---------
    1.  is_test_tree
    2.  test_tree_type
*/

#ifndef DJINTERP_TEST_TREE_HPP
#define DJINTERP_TEST_TREE_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but
// cpp/container/tree/nary/nary_tree.hpp, which it reaches, needs C++17. Every
// level compiles first; a port down waits until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::integral_constant
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                       // framework root
#include "../../../cpp/meta/type_utility.hpp"              // clean_t
#include "../../../cpp/container/tree/nary/nary_tree.hpp"  // nary_tree
#include "../../../cpp/meta/trait_detect.hpp"  // D_TYPE_TRAIT_VALUE_BOOL
#include "./test_common.hpp"                               // DTestStatus
#include "./test_kind.hpp"                                 // find_kind
#include "./test_container.hpp"                            // has_*_method
#include "./test_object.hpp"                               // is_test_evaluable


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE TEST TREE
//==============================================================================

// 1.1    DTestTree
//------------------------------------------------------------------------------
// DTestTree
//   class: the default test container: a set of test kinds and a forest of
// root test objects, held in a backing tree whose root node is the implied
// conjunctive root. Storage is the backing's; the tree adds the kinds, a
// rank-checked build surface, and a surface for running and counting.
//
//   Element is the test object (it must keep the test object protocol,
// is_test_evaluable). Underlying is the forest's backing, with root(),
// size(), append_child(node_type*, value_type), begin() and end()
// (nary_tree<Element> by default). KindContainer holds the kinds: any range
// of DTestKind records, a DTestKindSet<C> among them (std::vector<DTestKind>
// by default). ValidateRank, `true` by default, has append_child keep the
// leaf and rank rules; `false` compiles them out.
//
//     DTestTree<DBasicTest> tree;
//
//     auto* root = tree.add_root(make_test(0,
//                                          true));
//
//     tree.append_child(root,
//                       make_test(1,
//                                 true));
//
//     const bool ok = tree.all_passed();
template<typename Element,
         typename Underlying    = ::djinterp::DNaryTree<Element>,
         typename KindContainer = ::std::vector<DTestKind>,
         bool     ValidateRank  = true>
class DTestTree
{
    D_STATIC_ASSERT((is_test_evaluable<Element>::value),
                    "`Element` must satisfy the test object protocol "
                    "(is_test_evaluable).");

    D_STATIC_ASSERT((has_root_method<Underlying>::value),
                    "`Underlying` must expose root() (forest backing).");

    D_STATIC_ASSERT((has_size_accessor<Underlying>::value),
                    "`Underlying` must expose size() (forest backing).");

    D_STATIC_ASSERT((has_append_child_method<Underlying>::value),
                    "`Underlying` must expose append_child(node_type*, "
                    "value_type) (forest backing).");

    D_STATIC_ASSERT((has_begin_end<Underlying>::value),
                    "`Underlying` must expose begin()/end() for the run / "
                    "counting surface.");

public:
    using value_type                = Element;
    using underlying_container_type = Underlying;
    using kind_container_type       = KindContainer;
    using node_type                 = typename Underlying::node_type;
    using size_type                 = std::size_t;

    // whether append_child checks rank, fixed at compile time
    static constexpr bool validate_rank = ValidateRank;

    // 1.1.1
    // Construction

    /**
     * @brief Makes an empty tree with no kinds; the conjunctive root is made
     *        on the first add_root.
     */
    DTestTree()
        : m_kinds(),
          m_forest()
    {}

    /**
     * @brief Makes an empty tree with the kinds `_kinds`.
     *
     * @param[in] _kinds  the kinds; moved in.
     */
    explicit
    DTestTree(
        kind_container_type _kinds
    )
        : m_kinds(static_cast<kind_container_type&&>(_kinds)),
          m_forest()
    {}

    /**
     * @brief Makes a tree with the kinds `_kinds` over a forest already
     *        built.
     *
     * @param[in] _kinds   the kinds; moved in.
     * @param[in] _forest  the forest; moved in.
     */
    DTestTree(
        kind_container_type       _kinds,
        underlying_container_type _forest
    )
        : m_kinds(static_cast<kind_container_type&&>(_kinds)),
          m_forest(static_cast<underlying_container_type&&>(_forest))
    {}

    // 1.1.2
    // The kinds and the forest

    /**
     * @brief Gives the kinds.
     *
     * @return the kind container.
     */
    kind_container_type& kinds() D_NOEXCEPT
    {
        return m_kinds;
    }

    /**
     * @brief Gives the kinds, read-only.
     *
     * @return the kind container.
     */
    const kind_container_type& kinds() const D_NOEXCEPT
    {
        return m_kinds;
    }

    /**
     * @brief Gives the backing forest.
     *
     * @return the forest.
     */
    underlying_container_type& underlying() D_NOEXCEPT
    {
        return m_forest;
    }

    /**
     * @brief Gives the backing forest, read-only.
     *
     * @return the forest.
     */
    const underlying_container_type& underlying() const D_NOEXCEPT
    {
        return m_forest;
    }

    // 1.1.3
    // Size, the walk and the root
    //   the trailing return types deduce from Underlying, which is in scope
    // here, where members declared lower in the class are not yet seen.

    /**
     * @brief Gives how many nodes the forest holds.
     *
     * @return the count, the conjunctive root among them.
     */
    size_type size() const D_NOEXCEPT
    {
        return m_forest.size();
    }

    /**
     * @brief Says whether the forest holds no nodes.
     *
     * @return `true` when it is empty.
     */
    bool empty() const D_NOEXCEPT
    {
        return (m_forest.size() == 0);
    }

    /**
     * @brief Gives an iterator to the forest's first node, in walk order.
     *
     * @return the iterator.
     */
    auto begin() -> decltype(std::declval<Underlying&>().begin())
    {
        return m_forest.begin();
    }

    /**
     * @brief Gives the iterator past the forest's last node.
     *
     * @return the iterator.
     */
    auto end() -> decltype(std::declval<Underlying&>().end())
    {
        return m_forest.end();
    }

    /**
     * @brief Gives a read-only iterator to the forest's first node.
     *
     * @return the iterator.
     */
    auto begin() const -> decltype(std::declval<const Underlying&>().begin())
    {
        return m_forest.begin();
    }

    /**
     * @brief Gives the read-only iterator past the forest's last node.
     *
     * @return the iterator.
     */
    auto end() const -> decltype(std::declval<const Underlying&>().end())
    {
        return m_forest.end();
    }

    /**
     * @brief Gives the implied conjunctive root.
     *
     * @return the root, or what the backing gives for none before the first
     *         add_root.
     */
    auto root() -> decltype(std::declval<Underlying&>().root())
    {
        return m_forest.root();
    }

    /**
     * @brief Gives the implied conjunctive root, read-only.
     *
     * @return the root, or what the backing gives for none before the first
     *         add_root.
     */
    auto root() const -> decltype(std::declval<const Underlying&>().root())
    {
        return m_forest.root();
    }

    /**
     * @brief Empties the forest; the kinds stay.
     */
    void clear()
    {
        m_forest.clear();

        return;
    }

    // 1.1.4
    // Building, rank-checked

    /**
     * @brief Adds `_child` as a new top-level test root: a child of the
     *        implied conjunctive root.
     *
     * @warning Allocates.
     *
     * @param[in] _child  the root; copied in.
     * @return the new node.
     * @post The conjunctive root exists.
     *
     * Not rank-checked: the conjunctive root takes any sequence of roots. The
     * first call makes the conjunctive root.
     */
    node_type* add_root(
        value_type _child
    )
    {
        node_type* conjunctive = m_ensure_conjunctive_root();

        return m_forest.append_child(conjunctive,
                                     _child);
    }

    /**
     * @brief Adds `_child` under `_parent`, keeping the kinds' rules.
     *
     * @warning Allocates.
     *
     * @param[in] _parent  the parent; may be null.
     * @param[in] _child   the child; copied in.
     * @return the new node, or nullptr when `_parent` is null or the rules
     *         refuse the child.
     *
     * A parent whose kind is a leaf takes no children; otherwise the child's
     * rank must be at most the parent's (can_be_child_of). With ValidateRank
     * `false` the checks are compiled out.
     */
    node_type* append_child(
        node_type* _parent,
        value_type _child
    )
    {
        // no parent to add under
        if (_parent == nullptr)
        {
            return nullptr;
        }

        // the kinds refuse it
        if (!m_rank_admits(_parent->data(),
                           _child))
        {
            return nullptr;
        }

        return m_forest.append_child(_parent,
                                     _child);
    }

    // 1.1.5
    // Running and counting

    /**
     * @brief Counts the forest's nodes whose status is `_status`.
     *
     * @param[in] _status  the status, of any type that converts to int.
     * @return the count.
     *
     * Statuses compare as numbers, so any representation of them works.
     */
    template<typename StatusType>
    size_type count_by_status(
        StatusType _status
    ) const
    {
        size_type count = 0;

        // every node in the forest, in walk order
        for (auto it = m_forest.begin();
             it != m_forest.end();
             ++it)
        {
            // a node whose status matches, compared as numbers
            if (static_cast<int>(it->status()) ==
                static_cast<int>(_status))
            {
                ++count;
            }
        }

        return count;
    }

    /**
     * @brief Counts the nodes that passed: passed, and xpass and flaky,
     *        which count as passed.
     *
     * @return the count.
     */
    size_type count_passed() const
    {
        return m_count_family(&test_status_passes);
    }

    /**
     * @brief Counts the nodes that failed.
     *
     * @return the count.
     */
    size_type count_failed() const
    {
        return count_by_status(DTestStatus::failed);
    }

    /**
     * @brief Counts the nodes skipped: skipped, and xfail, quarantined and
     *        unresolved, which count as skipped.
     *
     * @return the count.
     */
    size_type count_skipped() const
    {
        return m_count_family(&test_status_skips);
    }

    /**
     * @brief Counts the nodes still pending.
     *
     * @return the count.
     */
    size_type count_pending() const
    {
        return count_by_status(DTestStatus::pending);
    }

    /**
     * @brief Says whether every node passed or was skipped.
     *
     * @return `true` when no node failed, is pending, or is in error.
     */
    bool all_passed() const
    {
        return ( (count_by_status(DTestStatus::failed)  == 0)  &&
                 (count_by_status(DTestStatus::pending) == 0)  &&
                 (count_by_status(DTestStatus::error)   == 0) );
    }

    /**
     * @brief Says whether any node failed.
     *
     * @return `true` when at least one node failed or is in error.
     */
    bool any_failed() const
    {
        return ( (count_by_status(DTestStatus::failed) > 0) ||
                 (count_by_status(DTestStatus::error)  > 0) );
    }

private:
    // 1.1.6
    // The conjunctive root

    /**
     * @brief Gives the implied conjunctive root, making it (a default element)
     *        when the forest is empty.
     *
     * @warning Allocates on the first call.
     *
     * @return the root.
     */
    node_type* m_ensure_conjunctive_root()
    {
        // the first root makes the conjunctive root
        if (m_forest.root() == nullptr)
        {
            m_forest.emplace_root(value_type());
        }

        return m_forest.root();
    }

    // 1.1.7
    // Rank and leaf admission

    /**
     * @brief Says whether `_child` may go under `_parent`.
     *
     * @param[in] _parent  the parent's element.
     * @param[in] _child   the child's element.
     * @return `true` when it may; always, with ValidateRank `false`.
     */
    bool m_rank_admits(
        const value_type& _parent,
        const value_type& _child
    ) const
    {
        return m_rank_admits_dispatch(
            _parent,
            _child,
            std::integral_constant<bool, ValidateRank>{});
    }

    /**
     * @brief m_rank_admits, with the checks on.
     *
     * @param[in] _parent   the parent's element.
     * @param[in] _child    the child's element.
     * @param[in] _checked  the overload's tag.
     * @return `false` when the parent's kind is a leaf; otherwise whether the
     *         child's rank is at most the parent's.
     */
    bool m_rank_admits_dispatch(
        const value_type& _parent,
        const value_type& _child,
        std::true_type    _checked
    ) const
    {
        static_cast<void>(_checked);

        const DTestKind* parent_kind = find_kind(m_kinds,
                                                 _parent.type_id());

        // a parent whose kind is a leaf takes no children
        if ( (parent_kind != nullptr) &&
             (parent_kind->is_leaf) )
        {
            return false;
        }

        // otherwise rank must not rise
        return can_be_child_of(m_kinds,
                               _child.type_id(),
                               _parent.type_id());
    }

    /**
     * @brief m_rank_admits, with the checks compiled out.
     *
     * @param[in] _parent   the parent's element, not read.
     * @param[in] _child    the child's element, not read.
     * @param[in] _checked  the overload's tag.
     * @return `true`.
     */
    bool m_rank_admits_dispatch(
        const value_type& _parent,
        const value_type& _child,
        std::false_type   _checked
    ) const
    {
        static_cast<void>(_parent);
        static_cast<void>(_child);
        static_cast<void>(_checked);

        return true;
    }

    // 1.1.8
    // Counting a family of statuses

    /**
     * @brief Counts the forest's nodes whose status is one of a family, in
     *        one walk.
     *
     * @param[in] _member  says whether a status is one of the family:
     *                     test_status_passes or test_status_skips.
     * @return the count.
     *
     * Statuses compare as numbers, as in count_by_status, so a node of any
     * status type that converts to int is read as the DTestStatus of its
     * number.
     */
    size_type m_count_family(
        bool (*_member)(DTestStatus)
    ) const
    {
        size_type count = 0;

        // every node in the forest, in walk order
        for (auto it = m_forest.begin();
             it != m_forest.end();
             ++it)
        {
            const DTestStatus status =
                static_cast<DTestStatus>(static_cast<int>(it->status()));

            // a node whose status is one of the family
            if (_member(status))
            {
                ++count;
            }
        }

        return count;
    }

    kind_container_type       m_kinds;   // the kinds, beside the tree
    underlying_container_type m_forest;  // the forest, under one root
};


//==============================================================================
// 2.  DETECTION
//==============================================================================

// 2.1    is_test_tree
//------------------------------------------------------------------------------
NS_INTERNAL

    // is_test_tree_instantiation
    //   trait: true when Type is an instantiation of DTestTree.
    template<typename Type>
    struct is_test_tree_instantiation : std::false_type
    {};

    // is_test_tree_instantiation specialization (a DTestTree)
    //   trait: true for any DTestTree.
    template<typename Element,
             typename Underlying,
             typename KindContainer,
             bool     ValidateRank>
    struct is_test_tree_instantiation<
        DTestTree<Element, Underlying, KindContainer, ValidateRank>>
        : std::true_type
    {};

NS_END  // internal

// is_test_tree
//   trait: true when Type, cv and reference qualifiers aside, is an
// instantiation of DTestTree.
template<typename Type>
struct is_test_tree
    : internal::is_test_tree_instantiation<clean_t<Type>>
{};

// is_test_tree_v
//   value: is_test_tree's value, as a variable template, from C++14.
D_TYPE_TRAIT_VALUE_BOOL(is_test_tree)

// 2.2    test_tree_type
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    // test_tree_type
    //   concept: an instantiation of DTestTree, as is_test_tree.
    template<typename Type>
    concept test_tree_type =
        is_test_tree<clean_t<Type>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_TREE_HPP
