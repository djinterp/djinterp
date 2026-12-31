/*******************************************************************************
* re_std [memory]                                            allocate_shared.hpp
*
* allocator-aware single-allocation factory for shared_ptr.
*
* overloads provided:
*   allocate_shared<T>(alloc, _args...)
*   allocate_shared<T[]>(alloc, _n)              value-init
*   allocate_shared<T[]>(alloc, _n, _u)          copy-init from _u
*   allocate_shared<T[N]>(alloc)                 bounded, value-init
*   allocate_shared<T[N]>(alloc, _u)             bounded, copy-init
*
* the array forms rebind the allocator to unsigned char and allocate
* a single byte block large enough to hold the cb plus n elements,
* properly aligned for both. The cb's destroy() releases the block
* via the same allocator.
*
* see allocate_shared_for_overwrite.hpp for the default-init variants.
*
* HOW TO USE
* ----------
*   Include this header for re_std::allocate_shared, part of re_std's <memory>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/memory/allocate_shared.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_ALLOCATE_SHARED_HPP
#define RE_STD_MEMORY_ALLOCATE_SHARED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // size_t
    #include <new>      // placement new

    #include "./shared_ptr.hpp"  // shared_ptr, cb_t, cb_traits
    #include "./allocator_traits.hpp"  // allocator_traits, rebind_alloc
    #include "./sp_control_block.hpp"  // sp_cb_alloc_inplace,
                                       // sp_cb_alloc_inplace_array
    #include "./make_shared.hpp"                    // for array_extent
    #include "../type_traits/enable_if.hpp"  // enable_if
    #include "../type_traits/is_array.hpp"  // is_array
    #include "../type_traits/is_bounded_array.hpp"  // is_bounded_array
    #include "../type_traits/is_unbounded_array.hpp"  // is_unbounded_array
    #include "../type_traits/remove_extent.hpp"  // remove_extent
    #include "../utility/forward.hpp"  // forward


namespace re_std
{

/**
 * @brief Makes a shared_ptr<T> owning a T built from _args, in storage from
 *        _alloc.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _alloc  the allocator, rebound for the block.
 * @param[in] _args   T's constructor's arguments, forwarded.
 * @return the shared_ptr.
 */
template<typename T,
         typename Alloc,
         typename... Args>
typename enable_if
<
    !is_array<T>::value,
    shared_ptr<T>
>::type
allocate_shared(
    const Alloc& _alloc,
    Args&&...    _args
)
{
    typedef internal::sp_cb_alloc_inplace<T, Alloc> cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<cb_t>                     alloc_cb_t;
    typedef allocator_traits<alloc_cb_t> cb_traits;

    alloc_cb_t a_cb(_alloc);
    cb_t* cb = cb_traits::allocate(a_cb,
                                   1);

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb_traits::construct(a_cb, cb, _alloc,
                                 re_std::forward<Args>(_args)...);
        }
        catch (...)
        {
            cb_traits::deallocate(a_cb,
                                  cb,
                                  1);
            throw;
        }
    #else
        cb_traits::construct(a_cb, cb, _alloc,
                             re_std::forward<Args>(_args)...);
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(cb->get(),
                                               cb);
}

// all array forms share this internal byte-allocation + element-loop
// pattern. The two control points are:
//   - the count (runtime for unbounded, compile-time for bounded)
//   - the per-element construction expression (value-init or copy-init)
// We expand the four overloads inline rather than abstract a helper —
// the loop body has different captured types and the expansion is
// readable.

/**
 * @brief Makes a shared_ptr<T[]> owning _n value-initialized elements, in
 *        storage from _alloc.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _alloc  the allocator, rebound for the block.
 * @param[in] _n      how many elements.
 * @return the shared_ptr.
 */
template<typename T,
         typename Alloc>
typename enable_if
<
    is_unbounded_array<T>::value,
    shared_ptr<T>
>::type
allocate_shared(
    const Alloc& _alloc,
    std::size_t  _n
)
{
    typedef typename remove_extent<T>::type element_type;
    typedef internal::sp_cb_alloc_inplace_array<element_type, Alloc> cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<typename cb_t::room>            room_alloc_t;
    typedef allocator_traits<room_alloc_t> room_traits;

    room_alloc_t               allocator(_alloc);
    const std::size_t          rooms = cb_t::rooms(_n);
    typename cb_t::room* const mem   = room_traits::allocate(allocator,
                                                             rooms);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                      _n);
            arr = cb->data();
            for (; i < _n; ++i)
            {
                ::new (static_cast<void*>(arr + i)) element_type();
            }
        }
        catch (...)
        {
            while (i > 0)
            {
                --i;
                arr[i].~element_type();
            }
            if (cb)
            {
                cb->~cb_t();
            }

            room_traits::deallocate(allocator,
                                    mem,
                                    rooms);
            throw;
        }
    #else
        cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                  _n);
        arr = cb->data();
        for (; i < _n; ++i)
        {
            ::new (static_cast<void*>(arr + i)) element_type();
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(arr,
                                               cb);
}

