/*******************************************************************************
* djinterp [re_std]                                                allocator.hpp
*
* the canonical default allocator:
*   re_std::allocator<T> allocates raw memory via ::operator new and
* releases it via ::operator delete. It is stateless: any two instances
* compare equal, and rebinding to a different element type produces an
* allocator that is also equal to all others. The memory is aligned for a T
* that asks for more than ::operator new gives by itself, too: std's is from
* C++17, and here it is at every level (./aligned_memory.hpp).
*
* surface (per C++ standard, with re_std's "retain even when deprecated"
* policy):
*   value_type, size_type, difference_type
*   pointer, const_pointer, reference, const_reference
*       (deprecated in std C++17, removed in std C++20; re_std retains)
*   propagate_on_container_move_assignment  (C++11+)
*   is_always_equal                        (C++17+, re_std back-ports to C++11+)
*   rebind<U>::other                       (deprecated in std C++17,
*                                            removed in std C++20; re_std
*                                            retains for back-compat)
*   ctors:
*     allocator() noexcept
*     allocator(const allocator&) noexcept
*     allocator(const allocator<U>&) noexcept   (converting)
*   members:
*     allocate(_n)                          throws bad_alloc on failure, and
*                                            bad_array_new_length where _n is
*                                            more than there can be
*     allocate_at_least(_n)                 allocate(_n), and _n (C++23)
*     deallocate(_p, _n) noexcept
*     address(_r) / address(_cr)            (retained from C++98)
*     max_size() const noexcept              (retained from C++98)
*     construct(_p, _args...)                (variadic on C++11+,
*                                             single-arg on C++98/03)
*     destroy(_p)                            calls _p->~U()
*   non-members:
*     operator==                              always true (stateless)
*     operator!=                              always false
*
* tier behaviour:
*   C++98/03      Single-arg construct(pointer, const_reference).
*                 No noexcept (uses RE_STD_NOEXCEPT shim).
*                 No is_always_equal / propagate_on_container_*.
*   C++11+        Variadic construct via perfect forwarding.
*                 propagate_on_container_move_assignment = true_type.
*                 is_always_equal = true_type.
*   C++20+        constexpr: the allocator itself, allocate, deallocate,
*                 construct and destroy. In a constant expression allocate
*                 makes an array of T, since only std's own allocator may
*                 call ::operator new there; so T must be default
*                 constructible. The elements exist until C++26, which lets
*                 construct make one there, and so finds the room empty.
*
* dependencies:
*   <new>                       gated on RE_STD_HAS_HEADER_NEW. allocate
*                               degrades to returning 0 on failure when
*                               <new> is unavailable, since it cannot
*                               throw bad_alloc.
*   re_std::addressof            for address().
*   internal::aligned_memory    for the memory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::allocator,
* re_std::propagate_on_container_move_assignment and re_std::is_always_equal,
* part of re_std's <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/allocator.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_ALLOCATOR_HPP
#define RE_STD_MEMORY_ALLOCATOR_HPP 1

// std
#include <cstddef>  // size_t, ptrdiff_t
// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../type_traits/alignment_of.hpp"  // alignment_of
#include "./allocation_result.hpp"          // allocation_result
#include "./addressof.hpp"                  // addressof

#if RE_STD_HAS_HEADER_NEW
    // re_std
    #include "../new/bad_array_new_length.hpp"  // bad_array_new_length
    #include "./aligned_memory.hpp"             // aligned_memory
    // std
    #include <new>  // placement new
#endif

#if ( (RE_STD_HAS_HEADER_NEW) &&                                               \
      (!RE_STD_HAS_EXCEPTIONS) )
    // std
    #include <cstdlib>  // std::abort, allocate's overflow without exceptions
#endif

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../type_traits/integral_constant.hpp"  // integral_constant
    #include "../utility/forward.hpp"                // forward
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "../type_traits/is_constant_evaluated.hpp"     // the function
    #include "../type_traits/is_default_constructible.hpp"  // the trait
#endif


namespace re_std
{

// =============================================================================
// allocator  -  primary template
// =============================================================================

// allocator<T>
//   class: stateless default allocator.
template<typename T>
class allocator
{
public:
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // value_type
    //   type: T, the type allocated.
    typedef T value_type;

    // size_type
    //   type: std::size_t, the type of a count of objects.
    typedef std::size_t size_type;

    // difference_type
    //   type: std::ptrdiff_t, the type of the distance between two pointers.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: T*. This and the three below were deprecated in C++17 and removed
    // in C++20; re_std keeps them for code that names them.
    typedef T* pointer;

    // const_pointer
    //   type: const T*.
    typedef const T* const_pointer;

    // reference
    //   type: T&.
    typedef T& reference;

    // const_reference
    //   type: const T&.
    typedef const T& const_reference;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // propagate_on_container_move_assignment
        //   type: true_type: move assignment takes the source's allocator.
        typedef true_type propagate_on_container_move_assignment;

        // is_always_equal
        //   type: true_type: any two allocators compare equal, having no state.
        typedef true_type is_always_equal;
    #endif

    // rebind
    //   struct: the C++98 way to name this allocator for another type, kept on
    // every tier so that C++98 code and allocator_traits' substitution fallback
    // can use it.
    template<typename U>
    struct rebind
    {
        // other
        //   type: allocator<U>.
        typedef allocator<U> other;
    };

    // -------------------------------------------------------------------------
    // construction / destruction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an allocator; it has no state.
     */
    RE_STD_CONSTEXPR_CPP20
    allocator() RE_STD_NOEXCEPT
    {
    }

    /**
     * @brief Copies an allocator; it has no state.
     */
    RE_STD_CONSTEXPR_CPP20
    allocator(
        const allocator&
    ) RE_STD_NOEXCEPT
    {
    }

    /**
     * @brief Makes an allocator<T> from an allocator<U>; both have no state.
     */
    template<typename U>
    RE_STD_CONSTEXPR_CPP20
    allocator(
        const allocator<U>&
    ) RE_STD_NOEXCEPT
    {
    }

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        /**
         * @brief Assigns an allocator; it has no state.
         *
         * @return *this.
         */
        allocator& operator=(
            const allocator&
        ) = default;
    #endif

    /**
     * @brief Destroys the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    ~allocator()
    {
    }

    // -------------------------------------------------------------------------
    // address  (retained from C++98; deprecated in std C++17,
    //           removed in std C++20)
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the real address of _r.
     *
     * @note    Kept from C++98: deprecated in C++17 and removed in C++20.
     *
     * @param[in] _r  the object.
     * @return addressof(_r).
     */
    pointer address(
        reference _r
    ) const RE_STD_NOEXCEPT
    {
        return re_std::addressof(_r);
    }

    /**
     * @brief Returns the real address of a const _r.
     *
     * @param[in] _r  the object.
     * @return addressof(_r).
     */
    const_pointer address(
        const_reference _r
    ) const RE_STD_NOEXCEPT
    {
        return re_std::addressof(_r);
    }

    // -------------------------------------------------------------------------
    // allocate / deallocate
    // -------------------------------------------------------------------------

    /**
     * @brief Gets raw, uninitialized storage for _n objects of T, from
     *        ::operator new; constexpr from C++20.
     *
     * @warning Without <new> it cannot allocate and returns null, the only
     *          signal it has there; with exceptions off it aborts where it
     *          would throw.
     *
     * @param[in] _n  how many objects.
     * @return the storage, aligned as T asks; throws bad_array_new_length when
     *         _n * sizeof(T) would overflow, and bad_alloc when the allocation
     *         fails.
     */
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr pointer allocate(size_type _n)
    #else
        pointer allocate(size_type _n)
    #endif
    {
        // overflow check: if _n * sizeof(T) would wrap size_type, ask
        // for too-few bytes and silently corrupt. Catch it here.
        if (_n > this->max_size())
        {
            #if ( (RE_STD_HAS_HEADER_NEW) &&                                   \
                  (RE_STD_HAS_EXCEPTIONS) )
                throw bad_array_new_length();
            #elif RE_STD_HAS_HEADER_NEW
                // exceptions off: std's allocators abort here, and so must
                // this one - callers do not check for a null result
                std::abort();
            #else
                // no <new> means no bad_alloc. Return 0 and trust the
                // caller to check; this is the only signalling channel
                // available on this tier.
                return 0;
            #endif
        }

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // a constant expression may not call ::operator new, but may make
            // an array: the elements are there from the start, and an owner
            // assigns to them where it would else construct
            if (re_std::is_constant_evaluated())
            {
                if constexpr (is_default_constructible<T>::value)
                {
                    const pointer room = new T[_n];

                    #if ( defined(__cpp_constexpr) && \
                          (__cpp_constexpr >= 202406L) )
                        // it may construct there from C++26 on, and finds the
                        // room as empty as everywhere else
                        for (size_type i = 0; i < _n; ++i)
                        {
                            room[i].~T();
                        }
                    #endif

                    return room;
                }
            }
        #endif

        #if RE_STD_HAS_HEADER_NEW
            return static_cast<pointer>(internal::aligned_memory::take(
                _n * sizeof(T),
                alignment_of<T>::value));
        #else
            // without <new>, ::operator new is still callable on most
            // hosted impls (it's a builtin), but we can't be sure. Fall
            // back to returning 0; no portable allocation primitive.
            (void)_n;

            return 0;
        #endif
    }

    /**
     * @brief Gets storage for _n objects of T at least: for as many, since
     *        ::operator new does not say how much more there is.
     *
     * @param[in] _n  how many objects.
     * @return the storage, and _n.
     */
    RE_STD_CONSTEXPR_CPP20
    allocation_result<pointer, size_type>
    allocate_at_least(
        size_type _n
    )
    {
        const allocation_result<pointer, size_type> out = {
            this->allocate(_n),
            _n };

        return out;
    }

    /**
     * @brief Gives back storage from allocate(); constexpr from C++20.
     *
     * @param[in] _p  the storage.
     * @param[in] _n  the count given to allocate; ignored here, kept for sized
     *                deallocation.
     * @pre    _p came from allocate(_n) on an equal allocator.
     */
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr void deallocate(pointer _p, size_type _n) RE_STD_NOEXCEPT
    #else
        void deallocate(pointer _p, size_type _n) RE_STD_NOEXCEPT
    #endif
    {
        (void)_n;

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // an array, as allocate() made it, and as an array it destroys its
            // elements
            if (re_std::is_constant_evaluated())
            {
                if constexpr (is_default_constructible<T>::value)
                {
                    #if ( defined(__cpp_constexpr) && \
                          (__cpp_constexpr >= 202406L) )
                        for (size_type i = 0; i < _n; ++i)
                        {
                            ::new (static_cast<void*>(_p + i)) T();
                        }
                    #endif

                    delete[] _p;

                    return;
                }
            }
        #endif

        #if RE_STD_HAS_HEADER_NEW
            internal::aligned_memory::give(
                const_cast<void*>(static_cast<const volatile void*>(_p)),
                alignment_of<T>::value);
        #else
            (void)_p;
        #endif

        return;
    }

    // -------------------------------------------------------------------------
    // max_size
    //   (retained from C++98; deprecated in std C++17, removed in C++20)
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the largest _n that allocate(_n) accepts.
     *
     * @return size_type(-1) / sizeof(T), size_type being unsigned.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type max_size() const RE_STD_NOEXCEPT
    {
        return static_cast<size_type>(-1) / sizeof(T);
    }

    // -------------------------------------------------------------------------
    // construct / destroy
    //   (retained from C++98; deprecated in std C++17, removed in C++20)
    // -------------------------------------------------------------------------

    #if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

        /**
         * @brief Builds a U at _p from _args, by placement new (C++11 and
         *        later).
         *
         * @param[in] _p     the storage.
         * @param[in] _args  U's constructor's arguments, forwarded.
         */
        template<typename U,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void construct(
            U*        _p,
            Args&&... _args
        )
        {
            ::new (static_cast<void*>(_p))
                U(re_std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief Destroys the U at _p (C++11 and later).
         *
         * @param[in] _p  the object.
         */
        template<typename U>
        RE_STD_CONSTEXPR_CPP20
        void destroy(
            U* _p
        )
        {
            _p->~U();

            return;
        }

    #else

        /**
         * @brief Builds a T at _p from a copy of _val, as C++98's
         *        std::allocator does.
         *
         * @param[in] _p    the storage.
         * @param[in] _val  the value.
         */
        void construct(
            pointer         _p,
            const_reference _val
        )
        {
            ::new (static_cast<void*>(_p)) T(_val);

            return;
        }

        /**
         * @brief Destroys the T at _p (C++98/03).
         *
         * @param[in] _p  the object.
         */
        void destroy(
            pointer _p
        )
        {
            _p->~T();

            return;
        }

    #endif
};

// =============================================================================
// allocator<void>  -  void specialisation
// =============================================================================

// allocator<void>
//   class: void specialisation. Cannot allocate or deallocate, but
// provides the rebind machinery so that code generic in the element
//   type can name allocator<void>::rebind<T>::other.
//
//   Deprecated in std C++17, removed in std C++20. Re_std retains for
//   back-compat with code that names it directly.
template<>
class allocator<void>
{
public:
    // value_type
    //   type: void: allocator<void> allocates nothing.
    typedef void value_type;

    // pointer
    //   type: void*.
    typedef void* pointer;

    // const_pointer
    //   type: const void*.
    typedef const void* const_pointer;

    // rebind
    //   struct: the C++98 way to name this allocator for another type.
    template<typename U>
    struct rebind
    {
        // other
        //   type: allocator<U>.
        typedef allocator<U> other;
    };

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // propagate_on_container_move_assignment
        //   type: true_type, as for every allocator: defined for void too,
        // since generic allocator code in tuple and optional may name it.
        typedef true_type propagate_on_container_move_assignment;

        // is_always_equal
        //   type: true_type: any two allocators compare equal, having no state.
        typedef true_type is_always_equal;
    #endif

    /**
     * @brief Makes an allocator<void>.
     */
    RE_STD_CONSTEXPR_CPP20
    allocator() RE_STD_NOEXCEPT
    {
    }

    /**
     * @brief Copies an allocator<void>.
     */
    RE_STD_CONSTEXPR_CPP20
    allocator(
        const allocator&
    ) RE_STD_NOEXCEPT
    {
    }

    /**
     * @brief Makes an allocator<void> from an allocator<U>.
     */
    template<typename U>
    RE_STD_CONSTEXPR_CPP20
    allocator(
        const allocator<U>&
    ) RE_STD_NOEXCEPT
    {
    }
};

// =============================================================================
// operator==  /  operator!=
// =============================================================================

// all instances of allocator<T> compare equal. Cross-element-type
// comparison is allowed and also returns true (per the standard,
// stateless allocators that share the same value-type pattern compare
// equal regardless of T).

/**
 * @brief Compares two allocators: always equal, as they have no state.
 *
 * @return true.
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR_INLINE
bool
operator==(
    const allocator<T1>&,
    const allocator<T2>&
) RE_STD_NOEXCEPT
{
    return true;
}

/**
 * @brief Compares two allocators for inequality: never, as they have no state.
 *
 * @return false.
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR_INLINE
bool
operator!=(
    const allocator<T1>&,
    const allocator<T2>&
) RE_STD_NOEXCEPT
{
    return false;
}

}  // re_std


#endif  // RE_STD_MEMORY_ALLOCATOR_HPP
