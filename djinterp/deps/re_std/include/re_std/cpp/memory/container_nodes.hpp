/*******************************************************************************
* re_std [memory]                                            container_nodes.hpp
*
* The nodes of a container that gives each element a room of its own:
*   what the lists of re_std have in common, and what a tree needs as well. A
* node is an element with the links that join it to others; which links those
* are is the container's to say, and so is how they are joined.
*
*   THE LINKS ARE THE ALLOCATOR'S POINTERS, made from its pointer to void, so
* that a container in shared memory is one in every process. Below C++11 they
* are plain ones, as the standard has it there.
*
*   IN A CONSTANT EXPRESSION, from C++20, a node comes from new and goes by
* delete, which is what re_std's allocator would do there; only std's may give
* empty room there and fill it. From C++26 on, where the compiler has constexpr
* placement new, a node is made as at run time, with any allocator.
*
* HOW TO USE
* ----------
*   For re_std's containers. What a program needs is in <list>, <forward_list>
* and <set>.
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
* path:      /include/re_std/cpp/memory/container_nodes.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POINTERS TO NODES
    -----------------
2.  THE NODE
    --------
3.  HOW NODES COME AND GO
    ---------------------
4.  WHETHER AN ELEMENT IS A VALUE
    -----------------------------
*/

#ifndef RE_STD_MEMORY_CONTAINER_NODES_HPP
#define RE_STD_MEMORY_CONTAINER_NODES_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./addressof.hpp"         // addressof
#include "./allocator.hpp"         // allocator
#include "./container_memory.hpp"  // container_memory, container_address

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../utility/forward.hpp"  // forward
    #include "./pointer_traits.hpp"    // pointer_traits
    // std
    #include <new>  // placement new
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/integral_constant.hpp"      // false_type
    #include "../type_traits/is_constant_evaluated.hpp"  // the function
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  POINTERS TO NODES
//==============================================================================

    // node_pointer
    //   trait: a pointer to a Target, of the kind that Pointer is.
    template<typename Pointer,
             typename Target>
    struct node_pointer
    {
        // type
        //   type: Pointer, rebound.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typedef typename pointer_traits<Pointer>::template rebind<Target> type;
#endif
    };

    // node_pointer<Any*, Target>
    //   trait: a plain pointer.
    template<typename Any,
             typename Target>
    struct node_pointer<Any*, Target>
    {
        // type
        //   type: Target*.
        typedef Target* type;
    };

    // node_point
    //   struct: how a plain pointer becomes one of another kind.
    template<typename Pointer>
    struct node_point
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

    // node_point<Target*>
    //   struct: a plain pointer stays what it is.
    template<typename Target>
    struct node_point<Target*>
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


