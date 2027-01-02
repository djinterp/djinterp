/*******************************************************************************
* djinterp [container]                        linked_list_tests_construction.cpp
*
* linked_list.hpp: DLinkedList's seven constructors, its destructor and its
* three assignments, over the dynamic, fixed, XOR-linked and sentinel shapes.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/list/linked_list_tests_construction.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <memory>   // std::allocator
#include <string>   // std::string
#include <utility>  // std::move
#include <vector>   // std::vector
// djinterp
#include "linked_list_tests.hpp"  // D_LL_CHECK, the fixtures
#include <djinterp/cpp/container/list/linked/linked_list.hpp>  // under test


NS_DJINTERP
NS_TESTING

namespace
{

// ll_counted
//   struct: an element that counts how many of its kind are alive, so that
// the destructor's work can be seen.
struct ll_counted
{
    static int s_alive;

    int m_value;

    // ll_counted
    //   method: counts itself among those alive.
    explicit
    ll_counted(
        int _value
    ) noexcept
        : m_value(_value)
    {
        s_alive += 1;
    }

    // ll_counted
    //   method: a copy counts itself among those alive.
    ll_counted(
        const ll_counted& _other
    ) noexcept
        : m_value(_other.m_value)
    {
        s_alive += 1;
    }

    // ~ll_counted
    //   method: counts itself out.
    ~ll_counted()
    {
        s_alive -= 1;
    }
};

int ll_counted::s_alive = 0;

}   // namespace

/*
tests_linked_list_default_and_allocator
  The default and allocator constructors make an empty list.
  Tests the following:
  - a default list is empty, its size 0, its begin its end
  - a list made with an allocator is empty and takes elements
  - a default fixed list is empty, its capacity its pool's
*/
bool
tests_linked_list_default_and_allocator()
{
    DDoublyLinkedList<int> doubly;

    D_LL_CHECK(doubly.empty());
    D_LL_CHECK(doubly.size() == 0u);
    D_LL_CHECK(doubly.begin() == doubly.end());

    std::allocator<int>    alloc;
    DDoublyLinkedList<int> with_alloc(alloc);

    D_LL_CHECK(with_alloc.empty());

    with_alloc.push_back(4);

    D_LL_CHECK(ll_is(with_alloc,
                     { 4 }));

    DSinglyLinkedList<int> singly;

    D_LL_CHECK(singly.empty());
    D_LL_CHECK(singly.begin() == singly.end());

    DFixedDoublyLinkedList<int, 4> fixed;

    D_LL_CHECK(fixed.empty());
    D_LL_CHECK(fixed.capacity() == 4u);

    return true;
}

/*
tests_linked_list_fill_range_and_list
  The fill, range and list constructors hold their elements in order.
  Tests the following:
  - (count, value) makes count copies
  - two integers choose the fill constructor, not the range one
  - (first, last) copies a range, converting its elements
  - an initializer_list gives its elements in order, in every shape
*/
bool
tests_linked_list_fill_range_and_list()
{
    DDoublyLinkedList<int> filled(3u,
                                  7);

    D_LL_CHECK(ll_is(filled,
                     { 7, 7, 7 }));

    DDoublyLinkedList<int> two_ints(2,
                                    5);

    D_LL_CHECK(ll_is(two_ints,
                     { 5, 5 }));

    std::vector<short>     source = { 1, 2, 3 };
    DXorLinkedList<int>    from_xor(source.begin(),
                                    source.end());
    DSinglyLinkedList<int> from_singly(source.begin(),
                                       source.end());

    D_LL_CHECK(ll_is(from_xor,
                     { 1, 2, 3 }));
    D_LL_CHECK(ll_is(from_singly,
                     { 1, 2, 3 }));

    DDoublyLinkedList<int>         listed   = { 4, 5, 6 };
    DFixedSinglyLinkedList<int, 3> fixed    = { 4, 5, 6 };
    DSentinelDoublyLinkedList<int> sentinel = { 4, 5, 6 };

    D_LL_CHECK(ll_is(listed,
                     { 4, 5, 6 }));
    D_LL_CHECK(ll_is(fixed,
                     { 4, 5, 6 }));
    D_LL_CHECK(ll_is(sentinel,
                     { 4, 5, 6 }));

    return true;
}

