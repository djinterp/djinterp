/*******************************************************************************
* djinterp [re_std]                                                      map.hpp
*
* What is found by a key, each key once:
*   re_std::map<Key, Mapped, Compare, Allocator> keeps pairs of a key and what
* is found by it, sorted by the keys, so that one is found, put in or taken out
* in as many steps as the logarithm of their number. It is a tree, and gives
* each element a room of its own. It has every member that std's has, to C++26,
* and those of a later standard at every level that can have them: contains is
* there from C++98; try_emplace, insert_or_assign, insert_range, the node
* handles of extract and merge from C++11.
*
*   AN ELEMENT NEVER MOVES, and nobody can change its key, but anybody what the
* key finds. An iterator, a pointer or a reference to one is good until that
* element is erased, also when it goes to another map by merge or by a handle.
* While a handle has it, its key can be changed.
*
*   NOTHING IS MADE FOR NOTHING. try_emplace, operator[], insert_or_assign, and
* emplace and insert where they are given a key as it is, look for the key
* first; if it is there already what they were given is left as it is.
*
*   IF SOMETHING THROWS, the order or an element, a member that puts one in
* leaves the map as it was, and one that puts in several leaves those that are
* in. An assignment leaves the map as it was.
*
*   lookup GIVES what a key finds as an optional<Mapped&>, or none, where at
* would throw and operator[] would make one: m.lookup(k).value_or(other). It is
* C++29's, and is there from C++11.
*
*   ELEMENTS THAT COME IN ORDER take a comparison or two each: a map is made of
* a sorted range in as many steps as it has elements.
*
*   WHAT THE ORDER TAKES a member takes, and makes no key of it, where Compare
* has a type is_transparent, as less<void> has. That holds for what finds
* something; erase and extract take it from C++23, and at, operator[],
* try_emplace and insert_or_assign from C++26, for at a lower level a call that
* is right already would mean something else.
*
*   AN ELEMENT IS re_std's pair, and not std's. A structured binding takes it
* apart all the same. But std's scoped and polymorphic allocators give
* themselves to the members of std's pair alone: here they do not reach what a
* key finds.
*
*   Mapped MAY BE INCOMPLETE where the map is named, as in a struct that has a
* map of itself, until a member is used.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works with re_std's
* allocator, but for key() of a handle, and from C++26 on, where the compiler
* has constexpr placement new, with any. All elements must be given back before
* the expression ends, as std's must.
*
*   WHERE THE LEVEL SHOWS. At C++98 it has no move, no list in braces, no range,
* no emplace and no handle, and operator[] copies the key and a new Mapped.
*
* HOW TO USE
* ----------
*   Include this header for re_std::map, part of re_std's <map>. Most of its
* members are those of internal::ordered_container, in
* ../memory/container_ordered.hpp, which multimap has too. ./map_compare.hpp has
* the comparisons, ./map_erase.hpp erase_if, and ./map_swap.hpp swap; the
* umbrella ./map has all of it.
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
* path:      /inc/re_std/cpp/map/map.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAP
    ---
2.  WHAT A MAP IS DEDUCED FROM
    --------------------------
*/

#ifndef RE_STD_MAP_HPP
#define RE_STD_MAP_HPP 1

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
    #include "../memory/container_handle.hpp"  // insert_return
    #include "../memory/container_ordered.hpp"  // if_transparent
    #include "../optional/optional.hpp"       // optional
    #include "../ranges/from_range.hpp"       // from_range_t
    #include "../ranges/range_value_t.hpp"    // range_value_t
    #include "../ranges/ranges_access.hpp"    // begin, end
    #include "../tuple/forward_as_tuple.hpp"  // forward_as_tuple
    #include "../tuple/pair_piecewise.hpp"    // what makes a pair of two tuples
    #include "../type_traits/is_assignable.hpp"  // is_assignable
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../utility/forward.hpp"         // forward
    #include "../utility/move.hpp"            // move
    #include "../utility/piecewise_construct.hpp"  // piecewise_construct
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
// 1.  MAP
//==============================================================================

