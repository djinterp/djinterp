/*******************************************************************************
* djinterp [re_std]                                            list_internal.hpp
*
* What a list is made of:
*   the links that join its elements in a ring, how they are joined and parted;
* the node, which is an element with its links; how a node is made and
* destroyed; the iterator; and the chain, in which elements wait that are in no
* list yet, or no longer.
*
*   THE RING HAS AN END that is no element: a pair of links that the list keeps
* in itself. An empty list is that end, joined to itself, so that nothing here
* has to ask whether there is an element.
*
*   THE LINKS ARE THE ALLOCATOR'S POINTERS, made from its pointer to void, so
* that a list in shared memory is a list in every process. Below C++11 they are
* plain ones, as the standard has it there.
*
*   IN A CONSTANT EXPRESSION, from C++20, a node comes from new and goes by
* delete, which is what re_std's allocator would do there; only std's may give
* empty room there and fill it. From C++26 on, where the compiler has constexpr
* placement new, a node is made as at run time, with any allocator.
*
* HOW TO USE
* ----------
*   Include ./list.hpp or the umbrella ./list instead. Nothing in this header is
* for a program.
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
* path:      /inc/re_std/cpp/list/list_internal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LINKS
    ---------
2.  THE NODE
    --------
3.  HOW NODES COME AND GO
    ---------------------
4.  THE ITERATOR
    ------------
5.  THE CHAIN
    ---------
*/

#ifndef RE_STD_LIST_INTERNAL_HPP
#define RE_STD_LIST_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../iterator/std_iterator_tags.hpp"  // std_bidirectional_tag
#include "../memory/addressof.hpp"            // addressof
#include "../memory/allocator.hpp"            // allocator
#include "../memory/container_memory.hpp"     // container_memory, _address
#include "../type_traits/enable_if.hpp"       // enable_if
#include "../type_traits/is_same.hpp"         // is_same
#include "../type_traits/remove_const.hpp"    // remove_const

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../memory/pointer_traits.hpp"  // pointer_traits
    #include "../utility/forward.hpp"        // forward
    #include "../utility/move.hpp"           // move
    // std
    #include <new>  // placement new
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/integral_constant.hpp"      // false_type
    #include "../type_traits/is_constant_evaluated.hpp"  // the function
