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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/memory/make_shared.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.02
*                                                            revised: 2026.12.21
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

    // array_extent
    //   trait: the extent N of an array type T[N]; 0 for a non-array or an
    // array of unknown bound. Used by the bounded make_shared overloads.
    template<typename T>
    struct array_extent
    {
        static RE_STD_CONSTEXPR const std::size_t value = 0;
    };

    // array_extent<T[N]>
    //   trait: the extent of T[N]: N.
    template<typename T,
             std::size_t N>
    struct array_extent<T[N]>
    {
        static RE_STD_CONSTEXPR const std::size_t value = N;
    };

}  // internal
/**
 * @brief Makes a shared_ptr<T> owning a T built from _args.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _args  T's constructor's arguments, forwarded.
 * @return the shared_ptr.
 */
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
    cb_t* cb = new cb_t(re_std::forward<Args>(_args)...);

    return shared_ptr<T>::_sp_internal_from_cb(cb->get(),
                                               cb);
}

/**
 * @brief Makes a shared_ptr<T[]> owning _n value-initialized elements.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _n  how many elements.
 * @return the shared_ptr.
 */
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
    typedef typename remove_extent<T>::type             element_type;
    typedef internal::sp_cb_inplace_array<element_type> cb_t;

    const std::size_t bytes = cb_t::total_bytes(_n);
    void* const       mem   = ::operator new(bytes);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (mem) cb_t(_n);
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

            ::operator delete(mem);
            throw;
        }
    #else
        cb = ::new (mem) cb_t(_n);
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
 * @brief Makes a shared_ptr<T[]> owning _n copies of _u.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _n  how many elements.
 * @param[in] _u  the value to copy.
 * @return the shared_ptr.
 */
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
    typedef typename remove_extent<T>::type             element_type;
    typedef internal::sp_cb_inplace_array<element_type> cb_t;

    const std::size_t bytes = cb_t::total_bytes(_n);
    void* const       mem   = ::operator new(bytes);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (mem) cb_t(_n);
            arr = cb->data();
            for (; i < _n; ++i)
            {
                // copy-init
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

            ::operator delete(mem);
            throw;
        }
    #else
        cb = ::new (mem) cb_t(_n);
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
 * @brief Makes a shared_ptr<T[N]> owning N value-initialized elements.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @return the shared_ptr.
 */
template<typename T>
typename enable_if
<
    is_bounded_array<T>::value,
    shared_ptr<T>
>::type
make_shared()
{
    typedef typename remove_extent<T>::type             element_type;
    typedef internal::sp_cb_inplace_array<element_type> cb_t;

    const std::size_t n     = internal::array_extent<T>::value;
    const std::size_t bytes = cb_t::total_bytes(n);
    void* const       mem   = ::operator new(bytes);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (mem) cb_t(n);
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

            ::operator delete(mem);
            throw;
        }
    #else
        cb = ::new (mem) cb_t(n);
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
 * @brief Makes a shared_ptr<T[N]> owning N copies of _u.
 *
 * @note    One allocation holds the control block and the object.
 *
 * @param[in] _u  the value to copy.
 * @return the shared_ptr.
 */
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
    typedef typename remove_extent<T>::type             element_type;
    typedef internal::sp_cb_inplace_array<element_type> cb_t;

    const std::size_t n     = internal::array_extent<T>::value;
    const std::size_t bytes = cb_t::total_bytes(n);
    void* const       mem   = ::operator new(bytes);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (mem) cb_t(n);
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

            ::operator delete(mem);
            throw;
        }
    #else
        cb = ::new (mem) cb_t(n);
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


#endif  // RE_STD_MEMORY_MAKE_SHARED_HPP
