/*******************************************************************************
* re_std [set]                                                           set.hpp
*
* Keys in an order, each of them once:
*   re_std::set<Key, Compare, Allocator> keeps its elements sorted, so that one
* is found, put in or taken out in as many steps as the logarithm of their
* number. It is a tree, and gives each element a room of its own. It has every
* member that std's has, to C++26, and those of a later standard at every level
* that can have them: contains is there from C++98, insert_range, the node
* handles of extract and merge from C++11.
*
*   AN ELEMENT NEVER MOVES, and nobody can change it, for it is its own key. An
* iterator, a pointer or a reference to one is good until that element is
* erased, also when it goes to another set by merge or by a handle. While a
* handle has it, it can be changed.
*
*   IF SOMETHING THROWS, the order or an element, a member that puts one in
* leaves the set as it was, and one that puts in several leaves those that are
* in. An assignment leaves the set as it was.
*
*   ELEMENTS THAT COME IN ORDER take a comparison or two each: a set is made of
* a sorted range in as many steps as it has elements.
*
*   WHAT THE ORDER TAKES a member takes, and makes no key of it, where Compare
* has a type is_transparent: re_std::set<re_std::string, re_std::less<void> >
* finds a string view. That holds for what finds something; erase and extract
* take it from C++23, and insert from C++26, for at a lower level a call that is
* right already would mean something else.
*
*   Key MAY BE INCOMPLETE where the set is named, as in a struct that has a set
* of itself, until a member is used.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works with re_std's
* allocator, and from C++26 on, where the compiler has constexpr placement new,
* with any. All elements must be given back before the expression ends, as std's
* must.
*
*   WHERE THE LEVEL SHOWS. At C++98 it has no move, no list in braces, no range,
* no emplace and no handle.
*
* HOW TO USE
* ----------
*   Include this header for re_std::set, part of re_std's <set>. Most of its
* members are those of internal::ordered_container, in
* ../memory/container_ordered.hpp, which multiset has too. ./set_compare.hpp has
* the comparisons, ./set_erase.hpp erase_if, and ./set_swap.hpp swap; the
* umbrella ./set has all of it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/set/set.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SET
    ---
2.  WHAT A SET IS DEDUCED FROM
    --------------------------
*/