#endif

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE LINKS
//==============================================================================

    // list_pointer
    //   trait: a pointer to a Target, of the kind that Pointer is.
    template<typename Pointer,
             typename Target>
    struct list_pointer
    {
        // type
        //   type: Pointer, rebound.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typedef typename pointer_traits<Pointer>::template rebind<Target> type;
#endif
    };

    // list_pointer<Any*, Target>
    //   trait: a plain pointer.
    template<typename Any,
             typename Target>
    struct list_pointer<Any*, Target>
    {
        // type
        //   type: Target*.
        typedef Target* type;
    };

    // list_links
    //   struct: what joins an element to those beside it. Void is the
    // allocator's pointer to void.
    template<typename Void>
    struct list_links
    {
        // pointer
        //   type: what refers to an element: a pointer to its links.
        typedef typename list_pointer<Void, list_links>::type pointer;

        // before, after
        //   the one before, and the one after.
        pointer before;
        pointer after;
    };

    // list_point
    //   struct: how a plain pointer becomes one of another kind.
    template<typename Pointer>
    struct list_point
    {
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Gives a pointer to what a plain one points to.
         *
         * @param[in] _at  the plain one; not null.
         * @return the pointer.
         */
        template<typename Object>
        static RE_STD_CONSTEXPR_CPP20
        Pointer
        to(
            Object* _at
        )
        {
            return pointer_traits<Pointer>::pointer_to(*_at);
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
    };

    // list_point<Target*>
    //   struct: a plain pointer stays what it is.
    template<typename Target>
    struct list_point<Target*>
    {
        /**
         * @brief Gives the pointer.
         *
         * @note    As it is, and not by way of what it points to: in a constant
         *          expression GCC deletes a node only by a pointer that has
         *          been one all the while.
         *
         * @param[in] _at  the pointer.
         * @return it.
         */
        static RE_STD_CONSTEXPR
        Target*
        to(
            Target* _at
        ) RE_STD_NOEXCEPT
        {
            return _at;
        }
    };

    /**
     * @brief Joins two elements, so that one comes after the other.
     *
     * @param[in] _before  the one before.
     * @param[in] _after   the one after.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    list_join(
        Link _before,
        Link _after
    ) RE_STD_NOEXCEPT
    {
        _before->after = _after;
        _after->before = _before;

        return;
    }

    /**
     * @brief Takes elements that follow each other out of their ring, and joins
     *        what is on both sides of them.
     *
     * @param[in] _first  the first of them.
     * @param[in] _last   the last of them, which may be the first.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    list_part(
        Link _first,
        Link _last
    ) RE_STD_NOEXCEPT
    {
        internal::list_join(_first->before,
                            _last->after);

        return;
    }

    /**
     * @brief Puts elements that follow each other into a ring.
     *
     * @param[in] _at     what they are to come before.
     * @param[in] _first  the first of them; in no ring.
     * @param[in] _last   the last of them, which may be the first.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    list_put(
        Link _at,
        Link _first,
        Link _last
    ) RE_STD_NOEXCEPT
    {
        internal::list_join(_at->before,
                            _first);
        internal::list_join(_last,
                            _at);

        return;
    }


//==============================================================================
// 2.  THE NODE
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // list_with_value
    //   struct: chooses the constructor that makes the element too.
    struct list_with_value
    {};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // list_node
    //   struct: an element, with its links before it. From C++11 on a node
    // comes without its element, which is made and destroyed on its own; below,
    // a node is never made at all, and its room is filled piece by piece.
    template<typename Type,
             typename Void>
    struct list_node
        : list_links<Void>
    {
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        // value
        //   the element. In a union, so that it is there when it is made.
        union
        {
            Type value;
        };

        /**
         * @brief Makes a node without an element, and without links.
         */
        RE_STD_CONSTEXPR_CPP20
        list_node() RE_STD_NOEXCEPT
        {}

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            /**
             * @brief Makes a node with an element, and without links.
             *
             * @param[in] _args  what the element is made of.
             */
            template<typename... Args>
            constexpr explicit
            list_node(
                list_with_value,
                Args&&... _args
            )
                : value(re_std::forward<Args>(_args)...)
            {}
        #endif

        /**
         * @brief Leaves the element, which is destroyed before.
         */
        RE_STD_CONSTEXPR_CPP20
        ~list_node()
        {}

        list_node(const list_node&)            = delete;
        list_node& operator=(const list_node&) = delete;

#else

        // value
        //   the element.
        Type value;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
    };


