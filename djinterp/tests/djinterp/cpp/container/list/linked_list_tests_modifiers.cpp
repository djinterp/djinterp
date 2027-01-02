/*******************************************************************************
* djinterp [container]                           linked_list_tests_modifiers.cpp
*
* linked_list.hpp: DLinkedList's push, pop, insert, erase, clear and sort,
* and a fixed list's pool.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/list/linked_list_tests_modifiers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <functional>  // std::greater
#include <stdexcept>   // std::length_error
#include <string>      // std::string
#include <utility>     // std::move, std::pair
#include <vector>      // std::vector
// djinterp
#include "linked_list_tests.hpp"  // D_LL_CHECK, the fixtures
#include <djinterp/cpp/container/list/linked/linked_list.hpp>  // under test


NS_DJINTERP
NS_TESTING

/*
tests_linked_list_push_and_pop
  The push and pop forms add and take at either end.
  Tests the following:
  - push_front and push_back, copying and moving, in order
  - pop_front and pop_back take the first and the last
  - a singly-linked list with a tail pushes at both ends
  - an XOR-linked list pops at both ends
*/
bool
tests_linked_list_push_and_pop()
{
    DDoublyLinkedList<std::string> list;
    const std::string              middle = "b";
    std::string                    first  = "a";
    std::string                    last   = "c";

    list.push_back(middle);
    list.push_front(std::move(first));
    list.push_back(std::move(last));
    list.push_front(std::string("z"));

    D_LL_CHECK(list.size() == 4u);
    D_LL_CHECK(list.front() == "z");
    D_LL_CHECK(list.back() == "c");

    list.pop_front();
    list.pop_back();

    D_LL_CHECK(list.size() == 2u);
    D_LL_CHECK(list.front() == "a");
    D_LL_CHECK(list.back() == "b");

    DSinglyLinkedListWithTail<int> singly;

    singly.push_back(2);
    singly.push_front(1);
    singly.push_back(3);

    D_LL_CHECK(ll_is(singly,
                     { 1, 2, 3 }));

    singly.pop_front();

    D_LL_CHECK(ll_is(singly,
                     { 2, 3 }));

    DXorLinkedList<int> xor_list = { 1, 2, 3 };

    xor_list.pop_back();
    xor_list.pop_front();

    D_LL_CHECK(ll_is(xor_list,
                     { 2 }));

    xor_list.pop_back();

    D_LL_CHECK(xor_list.empty());

    return true;
}

/*
tests_linked_list_insert
  insert places before its position and returns the new element's.
  Tests the following:
  - at begin(), in the middle and at end(), copying and moving
  - the returned iterator stands at the new element and walks on
  - a singly-linked list finds the node before in the middle
  - an XOR-linked list inserts with the iterator's node behind
*/
bool
tests_linked_list_insert()
{
    DDoublyLinkedList<int> list = { 2, 4 };

    auto at = list.insert(list.cbegin(),
                          1);

    D_LL_CHECK(*at == 1);

    at = list.insert(list.cend(),
                     5);

    D_LL_CHECK(*at == 5);

    auto middle = list.cbegin();

    ++middle;
    ++middle;

    const int three = 3;

    at = list.insert(middle,
                     three);

    D_LL_CHECK(*at == 3);
    D_LL_CHECK(*(++at) == 4);
    D_LL_CHECK(ll_is(list,
                     { 1, 2, 3, 4, 5 }));

    DSinglyLinkedList<std::string> singly = { "a", "c" };

    auto second = singly.cbegin();

    ++second;

    auto placed = singly.insert(second,
                                std::string("b"));

    D_LL_CHECK(*placed == "b");
    D_LL_CHECK(*(++placed) == "c");

    singly.insert(singly.cend(),
                  std::string("d"));

    std::string joined;

    // join the elements
    for (const std::string& part : singly)
    {
        joined += part;
    }

    D_LL_CHECK(joined == "abcd");

    DXorLinkedList<int> xor_list = { 1, 4 };

    auto xor_at = xor_list.cbegin();

    ++xor_at;

    auto xor_placed = xor_list.insert(xor_at,
                                      3);

    xor_list.insert(xor_placed,
                    2);

    D_LL_CHECK(ll_is(xor_list,
                     { 1, 2, 3, 4 }));
    D_LL_CHECK(ll_reversed(xor_list) == std::vector<int>({ 4, 3, 2, 1 }));

    return true;
}

/*
tests_linked_list_erase
  erase of one element and of a range.
  Tests the following:
  - erasing in the middle returns the place after
  - erasing the first and the last; the last's returns end()
  - erasing a range returns its end, and erasing all leaves the list empty
  - the same over the singly- and XOR-linked shapes
*/
bool
tests_linked_list_erase()
{
    DDoublyLinkedList<int> list = { 1, 2, 3, 4, 5 };

    auto middle = list.cbegin();

    ++middle;
    ++middle;

    auto after = list.erase(middle);

    D_LL_CHECK(*after == 4);
    D_LL_CHECK(ll_is(list,
                     { 1, 2, 4, 5 }));

    list.erase(list.cbegin());

    auto last = list.cend();

    --last;

    D_LL_CHECK(list.erase(last) == list.end());
    D_LL_CHECK(ll_is(list,
                     { 2, 4 }));

    DSinglyLinkedList<int> singly = { 1, 2, 3, 4 };

    auto from = singly.cbegin();

    ++from;

    auto to = from;

    ++to;
    ++to;

    auto rest = singly.erase(from,
                             to);

    D_LL_CHECK(*rest == 4);
    D_LL_CHECK(ll_is(singly,
                     { 1, 4 }));

    singly.erase(singly.cbegin(),
                 singly.cend());

    D_LL_CHECK(singly.empty());

    DXorLinkedList<int> xor_list = { 1, 2, 3 };

    auto xor_second = xor_list.cbegin();

    ++xor_second;

    auto xor_after = xor_list.erase(xor_second);

    D_LL_CHECK(*xor_after == 3);
    D_LL_CHECK(ll_is(xor_list,
                     { 1, 3 }));
    D_LL_CHECK(ll_reversed(xor_list) == std::vector<int>({ 3, 1 }));

    return true;
}