/*
tests_linked_list_copy_and_move
  A copy is equal and apart; a move takes the elements.
  Tests the following:
  - a copy holds the same elements, and a change to it leaves the source
  - a move holds the source's elements and leaves the source empty
  - the source takes elements again after the move
  - the same over the XOR-linked, sentinel, circular and fixed shapes
*/
bool
tests_linked_list_copy_and_move()
{
    DDoublyLinkedList<int> source = { 1, 2, 3 };
    DDoublyLinkedList<int> copy(source);

    D_LL_CHECK(ll_is(copy,
                     { 1, 2, 3 }));

    copy.front() = 9;

    D_LL_CHECK(source.front() == 1);

    DDoublyLinkedList<int> moved(std::move(source));

    D_LL_CHECK(ll_is(moved,
                     { 1, 2, 3 }));
    D_LL_CHECK(source.empty());

    source.push_back(8);

    D_LL_CHECK(ll_is(source,
                     { 8 }));

    DXorLinkedList<int> xor_source = { 1, 2 };
    DXorLinkedList<int> xor_moved(std::move(xor_source));

    D_LL_CHECK(ll_is(xor_moved,
                     { 1, 2 }));
    D_LL_CHECK(xor_source.empty());

    DSentinelDoublyLinkedList<int> sentinel_source = { 1, 2 };
    DSentinelDoublyLinkedList<int> sentinel_copy(sentinel_source);
    DSentinelDoublyLinkedList<int> sentinel_moved(std::move(sentinel_source));

    D_LL_CHECK(ll_is(sentinel_copy,
                     { 1, 2 }));
    D_LL_CHECK(ll_is(sentinel_moved,
                     { 1, 2 }));
    D_LL_CHECK(ll_reversed(sentinel_moved) == std::vector<int>({ 2, 1 }));
    D_LL_CHECK(sentinel_source.empty());

    DCircularDoublyLinkedList<int> ring_source = { 1, 2, 3 };
    DCircularDoublyLinkedList<int> ring_moved(std::move(ring_source));

    D_LL_CHECK(ll_is(ring_moved,
                     { 1, 2, 3 }));
    D_LL_CHECK(ring_source.empty());

    DFixedDoublyLinkedList<std::string, 4> fixed_source = { "a", "b" };
    DFixedDoublyLinkedList<std::string, 4> fixed_moved(std::move(fixed_source));

    D_LL_CHECK(fixed_moved.size() == 2u);
    D_LL_CHECK(fixed_moved.front() == "a");
    D_LL_CHECK(fixed_source.empty());

    return true;
}

/*
tests_linked_list_destructor_frees
  The destructor destroys every element once.
  Tests the following:
  - a dynamic list's elements, its copy's and its move's, all go
  - a fixed list's elements go
  - an erased element goes at its erasure
*/
bool
tests_linked_list_destructor_frees()
{
    ll_counted::s_alive = 0;

    // the lists end with their scope
    {
        DDoublyLinkedList<ll_counted> list;

        list.push_back(ll_counted(1));
        list.push_back(ll_counted(2));
        list.push_front(ll_counted(0));

        D_LL_CHECK(ll_counted::s_alive == 3);

        DDoublyLinkedList<ll_counted> copy(list);

        D_LL_CHECK(ll_counted::s_alive == 6);

        DDoublyLinkedList<ll_counted> moved(std::move(copy));

        D_LL_CHECK(ll_counted::s_alive == 6);

        moved.pop_front();

        D_LL_CHECK(ll_counted::s_alive == 5);

        DFixedSinglyLinkedList<ll_counted, 4> fixed;

        fixed.push_front(ll_counted(7));

        D_LL_CHECK(ll_counted::s_alive == 6);
    }

    D_LL_CHECK(ll_counted::s_alive == 0);

    return true;
}

/*
tests_linked_list_assignment
  The three assignments replace the elements.
  Tests the following:
  - copy assignment gives the source's elements, and keeps them apart
  - a self-assignment, by copy and by move, keeps the elements
  - move assignment takes the source's elements and leaves it empty
  - initializer_list assignment gives the list's elements
  - the same over the fixed and XOR-linked shapes
*/
bool
tests_linked_list_assignment()
{
    DDoublyLinkedList<int> source = { 1, 2 };
    DDoublyLinkedList<int> target = { 9 };

    target = source;

    D_LL_CHECK(ll_is(target,
                     { 1, 2 }));

    target.push_back(3);

    D_LL_CHECK(ll_is(source,
                     { 1, 2 }));

    DDoublyLinkedList<int>& alias = target;

    target = alias;

    D_LL_CHECK(ll_is(target,
                     { 1, 2, 3 }));

    target = std::move(alias);

    D_LL_CHECK(ll_is(target,
                     { 1, 2, 3 }));

    target = std::move(source);

    D_LL_CHECK(ll_is(target,
                     { 1, 2 }));
    D_LL_CHECK(source.empty());

    target = { 5, 6, 7 };

    D_LL_CHECK(ll_is(target,
                     { 5, 6, 7 }));

    DFixedDoublyLinkedList<int, 3> fixed_source = { 1, 2, 3 };
    DFixedDoublyLinkedList<int, 3> fixed_target = { 4 };

    fixed_target = fixed_source;

    D_LL_CHECK(ll_is(fixed_target,
                     { 1, 2, 3 }));

    fixed_target = { 6 };
    fixed_target = std::move(fixed_source);

    D_LL_CHECK(ll_is(fixed_target,
                     { 1, 2, 3 }));
    D_LL_CHECK(fixed_source.empty());

    DXorLinkedList<int> xor_target = { 1 };

    xor_target = { 3, 4 };

    D_LL_CHECK(ll_is(xor_target,
                     { 3, 4 }));
    D_LL_CHECK(ll_reversed(xor_target) == std::vector<int>({ 4, 3 }));

    return true;
}

NS_END  // testing
NS_END  // djinterp
