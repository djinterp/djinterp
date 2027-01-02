/*******************************************************************************
* djinterp [container]                                file_tree_tests_common.cpp
*
*   file_tree_common.hpp and fs_os.hpp: the core over the null scanner, built
* by hand with add_child, so no file system is touched.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/file/file_tree_tests_common.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp
#include "file_tree_tests.hpp"  // D_FT_CHECK, the declarations
#include <djinterp/cpp/container/tree/file/file_tree_common.hpp>  // under test
#include <djinterp/cpp/container/tree/file/fs_os.hpp>             // under test

// std
#include <cctype>   // std::toupper
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector


NS_DJINTERP
NS_TESTING

namespace
{
    using DFtCore = DFileTreeCore<DNullScanner>;

    // DFtBuilt
    //   fixture: proj/{src/main.cpp (10 bytes), src/util.hpp (4), README (4)}.
    struct DFtBuilt
    {
        DFtCore     m_tree;
        DFileNodeId m_root;
        DFileNodeId m_src;
        DFileNodeId m_main;
        DFileNodeId m_util;
        DFileNodeId m_readme;

        // DFtBuilt
        //   method: a small project's tree, each node's id kept.
        DFtBuilt()
            : m_tree(),
              m_root(m_tree.scan("proj")),
              m_src(m_tree.add_child(m_root,
                                     "src",
                                     file_type_directory)),
              m_main(m_tree.add_child(m_src,
                                      "main.cpp",
                                      file_type_regular,
                                      10)),
              m_util(m_tree.add_child(m_src,
                                      "util.hpp",
                                      file_type_regular,
                                      4)),
              m_readme(m_tree.add_child(m_root,
                                        "README",
                                        file_type_regular,
                                        4))
        {}
    };
}

/*
tests_file_tree_common_values
  the documented values
  Tests the following:
  - DFileType: unknown 0 to other 4
  - a default DFileEntry is all zero, of unknown type
  - null_file_node is the null pointer
  - DOperatingSystem: automatic 0, windows11 8, none 255
*/
bool
tests_file_tree_common_values()
{
    const DFileEntry entry;

    D_FT_CHECK(file_type_unknown == 0);
    D_FT_CHECK(file_type_regular == 1);
    D_FT_CHECK(file_type_directory == 2);
    D_FT_CHECK(file_type_symlink == 3);
    D_FT_CHECK(file_type_other == 4);

    D_FT_CHECK(entry.name_offset == 0);
    D_FT_CHECK(entry.name_length == 0);
    D_FT_CHECK(entry.type == file_type_unknown);
    D_FT_CHECK(entry.size == 0);

    D_FT_CHECK(null_file_node == nullptr);

    D_FT_CHECK(static_cast<int>(DOperatingSystem::automatic) == 0);
    D_FT_CHECK(static_cast<int>(DOperatingSystem::windows11) == 8);
    D_FT_CHECK(static_cast<int>(DOperatingSystem::none) == 255);

    return true;
}

