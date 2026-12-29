/*******************************************************************************
* djinterp [container]                              linked_list_tests_access.cpp
*
* linked_list.hpp: DLinkedList's capacity, its end pointers, its element
* access and its eight iterators.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/list/linked_list_tests_access.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <type_traits>  // std::is_same
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "linked_list_tests.hpp"  // D_LL_CHECK, the fixtures
#include <djinterp/cpp/container/list/linked/linked_list.hpp>  // under test


NS_DJINTERP
NS_TESTING

namespace
{

// ll_has_tail
//   trait: whether a list type offers tail(), which its ends decide.
template<typename List,
         typename = void>
struct ll_has_tail : std::false_type
{};

template<typename List>
struct ll_has_tail<List,
                   std::void_t<decltype(std::declval<List&>().tail())>>
    : std::true_type
{};

}   // namespace

/*
tests_linked_list_capacity
  size, empty, max_size and capacity.
  Tests the following:
  - size and empty follow insertion and erasure
  - a dynamic list's max_size is large, its capacity its size
  - a fixed list's max_size and capacity are its pool's
*/
bool
tests_linked_list_capacity()
{
    DDoublyLinkedList<int> list;

    D_LL_CHECK(list.empty());
    D_LL_CHECK(list.size() == 0u);

    list.push_back(1);
    list.push_back(2);

    D_LL_CHECK(!list.empty());
    D_LL_CHECK(list.size() == 2u);
    D_LL_CHECK(list.capacity() == 2u);
    D_LL_CHECK(list.max_size() >= 1000000u);

    list.pop_front();

    D_LL_CHECK(list.size() == 1u);

    DFixedSinglyLinkedList<int, 5> fixed = { 1 };

    D_LL_CHECK(fixed.max_size() == 5u);
    D_LL_CHECK(fixed.capacity() == 5u);
    D_LL_CHECK(fixed.size() == 1u);

    return true;
}

/*
tests_linked_list_ends
  head and tail are the first and the last node.
  Tests the following:
  - both are nullptr when the list is empty
  - head is the first node and tail the last, through their const forms too
  - a head-only list offers head and no tail; a head-and-tail one both
  - a sentinel list's head and tail are its elements, not its sentinels
*/
bool
tests_linked_list_ends()
{
    DDoublyLinkedList<int> list;

    D_LL_CHECK(list.head() == nullptr);
    D_LL_CHECK(list.tail() == nullptr);

    list.push_back(1);
    list.push_back(2);

    const DDoublyLinkedList<int>& view = list;

    D_LL_CHECK(list.head()->value == 1);
    D_LL_CHECK(list.tail()->value == 2);
    D_LL_CHECK(view.head() == list.head());
    D_LL_CHECK(view.tail() == list.tail());
    D_LL_CHECK(list.head()->next == list.tail());

    D_LL_CHECK(!ll_has_tail<DSinglyLinkedList<int>>::value);
    D_LL_CHECK(ll_has_tail<DSinglyLinkedListWithTail<int>>::value);

    DSentinelDoublyLinkedList<int> sentinel = { 3 };

    D_LL_CHECK(!sentinel.head()->m_is_sentinel);
    D_LL_CHECK(sentinel.head() == sentinel.tail());
    D_LL_CHECK(sentinel.head()->value == 3);

    return true;
}

/*
tests_linked_list_front_and_back
  front and back read and write the first and the last element.
  Tests the following:
  - front and back read, through the const forms too
  - a write through either reaches the element
  - with one element, front and back are the same
*/
bool
tests_linked_list_front_and_back()
{
    DXorLinkedList<int>        list = { 1, 2, 3 };
    const DXorLinkedList<int>& view = list;

    D_LL_CHECK(list.front() == 1);
    D_LL_CHECK(list.back() == 3);
    D_LL_CHECK(view.front() == 1);
    D_LL_CHECK(view.back() == 3);

    list.front() = 10;
    list.back()  = 30;

    D_LL_CHECK(ll_is(list,
                     { 10, 2, 30 }));

    DSinglyLinkedList<int> one = { 4 };

    D_LL_CHECK(one.front() == 4);

    DDoublyLinkedList<int> single = { 5 };

    D_LL_CHECK(&single.front() == &single.back());

    return true;
}

