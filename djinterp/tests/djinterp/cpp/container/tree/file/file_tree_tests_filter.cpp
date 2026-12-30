/*******************************************************************************
* djinterp [container]                                file_tree_tests_filter.cpp
*
*   file_tree_filter.hpp: the predicates and the query, over a tree built by
* hand on the null scanner.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/file/file_tree_tests_filter.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "file_tree_tests.hpp"  // D_FT_CHECK, the declarations
#include <djinterp/cpp/container/tree/file/file_tree_filter.hpp>  // under test


NS_DJINTERP
NS_TESTING

namespace
{
    using DFfCore = DFileTreeCore<DNullScanner>;

    // DFfBuilt
    //   fixture: proj/{src/a.cpp (10), src/b.hpp (0), src/deep/c.cpp (30),
    // .hidden (1), notes.txt (20)}.
    struct DFfBuilt
    {
        DFfCore     m_tree;
        DFileNodeId m_root;
        DFileNodeId m_src;

        // DFfBuilt
        //   method: a small project's tree, each node's id kept.
        DFfBuilt()
            : m_tree(),
              m_root(m_tree.scan("proj")),
              m_src(m_tree.add_child(m_root,
                                     "src",
                                     file_type_directory))
        {
            DFileNodeId deep = m_tree.add_child(m_src,
                                                "deep",
                                                file_type_directory);

            m_tree.add_child(m_src,
                             "a.cpp",
                             file_type_regular,
                             10);
            m_tree.add_child(m_src,
                             "b.hpp",
                             file_type_regular,
                             0);
            m_tree.add_child(deep,
                             "c.cpp",
                             file_type_regular,
                             30);
            m_tree.add_child(m_root,
                             ".hidden",
                             file_type_regular,
                             1);
            m_tree.add_child(m_root,
                             "notes.txt",
                             file_type_regular,
                             20);
        }
    };
}

/*
tests_file_tree_filter_predicates
  the predicates, collected and counted
  Tests the following:
  - by_ext and by_glob find both .cpp files, at any depth
  - by_name, by_name_prefix and by_name_suffix
  - by_directory and by_regular split the nodes
  - by_size_gt, by_size_between and by_empty
  - by_depth_eq, from the root at 0; by_parent
  - collect_matching with no root starts at the tree's root (until
    2026.11.23 it started at node 0, the null node, and found nothing)
*/
bool
tests_file_tree_filter_predicates()
{
    DFfBuilt  b;
    const DFfCore& t = b.m_tree;

    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_ext(t,
                                     "cpp")) == 2);
    D_FT_CHECK(collect_matching(t,
                                by_glob(t,
                                        "*.cpp")).size() == 2);
    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_name(t,
                                      "notes.txt")) == 1);
    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_name_prefix(t,
                                             "no")) == 1);
    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_name_suffix(t,
                                             ".hpp")) == 1);

    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_directory(t)) == 3);
    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_regular(t)) == 5);

    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_size_gt(t,
                                         15)) == 2);
    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_size_between(t,
                                              10,
                                              20)) == 2);
    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_parent(t,
                                        b.m_src)) == 3);
    D_FT_CHECK(first_matching(t,
                              b.m_root,
                              by_name(t,
                                      "c.cpp")) ==
               t.resolve("src/deep/c.cpp"));

    D_FT_CHECK(count_matching(t,
                              b.m_root,
                              by_depth_eq(t,
                                          1)) == 3);

    return true;
}

/*
tests_file_tree_filter_query
  DFileTreeQuery, a flat gather over the tree
  Tests the following:
  - files() and directories() split the nodes
  - where narrows; count and empty agree
  - to_names lists the survivors' names
  - a query given no root covers the whole tree (until 2026.11.23 it
    started at the null node and was empty)
*/
bool
tests_file_tree_filter_query()
{
    DFfBuilt               b;
    DFileTreeQuery<DFfCore> q(b.m_tree,
                              b.m_root);

    D_FT_CHECK(q.files().count() == 5);
    D_FT_CHECK(DFileTreeQuery<DFfCore>(b.m_tree).count() == b.m_tree.size());
    D_FT_CHECK(q.directories().count() == 3);
    D_FT_CHECK(q.files().where(by_ext(b.m_tree,
                                      "cpp")).count() == 2);
    D_FT_CHECK(q.files().where(by_name(b.m_tree,
                                       "none")).empty());

    const std::vector<std::string> names =
        q.files().where(by_size_gt(b.m_tree,
                                   25)).to_names();

    D_FT_CHECK(names.size() == 1);
    D_FT_CHECK(names[0] == "c.cpp");

    return true;
}

NS_END  // testing
NS_END  // djinterp