/**
 * @brief Makes a shared_ptr<T[]> owning _n copies of _u, in storage from
 *        _alloc.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _alloc  the allocator, rebound for the block.
 * @param[in] _n      how many elements.
 * @param[in] _u      the value to copy.
 * @return the shared_ptr.
 */
template<typename T,
         typename Alloc>
typename enable_if
<
    is_unbounded_array<T>::value,
    shared_ptr<T>
>::type
allocate_shared(
    const Alloc&                           _alloc,
    std::size_t                            _n,
    const typename remove_extent<T>::type& _u
)
{
    typedef typename remove_extent<T>::type element_type;
    typedef internal::sp_cb_alloc_inplace_array<element_type, Alloc> cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<typename cb_t::room>            room_alloc_t;
    typedef allocator_traits<room_alloc_t> room_traits;

    room_alloc_t               allocator(_alloc);
    const std::size_t          rooms = cb_t::rooms(_n);
    typename cb_t::room* const mem   = room_traits::allocate(allocator,
                                                             rooms);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                      _n);
            arr = cb->data();
            for (; i < _n; ++i)
            {
                ::new (static_cast<void*>(arr + i)) element_type(_u);
            }
        }
        catch (...)
        {
            while (i > 0)
            {
                --i;
                arr[i].~element_type();
            }
            if (cb)
            {
                cb->~cb_t();
            }

            room_traits::deallocate(allocator,
                                    mem,
                                    rooms);
            throw;
        }
    #else
        cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                  _n);
        arr = cb->data();
        for (; i < _n; ++i)
        {
            ::new (static_cast<void*>(arr + i)) element_type(_u);
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(arr,
                                               cb);
}

/**
 * @brief Makes a shared_ptr<T[N]> owning N value-initialized elements, in
 *        storage from _alloc.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _alloc  the allocator, rebound for the block.
 * @return the shared_ptr.
 */
template<typename T,
         typename Alloc>
typename enable_if
<
    is_bounded_array<T>::value,
    shared_ptr<T>
>::type
allocate_shared(
    const Alloc& _alloc
)
{
    typedef typename remove_extent<T>::type element_type;
    typedef internal::sp_cb_alloc_inplace_array<element_type, Alloc> cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<typename cb_t::room>            room_alloc_t;
    typedef allocator_traits<room_alloc_t> room_traits;

    const std::size_t n = internal::array_extent<T>::value;
    room_alloc_t               allocator(_alloc);
    const std::size_t          rooms = cb_t::rooms(n);
    typename cb_t::room* const mem   = room_traits::allocate(allocator,
                                                             rooms);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                      n);
            arr = cb->data();
            for (; i < n; ++i)
            {
                ::new (static_cast<void*>(arr + i)) element_type();
            }
        }
        catch (...)
        {
            while (i > 0)
            {
                --i;
                arr[i].~element_type();
            }
            if (cb)
            {
                cb->~cb_t();
            }

            room_traits::deallocate(allocator,
                                    mem,
                                    rooms);
            throw;
        }
    #else
        cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                  n);
        arr = cb->data();
        for (; i < n; ++i)
        {
            ::new (static_cast<void*>(arr + i)) element_type();
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(arr,
                                               cb);
}

/**
 * @brief Makes a shared_ptr<T[N]> owning N copies of _u, in storage from
 *        _alloc.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _alloc  the allocator, rebound for the block.
 * @param[in] _u      the value to copy.
 * @return the shared_ptr.
 */
template<typename T,
         typename Alloc>
typename enable_if
<
    is_bounded_array<T>::value,
    shared_ptr<T>
>::type
allocate_shared(
    const Alloc&                           _alloc,
    const typename remove_extent<T>::type& _u
)
{
    typedef typename remove_extent<T>::type element_type;
    typedef internal::sp_cb_alloc_inplace_array<element_type, Alloc> cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<typename cb_t::room>            room_alloc_t;
    typedef allocator_traits<room_alloc_t> room_traits;

    const std::size_t n = internal::array_extent<T>::value;
    room_alloc_t               allocator(_alloc);
    const std::size_t          rooms = cb_t::rooms(n);
    typename cb_t::room* const mem   = room_traits::allocate(allocator,
                                                             rooms);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                      n);
            arr = cb->data();
            for (; i < n; ++i)
            {
                ::new (static_cast<void*>(arr + i)) element_type(_u);
            }
        }
        catch (...)
        {
            while (i > 0)
            {
                --i;
                arr[i].~element_type();
            }
            if (cb)
            {
                cb->~cb_t();
            }

            room_traits::deallocate(allocator,
                                    mem,
                                    rooms);
            throw;
        }
    #else
        cb = ::new (static_cast<void*>(mem)) cb_t(_alloc,
                                                  n);
        arr = cb->data();
        for (; i < n; ++i)
        {
            ::new (static_cast<void*>(arr + i)) element_type(_u);
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(arr,
                                               cb);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_ALLOCATE_SHARED_HPP
