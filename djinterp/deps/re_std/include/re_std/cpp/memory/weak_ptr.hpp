/*******************************************************************************
* re_std [memory]                                                   weak_ptr.hpp
*
* non-owning observer of a shared_ptr-managed object:
*   weak_ptr<T> tracks an object without keeping it alive. Use lock()
* to obtain a shared_ptr if the object still exists, or expired() to
* check.
*
* must be included for shared_ptr's weak_ptr-using API to be complete:
*   shared_ptr.hpp forward-declares weak_ptr, but its ctor from
* weak_ptr (shared_ptr<T>(const weak_ptr<U>&)) and owner_before(weak)
* are defined here. Code that uses those needs to #include this file
* (the re_std/cpp/memory umbrella does it transitively).
*
* HOW TO USE
* ----------
*   Include this header for re_std::weak_ptr, part of re_std's <memory>; it
* needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/memory/weak_ptr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_WEAK_PTR_HPP
#define RE_STD_MEMORY_WEAK_PTR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include <cstddef>                            // size_t
    #include "./shared_ptr.hpp"                   // shared_ptr
    #include "./bad_weak_ptr.hpp"                 // bad_weak_ptr
    #include "../type_traits/enable_if.hpp"       // enable_if
    #include "../type_traits/is_convertible.hpp"  // is_convertible


namespace re_std
{

// =============================================================================
// weak_ptr<T>
// =============================================================================

// weak_ptr
//   class: non-owning reference to an object a shared_ptr owns; it can make a
// shared_ptr while the object lives.
template<typename T>
class weak_ptr
{
public:
    // element_type
    //   type: T, the type of the object referred to.
    typedef T element_type;

    template<typename U>
    friend class weak_ptr;
    template<typename U>
    friend class shared_ptr;
    template<typename U>
    friend class enable_shared_from_this;

private:
    element_type*                    m_ptr;
    internal::sp_control_block_base* m_ctrl;

public:
    // ---- intentionally public, implementation-detail interface ----
    //
    // Used by enable_shared_from_this's inline-friend hook. The name
    // _sp_internal_* signals "do not call from user code." We keep it
    // public because the inline friend in enable_shared_from_this is
    // a free function (not a member of any class), so the standard
    // "friend class" route does not grant it access.

    /**
     * @brief Points the weak_ptr at _p and _cb, adding a weak reference to the
     *        new block and dropping the old one.
     *
     * @param[in] _p   the object.
     * @param[in] _cb  its control block.
     */
    void _sp_internal_assign(
        element_type*                    _p,
        internal::sp_control_block_base* _cb
    ) RE_STD_NOEXCEPT
    {
        // bumps the weak refcount on the new cb. Assumes weak_ptr was
        // previously empty (called only from esft init while shared_ptr
        // is being constructed).
        m_ptr = _p;
        m_ctrl = _cb;
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }

        return;
    }

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty weak_ptr.
     */
    RE_STD_CONSTEXPR
    weak_ptr() RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {
    }

    /**
     * @brief Copies _r, adding a weak reference.
     *
     * @param[in] _r  the weak_ptr to copy.
     */
    weak_ptr(
        const weak_ptr& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }
    }

    /**
     * @brief Converts _r, where Y* converts to T*.
     *
     * @param[in] _r  the weak_ptr to copy.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    weak_ptr(
        const weak_ptr<Y>& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }
    }

    /**
     * @brief Makes a weak_ptr observing _r's object.
     *
     * @param[in] _r  the shared_ptr.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    weak_ptr(
        const shared_ptr<Y>& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }
    }

    /**
     * @brief Moves from _r.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @post   _r is empty.
     */
    weak_ptr(
        weak_ptr&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Converts _r by moving.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @post   _r is empty.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    weak_ptr(
        weak_ptr<Y>&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    // -------------------------------------------------------------------------
    // destruction
    // -------------------------------------------------------------------------

    /**
     * @brief Drops its weak reference: the last reference frees the control
     *        block.
     */
    ~weak_ptr()
    {
        if (m_ctrl)
        {
            m_ctrl->weak_release();
        }
    }

    // -------------------------------------------------------------------------
    // assignment
    // -------------------------------------------------------------------------

    /**
     * @brief Copy-assigns from _r.
     *
     * @param[in] _r  the weak_ptr to copy.
     * @return *this.
     */
    weak_ptr& operator=(
        const weak_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Copy-assigns from a convertible weak_ptr<Y>.
     *
     * @param[in] _r  the weak_ptr to copy.
     * @return *this.
     */
    template<typename Y>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value,
        weak_ptr&
    >::type operator=(
        const weak_ptr<Y>& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Observes _r's object instead.
     *
     * @param[in] _r  the shared_ptr.
     * @return *this.
     */
    template<typename Y>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value,
        weak_ptr&
    >::type operator=(
        const shared_ptr<Y>& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns from _r.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @return *this.
     */
    weak_ptr& operator=(
        weak_ptr&& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns from a convertible weak_ptr<Y>.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @return *this.
     */
    template<typename Y>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value,
        weak_ptr&
    >::type operator=(
        weak_ptr<Y>&& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    // -------------------------------------------------------------------------
    // modifiers
    // -------------------------------------------------------------------------

    /**
     * @brief Drops its weak reference and becomes empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        weak_ptr().swap(*this);

        return;
    }

    /**
     * @brief Exchanges the pointers and control blocks of this weak_ptr and _r.
     *
     * @param[in,out] _r  the weak_ptr to exchange with.
     */
    void swap(
        weak_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        element_type* const tp = m_ptr;
        m_ptr = _r.m_ptr;
        _r.m_ptr = tp;

        internal::sp_control_block_base* const tc = m_ctrl;
        m_ctrl = _r.m_ctrl;
        _r.m_ctrl = tc;

        return;
    }

    // -------------------------------------------------------------------------
    // observers
    // -------------------------------------------------------------------------

    /**
     * @brief Counts the shared_ptrs that own the object.
     *
     * @return the count; 0 when empty or expired.
     */
    long use_count() const RE_STD_NOEXCEPT
    {
        return m_ctrl ? static_cast<long>(m_ctrl->use_count()) : 0;
    }

    /**
     * @brief Tests whether no shared_ptr owns the object any more.
     *
     * @return use_count() == 0.
     */
    bool expired() const RE_STD_NOEXCEPT
    {
        return use_count() == 0;
    }

    /**
     * @brief Makes a shared_ptr sharing ownership, if any owner is left: the
     *        check and the new reference are one atomic step.
     *
     * @return the shared_ptr; empty when expired.
     */
    shared_ptr<T> lock() const RE_STD_NOEXCEPT
    {
        if (m_ctrl && m_ctrl->add_ref_if_nonzero())
        {
            // bypass the public ctor (which would also bump). Use the
            // private from_cb_tag_t ctor by friending. Since
            // shared_ptr's ctor that bumps is the copy ctor, and we
            // want to NOT bump (we already did), we use the trick of
            // constructing via a moved-from-empty shared_ptr.
            shared_ptr<T> sp;
            sp.m_ptr = m_ptr;
            sp.m_ctrl = m_ctrl;

            return sp;
        }

        return shared_ptr<T>();
    }

    /**
     * @brief Tests whether its owner comes before _r's, by control block
     *        address.
     *
     * @param[in] _r  the other weak_ptr.
     * @return true when it does.
     */
    template<typename Y>
    bool owner_before(
        const weak_ptr<Y>& _r
    ) const RE_STD_NOEXCEPT
    {
        return m_ctrl < _r.m_ctrl;
    }

    /**
     * @brief Tests whether its owner comes before a shared_ptr's.
     *
     * @param[in] _r  the shared_ptr.
     * @return true when it does.
     */
    template<typename Y>
    bool owner_before(
        const shared_ptr<Y>& _r
    ) const RE_STD_NOEXCEPT
    {
        return m_ctrl < _r.m_ctrl;
    }
};

// =============================================================================
// shared_ptr's weak_ptr-using ctor body  (declared in shared_ptr.hpp)
// =============================================================================

/**
 * @brief Defines shared_ptr's constructor from a weak_ptr: shares ownership if
 *        any owner is left.
 *
 * @warning With exceptions off it leaves the shared_ptr empty instead of
 *          throwing.
 *
 * @param[in] _w  the weak_ptr.
 */
template<typename T>
template<typename Y>
shared_ptr<T>::shared_ptr(
    const weak_ptr<Y>& _w
)
    : m_ptr(0),
      m_ctrl(0)
{
    if (_w.m_ctrl && _w.m_ctrl->add_ref_if_nonzero())
    {
        m_ptr = _w.m_ptr;
        m_ctrl = _w.m_ctrl;
    }
    else
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw bad_weak_ptr();
        #else
            // no exception support — leave empty. Caller is responsible.
        #endif
    }
}

/**
 * @brief Defines shared_ptr::owner_before for a weak_ptr: by control block
 *        address.
 *
 * @param[in] _r  the weak_ptr.
 * @return true when its owner comes first.
 */
template<typename T>
template<typename Y>
bool
shared_ptr<T>::owner_before(
    const weak_ptr<Y>& _r
) const RE_STD_NOEXCEPT
{
    return m_ctrl < _r.m_ctrl;
}

// =============================================================================
// weak_ptr<T[]>  -  array specialization
// =============================================================================
//
// A minimal specialization that mirrors weak_ptr<T> but uses
// element_type* (= T*) for storage and returns shared_ptr<T[]> from
// lock(). weak_ptr never dereferences, so there are no operator*/->/[]
// changes to make.
//
// Conversion rules use the array qualification-only rule, matching
// shared_ptr<T[]>.

// weak_ptr<T[]>
//   class: non-owning reference to an array of unknown bound that a shared_ptr
// owns.
template<typename T>
class weak_ptr<T[]>
{
public:
    // element_type
    //   type: T, the element type.
    typedef T element_type;

    template<typename U>
    friend class weak_ptr;
    template<typename U>
    friend class shared_ptr;

private:
    element_type*                    m_ptr;
    internal::sp_control_block_base* m_ctrl;

public:
    /**
     * @brief Points the weak_ptr<T[]> at _p and _cb, adding a weak reference.
     *
     * @param[in] _p   the first element.
     * @param[in] _cb  its control block.
     */
    void _sp_internal_assign(
        element_type*                    _p,
        internal::sp_control_block_base* _cb
    ) RE_STD_NOEXCEPT
    {
        m_ptr = _p;
        m_ctrl = _cb;
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }

        return;
    }

    /**
     * @brief Makes an empty weak_ptr<T[]>.
     */
    RE_STD_CONSTEXPR
    weak_ptr() RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {
    }

    /**
     * @brief Copies _r, adding a weak reference.
     *
     * @param[in] _r  the weak_ptr to copy.
     */
    weak_ptr(
        const weak_ptr& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }
    }

    /**
     * @brief Makes a weak_ptr observing _r's object.
     *
     * @param[in] _r  the shared_ptr.
     */
    weak_ptr(
        const shared_ptr<T[]>& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.get()),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }
    }

    /**
     * @brief Moves from _r.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @post   _r is empty.
     */
    weak_ptr(
        weak_ptr&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Drops its weak reference: the last reference frees the control
     *        block.
     */
    ~weak_ptr()
    {
        if (m_ctrl)
        {
            m_ctrl->weak_release();
        }
    }

    /**
     * @brief Copy-assigns from _r.
     *
     * @param[in] _r  the weak_ptr to copy.
     * @return *this.
     */
    weak_ptr& operator=(
        const weak_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Observes _r's object instead.
     *
     * @param[in] _r  the shared_ptr.
     * @return *this.
     */
    weak_ptr& operator=(
        const shared_ptr<T[]>& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns from _r.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @return *this.
     */
    weak_ptr& operator=(
        weak_ptr&& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    /**
     * @brief Drops its weak reference and becomes empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        weak_ptr().swap(*this);

        return;
    }

    /**
     * @brief Exchanges the pointers and control blocks of this weak_ptr and _r.
     *
     * @param[in,out] _r  the weak_ptr to exchange with.
     */
    void swap(
        weak_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        element_type* const tp = m_ptr;
        m_ptr = _r.m_ptr;
        _r.m_ptr = tp;

        internal::sp_control_block_base* const tc = m_ctrl;
        m_ctrl = _r.m_ctrl;
        _r.m_ctrl = tc;

        return;
    }

    /**
     * @brief Counts the shared_ptrs that own the object.
     *
     * @return the count; 0 when empty or expired.
     */
    long use_count() const RE_STD_NOEXCEPT
    {
        return m_ctrl ? static_cast<long>(m_ctrl->use_count()) : 0;
    }

    /**
     * @brief Tests whether no shared_ptr owns the object any more.
     *
     * @return use_count() == 0.
     */
    bool expired() const RE_STD_NOEXCEPT
    {
        return use_count() == 0;
    }

    /**
     * @brief Makes a shared_ptr sharing ownership, if any owner is left: the
     *        check and the new reference are one atomic step.
     *
     * @return the shared_ptr; empty when expired.
     */
    shared_ptr<T[]> lock() const RE_STD_NOEXCEPT
    {
        if (m_ctrl && m_ctrl->add_ref_if_nonzero())
        {
            return shared_ptr<T[]>::_sp_internal_from_cb(m_ptr,
                                                         m_ctrl);
        }

        return shared_ptr<T[]>();
    }
};

// =============================================================================
// weak_ptr<T[N]>  -  bounded-array specialization
// =============================================================================

// weak_ptr<T[N]>
//   class: non-owning reference to an array of N elements that a shared_ptr
// owns.
template<typename T,
         std::size_t N>
class weak_ptr<T[N]>
{
public:
    // element_type
    //   type: T, the element type.
    typedef T element_type;

    template<typename U>
    friend class weak_ptr;
    template<typename U>
    friend class shared_ptr;

private:
    element_type*                    m_ptr;
    internal::sp_control_block_base* m_ctrl;

public:
    /**
     * @brief Makes an empty weak_ptr<T[N]>.
     */
    RE_STD_CONSTEXPR
    weak_ptr() RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {}

    /**
     * @brief Copies _r, adding a weak reference.
     *
     * @param[in] _r  the weak_ptr to copy.
     */
    weak_ptr(
        const weak_ptr& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }
    }

    /**
     * @brief Makes a weak_ptr observing _r's object.
     *
     * @param[in] _r  the shared_ptr.
     */
    weak_ptr(
        const shared_ptr<T[N]>& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.get()),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->weak_add_ref();
        }
    }

    /**
     * @brief Moves from _r.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @post   _r is empty.
     */
    weak_ptr(
        weak_ptr&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Drops its weak reference: the last reference frees the control
     *        block.
     */
    ~weak_ptr()
    {
        if (m_ctrl)
        {
            m_ctrl->weak_release();
        }
    }

    /**
     * @brief Copy-assigns from _r.
     *
     * @param[in] _r  the weak_ptr to copy.
     * @return *this.
     */
    weak_ptr& operator=(
        const weak_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Observes _r's object instead.
     *
     * @param[in] _r  the shared_ptr.
     * @return *this.
     */
    weak_ptr& operator=(
        const shared_ptr<T[N]>& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns from _r.
     *
     * @param[in] _r  the weak_ptr to move from.
     * @return *this.
     */
    weak_ptr& operator=(
        weak_ptr&& _r
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    /**
     * @brief Drops its weak reference and becomes empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        weak_ptr().swap(*this);

        return;
    }

    /**
     * @brief Exchanges the pointers and control blocks of this weak_ptr and _r.
     *
     * @param[in,out] _r  the weak_ptr to exchange with.
     */
    void swap(
        weak_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        element_type* const tp = m_ptr; m_ptr = _r.m_ptr; _r.m_ptr = tp;
        internal::sp_control_block_base* const tc = m_ctrl;
        m_ctrl = _r.m_ctrl; _r.m_ctrl = tc;

        return;
    }

    /**
     * @brief Counts the shared_ptrs that own the object.
     *
     * @return the count; 0 when empty or expired.
     */
    long use_count() const RE_STD_NOEXCEPT
    {
        return m_ctrl ? static_cast<long>(m_ctrl->use_count()) : 0;
    }

    /**
     * @brief Tests whether no shared_ptr owns the object any more.
     *
     * @return use_count() == 0.
     */
    bool expired() const RE_STD_NOEXCEPT
    {
        return use_count() == 0;
    }

    /**
     * @brief Makes a shared_ptr sharing ownership, if any owner is left: the
     *        check and the new reference are one atomic step.
     *
     * @return the shared_ptr; empty when expired.
     */
    shared_ptr<T[N]> lock() const RE_STD_NOEXCEPT
    {
        if (m_ctrl && m_ctrl->add_ref_if_nonzero())
        {
            return shared_ptr<T[N]>::_sp_internal_from_cb(m_ptr,
                                                          m_ctrl);
        }

        return shared_ptr<T[N]>();
    }
};

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_WEAK_PTR_HPP
