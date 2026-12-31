/*******************************************************************************
* re_std [memory]                                                 unique_ptr.hpp
*
* exclusive-ownership smart pointer:
*   unique_ptr<T, D>      single object
*   unique_ptr<T[], D>    array
*
* both specialisations are move-only (copy ctor and copy-assignment are
* deleted). on destruction, the deleter is invoked on the held pointer
* if it is non-null. Ownership transfers via move construction, move
* assignment, or release()+reset() pairs.
*
* deleter selection:
*   D defaults to re_std::default_delete<T> for the single form and
*   re_std::default_delete<T[]> for the array form.
*
* pointer type detection:
*   pointer = D::pointer if defined, else T*. The detection idiom is
*   the same void_t-based approach used by allocator_traits.
*
* converting moves:
*   unique_ptr<U, E> -> unique_ptr<T, D> is enabled when:
*     - U* is convertible to T*
*     - U is not an array
*     - either D is a reference and E is the same type, or
*       D is non-reference and E is convertible to D
*   The array specialisation has stricter rules (qualification-conversion
*   only on the element type) per [unique.ptr.runtime.ctor].
*
* known limitations / deferrals:
*   1. NO EMPTY-BASE OPTIMISATION. The deleter is held by value as a
*      member, not as a private base. sizeof(unique_ptr<T>) is therefore
*      sizeof(T*) + sizeof(D) + alignment padding, not sizeof(T*) for
*      stateless deleters. Will be revisited when re_std ships a
*      compressed_pair helper.
*
*   2. Comparison operators use raw operator< rather than less<CT>.
*      Std mandates less<common_type_t<P1,P2>> for total order on
*      pointers; raw < gives the same result on every flat-memory
*      architecture in production today. Will be fixed when re_std
*      ships <functional>.
*
*   3. operator<=> deferred (needs <compare>).
*
*   4. hash<unique_ptr> deferred (needs re_std::hash).
*
*   5. Reference deleters (D = X&) work for the simple cases but the
*      full constructor-overload table for reference D per
*      [unique.ptr.single.ctor] is not exhaustively implemented. Use
*      with caution.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unique_ptr and re_std::deleter_type, part of
* re_std's <memory>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/memory/unique_ptr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNIQUE_PTR_HPP
#define RE_STD_MEMORY_UNIQUE_PTR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // size_t, ptrdiff_t, nullptr_t

    #include "./default_delete.hpp"                     // default_delete
    #include "../type_traits/integral_constant.hpp"     // integral_constant
    #include "../type_traits/enable_if.hpp"             // enable_if
    #include "../type_traits/is_array.hpp"              // is_array
    #include "../type_traits/is_convertible.hpp"        // is_convertible
    #include "../type_traits/is_reference.hpp"          // is_reference
    #include "../type_traits/is_same.hpp"               // is_same
    #include "../type_traits/remove_reference.hpp"      // remove_reference
    #include "../type_traits/add_lvalue_reference.hpp"  // add_lvalue_reference
    #include "../type_traits/void_t.hpp"                // void_t
    #include "../utility/move.hpp"                      // move
    #include "../utility/forward.hpp"                   // forward


namespace re_std
{

// =============================================================================
// internal: pointer-type detection
// =============================================================================

namespace internal
{

    // up_pointer<D, T>::type
    //   trait: D::pointer if defined, else T*. Used to compute
    // unique_ptr's pointer typedef.

    // up_pointer
    //   trait: unique_ptr's pointer: T*, where the deleter has no pointer type.
    template<typename D,
             typename T,
             typename = void>
    struct up_pointer
    {
        // type
        //   type: T*.
        typedef T* type;
    };

    // up_pointer<D, T, void_t<...> >
    //   trait: unique_ptr's pointer: the deleter's own pointer type.
    template<typename D,
             typename T>
    struct up_pointer
    <
        D,
        T,
        void_t<typename remove_reference<D>::type::pointer>
    >
    {
        // type
        //   type: D's pointer type, its reference removed first.
        typedef typename remove_reference<D>::type::pointer type;
    };

    // up_safe_array_conversion<From, To>
    //   trait: true if a unique_ptr<From[]> -> unique_ptr<To[]> array
    // conversion is allowed. Per [unique.ptr.runtime.ctor], this
    // requires that From(*)[] is convertible to To(*)[] — i.e. only
    // qualification conversions on the element type, never derived-
    // to-base.

    // up_safe_array_conversion
    //   trait: whether a From* may convert to an array unique_ptr's To*: only
    // adding cv-qualifiers, never a derived-to-base step.
    template<typename From,
             typename To>
    struct up_safe_array_conversion
        : integral_constant<bool, is_convertible<From(*)[], To(*)[]>::value>
    {
    };

}  // internal
// =============================================================================
// unique_ptr<T, D>  -  single-object specialisation
// =============================================================================

// unique_ptr<T, D>
//   class: exclusive-ownership smart pointer for a single T.
template<typename T,
         typename D = default_delete<T> >
class unique_ptr
{
public:
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // pointer
    //   type: D::pointer where D has one, else T*.
    typedef typename internal::up_pointer<D, T>::type pointer;

    // element_type
    //   type: T, the type of the object owned.
    typedef T element_type;

    // deleter_type
    //   type: D, the type of the deleter.
    typedef D deleter_type;

private:
    pointer      m_ptr;
    deleter_type m_del;

    /**
     * @brief Copying and copy assignment are deleted: ownership is unique.
     */
    RE_STD_DELETED_FN(unique_ptr(const unique_ptr&))
    RE_STD_DELETED_FN(unique_ptr& operator=(const unique_ptr&))