/*
tests_file_tree_common_build_and_address
  a tree built by hand, addressed both ways
  Tests the following:
  - the scan's root, and each add_child, count in size()
  - resolve finds each node by its address, and address(n) resolves to n
  - the root contributes no label; full_path keeps the scanned path
  - level, height, parent, is_ancestor, lca, name_str and the payload
*/
bool
tests_file_tree_common_build_and_address()
{
    DFtBuilt b;
    bool     all_round = true;

    D_FT_CHECK(b.m_root != null_file_node);
    D_FT_CHECK(b.m_tree.size() == 5);
    D_FT_CHECK(!b.m_tree.empty());
    D_FT_CHECK(b.m_tree.root() == b.m_root);
    D_FT_CHECK(b.m_tree.root_path() == "proj");

    D_FT_CHECK(b.m_tree.resolve("src/main.cpp") == b.m_main);
    D_FT_CHECK(b.m_tree.resolve("README") == b.m_readme);
    D_FT_CHECK(b.m_tree.resolve("src/missing") == null_file_node);
    D_FT_CHECK(b.m_tree.address(b.m_main) == "src/main.cpp");
    D_FT_CHECK(b.m_tree.address(b.m_root).empty());
    D_FT_CHECK(b.m_tree.full_path(b.m_main) == "proj/src/main.cpp");

    b.m_tree.visit_depth_first(b.m_root,
                               [&](DFileNodeId _id, std::size_t)
                               {
                                   all_round = ( (all_round) &&
                                                 (b.m_tree.round_trips(_id)) );
                               });
    D_FT_CHECK(all_round);
    D_FT_CHECK(b.m_tree.is_addressable());

    D_FT_CHECK(b.m_tree.level(b.m_main) == 2);
    D_FT_CHECK(b.m_tree.height() == 2);
    D_FT_CHECK(b.m_tree.height(b.m_src) == 1);
    D_FT_CHECK(b.m_tree.parent(b.m_main) == b.m_src);
    D_FT_CHECK(b.m_tree.parent(b.m_root) == null_file_node);
    D_FT_CHECK(b.m_tree.is_ancestor(b.m_root,
                                    b.m_util));
    D_FT_CHECK(!b.m_tree.is_ancestor(b.m_readme,
                                     b.m_util));
    D_FT_CHECK(b.m_tree.lca(b.m_main,
                            b.m_readme) == b.m_root);
    D_FT_CHECK(b.m_tree.lca(b.m_main,
                            b.m_util) == b.m_src);
    D_FT_CHECK(b.m_tree.name_str(b.m_util) == "util.hpp");
    D_FT_CHECK(b.m_tree[b.m_main].data.size == 10);
    D_FT_CHECK(b.m_tree[b.m_src].data.type == file_type_directory);

    b.m_tree.clear();
    D_FT_CHECK(b.m_tree.empty());
    D_FT_CHECK(b.m_tree.size() == 0);

    return true;
}

/*
tests_file_tree_common_separation
  a directory cannot hold two entries of one name
  Tests the following:
  - a second add_child of a name returns the first node, and adds none
  - the same name under another parent is a different node
  - add_child under the null node adds nothing
*/
bool
tests_file_tree_common_separation()
{
    DFtBuilt          b;
    const std::size_t before = b.m_tree.size();

    D_FT_CHECK(b.m_tree.add_child(b.m_src,
                                  "main.cpp",
                                  file_type_regular,
                                  99) ==
               b.m_main);
    D_FT_CHECK(b.m_tree.size() == before);
    D_FT_CHECK(b.m_tree[b.m_main].data.size == 10);

    D_FT_CHECK(b.m_tree.add_child(b.m_root,
                                  "main.cpp",
                                  file_type_regular) !=
               b.m_main);
    D_FT_CHECK(b.m_tree.size() == (before + 1));

    D_FT_CHECK(b.m_tree.add_child(null_file_node,
                                  "x",
                                  file_type_regular) ==
               null_file_node);
    D_FT_CHECK(b.m_tree.size() == (before + 1));

    return true;
}

