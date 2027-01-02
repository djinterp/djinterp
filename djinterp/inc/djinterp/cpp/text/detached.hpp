/*******************************************************************************
* djinterp [text]                                                   detached.hpp
*
*   An owning handle for a node made outside a tree. The markup modules'
* factories (make_div, make_paragraph, make_style_rule and the rest) return
* one, and their adopting functions take one, by rvalue, and nothing else.
* So a node that is never adopted is freed with its handle, and a node in a
* tree, which has no handle, can't be given a second owner: that doesn't
* compile.
*   The handle holds its node as std::unique_ptr would. It moves, and doesn't
* copy. get() gives the module's facade over the node, so a subtree can be
* built under a node before the node is placed, as a DOM's createElement and
* appendChild allow. A handle converts to another facade's handle over the
* same node type when its facade converts to that facade, as
* unique_ptr<Derived> does to unique_ptr<Base>: a Less rule's handle is a CSS
* rule's.
*   An adoption is refused when the parent is empty, when the handle is, or
* when the parent is the handle's node or lies under it, since the node would
* then own itself. A refused handle keeps its node.
*
* HOW TO USE
* ----------
*   Call a factory, build under its handle if you like, then give the handle
* to a parent, by move:
*
*     auto div = html::make_div<B>("main");
*     div->adopt(html::make_span<B>("hi"));
*     doc.body_element().adopt(std::move(div));
*
*   get() and -> reach the node through its module's facade. A handle never
* adopted frees its node when it goes; reset() frees it at once.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   No D_CFG_* knob reaches this header. A facade it holds names its
* node_type, and constructs empty and from a node_type*; a node adopted into
* keeps its children as std::unique_ptrs in `children`, and its parent in
* `parent`.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/detached.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRAITS
    ------
2.  THE DETACHED NODE (DDetached<Facade>)
    -------------------------------------
3.  ADOPTION
    --------
*/

#ifndef  DJINTERP_TEXT_DETACHED_HPP
#define  DJINTERP_TEXT_DETACHED_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <memory>       // std::unique_ptr
#include <type_traits>  // std::enable_if, std::integral_constant, std::is_*
#include <utility>      // std::forward, std::move
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// forward declarations
template<typename Facade>
class DDetached;

NS_INTERNAL

    // forward declarations
    struct detached_access;

NS_END  // internal


//==============================================================================
// 1.  TRAITS
//==============================================================================

// is_detached_handle
//   trait: true for a DDetached<Facade>, false for anything else, a facade
// included.
template<typename Type>
struct is_detached_handle : public std::false_type
{};

template<typename Facade>
struct is_detached_handle<DDetached<Facade>> : public std::true_type
{};

// is_detached_convertible
//   trait: true when a handle of `From` may become a handle of `To`: both
// facades are over one node type, and `From` converts to `To`. A facade
// converts to itself.
template<typename From,
         typename To>
struct is_detached_convertible
:   public std::integral_constant<bool,
        ( (std::is_same<typename From::node_type,
                        typename To::node_type>::value) &&
          (std::is_convertible<From, To>::value) )>
{};


//==============================================================================
// 2.  THE DETACHED NODE (DDetached<Facade>)
//==============================================================================

// DDetached
//   class: owns one node made outside a tree, until a parent adopts it. The
// facade must name its node type as `node_type`, be default-constructible as
// an empty facade, and be explicitly constructible from a `node_type*`, as
// every markup facade is.
template<typename Facade>
class DDetached
{
public:
    // facade_type
    //   type: the facade get() gives.
    using facade_type = Facade;

    // node_type
    //   type: the backend node the handle owns.
    using node_type   = typename Facade::node_type;

    /// a.  construction, moves and make

    /**
     * @brief Constructs an empty handle, owning nothing.
     */
    DDetached() D_NOEXCEPT
        : m_node()
    {}

    /**
     * @brief Constructs a handle that takes another's node, leaving the other
     *        empty.
     *
     * @param[in,out] _other  the other handle.
     */
    DDetached(
        DDetached&& _other
    ) D_NOEXCEPT
        : m_node(std::move(_other.m_node))
    {}

    /**
     * @brief Constructs a handle that takes the node of a handle of another
     *        facade, over the same node type, whose facade converts to this
     *        one's.
     *
     * @tparam        Other   the other handle's facade.
     * @param[in,out] _other  the other handle, left empty.
     */
    template<typename Other,
             typename = typename std::enable_if<
                 ( (!std::is_same<Other, Facade>::value) &&
                   (is_detached_convertible<Other, Facade>::value) )>::type>
    DDetached(
        DDetached<Other>&& _other
    ) D_NOEXCEPT
        : m_node(std::move(_other.m_node))
    {
        return;
    }

