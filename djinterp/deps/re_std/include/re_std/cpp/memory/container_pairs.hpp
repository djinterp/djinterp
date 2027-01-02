/*******************************************************************************
* re_std [memory]                                            container_pairs.hpp
*
* What the containers that find something by a key have in common:
*   internal::ordered_pairs is an ordered container whose elements are pairs of
* a key and what is found by it. map and multimap derive from it, and what they
* add is little; most of what they have is internal::ordered_container's, in
* ./container_ordered.hpp, which set and multiset have too.
*
*   A KEY IS READ BEFORE A PAIR IS MADE wherever it can be: where a pair is made
* of another whose first is a key, or of a key and something else, nothing is
* made if the key is there already and may be there only once.
*
*   A HANDLE HAS THE KEY AND THE OTHER APART: key() and mapped(). While no
* container has the element its key can be changed.
*
* HOW TO USE
* ----------
*   Include the header of a container, such as ../map/map.hpp, instead. Nothing
* in this header is for a program by itself.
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
* path:      /include/re_std/cpp/memory/container_pairs.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE KEY OF A PAIR
    -----------------
2.  THE HANDLE OF A PAIR
    --------------------
3.  WHAT A CONTAINER IS DEDUCED FROM
    --------------------------------
4.  THE CONTAINER
    -------------
*/

#ifndef RE_STD_MEMORY_CONTAINER_PAIRS_HPP
#define RE_STD_MEMORY_CONTAINER_PAIRS_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../type_traits/remove_const.hpp"  // remove_const
#include "../utility/pair.hpp"              // pair
#include "./container_ordered.hpp"          // ordered_container

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../type_traits/enable_if.hpp"         // enable_if
    #include "../type_traits/false_type.hpp"        // false_type
    #include "../type_traits/is_constructible.hpp"  // is_constructible
    #include "../type_traits/is_same.hpp"           // is_same
    #include "../type_traits/remove_cvref.hpp"      // remove_cvref
    #include "../utility/forward.hpp"               // forward
    #include "./container_handle.hpp"               // node_handle
    #include "./container_tree.hpp"                 // tree_links
    #include "./uses_allocator.hpp"                 // uses_allocator