//==============================================================================
// 2.  THE NODE
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // node_with_value
    //   struct: chooses the constructor that makes the element too.
    struct node_with_value
    {};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // container_node
    //   struct: an element, with its Links before it. From C++11 on a node
    // comes without its element, which is made and destroyed on its own; below,
    // a node is never made at all, and its room is filled piece by piece.
    template<typename Type,
             typename Links>
    struct container_node
        : Links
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
        container_node() RE_STD_NOEXCEPT
        {}

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            /**
             * @brief Makes a node with an element, and without links.
             *
             * @param[in] _args  what the element is made of.
             */
            template<typename... Args>
            constexpr explicit
            container_node(
                node_with_value,
                Args&&... _args
            )
                : value(re_std::forward<Args>(_args)...)
            {}
        #endif

        /**
         * @brief Leaves the element, which is destroyed before.
         */
        RE_STD_CONSTEXPR_CPP20
        ~container_node()
        {}

        container_node(const container_node&)            = delete;
        container_node& operator=(const container_node&) = delete;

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

    // nodes_use_new
    //   trait: whether a node comes from new in a constant expression, as
    // re_std's allocator would have it.
    template<typename Allocator>
    struct nodes_use_new
        : false_type
    {};

    #if ( !defined(__cpp_constexpr) || (__cpp_constexpr < 202406L) )
        // nodes_use_new<allocator<Type> >
        //   trait: true. From C++26 on its room can be filled there.
        template<typename Type>
        struct nodes_use_new<allocator<Type> >
            : true_type
        {};
    #endif

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // node_room
    //   class: room for a node that has no element yet. It goes back to the
    // allocator, unless it is kept.
    template<typename Node,
             typename Allocator>
    class node_room
    {
        typedef container_memory<Allocator> memory;

    public:
        /**
         * @brief Gets the room.
         *
         * @param[in,out] _allocator  the allocator, one of nodes.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        node_room(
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
        ~node_room()
        {
            if (m_node != RE_STD_NULLPTR)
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

            m_node = RE_STD_NULLPTR;

            return kept;
        }

    private:
        node_room(const node_room&);
        node_room& operator=(const node_room&);

        Allocator&               m_allocator;
        typename memory::pointer m_away;
        Node*                    m_node;
    };

    // container_nodes
    //   struct: the nodes of a container of a Type with an Allocator: their
    // types, and how one is made and destroyed. Links is what joins them, a
    // template of the allocator's pointer to void, whose type pointer refers to
    // a node.
    template<typename Type,
             typename Allocator,
             template<typename> class Links>
    struct container_nodes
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
        typedef Links<void_pointer> links;

        // link
        //   type: what refers to an element, or to the end.
        typedef typename links::pointer link;

        // node
        //   type: an element with its links.
        typedef container_node<Type, links> node;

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
         * @brief Gives the link to links.
         *
         * @param[in] _links  the links: an element's, or those that a container
         *                    has in itself.
         * @return the link.
         */
        static RE_STD_CONSTEXPR_CPP14
        link
        link_to(
            links* _links
        ) RE_STD_NOEXCEPT
        {
            return node_point<link>::to(_links);
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Makes an element, in a node that is not joined yet.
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
                if constexpr (nodes_use_new<node_allocator>::value)
                {
                    if (re_std::is_constant_evaluated())
                    {
                        return link_to(
                            new node(node_with_value(),
                                     re_std::forward<Args>(_args)...));
                    }
                }
            #endif

            node_room<node, node_allocator> room(_allocator);

            memory::make(_allocator,
                         re_std::addressof(room.node()->value),
                         re_std::forward<Args>(_args)...);

            return link_to(room.keep());
        }

#else

        /**
         * @brief Makes an element, in a node that is not joined yet.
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
            node_room<node, node_allocator> room(_allocator);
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
         * @param[in]     _at         the link to it. What it is joined to is
         *                            left as it is.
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
                if constexpr (nodes_use_new<node_allocator>::value)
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
                    node_point<typename memory::pointer>::to(gone);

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
         * @brief Destroys elements that follow each other, by the after of
         *        their links.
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

    // node_keeper
    //   class: an element in a node that no container has yet. It is destroyed,
    // unless it is given to one.
    template<typename Nodes>
    class node_keeper
    {
        typedef typename Nodes::link           link;
        typedef typename Nodes::node_allocator node_allocator;

    public:
        /**
         * @brief Takes an element that has just been made.
         *
         * @param[in,out] _allocator  the allocator that its node is from.
         * @param[in]     _at         the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        node_keeper(
            node_allocator& _allocator,
            link            _at
        ) RE_STD_NOEXCEPT
            : m_allocator(_allocator),
              m_at(_at)
        {}

        /**
         * @brief Destroys the element, if it is there still.
         */
        RE_STD_CONSTEXPR_CPP20
        ~node_keeper()
        {
            if (m_at != link())
            {
                Nodes::unmake(m_allocator,
                              m_at);
            }
        }

        /**
         * @brief Gives the link.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        at() const RE_STD_NOEXCEPT
        {
            return m_at;
        }

        /**
         * @brief Leaves the element to the caller.
         *
         * @return the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        give() RE_STD_NOEXCEPT
        {
            const link given = m_at;

            m_at = link();

            return given;
        }

    private:
        node_keeper(const node_keeper&);
        node_keeper& operator=(const node_keeper&);

        node_allocator& m_allocator;
        link            m_at;
    };


//==============================================================================
// 4.  WHETHER AN ELEMENT IS A VALUE
//==============================================================================

    // element_is
    //   struct: a test: whether an element is equal to a value.
    template<typename Value>
    struct element_is
    {
        /**
         * @brief Makes the test.
         *
         * @param[in] _value  the value, which has to last as long as the test.
         */
        RE_STD_CONSTEXPR explicit
        element_is(
            const Value& _value
        ) RE_STD_NOEXCEPT
            : m_value(_value)
        {}

        /**
         * @brief Tests an element.
         *
         * @param[in] _element  the element.
         * @return true when it is equal.
         */
        template<typename Type>
        RE_STD_CONSTEXPR
        bool
        operator()(
            const Type& _element
        ) const
        {
            return (_element == m_value);
        }

    private:
        const Value& m_value;
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_CONTAINER_NODES_HPP