#ifndef RE_STD_SET_HPP
#define RE_STD_SET_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "../functional/less.hpp"            // less
#include "../iterator/iterator_traits.hpp"   // iterator_traits
#include "../memory/allocator.hpp"           // allocator
#include "../memory/container_memory.hpp"    // container_if_iterator ...
#include "../memory/container_ordered.hpp"   // ordered_container
#include "../memory/container_tree.hpp"      // key_whole
#include "../type_traits/type_identity.hpp"  // type_identity

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../memory/container_handle.hpp"  // insert_return
    #include "../ranges/from_range.hpp"        // from_range_t
    #include "../ranges/range_value_t.hpp"     // range_value_t
    #include "../ranges/ranges_access.hpp"     // begin, end
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../utility/forward.hpp"          // forward
    #include "../utility/pair.hpp"             // pair
    // std
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{


//==============================================================================
// 1.  SET
//==============================================================================

// set
//   class: keys in the order that Compare gives them, each of them once, in
// rooms that Allocator gives. A Compare is true for two of which the first
// comes before the second.
template<typename Key,
         typename Compare   = less<Key>,
         typename Allocator = allocator<Key> >
class set
    : public internal::ordered_container
      <
          Key, Key, internal::key_whole, Compare, Allocator, true
      >
{
    typedef internal::ordered_container
            <
                Key, Key, internal::key_whole, Compare, Allocator, true
            > base;

public:
    // value_compare
    //   type: Compare: an element is its key.
    typedef Compare value_compare;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // insert_return_type
        //   type: what has become of a handle: position, inserted and node.
        typedef internal::insert_return
                <
                    typename base::iterator, typename base::node_type
                > insert_return_type;
    #endif

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty set.
     */
    RE_STD_CONSTEXPR_CPP20
    set() RE_STD_NOEXCEPT_IF(
        (is_nothrow_default_constructible<Compare>::value) &&
        (is_nothrow_default_constructible<Allocator>::value))
        : base()
    {}

    /**
     * @brief Makes an empty set with an order.
     *
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    set(
        const Compare&   _order,
        const Allocator& _allocator = Allocator()
    )
        : base(_order,
               _allocator)
    {}

    /**
     * @brief Makes an empty set with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    set(
        const Allocator& _allocator
    )
        : base(Compare(),
               _allocator)
    {}

    /**
     * @brief Copies what is from one iterator to another.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    set(
        Iterator         _first,
        Iterator         _last,
        const Compare&   _order     = Compare(),
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_iterator<Iterator>::type           = 0
    )
        : base(_order,
               _allocator)
    {
        this->m_insert_run(_first,
                           _last);
    }

    /**
     * @brief Copies what is from one iterator to another.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    set(
        Iterator         _first,
        Iterator         _last,
        const Allocator& _allocator,
        typename internal::container_if_iterator<Iterator>::type           = 0
    )
        : base(Compare(),
               _allocator)
    {
        this->m_insert_run(_first,
                           _last);
    }

    /**
     * @brief Copies a set, with an allocator of its own.
     *
     * @param[in] _other      the set.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    set(
        const set&                                     _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : base(static_cast<const base&>(_other),
               _allocator)
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    set(const set&) = default;
    set(set&&)      = default;

    /**
     * @brief Takes the elements of a set; where the allocators differ each is
     *        moved.
     *
     * @param[in,out] _other      the set.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    set(
        set&&                                          _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : base(static_cast<base&&>(_other),
               _allocator)
    {}

    /**
     * @brief Copies the elements of a list in braces.
     *
     * @param[in] _list       the elements.
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    set(
        std::initializer_list<Key>                     _list,
        const typename type_identity<Compare>::type&   _order     = Compare(),
        const typename type_identity<Allocator>::type& _allocator = Allocator()
    )
        : base(_order,
               _allocator)
    {
        this->m_insert_run(_list.begin(),
                           _list.end());
    }

    /**
     * @brief Copies the elements of a list in braces.
     *
     * @param[in] _list       the elements.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    set(
        std::initializer_list<Key>                     _list,
        const typename type_identity<Allocator>::type& _allocator
    )
        : base(Compare(),
               _allocator)
    {
        this->m_insert_run(_list.begin(),
                           _list.end());
    }

    /**
     * @brief Copies the elements of a range (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    set(
        from_range_t,
        Range&&          _range,
        const Compare&   _order     = Compare(),
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_range<Range, Key>::type            = 0
    )
        : base(_order,
               _allocator)
    {
        this->m_insert_run(ranges::begin(_range),
                           ranges::end(_range));
    }

    /**
     * @brief Copies the elements of a range (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    set(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator,
        typename internal::container_if_range<Range, Key>::type            = 0
    )
        : base(Compare(),
               _allocator)
    {
        this->m_insert_run(ranges::begin(_range),
                           ranges::end(_range));
    }

    set& operator=(const set&) = default;
    set& operator=(set&&)      = default;

    /**
     * @brief Copies the elements of a list in braces. If one throws, the set
     *        is as it was.
     *
     * @param[in] _list  the elements.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    set&
    operator=(
        std::initializer_list<Key> _list
    )
    {
        set fresh(_list, this->m_tree.order(), this->get_allocator());

        this->m_tree.clear();
        this->m_tree.take_over(fresh.m_tree);

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives the order of the elements, which is that of the keys.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR_CPP20
    value_compare
    value_comp() const
    {
        return this->m_tree.order();
    }

#if RE_STD_LANG_IS_CPP26_OR_HIGHER

    // -------------------------------------------------------------------------
    // elements that come
    // -------------------------------------------------------------------------

    using base::insert;

    /**
     * @brief Makes an element of something that the order takes for a key,
     *        unless its key is there already (C++26). It is not made before
     *        that is known.
     *
     * @param[in] _key  what of. The element has to come where this does.
     * @return an iterator to it, or to the one that has the key already, and
     *         whether it was put in.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent
    <
        Compare, Other, pair<typename base::iterator, bool>
    >::type
    insert(
        Other&& _key
    )
    {
        return this->m_fill(this->m_tree.place_alone(_key),
                            re_std::forward<Other>(_key));
    }

    /**
     * @brief Makes an element of something that the order takes for a key,
     *        unless its key is there already, beginning with a guess at its
     *        place (C++26).
     *
     * @param[in] _near  the guess: the element before which it may be.
     * @param[in] _key   what of. The element has to come where this does.
     * @return an iterator to it, or to the one that has the key already.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent_key
    <
        Compare, Other&&, typename base::iterator,
        typename base::const_iterator, typename base::iterator
    >::type
    insert(
        typename base::const_iterator _near,
        Other&&                       _key
    )
    {
        return this->m_fill_near(this->m_tree.place_alone(_near.base(), _key),
                                 re_std::forward<Other>(_key));
    }

#endif  // RE_STD_LANG_IS_CPP26_OR_HIGHER
};


//==============================================================================
// 2.  WHAT A SET IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// set(Iterator, Iterator)
//   guide: of what the iterator reads.
template<typename Iterator,
         typename Compare   =
             less<typename iterator_traits<Iterator>::value_type>,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_order<Compare>,
         typename = internal::container_if_allocator<Allocator> >
set(
    Iterator,
    Iterator,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> set<typename iterator_traits<Iterator>::value_type,
           Compare,
           Allocator>;

// set(Iterator, Iterator, Allocator)
//   guide: the same, with an allocator alone.
template<typename Iterator,
         typename Allocator,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
set(
    Iterator,
    Iterator,
    Allocator
)
    -> set<typename iterator_traits<Iterator>::value_type,
           less<typename iterator_traits<Iterator>::value_type>,
           Allocator>;

// set(from_range, Range)
//   guide: of the range's elements.
template<typename Range,
         typename Compare   = less<range_value_t<Range> >,
         typename Allocator = allocator<range_value_t<Range> >,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
set(
    from_range_t,
    Range&&,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> set<range_value_t<Range>, Compare, Allocator>;

// set(from_range, Range, Allocator)
//   guide: the same, with an allocator alone.
template<typename Range,
         typename Allocator,
         typename = internal::container_if_allocator<Allocator> >
set(
    from_range_t,
    Range&&,
    Allocator
)
    -> set<range_value_t<Range>, less<range_value_t<Range> >, Allocator>;

// set({ Key ... })
//   guide: of the elements of a list in braces.
template<typename Key,
         typename Compare   = less<Key>,
         typename Allocator = allocator<Key>,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
set(
    std::initializer_list<Key>,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> set<Key, Compare, Allocator>;

// set({ Key ... }, Allocator)
//   guide: the same, with an allocator alone.
template<typename Key,
         typename Allocator,
         typename = internal::container_if_allocator<Allocator> >
set(
    std::initializer_list<Key>,
    Allocator
)
    -> set<Key, less<Key>, Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_SET_HPP
