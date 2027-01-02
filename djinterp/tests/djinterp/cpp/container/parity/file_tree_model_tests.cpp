/*******************************************************************************
* djinterp [container]                                 file_tree_model_tests.cpp
*
*   C's file tree against a small model of one. The model is nodes that own
* their children; the same random calls put files, directories and links into
* both, take them out and move them, and after every one the two are walked and
* compared. Paths are written the ways a user writes them, with separators
* doubled, or at their start or end.
*   Then a directory is made on the disk and scanned, and the tree is held to
* what std::filesystem finds there.
*   In DTest's C face, built at C++17 and C++23.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/container/parity/file_tree_model_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <algorithm>     // std::sort
#include <cstddef>       // std::size_t
#include <cstdio>        // std::printf, std::fread, std::rewind
#include <filesystem>    // std::filesystem
#include <fstream>       // std::ofstream
#include <ios>           // std::ios
#include <memory>        // std::unique_ptr
#include <random>        // std::mt19937, std::random_device
#include <string>        // std::string
#include <system_error>  // std::error_code
#include <utility>       // std::move
#include <vector>        // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/container/tree/file/file_tree.h"  // dj_file_tree
#include "../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_file_temp_stream
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_TESTING

namespace
{
    constexpr int OK = D_CONTAINER_STATUS_OK;
    constexpr int NO = D_CONTAINER_STATUS_NO;

    // DNode
    //   struct: the model: a node, and the nodes in it in the order they came.
    struct DNode
    {
        using children_type = std::vector<std::unique_ptr<DNode> >;

        std::string   name;
        int           type;
        std::string   target;
        children_type children;

        // child
        //   the place of the child so called, or how many there are
        std::size_t child(
            const std::string& _name
        ) const
        {
            std::size_t i = 0;

            while ( (i < children.size()) &&
                    (children[i]->name != _name) )
            {
                ++i;
            }

            return i;
        }

        // copy
        //   method: the node and all that is below it, again.
        std::unique_ptr<DNode> copy() const
        {
            std::unique_ptr<DNode> out(new DNode{ name, type, target, {} });

            for (const auto& each : children)
            {
                out->children.push_back(each->copy());
            }

            return out;
        }

        // size
        //   method: the nodes from this one down.
        std::size_t size() const
        {
            std::size_t total = 1;

            for (const auto& each : children)
            {
                total += each->size();
            }

            return total;
        }
    };

    using parts = std::vector<std::string>;

    // find
    //   function: the node a path leads to, or nothing.
    DNode*
    find(
        DNode&       _root,
        const parts& _path,
        std::size_t  _count
    )
    {
        DNode* at = &_root;

        for (std::size_t i = 0; i < _count; ++i)
        {
            const std::size_t next = at->child(_path[i]);

            if (next == at->children.size())
            {
                return D_NULLPTR;
            }

            at = at->children[next].get();
        }

        return at;
    }

    // random_path
    //   function: a few of a few names.
    parts
    random_path(
        std::mt19937& _random,
        std::size_t   _least
    )
    {
        static const char* const NAMES[] = { "a", "b", "c", "a.txt" };

        parts out;

        for (std::size_t left = _least + (_random() % (5u - _least));
             left > 0u;
             --left)
        {
            out.push_back(NAMES[_random() % 4u]);
        }

        return out;
    }

    // written
    //   function: a path as a user may write it: a separator at either end
    // names nothing, nor do two together.
    std::string
    written(
        const parts&  _path,
        char          _separator,
        std::mt19937& _random
    )
    {
        const auto extra = [&_random, _separator]()
        {
            return std::string(((_random() % 6u) == 0u) ? 1u : 0u,
                               _separator);
        };
        std::string out = extra();

        for (std::size_t i = 0; i < _path.size(); ++i)
        {
            out += ((i == 0u) ? std::string() : (_separator + extra()));
            out += _path[i];
        }

        return out + ((_path.empty()) ? std::string() : extra());
    }

    // walked
    //   struct: what a walk of either tree saw: each node's depth, name and
    // kind.
    using walked = std::vector<std::string>;

    // described
    //   function: a node on one line: its depth, name, type and target.
    std::string
    described(
        std::size_t        _depth,
        const std::string& _name,
        int                _type,
        const std::string& _target
    )
    {
        return std::to_string(_depth) + " " + _name + " " +
               std::to_string(_type) + " " + _target;
    }

    // visit
    //   function: appends the line of the node it is shown.
    void
    visit(
        struct dj_file_tree_node* _node,
        std::size_t               _depth,
        void*                     _context
    )
    {
        static_cast<walked*>(_context)->push_back(described(
            _depth,
            d_string_cstr(_node->name),
            static_cast<int>(_node->type),
            (_node->link_target) ? d_string_cstr(_node->link_target) : ""));

        return;
    }

    // walk
    //   function: the model's walk: parents before their children, or after.
    void
    walk(
        const DNode& _node,
        std::size_t  _depth,
        bool         _before,
        walked&      _out
    )
    {
        const std::string mine = described(_depth,
                                           _node.name,
                                           _node.type,
                                           _node.target);

        if (_before)
        {
            _out.push_back(mine);
        }

        for (const auto& each : _node.children)
        {
            walk(*each,
                 _depth + 1u,
                 _before,
                 _out);
        }

        if (!_before)
        {
            _out.push_back(mine);
        }

        return;
    }

    // levels
    //   function: the model's walk level by level.
    walked
    levels(
        const DNode& _root
    )
    {
        walked                    out;
        std::vector<const DNode*> level(1u,
                                        &_root);

        for (std::size_t depth = 0; !level.empty(); ++depth)
        {
            std::vector<const DNode*> next;

            for (const DNode* node : level)
            {
                out.push_back(described(depth,
                                        node->name,
                                        node->type,
                                        node->target));

                for (const auto& each : node->children)
                {
                    next.push_back(each.get());
                }
            }

            level = next;
        }

        return out;
    }

    // drawn
    //   function: the model as d_file_tree_print writes one.
    std::string
    drawn(
        const DNode& _node,
        std::size_t  _depth
    )
    {
        std::string out(_depth * 2u,
                        ' ');

        out += _node.name;
        out += (_node.type == D_FILE_NODE_TYPE_DIR) ? "/" : "";
        out += (_node.type == D_FILE_NODE_TYPE_SYMLINK)
                   ? (" -> " + _node.target)
                   : std::string();
        out += "\n";

        for (const auto& each : _node.children)
        {
            out += drawn(*each,
                         _depth + 1u);
        }

        return out;
    }

    // same_paths
    //   function: whether each node of C's says it is where the model has it.
    bool
    same_paths(
        const struct dj_file_tree* _c,
        const DNode&               _node,
        const std::string&         _path,
        std::size_t                _depth
    )
    {
        struct dj_file_tree_node* at     = D_NULLPTR;
        struct dj_file_tree_node* parent = D_NULLPTR;
        struct dj_string*         path   = D_NULLPTR;
        const struct dj_string*   name   = D_NULLPTR;
        const bool                dir    = (_node.type ==
                                            D_FILE_NODE_TYPE_DIR);

        bool ok = ( (d_container_code(d_file_tree_get_node(_c,
                                                           _path.c_str(),
                                                           &at)) == OK)     &&
                    (d_file_tree_depth(at) == _depth)                       &&
                    (d_container_code(d_file_tree_node_path(_c,
                                                            at,
                                                            &path)) == OK)  &&
                    (_path == d_string_cstr(path))                          &&
                    (d_container_code(d_file_tree_node_name(at,
                                                            &name)) == OK)  &&
                    (_node.name == d_string_cstr(name))                     &&
                    (d_container_code(
                         d_file_tree_contains(_c,
                                              _path.c_str())) == OK)        &&
                    (d_container_code(d_file_tree_is_dir(_c,
                                                         _path.c_str())) ==
                     (dir ? OK : NO))                                       &&
                    (d_container_code(d_file_tree_is_file(_c,
                                                          _path.c_str())) ==
                     ((_node.type == D_FILE_NODE_TYPE_FILE) ? OK : NO))     &&
                    (d_file_tree_child_count(_c,
                                             _path.c_str()) ==
                     _node.children.size()) );

        d_string_free(path);

        for (std::size_t i = 0;
             ( (ok) &&
               (i < _node.children.size()) );
             ++i)
        {
            const DNode&              child   = *_node.children[i];
            struct dj_file_tree_node* by_name = D_NULLPTR;
            struct dj_file_tree_node* by_rank = D_NULLPTR;

            ok = ( (d_container_code(
                        d_file_tree_get_child_by_name(at,
                                                      child.name.c_str(),
                                                      &by_name)) == OK)       &&
                   (d_container_code(d_file_tree_get_child(at,
                                                           i,
                                                           &by_rank)) == OK)  &&
                   (by_name == by_rank)                                       &&
                   (d_container_code(d_file_tree_get_parent(by_name,
                                                            &parent)) == OK)  &&
                   (parent == at)                                             &&
                   (same_paths(_c,
                               child,
                               (_path.empty())
                               ? child.name
                               : (_path + _c->separator + child.name),
                               _depth + 1u)) );
        }

        return ok;
    }

    // same_tree
    //   function: whether the two trees are one, however they are walked.
    bool
    same_tree(
        const struct dj_file_tree* _c,
        const DNode&               _model
    )
    {
        walked before[2];
        walked after[2];
        walked across;

        d_file_tree_traverse_preorder(_c,
                                      visit,
                                      &before[0]);
        d_file_tree_traverse_postorder(_c,
                                       visit,
                                       &after[0]);
        d_file_tree_traverse_breadth_first(_c,
                                           visit,
                                           &across);
        walk(_model,
             0u,
             true,
             before[1]);
        walk(_model,
             0u,
             false,
             after[1]);

        return ( (before[0] == before[1])                 &&
                 (after[0] == after[1])                   &&
                 (across == levels(_model))               &&
                 (d_file_tree_size(_c) == _model.size())  &&
                 (d_container_code(d_file_tree_is_empty(_c)) ==
                  ((_model.children.empty()) ? OK : NO))  &&
                 (same_paths(_c,
                             _model,
                             "",
                             0u)) );
    }

    // add
    //   function: puts a node into the model where a path says; whether there
    // was a directory to put it in, and nothing of its name there.
    bool
    add(
        DNode&             _root,
        const parts&       _path,
        int                _type,
        const std::string& _target
    )
    {
        if (_path.empty())
        {
            return false;
        }

        DNode* const parent = find(_root,
                                   _path,
                                   _path.size() - 1u);

        if ( (!parent)                               ||
             (parent->type != D_FILE_NODE_TYPE_DIR)  ||
             (parent->child(_path.back()) != parent->children.size()) )
        {
            return false;
        }

        parent->children.emplace_back(
            new DNode{ _path.back(), _type, _target, {} });

        return true;
    }

    // script
    //   function: one random script on both trees; whether they agreed
    // throughout.
    bool
    script(
        unsigned _seed
    )
    {
        const char           separator = ((_seed % 2u) == 0u) ? '/' : '\\';
        std::mt19937         random(_seed);
        struct dj_file_tree* c         = D_NULLPTR;
        DNode                model     = { "root", D_FILE_NODE_TYPE_DIR, "",
                                           {} };
        bool                 ok        = true;

        if (d_container_code(d_file_tree_new_with_separator("root",
                                                            separator,
                                                            &c)) != OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 120u) );
             ++step)
        {
            const parts       path  = random_path(random,
                                                  0u);
            const parts       other = random_path(random,
                                                  0u);
            const std::string text  = written(path,
                                              separator,
                                              random);
            const std::string there = written(other,
                                              separator,
                                              random);
            const char*       call  = "";
            int               a     = 0;
            bool              b     = true;

            switch (random() % 14u)
            {
                case 0: case 1: case 2:
                    call = "add_file";
                    a    = d_file_tree_add_file(c,
                                                text.c_str());
                    b    = add(model,
                               path,
                               D_FILE_NODE_TYPE_FILE,
                               "");
                    break;
                case 3: case 4: case 5:
                    call = "add_dir";
                    a    = d_file_tree_add_dir(c,
                                               text.c_str());
                    b    = add(model,
                               path,
                               D_FILE_NODE_TYPE_DIR,
                               "");
                    break;
                case 6:
                    call = "add_symlink";
                    a    = d_file_tree_add_symlink(c,
                                                   text.c_str(),
                                                   "a/b");
                    b    = add(model,
                               path,
                               D_FILE_NODE_TYPE_SYMLINK,
                               "a/b");
                    break;
                case 7: case 8:
                {
                    // each part of the way that isn't there, until a file is in
                    // it
                    parts made;

                    call = "mkdir_p";
                    a    = d_file_tree_mkdir_p(c,
                                               text.c_str());

                    for (const std::string& part : path)
                    {
                        made.push_back(part);

                        const DNode* const at = find(model,
                                                     made,
                                                     made.size());

                        b = ( (b) &&
                              ( (at) ? (at->type == D_FILE_NODE_TYPE_DIR)
                                     : add(model,
                                           made,
                                           D_FILE_NODE_TYPE_DIR,
                                           "") ) );
                    }
                    break;
                }
                case 9:
                {
                    DNode* const node = find(model,
                                             path,
                                             path.size());

                    call = "remove";
                    a    = d_file_tree_remove(c,
                                              text.c_str());
                    b    = ( (node) &&
                             (!path.empty()) );

                    if (b)
                    {
                        DNode* const parent = find(model,
                                                   path,
                                                   path.size() - 1u);

                        parent->children.erase(parent->children.begin() +
                                               static_cast<std::ptrdiff_t>(
                                                   parent->child(path.back())));
                    }

                    break;
                }
                case 10: case 11: case 12:
                {
                    DNode* const node   = find(model,
                                               path,
                                               path.size());
                    DNode* const parent = (other.empty())
                        ? D_NULLPTR
                        : find(model,
                               other,
                               other.size() - 1u);

                    // not into itself or below: its path begins the other's
                    const bool   below  = ( (other.size() > path.size()) &&
                                            (std::equal(path.begin(),
                                                        path.end(),
                                                        other.begin())) );

                    call = "move";
                    a    = d_file_tree_move(c,
                                            text.c_str(),
                                            there.c_str());
                    b    = ( (node)                                  &&
                             (!path.empty())                         &&
                             (parent)                                &&
                             (parent->type == D_FILE_NODE_TYPE_DIR)  &&
                             (!below)                                &&
                             (parent->child(other.back()) ==
                              parent->children.size()) );

                    if (b)
                    {
                        DNode* const      from = find(model,
                                                      path,
                                                      path.size() - 1u);
                        const std::size_t at   = from->child(path.back());
                        std::unique_ptr<DNode> moved =
                            std::move(from->children[at]);

                        from->children.erase(from->children.begin() +
                                             static_cast<std::ptrdiff_t>(at));
                        moved->name = other.back();
                        parent->children.push_back(std::move(moved));
                    }

                    break;
                }
                default:
                {
                    // a copy in its place; or now and then nothing in it
                    struct dj_file_tree* copy = D_NULLPTR;

                    if ((random() % 6u) == 0u)
                    {
                        call = "clear";
                        d_file_tree_clear(c);
                        model.children.clear();
                        break;
                    }

                    call = "new_copy";
                    a    = (d_container_code(
                                d_file_tree_new_copy(c,
                                                     &copy)) == OK) ? 0 : -1;
                    d_file_tree_free(c);
                    c = copy;
                    break;
                }
            }

            ok = ( ((a == 0) == b) &&
                   (same_tree(c,
                              model)) );

            if (!ok)
            {
                std::printf("  seed %u, step %u: %s of '%s' and '%s' gave %d, "
                            "not %d\n",
                            _seed,
                            step,
                            call,
                            text.c_str(),
                            there.c_str(),
                            a,
                            (b) ? 0 : -1);
            }
        }

        // the same in writing
        if (ok)
        {
            std::FILE* const file = d_file_temp_stream();
            std::string      text(drawn(model,
                                        0u).size() + 16u,
                                  '\0');

            if (file)
            {
                d_file_tree_print(c,
                                  file);
                std::rewind(file);
                text.resize(std::fread(&text[0],
                                       1u,
                                       text.size(),
                                       file));
                std::fclose(file);
                ok = (text == drawn(model,
                                    0u));
            }
        }

        d_file_tree_free(c);

        return ok;
    }

    // by_name
    //   function: puts every directory's children in the order of their names,
    // since a disk gives them in any.
    void
    by_name(
        struct dj_file_tree_node* _node
    )
    {
        std::sort(_node->children,
                  _node->children + _node->count,
                  [](const struct dj_file_tree_node* _a,
                     const struct dj_file_tree_node* _b)
                  {
                      return (std::string(d_string_cstr(_a->name)) <
                              d_string_cstr(_b->name));
                  });

        for (std::size_t i = 0; i < _node->count; ++i)
        {
            if (_node->children[i]->type == D_FILE_NODE_TYPE_DIR)
            {
                by_name(_node->children[i]);
            }
        }

        return;
    }

    // on_disk
    //   function: the model of a directory, as std::filesystem finds it.
    std::unique_ptr<DNode>
    on_disk(
        const std::filesystem::path& _path,
        bool                         _recursive,
        std::size_t                  _depth
    )
    {
        namespace fs = std::filesystem;

        std::unique_ptr<DNode> out(new DNode{ _path.filename().string(),
                                              D_FILE_NODE_TYPE_FILE, "", {} });

        if (fs::is_symlink(_path))
        {
            out->type   = D_FILE_NODE_TYPE_SYMLINK;
            out->target = fs::read_symlink(_path).string();
        }
        else if (fs::is_directory(_path))
        {
            out->type = D_FILE_NODE_TYPE_DIR;

            if ( (_recursive) ||
                 (_depth == 0u) )
            {
                for (const auto& entry : fs::directory_iterator(_path))
                {
                    out->children.push_back(on_disk(entry.path(),
                                                    _recursive,
                                                    _depth + 1u));
                }
            }
        }

        std::sort(out->children.begin(),
                  out->children.end(),
                  [](const std::unique_ptr<DNode>& _a,
                     const std::unique_ptr<DNode>& _b)
                  {
                      return (_a->name < _b->name);
                  });

        return out;
    }
}

/*
tests_file_tree_model_script
  Runs C's file tree and the model through 300 random scripts.
  Tests the following:
  - every call taken or refused as the model says: a parent that isn't there or
    is a file, a name that is taken, a directory moved into itself
  - the same nodes in the same order, walked three ways
  - each node found by its path, by its name and by its rank, and saying where
    it is
*/
static
bool
tests_file_tree_model_script()
{
    for (unsigned seed = 1; seed <= 300u; ++seed)
    {
        D_TEST_REQUIRE(script(seed));
    }

    return true;
}