//==============================================================================
// 3.  HOW NODES COME AND GO
//==============================================================================

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // list_uses_new
    //   trait: whether a node comes from new in a constant expression, as
    // re_std's allocator would have it.
    template<typename Allocator>
    struct list_uses_new
        : false_type
    {};

    #if ( !defined(__cpp_constexpr) || (__cpp_constexpr < 202406L) )
        // list_uses_new<allocator<Type> >
        //   trait: true. From C++26 on its room can be filled there.
        template<typename Type>
        struct list_uses_new<allocator<Type> >
            : true_type
        {};
    #endif

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // list_room
    //   class: room for a node that has no element yet. It goes back to the
    // allocator, unless it is kept.
    template<typename Node,
             typename Allocator>
    class list_room
    {
        typedef container_memory<Allocator> memory;

    public:
        /**
         * @brief Gets the room.
         *
         * @param[in,out] _allocator  the allocator, one of nodes.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        list_room(
            Allocator& _allocator
        )
            : m_allocator(_allocator),
              m_away(memory::take(_allocator, 1)),
              m_node(internal::container_address(m_away))
        {
            // the node is there from now on, and its element is not
            #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                ::new (static_cast<void*>(m_node)) Node;
            #endif
        }

        /**
         * @brief Gives the room back, if there is any still.
         */
        RE_STD_CONSTEXPR_CPP20
        ~list_room()
        {
            if (m_node != 0)
            {
                #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                    m_node->~Node();
                #endif

                memory::give(m_allocator,
                             m_away,
                             1);
            }
        }

        /**
         * @brief Gives the node.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Node*
        node() const RE_STD_NOEXCEPT
        {
            return m_node;
        }

        /**
         * @brief Leaves the node to the caller, now that its element is there.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Node*
        keep() RE_STD_NOEXCEPT
        {
            Node* const kept = m_node;

            m_node = 0;

            return kept;
        }

    private:
        list_room(const list_room&);
        list_room& operator=(const list_room&);

        Allocator&               m_allocator;
        typename memory::pointer m_away;
        Node*                    m_node;
    };

    // list_nodes
    //   class: the nodes of a list of a Type with an Allocator: their types,
    // and how one is made and destroyed.
    template<typename Type,
             typename Allocator>
    struct list_nodes
    {
        // void_pointer
        //   type: the allocator's pointer to anything.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typedef typename container_memory<Allocator>::traits::void_pointer
            void_pointer;
#else
        typedef void* void_pointer;
#endif

        // links
        //   type: what joins the elements.
        typedef list_links<void_pointer> links;

        // link
        //   type: what refers to an element, or to the end.
        typedef typename links::pointer link;

        // node
        //   type: an element with its links.
        typedef list_node<Type, void_pointer> node;

        // node_allocator
        //   type: the allocator, for nodes.
        typedef typename container_memory<Allocator>
                    ::template rebind<node>::type
            node_allocator;

        // memory
        //   type: what is asked of it.
        typedef container_memory<node_allocator> memory;

        /**
         * @brief Gives the node that a link refers to.
         *
         * @param[in] _at  the link; not the end.
         * @return the node.
         */
        static RE_STD_CONSTEXPR_CPP14
        node*
        node_at(
            link _at
        ) RE_STD_NOEXCEPT
        {
            return static_cast<node*>(internal::container_address(_at));
        }

        /**
         * @brief Gives the element that a link refers to.
         *
         * @param[in] _at  the link; not the end.
         * @return the element.
         */
        static RE_STD_CONSTEXPR_CPP14
        Type&
        value_at(
            link _at
        ) RE_STD_NOEXCEPT
        {
            return node_at(_at)->value;
        }

        /**
         * @brief Gives the link to a pair of links.
         *
         * @param[in] _links  the links: an element's, or those of the end.
         * @return the link.
         */
        static RE_STD_CONSTEXPR_CPP14
        link
        link_to(
            links* _links
        ) RE_STD_NOEXCEPT
        {
            return list_point<link>::to(_links);
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Makes an element, in a node that is in no ring.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _args       what of.
         * @return the link to it.
         */
        template<typename... Args>
        static RE_STD_CONSTEXPR_CPP20
        link
        make(
            node_allocator& _allocator,
            Args&&...       _args
        )
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if constexpr (list_uses_new<node_allocator>::value)
                {
                    if (re_std::is_constant_evaluated())
                    {
                        return link_to(
                            new node(list_with_value(),
                                     re_std::forward<Args>(_args)...));
                    }
                }
            #endif

            list_room<node, node_allocator> room(_allocator);

            memory::make(_allocator,
                         re_std::addressof(room.node()->value),
                         re_std::forward<Args>(_args)...);

            return link_to(room.keep());
        }

#else

        /**
         * @brief Makes an element, in a node that is in no ring.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _value      what of.
         * @return the link to it.
         */
        template<typename Value>
        static
        link
        make(
            node_allocator& _allocator,
            const Value&    _value
        )
        {
            list_room<node, node_allocator> room(_allocator);
            Allocator                       of_elements(_allocator);

            // C++98's allocator makes no more than what it is of
            container_memory<Allocator>::make(
                of_elements,
                re_std::addressof(room.node()->value),
                _value);

            return link_to(room.keep());
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Destroys an element, and gives its node back.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         the link to it; in no ring, or in one that
         *                            is not used again.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        unmake(
            node_allocator& _allocator,
            link            _at
        ) RE_STD_NOEXCEPT
        {
            node* const gone = node_at(_at);

            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if constexpr (list_uses_new<node_allocator>::value)
                {
                    if (re_std::is_constant_evaluated())
                    {
                        gone->value.~Type();
                        delete gone;

                        return;
                    }
                }
            #endif

            #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                memory::unmake(_allocator,
                               re_std::addressof(gone->value));

                const typename memory::pointer away =
                    list_point<typename memory::pointer>::to(gone);

                gone->~node();
                memory::give(_allocator,
                             away,
                             1);
            #else
                Allocator of_elements(_allocator);

                container_memory<Allocator>::unmake(
                    of_elements,
                    re_std::addressof(gone->value));
                memory::give(_allocator,
                             gone,
                             1);
            #endif

            return;
        }

        /**
         * @brief Destroys elements that follow each other.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _first      the first of them.
         * @param[in]     _end        what is after the last of them.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        unmake_all(
            node_allocator& _allocator,
            link            _first,
            link            _end
        ) RE_STD_NOEXCEPT
        {
            while (_first != _end)
            {
                const link gone = _first;

                _first = _first->after;
                unmake(_allocator,
                       gone);
            }

            return;
        }
    };


//==============================================================================
// 4.  THE ITERATOR
//==============================================================================

    // list_iterator
    //   class: an iterator of the elements of a list, by the link to one.
    // Element is const for one that reads; Void is the allocator's pointer to
    // void, and Difference what it counts places in.
    template<typename Element,
             typename Void,
             typename Difference>
    class list_iterator
    {
    public:
        // value_type
        //   type: the element, without const.
        typedef typename remove_const<Element>::type value_type;

        // difference_type, pointer, reference
        //   type: Difference, and what -> and * give.
        typedef Difference difference_type;
        typedef Element*   pointer;
        typedef Element&   reference;

        // iterator_category
        //   type: std's bidirectional tag, which std's algorithms ask for.
        typedef std_bidirectional_tag iterator_category;

        // link
        //   type: what refers to an element.
        typedef typename list_links<Void>::pointer link;

        /**
         * @brief Makes an iterator that refers to nothing.
         */
        RE_STD_CONSTEXPR
        list_iterator() RE_STD_NOEXCEPT
            : m_at()
        {}

        /**
         * @brief Makes an iterator of an element.
         *
         * @param[in] _at  the link to it, or to the end.
         */
        RE_STD_CONSTEXPR explicit
        list_iterator(
            link _at
        ) RE_STD_NOEXCEPT
            : m_at(_at)
        {}

        /**
         * @brief Makes an iterator that reads from one that writes.
         *
         * @param[in] _other  the iterator.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        list_iterator(
            const list_iterator<Other, Void, Difference>& _other,
            typename enable_if
            <
                ( (is_same<const Other, Element>::value)  &&
                  (!is_same<Other, Element>::value) ),
                int
            >::type = 0
        ) RE_STD_NOEXCEPT
            : m_at(_other.base())
        {}

        /**
         * @brief Gives the link.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        const link&
        base() const RE_STD_NOEXCEPT
        {
            return m_at;
        }

        /**
         * @brief Gives the element.
         *
         * @return the element.
         */
        RE_STD_CONSTEXPR_CPP14
        reference
        operator*() const RE_STD_NOEXCEPT
        {
            typedef list_node<value_type, Void> node;

            return static_cast<node*>(internal::container_address(m_at))->value;
        }

        /**
         * @brief Gives a pointer to the element, for a member of it.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer
        operator->() const RE_STD_NOEXCEPT
        {
            return re_std::addressof(**this);
        }

        /**
         * @brief Steps to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator&
        operator++() RE_STD_NOEXCEPT
        {
            m_at = m_at->after;

            return *this;
        }

        /**
         * @brief Steps to the next element.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const list_iterator before(*this);

            m_at = m_at->after;

            return before;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator&
        operator--() RE_STD_NOEXCEPT
        {
            m_at = m_at->before;

            return *this;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const list_iterator before(*this);

            m_at = m_at->before;

            return before;
        }

        /**
         * @brief Tests whether two iterators are at one element.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when they are.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator==(
            const list_iterator& _lhs,
            const list_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return _lhs.m_at == _rhs.m_at;
        }

        #if !RE_STD_LANG_IS_CPP20_OR_HIGHER
            /**
             * @brief Tests whether two iterators are at different elements.
             *
             * @param[in] _lhs  one.
             * @param[in] _rhs  the other.
             * @return true when they are.
             */
            friend RE_STD_CONSTEXPR
            bool
            operator!=(
                const list_iterator& _lhs,
                const list_iterator& _rhs
            ) RE_STD_NOEXCEPT
            {
                return !(_lhs.m_at == _rhs.m_at);
            }
        #endif

    private:
        link m_at;
    };


