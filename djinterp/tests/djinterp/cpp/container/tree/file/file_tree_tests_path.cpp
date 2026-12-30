/*******************************************************************************
* djinterp [container]                                  file_tree_tests_path.cpp
*
*   file_tree_path.hpp: the path helper over a tree built by hand on the null
* scanner.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/file/file_tree_tests_path.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "file_tree_tests.hpp"  // D_FT_CHECK, the declarations
#include <djinterp/cpp/container/tree/file/file_tree_path.hpp>  // under test


NS_DJINTERP
NS_TESTING

namespace
{
    using DFpCore = DFileTreeCore<DNullScanner>;

    // DFpBuilt
    //   fixture: proj/{src/lib/a.tar.gz, src/main.cpp, docs/guide.md}.
    struct DFpBuilt
    {
        DFpCore     m_tree;
        DFileNodeId m_root;
        DFileNodeId m_src;
        DFileNodeId m_lib;
        DFileNodeId m_archive;
        DFileNodeId m_main;
        DFileNodeId m_docs;
        DFileNodeId m_guide;

        // DFpBuilt
        //   method: a small project's tree, each node's id kept.
        DFpBuilt()
            : m_tree(),
              m_root(m_tree.scan("proj")),
              m_src(m_tree.add_child(m_root,
                                     "src",
                                     file_type_directory)),
              m_lib(m_tree.add_child(m_src,
                                     "lib",
                                     file_type_directory)),
              m_archive(m_tree.add_child(m_lib,
                                         "a.tar.gz",
                                         file_type_regular,
                                         7)),
              m_main(m_tree.add_child(m_src,
                                      "main.cpp",
                                      file_type_regular,
                                      9)),
              m_docs(m_tree.add_child(m_root,
                                      "docs",
                                      file_type_directory)),
              m_guide(m_tree.add_child(m_docs,
                                       "guide.md",
                                       file_type_regular,
                                       2))
        {}
    };
}

/*
tests_file_tree_path_resolve_and_build
  resolving and building paths
  Tests the following:
  - resolve takes '/' and '\\' alike, and a missing component gives null
  - resolve_many answers each path in order
  - with no starting node, each starts at the tree's root (until
    2026.11.23 they started at node 0, the null node, and found nothing)
  - build_posix and build_windows differ only in the separator
  - extension and stem split at the last dot
*/
bool
tests_file_tree_path_resolve_and_build()
{
    DFpBuilt                     b;
    DFileTreePath<DFpCore>       path(b.m_tree);
    const std::vector<DFileNodeId> many =
        path.resolve_many({ "src/main.cpp", "nope", "docs\\guide.md" });

    D_FT_CHECK(path.resolve("src/lib/a.tar.gz") == b.m_archive);
    D_FT_CHECK(path.resolve("src\\lib\\a.tar.gz") == b.m_archive);
    D_FT_CHECK(path.resolve("src/nope") == null_file_node);
    D_FT_CHECK(many.size() == 3);
    D_FT_CHECK(many[0] == b.m_main);
    D_FT_CHECK(many[1] == null_file_node);
    D_FT_CHECK(many[2] == b.m_guide);
    D_FT_CHECK(path.resolve("lib/a.tar.gz",
                            b.m_src) == b.m_archive);
    D_FT_CHECK(path.all_paths().size() == b.m_tree.size());
    D_FT_CHECK(path.nodes_at_depth(1).size() == 2);

    std::string posix   = path.build_posix(b.m_archive);
    std::string windows = path.build_windows(b.m_archive);

    D_FT_CHECK(posix.size() == windows.size());
    D_FT_CHECK(posix.find("src/lib/a.tar.gz") != std::string::npos);
    D_FT_CHECK(windows.find("src\\lib\\a.tar.gz") != std::string::npos);

    D_FT_CHECK( (path.extension(b.m_main) == "cpp") ||
                (path.extension(b.m_main) == ".cpp") );
    D_FT_CHECK(path.stem(b.m_main) == "main");
    D_FT_CHECK(path.stem(b.m_archive) == "a.tar");

    return true;
}

/*
tests_file_tree_path_relations
  where nodes stand to one another
  Tests the following:
  - level counts parent links up; depth is its retained spelling; height
    goes down to the deepest leaf
  - ancestors, lca, is_ancestor and is_descendant
  - the relative path climbs with ".." and descends by name
*/
bool
tests_file_tree_path_relations()
{
    DFpBuilt               b;
    DFileTreePath<DFpCore> path(b.m_tree);

    D_FT_CHECK(path.level(b.m_archive) == 3);
    D_FT_CHECK(path.depth(b.m_archive) == path.level(b.m_archive));
    D_FT_CHECK(path.height(b.m_src) == 2);
    D_FT_CHECK(path.height(b.m_archive) == 0);

    D_FT_CHECK(path.ancestors(b.m_archive).size() == 3);
    D_FT_CHECK(path.lca(b.m_archive,
                        b.m_main) == b.m_src);
    D_FT_CHECK(path.lca(b.m_archive,
                        b.m_guide) == b.m_root);
    D_FT_CHECK(path.is_ancestor(b.m_src,
                                b.m_archive));
    D_FT_CHECK(path.is_descendant(b.m_archive,
                                  b.m_src));
    D_FT_CHECK(!path.is_ancestor(b.m_docs,
                                 b.m_archive));

    const std::string rel = path.relative_string(b.m_archive,
                                                 b.m_guide);

    D_FT_CHECK(rel.find("..") != std::string::npos);
    D_FT_CHECK(rel.find("docs") != std::string::npos);
    D_FT_CHECK(rel.find("guide.md") != std::string::npos);

    return true;
}

NS_END  // testing
NS_END  // djinterp
