/*******************************************************************************
* djinterp [container]                                 nary_tree_tests_model.cpp
*
*   The same random calls on a tree and on a plain one, a value and a vector of
* children, compared after each by every walk and every count. The values are
* strings, so that one ended twice or not at all shows under a sanitizer.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/nary/nary_tree_tests_model.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <algorithm>  // std::max, std::reverse
#include <cstddef>    // std::size_t
#include <memory>     // std::unique_ptr
#include <random>     // std::mt19937
#include <string>     // std::string, std::to_string
#include <utility>    // std::move
#include <vector>     // std::vector
// djinterp
#include "nary_tree_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    using tree_type  = DNaryTree<std::string>;
    using node_type  = tree_type::node_type;
    using words_type = std::vector<std::string>;

    // DPlain
    //   fixture: a node of the plain tree.
    struct DPlain
    {
        std::string                          value;
        std::vector<std::unique_ptr<DPlain>> children;

        // DPlain
        //   method: a leaf with a value.
        explicit
        DPlain(
            const std::string& _value
        )
            : value(_value),
              children()
        {}
    };

    using plain_ptr = std::unique_ptr<DPlain>;

    // walks: the plain tree's, by the definitions of each order

    // pre_order
    //   function: a node, then what is below it.
    void
    pre_order(
        const DPlain& _node,
        words_type&   _out
    )
    {
        _out.push_back(_node.value);

        for (const plain_ptr& child : _node.children)
        {
            pre_order(*child,
                      _out);
        }

        return;
    }

    // post_order
    //   function: what is below a node, then the node.
    void
    post_order(
        const DPlain& _node,
        words_type&   _out
    )
    {
        for (const plain_ptr& child : _node.children)
        {
            post_order(*child,
                       _out);
        }

        _out.push_back(_node.value);

        return;
    }

    // leaf_order
    //   function: the nodes with nothing below them, from the left.
    void
    leaf_order(
        const DPlain& _node,
        words_type&   _out
    )
    {
        if (_node.children.empty())
        {
            _out.push_back(_node.value);
        }

        for (const plain_ptr& child : _node.children)
        {
            leaf_order(*child,
                       _out);
        }

        return;
    }

    // level_order
    //   function: row by row, from the root down.
    void
    level_order(
        const DPlain& _root,
        words_type&   _out
    )
    {
        std::vector<const DPlain*> row(1u,
                                       &_root);

        while (!row.empty())
        {
            std::vector<const DPlain*> below;

            for (const DPlain* node : row)
            {
                _out.push_back(node->value);

                for (const plain_ptr& child : node->children)
                {
                    below.push_back(child.get());
                }
            }

            row.swap(below);
        }

        return;
    }

    // height_of
    //   function: the edges from a node to its deepest leaf.
    std::size_t
    height_of(
        const DPlain& _node
    )
    {
        std::size_t best = 0u;

        for (const plain_ptr& child : _node.children)
        {
            best = (std::max)(best, height_of(*child) + 1u);
        }

        return best;
    }

    // linked
    //   function: true when a node's five links agree with one another, all the
    // way down.
    bool
    linked(
        const node_type* _node
    )
    {
        const node_type* before = nullptr;

        for (const node_type* child = _node->first_child();
             child != nullptr;
             child = child->next_sibling())
        {
            if ( (child->parent() != _node)         ||
                 (child->prev_sibling() != before)  ||
                 (!linked(child)) )
            {
                return false;
            }

            before = child;
        }

        return (_node->last_child() == before);
    }

    // matches
    //   function: true when the two trees are one, by every walk.
    bool
    matches(
        const tree_type& _tree,
        const DPlain*    _plain
    )
    {
        words_type pre;
        words_type post;
        words_type leaf;
        words_type level;

        if (_plain == nullptr)
        {
            return ( (_tree.empty())            &&
                     (_tree.root() == nullptr)  &&
                     (_tree.values().empty()) );
        }

        pre_order(*_plain,
                  pre);
        post_order(*_plain,
                   post);
        leaf_order(*_plain,
                   leaf);
        level_order(*_plain,
                    level);

        words_type back(_tree.rbegin(),
                        _tree.rend());

        std::reverse(back.begin(),
                     back.end());

        return ( (_tree.size() == pre.size())                 &&
                 (linked(_tree.root()))                       &&
                 (_tree.height() == height_of(*_plain))       &&
                 (_tree.values() == pre)                      &&
                 (words_type(_tree.begin(),
                             _tree.end()) == pre)             &&
                 (back == pre)                                &&
                 (_tree.leaves() == leaf)                     &&
                 (words_type(_tree.postorder_begin(),
                             _tree.postorder_end()) == post)  &&
                 (words_type(_tree.level_begin(),
                             _tree.level_end()) == level) );
    }

    // DSpot
    //   fixture: one node of each tree, in one place, with its plain parent.
    struct DSpot
    {
        node_type*  node;
        DPlain*     plain;
        DPlain*     parent;
        std::size_t at;  // its index among its parent's children
    };

    // gather
    //   function: each node of the tree with its fellow in the model, its
    // parent and its place.
    void
    gather(
        node_type*          _node,
        DPlain*             _plain,
        DPlain*             _parent,
        std::size_t         _at,
        std::vector<DSpot>& _out
    )
    {
        _out.push_back(DSpot{ _node, _plain, _parent, _at });

        node_type* child = _node->first_child();

        for (std::size_t i = 0u; i < _plain->children.size(); ++i)
        {
            gather(child,
                   _plain->children[i].get(),
                   _plain,
                   i,
                   _out);
            child = child->next_sibling();
        }

        return;
    }

    // keep_closure
    //   function: the plain tree without what has no match at or beneath it.
    template<typename Predicate>
    bool
    keep_closure(
        DPlain&   _node,
        Predicate _predicate
    )
    {
        std::vector<plain_ptr> kept;

        for (plain_ptr& child : _node.children)
        {
            if (keep_closure(*child,
                             _predicate))
            {
                kept.push_back(std::move(child));
            }
        }

        _node.children.swap(kept);

        return ( (!_node.children.empty()) ||
                 (_predicate(_node.value)) );
    }

    // drop_matches
    //   function: the plain tree without any match, and what was beneath it.
    template<typename Predicate>
    void
    drop_matches(
        DPlain&   _node,
        Predicate _predicate
    )
    {
        std::vector<plain_ptr> kept;

        for (plain_ptr& child : _node.children)
        {
            if (!_predicate(child->value))
            {
                drop_matches(*child,
                             _predicate);
                kept.push_back(std::move(child));
            }
        }

        _node.children.swap(kept);

        return;
    }

    // copy_of
    //   function: the node and all that is below it, again.
    plain_ptr
    copy_of(
        const DPlain& _node
    )
    {
        plain_ptr out(new DPlain(_node.value));

        for (const plain_ptr& child : _node.children)
        {
            out->children.push_back(copy_of(*child));
        }

        return out;
    }

    // rename
    //   function: marks the node and all that is below it.
    void
    rename(
        DPlain& _node
    )
    {
        _node.value += "+";

        for (plain_ptr& child : _node.children)
        {
            rename(*child);
        }

        return;
    }

    // step
    //   function: one random call on both; false when the two disagree.
    bool
    step(
        std::mt19937& _random,
        tree_type&    _tree,
        plain_ptr&    _plain,
        int&          _number
    )
    {
        const std::string value = std::to_string(_number++) +
                                  " and enough to be on the heap";

        if (!_plain)
        {
            _tree.emplace_root(value);
            _plain.reset(new DPlain(value));

            return true;
        }

        std::vector<DSpot> spots;

        gather(_tree.root(),
               _plain.get(),
               nullptr,
               0u,
               spots);

        const DSpot       spot  = spots[_random() % spots.size()];
        const unsigned    digit = _random() % 7u;
        const auto        match = [digit](const std::string& _value)
        {
            return ((static_cast<unsigned>(std::stoi(_value)) % 7u) == digit);
        };

        switch (_random() % 14u)
        {
            case 0:
            case 1:
            case 2:
            {
                _tree.append_child(spot.node,
                                   value);
                spot.plain->children.push_back(plain_ptr(new DPlain(value)));

                return true;
            }
            case 3:
            case 4:
            {
                _tree.prepend_child(spot.node,
                                    value);
                spot.plain->children.insert(spot.plain->children.begin(),
                                            plain_ptr(new DPlain(value)));

                return true;
            }
            case 5:
            case 6:
            {
                if (spot.parent == nullptr)
                {
                    return true;
                }

                const bool after = ((_random() % 2u) == 0u);

                after ? _tree.insert_after(spot.node,
                                           value)
                      : _tree.insert_before(spot.node,
                                            value);
                spot.parent->children.insert(
                    spot.parent->children.begin() +
                    static_cast<std::ptrdiff_t>(spot.at + (after ? 1u : 0u)),
                    plain_ptr(new DPlain(value)));

                return true;
            }
            case 7:
            {
                _tree.remove_subtree(spot.node);

                if (spot.parent == nullptr)
                {
                    _plain.reset();
                }
                else
                {
                    spot.parent->children.erase(
                        spot.parent->children.begin() +
                        static_cast<std::ptrdiff_t>(spot.at));
                }

                return true;
            }
            case 8:
            {
                const DSpot onto  = spots[_random() % spots.size()];
                bool        legal = (spot.parent != nullptr);

                for (const node_type* n = onto.node;
                     n != nullptr;
                     n = n->parent())
                {
                    legal = ( (legal) &&
                              (n != spot.node) );
                }

                if (_tree.move_subtree(spot.node,
                                       onto.node) != legal)
                {
                    return false;
                }

                if (legal)
                {
                    plain_ptr moved = std::move(spot.parent->children[spot.at]);

                    spot.parent->children.erase(
                        spot.parent->children.begin() +
                        static_cast<std::ptrdiff_t>(spot.at));
                    onto.plain->children.push_back(std::move(moved));
                }

                return true;
            }
            case 9:
            {
                // the same closure by filter, which leaves the tree alone
                plain_ptr       kept = copy_of(*_plain);
                const bool      any  = keep_closure(*kept,
                                                    match);
                const tree_type out  = _tree.filter(match);

                return matches(out,
                               any ? kept.get() : nullptr);
            }
            case 10:
            {
                if ((_random() % 4u) != 0u)
                {
                    return true;
                }

                const std::size_t before = _tree.size();
                const std::size_t gone   = _tree.prune(match);

                if (!keep_closure(*_plain,
                                  match))
                {
                    _plain.reset();
                }

                return (gone == (before - _tree.size()));
            }
            case 11:
            {
                const std::size_t before = _tree.size();
                const std::size_t gone   = _tree.erase_if(match);

                if (match(_plain->value))
                {
                    _plain.reset();
                }
                else
                {
                    drop_matches(*_plain,
                                 match);
                }

                return (gone == (before - _tree.size()));
            }
            case 12:
            {
                const auto  more  = [](const std::string& _value)
                {
                    return _value + "+";
                };
                plain_ptr   other = copy_of(*_plain);
                std::size_t count = 0u;

                rename(*other);

                for (const DSpot& each : spots)
                {
                    count += match(each.plain->value) ? 1u : 0u;
                }

                return ( (matches(_tree.transform(more),
                                  other.get()))            &&
                         (_tree.count_if(match) == count)  &&
                         (_tree.select(match).size() == count) );
            }
            default:
            {
                tree_type other(std::move(_tree));

                if (!_tree.empty())
                {
                    return false;
                }

                _tree = std::move(other);

                return true;
            }
        }
    }
}

/*
tests_nary_tree_model
  Tests the following:
  - after each of six thousand random calls the tree and a plain one that had
    the same calls agree by every walk, forwards and back, by size and by
    height, and the tree's links agree with one another
  - filter and transform leave the tree as it was, prune and erase_if say how
    many nodes went, and move_subtree refuses the root and a node's own subtree
*/
bool
tests_nary_tree_model()
{
    for (unsigned seed = 1u; seed <= 6u; ++seed)
    {
        std::mt19937 random(seed);
        tree_type    tree;
        plain_ptr    plain;
        int          number = 0;

        for (int i = 0; i < 1000; ++i)
        {
            if ( (!step(random,
                        tree,
                        plain,
                        number)) ||
                 (!matches(tree,
                           plain.get())) )
            {
                return false;
            }
        }
    }

    return true;
}

/*
tests_nary_tree_empty
  Tests the following:
  - an empty tree has no root, no height and nothing to walk, and filtering,
    pruning, mapping and clearing it do nothing
*/
bool
tests_nary_tree_empty()
{
    tree_type  tree;
    const auto all = [](const std::string&)
    {
        return true;
    };
    const auto same = [](const std::string& _value)
    {
        return _value;
    };

    tree.clear();
    tree.remove_subtree(nullptr);

    return ( (matches(tree,
                      nullptr))                 &&
             (!tree.has_root())                 &&
             (tree.height() == 0u)              &&
             (tree.begin() == tree.end())       &&
             (tree.detach(nullptr) == nullptr)  &&
             (tree.prune(all) == 0u)            &&
             (tree.erase_if(all) == 0u)         &&
             (tree.filter(all).empty())         &&
             (tree.transform(same).empty())     &&
             (tree.select(all).empty())         &&
             (tree.nodes().empty())             &&
             (tree.leaves().empty())            &&
             (tree.is_addressable())            &&
             (tree.resolve(words_type(1u,
                                      "a")) == nullptr) );
}

NS_END  // testing
NS_END  // djinterp
