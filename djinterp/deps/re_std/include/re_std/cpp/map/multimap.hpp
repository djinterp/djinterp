/*******************************************************************************
* re_std [map]                                                      multimap.hpp
*
* What is found by a key, each key as often as one likes:
*   re_std::multimap<Key, Mapped, Compare, Allocator> is a map that asks of no
* element whether its key is there already. Elements with one key follow each
* other, and a new one goes after those that are there, unless a guess says
* otherwise. It has no operator[], no at, no try_emplace and no
* insert_or_assign, for a key may find many; everything else is as ./map.hpp has
* it.
*
*   A MAP AND A MULTIMAP OF THE SAME TYPES HAVE THE SAME NODES, so that an
* element goes from one to the other by a node handle or by merge, and is
* neither copied nor moved.
*
* HOW TO USE
* ----------
*   Include this header for re_std::multimap, part of re_std's <map>. Most of
* its members are those of internal::ordered_container, in
* ../memory/container_ordered.hpp, which map has too. ./multimap_compare.hpp has
* the comparisons, ./multimap_erase.hpp erase_if, and ./multimap_swap.hpp swap;
* the umbrella ./map has all of it.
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
* path:      /include/re_std/cpp/map/multimap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MULTIMAP
    --------
2.  WHAT A MULTIMAP IS DEDUCED FROM
    -------------------------------
*/

#ifndef RE_STD_MAP_MULTIMAP_HPP
#define RE_STD_MAP_MULTIMAP_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "../functional/less.hpp"            // less
#include "../iterator/iterator_traits.hpp"   // iterator_traits
#include "../memory/allocator.hpp"           // allocator
#include "../memory/container_memory.hpp"    // container_if_iterator ...
#include "../memory/container_pairs.hpp"     // ordered_pairs, pairs_key ...
#include "../type_traits/type_identity.hpp"  // type_identity
#include "../utility/pair.hpp"               // pair

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../ranges/from_range.hpp"     // from_range_t
    #include "../ranges/range_value_t.hpp"  // range_value_t
    #include "../ranges/ranges_access.hpp"  // begin, end
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    // std
    #include <initializer_list>  // initializer_list
#endif

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    // re_std
    #include "../type_traits/remove_const.hpp"  // remove_const
#endif