/*
tests_file_tree_common_filter_and_rename
  filtering keeps the matches' ancestors; renaming must keep siblings apart
  Tests the following:
  - filter on a name keeps the match and the directories leading to it,
    and the match still resolves in the result
  - a filter nothing passes gives an empty tree
  - select and count_if agree
  - rename_preserves_separation is true for upper-casing, false for a
    constant name; rename keeps every path, renamed
*/
bool
tests_file_tree_common_filter_and_rename()
{
    DFtBuilt b;
    auto     is_cpp = [&](DFileNodeId _id)
    {
        const std::string n = b.m_tree.name_str(_id);

        return ( (n.size() > 4) &&
                 (n.compare(n.size() - 4,
                            4,
                            ".cpp") == 0) );
    };
    auto upper = [](const std::string& _name)
    {
        std::string out = _name;

        for (char& c : out)
        {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }

        return out;
    };
    auto constant = [](const std::string&)
    {
        return std::string("same");
    };

    DFtCore kept = b.m_tree.filter(is_cpp);

    D_FT_CHECK(kept.size() == 3);
    D_FT_CHECK(kept.resolve("src/main.cpp") != null_file_node);
    D_FT_CHECK(kept.resolve("README") == null_file_node);

    DFtCore none = b.m_tree.filter([](DFileNodeId)
                                   {
                                       return false;
                                   });

    D_FT_CHECK(none.empty());

    D_FT_CHECK(b.m_tree.select(is_cpp).size() == 1);
    D_FT_CHECK(b.m_tree.count_if(is_cpp) == 1);

    D_FT_CHECK(b.m_tree.rename_preserves_separation(upper));
    D_FT_CHECK(!b.m_tree.rename_preserves_separation(constant));

    DFtCore renamed = b.m_tree.rename(upper);

    D_FT_CHECK(renamed.size() == b.m_tree.size());
    D_FT_CHECK(renamed.resolve("SRC/MAIN.CPP") != null_file_node);

    return true;
}

/*
tests_file_tree_common_transform
  Tests the following:
  - transform gives a tree of the same paths, each entry as the map gave it,
    and leaves the first as it was
  - a filter of entries, which carry no name, keeps the matches' ancestors as a
    filter of nodes does
  - each of them of an empty tree is an empty tree
*/
bool
tests_file_tree_common_transform()
{
    DFtBuilt   b;
    const auto larger = [](const DFileEntry& _entry)
    {
        DFileEntry out = _entry;

        out.size += 1000u;

        return out;
    };
    const auto is_file = [](const DFileEntry& _entry)
    {
        return (_entry.type == file_type_regular);
    };

    const DFtCore larger_tree = b.m_tree.transform(larger);

    D_FT_CHECK(larger_tree.size() == b.m_tree.size());

    const std::vector<DFileNodeId> all =
        b.m_tree.select([](DFileNodeId)
                        {
                            return true;
                        });

    D_FT_CHECK(all.size() == b.m_tree.size());

    for (DFileNodeId id : all)
    {
        const std::string address = b.m_tree.address(id);
        DFileNodeId       same    = larger_tree.resolve(address);

        D_FT_CHECK(same != null_file_node);
        D_FT_CHECK(larger_tree.name_str(same) == b.m_tree.name_str(id));
        D_FT_CHECK(same->data.type == id->data.type);
        D_FT_CHECK(same->data.size == (id->data.size + 1000u));
    }

    const DFtCore files = b.m_tree.filter(is_file);

    D_FT_CHECK(files.resolve("src/main.cpp") != null_file_node);
    D_FT_CHECK(files.size() <= b.m_tree.size());

    const DFtCore none;

    D_FT_CHECK(none.transform(larger).empty());
    D_FT_CHECK(none.filter(is_file).empty());

    return true;
}

/*
tests_file_tree_common_axes
  the core's container axes
  Tests the following:
  - hierarchical by construction
  - ordered, unbounded, unique, dynamic storage and iterable by default
  - no thread safety
*/
bool
tests_file_tree_common_axes()
{
    D_FT_CHECK(DFtCore::axis_structure == DContainerStructure::hierarchical);
    D_FT_CHECK(DFtCore::axis_ordering == DContainerOrdering::ordered);
    D_FT_CHECK(DFtCore::axis_bounds == DContainerBounds::unbounded);
    D_FT_CHECK(DFtCore::axis_multiplicity == DContainerMultiplicity::unique);
    D_FT_CHECK(DFtCore::axis_storage_kind ==
               DContainerStorageKind::dynamic_storage);
    D_FT_CHECK(DFtCore::axis_iterability == DContainerIterability::iterable);
    D_FT_CHECK(DFtCore::axis_thread_safety == DContainerThreadSafety::none);

    return true;
}

NS_END  // testing
NS_END  // djinterp
