/*******************************************************************************
* djinterp [re_std]                                               shared_ptr.hpp
*
* shared-ownership smart pointer:
*   shared_ptr<T> holds a strong reference to a managed object. The
* object is destroyed when the LAST shared_ptr to it is destroyed or
* reset. Ref counting is via an internal control block, atomic where
* the compiler supports it (see internal/sp_control_block.hpp).
*
* layout:
*   m_ptr    raw pointer to the managed object (T*)
*   m_ctrl   pointer to the control block
*   Both are independent: the aliasing constructor lets m_ptr point to
*   a sub-object while m_ctrl manages a containing object's lifetime.
*
* known limitations / deferrals (this phase):
*   1. Pointer casts (static/dynamic/const/reinterpret) ship in 4b.
*   2. owner_less ships in 4b.
*   3. get_deleter ships in 4b.
*   4. Atomic shared_ptr ops (atomic_load/store/cas) NOT planned —
*      use std::atomic<shared_ptr<T>> in C++20+ if needed; re_std has
*      no <atomic> equivalent.
*   5. shared_ptr(p, d, alloc) ctor (deleter + allocator together) NOT
*      yet shipped. shared_ptr(p), shared_ptr(p, d), and the
*      allocate_shared path cover the common cases.
*   6. operator<=> deferred (needs <compare>).
*   7. Comparison operators use raw < rather than less<CT>; same
*      caveat as unique_ptr.
*
* HOW TO USE
* ----------
*   Include this header for re_std::shared_ptr, re_std::cb_t and
* re_std::cb_traits, part of re_std's <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/shared_ptr.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_SHARED_PTR_HPP
#define RE_STD_MEMORY_SHARED_PTR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // nullptr_t, ptrdiff_t, size_t

    #if RE_STD_HAS_RTTI
        // std
        #include <typeinfo>  // type_info
    #endif

    #include "./sp_control_block.hpp"  // sp_control_block_base, sp_cb_pointer,
                                       // sp_cb_pointer_alloc
    #include "./allocator_traits.hpp"  // allocator_traits, rebind_alloc
    #include "./default_delete.hpp"  // default_delete
    #include "./unique_ptr.hpp"  // unique_ptr
    #include "../type_traits/enable_if.hpp"  // enable_if
    #include "../type_traits/is_array.hpp"  // is_array
    #include "../type_traits/is_convertible.hpp"  // is_convertible
    #include "../utility/move.hpp"  // move


namespace re_std
{

// forward declarations
template<typename T>
class weak_ptr;  // weak_ptr.hpp's
template<typename T>
class enable_shared_from_this;  // enable_shared_from_this.hpp's

// =============================================================================
// internal: enable_shared_from_this hook
// =============================================================================

/**
 * @brief Does nothing: the catch-all for an object that does not derive from
 *        enable_shared_from_this.
 *
 * @note    In re_std, so the internals' unqualified call finds it; for a
 *          derived object, argument-dependent lookup adds the friend in
 *          enable_shared_from_this, which overload resolution prefers.
 */
inline
void
sp_esft_link(
    ...
) RE_STD_NOEXCEPT
{
    return;
}

// =============================================================================
// shared_ptr<T>
// =============================================================================

// shared_ptr
//   class: shared ownership of an object, released when the last owner goes.
template<typename T>
class shared_ptr
{
public:
    // element_type
    //   type: T, the type of the object owned.
    typedef T element_type;

    // weak_ptr / shared_ptr / esft can poke at m_ptr / m_ctrl directly.
    template<typename U>
    friend class shared_ptr;
    template<typename U>
    friend class weak_ptr;

private:
    element_type*                    m_ptr;
    internal::sp_control_block_base* m_ctrl;

    // from_cb_tag_t
    //   struct: tag for the private constructor that takes a pointer and a
    // control block without bumping the count; make_shared and allocate_shared
    // use it, having built the block with its count at one.
    struct from_cb_tag_t {};

public:
    /**
     * @brief Makes a shared_ptr taking over _p and _cb, without adding a
     *        reference.
     *
     * @note    For make_shared and allocate_shared: public, with a
     *          reserved-looking name, so they need no friendship.
     *
     * @param[in] _p   the object.
     * @param[in] _cb  its control block, its count already 1.
     * @return the shared_ptr.
     */
    template<typename U>
    static
    shared_ptr _sp_internal_from_cb(
        U*                               _p,
        internal::sp_control_block_base* _cb
    ) RE_STD_NOEXCEPT
    {
        shared_ptr r;
        r.m_ptr  = _p;
        r.m_ctrl = _cb;
        sp_esft_link(_cb,
                     _p,
                     _p);

        return r;
    }

