/*******************************************************************************
* djinterp [test]                               test_tree_tests_construction.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_tree_tests_construction.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.26
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "test_tree_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_tree_default_construct_is_empty
  Verifies the default constructor yields an empty tree: no nodes, an empty
  kind set, and a null (not-yet-created) conjunctive root.
  Tests the following:
  - DTestTree() default constructor
  - size() / empty() on a fresh tree
  - root() is nullptr before the first add_root
  - kinds() starts empty
*/
bool tests_tree_default_construct_is_empty()
{
    DTestTree<DBasicTest> t;

    return ( (t.size()         == 0)        &&
             (t.empty()        == true)     &&
             (t.root()         == nullptr)  &&
             (t.kinds().size() == 0) );
}

/*
tests_tree_construct_from_kinds
  Verifies the kind-container constructor stores the supplied kinds and that
  they actually govern subsequent rank-checked insertion.
  Tests the following:
  - explicit DTestTree(kind_container_type) (move)
  - kinds() reflects the moved-in records
  - forest is still empty after construction
  - the stored kinds drive append_child (interior parent admits in-rank child)
*/
bool tests_tree_construct_from_kinds()
{
    std::vector<DTestKind> ks;
    ks.push_back(make_interior_kind(10, 5));
    ks.push_back(make_leaf_kind(20, 1));

    DTestTree<DBasicTest> t(std::move(ks));

    const bool stored =
        ( (t.kinds().size() == 2) &&
          (t.empty()        == true) );

    // the kinds must be in force: interior parent (id 10, rank 5) admits a
    // rank-1 child (id 20)
    DTestTree<DBasicTest>::node_type* p = t.add_root(make_test(10, true));
    DTestTree<DBasicTest>::node_type* c =
        t.append_child(p, make_test(20, true));

    const bool in_force =
        ( (p != nullptr) &&
          (c != nullptr) );

    return ( stored &&
             in_force );
}

/*
tests_tree_construct_from_kinds_and_forest
  Verifies the (kinds, forest) constructor adopts a pre-built backing forest
  wholesale.
  Tests the following:
  - DTestTree(kind_container_type, underlying_container_type) (move both)
  - kinds() and the forest are both taken over
  - size() / root() reflect the supplied forest (no extra conjunctive root is
    fabricated for an already-rooted forest)
  - the run surface sees the adopted nodes
*/
bool tests_tree_construct_from_kinds_and_forest()
{
    DNaryTree<DBasicTest> f;
    f.emplace_root(make_status_test(0, DTestStatus::passed));
    f.append_child(f.root(), make_status_test(1, DTestStatus::passed));

    std::vector<DTestKind> ks;
    ks.push_back(make_interior_kind(0, 9));

    DTestTree<DBasicTest> t(std::move(ks), std::move(f));

    return ( (t.kinds().size() == 1)        &&
             (t.size()         == 2)        &&
             (t.root()         != nullptr)  &&
             (t.count_passed() == 2) );
}

/*
tests_tree_type_aliases
  Verifies the public type aliases resolve to the expected types for the
  default backing / kind container.
  Tests the following:
  - value_type, underlying_container_type, kind_container_type, size_type
  - node_type forwards from the backing
*/
bool tests_tree_type_aliases()
{
    using tree = DTestTree<DBasicTest>;

    static_assert(
        std::is_same<tree::value_type, DBasicTest>::value,
        "value_type should be the element type");

    static_assert(
        std::is_same<tree::underlying_container_type,
                     DNaryTree<DBasicTest>>::value,
        "underlying_container_type should default to nary_tree<_Element>");

    static_assert(
        std::is_same<tree::kind_container_type,
                     std::vector<DTestKind>>::value,
        "kind_container_type should default to std::vector<DTestKind>");

    static_assert(
        std::is_same<tree::size_type, std::size_t>::value,
        "size_type should be std::size_t");

    static_assert(
        std::is_same<tree::node_type,
                     DNaryTree<DBasicTest>::node_type>::value,
        "node_type should forward from the backing");

    return true;
}

/*
tests_tree_kinds_accessor
  Verifies both overloads of kinds() refer to the one stored container.
  Tests the following:
  - kinds() (non-const) returns a mutable reference (mutation sticks)
  - kinds() const observes the same container
*/
bool tests_tree_kinds_accessor()
{
    DTestTree<DBasicTest> t;

    // mutate through the non-const accessor
    t.kinds().push_back(make_leaf_kind(7, 2));

    const DTestTree<DBasicTest>& ct = t;

    return ( (t.kinds().size()  == 1) &&
             (ct.kinds().size() == 1) );
}

/*
tests_tree_underlying_accessor
  Verifies both overloads of underlying() expose the backing forest.
  Tests the following:
  - underlying() (non-const) reflects the current node count
  - underlying() const observes the same forest
*/
bool tests_tree_underlying_accessor()
{
    DTestTree<DBasicTest> t;
    t.add_root(make_test(1, true));

    const DTestTree<DBasicTest>& ct = t;

    // one root child plus the implied conjunctive root
    return ( (t.underlying().size()  == 2) &&
             (ct.underlying().size() == 2) );
}

NS_END  // testing
NS_END  // djinterp