/*
tests_linked_list_iterators
  begin, end, cbegin and cend.
  Tests the following:
  - the iterators walk the elements in order, by range-for too
  - a const list's begin and end are const iterators
  - an iterator converts to a const_iterator at the same place
  - --end() reaches the last element, and walks back to the first
  - an iterator writes the element it stands at
*/
bool
tests_linked_list_iterators()
{
    using list_type = DDoublyLinkedList<int>;

    list_type        list = { 1, 2, 3 };
    const list_type& view = list;
    std::vector<int> walked;

    // walk by range-for
    for (int value : list)
    {
        walked.push_back(value);
    }

    D_LL_CHECK(walked == std::vector<int>({ 1, 2, 3 }));
    D_LL_CHECK((std::is_same<decltype(view.begin()),
                             list_type::const_iterator>::value));
    D_LL_CHECK(ll_items(view) == walked);

    list_type::const_iterator converted = list.begin();

    D_LL_CHECK(converted == list.cbegin());
    D_LL_CHECK(list.cbegin() != list.cend());

    list_type::iterator last = list.end();

    --last;

    D_LL_CHECK(*last == 3);

    --last;
    --last;

    D_LL_CHECK(last == list.begin());

    *last = 7;

    D_LL_CHECK(list.front() == 7);

    DXorLinkedList<int>           xor_list = { 1, 2 };
    DXorLinkedList<int>::iterator xor_last = xor_list.end();

    --xor_last;

    D_LL_CHECK(*xor_last == 2);

    --xor_last;

    D_LL_CHECK(*xor_last == 1);

    ++xor_last;

    D_LL_CHECK(*xor_last == 2);

    return true;
}

// ll_view_items
//   function: what a view gives, or its first ten elements where it doesn't
// end.
template<typename View>
std::vector<int>
ll_view_items(
    View _view
)
{
    std::vector<int> items;

    for (const int value : _view)
    {
        if (items.size() == 10u)
        {
            break;
        }

        items.push_back(value);
    }

    return items;
}

/*
tests_linked_list_reverse_iterators
  rbegin and rend, their const forms, and reversed().
  Tests the following:
  - a doubly-linked list walks back to front
  - an XOR-linked list walks back to front
  - an empty list's rbegin is its rend
  - --rend() reaches the first element
  - a const list walks back to front, by rbegin and crbegin
  - reversed() ends at the first element, in a ring and past a sentinel too
*/
bool
tests_linked_list_reverse_iterators()
{
    DDoublyLinkedList<int> doubly   = { 1, 2, 3 };
    DXorLinkedList<int>    xor_list = { 1, 2, 3 };

    D_LL_CHECK(ll_reversed(doubly) == std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(ll_reversed(xor_list) == std::vector<int>({ 3, 2, 1 }));

    DDoublyLinkedList<int> empty;

    D_LL_CHECK(empty.rbegin() == empty.rend());

    auto first = doubly.rend();

    --first;

    D_LL_CHECK(*first == 1);

    auto xor_first = xor_list.rend();

    --xor_first;

    D_LL_CHECK(*xor_first == 1);

    const DDoublyLinkedList<int> fixed_items = { 1, 2, 3 };

    D_LL_CHECK(ll_reversed(fixed_items) == std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(fixed_items.crbegin() == fixed_items.rbegin());
    D_LL_CHECK(fixed_items.crend() == fixed_items.rend());
    D_LL_CHECK(*xor_list.crbegin() == 3);

    DCircularDoublyLinkedList<int> ring    = { 1, 2, 3 };
    DSentinelDoublyLinkedList<int> guarded = { 1, 2, 3 };

    D_LL_CHECK(ll_view_items(reversed(doubly)) ==
               std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(ll_view_items(reversed(xor_list)) ==
               std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(ll_view_items(reversed(ring)) ==
               std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(ll_view_items(reversed(guarded)) ==
               std::vector<int>({ 3, 2, 1 }));
    D_LL_CHECK(ll_view_items(reversed(fixed_items)) ==
               std::vector<int>({ 3, 2, 1 }));

    return true;
}

NS_END  // testing
NS_END  // djinterp