    /**
     * @brief Frees this handle's node, if any, then takes another's.
     *
     * @param[in,out] _other  the other handle, left empty.
     * @return this handle.
     */
    DDetached& operator=(
        DDetached&& _other
    ) D_NOEXCEPT
    {
        m_node = std::move(_other.m_node);

        return *this;
    }

    // ~DDetached
    //   dtor: frees the node, unless a parent adopted it.
    ~DDetached() = default;

    /**
     * @brief Makes a handle owning a new node, with no parent: how factories
     *        start.
     *
     * @tparam    Args   the node constructor's argument types.
     * @param[in] _args  the node constructor's arguments, forwarded.
     * @return the handle.
     */
    template<typename... Args>
    static
    DDetached make(
        Args&&... _args
    )
    {
        DDetached made;

        made.m_node.reset(new node_type(std::forward<Args>(_args)...));

        return made;
    }

    /**
     * @brief Frees the node now, leaving the handle empty.
     */
    void reset() D_NOEXCEPT
    {
        m_node.reset();

        return;
    }

    /// b.  get, the arrow and the node

    /**
     * @brief Tells whether the handle owns a node.
     *
     * @return true while it does.
     */
    bool valid() const D_NOEXCEPT
    {
        return static_cast<bool>(m_node);
    }

    /**
     * @brief Tells whether the handle owns a node, as valid() does.
     *
     * @return true while it does.
     */
    explicit
    operator bool() const D_NOEXCEPT
    {
        return static_cast<bool>(m_node);
    }

    /**
     * @brief Gives the facade over the node; it stays usable after the node is
     *        adopted, for as long as its new parent lives.
     *
     * @return the facade, or an empty one.
     */
    Facade get() const
    {
        return (m_node) ? Facade(m_node.get())
                        : Facade();
    }

    // arrow
    //   class: what operator-> gives: a facade over the node, for the one
    // expression.
    class arrow
    {
    public:
        /**
         * @brief Constructs the proxy operator-> returns, holding a facade by
         *        value.
         *
         * @param[in] _facade  the facade.
         */
        explicit
        arrow(
            const Facade& _facade
        )
            : m_facade(_facade)
        {}

        /**
         * @brief Gives the held facade, for its functions to be called.
         *
         * @return the facade.
         */
        Facade* operator->()
        {
            return &m_facade;
        }

    private:
        Facade m_facade;
    };

    /**
     * @brief Calls the facade's functions on the node, as get() would; as with
     *        a std::unique_ptr, not for an empty handle.
     *
     * @return a proxy holding the facade.
     */
    arrow operator->() const
    {
        return arrow(this->get());
    }

    /**
     * @brief Gives the node, still owned by the handle.
     *
     * @return the node, or NULL.
     */
    node_type* backend_handle() const D_NOEXCEPT
    {
        return m_node.get();
    }

private:
    D_DELETED_FN(DDetached(const DDetached&))

    D_DELETED_FN(DDetached& operator=(const DDetached&))

    template<typename>
    friend class DDetached;

    friend struct ::djinterp::internal::detached_access;

    // m_node
    //   field: the node, until it is adopted.
    std::unique_ptr<node_type> m_node;
};


//==============================================================================
// 3.  ADOPTION
//==============================================================================

NS_INTERNAL

    // detached_access
    //   struct: what the modules' adopting functions share. A node type it
    // adopts into keeps its children as std::unique_ptrs in `children`, and
    // its parent in `parent`, as every default backend's does.
    struct detached_access
    {
        /**
         * @brief Makes a handle's node the last of a parent's children.
         *
         * @tparam        Node     the node type.
         * @tparam        Facade   the handle's facade, over Node.
         * @param[in,out] _parent  the parent.
         * @param[in,out] _child   the handle, left empty on success.
         * @return the node; NULL, the handle keeping its node, where the parent
         *         or the handle is empty, or where the parent is the handle's
         *         node or lies under it.
         */
        template<typename Node,
                 typename Facade>
        static
        Node* adopt(
            Node*              _parent,
            DDetached<Facade>& _child
        )
        {
            D_STATIC_ASSERT(
                (std::is_same<Node, typename Facade::node_type>::value),
                "a node adopts only a node of its own type");

            Node* node = _child.m_node.get();

            if ( (!_parent) ||
                 (!node) )
            {
                return D_NULLPTR;
            }

            // the node would own itself, and never be freed
            for (const Node* above = _parent; above; above = above->parent)
            {
                if (above == node)
                {
                    return D_NULLPTR;
                }
            }

            // a failed push_back leaves the handle as it was
            _parent->children.push_back(std::move(_child.m_node));
            node->parent = _parent;

            return node;
        }
    };

NS_END  // internal

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_DETACHED_HPP