/*
tests_file_tree_model_nothing
  Calls on a tree, a node or a path that isn't there.
  Tests the following:
  - each refused, or answered with nothing
*/
static
bool
tests_file_tree_model_nothing()
{
    constexpr int                   NONE = D_CONTAINER_STATUS_NULL_ARGUMENT;
    struct dj_file_tree* const      no   = D_NULLPTR;
    struct dj_file_tree*            tree = D_NULLPTR;
    struct dj_file_tree_node*       node = D_NULLPTR;
    struct dj_string*               path = D_NULLPTR;
    const struct dj_string*         name = D_NULLPTR;
    walked                          seen;

    D_TEST_REQUIRE(d_container_code(d_file_tree_new(D_NULLPTR,
                                                    &tree)) != OK);
    D_TEST_REQUIRE(tree == D_NULLPTR);
    D_TEST_REQUIRE(d_container_code(d_file_tree_new("root",
                                                    D_NULLPTR)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_new_copy(no,
                                                         &tree)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_new_from_path(D_NULLPTR,
                                                              true,
                                                              &tree)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_node_new_file(D_NULLPTR,
                                                              &node)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_node_new_dir(D_NULLPTR,
                                                             &node)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_node_new_symlink("a",
                                                                 D_NULLPTR,
                                                                 &node)) ==
                   NONE);
    D_TEST_REQUIRE(node == D_NULLPTR);
    D_TEST_REQUIRE(d_container_code(d_file_tree_get_root(no,
                                                         &node)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_get_node(no,
                                                         "a",
                                                         &node)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_get_parent(D_NULLPTR,
                                                           &node)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_get_child(D_NULLPTR,
                                                          0u,
                                                          &node)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_get_child_by_name(D_NULLPTR,
                                                                  "a",
                                                                  &node)) ==
                   NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_node_path(no,
                                                          D_NULLPTR,
                                                          &path)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_node_name(D_NULLPTR,
                                                          &name)) == NONE);
    D_TEST_REQUIRE(d_file_tree_add_file(no,
                                        "a") == -1);
    D_TEST_REQUIRE(d_file_tree_add_dir(no,
                                       "a") == -1);
    D_TEST_REQUIRE(d_file_tree_add_symlink(no,
                                           "a",
                                           "b") == -1);
    D_TEST_REQUIRE(d_file_tree_mkdir_p(no,
                                       "a") == -1);
    D_TEST_REQUIRE(d_file_tree_remove(no,
                                      "a") == -1);
    D_TEST_REQUIRE(d_file_tree_move(no,
                                    "a",
                                    "b") == -1);
    D_TEST_REQUIRE(d_file_tree_size(no) == 0u);
    D_TEST_REQUIRE(d_file_tree_child_count(no,
                                           "a") == 0u);
    D_TEST_REQUIRE(d_file_tree_depth(D_NULLPTR) == 0u);
    D_TEST_REQUIRE(d_container_code(d_file_tree_is_empty(no)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_file_tree_contains(no,
                                                         "a")) == NONE);

    d_file_tree_traverse_preorder(no,
                                  visit,
                                  &seen);
    d_file_tree_traverse_postorder(no,
                                   visit,
                                   &seen);
    d_file_tree_traverse_breadth_first(no,
                                       visit,
                                       &seen);
    d_file_tree_clear(no);
    d_file_tree_print(no,
                      stdout);
    d_file_tree_free(no);
    d_file_tree_node_free(D_NULLPTR);
    D_TEST_REQUIRE(seen.empty());

    // a node made by itself, and past the children there are
    D_TEST_REQUIRE(
        d_container_code(d_file_tree_node_new_dir_with_capacity("d",
                                                                0u,
                                                                &node)) ==
        OK);

    struct dj_file_tree_node* child = D_NULLPTR;

    D_TEST_REQUIRE(d_container_code(d_file_tree_get_child(node,
                                                          0u,
                                                          &child)) ==
                   D_CONTAINER_STATUS_INDEX_RANGE);
    D_TEST_REQUIRE(child == D_NULLPTR);
    d_file_tree_node_free(node);
    D_TEST_REQUIRE(d_container_code(d_file_tree_node_new_symlink("l",
                                                                 "there",
                                                                 &node)) == OK);
    D_TEST_REQUIRE(node->type == D_FILE_NODE_TYPE_SYMLINK);
    d_file_tree_node_free(node);

    return true;
}

