/*******************************************************************************
* djinterp [container]                             nary_tree_tests_ownership.cpp
*
*   Who ends a tree's nodes: the tree, whoever detached them, or the last owner
* of a shared root. The values count themselves, so a node ended twice or never
* shows without a sanitizer too.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/nary/nary_tree_tests_ownership.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>    // std::size_t
#include <memory>     // std::allocator, std::shared_ptr
#include <stdexcept>  // std::runtime_error
#include <utility>    // std::move
// djinterp
#include "nary_tree_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    // DCounted
    //   fixture: a value that counts the ones there are, and throws from its
    // constructor when it is told to.
    struct DCounted
    {
        static inline int  s_alive  = 0;
        static inline bool s_throws = false;

        int value;

        // DCounted
        //   method: counts itself among those alive, or throws where it is told
        // to.
        DCounted(
            int _value
        )
            : value(_value)
        {
            m_begin();
        }

        // DCounted
        //   method: a copy counts itself among those alive, or throws where it
        // is told to.
        DCounted(
            const DCounted& _other
        )
            : value(_other.value)
        {
            m_begin();
        }

        DCounted& operator=(
            const DCounted& _other
        ) = default;

        // ~DCounted
        //   method: counts itself out.
        ~DCounted()
        {
            --s_alive;
        }

        // m_begin
        //   method: throws where it is told to, before anything is counted.
        static void m_begin()
        {
            if (s_throws)
            {
                throw std::runtime_error("no value");
            }

            ++s_alive;

            return;
        }
    };

    using tree_type   = DNaryTree<DCounted>;
    using node_type   = tree_type::node_type;
    using shared_type = DNaryTree<DCounted,
                                  std::allocator<DNaryTreeNode<DCounted>>,
                                  void,
                                  DSharedOwningPolicy>;

    // fill
    //   function: a root and two generations of three.
    template<typename Tree>
    void
    fill(
        Tree& _tree
    )
    {
        auto* const root = _tree.emplace_root(0);

        for (int i = 0; i < 3; ++i)
        {
            auto* const child = _tree.append_child(root,
                                                   i);

            for (int j = 0; j < 3; ++j)
            {
                _tree.append_child(child,
                                   j);
            }
        }

        return;
    }
}

/*
tests_nary_tree_moves
  Tests the following:
  - a tree moved from is empty, and one moved onto ends what it had
  - a new root made from the old one's value has that value
*/
bool
tests_nary_tree_moves()
{
    {
        tree_type first;
        tree_type second;

        fill(first);
        fill(second);

        if (DCounted::s_alive != 26)
        {
            return false;
        }

        second = std::move(first);

        if ( (DCounted::s_alive != 13)  ||
             (!first.empty())           ||
             (second.size() != 13u) )
        {
            return false;
        }

        second.root()->data().value = 42;
        second.emplace_root(second.root()->data());

        if ( (second.size() != 1u) ||
             (second.root()->data().value != 42) )
        {
            return false;
        }
    }

    return (DCounted::s_alive == 0);
}

/*
tests_nary_tree_detach
  Tests the following:
  - a detached node is out of the tree with its subtree, and is the caller's
  - the root detached leaves the tree empty
*/
bool
tests_nary_tree_detach()
{
    {
        tree_type                            tree;
        std::allocator<node_type>            allocator;
        using traits_type = std::allocator_traits<std::allocator<node_type>>;

        fill(tree);

        node_type* const leaf   = tree.root()->first_child()->last_child();
        node_type* const gone   = tree.detach(leaf);
        node_type* const branch = tree.root()->first_child();

        if ( (gone != leaf)               ||
             (gone->parent() != nullptr)  ||
             (tree.size() != 12u)         ||
             (branch->last_child()->data().value != 1) )
        {
            return false;
        }

        traits_type::destroy(allocator,
                             gone);
        traits_type::deallocate(allocator,
                                gone,
                                1u);

        // a tree of one, and its root taken
        tree_type        single;
        node_type* const root = single.emplace_root(7);

        if ( (single.detach(root) != root)  ||
             (!single.empty())              ||
             (single.root() != nullptr) )
        {
            return false;
        }

        traits_type::destroy(allocator,
                             root);
        traits_type::deallocate(allocator,
                                root,
                                1u);
        tree.remove_subtree(tree.root());

        if ( (!tree.empty()) ||
             (DCounted::s_alive != 0) )
        {
            return false;
        }
    }

    return (DCounted::s_alive == 0);
}