public:
    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty unique_ptr with a value-initialized deleter.
     *
     * @note    std removes it for a pointer or reference D, which value
     *          initialization cannot make usable ([unique.ptr.single.ctor]/1);
     *          here it is not constrained.
     */
    RE_STD_CONSTEXPR unique_ptr() RE_STD_NOEXCEPT
        : m_ptr()
        , m_del()
    {
    }

    /**
     * @brief Makes an empty unique_ptr from nullptr, as the default constructor
     *        does.
     */
    RE_STD_CONSTEXPR
    unique_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_ptr(),
          m_del()
    {
    }

    /**
     * @brief Makes a unique_ptr owning _p, with a value-initialized deleter.
     *
     * @param[in] _p  the pointer to own.
     */
    explicit
    unique_ptr(
        pointer _p
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_del()
    {
    }

    /**
     * @brief Makes a unique_ptr owning _p, its deleter copied from _d, or bound
     *        to it when D is a reference.
     *
     * @note    A reference D is not tested in every form; the header says so.
     *
     * @param[in] _p  the pointer to own.
     * @param[in] _d  the deleter.
     */
    unique_ptr(
        pointer                                      _p,
        typename add_lvalue_reference<const D>::type _d
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_del(_d)
    {
    }

    /**
     * @brief Makes a unique_ptr owning _p, its deleter moved from _d; for a
     *        non-reference D.
     *
     * @param[in] _p  the pointer to own.
     * @param[in] _d  the deleter.
     */
    unique_ptr(
        pointer                              _p,
        typename remove_reference<D>::type&& _d
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_del(re_std::move(_d))
    {
    }

    /**
     * @brief Moves from _other: its pointer and its deleter.
     *
     * @param[in] _other  the unique_ptr to move from.
     * @post   _other is empty.
     */
    unique_ptr(
        unique_ptr&& _other
    ) RE_STD_NOEXCEPT
        : m_ptr(_other.release()),
          m_del(re_std::forward<D>(_other.m_del))
    {
    }

    /**
     * @brief Converts from a unique_ptr<U, E>, moving its pointer and deleter.
     *
     * @note    Only where U's pointer converts to pointer, U is not an array,
     *          and E is D for a reference D, or converts to D otherwise
     *          ([unique.ptr.single.ctor]/14).
     *
     * @param[in] _other  the unique_ptr to move from.
     * @post   _other is empty.
     */
    template<typename U,
             typename E,
             typename = typename enable_if
             <
                 is_convertible
                 <
                     typename unique_ptr<U, E>::pointer,
                     pointer
                 >::value
                 && !is_array<U>::value
                 && (
                     (
                         is_reference<D>::value
                         && is_same<E, D>::value
                     )
                     || (
                         !is_reference<D>::value
                         && is_convertible<E, D>::value
                     )
                 )
             >::type
         >
    unique_ptr(
        unique_ptr<U, E>&& _other
    ) RE_STD_NOEXCEPT
        : m_ptr(_other.release()),
          m_del(re_std::forward<E>(_other.get_deleter()))
    {
    }

    // -------------------------------------------------------------------------
    // destruction
    // -------------------------------------------------------------------------

    /**
     * @brief Destroys the object owned, if any, through the deleter.
     */
    ~unique_ptr()
    {
        if (m_ptr != pointer())
        {
            m_del(m_ptr);
        }
    }

    // -------------------------------------------------------------------------
    // assignment
    // -------------------------------------------------------------------------

    /**
     * @brief Move-assigns: the object owned goes, then _other's pointer and
     *        deleter come.
     *
     * @param[in] _other  the unique_ptr to move from.
     * @return *this.
     */
    unique_ptr& operator=(
        unique_ptr&& _other
    ) RE_STD_NOEXCEPT
    {
        reset(_other.release());
        m_del = re_std::forward<D>(_other.m_del);

        return *this;
    }

    /**
     * @brief Move-assigns from a convertible unique_ptr<U, E>.
     *
     * @param[in] _other  the unique_ptr to move from.
     * @return *this.
     */
    template<typename U,
             typename E>
    typename enable_if
    <
        is_convertible
        <
            typename unique_ptr<U, E>::pointer,
            pointer
        >::value
        && !is_array<U>::value,
        unique_ptr&
    >::type operator=(
        unique_ptr<U, E>&& _other
    ) RE_STD_NOEXCEPT
    {
        reset(_other.release());
        m_del = re_std::forward<E>(_other.get_deleter());

        return *this;
    }

    /**
     * @brief Empties the unique_ptr, destroying the object owned.
     *
     * @return *this.
     */
    unique_ptr& operator=(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
    {
        reset();

        return *this;
    }

    // -------------------------------------------------------------------------
    // observers
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the object owned.
     *
     * @pre get() is not null.
     * @return *get().
     */
    typename add_lvalue_reference<T>::type operator*() const
    {
        return *m_ptr;
    }

    /**
     * @brief Returns the pointer owned, for member access.
     *
     * @pre get() is not null.
     * @return get().
     */
    pointer operator->() const RE_STD_NOEXCEPT
    {
        return m_ptr;
    }

    /**
     * @brief Returns the pointer owned, keeping it.
     *
     * @return the pointer; null when empty.
     */
    pointer get() const RE_STD_NOEXCEPT
    {
        return m_ptr;
    }

    /**
     * @brief Returns the deleter.
     *
     * @return a reference to it.
     */
    deleter_type& get_deleter() RE_STD_NOEXCEPT
    {
        return m_del;
    }

    /**
     * @brief Returns the deleter of a const unique_ptr.
     *
     * @return a const reference to it.
     */
    const deleter_type& get_deleter() const RE_STD_NOEXCEPT
    {
        return m_del;
    }

    /**
     * @brief Tests whether it owns an object.
     *
     * @return get() != nullptr.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ptr != pointer();
    }

    // -------------------------------------------------------------------------
    // modifiers
    // -------------------------------------------------------------------------

    /**
     * @brief Gives up ownership without destroying the object.
     *
     * @post The unique_ptr is empty; the caller owns the object.
     * @return the pointer it owned.
     */
    pointer release() RE_STD_NOEXCEPT
    {
        pointer old = m_ptr;
        m_ptr = pointer();

        return old;
    }

    /**
     * @brief Owns _p instead, then destroys the object owned before, if any.
     *
     * @param[in] _p  the new pointer; null by default.
     */
    void reset(
        pointer _p = pointer()
    ) RE_STD_NOEXCEPT
    {
        pointer old = m_ptr;
        m_ptr = _p;
        if (old != pointer())
        {
            m_del(old);
        }

        return;
    }

    /**
     * @brief Exchanges the pointers and deleters of this unique_ptr and _other.
     *
     * @param[in,out] _other  the unique_ptr to exchange with.
     */
    void swap(
        unique_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        // manual two-step swap for the pointer; for the deleter we use
        // re_std::swap when it lands. For now this is correct for any
        // movable deleter.
        pointer tmp_p = m_ptr;
        m_ptr = _other.m_ptr;
        _other.m_ptr = tmp_p;

        // deleter swap via move-construct + move-assign.
        deleter_type tmp_d = re_std::move(m_del);
        m_del = re_std::move(_other.m_del);
        _other.m_del = re_std::move(tmp_d);

        return;
    }
};

// =============================================================================
// unique_ptr<T[], D>  -  array specialisation
// =============================================================================

// unique_ptr<T[], D>
//   class: exclusive-ownership smart pointer for a heap-allocated array
// of T. Differs from the single form in:
//     - operator[] replaces operator* and operator->
//     - converting ctors use the much stricter qualification-conversion
//       rule (no derived-to-base array conversions)
//     - reset() can take any pointer convertible-via-array to T*, not
//       just exactly T*
template<typename T,
         typename D>
class unique_ptr<T[], D>
{
public:
    // pointer
    //   type: D::pointer where D has one, else T*.
    typedef typename internal::up_pointer<D, T>::type pointer;

    // element_type
    //   type: T, the element type of the array owned.
    typedef T element_type;

    // deleter_type
    //   type: D, the type of the deleter.
    typedef D deleter_type;

private:
    pointer      m_ptr;
    deleter_type m_del;

    /**
     * @brief Copying and copy assignment are deleted: ownership is unique.
     */
    RE_STD_DELETED_FN(unique_ptr(const unique_ptr&))
    RE_STD_DELETED_FN(unique_ptr& operator=(const unique_ptr&))

public:
    // ---- ctors ----

    /**
     * @brief Makes an empty unique_ptr<T[]> with a value-initialized
     *        deleter.
     */
    RE_STD_CONSTEXPR unique_ptr() RE_STD_NOEXCEPT
        : m_ptr()
        , m_del()
    {
    }

    /**
     * @brief Makes an empty unique_ptr<T[]> from nullptr.
     */
    RE_STD_CONSTEXPR
    unique_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_ptr(),
          m_del()
    {
    }

    /**
     * @brief Makes a unique_ptr<T[]> owning _p, with a value-initialized
     *        deleter.
     *
     * @note    Only for a U that meets the array rule for qualification
     *          conversions; a raw T* always does.
     *
     * @param[in] _p  the pointer to own.
     */
    template<typename U,
             typename = typename enable_if
             <
                 is_same<U, pointer>::value
                 || (
                     is_same<pointer, element_type*>::value
                     && is_convertible<U(*)[], element_type(*)[]>::value
                 )
             >::type
         >
    explicit
    unique_ptr(
        U _p
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_del()
    {
    }

    /**
     * @brief Makes a unique_ptr<T[]> owning _p, its deleter copied from _d, or
     *        bound to it when D is a reference.
     *
     * @param[in] _p  the pointer to own.
     * @param[in] _d  the deleter.
     */
    template<typename U,
             typename = typename enable_if
             <
                 is_same<U, pointer>::value
                 || (
                     is_same<pointer, element_type*>::value
                     && is_convertible<U(*)[], element_type(*)[]>::value
                 )
             >::type
         >
    unique_ptr(
        U                                            _p,
        typename add_lvalue_reference<const D>::type _d
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_del(_d)
    {
    }

    /**
     * @brief Makes a unique_ptr<T[]> owning _p, its deleter moved from _d.
     *
     * @param[in] _p  the pointer to own.
     * @param[in] _d  the deleter.
     */
    template<typename U,
             typename = typename enable_if
             <
                 is_same<U, pointer>::value
                 || (
                     is_same<pointer, element_type*>::value
                     && is_convertible<U(*)[], element_type(*)[]>::value
                 )
             >::type
         >
    unique_ptr(
        U                                    _p,
        typename remove_reference<D>::type&& _d
    ) RE_STD_NOEXCEPT
        : m_ptr(_p),
          m_del(re_std::move(_d))
    {
    }

    /**
     * @brief Moves from _other: its pointer and its deleter.
     *
     * @param[in] _other  the unique_ptr to move from.
     * @post   _other is empty.
     */
    unique_ptr(
        unique_ptr&& _other
    ) RE_STD_NOEXCEPT
        : m_ptr(_other.release()),
          m_del(re_std::forward<D>(_other.m_del))
    {
    }

    /**
     * @brief Converts from a unique_ptr<U[], E>, under rules stricter than the
     *        single object's.
     *
     * @param[in] _other  the unique_ptr to move from.
     * @post   _other is empty.
     */
    template<typename U,
             typename E,
             typename = typename enable_if
             <
                 is_array<U>::value
                 && is_same<pointer, element_type*>::value
                 && is_same
                    <
                        typename unique_ptr<U, E>::pointer,
                        typename unique_ptr<U, E>::element_type*
                    >::value
                 && is_convertible
                    <
                        typename unique_ptr<U, E>::element_type(*)[],
                        element_type(*)[]
                    >::value
                 && (
                     (
                         is_reference<D>::value
                         && is_same<E, D>::value
                     )
                     || (
                         !is_reference<D>::value
                         && is_convertible<E, D>::value
                     )
                 )
             >::type
         >
    unique_ptr(
        unique_ptr<U, E>&& _other
    ) RE_STD_NOEXCEPT
        : m_ptr(_other.release()),
          m_del(re_std::forward<E>(_other.get_deleter()))
    {
    }

    // ---- dtor ----

    /**
     * @brief Destroys the array owned, if any, through the deleter.
     */
    ~unique_ptr()
    {
        if (m_ptr != pointer())
        {
            m_del(m_ptr);
        }
    }

    // ---- assignment ----

    /**
     * @brief Move-assigns: the array owned goes, then _other's pointer and
     *        deleter come.
     *
     * @param[in] _other  the unique_ptr to move from.
     * @return *this.
     */
    unique_ptr& operator=(
        unique_ptr&& _other
    ) RE_STD_NOEXCEPT
    {
        reset(_other.release());
        m_del = re_std::forward<D>(_other.m_del);

        return *this;
    }

    /**
     * @brief Move-assigns from a convertible unique_ptr<U[], E>.
     *
     * @param[in] _other  the unique_ptr to move from.
     * @return *this.
     */
    template<typename U,
             typename E>
    typename enable_if
    <
        is_array<U>::value
        && is_same<pointer, element_type*>::value
        && is_convertible
           <
               typename unique_ptr<U, E>::element_type(*)[],
               element_type(*)[]
           >::value,
        unique_ptr&
    >::type operator=(
        unique_ptr<U, E>&& _other
    ) RE_STD_NOEXCEPT
    {
        reset(_other.release());
        m_del = re_std::forward<E>(_other.get_deleter());

        return *this;
    }

    /**
     * @brief Empties the unique_ptr, destroying the array owned.
     *
     * @return *this.
     */
    unique_ptr& operator=(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
    {
        reset();

        return *this;
    }

    // ---- observers ----

    /**
     * @brief Returns element _i of the array owned.
     *
     * @param[in] _i  the index.
     * @pre    get() is not null, and _i is within the array.
     * @return get()[_i].
     */
    typename add_lvalue_reference<T>::type operator[](
        std::size_t _i
    ) const
    {
        return m_ptr[_i];
    }

    /**
     * @brief Returns the pointer owned, keeping it.
     *
     * @return the pointer; null when empty.
     */
    pointer get() const RE_STD_NOEXCEPT
    {
        return m_ptr;
    }

    /**
     * @brief Returns the deleter.
     *
     * @return a reference to it.
     */
    deleter_type& get_deleter() RE_STD_NOEXCEPT
    {
        return m_del;
    }

    /**
     * @brief Returns the deleter of a const unique_ptr.
     *
     * @return a const reference to it.
     */
    const deleter_type& get_deleter() const RE_STD_NOEXCEPT
    {
        return m_del;
    }

    /**
     * @brief Tests whether it owns an array.
     *
     * @return get() != nullptr.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ptr != pointer();
    }

    // ---- modifiers ----

    /**
     * @brief Gives up ownership without destroying the array.
     *
     * @post The unique_ptr is empty; the caller owns the array.
     * @return the pointer it owned.
     */
    pointer release() RE_STD_NOEXCEPT
    {
        pointer old = m_ptr;
        m_ptr = pointer();

        return old;
    }

    /**
     * @brief Empties the unique_ptr, then destroys the array owned before;
     *        reset() and reset(nullptr).
     */
    void reset(
        std::nullptr_t = RE_STD_NULLPTR
    ) RE_STD_NOEXCEPT
    {
        pointer old = m_ptr;
        m_ptr = pointer();
        if (old != pointer())
        {
            m_del(old);
        }

        return;
    }

    /**
     * @brief Owns _p instead, then destroys the array owned before; for a U the
     *        constructors would take.
     *
     * @param[in] _p  the new pointer.
     */
    template<typename U>
    typename enable_if
    <
        is_same<U, pointer>::value
        || (
            is_same<pointer, element_type*>::value
            && is_convertible<U(*)[], element_type(*)[]>::value
        ),
        void
    >::type reset(
        U _p
    ) RE_STD_NOEXCEPT
    {
        pointer old = m_ptr;
        m_ptr = _p;
        if (old != pointer())
        {
            m_del(old);
        }
    }

    /**
     * @brief Exchanges the pointers and deleters of this unique_ptr and _other.
     *
     * @param[in,out] _other  the unique_ptr to exchange with.
     */
    void swap(
        unique_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        pointer tmp_p = m_ptr;
        m_ptr = _other.m_ptr;
        _other.m_ptr = tmp_p;

        deleter_type tmp_d = re_std::move(m_del);
        m_del = re_std::move(_other.m_del);
        _other.m_del = re_std::move(tmp_d);

        return;
    }
};

// =============================================================================
// comparison operators  (unique_ptr <=> unique_ptr)
// =============================================================================
//
// Note: per [unique.ptr.special]/4-9, the relational operators are
// specified in terms of less<common_type_t<P1,P2>>. We use raw operator<
// here pending re_std::less; this gives the same result on every flat-
// memory architecture in production today.

/**
 * @brief Compares the pointers two unique_ptrs own with ==.
 *
 * @param[in] _a  the left unique_ptr.
 * @param[in] _b  the right unique_ptr.
 * @return _a.get() == _b.get().
 */
template<typename T1,
         typename D1,
         typename T2,
         typename D2>
inline
bool
operator==(
    const unique_ptr<T1, D1>& _a,
    const unique_ptr<T2, D2>& _b
)
{
    return _a.get() == _b.get();
}

/**
 * @brief Compares the pointers two unique_ptrs own with !=.
 *
 * @param[in] _a  the left unique_ptr.
 * @param[in] _b  the right unique_ptr.
 * @return _a.get() != _b.get().
 */
template<typename T1,
         typename D1,
         typename T2,
         typename D2>
inline
bool
operator!=(
    const unique_ptr<T1, D1>& _a,
    const unique_ptr<T2, D2>& _b
)
{
    return _a.get() != _b.get();
}

/**
 * @brief Compares the pointers two unique_ptrs own with <.
 *
 * @param[in] _a  the left unique_ptr.
 * @param[in] _b  the right unique_ptr.
 * @return _a.get() < _b.get().
 */
template<typename T1,
         typename D1,
         typename T2,
         typename D2>
inline
bool
operator<(
    const unique_ptr<T1, D1>& _a,
    const unique_ptr<T2, D2>& _b
)
{
    return _a.get() < _b.get();
}

/**
 * @brief Compares the pointers two unique_ptrs own with <=.
 *
 * @param[in] _a  the left unique_ptr.
 * @param[in] _b  the right unique_ptr.
 * @return !(_b < _a).
 */
template<typename T1,
         typename D1,
         typename T2,
         typename D2>
inline
bool
operator<=(
    const unique_ptr<T1, D1>& _a,
    const unique_ptr<T2, D2>& _b
)
{
    return !(_b < _a);
}

/**
 * @brief Compares the pointers two unique_ptrs own with >.
 *
 * @param[in] _a  the left unique_ptr.
 * @param[in] _b  the right unique_ptr.
 * @return _b < _a.
 */
template<typename T1,
         typename D1,
         typename T2,
         typename D2>
inline
bool
operator>(
    const unique_ptr<T1, D1>& _a,
    const unique_ptr<T2, D2>& _b
)
{
    return _b < _a;
}

/**
 * @brief Compares the pointers two unique_ptrs own with >=.
 *
 * @param[in] _a  the left unique_ptr.
 * @param[in] _b  the right unique_ptr.
 * @return !(_a < _b).
 */
template<typename T1,
         typename D1,
         typename T2,
         typename D2>
inline
bool
operator>=(
    const unique_ptr<T1, D1>& _a,
    const unique_ptr<T2, D2>& _b
)
{
    return !(_a < _b);
}

// =============================================================================
// comparison operators  (unique_ptr <=> nullptr)
// =============================================================================

/**
 * @brief Compares a unique_ptr with nullptr: _a == nullptr.
 *
 * @param[in] _a  the unique_ptr.
 * @return true when _a is empty.
 */
template<typename T,
         typename D>
inline
bool
operator==(
    const unique_ptr<T, D>& _a,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return !_a;
}

/**
 * @brief Compares nullptr with a unique_ptr: nullptr == _a.
 *
 * @param[in] _a  the unique_ptr.
 * @return true when _a is empty.
 */
template<typename T,
         typename D>
inline
bool
operator==(
    std::nullptr_t,
    const unique_ptr<T, D>& _a
) RE_STD_NOEXCEPT
{
    return !_a;
}

/**
 * @brief Compares a unique_ptr with nullptr: _a != nullptr.
 *
 * @param[in] _a  the unique_ptr.
 * @return true when _a owns an object.
 */
template<typename T,
         typename D>
inline
bool
operator!=(
    const unique_ptr<T, D>& _a,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_a);
}

/**
 * @brief Compares nullptr with a unique_ptr: nullptr != _a.
 *
 * @param[in] _a  the unique_ptr.
 * @return true when _a owns an object.
 */
template<typename T,
         typename D>
inline
bool
operator!=(
    std::nullptr_t,
    const unique_ptr<T, D>& _a
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_a);
}

/**
 * @brief Compares a unique_ptr with nullptr: _a < nullptr.
 *
 * @param[in] _a  the unique_ptr.
 * @return _a.get() < pointer().
 */
template<typename T,
         typename D>
inline
bool
operator<(
    const unique_ptr<T, D>& _a,
    std::nullptr_t
)
{
    return _a.get() < typename unique_ptr<T, D>::pointer();
}

/**
 * @brief Compares nullptr with a unique_ptr: nullptr < _a.
 *
 * @param[in] _a  the unique_ptr.
 * @return pointer() < _a.get().
 */
template<typename T,
         typename D>
inline
bool
operator<(
    std::nullptr_t,
    const unique_ptr<T, D>& _a
)
{
    return typename unique_ptr<T, D>::pointer() < _a.get();
}

/**
 * @brief Compares a unique_ptr with nullptr: _a <= nullptr.
 *
 * @param[in] _a  the unique_ptr.
 * @return !(nullptr < _a).
 */
template<typename T,
         typename D>
inline
bool
operator<=(
    const unique_ptr<T, D>& _a,
    std::nullptr_t
)
{
    return !(RE_STD_NULLPTR < _a);
}

/**
 * @brief Compares nullptr with a unique_ptr: nullptr <= _a.
 *
 * @param[in] _a  the unique_ptr.
 * @return !(_a < nullptr).
 */
template<typename T,
         typename D>
inline
bool
operator<=(
    std::nullptr_t,
    const unique_ptr<T, D>& _a
)
{
    return !(_a < RE_STD_NULLPTR);
}

/**
 * @brief Compares a unique_ptr with nullptr: _a > nullptr.
 *
 * @param[in] _a  the unique_ptr.
 * @return nullptr < _a.
 */
template<typename T,
         typename D>
inline
bool
operator>(
    const unique_ptr<T, D>& _a,
    std::nullptr_t
)
{
    return RE_STD_NULLPTR < _a;
}

/**
 * @brief Compares nullptr with a unique_ptr: nullptr > _a.
 *
 * @param[in] _a  the unique_ptr.
 * @return _a < nullptr.
 */
template<typename T,
         typename D>
inline
bool
operator>(
    std::nullptr_t,
    const unique_ptr<T, D>& _a
)
{
    return _a < RE_STD_NULLPTR;
}

/**
 * @brief Compares a unique_ptr with nullptr: _a >= nullptr.
 *
 * @param[in] _a  the unique_ptr.
 * @return !(_a < nullptr).
 */
template<typename T,
         typename D>
inline
bool
operator>=(
    const unique_ptr<T, D>& _a,
    std::nullptr_t
)
{
    return !(_a < RE_STD_NULLPTR);
}

/**
 * @brief Compares nullptr with a unique_ptr: nullptr >= _a.
 *
 * @param[in] _a  the unique_ptr.
 * @return !(nullptr < _a).
 */
template<typename T,
         typename D>
inline
bool
operator>=(
    std::nullptr_t,
    const unique_ptr<T, D>& _a
)
{
    return !(RE_STD_NULLPTR < _a);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNIQUE_PTR_HPP