#endif

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    // re_std
    #include "../tuple/tuple_element.hpp"  // tuple_element
    #include "../type_traits/void_t.hpp"   // void_t
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/is_constant_evaluated.hpp"  // the function
    #include "../type_traits/is_copy_constructible.hpp"  // the trait
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE KEY OF A PAIR
//==============================================================================

    // key_first
    //   struct: finds the key of an element that is a pair of it and something
    // else, or of what such a pair is to be made of.
    struct key_first
    {
        // key
        //   trait: the type of the key.
        template<typename Type>
        struct key
        {
            // type
            //   type: that of the pair's first.
            typedef typename remove_const<typename Type::first_type>::type type;
        };

        /**
         * @brief Gives the key.
         *
         * @param[in] _element  a pair.
         * @return its first.
         */
        template<typename Type>
        static RE_STD_CONSTEXPR
        const typename Type::first_type&
        of(
            const Type& _element
        ) RE_STD_NOEXCEPT
        {
            return _element.first;
        }

        /**
         * @brief Gives the key.
         *
         * @param[in] _key  the key, which is given apart from the other.
         * @return it.
         */
        template<typename Key,
                 typename Other>
        static RE_STD_CONSTEXPR
        const Key&
        of(
            const Key& _key,
            const Other&
        ) RE_STD_NOEXCEPT
        {
            return _key;
        }
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // pair_has_key
    //   trait: whether something is a pair whose first is a Key: not in
    // general.
    template<typename Key,
             typename Type>
    struct pair_has_key
        : false_type
    {};

    // pair_has_key<Key, pair<First, Second> >
    //   trait: it is a pair, and may be.
    template<typename Key,
             typename First,
             typename Second>
    struct pair_has_key<Key, pair<First, Second> >
        : is_same<typename remove_cvref<First>::type, Key>
    {};

    // key_is_given<key_first, Key, Arg>
    //   trait: a key can be read from a pair that has one.
    template<typename Key,
             typename Arg>
    struct key_is_given<key_first, Key, Arg>
        : pair_has_key<Key, typename remove_cvref<Arg>::type>
    {};

    // key_is_given<key_first, Key, First, Second>
    //   trait: or it is given by itself.
    template<typename Key,
             typename First,
             typename Second>
    struct key_is_given<key_first, Key, First, Second>
        : is_same<typename remove_cvref<First>::type, Key>
    {};


//==============================================================================
// 2.  THE HANDLE OF A PAIR
//==============================================================================

    // map_handle
    //   class: the handle of a container whose elements are pairs of a key and
    // something else.
    template<typename Key,
             typename Mapped,
             typename Allocator,
             template<typename> class Links>
    class map_handle
        : public node_handle<pair<const Key, Mapped>, Allocator, Links>
    {
    public:
        // key_type, mapped_type
        //   type: Key and Mapped.
        typedef Key    key_type;
        typedef Mapped mapped_type;

        /**
         * @brief Gives the key, which can be changed as long as no container
         *        has it.
         *
         * @return it.
         * @pre    There is an element.
         * @note   In a constant expression a key cannot be changed, and this
         *         is no such expression, as with std's.
         */
        key_type&
        key() const
        {
            return const_cast<key_type&>(this->m_element().first);
        }

        /**
         * @brief Gives what the key finds.
         *
         * @return it.
         * @pre    There is an element.
         */
        RE_STD_CONSTEXPR_CPP20
        mapped_type&
        mapped() const
        {
            return this->m_element().second;
        }

        /**
         * @brief Exchanges the elements of two handles.
         *
         * @param[in,out] _left   one.
         * @param[in,out] _right  the other.
         */
        friend RE_STD_CONSTEXPR_CPP20
        void
        swap(
            map_handle& _left,
            map_handle& _right
        ) RE_STD_NOEXCEPT_IF(noexcept(_left.swap(_right)))
        {
            _left.swap(_right);

            return;
        }
    };

    // ordered_handle<key_first, pair<const Key, Mapped>, Allocator>
    //   trait: the handle of such a pair.
    template<typename Key,
             typename Mapped,
             typename Allocator>
    struct ordered_handle<key_first, pair<const Key, Mapped>, Allocator>
    {
        // type
        //   type: it.
        typedef map_handle<Key, Mapped, Allocator, tree_links> type;
    };

    // ordered_mover<Nodes, key_first>
    //   struct: makes a pair of another by a move, in a node. The key is moved
    // too, though it is const, for nobody will read it any more; so what can
    // only be moved may be a key.
    template<typename Nodes>
    struct ordered_mover<Nodes, key_first>
    {
        /**
         * @brief Makes it.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _element    the other pair.
         * @return the link to the new one.
         */
        template<typename Key,
                 typename Mapped>
        RE_STD_CONSTEXPR_CPP20
        typename Nodes::link
        operator()(
            typename Nodes::node_allocator& _allocator,
            pair<const Key, Mapped>&        _element
        ) const
        {
        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // in a constant expression nothing changes that is const
            if constexpr (is_copy_constructible<Key>::value)
            {
                if (re_std::is_constant_evaluated())
                {
                    return Nodes::make(_allocator,
                                       _element.first,
                                       static_cast<Mapped&&>(_element.second));
                }
            }
        #endif

            return Nodes::make(_allocator,
                               const_cast<Key&&>(_element.first),
                               static_cast<Mapped&&>(_element.second));
        }
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  WHAT A CONTAINER IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // tuple_parts
    //   trait: the two types of a tuple of two: there are none in general.
    template<typename Type,
             typename = void>
    struct tuple_parts
    {};

    // tuple_parts<Type, void_t<element 0, element 1> >
    //   trait: it is one.
    template<typename Type>
    struct tuple_parts
    <
        Type,
        void_t<typename tuple_element<0, Type>::type,
               typename tuple_element<1, Type>::type>
    >
    {
        // first, second
        //   type: the types of the two.
        typedef typename tuple_element<0, Type>::type first;
        typedef typename tuple_element<1, Type>::type second;
    };

    // pair_parts
    //   trait: the two types of an element that is as a pair is, which a tuple
    // of two may be.
    template<typename Type,
             typename = void>
    struct pair_parts
        : tuple_parts<Type>
    {};

    // pair_parts<Type, void_t<first_type, second_type> >
    //   trait: the same of what says so, as std's pair does too.
    template<typename Type>
    struct pair_parts
    <
        Type,
        void_t<typename Type::first_type, typename Type::second_type>
    >
    {
        // first, second
        //   type: the types of the two.
        typedef typename Type::first_type  first;
        typedef typename Type::second_type second;
    };

    // pairs_key, pairs_mapped, pairs_element
    //   type: the key that a container has of such an element, what it finds,
    // and the element that it makes of both.
    template<typename Type>
    using pairs_key =
        typename remove_const<typename pair_parts<Type>::first>::type;

    template<typename Type>
    using pairs_mapped = typename pair_parts<Type>::second;

    template<typename Type>
    using pairs_element = pair<const typename pair_parts<Type>::first,
                               typename pair_parts<Type>::second>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 4.  THE CONTAINER
//==============================================================================

    // ordered_pairs
    //   class: pairs of a Key and a Mapped, in the order that Compare gives the
    // keys. IsUnique says whether each key is there once.
    template<typename Key,
             typename Mapped,
             typename Compare,
             typename Allocator,
             bool     IsUnique>
    class ordered_pairs
        : public ordered_container
          <
              Key, pair<const Key, Mapped>, key_first, Compare, Allocator,
              IsUnique
          >
    {
        typedef ordered_container
                <
                    Key, pair<const Key, Mapped>, key_first, Compare,
                    Allocator, IsUnique
                > base;

    public:
        // mapped_type
        //   type: Mapped.
        typedef Mapped mapped_type;

        // value_compare
        //   class: the order of the elements, which is that of their keys.
        class value_compare
        {
            friend class ordered_pairs;

        public:
            // result_type, first_argument_type, second_argument_type
            //   type: what it gives and takes. std has them to C++17.
            typedef bool                      result_type;
            typedef typename base::value_type first_argument_type;
            typedef typename base::value_type second_argument_type;

            /**
             * @brief Tests whether an element comes before another.
             *
             * @param[in] _left   the one.
             * @param[in] _right  the other.
             * @return true when it does.
             */
            RE_STD_CONSTEXPR_CPP20
            bool
            operator()(
                const typename base::value_type& _left,
                const typename base::value_type& _right
            ) const
            {
                return comp(_left.first,
                            _right.first);
            }

        protected:
            // comp
            //   the order of the keys.
            Compare comp;

            /**
             * @brief Makes the order of the elements of that of the keys.
             *
             * @param[in] _order  the order of the keys.
             */
            RE_STD_CONSTEXPR_CPP20
            value_compare(
                Compare _order
            )
                : comp(_order)
            {}
        };

        /**
         * @brief Gives the order of the elements.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        value_compare
        value_comp() const
        {
            return value_compare(this->m_tree.order());
        }

        using base::insert;

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Puts an element in that is made of something else, such as a
         *        pair of other types.
         *
         * @param[in] _other  what of.
         * @return as for a copy.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename enable_if
        <
            is_constructible<typename base::value_type, Other&&>::value,
            typename base::inserted
        >::type
        insert(
            Other&& _other
        )
        {
            return this->emplace(re_std::forward<Other>(_other));
        }

        /**
         * @brief Puts an element in that is made of something else, beginning
         *        with a guess at its place.
         *
         * @param[in] _near   the guess: the element before which it may be.
         * @param[in] _other  what of.
         * @return an iterator to it, or to the one that has its key already.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename enable_if
        <
            is_constructible<typename base::value_type, Other&&>::value,
            typename base::iterator
        >::type
        insert(
            typename base::const_iterator _near,
            Other&&                       _other
        )
        {
            return this->emplace_hint(_near,
                                      re_std::forward<Other>(_other));
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    protected:
        /**
         * @brief Makes a container without elements.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_pairs()
            : base()
        {}

        /**
         * @brief Makes a container without elements.
         *
         * @param[in] _order      the order.
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_pairs(
            const Compare&   _order,
            const Allocator& _allocator
        )
            : base(_order,
                   _allocator)
        {}

        /**
         * @brief Copies a container, with an allocator of its own.
         *
         * @param[in] _other      the other.
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_pairs(
            const ordered_pairs& _other,
            const Allocator&     _allocator
        )
            : base(static_cast<const base&>(_other),
                   _allocator)
        {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        ordered_pairs(const ordered_pairs&) = default;
        ordered_pairs(ordered_pairs&&)      = default;

        /**
         * @brief Takes the elements of a container; where the allocators differ
         *        each is moved.
         *
         * @param[in,out] _other      the other.
         * @param[in]     _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_pairs(
            ordered_pairs&&  _other,
            const Allocator& _allocator
        )
            : base(static_cast<base&&>(_other),
                   _allocator)
        {}

        ordered_pairs& operator=(const ordered_pairs&) = default;
        ordered_pairs& operator=(ordered_pairs&&)      = default;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
    };

}  // internal

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// uses_allocator<map_handle<Key, Mapped, Allocator, Links>, Any>
//   trait: false: a handle has an allocator, and is given none.
template<typename Key,
         typename Mapped,
         typename Allocator,
         template<typename> class Links,
         typename Any>
struct uses_allocator<internal::map_handle<Key, Mapped, Allocator, Links>, Any>
    : false_type
{};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_MEMORY_CONTAINER_PAIRS_HPP