/*
tests_nary_tree_shared
  Tests the following:
  - a shared tree ends all its nodes, not its root alone
  - while another owner holds the root, all its nodes stay
  - the root of a shared tree is not detached, and removing it lets go of it
*/
bool
tests_nary_tree_shared()
{
    std::shared_ptr<shared_type::node_type> held;

    {
        shared_type tree;

        fill(tree);

        if ( (DCounted::s_alive != 13)              ||
             (tree.detach(tree.root()) != nullptr)  ||
             (tree.size() != 13u) )
        {
            return false;
        }

        tree.remove_subtree(tree.root()->first_child());

        if ( (DCounted::s_alive != 9) ||
             (tree.size() != 9u) )
        {
            return false;
        }

        held = tree.entry_storage_ref();
        tree.remove_subtree(tree.root());

        if ( (!tree.empty()) ||
             (DCounted::s_alive != 9) )
        {
            return false;
        }

        fill(tree);
    }

    if ( (DCounted::s_alive != 9) ||
         (held->last_child()->last_child()->data().value != 2) )
    {
        return false;
    }

    held.reset();

    return (DCounted::s_alive == 0);
}

/*
tests_nary_tree_throwing_value
  Tests the following:
  - a value that throws from its constructor leaves the tree as it was, whether
    it was to be a child or a new root
*/
bool
tests_nary_tree_throwing_value()
{
    tree_type tree;
    int       thrown = 0;

    fill(tree);
    DCounted::s_throws = true;

    try
    {
        tree.append_child(tree.root(),
                          1);
    }
    catch (const std::runtime_error&)
    {
        ++thrown;
    }

    try
    {
        tree.emplace_root(1);
    }
    catch (const std::runtime_error&)
    {
        ++thrown;
    }

    DCounted::s_throws = false;

    return ( (thrown == 2)         &&
             (tree.size() == 13u)  &&
             (DCounted::s_alive == 13) );
}

/*
tests_nary_tree_deep
  Tests the following:
  - a tree of three hundred thousand nodes, each the last one's only child, is
    measured, filtered, mapped, pruned and ended, none of which recurses
*/
bool
tests_nary_tree_deep()
{
    constexpr int                 count = 300000;
    DNaryTree<int>                tree;
    DNaryTree<int>::node_type*    at    = tree.emplace_root(0);
    const auto                    odd   = [](int _value)
    {
        return ((_value % 2) != 0);
    };
    const auto                    early = [](int _value)
    {
        return (_value == 1000);
    };
    const auto                    next  = [](int _value)
    {
        return _value + 1;
    };

    for (int i = 1; i < count; ++i)
    {
        at = tree.append_child(at,
                               i);
    }

    const DNaryTree<int> kept   = tree.filter(early);
    const DNaryTree<int> mapped = tree.transform(next);

    if ( (tree.height() != static_cast<std::size_t>(count - 1))  ||
         (kept.size() != 1001u)                                  ||
         (mapped.size() != static_cast<std::size_t>(count))      ||
         (mapped.root()->data() != 1) )
    {
        return false;
    }

    // from the last node, which is odd, up: every node has a match beneath it
    if ( (tree.prune(odd) != 0u) ||
         (tree.prune(early) != static_cast<std::size_t>(count - 1001)) )
    {
        return false;
    }

    return (tree.erase_if(early) == 1u);
}

NS_END  // testing
NS_END  // djinterp