    /**
     * @brief Returns the deleter in the control block if its type matches _ti,
     *        for get_deleter; public, as friending a function template is
     *        awkward.
     *
     * @param[in] _ti  the deleter's type.
     * @return the deleter as void*, or null.
     */
    #if RE_STD_HAS_RTTI
        void* _sp_internal_get_deleter(
            const std::type_info& _ti
        ) const RE_STD_NOEXCEPT
        {
            return m_ctrl ? m_ctrl->get_deleter(_ti) : 0;
        }
    #endif

public:
    // NB: this specifier was `private:` and never reopened, which made
    // every constructor, the destructor, get(), operator*, reset() and
    // use_count() on the PRIMARY shared_ptr<T> inaccessible - the class
    // parsed fine and was simply unusable. The array specialisations
    // below get this right (they reopen with `public:` after their member
    // block), which is what the primary was meant to mirror.
    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty shared_ptr.
     */
    RE_STD_CONSTEXPR
    shared_ptr() RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {
    }

    /**
     * @brief Makes an empty shared_ptr from nullptr.
     */
    RE_STD_CONSTEXPR
    shared_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {
    }

    /**
     * @brief Makes a shared_ptr owning _p, to be deleted with delete; links
     *        enable_shared_from_this.
     *
     * @warning If the control block cannot be allocated, the exception goes on
     *          and _p is neither deleted nor kept; std calls the deleter on it.
     *
     * @param[in] _p  the pointer to own; null makes it empty.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    explicit
    shared_ptr(
        Y* _p
    )
        : m_ptr(_p),
          m_ctrl(_p
            ? new internal::sp_cb_pointer<Y, default_delete<Y> >
                  (_p, default_delete<Y>())
            : 0)
    {
        sp_esft_link(m_ctrl,
                     _p,
                     _p);
    }

    /**
     * @brief Makes a shared_ptr owning _p, to be deleted with _d; links
     *        enable_shared_from_this.
     *
     * @warning If the control block cannot be allocated, the exception goes on
     *          and _p is neither deleted nor kept; std calls the deleter on it.
     *
     * @param[in] _p  the pointer to own.
     * @param[in] _d  the deleter.
     */
    template<typename Y,
             typename D,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    shared_ptr(
        Y* _p,
        D  _d
    )
        : m_ptr(_p),
          m_ctrl(new internal::sp_cb_pointer<Y, D>(_p, re_std::move(_d)))
    {
        sp_esft_link(m_ctrl,
                     _p,
                     _p);
    }

    /**
     * @brief Makes a shared_ptr owning nothing but holding _d, which is called
     *        on null when the last owner goes.
     *
     * @warning If the control block cannot be allocated, _d is not called; std
     *          calls it.
     *
     * @param[in] _d  the deleter.
     */
    template<typename D>
    shared_ptr(
        std::nullptr_t,
        D _d
    )
        : m_ptr(0),
          m_ctrl(new internal::sp_cb_pointer<element_type, D>
                     (0, re_std::move(_d)))
    {
    }

    /**
     * @brief Makes a shared_ptr owning _p, to be deleted with _d, its control
     *        block allocated with _a, which it keeps for freeing it.
     *
     * @note    If the control block's construction throws, its storage is freed
     *          and the exception goes on.
     *
     * @param[in] _p  the pointer to own.
     * @param[in] _d  the deleter.
     * @param[in] _a  the allocator.
     */
    template<typename Y,
             typename D,
             typename A,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    shared_ptr(
        Y* _p,
        D  _d,
        A  _a
    )
        : m_ptr(0),
          m_ctrl(0)
    {
        typedef internal::sp_cb_pointer_alloc<Y, D, A> cb_t;
        typedef typename allocator_traits<A>
            ::template rebind_alloc<cb_t>                      alloc_cb_t;
        typedef allocator_traits<alloc_cb_t> cb_traits;

        alloc_cb_t a_cb(_a);
        cb_t* cb = cb_traits::allocate(a_cb,
                                       1);

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                cb_traits::construct(a_cb, cb,
                                     _p, re_std::move(_d), _a);
            }
            catch (...)
            {
                _d(_p);
                cb_traits::deallocate(a_cb,
                                      cb,
                                      1);
                throw;
            }
        #else
            cb_traits::construct(a_cb, cb,
                                 _p, re_std::move(_d), _a);
        #endif

