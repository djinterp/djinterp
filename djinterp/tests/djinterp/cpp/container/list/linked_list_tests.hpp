/*******************************************************************************
* djinterp [container]                                     linked_list_tests.hpp
*
* Shared header for the linked_list suite: the D_LL_CHECK macro and its
* routing function, the fixtures every section shares, the declarations of
* every section's tests, and linked_list_spec(). Each section includes
* linked_list.hpp itself.
*
*   The section .cpp files that DEFINE these predicates:
*     linked_list_tests_construction.cpp - constructors, destructor, assignment
*     linked_list_tests_access.cpp       - capacity, ends, elements, iterators
*     linked_list_tests_modifiers.cpp    - push, pop, insert, erase, clear,
*                                          sort
*     linked_list_tests_splice.cpp       - splice and the intrusive entry points
*     linked_list_tests_shapes.cpp       - one scenario over every shape
*     linked_list_tests_model.cpp        - random edits against std::list's
*
*   Every one of DLinkedList's public members, its sort and its merge among
* them, is called by at least one test, over the shapes its options allow.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/list/linked_list_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_CONTAINER_LINKED_LIST_TESTS_
#define DJINTERP_CONTAINER_LINKED_LIST_TESTS_ 1

// std
#include <cstdio>  // std::printf
#include <vector>  // std::vector
// djinterp
#include <djinterp/cpp/djinterp.hpp>  // framework root
#ifdef DTEST_SPEC_MODE
#include <djinterp/modules/test/cpp/test_defaults.hpp>  // DModuleSpec (spec)
#endif  // DTEST_SPEC_MODE


// the name ::djinterp::test exists in both faces for the dt alias below
NS_DJINTERP
NS_TEST

NS_END  // test
NS_END  // djinterp

NS_DJINTERP
NS_TESTING

// dt names DTest's entities (djinterp::test).
namespace dt = ::djinterp::test;

// linked_list_check
//   function: routes one D_LL_CHECK evaluation.  Prints the failing
// expression and its location and hands the condition back.
inline
bool
linked_list_check(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d: %s\n",
                    _file,
                    _line,
                    _expression);
    }

    return _condition;
}

// D_LL_CHECK
//   macro: fail the current test - return false from the enclosing predicate -
// unless the condition holds, printing the expression that failed.  Variadic
// so a condition may contain top-level commas.  Unique letters (LL) so
// co-compiled suites never collide on the macro name.
#define D_LL_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!::djinterp::testing::linked_list_check(                          \
                 (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__))            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (0)

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only

// ll_items
//   function: a list's elements, in order, read through its iterators.
template<typename List>
std::vector<int>
ll_items(
    const List& _list
)
{
    std::vector<int> items;

    // read each element in order
    for (auto it = _list.begin(); it != _list.end(); ++it)
    {
        items.push_back(*it);
    }

    return items;
}

// ll_is
//   function: whether a list holds _expected, in order, and says its size.
template<typename List>
bool
ll_is(
    const List&             _list,
    const std::vector<int>& _expected
)
{
    return ( (ll_items(_list) == _expected) &&
             (_list.size() == _expected.size()) );
}

// ll_reversed
//   function: a list's elements read back to front, through rbegin().
template<typename List>
std::vector<int>
ll_reversed(
    List& _list
)
{
    std::vector<int> items;

    // read each element from the back
    for (auto it = _list.rbegin(); it != _list.rend(); ++it)
    {
        items.push_back(*it);
    }

    return items;
}

#endif  // !DTEST_SPEC_MODE

// ===========================================================================
// Declarations  (grouped by section file)
// ===========================================================================

// construction: linked_list_tests_construction.cpp
bool
tests_linked_list_default_and_allocator();

bool
tests_linked_list_fill_range_and_list();

bool
tests_linked_list_copy_and_move();

bool
tests_linked_list_destructor_frees();

bool
tests_linked_list_assignment();

// access: linked_list_tests_access.cpp
bool
tests_linked_list_capacity();

bool
tests_linked_list_ends();

bool
tests_linked_list_front_and_back();

bool
tests_linked_list_iterators();

bool
tests_linked_list_reverse_iterators();

// modifiers: linked_list_tests_modifiers.cpp
bool
tests_linked_list_push_and_pop();

bool
tests_linked_list_insert();

bool
tests_linked_list_erase();

bool
tests_linked_list_clear();

bool
tests_linked_list_fixed_pool();

bool
tests_linked_list_sort();

// splice: linked_list_tests_splice.cpp
bool
tests_linked_list_splice_list();

bool
tests_linked_list_splice_element();

bool
tests_linked_list_intrusive();

// shapes: linked_list_tests_shapes.cpp
bool
tests_linked_list_shapes_linear();

bool
tests_linked_list_shapes_circular();

bool
tests_linked_list_shapes_sentinel();

bool
tests_linked_list_shapes_restricted();

// model: linked_list_tests_model.cpp
bool
tests_linked_list_model_singly();

bool
tests_linked_list_model_doubly();

bool
tests_linked_list_model_xor();

// ===========================================================================
// The spec  (spec mode only)
// ===========================================================================
#ifdef DTEST_SPEC_MODE

// linked_list_spec
//   function: the authoritative description of this suite, one block per
// section file.
inline
dt::DModuleSpec
linked_list_spec()
{
    return dt::DModuleSpec{
        "linked_list",
        "container/list/linked/linked_list.hpp: DLinkedList's public "
        "members, over the singly-, doubly- and XOR-linked shapes, linear and "
        "circular, with and without sentinels, dynamic, fixed and intrusive.",
        {
            dt::DBlockSpec{
                "construction",
                "The seven constructors, the destructor and the three "
                "assignments.",
                {
                    { "tests_linked_list_default_and_allocator",
                      "The default and allocator constructors make an empty "
                      "list.",
                      &tests_linked_list_default_and_allocator },
                    { "tests_linked_list_fill_range_and_list",
                      "The fill, range and initializer_list constructors "
                      "hold their elements in order; two integers fill.",
                      &tests_linked_list_fill_range_and_list },
                    { "tests_linked_list_copy_and_move",
                      "A copy is equal and apart; a move takes the elements "
                      "and leaves its source empty.",
                      &tests_linked_list_copy_and_move },
                    { "tests_linked_list_destructor_frees",
                      "The destructor destroys every element once.",
                      &tests_linked_list_destructor_frees },
                    { "tests_linked_list_assignment",
                      "Copy, move and initializer_list assignment replace the "
                      "elements; a self-assignment keeps them.",
                      &tests_linked_list_assignment },
                }
            },
            dt::DBlockSpec{
                "access",
                "size, empty, max_size, capacity, head, tail, front, back "
                "and the eight iterators.",
                {
                    { "tests_linked_list_capacity",
                      "size and empty follow the elements; max_size and "
                      "capacity as the storage says.",
                      &tests_linked_list_capacity },
                    { "tests_linked_list_ends",
                      "head and tail are the first and the last node, and "
                      "nullptr when empty.",
                      &tests_linked_list_ends },
                    { "tests_linked_list_front_and_back",
                      "front and back read and write the first and the last "
                      "element.",
                      &tests_linked_list_front_and_back },
                    { "tests_linked_list_iterators",
                      "begin, end, cbegin and cend walk the elements; --end() "
                      "reaches the last; an iterator converts to a "
                      "const_iterator.",
                      &tests_linked_list_iterators },
                    { "tests_linked_list_reverse_iterators",
                      "rbegin and rend, and reversed(), walk the elements "
                      "back to front, in doubly- and XOR-linked lists.",
                      &tests_linked_list_reverse_iterators },
                }
            },
            dt::DBlockSpec{
                "modifiers",
                "push_front, push_back, pop_front, pop_back, insert, erase, "
                "clear and sort.",
                {
                    { "tests_linked_list_push_and_pop",
                      "The four push and the two pop forms add and take at "
                      "either end.",
                      &tests_linked_list_push_and_pop },
                    { "tests_linked_list_insert",
                      "insert, copying or moving, places before its position "
                      "and returns the new element's.",
                      &tests_linked_list_insert },
                    { "tests_linked_list_erase",
                      "erase of one element and of a range return the place "
                      "after.",
                      &tests_linked_list_erase },
                    { "tests_linked_list_clear",
                      "clear empties the list, which takes elements again.",
                      &tests_linked_list_clear },
                    { "tests_linked_list_fixed_pool",
                      "A fixed list gives back a slot on erase and refuses an "
                      "element past its capacity.",
                      &tests_linked_list_fixed_pool },
                    { "tests_linked_list_sort",
                      "sort and sort(cmp) order the elements stably, each "
                      "iterator keeping its element, over every shape.",
                      &tests_linked_list_sort },
                }
            },
            dt::DBlockSpec{
                "splice",
                "Both splice forms and the three intrusive entry points.",
                {
                    { "tests_linked_list_splice_list",
                      "splice of a whole list moves its elements before the "
                      "position and leaves it empty.",
                      &tests_linked_list_splice_list },
                    { "tests_linked_list_splice_element",
                      "splice of one element moves it, between lists and "
                      "within one.",
                      &tests_linked_list_splice_element },
                    { "tests_linked_list_intrusive",
                      "push_front_node, push_back_node and erase_node link "
                      "and unlink nodes their user owns.",
                      &tests_linked_list_intrusive },
                }
            },
            dt::DBlockSpec{
                "shapes",
                "One scenario over every shape the named aliases give.",
                {
                    { "tests_linked_list_shapes_linear",
                      "The linear singly-, doubly- and XOR-linked lists.",
                      &tests_linked_list_shapes_linear },
                    { "tests_linked_list_shapes_circular",
                      "The circular lists, whose iterators end at the first "
                      "node.",
                      &tests_linked_list_shapes_circular },
                    { "tests_linked_list_shapes_sentinel",
                      "The sentinel lists, whose end is the tail sentinel.",
                      &tests_linked_list_shapes_sentinel },
                    { "tests_linked_list_shapes_restricted",
                      "The non-iterable and the immutable lists, and the "
                      "members their options leave out.",
                      &tests_linked_list_shapes_restricted },
                }
            },
            dt::DBlockSpec{
                "model",
                "Random edits against std::list's, over every shape.",
                {
                    { "tests_linked_list_model_singly",
                      "The singly-linked lists hold what std::list does "
                      "after each edit.",
                      &tests_linked_list_model_singly },
                    { "tests_linked_list_model_doubly",
                      "The doubly-linked lists do, walked either way.",
                      &tests_linked_list_model_doubly },
                    { "tests_linked_list_model_xor",
                      "The XOR-linked lists do, walked either way.",
                      &tests_linked_list_model_xor },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_LINKED_LIST_TESTS_
