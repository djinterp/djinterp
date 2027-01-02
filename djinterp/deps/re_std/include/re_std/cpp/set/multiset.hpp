/*******************************************************************************
* re_std [set]                                                      multiset.hpp
*
* Keys in an order, each of them as often as one likes:
*   re_std::multiset<Key, Compare, Allocator> is a set that asks of no element
* whether its key is there already. Elements with one key follow each other, and
* a new one goes after those that are there, unless a guess says otherwise.
* Everything else is as ./set.hpp has it.
*
*   A SET AND A MULTISET OF ONE TYPE HAVE THE SAME NODES, so that an element
* goes from one to the other by a node handle or by merge, and is neither copied
* nor moved.
*
* HOW TO USE
* ----------
*   Include this header for re_std::multiset, part of re_std's <set>. Most of
* its members are those of internal::ordered_container, in
* ../memory/container_ordered.hpp, which set has too. ./multiset_compare.hpp has
* the comparisons, ./multiset_erase.hpp erase_if, and ./multiset_swap.hpp swap;
* the umbrella ./set has all of it.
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
* path:      /include/re_std/cpp/set/multiset.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MULTISET
    --------
2.  WHAT A MULTISET IS DEDUCED FROM
    -------------------------------
*/

#ifndef RE_STD_SET_MULTISET_HPP
#define RE_STD_SET_MULTISET_HPP 1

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
    #include "../ranges/from_range.hpp"     // from_range_t
    #include "../ranges/range_value_t.hpp"  // range_value_t
    #include "../ranges/ranges_access.hpp"  // begin, end
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    // std
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{


//==============================================================================
// 1.  MULTISET
//==============================================================================

// multiset
//   class: keys in the order that Compare gives them, each of them as often as
// it is put in, in rooms that Allocator gives. A Compare is true for two of
// which the first comes before the second.
template<typename Key,
         typename Compare   = less<Key>,
         typename Allocator = allocator<Key> >
class multiset
    : public internal::ordered_container
      <
          Key, Key, internal::key_whole, Compare, Allocator, false
      >
{
    typedef internal::ordered_container
            <
                Key, Key, internal::key_whole, Compare, Allocator, false
            > base;

public:
    // value_compare
    //   type: Compare: an element is its key.
    typedef Compare value_compare;

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty multiset.
     */
    RE_STD_CONSTEXPR_CPP20
    multiset() RE_STD_NOEXCEPT_IF(
        (is_nothrow_default_constructible<Compare>::value) &&
        (is_nothrow_default_constructible<Allocator>::value))
        : base()
    {}

    /**
     * @brief Makes an empty multiset with an order.
     *
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    multiset(
        const Compare&   _order,
        const Allocator& _allocator = Allocator()
    )
        : base(_order,
               _allocator)
    {}

    /**
     * @brief Makes an empty multiset with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    multiset(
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
    multiset(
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
    multiset(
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
     * @brief Copies a multiset, with an allocator of its own.
     *
     * @param[in] _other      the multiset.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    multiset(
        const multiset&                                _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : base(static_cast<const base&>(_other),
               _allocator)
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    multiset(const multiset&) = default;
    multiset(multiset&&)      = default;

    /**
     * @brief Takes the elements of a multiset; where the allocators differ each
     *        is moved.
     *
     * @param[in,out] _other      the multiset.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    multiset(
        multiset&&                                     _other,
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
    multiset(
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
    multiset(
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
    multiset(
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
    multiset(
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

    multiset& operator=(const multiset&) = default;
    multiset& operator=(multiset&&)      = default;

    /**
     * @brief Copies the elements of a list in braces. If one throws, the
     *        multiset is as it was.
     *
     * @param[in] _list  the elements.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    multiset&
    operator=(
        std::initializer_list<Key> _list
    )
    {
        multiset fresh(_list, this->m_tree.order(), this->get_allocator());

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
};


//==============================================================================
// 2.  WHAT A MULTISET IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// multiset(Iterator, Iterator)
//   guide: of what the iterator reads.
template<typename Iterator,
         typename Compare   =
             less<typename iterator_traits<Iterator>::value_type>,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_order<Compare>,
         typename = internal::container_if_allocator<Allocator> >
multiset(
    Iterator,
    Iterator,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> multiset<typename iterator_traits<Iterator>::value_type,
                Compare,
                Allocator>;

// multiset(Iterator, Iterator, Allocator)
//   guide: the same, with an allocator alone.
template<typename Iterator,
         typename Allocator,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
multiset(
    Iterator,
    Iterator,
    Allocator
)
    -> multiset<typename iterator_traits<Iterator>::value_type,
                less<typename iterator_traits<Iterator>::value_type>,
                Allocator>;

// multiset(from_range, Range)
//   guide: of the range's elements.
template<typename Range,
         typename Compare   = less<range_value_t<Range> >,
         typename Allocator = allocator<range_value_t<Range> >,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
multiset(
    from_range_t,
    Range&&,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> multiset<range_value_t<Range>, Compare, Allocator>;

// multiset(from_range, Range, Allocator)
//   guide: the same, with an allocator alone.
template<typename Range,
         typename Allocator,
         typename = internal::container_if_allocator<Allocator> >
multiset(
    from_range_t,
    Range&&,
    Allocator
)
    -> multiset<range_value_t<Range>, less<range_value_t<Range> >, Allocator>;

// multiset({ Key ... })
//   guide: of the elements of a list in braces.
template<typename Key,
         typename Compare   = less<Key>,
         typename Allocator = allocator<Key>,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
multiset(
    std::initializer_list<Key>,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> multiset<Key, Compare, Allocator>;

// multiset({ Key ... }, Allocator)
//   guide: the same, with an allocator alone.
template<typename Key,
         typename Allocator,
         typename = internal::container_if_allocator<Allocator> >
multiset(
    std::initializer_list<Key>,
    Allocator
)
    -> multiset<Key, less<Key>, Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_SET_MULTISET_HPP
