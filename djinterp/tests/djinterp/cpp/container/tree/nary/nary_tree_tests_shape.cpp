/*******************************************************************************
* djinterp [container]                                 nary_tree_tests_shape.cpp
*
*   Where a node is: its path and its address, its level and its height, its
* ancestors, and when a map of the values keeps every address.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/nary/nary_tree_tests_shape.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <vector>  // std::vector
// djinterp
#include "nary_tree_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    using tree_type = DNaryTree<int>;
    using node_type = tree_type::node_type;
    using ints_type = std::vector<int>;

    // DSample
    //   fixture: 1 with children 2, 3 and 4; 2 with 5 and 6; 6 with 7.
    struct DSample
    {
        tree_type  tree;
        node_type* nodes[8];

        // DSample
        //   method: the tree the file's tests share, each node kept under its
        // number.
        DSample()
            : tree(),
              nodes()
        {
            nodes[1] = tree.emplace_root(1);
            nodes[2] = tree.append_child(nodes[1],
                                         2);
            nodes[3] = tree.append_child(nodes[1],
                                         3);
            nodes[4] = tree.append_child(nodes[1],
                                         4);
            nodes[5] = tree.append_child(nodes[2],
                                         5);
            nodes[6] = tree.append_child(nodes[2],
                                         6);
            nodes[7] = tree.append_child(nodes[6],
                                         7);
        }
    };
}

/*
tests_nary_tree_addresses
  Tests the following:
  - a node's address is the labels below the root on its path, and resolves to
    it; the root's is empty
  - an address with a label no child has resolves to nothing
  - a node outside the tree has no address
*/
bool
tests_nary_tree_addresses()
{
    DSample         sample;
    tree_type&      tree = sample.tree;
    const ints_type to_seven{ 2, 6, 7 };

    if ( (tree.address(sample.nodes[7]) != to_seven)      ||
         (tree.resolve(to_seven) != sample.nodes[7])      ||
         (!tree.address(sample.nodes[1]).empty())         ||
         (tree.resolve(ints_type()) != sample.nodes[1])   ||
         (tree.resolve(ints_type{ 2, 7 }) != nullptr)     ||
         (tree.resolve(ints_type{ 9, 1, 1 }) != nullptr)  ||
         (tree.find_child(sample.nodes[2],
                          6) != sample.nodes[6]) )
    {
        return false;
    }

    const std::vector<const node_type*> path = tree.path(sample.nodes[7]);

    if ( (path.size() != 4u)           ||
         (path[0] != sample.nodes[1])  ||
         (path[1] != sample.nodes[2])  ||
         (path[2] != sample.nodes[6])  ||
         (path[3] != sample.nodes[7]) )
    {
        return false;
    }

    DSample other;

    return tree.address(other.nodes[7]).empty();
}

/*
tests_nary_tree_relations
  Tests the following:
  - the level counts up and the height down, and depth is the level
  - a node is not its own ancestor
  - the lowest common ancestor of a node and one above it is the one above
  - the children of a node, in order
*/
bool
tests_nary_tree_relations()
{
    DSample          sample;
    const tree_type& tree = sample.tree;
    node_type* const* n   = sample.nodes;
    ints_type        children;

    for (const int value : tree.children(static_cast<const node_type*>(n[1])))
    {
        children.push_back(value);
    }

    return ( (tree.level(n[1]) == 0u)        &&
             (tree.level(n[7]) == 3u)        &&
             (tree.depth(n[6]) == 2u)        &&
             (tree.height() == 3u)           &&
             (tree.height(n[2]) == 2u)       &&
             (tree.height(n[3]) == 0u)       &&
             (tree.is_ancestor(n[2],
                               n[7]))        &&
             (!tree.is_ancestor(n[7],
                                n[2]))       &&
             (!tree.is_ancestor(n[2],
                                n[2]))       &&
             (!tree.is_ancestor(n[3],
                                n[7]))       &&
             (tree.lca(n[5],
                       n[7]) == n[2])        &&
             (tree.lca(n[7],
                       n[4]) == n[1])        &&
             (tree.lca(n[2],
                       n[7]) == n[2])        &&
             (tree.lca(n[2],
                       nullptr) == nullptr)  &&
             (children == ints_type{ 2, 3, 4 }) );
}

/*
tests_nary_tree_separation
  Tests the following:
  - siblings with distinct values make the tree addressable, and two alike do
    not, though two alike under different parents do
  - a map that gives two siblings one value is said to, before it is applied
  - a map in place changes every value and no place
*/
bool
tests_nary_tree_separation()
{
    DSample    sample;
    tree_type& tree = sample.tree;
    const auto twice = [](int _value)
    {
        return _value * 2;
    };
    const auto half = [](int _value)
    {
        return _value / 2;
    };

    if ( (!tree.is_addressable())                       ||
         (!tree.transform_preserves_separation(twice))  ||
         (tree.transform_preserves_separation(half)) )
    {
        return false;
    }

    tree.transform_in_place(twice);

    if (tree.address(sample.nodes[7]) != (ints_type{ 4, 12, 14 }))
    {
        return false;
    }

    tree.append_child(sample.nodes[3],
                      4);

    if (!tree.is_addressable())
    {
        return false;
    }

    tree.append_child(sample.nodes[1],
                      4);

    return ( (!tree.is_addressable())                &&
             (!tree.is_separating(sample.nodes[1]))  &&
             (tree.is_separating(sample.nodes[2])) );
}

NS_END  // testing
NS_END  // djinterp