/*
tests_file_tree_model_disk
  Makes a directory of files, directories and a link on the disk and scans it.
  Tests the following:
  - the tree std::filesystem finds, with what is in its directories and without
  - each file's size
  - what isn't a directory refused
*/
static
bool
tests_file_tree_model_disk()
{
    namespace fs = std::filesystem;

    std::random_device entropy;
    const fs::path     root = fs::temp_directory_path() /
                              ("dj_file_tree_" + std::to_string(entropy()));

    fs::create_directories(root / "src" / "core" / "deep");
    fs::create_directories(root / "empty");

    for (const char* file : { "readme", "src/main.c", "src/core/a.c",
                              "src/core/b.c", "src/core/deep/x" })
    {
        std::ofstream out(root / file,
                          std::ios::binary);

        out << std::string(std::string(file).size() * 3u,
                           'x');
    }

    // where links can be made: Windows lets few users
    std::error_code error;

    fs::create_symlink("readme",
                       root / "link",
                       error);

    for (const bool recursive : { true, false })
    {
        struct dj_file_tree*      tree = D_NULLPTR;
        struct dj_file_tree_node* node = D_NULLPTR;

        D_TEST_REQUIRE(
            d_container_code(d_file_tree_new_from_path(root.string().c_str(),
                                                       recursive,
                                                       &tree)) == OK);
        by_name(tree->root);
        D_TEST_REQUIRE(same_tree(tree,
                                 *on_disk(root,
                                          recursive,
                                          0u)));
        D_TEST_REQUIRE(d_container_code(d_file_tree_get_node(tree,
                                                             "readme",
                                                             &node)) == OK);
        D_TEST_REQUIRE(node->file_size == re_std::uint64_t{ 18u });
        d_file_tree_free(tree);
    }

    struct dj_file_tree* tree = D_NULLPTR;

    D_TEST_REQUIRE(d_container_code(
        d_file_tree_new_from_path((root / "readme").string().c_str(),
                                  true,
                                  &tree)) ==
                   D_CONTAINER_STATUS_INVALID_ARGUMENT);
    D_TEST_REQUIRE(d_container_code(
        d_file_tree_new_from_path((root / "nowhere").string().c_str(),
                                  true,
                                  &tree)) ==
                   D_CONTAINER_STATUS_INVALID_ARGUMENT);
    D_TEST_REQUIRE(tree == D_NULLPTR);

    fs::remove_all(root);

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  Runs the suite's cases over the command line's options; its status is the
harness's.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_file_tree_model_script,
                    "random scripts of files, directories and links"),
        D_TEST_CASE(tests_file_tree_model_nothing,
                    "calls on what isn't there"),
        D_TEST_CASE(tests_file_tree_model_disk,
                    "a directory on the disk")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "file tree",
          "a dj_file_tree and a model of one, step by step",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "file tree",
        "C's file tree against a model of one",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "file tree model",
                              modules,
                              1);
}