        m_ptr  = _p;
        m_ctrl = cb;
        sp_esft_link(m_ctrl,
                     _p,
                     _p);
    }

    /**
     * @brief Makes a shared_ptr owning nothing but holding _d, its control
     *        block allocated with _a.
     *
     * @param[in] _d  the deleter.
     * @param[in] _a  the allocator.
     */
    template<typename D,
             typename A>
    shared_ptr(
        std::nullptr_t,
        D _d,
        A _a
    )
        : m_ptr(0),
          m_ctrl(0)
    {
        typedef internal::sp_cb_pointer_alloc<element_type, D, A> cb_t;
        typedef typename allocator_traits<A>
            ::template rebind_alloc<cb_t>                            alloc_cb_t;
        typedef allocator_traits<alloc_cb_t> cb_traits;

        alloc_cb_t a_cb(_a);
        cb_t* cb = cb_traits::allocate(a_cb,
                                       1);

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                cb_traits::construct(a_cb, cb,
                                     static_cast<element_type*>(0),
                                     re_std::move(_d), _a);
            }
            catch (...)
            {
                _d(static_cast<element_type*>(0));
                cb_traits::deallocate(a_cb,
                                      cb,
                                      1);
                throw;
            }
        #else
            cb_traits::construct(a_cb, cb,
                                 static_cast<element_type*>(0),
                                 re_std::move(_d), _a);
        #endif

        m_ctrl = cb;
    }

    /**
     * @brief Makes a shared_ptr sharing _r's ownership but pointing at _p: the
     *        aliasing constructor.
     *
     * @param[in] _r  the owner to share.
     * @param[in] _p  the pointer to store.
     */
    template<typename U>
    shared_ptr(
        const shared_ptr<U>& _r,
        element_type*        _p
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }
    }

    /**
     * @brief Makes a shared_ptr taking _r's ownership but pointing at _p: the
     *        aliasing constructor from an rvalue (C++20).
     *
     * @param[in] _r  the owner to take.
     * @param[in] _p  the pointer to store.
     * @post   _r is empty.
     */
    template<typename U>
    shared_ptr(
        shared_ptr<U>&& _r,
        element_type*   _p
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Copies _r, sharing its ownership.
     *
     * @param[in] _r  the shared_ptr to copy.
     */
    shared_ptr(
        const shared_ptr& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }
    }

    /**
     * @brief Converts _r, sharing its ownership, where Y* converts to T*.
     *
     * @param[in] _r  the shared_ptr to copy.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    shared_ptr(
        const shared_ptr<Y>& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }
    }

    /**
     * @brief Moves from _r, taking its ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @post   _r is empty.
     */
    shared_ptr(
        shared_ptr&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Converts _r by moving, taking its ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @post   _r is empty.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
             >::type
         >
    shared_ptr(
        shared_ptr<Y>&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Makes a shared_ptr sharing ownership with _w; declared here,
     *        defined in weak_ptr.hpp.
     *
     * @param[in] _w  the weak_ptr.
     */
    template<typename Y>
    explicit
    shared_ptr(
        const weak_ptr<Y>& _w
    );

    /**
     * @brief Takes ownership from a unique_ptr, keeping its deleter; links
     *        enable_shared_from_this.
     *
     * @note    If the control block cannot be allocated, _u keeps the object.
     *
     * @param[in] _u  the unique_ptr to take from.
     * @post   _u is empty.
     */
    template<typename Y,
             typename D,
             typename = typename enable_if
             <
                 is_convertible<Y*, element_type*>::value
                 && !is_array<Y>::value
             >::type
         >
    shared_ptr(
        unique_ptr<Y, D>&& _u
    )
        : m_ptr(_u.get()),
          m_ctrl(_u.get()
            ? new internal::sp_cb_pointer<Y, D>
                  (_u.get(), re_std::move(_u.get_deleter()))
            : 0)
    {
        if (_u.get())
        {
            sp_esft_link(m_ctrl,
                         _u.get(),
                         _u.get());
        }

        _u.release();
    }

    // -------------------------------------------------------------------------
    // destruction
    // -------------------------------------------------------------------------

    /**
     * @brief Gives up its share: the last owner destroys the object, and the
     *        last reference of either kind frees the control block.
     */
    ~shared_ptr()
    {
        if (m_ctrl)
        {
            m_ctrl->release();
        }
    }

    // -------------------------------------------------------------------------
    // assignment
    // -------------------------------------------------------------------------

    /**
     * @brief Copy-assigns, sharing _r's ownership, by copy and swap.
     *
     * @param[in] _r  the shared_ptr to copy.
     * @return *this.
     */
    shared_ptr& operator=(
        const shared_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Copy-assigns from a convertible shared_ptr<Y>.
     *
     * @param[in] _r  the shared_ptr to copy.
     * @return *this.
     */
    template<typename Y>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value,
        shared_ptr&
    >::type operator=(
        const shared_ptr<Y>& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns, taking _r's ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @return *this.
     */
    shared_ptr& operator=(
        shared_ptr&& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns from a convertible shared_ptr<Y>.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @return *this.
     */
    template<typename Y>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value,
        shared_ptr&
    >::type operator=(
        shared_ptr<Y>&& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    /**
     * @brief Takes ownership from a unique_ptr.
     *
     * @param[in] _u  the unique_ptr to take from.
     * @return *this.
     */
    template<typename Y,
             typename D>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value && !is_array<Y>::value,
        shared_ptr&
    >::type operator=(
        unique_ptr<Y, D>&& _u
    )
    {
        shared_ptr(re_std::move(_u)).swap(*this);

        return *this;
    }

    // -------------------------------------------------------------------------
    // modifiers
    // -------------------------------------------------------------------------

    /**
     * @brief Gives up its share and becomes empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        shared_ptr().swap(*this);

        return;
    }

    /**
     * @brief Owns _p instead, to be deleted with delete.
     *
     * @param[in] _p  the new pointer.
     */
    template<typename Y>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value,
        void
    >::type reset(
        Y* _p
    )
    {
        shared_ptr(_p).swap(*this);
    }

    /**
     * @brief Owns _p instead, to be deleted with _d.
     *
     * @param[in] _p  the new pointer.
     * @param[in] _d  the deleter.
     */
    template<typename Y,
             typename D>
    typename enable_if
    <
        is_convertible<Y*, element_type*>::value,
        void
    >::type reset(
        Y* _p,
        D  _d
    )
    {
        shared_ptr(_p,
                   re_std::move(_d)).swap(*this);
    }

    /**
     * @brief Exchanges the pointers and control blocks of this shared_ptr and
     *        _r.
     *
     * @param[in,out] _r  the shared_ptr to exchange with.
     */
    void swap(
        shared_ptr& _r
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
     * @brief Returns the pointer stored.
     *
     * @return the pointer; null when empty.
     */
    element_type* get() const RE_STD_NOEXCEPT
    {
        return m_ptr;
    }

    /**
     * @brief Returns the object pointed at.
     *
     * @pre get() is not null.
     * @return *get().
     */
    element_type& operator*() const RE_STD_NOEXCEPT
    {
        return *m_ptr;
    }

    /**
     * @brief Returns the pointer stored, for member access.
     *
     * @pre get() is not null.
     * @return get().
     */
    element_type* operator->() const RE_STD_NOEXCEPT
    {
        return m_ptr;
    }

    /**
     * @brief Counts the shared_ptrs sharing this ownership.
     *
     * @note    Only a snapshot when other threads hold copies.
     *
     * @return the count; 0 when empty.
     */
    long use_count() const RE_STD_NOEXCEPT
    {
        return m_ctrl ? static_cast<long>(m_ctrl->use_count()) : 0;
    }

    /**
     * @brief Tests whether it is the only owner.
     *
     * @note    Deprecated in C++17 and removed in C++20; re_std keeps it.
     *
     * @return use_count() == 1.
     */
    bool unique() const RE_STD_NOEXCEPT
    {
        return use_count() == 1;
    }

    /**
     * @brief Tests whether the pointer stored is not null.
     *
     * @return get() != nullptr.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ptr != 0;
    }

    /**
     * @brief Tests whether its owner comes before _r's, by control block
     *        address.
     *
     * @param[in] _r  the other shared_ptr.
     * @return true when it does.
     */
    template<typename Y>
    bool owner_before(
        const shared_ptr<Y>& _r
    ) const RE_STD_NOEXCEPT
    {
        return m_ctrl < _r.m_ctrl;
    }

    /**
     * @brief Tests whether its owner comes before a weak_ptr's; defined in
     *        weak_ptr.hpp.
     *
     * @param[in] _r  the weak_ptr.
     * @return true when it does.
     */
    template<typename Y>
    bool owner_before(
        const weak_ptr<Y>& _r
    ) const RE_STD_NOEXCEPT;
};

// =============================================================================
// comparison operators
// =============================================================================

/**
 * @brief Compares the pointers two shared_ptrs store with ==.
 *
 * @param[in] _a  the left shared_ptr.
 * @param[in] _b  the right shared_ptr.
 * @return _a.get() == _b.get().
 */
template<typename T1,
         typename T2>
inline
bool
operator==(
    const shared_ptr<T1>& _a,
    const shared_ptr<T2>& _b
) RE_STD_NOEXCEPT
{
    return _a.get() == _b.get();
}

/**
 * @brief Compares the pointers two shared_ptrs store with !=.
 *
 * @param[in] _a  the left shared_ptr.
 * @param[in] _b  the right shared_ptr.
 * @return _a.get() != _b.get().
 */
template<typename T1,
         typename T2>
inline
bool
operator!=(
    const shared_ptr<T1>& _a,
    const shared_ptr<T2>& _b
) RE_STD_NOEXCEPT
{
    return _a.get() != _b.get();
}

/**
 * @brief Compares the pointers two shared_ptrs store with <.
 *
 * @param[in] _a  the left shared_ptr.
 * @param[in] _b  the right shared_ptr.
 * @return _a.get() < _b.get().
 */
template<typename T1,
         typename T2>
inline
bool
operator<(
    const shared_ptr<T1>& _a,
    const shared_ptr<T2>& _b
) RE_STD_NOEXCEPT
{
    return _a.get() < _b.get();
}

/**
 * @brief Compares the pointers two shared_ptrs store with <=.
 *
 * @param[in] _a  the left shared_ptr.
 * @param[in] _b  the right shared_ptr.
 * @return !(_b < _a).
 */
template<typename T1,
         typename T2>
inline
bool
operator<=(
    const shared_ptr<T1>& _a,
    const shared_ptr<T2>& _b
) RE_STD_NOEXCEPT
{
    return !(_b < _a);
}

/**
 * @brief Compares the pointers two shared_ptrs store with >.
 *
 * @param[in] _a  the left shared_ptr.
 * @param[in] _b  the right shared_ptr.
 * @return _b < _a.
 */
template<typename T1,
         typename T2>
inline
bool
operator>(
    const shared_ptr<T1>& _a,
    const shared_ptr<T2>& _b
) RE_STD_NOEXCEPT
{
    return _b < _a;
}

/**
 * @brief Compares the pointers two shared_ptrs store with >=.
 *
 * @param[in] _a  the left shared_ptr.
 * @param[in] _b  the right shared_ptr.
 * @return !(_a < _b).
 */
template<typename T1,
         typename T2>
inline
bool
operator>=(
    const shared_ptr<T1>& _a,
    const shared_ptr<T2>& _b
) RE_STD_NOEXCEPT
{
    return !(_a < _b);
}

/**
 * @brief Compares a shared_ptr with nullptr: _a == nullptr.
 *
 * @param[in] _a  the shared_ptr.
 * @return true when _a stores null.
 */
template<typename T>
inline
bool
operator==(
    const shared_ptr<T>& _a,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return !_a;
}

/**
 * @brief Compares nullptr with a shared_ptr: nullptr == _a.
 *
 * @param[in] _a  the shared_ptr.
 * @return true when _a stores null.
 */
template<typename T>
inline
bool
operator==(
    std::nullptr_t,
    const shared_ptr<T>& _a
) RE_STD_NOEXCEPT
{
    return !_a;
}

/**
 * @brief Compares a shared_ptr with nullptr: _a != nullptr.
 *
 * @param[in] _a  the shared_ptr.
 * @return true when _a stores a pointer.
 */
template<typename T>
inline
bool
operator!=(
    const shared_ptr<T>& _a,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_a);
}

/**
 * @brief Compares nullptr with a shared_ptr: nullptr != _a.
 *
 * @param[in] _a  the shared_ptr.
 * @return true when _a stores a pointer.
 */
template<typename T>
inline
bool
operator!=(
    std::nullptr_t,
    const shared_ptr<T>& _a
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_a);
}

// =============================================================================
// shared_ptr<T[]>  -  array specialization
// =============================================================================
//
// Differs from the primary template in:
//   - element_type is T (the element), not the array itself
//   - m_ptr is element_type*, not T(*)[]
//   - operator[] replaces operator* / operator->
//   - conversion from shared_ptr<Y[]> requires Y(*)[] -> T(*)[]
//     (qualification only, no covariance — same rule as unique_ptr<T[]>)
//   - the default deleter is default_delete<T[]>, which uses delete[]
//
// shared_ptr<T[N]> (bounded array) is NOT YET implemented; it follows the
// same template structure with N as a non-type parameter. Will ship in
// a follow-up.

// shared_ptr<T[]>
//   class: shared ownership of an array of unknown bound, deleted with
// delete[].
template<typename T>
class shared_ptr<T[]>
{
public:
    // element_type
    //   type: T, the element type: a shared_ptr<T[]> points to T.
    typedef T element_type;

    template<typename U>
    friend class shared_ptr;
    template<typename U>
    friend class weak_ptr;

private:
    element_type*                    m_ptr;
    internal::sp_control_block_base* m_ctrl;

public:
    /**
     * @brief Makes a shared_ptr<T[]> taking over _p and _cb, without adding a
     *        reference.
     *
     * @note    For make_shared and allocate_shared: public, with a
     *          reserved-looking name, so they need no friendship.
     *
     * @param[in] _p   the first element.
     * @param[in] _cb  its control block.
     * @return the shared_ptr.
     */
    template<typename U>
    static
    shared_ptr _sp_internal_from_cb(
        U*                               _p,
        internal::sp_control_block_base* _cb
    ) RE_STD_NOEXCEPT
    {
        shared_ptr r;
        r.m_ptr  = _p;
        r.m_ctrl = _cb;

        // no esft for arrays — shared_from_this is not meaningful for
        // array element types.
        return r;
    }

    // ---- ctors ----

    /**
     * @brief Makes an empty shared_ptr<T[]>.
     */
    RE_STD_CONSTEXPR
    shared_ptr() RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {
    }

    /**
     * @brief Makes an empty shared_ptr<T[]> from nullptr.
     */
    RE_STD_CONSTEXPR
    shared_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {
    }

    /**
     * @brief Makes a shared_ptr<T[]> owning the array _p, to be deleted with
     *        delete[]; Y(*)[] must convert to T(*)[] by qualification only.
     *
     * @warning If the control block cannot be allocated, the exception goes on
     *          and _p is neither deleted nor kept; std calls the deleter on it.
     *
     * @param[in] _p  the array to own; null makes it empty.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y(*)[], element_type(*)[]>::value
             >::type
         >
    explicit
    shared_ptr(
        Y* _p
    )
        : m_ptr(_p),
          m_ctrl(_p
            ? new internal::sp_cb_pointer<Y, default_delete<Y[]> >
                  (_p, default_delete<Y[]>())
            : 0)
    {
    }

    /**
     * @brief Makes a shared_ptr<T[]> owning the array _p, to be deleted with
     *        _d.
     *
     * @warning If the control block cannot be allocated, the exception goes on
     *          and _p is neither deleted nor kept; std calls the deleter on it.
     *
     * @param[in] _p  the array to own.
     * @param[in] _d  the deleter.
     */
    template<typename Y,
             typename D,
             typename = typename enable_if
             <
                 is_convertible<Y(*)[], element_type(*)[]>::value
             >::type
         >
    shared_ptr(
        Y* _p,
        D  _d
    )
        : m_ptr(_p),
          m_ctrl(new internal::sp_cb_pointer<Y, D>(_p, re_std::move(_d)))
    {
    }

    /**
     * @brief Makes a shared_ptr<T[]> sharing _r's ownership but pointing at _p:
     *        the aliasing constructor.
     *
     * @param[in] _r  the owner to share.
     * @param[in] _p  the pointer to store.
     */
    template<typename U>
    shared_ptr(
        const shared_ptr<U>& _r,
        element_type*        _p
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }
    }

    /**
     * @brief Makes a shared_ptr<T[]> taking _r's ownership but pointing at _p.
     *
     * @param[in] _r  the owner to take.
     * @param[in] _p  the pointer to store.
     * @post   _r is empty.
     */
    template<typename U>
    shared_ptr(
        shared_ptr<U>&& _r,
        element_type*   _p
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Copies _r, sharing its ownership.
     *
     * @param[in] _r  the shared_ptr to copy.
     */
    shared_ptr(
        const shared_ptr& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }
    }

    /**
     * @brief Moves from _r, taking its ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @post   _r is empty.
     */
    shared_ptr(
        shared_ptr&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Converts a shared_ptr<Y[]>, sharing its ownership.
     *
     * @param[in] _r  the shared_ptr to copy.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y(*)[], element_type(*)[]>::value
             >::type
         >
    shared_ptr(
        const shared_ptr<Y[]>& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }
    }

    /**
     * @brief Converts a shared_ptr<Y[]> by moving, taking its ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @post   _r is empty.
     */
    template<typename Y,
             typename = typename enable_if
             <
                 is_convertible<Y(*)[], element_type(*)[]>::value
             >::type
         >
    shared_ptr(
        shared_ptr<Y[]>&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    // ---- dtor ----

    /**
     * @brief Gives up its share: the last owner destroys the array.
     */
    ~shared_ptr()
    {
        if (m_ctrl)
        {
            m_ctrl->release();
        }
    }

    // ---- assignment ----

    /**
     * @brief Copy-assigns, sharing _r's ownership.
     *
     * @param[in] _r  the shared_ptr to copy.
     * @return *this.
     */
    shared_ptr& operator=(
        const shared_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns, taking _r's ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @return *this.
     */
    shared_ptr& operator=(
        shared_ptr&& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    // ---- modifiers ----

    /**
     * @brief Gives up its share and becomes empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        shared_ptr().swap(*this);

        return;
    }

    /**
     * @brief Exchanges the pointers and control blocks of this shared_ptr<T[]>
     *        and _r.
     *
     * @param[in,out] _r  the shared_ptr to exchange with.
     */
    void swap(
        shared_ptr& _r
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

    // ---- observers ----

    /**
     * @brief Returns the pointer to the first element.
     *
     * @return the pointer; null when empty.
     */
    element_type* get() const RE_STD_NOEXCEPT
    {
        return m_ptr;
    }

    /**
     * @brief Returns element _i.
     *
     * @param[in] _i  the index.
     * @pre    get() is not null, and _i is within the array.
     * @return get()[_i].
     */
    element_type& operator[](
        std::ptrdiff_t _i
    ) const RE_STD_NOEXCEPT
    {
        return m_ptr[_i];
    }

    /**
     * @brief Counts the shared_ptrs sharing this ownership.
     *
     * @return the count; 0 when empty.
     */
    long use_count() const RE_STD_NOEXCEPT
    {
        return m_ctrl ? static_cast<long>(m_ctrl->use_count()) : 0;
    }

    /**
     * @brief Tests whether it is the only owner; deprecated in C++17, kept.
     *
     * @return use_count() == 1.
     */
    bool unique() const RE_STD_NOEXCEPT
    {
        return use_count() == 1;
    }

    /**
     * @brief Tests whether the pointer stored is not null.
     *
     * @return get() != nullptr.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ptr != 0;
    }

    /**
     * @brief Tests whether its owner comes before _r's, by control block
     *        address.
     *
     * @param[in] _r  the other shared_ptr.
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
// shared_ptr<T[N]>  -  bounded-array specialization
// =============================================================================
//
// Same shape as shared_ptr<T[]>, but the type encodes N. Conversions:
//   - shared_ptr<T[N]> -> shared_ptr<T[]>   IS provided (decay)
//   - shared_ptr<T[N]> <-> shared_ptr<U[N]> with qualification-only
//     convertibility is NOT YET provided. Add when needed.

// shared_ptr<T[N]>
//   class: shared ownership of an array of N elements, deleted with delete[].
template<typename T,
         std::size_t N>
class shared_ptr<T[N]>
{
public:
    // element_type
    //   type: T, the element type: a shared_ptr<T[N]> points to T.
    typedef T element_type;

    template<typename U>
    friend class shared_ptr;
    template<typename U>
    friend class weak_ptr;

private:
    element_type*                    m_ptr;
    internal::sp_control_block_base* m_ctrl;

public:
    /**
     * @brief Makes a shared_ptr<T[N]> taking over _p and _cb, without adding a
     *        reference.
     *
     * @note    For make_shared and allocate_shared: public, with a
     *          reserved-looking name, so they need no friendship.
     *
     * @param[in] _p   the first element.
     * @param[in] _cb  its control block.
     * @return the shared_ptr.
     */
    template<typename U>
    static
    shared_ptr _sp_internal_from_cb(
        U*                               _p,
        internal::sp_control_block_base* _cb
    ) RE_STD_NOEXCEPT
    {
        shared_ptr r;
        r.m_ptr  = _p;
        r.m_ctrl = _cb;

        return r;
    }

    /**
     * @brief Makes an empty shared_ptr<T[N]>.
     */
    RE_STD_CONSTEXPR
    shared_ptr() RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {}

    /**
     * @brief Makes an empty shared_ptr<T[N]> from nullptr.
     */
    RE_STD_CONSTEXPR
    shared_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_ptr(0),
          m_ctrl(0)
    {}

    /**
     * @brief Copies _r, sharing its ownership.
     *
     * @param[in] _r  the shared_ptr to copy.
     */
    shared_ptr(
        const shared_ptr& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }
    }

    /**
     * @brief Moves from _r, taking its ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @post   _r is empty.
     */
    shared_ptr(
        shared_ptr&& _r
    ) RE_STD_NOEXCEPT
        : m_ptr(_r.m_ptr),
          m_ctrl(_r.m_ctrl)
    {
        _r.m_ptr = 0;
        _r.m_ctrl = 0;
    }

    /**
     * @brief Gives up its share: the last owner destroys the array.
     */
    ~shared_ptr()
    {
        if (m_ctrl)
        {
            m_ctrl->release();
        }
    }

    /**
     * @brief Copy-assigns, sharing _r's ownership.
     *
     * @param[in] _r  the shared_ptr to copy.
     * @return *this.
     */
    shared_ptr& operator=(
        const shared_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(_r).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns, taking _r's ownership.
     *
     * @param[in] _r  the shared_ptr to move from.
     * @return *this.
     */
    shared_ptr& operator=(
        shared_ptr&& _r
    ) RE_STD_NOEXCEPT
    {
        shared_ptr(re_std::move(_r)).swap(*this);

        return *this;
    }

    /**
     * @brief Gives up its share and becomes empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        shared_ptr().swap(*this);

        return;
    }

    /**
     * @brief Exchanges the pointers and control blocks of this shared_ptr<T[N]>
     *        and _r.
     *
     * @param[in,out] _r  the shared_ptr to exchange with.
     */
    void swap(
        shared_ptr& _r
    ) RE_STD_NOEXCEPT
    {
        element_type* const tp = m_ptr; m_ptr = _r.m_ptr; _r.m_ptr = tp;
        internal::sp_control_block_base* const tc = m_ctrl;
        m_ctrl = _r.m_ctrl; _r.m_ctrl = tc;

        return;
    }

    /**
     * @brief Returns the pointer to the first element.
     *
     * @return the pointer; null when empty.
     */
    element_type* get() const RE_STD_NOEXCEPT
    {
        return m_ptr;
    }

    /**
     * @brief Returns element _i.
     *
     * @param[in] _i  the index.
     * @pre    get() is not null, and _i is within the array.
     * @return get()[_i].
     */
    element_type& operator[](
        std::ptrdiff_t _i
    ) const RE_STD_NOEXCEPT
    {
        return m_ptr[_i];
    }

    /**
     * @brief Counts the shared_ptrs sharing this ownership.
     *
     * @return the count; 0 when empty.
     */
    long use_count() const RE_STD_NOEXCEPT
    {
        return m_ctrl ? static_cast<long>(m_ctrl->use_count()) : 0;
    }

    /**
     * @brief Tests whether it is the only owner; deprecated in C++17, kept.
     *
     * @return use_count() == 1.
     */
    bool unique() const RE_STD_NOEXCEPT
    {
        return use_count() == 1;
    }

    /**
     * @brief Tests whether the pointer stored is not null.
     *
     * @return get() != nullptr.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ptr != 0;
    }

    /**
     * @brief Tests whether its owner comes before _r's, by control block
     *        address.
     *
     * @param[in] _r  the other shared_ptr.
     * @return true when it does.
     */
    template<typename Y>
    bool owner_before(
        const shared_ptr<Y>& _r
    ) const RE_STD_NOEXCEPT
    {
        return m_ctrl < _r.m_ctrl;
    }

    /**
     * @brief Converts to shared_ptr<T[]>, sharing ownership: the array decays.
     *
     * @return the shared_ptr<T[]>.
     */
    operator shared_ptr<T[] >() const RE_STD_NOEXCEPT
    {
        if (m_ctrl)
        {
            m_ctrl->add_ref();
        }

        return shared_ptr<T[]>::_sp_internal_from_cb(m_ptr,
                                                     m_ctrl);
    }
};

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SHARED_PTR_HPP
