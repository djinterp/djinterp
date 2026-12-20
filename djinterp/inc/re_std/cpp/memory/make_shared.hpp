/*******************************************************************************
* djinterp [re_std]                                              make_shared.hpp
*
* single-allocation factory for shared_ptr.
*
* overloads provided:
*   make_shared<T>(_args...)         non-array, value-init from args
*   make_shared<T[]>(_n)             unbounded array, value-init
*   make_shared<T[]>(_n, _u)         unbounded array, copy-init from _u
*   make_shared<T[N]>()             bounded array, value-init
*   make_shared<T[N]>(_u)           bounded array, copy-init from _u
*
* see make_shared_for_overwrite.hpp for the default-init variants.
*
* HOW TO USE
* ----------
*   Include this header for re_std::cb_t, part of re_std's <memory>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/memory/make_shared.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.02
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef RE_STD_MEMORY_MAKE_SHARED_HPP
#define RE_STD_MEMORY_MAKE_SHARED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // size_t
    #include <new>      // placement new

    #include "./shared_ptr.hpp"  // shared_ptr, cb_t
    #include "./sp_control_block.hpp"  // sp_cb_inplace, sp_cb_inplace_array
    #include "../type_traits/enable_if.hpp"  // enable_if
    #include "../type_traits/is_array.hpp"  // is_array
    #include "../type_traits/is_bounded_array.hpp"  // is_bounded_array
    #include "../type_traits/is_unbounded_array.hpp"  // is_unbounded_array
    #include "../type_traits/remove_extent.hpp"  // remove_extent
    #include "../utility/forward.hpp"  // forward


namespace re_std
{
namespace internal
{

    // extracts the extent N of an array type. Yields 0 for non-arrays
    // and unbounded arrays. Used by the bounded-make_shared overloads.
    template<typename T>
    struct array_extent
    {
        static RE_STD_CONSTEXPR const std::size_t value = 0;
    };

    template<typename T,
             std::size_t N>
    struct array_extent<T[N]>
    {
        static RE_STD_CONSTEXPR const std::size_t value = N;
    };

}  // internal
// ---------------------------------------------------------------------
// make_shared<T>(_args...)  -  non-array form
// ---------------------------------------------------------------------
template<typename T,
         typename... Args>
typename enable_if
<
    !is_array<T>::value,
    shared_ptr<T>
>::type
make_shared(
    Args&&... _args
)
{
    typedef internal::sp_cb_inplace<T> cb_t;
    cb_t* _cb = new cb_t(re_std::forward<Args>(_args)...);

    return shared_ptr<T>::_sp_internal_from_cb(_cb->get(),
                                               _cb);
}

// ---------------------------------------------------------------------
// make_shared<T[]>(_n)  -  unbounded array, value-init
// ---------------------------------------------------------------------
template<typename T>
typename enable_if
<
    is_unbounded_array<T>::value,
    shared_ptr<T>
>::type
make_shared(
    std::size_t _n
)
{
    typedef typename remove_extent<T>::type _U;
    typedef internal::sp_cb_inplace_array<_U> cb_t;

    const std::size_t _bytes = cb_t::total_bytes(_n);
    void* const _mem = ::operator new(_bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_n);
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

            ::operator delete(_mem);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_n);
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
// make_shared<T[]>(_n, _u)  -  unbounded array, copy-init from _u
// ---------------------------------------------------------------------
template<typename T>
typename enable_if
<
    is_unbounded_array<T>::value,
    shared_ptr<T>
>::type
make_shared(
    std::size_t                            _n,
    const typename remove_extent<T>::type& _u
)
{
    typedef typename remove_extent<T>::type _U;
    typedef internal::sp_cb_inplace_array<_U> cb_t;

    const std::size_t _bytes = cb_t::total_bytes(_n);
    void* const _mem = ::operator new(_bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_n);
            _arr = _cb->data();
            for (; _i < _n; ++_i)
            {
                ::new (static_cast<void*>(_arr + _i)) _U(_u);  // copy-init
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

            ::operator delete(_mem);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_n);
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
// make_shared<T[N]>()  -  bounded array, value-init
// ---------------------------------------------------------------------
template<typename T>
typename enable_if
<
    is_bounded_array<T>::value,
    shared_ptr<T>
>::type
make_shared()
{
    typedef typename remove_extent<T>::type _U;
    typedef internal::sp_cb_inplace_array<_U> cb_t;

    const std::size_t _n = internal::array_extent<T>::value;
    const std::size_t _bytes = cb_t::total_bytes(_n);
    void* const _mem = ::operator new(_bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_n);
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

            ::operator delete(_mem);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_n);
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
// make_shared<T[N]>(_u)  -  bounded array, copy-init from _u
// ---------------------------------------------------------------------
template<typename T>
typename enable_if
<
    is_bounded_array<T>::value,
    shared_ptr<T>
>::type
make_shared(
    const typename remove_extent<T>::type& _u
)
{
    typedef typename remove_extent<T>::type _U;
    typedef internal::sp_cb_inplace_array<_U> cb_t;

    const std::size_t _n = internal::array_extent<T>::value;
    const std::size_t _bytes = cb_t::total_bytes(_n);
    void* const _mem = ::operator new(_bytes);

    cb_t*       _cb  = 0;
    _U*         _arr = 0;
    std::size_t _i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            _cb = ::new (_mem) cb_t(_n);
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

            ::operator delete(_mem);
            throw;
        }
    #else
        _cb = ::new (_mem) cb_t(_n);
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

#endif  // RE_STD_MEMORY_MAKE_SHARED_HPP