// map
//   class: pairs of a key and what it finds, in the order that Compare gives
// the keys, each of them once, in rooms that Allocator gives. A Compare is true
// for two of which the first comes before the second.
template<typename Key,
         typename Mapped,
         typename Compare   = less<Key>,
         typename Allocator = allocator<pair<const Key, Mapped> > >
class map
    : public internal::ordered_pairs<Key, Mapped, Compare, Allocator, true>
{
    typedef internal::ordered_pairs<Key, Mapped, Compare, Allocator, true>
        base;

public:
    // value_type
    //   type: an element: a pair of a key, which is const, and what it finds.
    typedef pair<const Key, Mapped> value_type;

    // iterator, const_iterator
    //   type: one that writes to what a key finds, and one that reads.
    typedef typename base::iterator       iterator;
    typedef typename base::const_iterator const_iterator;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // insert_return_type
        //   type: what has become of a handle: position, inserted and node.
        typedef internal::insert_return<iterator, typename base::node_type>
            insert_return_type;
    #endif

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty map.
     */
    RE_STD_CONSTEXPR_CPP20
    map() RE_STD_NOEXCEPT_IF(
        (is_nothrow_default_constructible<Compare>::value) &&
        (is_nothrow_default_constructible<Allocator>::value))
        : base()
    {}

    /**
     * @brief Makes an empty map with an order.
     *
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    map(
        const Compare&   _order,
        const Allocator& _allocator = Allocator()
    )
        : base(_order,
               _allocator)
    {}

    /**
     * @brief Makes an empty map with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    map(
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
    map(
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
    map(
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
     * @brief Copies a map, with an allocator of its own.
     *
     * @param[in] _other      the map.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    map(
        const map&                                     _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : base(static_cast<const base&>(_other),
               _allocator)
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    map(const map&) = default;
    map(map&&)      = default;

    /**
     * @brief Takes the elements of a map; where the allocators differ each
     *        is moved.
     *
     * @param[in,out] _other      the map.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    map(
        map&&                                          _other,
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
    map(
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
    map(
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
    map(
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
    map(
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

    map& operator=(const map&) = default;
    map& operator=(map&&)      = default;

    /**
     * @brief Copies the elements of a list in braces. If one throws, the
     *        map is as it was.
     *
     * @param[in] _list  the elements.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    map&
    operator=(
        std::initializer_list<value_type> _list
    )
    {
        map fresh(_list, this->m_tree.order(), this->get_allocator());

        this->m_tree.clear();
        this->m_tree.take_over(fresh.m_tree);

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // what a key finds
    // -------------------------------------------------------------------------

    /**
     * @brief Finds what a key finds, and makes it if the key is not there.
     *
     * @param[in] _key  the key.
     * @return what it finds.
     */
    RE_STD_CONSTEXPR_CPP20
    Mapped&
    operator[](
        const Key& _key
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            return m_try(this->m_tree.place_alone(_key),
                         _key)->second;
        #else
            const typename base::place where = this->m_tree.place_alone(_key);

            // no Mapped is made where there is one
            return (where.same != typename base::link())
                       ? iterator(where.same)->second
                       : this->m_fill_near(where,
                                           value_type(_key, Mapped()))->second;
        #endif
    }

    /**
     * @brief Finds what a key finds.
     *
     * @param[in] _key  the key.
     * @return what it finds.
     * @throws std::out_of_range if the key is not there.
     */
    RE_STD_CONSTEXPR_CPP20
    Mapped&
    at(
        const Key& _key
    )
    {
        return m_at(_key)->second;
    }

    /**
     * @brief Finds what a key finds.
     *
     * @param[in] _key  the key.
     * @return what it finds.
     * @throws std::out_of_range if the key is not there.
     */
    RE_STD_CONSTEXPR_CPP20
    const Mapped&
    at(
        const Key& _key
    ) const
    {
        return m_at(_key)->second;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Finds what a key finds, if there is any (C++29).
     *
     * @param[in] _key  the key.
     * @return an optional that refers to it, or nullopt.
     */
    RE_STD_CONSTEXPR_CPP20
    optional<Mapped&>
    lookup(
        const Key& _key
    )
    {
        const iterator found = this->find(_key);

        return (found == this->end())
                   ? optional<Mapped&>()
                   : optional<Mapped&>(found->second);
    }

    /**
     * @brief Finds what a key finds in a const map, if there is any (C++29).
     *
     * @param[in] _key  the key.
     * @return an optional that refers to it, or nullopt.
     */
    RE_STD_CONSTEXPR_CPP20
    optional<const Mapped&>
    lookup(
        const Key& _key
    ) const
    {
        const const_iterator found = this->find(_key);

        return (found == this->end())
                   ? optional<const Mapped&>()
                   : optional<const Mapped&>(found->second);
    }

    /**
     * @brief Finds what something finds that the order takes for a key, if
     *        there is any (C++29).
     *
     * @param[in] _key  what the order takes.
     * @return an optional that refers to what the first key finds that is equal
     *         to it, or nullopt.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent<Compare,
                                      Other,
                                      optional<Mapped&> >::type
    lookup(
        const Other& _key
    )
    {
        const iterator found = this->find(_key);

        return (found == this->end())
                   ? optional<Mapped&>()
                   : optional<Mapped&>(found->second);
    }

    /**
     * @brief Finds what something finds that the order takes for a key, in a
     *        const map, if there is any (C++29).
     *
     * @param[in] _key  what the order takes.
     * @return an optional that refers to what the first key finds that is equal
     *         to it, or nullopt.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent<Compare,
                                      Other,
                                      optional<const Mapped&> >::type
    lookup(
        const Other& _key
    ) const
    {
        const const_iterator found = this->find(_key);

        return (found == this->end())
                   ? optional<const Mapped&>()
                   : optional<const Mapped&>(found->second);
    }

    /**
     * @brief Finds what a key finds, and makes it if the key is not there, to
     *        where the key is moved then.
     *
     * @param[in,out] _key  the key.
     * @return what it finds.
     */
    RE_STD_CONSTEXPR_CPP20
    Mapped&
    operator[](
        Key&& _key
    )
    {
        return m_try(this->m_tree.place_alone(_key),
                     re_std::move(_key))->second;
    }

    // -------------------------------------------------------------------------
    // elements that come
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an element of a key and of what the other is made of, unless
     *        the key is there already. Then nothing is made, or moved from
     *        (C++17).
     *
     * @param[in] _key   the key.
     * @param[in] _args  what the other is made of.
     * @return an iterator to the element with the key, and whether it is new.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    pair<iterator, bool>
    try_emplace(
        const Key& _key,
        Args&&...  _args
    )
    {
        return m_try_done(this->m_tree.place_alone(_key),
                          _key,
                          re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Makes an element of a key, which is moved, and of what the other
     *        is made of, unless the key is there already (C++17).
     *
     * @param[in,out] _key   the key.
     * @param[in]     _args  what the other is made of.
     * @return an iterator to the element with the key, and whether it is new.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    pair<iterator, bool>
    try_emplace(
        Key&&     _key,
        Args&&... _args
    )
    {
        return m_try_done(this->m_tree.place_alone(_key),
                          re_std::move(_key),
                          re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Makes an element of a key and of what the other is made of, unless
     *        the key is there already, beginning with a guess at its place
     *        (C++17).
     *
     * @param[in] _near  the guess: the element before which it may be.
     * @param[in] _key   the key.
     * @param[in] _args  what the other is made of.
     * @return an iterator to the element with the key.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    iterator
    try_emplace(
        const_iterator _near,
        const Key&     _key,
        Args&&...      _args
    )
    {
        return m_try(this->m_tree.place_alone(_near.base(), _key),
                     _key,
                     re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Makes an element of a key, which is moved, and of what the other
     *        is made of, unless the key is there already, beginning with a
     *        guess at its place (C++17).
     *
     * @param[in]     _near  the guess: the element before which it may be.
     * @param[in,out] _key   the key.
     * @param[in]     _args  what the other is made of.
     * @return an iterator to the element with the key.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    iterator
    try_emplace(
        const_iterator _near,
        Key&&          _key,
        Args&&...      _args
    )
    {
        return m_try(this->m_tree.place_alone(_near.base(), _key),
                     re_std::move(_key),
                     re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Has a key find something, whether it is there already or not
     *        (C++17).
     *
     * @param[in] _key     the key.
     * @param[in] _mapped  what it is to find.
     * @return an iterator to the element with the key, and whether it is new.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    pair<iterator, bool>
    insert_or_assign(
        const Key& _key,
        Other&&    _mapped
    )
    {
        return m_assign_done(this->m_tree.place_alone(_key),
                             _key,
                             re_std::forward<Other>(_mapped));
    }

    /**
     * @brief Has a key find something, whether it is there already or not. If
     *        not, it is moved (C++17).
     *
     * @param[in,out] _key     the key.
     * @param[in]     _mapped  what it is to find.
     * @return an iterator to the element with the key, and whether it is new.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    pair<iterator, bool>
    insert_or_assign(
        Key&&   _key,
        Other&& _mapped
    )
    {
        return m_assign_done(this->m_tree.place_alone(_key),
                             re_std::move(_key),
                             re_std::forward<Other>(_mapped));
    }

    /**
     * @brief Has a key find something, whether it is there already or not,
     *        beginning with a guess at its place (C++17).
     *
     * @param[in] _near    the guess: the element before which it may be.
     * @param[in] _key     the key.
     * @param[in] _mapped  what it is to find.
     * @return an iterator to the element with the key.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert_or_assign(
        const_iterator _near,
        const Key&     _key,
        Other&&        _mapped
    )
    {
        return m_assign(this->m_tree.place_alone(_near.base(), _key),
                        _key,
                        re_std::forward<Other>(_mapped));
    }

    /**
     * @brief Has a key find something, whether it is there already or not,
     *        beginning with a guess at its place. If not, the key is moved
     *        (C++17).
     *
     * @param[in]     _near    the guess: the element before which it may be.
     * @param[in,out] _key     the key.
     * @param[in]     _mapped  what it is to find.
     * @return an iterator to the element with the key.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert_or_assign(
        const_iterator _near,
        Key&&          _key,
        Other&&        _mapped
    )
    {
        return m_assign(this->m_tree.place_alone(_near.base(), _key),
                        re_std::move(_key),
                        re_std::forward<Other>(_mapped));
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP26_OR_HIGHER

    // -------------------------------------------------------------------------
    // the same with what the order takes for a key
    // -------------------------------------------------------------------------

    /**
     * @brief Finds what something finds that the order takes for a key, and
     *        makes it, and a key of that, if none is there (C++26).
     *
     * @param[in] _key  what the order takes. A key that is made of it has to
     *                  come where it does.
     * @return what it finds.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent<Compare, Other, Mapped&>::type
    operator[](
        Other&& _key
    )
    {
        return m_try(this->m_tree.place_alone(_key),
                     re_std::forward<Other>(_key))->second;
    }

    /**
     * @brief Finds what something finds that the order takes for a key (C++26).
     *
     * @param[in] _key  what the order takes.
     * @return what the first key finds that is equal to it.
     * @throws std::out_of_range if there is none.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent<Compare, Other, Mapped&>::type
    at(
        const Other& _key
    )
    {
        return m_at(_key)->second;
    }

    /**
     * @brief Finds what something finds that the order takes for a key (C++26).
     *
     * @param[in] _key  what the order takes.
     * @return what the first key finds that is equal to it.
     * @throws std::out_of_range if there is none.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent<Compare, Other, const Mapped&>::type
    at(
        const Other& _key
    ) const
    {
        return m_at(_key)->second;
    }

    /**
     * @brief Makes an element of something that the order takes for a key, and
     *        of what the other is made of, unless there is one (C++26).
     *
     * @param[in] _key   what the order takes. A key that is made of it has to
     *                   come where it does.
     * @param[in] _args  what the other is made of.
     * @return an iterator to the element with the key, and whether it is new.
     */
    template<typename    Other,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent_key
    <
        Compare, Other&&, iterator, const_iterator, pair<iterator, bool>
    >::type
    try_emplace(
        Other&&   _key,
        Args&&... _args
    )
    {
        return m_try_done(this->m_tree.place_alone(_key),
                          re_std::forward<Other>(_key),
                          re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Makes an element of something that the order takes for a key, and
     *        of what the other is made of, unless there is one, beginning with
     *        a guess at its place (C++26).
     *
     * @param[in] _near  the guess: the element before which it may be.
     * @param[in] _key   what the order takes.
     * @param[in] _args  what the other is made of.
     * @return an iterator to the element with the key.
     */
    template<typename    Other,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent<Compare, Other, iterator>::type
    try_emplace(
        const_iterator _near,
        Other&&        _key,
        Args&&...      _args
    )
    {
        return m_try(this->m_tree.place_alone(_near.base(), _key),
                     re_std::forward<Other>(_key),
                     re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Has something that the order takes for a key find something else,
     *        whether there is such a key or not (C++26).
     *
     * @param[in] _key     what the order takes. A key that is made of it has to
     *                     come where it does.
     * @param[in] _mapped  what it is to find.
     * @return an iterator to the element with the key, and whether it is new.
     */
    template<typename Key2,
             typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent
    <
        Compare, Key2, pair<iterator, bool>
    >::type
    insert_or_assign(
        Key2&&  _key,
        Other&& _mapped
    )
    {
        return m_assign_done(this->m_tree.place_alone(_key),
                             re_std::forward<Key2>(_key),
                             re_std::forward<Other>(_mapped));
    }

    /**
     * @brief Has something that the order takes for a key find something else,
     *        whether there is such a key or not, beginning with a guess at its
     *        place (C++26).
     *
     * @param[in] _near    the guess: the element before which it may be.
     * @param[in] _key     what the order takes.
     * @param[in] _mapped  what it is to find.
     * @return an iterator to the element with the key.
     */
    template<typename Key2,
             typename Other>
    RE_STD_CONSTEXPR_CPP20
    typename internal::if_transparent<Compare, Key2, iterator>::type
    insert_or_assign(
        const_iterator _near,
        Key2&&         _key,
        Other&&        _mapped
    )
    {
        return m_assign(this->m_tree.place_alone(_near.base(), _key),
                        re_std::forward<Key2>(_key),
                        re_std::forward<Other>(_mapped));
    }

#endif  // RE_STD_LANG_IS_CPP26_OR_HIGHER

private:
    /**
     * @brief Finds an element that has to be there.
     *
     * @param[in] _key  the key, or what the order takes for one.
     * @return an iterator to it.
     * @throws std::out_of_range if it is not.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP20
    iterator
    m_at(
        const Other& _key
    ) const
    {
        const typename base::link found = this->m_tree.find(_key);

        if (found == this->m_tree.end())
        {
            internal::container_throw_out_of_range("re_std::map::at");
        }

        return iterator(found);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an element in its place, unless that is taken: a key of one
     *        thing, and what it finds of the others.
     *
     * @param[in] _where  the place.
     * @param[in] _key    what the key is made of.
     * @param[in] _args   what the other is made of.
     * @return an iterator to it, or to the one that is there.
     */
    template<typename    Other,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    iterator
    m_try(
        const typename base::place& _where,
        Other&&                     _key,
        Args&&...                   _args
    )
    {
        return this->m_fill_near(
            _where,
            piecewise_construct,
            re_std::forward_as_tuple(re_std::forward<Other>(_key)),
            re_std::forward_as_tuple(re_std::forward<Args>(_args)...));
    }

    /**
     * @brief Does the same, and says whether the element is new.
     *
     * @param[in] _where  the place.
     * @param[in] _key    what the key is made of.
     * @param[in] _args   what the other is made of.
     * @return an iterator to the element, and whether it is new.
     */
    template<typename    Other,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    pair<iterator, bool>
    m_try_done(
        const typename base::place& _where,
        Other&&                     _key,
        Args&&...                   _args
    )
    {
        return pair<iterator, bool>(
            m_try(_where,
                  re_std::forward<Other>(_key),
                  re_std::forward<Args>(_args)...),
            (_where.same == typename base::link()));
    }

    /**
     * @brief Makes an element in its place, or assigns to what is found by the
     *        one that is there.
     *
     * @param[in] _where   the place.
     * @param[in] _key     what the key is made of.
     * @param[in] _mapped  what it is to find.
     * @return an iterator to the element.
     */
    template<typename Key2,
             typename Other>
    RE_STD_CONSTEXPR_CPP20
    iterator
    m_assign(
        const typename base::place& _where,
        Key2&&                      _key,
        Other&&                     _mapped
    )
    {
        static_assert(is_assignable<Mapped&, Other&&>::value,
                      "re_std::map: insert_or_assign is given something that "
                      "can be assigned");

        if (_where.same == typename base::link())
        {
            return this->m_fill_near(_where,
                                     re_std::forward<Key2>(_key),
                                     re_std::forward<Other>(_mapped));
        }

        const iterator found(_where.same);

        found->second = re_std::forward<Other>(_mapped);

        return found;
    }

    /**
     * @brief Does the same, and says whether the element is new.
     *
     * @param[in] _where   the place.
     * @param[in] _key     what the key is made of.
     * @param[in] _mapped  what it is to find.
     * @return an iterator to the element, and whether it is new.
     */
    template<typename Key2,
             typename Other>
    RE_STD_CONSTEXPR_CPP20
    pair<iterator, bool>
    m_assign_done(
        const typename base::place& _where,
        Key2&&                      _key,
        Other&&                     _mapped
    )
    {
        return pair<iterator, bool>(
            m_assign(_where,
                     re_std::forward<Key2>(_key),
                     re_std::forward<Other>(_mapped)),
            (_where.same == typename base::link()));
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
};


//==============================================================================
// 2.  WHAT A MAP IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// map(Iterator, Iterator)
//   guide: of the pairs that the iterator reads.
template<typename Iterator,
         typename Element   = typename iterator_traits<Iterator>::value_type,
         typename Compare   = less<internal::pairs_key<Element> >,
         typename Allocator = allocator<internal::pairs_element<Element> >,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_order<Compare>,
         typename = internal::container_if_allocator<Allocator> >
map(
    Iterator,
    Iterator,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> map<internal::pairs_key<Element>,
           internal::pairs_mapped<Element>,
           Compare,
           Allocator>;

// map(Iterator, Iterator, Allocator)
//   guide: the same, with an allocator alone.
template<typename Iterator,
         typename Allocator,
         typename Element = typename iterator_traits<Iterator>::value_type,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
map(
    Iterator,
    Iterator,
    Allocator
)
    -> map<internal::pairs_key<Element>,
           internal::pairs_mapped<Element>,
           less<internal::pairs_key<Element> >,
           Allocator>;

// map(from_range, Range)
//   guide: of the pairs of the range.
template<typename Range,
         typename Element   = range_value_t<Range>,
         typename Compare   = less<internal::pairs_key<Element> >,
         typename Allocator = allocator<internal::pairs_element<Element> >,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
map(
    from_range_t,
    Range&&,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> map<internal::pairs_key<Element>,
           internal::pairs_mapped<Element>,
           Compare,
           Allocator>;

// map(from_range, Range, Allocator)
//   guide: the same, with an allocator alone.
template<typename Range,
         typename Allocator,
         typename Element = range_value_t<Range>,
         typename         = internal::container_if_allocator<Allocator> >
map(
    from_range_t,
    Range&&,
    Allocator
)
    -> map<internal::pairs_key<Element>,
           internal::pairs_mapped<Element>,
           less<internal::pairs_key<Element> >,
           Allocator>;

// map({ pair<Key, Mapped> ... })
//   guide: of the pairs of a list in braces.
template<typename Key,
         typename Mapped,
         typename Compare   = less<typename remove_const<Key>::type>,
         typename Allocator = allocator<pair<const Key, Mapped> >,
         typename           = internal::container_if_order<Compare>,
         typename           = internal::container_if_allocator<Allocator> >
map(
    std::initializer_list<pair<Key, Mapped> >,
    Compare   = Compare(),
    Allocator = Allocator()
)
    -> map<typename remove_const<Key>::type, Mapped, Compare, Allocator>;

// map({ pair<Key, Mapped> ... }, Allocator)
//   guide: the same, with an allocator alone.
template<typename Key,
         typename Mapped,
         typename Allocator,
         typename = internal::container_if_allocator<Allocator> >
map(
    std::initializer_list<pair<Key, Mapped> >,
    Allocator
)
    -> map<typename remove_const<Key>::type,
           Mapped,
           less<typename remove_const<Key>::type>,
           Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_MAP_HPP
