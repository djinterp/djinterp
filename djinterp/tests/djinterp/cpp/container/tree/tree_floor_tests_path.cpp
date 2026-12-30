/*******************************************************************************
* djinterp [container]                                 tree_floor_tests_path.cpp
*
*   tree_path.hpp: the path helper over a node arena whose payloads are
* names: root/{src/{main, util}, docs}.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/tree_floor_tests_path.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp
#include "tree_floor_tests.hpp"  // D_TF_CHECK, the declarations
#include <djinterp/cpp/container/tree/tree_path.hpp>  // under test

// std
#include <string>  // std::string


NS_DJINTERP
NS_TESTING

namespace
{
    // name_of
    //   fixture: the accessor, as the header documents it: a node's
    // component, here a view of its payload, a name.
    struct name_of
    {
        // operator()
        //   method: a node's name as a component, not copied.
        DComponentView operator()(
            const DNodeArena<std::string>& _arena,
            DNodeId                        _id
        ) const
        {
            const std::string& name = _arena.data(_id);

            return DComponentView{ name.data(), name.size() };
        }
    };

    // DTfArena
    //   fixture: root/{src/{main, util}, docs}, built with append_child.
    struct DTfArena
    {
        DNodeArena<std::string> m_arena;
        DNodeId                 m_root;
        DNodeId                 m_src;
        DNodeId                 m_main;
        DNodeId                 m_util;
        DNodeId                 m_docs;

        // DTfArena
        //   method: a small project's nodes, each id kept.
        DTfArena()
            : m_arena(),
              m_root(m_arena.allocate(std::string("root"))),
              m_src(m_arena.allocate(std::string("src"))),
              m_main(m_arena.allocate(std::string("main"))),
              m_util(m_arena.allocate(std::string("util"))),
              m_docs(m_arena.allocate(std::string("docs")))
        {
            m_arena.append_child(m_root,
                                 m_src);
            m_arena.append_child(m_src,
                                 m_main);
            m_arena.append_child(m_src,
                                 m_util);
            m_arena.append_child(m_root,
                                 m_docs);
        }
    };
}

/*
tests_tree_floor_path_resolve_and_build
  resolving names from a node, and building a node's path
  Tests the following:
  - resolve from the root finds each node by the names below it
  - a missing name resolves to null_node
  - build joins the names from the root, with the separator asked for
*/
bool
tests_tree_floor_path_resolve_and_build()
{
    DTfArena t;
    auto     path = make_tree_path<DComponentView>(t.m_arena,
                                                   name_of());

    D_TF_CHECK(path.resolve(t.m_root,
                            std::string("src/util")) == t.m_util);
    D_TF_CHECK(path.resolve(t.m_root,
                            std::string("docs")) == t.m_docs);
    D_TF_CHECK(path.resolve(t.m_src,
                            std::string("main")) == t.m_main);
    D_TF_CHECK(path.resolve(t.m_root,
                            std::string("src/none")) == null_node);

    // the default separator is the platform's: '\\' on Windows, '/' elsewhere
    D_TF_CHECK(path.build(t.m_util) == path.build(t.m_util,
                                                  path_separator));
    D_TF_CHECK(path.build(t.m_util,
                          '/').find("src/util") != std::string::npos);
    D_TF_CHECK(path.build(t.m_util,
                          '\\').find("src\\util") !=
               std::string::npos);

    return true;
}

/*
tests_tree_floor_path_relations
  where nodes stand to one another
  Tests the following:
  - depth counts the parent links up to the root
  - ancestors lists them; lca and is_ancestor
  - the relative path climbs with ".." and descends by name
*/
bool
tests_tree_floor_path_relations()
{
    DTfArena t;
    auto     path = make_tree_path<DComponentView>(t.m_arena,
                                                   name_of());

    D_TF_CHECK(path.depth(t.m_root) == 0);
    D_TF_CHECK(path.depth(t.m_util) == 2);
    D_TF_CHECK(path.ancestors(t.m_util).size() == 2);
    D_TF_CHECK(path.lca(t.m_main,
                        t.m_util) == t.m_src);
    D_TF_CHECK(path.lca(t.m_util,
                        t.m_docs) == t.m_root);
    D_TF_CHECK(path.is_ancestor(t.m_src,
                                t.m_main));
    D_TF_CHECK(!path.is_ancestor(t.m_docs,
                                 t.m_main));

    const std::string rel = path.relative_string(t.m_main,
                                                 t.m_docs);

    D_TF_CHECK(rel.find("..") != std::string::npos);
    D_TF_CHECK(rel.find("docs") != std::string::npos);

    return true;
}

NS_END  // testing
NS_END  // djinterp