namespace re_std
{


//==============================================================================
// 1.  MULTIMAP
//==============================================================================

// multimap
//   class: pairs of a key and what it finds, in the order that Compare gives
// the keys, each of them as often as it is put in, in rooms that Allocator
// gives. A Compare is true for two of which the first comes before the second.
template<typename Key,
         typename Mapped,
         typename Compare   = less<Key>,
         typename Allocator = allocator<pair<const Key, Mapped> > >
class multimap
    : public internal::ordered_pairs<Key, Mapped, Compare, Allocator, false>
{
    typedef internal::ordered_pairs<Key, Mapped, Compare, Allocator, false>
        base;

public:
    // value_type
    //   type: an element: a pair of a key, which is const, and what it finds.
    typedef pair<const Key, Mapped> value_type;

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty multimap.
     */
    RE_STD_CONSTEXPR_CPP20
    multimap() RE_STD_NOEXCEPT_IF(
        (is_nothrow_default_constructible<Compare>::value) &&
        (is_nothrow_default_constructible<Allocator>::value))
        : base()
    {}

    /**
     * @brief Makes an empty multimap with an order.
     *
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    multimap(
        const Compare&   _order,
        const Allocator& _allocator = Allocator()
    )
        : base(_order,
               _allocator)
    {}

    /**
     * @brief Makes an empty multimap with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    multimap(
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
    multimap(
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
    multimap(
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
     * @brief Copies a multimap, with an allocator of its own.
     *
     * @param[in] _other      the multimap.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    multimap(
        const multimap&                                _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : base(static_cast<const base&>(_other),
               _allocator)
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    multimap(const multimap&) = default;
    multimap(multimap&&)      = default;

    /**
     * @brief Takes the elements of a multimap; where the allocators differ each
     *        is moved.
     *
     * @param[in,out] _other      the multimap.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    multimap(
        multimap&&                                     _other,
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
    multimap(
        std::initializer_list<value_type>              _list,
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
    multimap(
        std::initializer_list<value_type>              _list,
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
    multimap(
        from_range_t,
        Range&&          _range,
        const Compare&   _order     = Compare(),
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_range<Range, value_type>::type     = 0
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
    multimap(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator,
        typename internal::container_if_range<Range, value_type>::type     = 0
    )
        : base(Compare(),
               _allocator)
    {
        this->m_insert_run(ranges::begin(_range),
                           ranges::end(_range));
    }

    multimap& operator=(const multimap&) = default;
    multimap& operator=(multimap&&)      = default;

    /**
     * @brief Copies the elements of a list in braces. If one throws, the
     *        multimap is as it was.
     *
     * @param[in] _list  the elements.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    multimap&
    operator=(
        std::initializer_list<value_type> _list
    )
    {
        multimap fresh(_list, this->m_tree.order(), this->get_allocator());

        this->m_tree.clear();
        this->m_tree.take_over(fresh.m_tree);

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
};


//==============================================================================
// 2.  WHAT A MULTIMAP IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// multimap(Iterator, Iterator)
//   guide: of the pairs that the iterator reads.
template<typename Iterator,
         typename Element   = typename iterator_traits<Iterator>::value_type,
         typename Compare   = less<internal::pairs_key<Element> >,
         typename Allocator = allocator<internal::pairs_element<Element> >,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_order<Compare>,
         typename = internal::container_if_allocator<Allocator> >
multimap(
    Iterator,
    Iterator,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> multimap<internal::pairs_key<Element>,
                internal::pairs_mapped<Element>,
                Compare,
                Allocator>;

// multimap(Iterator, Iterator, Allocator)
//   guide: the same, with an allocator alone.
template<typename Iterator,
         typename Allocator,
         typename Element = typename iterator_traits<Iterator>::value_type,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
multimap(
    Iterator,
    Iterator,
    Allocator
)
    -> multimap<internal::pairs_key<Element>,
                internal::pairs_mapped<Element>,
                less<internal::pairs_key<Element> >,
                Allocator>;

// multimap(from_range, Range)
//   guide: of the pairs of the range.
template<typename Range,
         typename Element   = range_value_t<Range>,
         typename Compare   = less<internal::pairs_key<Element> >,
         typename Allocator = allocator<internal::pairs_element<Element> >,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
multimap(
    from_range_t,
    Range&&,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> multimap<internal::pairs_key<Element>,
                internal::pairs_mapped<Element>,
                Compare,
                Allocator>;

// multimap(from_range, Range, Allocator)
//   guide: the same, with an allocator alone.
template<typename Range,
         typename Allocator,
         typename Element = range_value_t<Range>,
         typename         = internal::container_if_allocator<Allocator> >
multimap(
    from_range_t,
    Range&&,
    Allocator
)
    -> multimap<internal::pairs_key<Element>,
                internal::pairs_mapped<Element>,
                less<internal::pairs_key<Element> >,
                Allocator>;

// multimap({ pair<Key, Mapped> ... })
//   guide: of the pairs of a list in braces.
template<typename Key,
         typename Mapped,
         typename Compare   = less<typename remove_const<Key>::type>,
         typename Allocator = allocator<pair<const Key, Mapped> >,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
multimap(
    std::initializer_list<pair<Key, Mapped> >,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> multimap<typename remove_const<Key>::type, Mapped, Compare, Allocator>;

// multimap({ pair<Key, Mapped> ... }, Allocator)
//   guide: the same, with an allocator alone.
template<typename Key,
         typename Mapped,
         typename Allocator,
         typename = internal::container_if_allocator<Allocator> >
multimap(
    std::initializer_list<pair<Key, Mapped> >,
    Allocator
)
    -> multimap<typename remove_const<Key>::type,
                Mapped,
                less<typename remove_const<Key>::type>,
                Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_MAP_MULTIMAP_HPP