/*
tests_linked_list_clear
  clear empties the list, which takes elements again.
  Tests the following:
  - a cleared list is empty, its begin its end
  - it takes elements again, at both ends
  - a cleared fixed list fills its pool again
*/
bool
tests_linked_list_clear()
{
    DDoublyLinkedList<int> list = { 1, 2, 3 };

    list.clear();

    D_LL_CHECK(list.empty());
    D_LL_CHECK(list.begin() == list.end());

    list.push_back(2);
    list.push_front(1);

    D_LL_CHECK(ll_is(list,
                     { 1, 2 }));

    DFixedDoublyLinkedList<int, 3> fixed = { 1, 2, 3 };

    fixed.clear();
    fixed.push_back(4);
    fixed.push_back(5);
    fixed.push_back(6);

    D_LL_CHECK(ll_is(fixed,
                     { 4, 5, 6 }));

    return true;
}

/*
tests_linked_list_fixed_pool
  A fixed list's pool.
  Tests the following:
  - the pool fills to its capacity
  - an element past it is refused with std::length_error, and the list is
    as it was
  - an erased element's slot takes the next element
*/
bool
tests_linked_list_fixed_pool()
{
    DFixedSinglyLinkedList<int, 3> fixed;

    fixed.push_front(3);
    fixed.push_front(2);
    fixed.push_front(1);

    D_LL_CHECK(fixed.size() == fixed.capacity());

    bool refused = false;

    // one past the capacity
    try
    {
        fixed.push_front(0);
    }
    catch (const std::length_error&)
    {
        refused = true;
    }

    D_LL_CHECK(refused);
    D_LL_CHECK(ll_is(fixed,
                     { 1, 2, 3 }));

    fixed.pop_front();
    fixed.push_front(9);

    D_LL_CHECK(ll_is(fixed,
                     { 9, 2, 3 }));

    return true;
}

/*
tests_linked_list_sort
  sort and sort(cmp) order the elements, stably, by relinking the nodes.
  Tests the following:
  - the elements come out in order, over every shape
  - with a comparator, in its order
  - equal elements keep their order
  - an iterator keeps its element across the sort
  - an empty list and a list of one are left as they are
*/
bool
tests_linked_list_sort()
{
    DDoublyLinkedList<int> doubly = { 3, 1, 4, 1, 5, 9, 2, 6 };

    doubly.sort();

    D_LL_CHECK(ll_is(doubly,
                     { 1, 1, 2, 3, 4, 5, 6, 9 }));
    D_LL_CHECK(ll_reversed(doubly) ==
               std::vector<int>({ 9, 6, 5, 4, 3, 2, 1, 1 }));

    DSinglyLinkedList<int>         singly   = { 2, 3, 1 };
    DXorLinkedList<int>            xor_list = { 2, 3, 1 };
    DCircularDoublyLinkedList<int> ring     = { 2, 3, 1 };
    DSentinelDoublyLinkedList<int> sentinel = { 2, 3, 1 };
    DFixedSinglyLinkedList<int, 3> fixed    = { 2, 3, 1 };

    singly.sort();
    xor_list.sort();
    ring.sort();
    sentinel.sort();
    fixed.sort();

    D_LL_CHECK(ll_is(singly,
                     { 1, 2, 3 }));
    D_LL_CHECK(ll_is(xor_list,
                     { 1, 2, 3 }));
    D_LL_CHECK(ll_reversed(xor_list) == std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(ll_is(ring,
                     { 1, 2, 3 }));
    D_LL_CHECK(ll_reversed(ring) == std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(ll_is(sentinel,
                     { 1, 2, 3 }));
    D_LL_CHECK(ll_is(fixed,
                     { 1, 2, 3 }));

    doubly.sort(std::greater<int>());

    D_LL_CHECK(ll_is(doubly,
                     { 9, 6, 5, 4, 3, 2, 1, 1 }));

    using keyed = std::pair<int, int>;

    DDoublyLinkedList<keyed> pairs = { { 2, 0 }, { 1, 1 }, { 2, 2 },
                                       { 1, 3 } };

    pairs.sort([](const keyed& _a, const keyed& _b)
               {
                   return (_a.first < _b.first);
               });

    std::vector<int> order;

    // read the second members in their new order
    for (const keyed& item : pairs)
    {
        order.push_back(item.second);
    }

    D_LL_CHECK(order == std::vector<int>({ 1, 3, 0, 2 }));

    DDoublyLinkedList<int>           kept    = { 5, 1, 3 };
    DDoublyLinkedList<int>::iterator at_five = kept.begin();

    kept.sort();

    D_LL_CHECK(*at_five == 5);
    D_LL_CHECK(++at_five == kept.end());

    DDoublyLinkedList<int> empty;
    DDoublyLinkedList<int> one = { 7 };

    empty.sort();
    one.sort();

    D_LL_CHECK(empty.empty());
    D_LL_CHECK(ll_is(one,
                     { 7 }));

    return true;
}

NS_END  // testing
NS_END  // djinterp
