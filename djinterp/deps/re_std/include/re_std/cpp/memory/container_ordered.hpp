/*******************************************************************************
* re_std [memory]                                          container_ordered.hpp
*
* What the containers that keep an order have in common:
*   internal::ordered_container has the members of set and multiset, but for
* their constructors. They derive from it, and what they add is little. It asks
* for a KeyOf, which finds the key of an element, so that elements may be more
* than keys.
*
*   AN ELEMENT NEVER MOVES. An iterator, a pointer or a reference to one is good
* until that element is erased, also when it goes to another container by merge
* or by a node handle.
*
*   ONE ELEMENT GOES IN OR IT DOES NOT. If the order throws, or the element, or
* if there is no room, a member that puts one in leaves the container as it was;
* one that puts in several leaves those that are in. An assignment that throws
* leaves the container as it was.
*
*   THE ORDER MAY TAKE MORE THAN KEYS. Where it has a type is_transparent, as
* less<void> has, the members that find something take whatever it takes, and
* make no key of it. erase and extract do so from C++23, and insert from C++26,
* as std's: at a lower level they make a key first, and where the order finds
* two keys equal to one thing that is not the same.
*
* HOW TO USE
* ----------
*   Include the header of a container, such as ../set/set.hpp, instead. Nothing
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
* path:      /include/re_std/cpp/memory/container_ordered.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A MEMBER TAKES
    -------------------
2.  ONE OF EACH KEY, OR MANY
    ------------------------
3.  THE CONTAINER
    -------------
*/

