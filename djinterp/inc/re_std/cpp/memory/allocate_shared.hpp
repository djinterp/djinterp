/*******************************************************************************
* djinterp [re_std]                                          allocate_shared.hpp
*
* allocator-aware single-allocation factory for shared_ptr.
*
* overloads provided:
*   allocate_shared<T>(alloc, _args...)
*   allocate_shared<T[]>(alloc, _n)              value-init
*   allocate_shared<T[]>(alloc, _n, _u)          copy-init from _u
*   allocate_shared<T[_N]>(alloc)                bounded, value-init
*   allocate_shared<T[_N]>(alloc, _u)            bounded, copy-init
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
*   Include this header for re_std::cb_t, re_std::cb_traits and
* re_std::byte_traits, part of re_std's <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/allocate_shared.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.02
*                                                            revised: 2026.12.15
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

// ---------------------------------------------------------------------
// allocate_shared<T>(alloc, _args...)  -  non-array form
// ---------------------------------------------------------------------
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
    typedef internal::sp_cb_alloc_inplace<T, Alloc>     cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<cb_t>                     alloc_cb_t;
    typedef allocator_traits<alloc_cb_t>                  cb_traits;

    alloc_cb_t _a_cb(_alloc);
    cb_t* _cb = cb_traits::allocate(_a_cb,
                                    1);

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb_traits::construct(_a_cb, _cb, _alloc,
                                 re_std::forward<Args>(_args)...);
        }
        catch (...)
        {
            cb_traits::deallocate(_a_cb,
                                  _cb,
                                  1);
            throw;
        }
    #else
        cb_traits::construct(_a_cb, _cb, _alloc,
                             re_std::forward<Args>(_args)...);
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(_cb->get(),
                                               _cb);
}

// all array forms share this internal byte-allocation + element-loop
// pattern. The two control points are:
//   - the count (runtime for unbounded, compile-time for bounded)
//   - the per-element construction expression (value-init or copy-init)
// We expand the four overloads inline rather than abstract a helper —
// the loop body has different captured types and the expansion is
// readable.

// ---------------------------------------------------------------------
// allocate_shared<T[]>(alloc, _n)  -  unbounded, value-init
// ---------------------------------------------------------------------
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
    typedef typename remove_extent<T>::type                       _U;
    typedef internal::sp_cb_alloc_inplace_array<_U, Alloc>        cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<unsigned char>                     byte_alloc_t;
    typedef allocator_traits<byte_alloc_t>                         byte_traits;

    byte_alloc_t      _ba(_alloc);
    const std::size_t _bytes = cb_t::total_bytes(_n);
    unsigned char* _mem = byte_traits::allocate(_ba,
                                                _bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_alloc,
                                    _n);
            _arr = _cb->data();
            for (; _i < _n; ++_i)
            {
                ::new (static_cast<void*>(_arr + _i)) _U();
            }
        }
        catch (...)
        {
            while (_i > 0)
            {
                --_i;
                _arr[_i].~_U();
            }
            if (_cb)
            {
                _cb->~cb_t();
            }

            byte_traits::deallocate(_ba,
                                    _mem,
                                    _bytes);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_alloc,
                                _n);
        _arr = _cb->data();
        for (; _i < _n; ++_i)
        {
            ::new (static_cast<void*>(_arr + _i)) _U();
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(_arr,
                                               _cb);
}

// ---------------------------------------------------------------------
// allocate_shared<T[]>(alloc, _n, _u)  -  unbounded, copy-init
// ---------------------------------------------------------------------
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
    typedef typename remove_extent<T>::type                       _U;
    typedef internal::sp_cb_alloc_inplace_array<_U, Alloc>        cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<unsigned char>                     byte_alloc_t;
    typedef allocator_traits<byte_alloc_t>                         byte_traits;

    byte_alloc_t      _ba(_alloc);
    const std::size_t _bytes = cb_t::total_bytes(_n);
    unsigned char* _mem = byte_traits::allocate(_ba,
                                                _bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_alloc,
                                    _n);
            _arr = _cb->data();
            for (; _i < _n; ++_i)
            {
                ::new (static_cast<void*>(_arr + _i)) _U(_u);
            }
        }
        catch (...)
        {
            while (_i > 0)
            {
                --_i;
                _arr[_i].~_U();
            }
            if (_cb)
            {
                _cb->~cb_t();
            }

            byte_traits::deallocate(_ba,
                                    _mem,
                                    _bytes);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_alloc,
                                _n);
        _arr = _cb->data();
        for (; _i < _n; ++_i)
        {
            ::new (static_cast<void*>(_arr + _i)) _U(_u);
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(_arr,
                                               _cb);
}

// ---------------------------------------------------------------------
// allocate_shared<T[_N]>(alloc)  -  bounded, value-init
// ---------------------------------------------------------------------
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
    typedef typename remove_extent<T>::type                       _U;
    typedef internal::sp_cb_alloc_inplace_array<_U, Alloc>        cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<unsigned char>                     byte_alloc_t;
    typedef allocator_traits<byte_alloc_t>                         byte_traits;

    const std::size_t _n     = internal::array_extent<T>::value;
    byte_alloc_t      _ba(_alloc);
    const std::size_t _bytes = cb_t::total_bytes(_n);
    unsigned char* _mem = byte_traits::allocate(_ba,
                                                _bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_alloc,
                                    _n);
            _arr = _cb->data();
            for (; _i < _n; ++_i)
            {
                ::new (static_cast<void*>(_arr + _i)) _U();
            }
        }
        catch (...)
        {
            while (_i > 0)
            {
                --_i;
                _arr[_i].~_U();
            }
            if (_cb)
            {
                _cb->~cb_t();
            }

            byte_traits::deallocate(_ba,
                                    _mem,
                                    _bytes);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_alloc,
                                _n);
        _arr = _cb->data();
        for (; _i < _n; ++_i)
        {
            ::new (static_cast<void*>(_arr + _i)) _U();
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(_arr,
                                               _cb);
}

// ---------------------------------------------------------------------
// allocate_shared<T[_N]>(alloc, _u)  -  bounded, copy-init
// ---------------------------------------------------------------------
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
    typedef typename remove_extent<T>::type                       _U;
    typedef internal::sp_cb_alloc_inplace_array<_U, Alloc>        cb_t;
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<unsigned char>                     byte_alloc_t;
    typedef allocator_traits<byte_alloc_t>                         byte_traits;

    const std::size_t _n     = internal::array_extent<T>::value;
    byte_alloc_t      _ba(_alloc);
    const std::size_t _bytes = cb_t::total_bytes(_n);
    unsigned char* _mem = byte_traits::allocate(_ba,
                                                _bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_alloc,
                                    _n);
            _arr = _cb->data();
            for (; _i < _n; ++_i)
            {
                ::new (static_cast<void*>(_arr + _i)) _U(_u);
            }
        }
        catch (...)
        {
            while (_i > 0)
            {
                --_i;
                _arr[_i].~_U();
            }
            if (_cb)
            {
                _cb->~cb_t();
            }

            byte_traits::deallocate(_ba,
                                    _mem,
                                    _bytes);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_alloc,
                                _n);
        _arr = _cb->data();
        for (; _i < _n; ++_i)
        {
            ::new (static_cast<void*>(_arr + _i)) _U(_u);
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(_arr,
                                               _cb);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_MEMORY_ALLOCATE_SHARED_HPP