//==============================================================================
// 5.  THE CHAIN
//==============================================================================

    // list_chain
    //   class: elements that are in no list: new ones, before all of them are
    // there, or old ones that are to go. They are a ring of their own, and
    // those still in it at the end are destroyed.
    template<typename Type,
             typename Allocator>
    class list_chain
    {
        typedef list_nodes<Type, Allocator>    nodes;
        typedef typename nodes::links          links;
        typedef typename nodes::link           link;
        typedef typename nodes::node_allocator node_allocator;

    public:
        /**
         * @brief Makes a chain without elements.
         *
         * @param[in,out] _allocator  the allocator of the list.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        list_chain(
            node_allocator& _allocator
        )
            : m_allocator(_allocator),
              m_ends(),
              m_count(0)
        {
            internal::list_join(end(),
                                end());
        }

        /**
         * @brief Destroys the elements that are left.
         */
        RE_STD_CONSTEXPR_CPP20
        ~list_chain()
        {
            nodes::unmake_all(m_allocator,
                              m_ends.after,
                              end());
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Makes an element at the end.
         *
         * @param[in] _args  what of.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        add(
            Args&&... _args
        )
        {
            take(nodes::make(m_allocator,
                             re_std::forward<Args>(_args)...));

            return;
        }

#else

        /**
         * @brief Makes an element at the end.
         *
         * @param[in] _value  what of.
         */
        template<typename Value>
        void
        add(
            const Value& _value
        )
        {
            take(nodes::make(m_allocator,
                             _value));

            return;
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Takes an element that is in no ring, as the last.
         *
         * @param[in] _at  the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        take(
            link _at
        ) RE_STD_NOEXCEPT
        {
            internal::list_put(end(),
                               _at,
                               _at);
            ++m_count;

            return;
        }

        /**
         * @brief Finds how many elements there are.
         *
         * @return the count.
         */
        RE_STD_CONSTEXPR_CPP20
        std::size_t
        count() const RE_STD_NOEXCEPT
        {
            return m_count;
        }

        /**
         * @brief Puts all elements into a list.
         *
         * @param[in] _at  what they are to come before.
         * @return the link to the first of them, or _at if there are none.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        give(
            link _at
        ) RE_STD_NOEXCEPT
        {
            if (m_count == 0)
            {
                return _at;
            }

            const link first = m_ends.after;

            internal::list_put(_at,
                               first,
                               m_ends.before);
            internal::list_join(end(),
                                end());
            m_count = 0;

            return first;
        }

    private:
        list_chain(const list_chain&);
        list_chain& operator=(const list_chain&);

        /**
         * @brief Gives the link to the end.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        end() RE_STD_NOEXCEPT
        {
            return nodes::link_to(re_std::addressof(m_ends));
        }

        node_allocator& m_allocator;
        links           m_ends;
        std::size_t     m_count;
    };

}  // internal

}  // re_std


#endif  // RE_STD_LIST_INTERNAL_HPP