#ifndef RE_STD_MEMORY_CONTAINER_ORDERED_HPP
#define RE_STD_MEMORY_CONTAINER_ORDERED_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
#include "../type_traits/conditional.hpp"    // conditional
#include "../type_traits/enable_if.hpp"      // enable_if
#include "../type_traits/is_same.hpp"        // is_same
#include "../utility/pair.hpp"               // pair
#include "../utility/swap.hpp"               // swap
#include "./addressof.hpp"                   // addressof
#include "./container_memory.hpp"            // container_memory, _follow ...
#include "./container_nodes.hpp"             // node_keeper
#include "./container_tree.hpp"              // ordered_tree, tree_iterator

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../ranges/ranges_access.hpp"        // begin, end
    #include "../type_traits/false_type.hpp"      // false_type
    #include "../type_traits/is_convertible.hpp"  // is_convertible
    #include "../type_traits/is_nothrow_copy_constructible.hpp"  // the trait
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../type_traits/is_nothrow_move_assignable.hpp"  // the trait
    #include "../type_traits/is_nothrow_swappable.hpp"  // the trait
    #include "../type_traits/remove_cv.hpp"       // remove_cv
    #include "../type_traits/remove_cvref.hpp"    // remove_cvref
    #include "../type_traits/true_type.hpp"       // true_type
    #include "../utility/forward.hpp"             // forward
    #include "../utility/move.hpp"                // move
    #include "./container_handle.hpp"             // set_handle, insert_return
    // std
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT A MEMBER TAKES
//==============================================================================

    // order_is_transparent
    //   trait: whether an order has a type is_transparent, whatever that is.
    template<typename Compare>
    struct order_is_transparent
    {
    private:
        // yes, no
        //   types: two sizes to tell apart.
        typedef char yes;
        struct no { char room[2]; };

        // any
        //   struct: makes a pointer possible of what may be no object.
        template<typename Type>
        struct any {};

        // chosen where it has the type, and where it has not
        template<typename Order>
        static yes test(any<typename Order::is_transparent>*);
        template<typename Order>
        static no  test(...);

    public:
        // value
        //   constant: whether it has.
        static const bool value =
            (sizeof(test<Compare>(RE_STD_NULLPTR)) == sizeof(yes));
    };

    // if_transparent
    //   trait: Result where the order takes more than keys, and nothing
    // elsewhere. Other is what a member is given, so that the member is there
    // or not each time it is called.
    template<typename Compare,
             typename Other,
             typename Result>
    struct if_transparent
        : enable_if<order_is_transparent<Compare>::value, Result>
    {};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // if_transparent_key
    //   trait: the same, where Other is no iterator of the container either.
    template<typename Compare,
             typename Other,
             typename Iterator,
             typename ConstIterator,
             typename Result>
    struct if_transparent_key
        : enable_if
          <
              ( (order_is_transparent<Compare>::value)     &&
                (!is_convertible<Other, Iterator>::value)  &&
                (!is_convertible<Other, ConstIterator>::value) ),
              Result
          >
    {};

    // key_is_given
    //   trait: whether a key can be read from what an element is to be made of,
    // before it is made: not in general.
    template<typename    KeyOf,
             typename    Key,
             typename... Args>
    struct key_is_given
        : false_type
    {};

    // key_is_given<key_whole, Key, Arg>
    //   trait: it can, if a key is all there is.
    template<typename Key,
             typename Arg>
    struct key_is_given<key_whole, Key, Arg>
        : is_same<typename remove_cvref<Arg>::type, Key>
    {};

    // ordered_handle
    //   trait: the handle of an element: where that is a key, one that gives it
    // as a whole.
    template<typename KeyOf,
             typename Type,
             typename Allocator>
    struct ordered_handle
    {
        // type
        //   type: it.
        typedef set_handle<Type, Allocator, tree_links> type;
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // ordered_no_iterator
    //   class: takes the place of an iterator in a member that a container does
    // not have, since its two kinds of iterator are one. There is none.
    template<typename Iterator>
    class ordered_no_iterator
        : public Iterator
    {
        ordered_no_iterator();
    };


//==============================================================================
// 2.  ONE OF EACH KEY, OR MANY
//==============================================================================

    // ordered_way
    //   struct: how a container goes about a new element, if each key is there
    // once.
    template<bool IsUnique>
    struct ordered_way
    {
        // result
        //   trait: what insert gives: where the element is, and whether it is
        // new.
        template<typename Iterator>
        struct result
        {
            // type
            //   type: a pair of the two.
            typedef pair<Iterator, bool> type;
        };

        /**
         * @brief Finds the place of a key.
         *
         * @param[in] _tree  the elements.
         * @param[in] _key   the key.
         * @return the place, or the element that has the key.
         */
        template<typename Tree,
                 typename Key>
        static RE_STD_CONSTEXPR_CPP20
        typename Tree::place
        place(
            const Tree& _tree,
            const Key&  _key
        )
        {
            return _tree.place_alone(_key);
        }

        /**
         * @brief Finds the place of a key, beginning with a guess.
         *
         * @param[in] _tree  the elements.
         * @param[in] _near  the guess: the one it is to be before.
         * @param[in] _key   the key.
         * @return the place, or the element that has the key.
         */
        template<typename Tree,
                 typename Key>
        static RE_STD_CONSTEXPR_CPP20
        typename Tree::place
        place(
            const Tree&         _tree,
            typename Tree::link _near,
            const Key&          _key
        )
        {
            return _tree.place_alone(_near,
                                     _key);
        }

        /**
         * @brief Finds all elements with a key: there is one at most.
         *
         * @param[in]  _tree   the elements.
         * @param[in]  _key    the key.
         * @param[out] _first  the link to it, or to the one that would be after
         *                     it.
         * @param[out] _last   the link to the one after it, or to the end.
         */
        template<typename Tree,
                 typename Key>
        static RE_STD_CONSTEXPR_CPP20
        void
        find_all(
            const Tree&          _tree,
            const Key&           _key,
            typename Tree::link& _first,
            typename Tree::link& _last
        )
        {
            _first = _tree.lower(_key);
            _last  = ( (_first == _tree.end()) ||
                       (_tree.is_after(_first, _key)) )
                         ? _first
                         : internal::tree_step(_first, 1);

            return;
        }

        /**
         * @brief Gives what insert gives.
         *
         * @param[in] _at      the element.
         * @param[in] _is_new  whether it is new.
         * @return both.
         */
        template<typename Iterator>
        static RE_STD_CONSTEXPR_CPP20
        pair<Iterator, bool>
        done(
            Iterator _at,
            bool     _is_new
        )
        {
            return pair<Iterator, bool>(_at, _is_new);
        }

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            // taken
            //   trait: what insert gives of a handle: the same, and the handle,
            // if the container does not take its element.
            template<typename Iterator,
                     typename Handle>
            struct taken
            {
                // type
                //   type: all three.
                typedef insert_return<Iterator, Handle> type;
            };

            /**
             * @brief Gives what insert gives of a handle.
             *
             * @param[in]     _at      where the element is, or the end.
             * @param[in]     _is_new  whether the container took it.
             * @param[in,out] _handle  the handle, with what it has still.
             * @return all three.
             */
            template<typename Iterator,
                     typename Handle>
            static RE_STD_CONSTEXPR_CPP20
            insert_return<Iterator, Handle>
            done(
                Iterator _at,
                bool     _is_new,
                Handle&  _handle
            )
            {
                return insert_return<Iterator, Handle>{
                    _at,
                    _is_new,
                    re_std::move(_handle) };
            }
        #endif
    };

    // ordered_way<false>
    //   struct: the same, if a key may be there many times: a new element goes
    // after those that have its key.
    template<>
    struct ordered_way<false>
    {
        // result
        //   trait: what insert gives: where the element is.
        template<typename Iterator>
        struct result
        {
            // type
            //   type: the iterator.
            typedef Iterator type;
        };

        /**
         * @brief Finds the place of a key.
         *
         * @param[in] _tree  the elements.
         * @param[in] _key   the key.
         * @return the place.
         */
        template<typename Tree,
                 typename Key>
        static RE_STD_CONSTEXPR_CPP20
        typename Tree::place
        place(
            const Tree& _tree,
            const Key&  _key
        )
        {
            return _tree.place_among(_key);
        }

        /**
         * @brief Finds the place of a key, as close to a guess as can be.
         *
         * @param[in] _tree  the elements.
         * @param[in] _near  the guess: the one it is to be before.
         * @param[in] _key   the key.
         * @return the place.
         */
        template<typename Tree,
                 typename Key>
        static RE_STD_CONSTEXPR_CPP20
        typename Tree::place
        place(
            const Tree&         _tree,
            typename Tree::link _near,
            const Key&          _key
        )
        {
            return _tree.place_among(_near,
                                     _key);
        }

        /**
         * @brief Finds all elements with a key.
         *
         * @param[in]  _tree   the elements.
         * @param[in]  _key    the key.
         * @param[out] _first  the link to the first of them, or to the one that
         *                     would be after them.
         * @param[out] _last   the link to the one after them, or to the end.
         */
        template<typename Tree,
                 typename Key>
        static RE_STD_CONSTEXPR_CPP20
        void
        find_all(
            const Tree&          _tree,
            const Key&           _key,
            typename Tree::link& _first,
            typename Tree::link& _last
        )
        {
            _tree.find_all(_key,
                           _first,
                           _last);

            return;
        }

        /**
         * @brief Gives what insert gives.
         *
         * @param[in] _at  the element.
         * @return it.
         */
        template<typename Iterator>
        static RE_STD_CONSTEXPR_CPP20
        Iterator
        done(
            Iterator _at,
            bool
        )
        {
            return _at;
        }

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            // taken
            //   trait: what insert gives of a handle: where the element is.
            template<typename Iterator,
                     typename Handle>
            struct taken
            {
                // type
                //   type: the iterator.
                typedef Iterator type;
            };

            /**
             * @brief Gives what insert gives of a handle.
             *
             * @param[in] _at  where the element is, or the end.
             * @return it.
             */
            template<typename Iterator,
                     typename Handle>
            static RE_STD_CONSTEXPR_CPP20
            Iterator
            done(
                Iterator _at,
                bool,
                Handle&
            )
            {
                return _at;
            }
        #endif
    };

    // ordered_copier
    //   struct: makes an element's copy, in a node.
    template<typename Nodes>
    struct ordered_copier
    {
        /**
         * @brief Makes it.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _element    the element.
         * @return the link to the copy.
         */
        template<typename Type>
        RE_STD_CONSTEXPR_CPP20
        typename Nodes::link
        operator()(
            typename Nodes::node_allocator& _allocator,
            const Type&                     _element
        ) const
        {
            return Nodes::make(_allocator,
                               _element);
        }
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // ordered_mover
    //   struct: makes an element of another by a move, in a node.
    template<typename Nodes,
             typename KeyOf>
    struct ordered_mover
    {
        /**
         * @brief Makes it.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _element    the other element.
         * @return the link to the new one.
         */
        template<typename Type>
        RE_STD_CONSTEXPR_CPP20
        typename Nodes::link
        operator()(
            typename Nodes::node_allocator& _allocator,
            Type&                           _element
        ) const
        {
            return Nodes::make(_allocator,
                               re_std::move(_element));
        }
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  THE CONTAINER
//==============================================================================

    // ordered_container
    //   class: elements of a Type in the order that Compare gives their keys.
    // KeyOf finds the key of an element, and IsUnique says whether each key is
    // there once. Allocator gives the rooms, one for each element.
    template<typename Key,
             typename Type,
             typename KeyOf,
             typename Compare,
             typename Allocator,
             bool     IsUnique>
    class ordered_container
    {
        // the same with another order, and with many of a key or one, has the
        // same nodes: merge takes them
        template<typename OtherKey,
                 typename OtherType,
                 typename OtherKeyOf,
                 typename OtherCompare,
                 typename OtherAllocator,
                 bool     OtherIsUnique>
        friend class ordered_container;

        typedef container_memory<Allocator>   memory;
        typedef ordered_way<IsUnique>         way;
        typedef is_same<KeyOf, key_whole>     is_key;

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            static_assert(is_same<typename remove_cv<Type>::type, Type>::value,
                          "re_std: the elements of an ordered container are "
                          "not const or volatile");
            static_assert(is_same<typename memory::traits::value_type,
                                  Type>::value,
                          "re_std: the allocator of an ordered container is "
                          "one of its elements");
        #endif

    protected:
        // tree, nodes, link, node_allocator, void_pointer, place
        //   type: the elements, what they are in, and where one is to go.
        typedef ordered_tree<Type, KeyOf, Compare, Allocator> tree;
        typedef typename tree::nodes                          nodes;
        typedef typename tree::link                           link;
        typedef typename tree::node_allocator                 node_allocator;
        typedef typename tree::void_pointer                   void_pointer;
        typedef typename tree::place                          place;

    public:
        // ---------------------------------------------------------------------
        // member types
        // ---------------------------------------------------------------------

        // key_type
        //   type: Key.
        typedef Key key_type;

        // value_type
        //   type: Type, the element.
        typedef Type value_type;

        // key_compare
        //   type: Compare, the order of the keys.
        typedef Compare key_compare;

        // allocator_type
        //   type: Allocator.
        typedef Allocator allocator_type;

        // size_type
        //   type: the allocator's count of elements.
        typedef typename tree::size_type size_type;

        // difference_type
        //   type: the places from one element to another.
        typedef typename memory::difference_type difference_type;

        // reference
        //   type: Type&.
        typedef Type& reference;

        // const_reference
        //   type: const Type&.
        typedef const Type& const_reference;

        // pointer
        //   type: what the allocator gives.
        typedef typename memory::pointer pointer;

        // const_pointer
        //   type: the same, to const.
        typedef typename memory::const_pointer const_pointer;

        // const_iterator
        //   type: an iterator that reads.
        typedef tree_iterator<const Type, void_pointer, difference_type>
            const_iterator;

        // iterator
        //   type: an iterator that writes; or the same as const_iterator, where
        // the elements are keys, which nobody may change.
        typedef typename conditional
        <
            is_key::value,
            const_iterator,
            tree_iterator<Type, void_pointer, difference_type>
        >::type iterator;

        // reverse_iterator
        //   type: the same, from the end.
        typedef re_std::reverse_iterator<iterator> reverse_iterator;

        // const_reverse_iterator
        //   type: one that reads, from the end.
        typedef re_std::reverse_iterator<const_iterator>
            const_reverse_iterator;

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            // node_type
            //   type: a handle of an element that no container has.
            typedef typename ordered_handle<KeyOf, Type, Allocator>::type
                node_type;
        #endif

    protected:
        // inserted
        //   type: what insert gives.
        typedef typename way::template result<iterator>::type inserted;

        // m_tree
        //   the elements, with the order and the allocator.
        tree m_tree;

        // ---------------------------------------------------------------------
        // construction, for the containers
        // ---------------------------------------------------------------------

        /**
         * @brief Makes a container without elements.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_container() RE_STD_NOEXCEPT_IF(
            (is_nothrow_default_constructible<Compare>::value) &&
            (is_nothrow_default_constructible<Allocator>::value))
            : m_tree()
        {}

        /**
         * @brief Makes a container without elements.
         *
         * @param[in] _order      the order.
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_container(
            const Compare&   _order,
            const Allocator& _allocator
        )
            : m_tree(_order,
                     node_allocator(_allocator))
        {}

        /**
         * @brief Copies a container.
         *
         * @param[in] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_container(
            const ordered_container& _other
        )
            : m_tree(_other.m_tree.order(),
                     container_memory<node_allocator>::for_copy(
                         _other.m_tree.memory()))
        {
            m_tree.copy_from(_other.m_tree,
                             ordered_copier<nodes>());
        }

        /**
         * @brief Copies a container, with an allocator of its own.
         *
         * @param[in] _other      the other.
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_container(
            const ordered_container& _other,
            const Allocator&         _allocator
        )
            : m_tree(_other.m_tree.order(),
                     node_allocator(_allocator))
        {
            m_tree.copy_from(_other.m_tree,
                             ordered_copier<nodes>());
        }

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER

            /**
             * @brief Takes the elements of a container, which has none
             *        afterwards, and copies its order.
             *
             * @param[in,out] _other  the other.
             */
            RE_STD_CONSTEXPR_CPP20
            ordered_container(
                ordered_container&& _other
            ) RE_STD_NOEXCEPT_IF(is_nothrow_copy_constructible<Compare>::value)
                : m_tree(re_std::move(_other.m_tree))
            {}

            /**
             * @brief Takes the elements of a container; where the allocators
             *        differ each is moved.
             *
             * @param[in,out] _other      the other.
             * @param[in]     _allocator  the allocator.
             */
            RE_STD_CONSTEXPR_CPP20
            ordered_container(
                ordered_container&& _other,
                const Allocator&    _allocator
            )
                : m_tree(_other.m_tree.order(),
                         node_allocator(_allocator))
            {
                m_take(_other.m_tree);
            }

        #endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Copies a container. If something throws, this one is as it
         *        was.
         *
         * @param[in] _other  the other.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_container&
        operator=(
            const ordered_container& _other
        )
        {
            typedef container_memory<node_allocator> node_memory;

            if (this == re_std::addressof(_other))
            {
                return *this;
            }

            tree fresh(_other.m_tree.order(),
                       node_memory::follows_copy ? _other.m_tree.memory()
                                                 : m_tree.memory());

            fresh.copy_from(_other.m_tree,
                            ordered_copier<nodes>());
            m_tree.order() = _other.m_tree.order();
            m_tree.clear();
            container_follow<node_memory::follows_copy>::copy(
                m_tree.memory(),
                _other.m_tree.memory());
            m_tree.take_over(fresh);

            return *this;
        }

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER

            /**
             * @brief Takes the elements of a container and its order; where the
             *        allocators differ and this one stays, each is moved.
             *
             * @param[in,out] _other  the other.
             * @return *this.
             */
            RE_STD_CONSTEXPR_CPP20
            ordered_container&
            operator=(
                ordered_container&& _other
            ) RE_STD_NOEXCEPT_IF(
                ( (memory::follows_move) ||
                  (memory::always_equal) ) &&
                (is_nothrow_move_assignable<Compare>::value))
            {
                typedef container_memory<node_allocator> node_memory;

                if (this == re_std::addressof(_other))
                {
                    return *this;
                }

                if ( (node_memory::follows_move)  ||
                     (node_memory::always_equal)  ||
                     (m_tree.memory() == _other.m_tree.memory()) )
                {
                    m_tree.order() = re_std::move(_other.m_tree.order());
                    m_tree.clear();
                    container_follow<node_memory::follows_move>::copy(
                        m_tree.memory(),
                        _other.m_tree.memory());
                    m_tree.take_over(_other.m_tree);
                }
                else
                {
                    ordered_container fresh(re_std::move(_other),
                                            get_allocator());

                    m_tree.order() = re_std::move(_other.m_tree.order());
                    m_tree.clear();
                    m_tree.take_over(fresh.m_tree);
                }

                return *this;
            }

        #endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    public:
        /**
         * @brief Gives the allocator.
         *
         * @return a copy of it.
         */
        RE_STD_CONSTEXPR_CPP20
        Allocator
        get_allocator() const RE_STD_NOEXCEPT
        {
            return Allocator(m_tree.memory());
        }

        /**
         * @brief Gives the order of the keys.
         *
         * @return a copy of it.
         */
        RE_STD_CONSTEXPR_CPP20
        key_compare
        key_comp() const
        {
            return m_tree.order();
        }

        // ---------------------------------------------------------------------
        // iterators
        // ---------------------------------------------------------------------

        /**
         * @brief Gives an iterator to the first element.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        begin() RE_STD_NOEXCEPT
        {
            return iterator(m_tree.first());
        }

        /**
         * @brief Gives an iterator to the first element.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_iterator
        begin() const RE_STD_NOEXCEPT
        {
            return const_iterator(m_tree.first());
        }

        /**
         * @brief Gives an iterator to the end.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        end() RE_STD_NOEXCEPT
        {
            return iterator(m_tree.end());
        }

        /**
         * @brief Gives an iterator to the end.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_iterator
        end() const RE_STD_NOEXCEPT
        {
            return const_iterator(m_tree.end());
        }

        /**
         * @brief Gives an iterator to the last element, that goes backwards.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        reverse_iterator
        rbegin() RE_STD_NOEXCEPT
        {
            return reverse_iterator(end());
        }

        /**
         * @brief Gives an iterator to the last element, that goes backwards.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_reverse_iterator
        rbegin() const RE_STD_NOEXCEPT
        {
            return const_reverse_iterator(end());
        }

        /**
         * @brief Gives an iterator to before the first element, that goes
         *        backwards.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        reverse_iterator
        rend() RE_STD_NOEXCEPT
        {
            return reverse_iterator(begin());
        }

        /**
         * @brief Gives an iterator to before the first element, that goes
         *        backwards.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_reverse_iterator
        rend() const RE_STD_NOEXCEPT
        {
            return const_reverse_iterator(begin());
        }

        /**
         * @brief Gives an iterator that reads, to the first element.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_iterator
        cbegin() const RE_STD_NOEXCEPT
        {
            return begin();
        }

        /**
         * @brief Gives an iterator that reads, to the end.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_iterator
        cend() const RE_STD_NOEXCEPT
        {
            return end();
        }

        /**
         * @brief Gives an iterator that reads, to the last element, that goes
         *        backwards.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_reverse_iterator
        crbegin() const RE_STD_NOEXCEPT
        {
            return rbegin();
        }

        /**
         * @brief Gives an iterator that reads, to before the first element,
         *        that goes backwards.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const_reverse_iterator
        crend() const RE_STD_NOEXCEPT
        {
            return rend();
        }

        // ---------------------------------------------------------------------
        // size
        // ---------------------------------------------------------------------

        /**
         * @brief Tests whether there is no element.
         *
         * @return true when there is none.
         */
        RE_STD_NODISCARD
        RE_STD_CONSTEXPR_CPP20
        bool
        empty() const RE_STD_NOEXCEPT
        {
            return (m_tree.count() == 0);
        }

        /**
         * @brief Gives the number of elements.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        size_type
        size() const RE_STD_NOEXCEPT
        {
            return m_tree.count();
        }

        /**
         * @brief Finds how many elements there can be.
         *
         * @return the count.
         */
        RE_STD_CONSTEXPR_CPP20
        size_type
        max_size() const RE_STD_NOEXCEPT
        {
            const size_type most  = static_cast<size_type>(
                container_memory<node_allocator>::most(m_tree.memory()));
            const size_type apart = static_cast<size_type>(-1) / 2;

            // the places from the first to the end are a difference_type
            return (most < apart) ? most : apart;
        }

        // ---------------------------------------------------------------------
        // elements that come
        // ---------------------------------------------------------------------

        /**
         * @brief Puts a copy of an element in.
         *
         * @param[in] _value  the element.
         * @return an iterator to it. Where each key is there once, a pair of
         *         that, or of one to the element that has the key already, and
         *         whether it was put in.
         */
        RE_STD_CONSTEXPR_CPP20
        inserted
        insert(
            const value_type& _value
        )
        {
            return m_fill(way::place(m_tree, KeyOf::of(_value)),
                          _value);
        }

        /**
         * @brief Puts a copy of an element in, beginning with a guess at its
         *        place.
         *
         * @param[in] _near   the guess: the element before which it may be.
         * @param[in] _value  the element.
         * @return an iterator to it, or to the one that has its key already.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        insert(
            const_iterator    _near,
            const value_type& _value
        )
        {
            return m_fill_near(
                way::place(m_tree, _near.base(), KeyOf::of(_value)),
                _value);
        }

        /**
         * @brief Puts copies in of what is from one iterator to another. If all
         *        are in order and after those that are there, each takes a
         *        single comparison or two.
         *
         * @param[in] _first  the first.
         * @param[in] _last   the end.
         */
        template<typename Iterator>
        RE_STD_CONSTEXPR_CPP20
        typename container_if_iterator<Iterator, void>::type
        insert(
            Iterator _first,
            Iterator _last
        )
        {
            m_insert_run(_first,
                         _last);

            return;
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Moves an element in.
         *
         * @param[in,out] _value  the element; it is left as it is if its key is
         *                        there already and may be there only once.
         * @return as for a copy.
         */
        RE_STD_CONSTEXPR_CPP20
        inserted
        insert(
            value_type&& _value
        )
        {
            return m_fill(way::place(m_tree, KeyOf::of(_value)),
                          re_std::move(_value));
        }

        /**
         * @brief Moves an element in, beginning with a guess at its place.
         *
         * @param[in]     _near   the guess: the element before which it may be.
         * @param[in,out] _value  the element.
         * @return an iterator to it, or to the one that has its key already.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        insert(
            const_iterator _near,
            value_type&&   _value
        )
        {
            return m_fill_near(
                way::place(m_tree, _near.base(), KeyOf::of(_value)),
                re_std::move(_value));
        }

        /**
         * @brief Puts copies in of the elements of a list in braces.
         *
         * @param[in] _list  the elements.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        insert(
            std::initializer_list<value_type> _list
        )
        {
            m_insert_run(_list.begin(),
                         _list.end());

            return;
        }

        /**
         * @brief Puts copies in of the elements of a range (C++23).
         *
         * @param[in] _range  the range.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP20
        typename container_if_range<Range, value_type, void>::type
        insert_range(
            Range&& _range
        )
        {
            m_insert_run(ranges::begin(_range),
                         ranges::end(_range));

            return;
        }

        /**
         * @brief Makes an element, and puts it in. If it is to be made of its
         *        key it is not made at all where the key is there already, and
         *        may be there only once.
         *
         * @param[in] _args  what of.
         * @return as for a copy.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        inserted
        emplace(
            Args&&... _args
        )
        {
            return m_emplace(key_is_given<KeyOf, Key, Args...>(),
                             re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Makes an element, and puts it in, beginning with a guess at
         *        its place.
         *
         * @param[in] _near  the guess: the element before which it may be.
         * @param[in] _args  what of.
         * @return an iterator to it, or to the one that has its key already.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        iterator
        emplace_hint(
            const_iterator _near,
            Args&&...      _args
        )
        {
            return m_emplace_near(_near.base(),
                                  key_is_given<KeyOf, Key, Args...>(),
                                  re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Takes the element of a handle, unless its key is there already
         *        and may be there only once.
         *
         * @param[in,out] _handle  the handle.
         * @return an iterator to the element, or the end if the handle has
         *         none. Where each key is there once, that is the position, or
         *         one to the element that has the key already; and with it come
         *         whether the container took the element, and a handle, which
         *         has it if not.
         */
        RE_STD_CONSTEXPR_CPP20
        typename way::template taken<iterator, node_type>::type
        insert(
            node_type&& _handle
        )
        {
            const link at = handle_access::at(_handle);

            if (at == link())
            {
                return way::done(end(),
                                 false,
                                 _handle);
            }

            // if the order throws the handle has its element still
            const place where = way::place(m_tree,
                                           KeyOf::of(nodes::value_at(at)));

            if (where.same != link())
            {
                return way::done(iterator(where.same),
                                 false,
                                 _handle);
            }

            m_tree.join(where,
                        handle_access::take(_handle));

            return way::done(iterator(at),
                             true,
                             _handle);
        }

        /**
         * @brief Takes the element of a handle, beginning with a guess at its
         *        place.
         *
         * @param[in]     _near    the guess: the element before which it may
         *                         be.
         * @param[in,out] _handle  the handle. It has its element still if the
         *                         key is there already and may be there only
         *                         once.
         * @return an iterator to the element, or to the one that has its key
         *         already; or the end, if the handle has none.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        insert(
            const_iterator _near,
            node_type&&    _handle
        )
        {
            const link at = handle_access::at(_handle);

            if (at == link())
            {
                return end();
            }

            const place where = way::place(m_tree,
                                           _near.base(),
                                           KeyOf::of(nodes::value_at(at)));

            return iterator((where.same != link())
                                ? where.same
                                : m_tree.join(where,
                                              handle_access::take(_handle)));
        }

        /**
         * @brief Takes the elements of another container, but for those whose
         *        keys are here already and may be here only once.
         *
         * @param[in,out] _source  the other; its allocator equals this one's.
         */
        template<typename OtherCompare,
                 bool     OtherIsUnique>
        RE_STD_CONSTEXPR_CPP20
        void
        merge(
            ordered_container<Key, Type, KeyOf, OtherCompare, Allocator,
                              OtherIsUnique>& _source
        )
        {
            if (static_cast<const void*>(this) ==
                static_cast<const void*>(re_std::addressof(_source)))
            {
                return;
            }

            for (link at = _source.m_tree.first();
                 at != _source.m_tree.end();)
            {
                const link goer = at;

                at = internal::tree_step(at,
                                         1);

                const place where =
                    way::place(m_tree,
                               KeyOf::of(nodes::value_at(goer)));

                if (where.same == link())
                {
                    m_tree.join(where,
                                _source.m_tree.part(goer));
                }
            }

            return;
        }

        /**
         * @brief Takes the elements of another container, but for those whose
         *        keys are here already and may be here only once.
         *
         * @param[in,out] _source  the other; its allocator equals this one's.
         */
        template<typename OtherCompare,
                 bool     OtherIsUnique>
        RE_STD_CONSTEXPR_CPP20
        void
        merge(
            ordered_container<Key, Type, KeyOf, OtherCompare, Allocator,
                              OtherIsUnique>&& _source
        )
        {
            merge(_source);

            return;
        }

        // ---------------------------------------------------------------------
        // elements that someone else gets
        // ---------------------------------------------------------------------

        /**
         * @brief Takes an element out, and gives it away.
         *
         * @param[in] _at  the element.
         * @return a handle that has it.
         */
        RE_STD_CONSTEXPR_CPP20
        node_type
        extract(
            const_iterator _at
        )
        {
            return handle_access::template make<node_type>(
                m_tree.part(_at.base()),
                m_tree.memory());
        }

        /**
         * @brief Takes the first element with a key out, and gives it away.
         *
         * @param[in] _key  the key.
         * @return a handle that has the element, or none if there is none.
         */
        RE_STD_CONSTEXPR_CPP20
        node_type
        extract(
            const key_type& _key
        )
        {
            return m_extract(m_tree.find(_key));
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

        /**
         * @brief Takes the first element out that the order finds equal to
         *        something, and gives it away (C++23).
         *
         * @param[in] _key  what the order takes for a key.
         * @return a handle that has the element, or none if there is none.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent_key
        <
            Compare, Other&&, iterator, const_iterator, node_type
        >::type
        extract(
            Other&& _key
        )
        {
            return m_extract(m_tree.find(_key));
        }

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

        // ---------------------------------------------------------------------
        // elements that go
        // ---------------------------------------------------------------------

        /**
         * @brief Destroys an element.
         *
         * @param[in] _at  the element.
         * @return an iterator to the next, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        erase(
            const_iterator _at
        )
        {
            const link next = internal::tree_step(_at.base(),
                                                  1);

            m_tree.drop(_at.base());

            return iterator(next);
        }

        /**
         * @brief Destroys an element. It is there where an iterator that writes
         *        is something else than one that reads, for a key may be one
         *        that can be made of either.
         *
         * @param[in] _at  the element.
         * @return an iterator to the next, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        erase(
            typename conditional
            <
                is_key::value,
                ordered_no_iterator<iterator>,
                iterator
            >::type _at
        )
        {
            return erase(const_iterator(_at));
        }

        /**
         * @brief Destroys the elements from one iterator to another.
         *
         * @param[in] _first  the first.
         * @param[in] _last   the one after the last, or the end.
         * @return an iterator to that one.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        erase(
            const_iterator _first,
            const_iterator _last
        )
        {
            m_drop(_first.base(),
                   _last.base());

            return iterator(_last.base());
        }

        /**
         * @brief Destroys all elements with a key.
         *
         * @param[in] _key  the key; it may be that of an element.
         * @return how many there were.
         */
        RE_STD_CONSTEXPR_CPP20
        size_type
        erase(
            const key_type& _key
        )
        {
            return m_erase(_key);
        }

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

        /**
         * @brief Destroys all elements that the order finds equal to something
         *        (C++23).
         *
         * @param[in] _key  what the order takes for a key.
         * @return how many there were.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent_key
        <
            Compare, Other&&, iterator, const_iterator, size_type
        >::type
        erase(
            Other&& _key
        )
        {
            return m_erase(_key);
        }

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

        /**
         * @brief Destroys all elements.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        clear() RE_STD_NOEXCEPT
        {
            m_tree.clear();

            return;
        }

        /**
         * @brief Swaps two containers, by exchanging what they hold, and their
         *        orders.
         *
         * @warning Where the allocators do not go with the elements they have
         *          to be equal, as std's have to.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap(
            ordered_container& _other
        ) RE_STD_NOEXCEPT_IF(
            (memory::always_equal) &&
            (is_nothrow_swappable<Compare>::value))
        {
            internal::swap_values(m_tree.order(),
                                  _other.m_tree.order());
            m_tree.swap_elements(_other.m_tree);
            container_follow<container_memory<node_allocator>::follows_swap>
                ::swap(m_tree.memory(),
                       _other.m_tree.memory());

            return;
        }

        // ---------------------------------------------------------------------
        // finding
        // ---------------------------------------------------------------------

        /**
         * @brief Finds an element by its key.
         *
         * @param[in] _key  the key.
         * @return an iterator to the first that has it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        find(
            const key_type& _key
        )
        {
            return iterator(m_tree.find(_key));
        }

        /**
         * @brief Finds an element by its key.
         *
         * @param[in] _key  the key.
         * @return an iterator to the first that has it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        const_iterator
        find(
            const key_type& _key
        ) const
        {
            return const_iterator(m_tree.find(_key));
        }

        /**
         * @brief Finds an element that the order finds equal to something
         *        (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to the first, or the end.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, iterator>::type
        find(
            const Other& _key
        )
        {
            return iterator(m_tree.find(_key));
        }

        /**
         * @brief Finds an element that the order finds equal to something
         *        (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to the first, or the end.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, const_iterator>::type
        find(
            const Other& _key
        ) const
        {
            return const_iterator(m_tree.find(_key));
        }

        /**
         * @brief Counts the elements with a key.
         *
         * @param[in] _key  the key.
         * @return how many there are.
         */
        RE_STD_CONSTEXPR_CPP20
        size_type
        count(
            const key_type& _key
        ) const
        {
            return m_count(_key);
        }

        /**
         * @brief Counts the elements that the order finds equal to something
         *        (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return how many there are.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, size_type>::type
        count(
            const Other& _key
        ) const
        {
            return m_count(_key);
        }

        /**
         * @brief Tests whether there is an element with a key (C++20).
         *
         * @param[in] _key  the key.
         * @return true when there is.
         */
        RE_STD_CONSTEXPR_CPP20
        bool
        contains(
            const key_type& _key
        ) const
        {
            return (m_tree.find(_key) != m_tree.end());
        }

        /**
         * @brief Tests whether there is an element that the order finds equal
         *        to something (C++20).
         *
         * @param[in] _key  what the order takes for a key.
         * @return true when there is.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, bool>::type
        contains(
            const Other& _key
        ) const
        {
            return (m_tree.find(_key) != m_tree.end());
        }

        /**
         * @brief Finds the first element that does not come before a key.
         *
         * @param[in] _key  the key.
         * @return an iterator to it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        lower_bound(
            const key_type& _key
        )
        {
            return iterator(m_tree.lower(_key));
        }

        /**
         * @brief Finds the first element that does not come before a key.
         *
         * @param[in] _key  the key.
         * @return an iterator to it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        const_iterator
        lower_bound(
            const key_type& _key
        ) const
        {
            return const_iterator(m_tree.lower(_key));
        }

        /**
         * @brief Finds the first element that does not come before something
         *        (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to it, or the end.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, iterator>::type
        lower_bound(
            const Other& _key
        )
        {
            return iterator(m_tree.lower(_key));
        }

        /**
         * @brief Finds the first element that does not come before something
         *        (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to it, or the end.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, const_iterator>::type
        lower_bound(
            const Other& _key
        ) const
        {
            return const_iterator(m_tree.lower(_key));
        }

        /**
         * @brief Finds the first element that comes after a key.
         *
         * @param[in] _key  the key.
         * @return an iterator to it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        iterator
        upper_bound(
            const key_type& _key
        )
        {
            return iterator(m_tree.upper(_key));
        }

        /**
         * @brief Finds the first element that comes after a key.
         *
         * @param[in] _key  the key.
         * @return an iterator to it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        const_iterator
        upper_bound(
            const key_type& _key
        ) const
        {
            return const_iterator(m_tree.upper(_key));
        }

        /**
         * @brief Finds the first element that comes after something (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to it, or the end.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, iterator>::type
        upper_bound(
            const Other& _key
        )
        {
            return iterator(m_tree.upper(_key));
        }

        /**
         * @brief Finds the first element that comes after something (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to it, or the end.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent<Compare, Other, const_iterator>::type
        upper_bound(
            const Other& _key
        ) const
        {
            return const_iterator(m_tree.upper(_key));
        }

        /**
         * @brief Finds all elements with a key.
         *
         * @param[in] _key  the key.
         * @return an iterator to the first of them, and one to the one after
         *         the last.
         */
        RE_STD_CONSTEXPR_CPP20
        pair<iterator, iterator>
        equal_range(
            const key_type& _key
        )
        {
            return m_range<iterator>(_key);
        }

        /**
         * @brief Finds all elements with a key.
         *
         * @param[in] _key  the key.
         * @return an iterator to the first of them, and one to the one after
         *         the last.
         */
        RE_STD_CONSTEXPR_CPP20
        pair<const_iterator, const_iterator>
        equal_range(
            const key_type& _key
        ) const
        {
            return m_range<const_iterator>(_key);
        }

        /**
         * @brief Finds all elements that the order finds equal to something
         *        (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to the first of them, and one to the one after
         *         the last.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent
        <
            Compare, Other, pair<iterator, iterator>
        >::type
        equal_range(
            const Other& _key
        )
        {
            return m_range<iterator>(_key);
        }

        /**
         * @brief Finds all elements that the order finds equal to something
         *        (C++14).
         *
         * @param[in] _key  what the order takes for a key.
         * @return an iterator to the first of them, and one to the one after
         *         the last.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        typename if_transparent
        <
            Compare, Other, pair<const_iterator, const_iterator>
        >::type
        equal_range(
            const Other& _key
        ) const
        {
            return m_range<const_iterator>(_key);
        }

    protected:
        // ---------------------------------------------------------------------
        // the work
        // ---------------------------------------------------------------------

        /**
         * @brief Puts copies in of what is from an iterator to an end.
         *
         * @param[in] _first  the first.
         * @param[in] _last   the end.
         */
        template<typename Iterator,
                 typename Sentinel>
        RE_STD_CONSTEXPR_CPP20
        void
        m_insert_run(
            Iterator _first,
            Sentinel _last
        )
        {
            // the end is a good guess for what is in order
            #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                for (; _first != _last; ++_first)
                {
                    emplace_hint(end(),
                                 *_first);
                }
            #else
                for (; _first != _last; ++_first)
                {
                    insert(end(),
                           *_first);
                }
            #endif

            return;
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Makes an element in its place, unless that is taken.
         *
         * @param[in] _where  the place.
         * @param[in] _args   what of.
         * @return what insert gives.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        inserted
        m_fill(
            const place& _where,
            Args&&...    _args
        )
        {
            return way::done(m_fill_near(_where,
                                         re_std::forward<Args>(_args)...),
                             (_where.same == link()));
        }

        /**
         * @brief Makes an element in its place, unless that is taken.
         *
         * @param[in] _where  the place.
         * @param[in] _args   what of.
         * @return an iterator to it, or to the one that is there.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        iterator
        m_fill_near(
            const place& _where,
            Args&&...    _args
        )
        {
            if (_where.same != link())
            {
                return iterator(_where.same);
            }

            return iterator(
                m_tree.join(_where,
                            nodes::make(m_tree.memory(),
                                        re_std::forward<Args>(_args)...)));
        }

        /**
         * @brief Makes an element and finds its place, in this order.
         *
         * @param[in] _args  what of.
         * @return what insert gives.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        inserted
        m_emplace(
            false_type,
            Args&&... _args
        )
        {
            node_keeper<nodes> fresh(
                m_tree.memory(),
                nodes::make(m_tree.memory(),
                            re_std::forward<Args>(_args)...));
            const place        where =
                way::place(m_tree,
                           KeyOf::of(nodes::value_at(fresh.at())));
            const bool         is_new = (where.same == link());

            return way::done(iterator(is_new ? m_tree.join(where, fresh.give())
                                             : where.same),
                             is_new);
        }

        /**
         * @brief Finds the place of an element by the key that is given, and
         *        makes it.
         *
         * @param[in] _args  what of.
         * @return what insert gives.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        inserted
        m_emplace(
            true_type,
            Args&&... _args
        )
        {
            return m_fill(way::place(m_tree, KeyOf::of(_args...)),
                          re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Makes an element and finds its place, beginning with a guess.
         *
         * @param[in] _near  the guess.
         * @param[in] _args  what of.
         * @return an iterator to it, or to the one that has its key already.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        iterator
        m_emplace_near(
            link       _near,
            false_type,
            Args&&...  _args
        )
        {
            node_keeper<nodes> fresh(
                m_tree.memory(),
                nodes::make(m_tree.memory(),
                            re_std::forward<Args>(_args)...));
            const place        where =
                way::place(m_tree,
                           _near,
                           KeyOf::of(nodes::value_at(fresh.at())));

            return iterator((where.same == link())
                                ? m_tree.join(where, fresh.give())
                                : where.same);
        }

        /**
         * @brief Finds the place of an element by the key that is given,
         *        beginning with a guess, and makes it.
         *
         * @param[in] _near  the guess.
         * @param[in] _args  what of.
         * @return an iterator to it, or to the one that has its key already.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        iterator
        m_emplace_near(
            link      _near,
            true_type,
            Args&&... _args
        )
        {
            return m_fill_near(way::place(m_tree, _near, KeyOf::of(_args...)),
                               re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Takes the elements of a tree; where the allocators differ each
         *        is moved, and the other tree has none afterwards all the same.
         *
         * @param[in,out] _other  the other tree.
         * @pre    This one has no elements.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_take(
            tree& _other
        )
        {
            if ( (memory::always_equal) ||
                 (m_tree.memory() == _other.memory()) )
            {
                m_tree.take_over(_other);

                return;
            }

            // what is left behind may not be in order any more
            tree leaving(_other.order(),
                         _other.memory());

            leaving.take_over(_other);
            m_tree.copy_from(leaving,
                             ordered_mover<nodes, KeyOf>());

            return;
        }

        /**
         * @brief Takes an element out, and gives it away.
         *
         * @param[in] _at  the link to it, or to the end.
         * @return a handle that has it, or none.
         */
        RE_STD_CONSTEXPR_CPP20
        node_type
        m_extract(
            link _at
        )
        {
            return (_at == m_tree.end()) ? node_type()
                                         : extract(const_iterator(_at));
        }

#else

        /**
         * @brief Makes an element in its place, unless that is taken.
         *
         * @param[in] _where  the place.
         * @param[in] _value  what of.
         * @return what insert gives.
         */
        inserted
        m_fill(
            const place&      _where,
            const value_type& _value
        )
        {
            return way::done(m_fill_near(_where, _value),
                             (_where.same == link()));
        }

        /**
         * @brief Makes an element in its place, unless that is taken.
         *
         * @param[in] _where  the place.
         * @param[in] _value  what of.
         * @return an iterator to it, or to the one that is there.
         */
        iterator
        m_fill_near(
            const place&      _where,
            const value_type& _value
        )
        {
            if (_where.same != link())
            {
                return iterator(_where.same);
            }

            return iterator(m_tree.join(_where,
                                        nodes::make(m_tree.memory(),
                                                    _value)));
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Destroys the elements from one to another.
         *
         * @param[in] _first  the link to the first.
         * @param[in] _last   the link to the one after the last.
         * @return how many there were.
         */
        RE_STD_CONSTEXPR_CPP20
        size_type
        m_drop(
            link _first,
            link _last
        ) RE_STD_NOEXCEPT
        {
            const size_type before = size();

            if ( (_first == m_tree.first()) &&
                 (_last == m_tree.end()) )
            {
                m_tree.clear();

                return before;
            }

            while (_first != _last)
            {
                const link gone = _first;

                _first = internal::tree_step(_first,
                                             1);
                m_tree.drop(gone);
            }

            return static_cast<size_type>(before - size());
        }

        /**
         * @brief Finds all elements with a key.
         *
         * @param[in]  _key    the key.
         * @param[out] _first  the link to the first of them.
         * @param[out] _last   the link to the one after the last.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_find_all(
            const key_type& _key,
            link&           _first,
            link&           _last
        ) const
        {
            way::find_all(m_tree,
                          _key,
                          _first,
                          _last);

            return;
        }

        /**
         * @brief Finds all elements that the order finds equal to something.
         *        There may be many of them also where each key is there once.
         *
         * @param[in]  _key    what the order takes for a key.
         * @param[out] _first  the link to the first of them.
         * @param[out] _last   the link to the one after the last.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        void
        m_find_all(
            const Other& _key,
            link&        _first,
            link&        _last
        ) const
        {
            m_tree.find_all(_key,
                            _first,
                            _last);

            return;
        }

        /**
         * @brief Destroys all elements with a key.
         *
         * @param[in] _key  the key.
         * @return how many there were.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        size_type
        m_erase(
            const Other& _key
        )
        {
            link first = link();
            link last  = link();

            m_find_all(_key,
                       first,
                       last);

            return m_drop(first,
                          last);
        }

        /**
         * @brief Counts the elements with a key.
         *
         * @param[in] _key  the key.
         * @return how many there are.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        size_type
        m_count(
            const Other& _key
        ) const
        {
            link      first = link();
            link      last  = link();
            size_type count = 0;

            m_find_all(_key,
                       first,
                       last);

            for (; first != last; first = internal::tree_step(first, 1))
            {
                ++count;
            }

            return count;
        }

        /**
         * @brief Finds all elements with a key.
         *
         * @param[in] _key  the key.
         * @return iterators to the first of them, and to the one after the
         *         last.
         */
        template<typename Iterator,
                 typename Other>
        RE_STD_CONSTEXPR_CPP20
        pair<Iterator, Iterator>
        m_range(
            const Other& _key
        ) const
        {
            link first = link();
            link last  = link();

            m_find_all(_key,
                       first,
                       last);

            return pair<Iterator, Iterator>(Iterator(first), Iterator(last));
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_CONTAINER_ORDERED_HPP
