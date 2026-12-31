/*******************************************************************************
* re_std [memory]                                           sp_control_block.hpp
*
* sp_control_block class header:
* shared_ptr / weak_ptr control block hierarchy and atomic counters.
*
* this is an INTERNAL header. The control block is an implementation
* detail of shared_ptr and weak_ptr; user code should never name these
* types directly.
*
* layout invariant:
*   m_use_count    strong references (shared_ptr's holding the object).
*                  When this reaches 0, dispose() runs on the managed
*                  object.
*   m_weak_count   weak references plus 1 if m_use_count > 0. Holding
*                  +1 from "use_count > 0" prevents the cb from being
*                  destroyed while strong refs exist. When this reaches
*                  0, destroy() runs and the cb itself is deallocated.
*
* concrete cb variants:
*   sp_cb_pointer<U, D>          allocated separately from the object,
*                                  holds the U* and a deleter D.
*   sp_cb_inplace<U>              single-allocation cb that holds U
*                                  inline. Used by make_shared.
*   sp_cb_alloc_inplace<U, Alloc> single-allocation cb with an
*                                  allocator copy. Used by
*                                  allocate_shared. destroy() rebinds
*                                  and deallocates self via Alloc.
*
* NOT implemented in this phase (will ship in 4b):
*   sp_cb_pointer_alloc            for shared_ptr(p, d, alloc) ctors.
*
* atomic refcounts:
*   RE_STD_HAS_SP_ATOMICS         1 when the compiler has atomic operations of
*                                  its own: __atomic_* of GCC, Clang and
*                                  Intel, _Interlocked* of MSVC.
*
* When atomics are unavailable, the cb falls back to plain int ops.
* This is single-thread-correct; multi-thread usage of shared_ptr on
* such a configuration is UNSAFE. Document accordingly.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <memory> at once: it
* includes each header of its folder, memory/.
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
* path:      /include/re_std/cpp/memory/sp_control_block.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_SP_CONTROL_BLOCK_HPP
#define RE_STD_MEMORY_SP_CONTROL_BLOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // size_t

    #if RE_STD_HAS_RTTI
        // std
        #include <typeinfo>  // type_info, typeid
    #endif

    #if RE_STD_HAS_HEADER_NEW
        // std
        #include <new>  // placement new
    #endif

    #if !RE_STD_HAS_EXCEPTIONS
        // std
        #include <cstdlib>  // abort
    #endif

    #include "../new/bad_array_new_length.hpp"  // bad_array_new_length
    #include "./aligned_memory.hpp"    // aligned_memory
    #include "./allocator_traits.hpp"  // allocator_traits, rebind_alloc
    #include "../utility/forward.hpp"  // forward
    #include "../utility/move.hpp"     // move


// =============================================================================
// RE_STD_HAS_SP_ATOMICS
// =============================================================================

#ifndef RE_STD_HAS_SP_ATOMICS
    #if defined(__has_builtin)
        #if __has_builtin(__atomic_fetch_add) && __has_builtin(__atomic_load_n)
            #define RE_STD_HAS_SP_ATOMICS 1
        #else
            #define RE_STD_HAS_SP_ATOMICS 0
        #endif
    #elif defined(RE_STD_COMPILER_GCC) || defined(RE_STD_COMPILER_INTEL)
        #define RE_STD_HAS_SP_ATOMICS 1
    #elif defined(_MSC_VER)
        #define RE_STD_HAS_SP_ATOMICS 1
    #else
        #define RE_STD_HAS_SP_ATOMICS 0
    #endif
#endif

#if ( (RE_STD_HAS_SP_ATOMICS)  &&                                              \
      defined(_MSC_VER)        &&                                              \
      !defined(__clang__) )
    // _InterlockedCompareExchange, _InterlockedIncrement, _InterlockedDecrement
    //   function: the compiler's own; intrin.h, which declares them, brings
    // thousands more.
    extern "C"
    long
    __cdecl
    _InterlockedCompareExchange(
        long volatile*,
        long,
        long
    );

    extern "C"
    long
    __cdecl
    _InterlockedIncrement(
        long volatile*
    );

    extern "C"
    long
    __cdecl
    _InterlockedDecrement(
        long volatile*
    );

    #pragma intrinsic(_InterlockedCompareExchange)
    #pragma intrinsic(_InterlockedIncrement)
    #pragma intrinsic(_InterlockedDecrement)
#endif

namespace re_std
{
namespace internal
{

// =============================================================================
// atomic counter helpers
// =============================================================================

// sp_count_t
//   type: the type of the use and weak counts.
typedef long sp_count_t;

#if RE_STD_HAS_SP_ATOMICS

    /**
     * @brief Reads a reference count, atomically, with acquire order.
     *
     * @param[in] _p  the counter.
     * @return the count.
     */
    inline
    sp_count_t
    sp_atomic_load(
        const sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(_MSC_VER) && !defined(__clang__) )
            return ::_InterlockedCompareExchange(const_cast<sp_count_t*>(_p),
                                                 0,
                                                 0);
        #else
            return __atomic_load_n(_p,
                                   __ATOMIC_ACQUIRE);
        #endif
    }

    /**
     * @brief Adds one to a reference count, atomically.
     *
     * @param[in] _p  the counter.
     * @return the count before, not after.
     */
    inline
    sp_count_t
    sp_atomic_inc(
        sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(_MSC_VER) && !defined(__clang__) )
            // it gives the count after
            return ::_InterlockedIncrement(_p) - 1;
        #else
            return __atomic_fetch_add(_p,
                                      1,
                                      __ATOMIC_ACQ_REL);
        #endif
    }

    /**
     * @brief Takes one from a reference count, atomically, with acquire-release
     *        order, so the last owner sees every other owner's writes.
     *
     * @param[in] _p  the counter.
     * @return the count before, not after.
     */
    inline
    sp_count_t
    sp_atomic_dec(
        sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(_MSC_VER) && !defined(__clang__) )
            // it gives the count after
            return ::_InterlockedDecrement(_p) + 1;
        #else
            return __atomic_fetch_sub(_p,
                                      1,
                                      __ATOMIC_ACQ_REL);
        #endif
    }

    /**
     * @brief Adds one to a reference count unless it is zero, by a
     *        compare-and-swap loop: weak_ptr::lock's step.
     *
     * @param[in] _p  the counter.
     * @return true when it added one; false when the count was zero.
     */
    inline
    bool
    sp_atomic_inc_if_nonzero(
        sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(_MSC_VER) && !defined(__clang__) )
            sp_count_t expected = sp_atomic_load(_p);

            while (expected != 0)
            {
                const sp_count_t found = ::_InterlockedCompareExchange(
                    _p,
                    expected + 1,
                    expected);

                if (found == expected)
                {
                    return true;
                }

                expected = found;
            }

            return false;
        #else
            sp_count_t expected = __atomic_load_n(_p,
                                                  __ATOMIC_RELAXED);
            for (;;)
            {
                if (expected == 0)
                {
                    return false;
                }

                if (__atomic_compare_exchange_n(_p,
                                                &expected,
                                                expected + 1,
                                                true /* weak */,
                                                __ATOMIC_ACQ_REL,
                                                __ATOMIC_RELAXED))
                {
                    return true;
                }
            }
        #endif
    }

#else  // !RE_STD_HAS_SP_ATOMICS

    // fallback: plain int ops. Single-thread only.

    /**
     * @brief Reads a reference count.
     *
     * @warning Without atomic builtins: not thread-safe.
     *
     * @param[in] _p  the counter.
     * @return the count.
     */
    inline
    sp_count_t
    sp_atomic_load(
        const sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        return *_p;
    }

    /**
     * @brief Adds one to a reference count.
     *
     * @warning Without atomic builtins: not thread-safe.
     *
     * @param[in] _p  the counter.
     * @return the count before.
     */
    inline
    sp_count_t
    sp_atomic_inc(
        sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        sp_count_t old = *_p;
        ++*_p;

        return old;
    }

    /**
     * @brief Takes one from a reference count.
     *
     * @warning Without atomic builtins: not thread-safe.
     *
     * @param[in] _p  the counter.
     * @return the count before.
     */
    inline
    sp_count_t
    sp_atomic_dec(
        sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        sp_count_t old = *_p;
        --*_p;

        return old;
    }

    /**
     * @brief Adds one to a reference count unless it is zero.
     *
     * @warning Without atomic builtins: not thread-safe.
     *
     * @param[in] _p  the counter.
     * @return true when it added one.
     */
    inline
    bool
    sp_atomic_inc_if_nonzero(
        sp_count_t* _p
    ) RE_STD_NOEXCEPT
    {
        if (*_p == 0)
        {
            return false;
        }

        ++*_p;

        return true;
    }

#endif  // RE_STD_HAS_SP_ATOMICS

// =============================================================================
// sp_control_block_base
// =============================================================================

// sp_control_block_base
//   class: the counts and the virtual dispose and destroy every control block
// shares.
class sp_control_block_base
{
public:
    sp_count_t m_use_count;
    sp_count_t m_weak_count;

    /**
     * @brief Makes a control block with one owner and one weak reference, which
     *        the owners hold together.
     */
    sp_control_block_base() RE_STD_NOEXCEPT
        : m_use_count(1),
          m_weak_count(1)
    {
    }

    /**
     * @brief Destroys the control block.
     */
    virtual
    ~sp_control_block_base() RE_STD_NOEXCEPT
    {
    }

    /**
     * @brief Destroys the object owned: what the last owner calls.
     */
    virtual
    void dispose() RE_STD_NOEXCEPT = 0;   // destroy managed object
    /**
     * @brief Frees the control block itself: what the last reference calls.
     */
    virtual
    void destroy() RE_STD_NOEXCEPT = 0;   // destroy this cb

    #if RE_STD_HAS_RTTI
        /**
         * @brief Returns the deleter, if the block holds one of type _ti; by
         *        default none.
         *
         * @return null.
         */
        virtual
        void* get_deleter(
            const std::type_info&
        ) RE_STD_NOEXCEPT
        {
            return 0;
        }
    #endif

    // ---- ref-count operations ----

    /**
     * @brief Adds an owner.
     */
    void add_ref() RE_STD_NOEXCEPT
    {
        sp_atomic_inc(&m_use_count);

        return;
    }

    /**
     * @brief Adds an owner unless there are none left.
     *
     * @return true when it added one.
     */
    bool add_ref_if_nonzero() RE_STD_NOEXCEPT
    {
        return sp_atomic_inc_if_nonzero(&m_use_count);
    }

    /**
     * @brief Removes an owner: the last one disposes of the object and drops
     *        the owners' weak reference.
     */
    void release() RE_STD_NOEXCEPT
    {
        if (sp_atomic_dec(&m_use_count) == 1)
        {
            // strong count went 1 -> 0
            dispose();
            weak_release();
        }

        return;
    }

    /**
     * @brief Adds a weak reference.
     */
    void weak_add_ref() RE_STD_NOEXCEPT
    {
        sp_atomic_inc(&m_weak_count);

        return;
    }

    /**
     * @brief Removes a weak reference: the last one destroys the control block.
     */
    void weak_release() RE_STD_NOEXCEPT
    {
        if (sp_atomic_dec(&m_weak_count) == 1)
        {
            destroy();
        }

        return;
    }

    /**
     * @brief Counts the owners.
     *
     * @return the count.
     */
    sp_count_t use_count() const RE_STD_NOEXCEPT
    {
        return sp_atomic_load(&m_use_count);
    }

private:
    /**
     * @brief Copying and copy assignment are deleted at every standard: a copy
     *        would duplicate the counts.
     */
    RE_STD_DELETED_FN(
        sp_control_block_base(const sp_control_block_base&)
    ) RE_STD_DELETED_FN(sp_control_block_base& operator=(
                       const sp_control_block_base&))
};

// =============================================================================
// sp_cb_pointer  -  for shared_ptr(ptr) and shared_ptr(ptr, deleter)
// =============================================================================

// sp_cb_pointer
//   class: control block allocated apart from the object: it holds the object's
// pointer, so that dispose can reach it, and the deleter.
template<typename U,
         typename D>
class sp_cb_pointer : public sp_control_block_base
{
    U* m_ptr;
    D  m_del;

public:
    /**
     * @brief Makes a control block for _p, to be deleted with _d.
     *
     * @param[in] _p  the object.
     * @param[in] _d  the deleter.
     */
    sp_cb_pointer(
        U* _p,
        D  _d
    )
        : m_ptr(_p),
          m_del(re_std::move(_d))
    {
    }

    /**
     * @brief Calls the deleter on the object.
     */
    void dispose() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        m_del(m_ptr);

        return;
    }

    /**
     * @brief Deletes the control block.
     */
    void destroy() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        delete this;

        return;
    }

    #if RE_STD_HAS_RTTI
        /**
         * @brief Returns the deleter if _ti names its type.
         *
         * @param[in] _ti  the type asked for.
         * @return the deleter as void*, or null.
         */
        void* get_deleter(
            const std::type_info& _ti
        ) RE_STD_NOEXCEPT RE_STD_OVERRIDE
        {
            if (_ti == typeid(D))
            {
                return &m_del;
            }

            return 0;
        }
    #endif
};

// =============================================================================
// sp_cb_inplace  -  for make_shared
// =============================================================================

// sp_for_overwrite_t
//   struct: tag for for_overwrite construction: tells default-initialization,
// cb(sp_for_overwrite_t{}), from value-initialization, cb(args...).
struct sp_for_overwrite_t
{
};

// sp_cb_inplace
//   class: control block holding the object inline: one allocation for both.
template<typename U>
class sp_cb_inplace : public sp_control_block_base
{
    alignas(U) char m_storage[sizeof(U)];

public:
    /**
     * @brief Takes the room for a block, aligned as U asks at every level.
     *
     * @param[in] _size  the size of the block.
     * @return the room; throws bad_alloc where there is none.
     */
    static
    void* operator new(
        std::size_t _size
    )
    {
        return aligned_memory::take(_size,
                                    alignof(sp_cb_inplace));
    }

    /**
     * @brief Gives the room of a block back.
     *
     * @param[in] _room  the room.
     */
    static
    void operator delete(
        void* _room
    ) RE_STD_NOEXCEPT
    {
        aligned_memory::give(_room,
                             alignof(sp_cb_inplace));

        return;
    }

private:

    /**
     * @brief Returns the object in the block's storage.
     *
     * @return a pointer to it.
     */
    U* m_obj_ptr() RE_STD_NOEXCEPT
    {
        return reinterpret_cast<U*>(&m_storage[0]);
    }

public:
    /**
     * @brief Makes a control block holding a U built in place from _args.
     *
     * @param[in] _args  U's constructor's arguments, forwarded.
     */
    template<typename... Args>
    explicit
    sp_cb_inplace(
        Args&&... _args
    )
    {
        ::new (static_cast<void*>(&m_storage[0]))
            U(re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Makes a control block holding a default-initialized U, for
     *        make_shared_for_overwrite.
     */
    explicit
    sp_cb_inplace(
        sp_for_overwrite_t
    )
    {
        ::new (static_cast<void*>(&m_storage[0])) U;
    }

    /**
     * @brief Returns the object in the block.
     *
     * @return a pointer to it.
     */
    U* get() RE_STD_NOEXCEPT
    {
        return m_obj_ptr();
    }

    /**
     * @brief Destroys the object in place.
     */
    void dispose() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        m_obj_ptr()->~U();

        return;
    }

    /**
     * @brief Deletes the control block.
     */
    void destroy() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        delete this;

        return;
    }
};

// =============================================================================
// sp_cb_alloc_inplace  -  for allocate_shared
// =============================================================================

// sp_cb_alloc_inplace
//   class: control block holding the object inline and a copy of the allocator,
// which deallocates the block itself once it is destroyed.
template<typename U,
         typename Alloc>
class sp_cb_alloc_inplace : public sp_control_block_base
{
    alignas(U) char m_storage[sizeof(U)];
    Alloc m_alloc;

    /**
     * @brief Returns the object in the block's storage.
     *
     * @return a pointer to it.
     */
    U* m_obj_ptr() RE_STD_NOEXCEPT
    {
        return reinterpret_cast<U*>(&m_storage[0]);
    }

public:
    /**
     * @brief Makes a control block holding a U built in place from _args; it
     *        keeps a copy of _a.
     *
     * @param[in] _a     the allocator.
     * @param[in] _args  U's constructor's arguments, forwarded.
     */
    template<typename... Args>
    sp_cb_alloc_inplace(
        const Alloc& _a,
        Args&&...    _args
    )
        : m_alloc(_a)
    {
        ::new (static_cast<void*>(&m_storage[0]))
            U(re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Makes a control block holding a default-initialized U, for
     *        allocate_shared_for_overwrite.
     *
     * @param[in] _a  the allocator.
     */
    sp_cb_alloc_inplace(
        const Alloc& _a,
        sp_for_overwrite_t
    )
        : m_alloc(_a)
    {
        ::new (static_cast<void*>(&m_storage[0])) U;
    }

    /**
     * @brief Returns the object in the block.
     *
     * @return a pointer to it.
     */
    U* get() RE_STD_NOEXCEPT
    {
        return m_obj_ptr();
    }

    /**
     * @brief Destroys the object in place.
     */
    void dispose() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        m_obj_ptr()->~U();

        return;
    }

    /**
     * @brief Frees the block through a copy of its allocator, rebound, taken
     *        before the block goes.
     */
    void destroy() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        // the cb was allocated via a rebound Alloc. To deallocate it,
        // we need a fresh rebind. Critical ordering: take a COPY of
        // the allocator BEFORE destructing self (which destructs
        // m_alloc), then deallocate using the copy.
        typedef typename allocator_traits<Alloc>
            ::template rebind_alloc<sp_cb_alloc_inplace> alloc_cb_t;

        alloc_cb_t a(m_alloc);
        this->~sp_cb_alloc_inplace();
        allocator_traits<alloc_cb_t>::deallocate(a,
                                                 this,
                                                 1);

        return;
    }
};

// =============================================================================
// sp_cb_pointer_alloc  -  for shared_ptr(p, d, alloc)
// =============================================================================

// sp_cb_pointer_alloc
//   class: control block for shared_ptr(p, d, alloc): allocated through Alloc
// rebound, which destroy uses to free it; dispose calls the deleter on the
// pointer.
template<typename U,
         typename D,
         typename Alloc>
class sp_cb_pointer_alloc : public sp_control_block_base
{
    U*    m_ptr;
    D     m_del;
    Alloc m_alloc;

public:
    /**
     * @brief Makes a control block for _p, to be deleted with _d; it keeps a
     *        copy of _a to free itself.
     *
     * @param[in] _p  the object.
     * @param[in] _d  the deleter.
     * @param[in] _a  the allocator.
     */
    sp_cb_pointer_alloc(
        U*           _p,
        D            _d,
        const Alloc& _a
    )
        : m_ptr(_p),
          m_del(re_std::move(_d)),
          m_alloc(_a)
    {
    }

    /**
     * @brief Calls the deleter on the object.
     */
    void dispose() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        m_del(m_ptr);

        return;
    }

    /**
     * @brief Frees the block through a copy of its allocator, rebound, taken
     *        before the block goes.
     */
    void destroy() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        // same dance as sp_cb_alloc_inplace: take a copy of the
        // allocator before destructing self, then deallocate via the
        // copy.
        typedef typename allocator_traits<Alloc>
            ::template rebind_alloc<sp_cb_pointer_alloc> alloc_cb_t;

        alloc_cb_t a(m_alloc);
        this->~sp_cb_pointer_alloc();
        allocator_traits<alloc_cb_t>::deallocate(a,
                                                 this,
                                                 1);

        return;
    }

    #if RE_STD_HAS_RTTI
        /**
         * @brief Returns the deleter if _ti names its type.
         *
         * @param[in] _ti  the type asked for.
         * @return the deleter as void*, or null.
         */
        void* get_deleter(
            const std::type_info& _ti
        ) RE_STD_NOEXCEPT RE_STD_OVERRIDE
        {
            if (_ti == typeid(D))
            {
                return &m_del;
            }

            return 0;
        }
    #endif
};

/**
 * @brief Refuses a count of elements that take more room than there can be.
 *
 * @param[in] _count   how many elements.
 * @param[in] _before  the room before them, in bytes.
 * @throws bad_array_new_length where it is too many.
 */
template<typename U>
void
sp_check_count(
    std::size_t _count,
    std::size_t _before
)
{
    if (_count > (static_cast<std::size_t>(-1) - _before) / sizeof(U))
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw bad_array_new_length();
        #else
            std::abort();
        #endif
    }

    return;
}

// =============================================================================
// sp_cb_inplace_array  -  for make_shared<T[]>(n)
// =============================================================================

// sp_cb_inplace_array
//   class: control block holding an array whose size is known only at run time,
// in one allocation laid out so:
//
//   +------------------+------+----------+----------+ ... +----------+
//   |   cb base+count  | pad? |    T[0]  |    T[1]  |     |  T[n-1]  |
//   +------------------+------+----------+----------+ ... +----------+
//   ^this              ^                 ^
//   |                  |                 +-- aligned for T
//   |                  +-- size is round_up(sizeof(self), alignof(T))
//
// Allocation: take(n), aligned for both, which counts total_bytes(n).
// Deallocation: give(this), in destroy().
template<typename U>
class sp_cb_inplace_array : public sp_control_block_base
{
    std::size_t m_count;

public:
    /**
     * @brief Returns the size of the block rounded up to U's alignment: where
     *        the elements start.
     *
     * @return the offset in bytes.
     */
    static
    std::size_t offset_to_array() RE_STD_NOEXCEPT
    {
        const std::size_t s = sizeof(sp_cb_inplace_array);
        const std::size_t a = alignof(U);

        return (s + a - 1) / a * a;
    }

    /**
     * @brief Returns how the room is aligned: for the block and for U.
     *
     * @return the alignment.
     */
    static
    std::size_t alignment() RE_STD_NOEXCEPT
    {
        return (alignof(U) > alignof(sp_cb_inplace_array))
                   ? alignof(U)
                   : alignof(sp_cb_inplace_array);
    }

    /**
     * @brief Takes the room for a block and _count elements.
     *
     * @param[in] _count  how many elements.
     * @return the room; throws bad_array_new_length where it is more than there
     *         can be, and bad_alloc where there is none.
     */
    static
    void* take(
        std::size_t _count
    )
    {
        sp_check_count<U>(_count,
                          offset_to_array() + alignment());

        return aligned_memory::take(total_bytes(_count),
                                    alignment());
    }

    /**
     * @brief Gives that room back.
     *
     * @param[in] _room  the room.
     */
    static
    void give(
        void* _room
    ) RE_STD_NOEXCEPT
    {
        aligned_memory::give(_room,
                             alignment());

        return;
    }

    /**
     * @brief Returns the bytes for the block and _count elements, a multiple of
     *        their alignment.
     *
     * @param[in] _count  how many elements.
     * @return the size.
     */
    static
    std::size_t total_bytes(
        std::size_t _count
    ) RE_STD_NOEXCEPT
    {
        const std::size_t s = offset_to_array() + sizeof(U) * _count;
        const std::size_t a = alignment();

        return (s + a - 1) / a * a;
    }

    /**
     * @brief Makes a control block for _count elements that follow it.
     *
     * @param[in] _count  how many elements.
     */
    explicit
    sp_cb_inplace_array(
        std::size_t _count
    ) RE_STD_NOEXCEPT
        : m_count(_count)
    {
    }

    /**
     * @brief Returns the first element, after the block.
     *
     * @return a pointer to it.
     */
    U* data() RE_STD_NOEXCEPT
    {
        return reinterpret_cast<U*>(
            reinterpret_cast<unsigned char*>(this) + offset_to_array());
    }

    /**
     * @brief Destroys the elements, last to first, as delete[] does.
     */
    void dispose() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        // destroy in reverse order, mirroring delete[].
        U* const arr = data();
        for (std::size_t i = m_count; i > 0; --i)
        {
            arr[i - 1].~U();
        }

        return;
    }

    /**
     * @brief Destroys the block, then frees the whole allocation.
     */
    void destroy() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        // destroy self, then free the entire allocation.
        this->~sp_cb_inplace_array();
        give(static_cast<void*>(this));

        return;
    }
};

// =============================================================================
// sp_cb_alloc_inplace_array  -  for allocate_shared<T[]>(alloc, n)
// =============================================================================

/**
 * @brief Finds the wider of two alignments.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return the wider one.
 */
constexpr
std::size_t
sp_wider(
    std::size_t _a,
    std::size_t _b
)
{
    return (_a > _b) ? _a : _b;
}

// sp_room
//   struct: a piece of the room for a block and its elements, of the alignment
// that both need: an allocator is asked for a count of such, and so knows it.
template<std::size_t Alignment>
struct sp_room
{
    // bytes
    //   member: that piece.
    alignas(Alignment) unsigned char bytes[Alignment];
};

// sp_cb_alloc_inplace_array
//   class: sp_cb_inplace_array allocated through Alloc rebound to pieces of
// room, its allocator held inline for destroy.
template<typename U,
         typename Alloc>
class sp_cb_alloc_inplace_array : public sp_control_block_base
{
    std::size_t m_count;
    Alloc       m_alloc;

public:
    /**
     * @brief Returns the size of the block rounded up to U's alignment: where
     *        the elements start.
     *
     * @return the offset in bytes.
     */
    static
    std::size_t offset_to_array() RE_STD_NOEXCEPT
    {
        const std::size_t s = sizeof(sp_cb_alloc_inplace_array);
        const std::size_t a = alignof(U);

        return (s + a - 1) / a * a;
    }

    // room
    //   type: a piece of room that is aligned for the elements and for the
    // block: for its base, the count and the allocator.
    typedef sp_room<sp_wider(alignof(U),
                             sp_wider(alignof(sp_control_block_base),
                                      sp_wider(alignof(std::size_t),
                                               alignof(Alloc))))> room;

    /**
     * @brief Returns how many pieces of room the block and _count elements
     *        take.
     *
     * @param[in] _count  how many elements.
     * @return the count; throws bad_array_new_length where it is more than
     *         there can be.
     */
    static
    std::size_t rooms(
        std::size_t _count
    )
    {
        sp_check_count<U>(_count,
                          offset_to_array() + sizeof(room));

        return ( (offset_to_array() + sizeof(U) * _count + sizeof(room) - 1) /
                 sizeof(room) );
    }

    /**
     * @brief Makes a control block for _count elements that follow it; it keeps
     *        a copy of _a.
     *
     * @param[in] _a      the allocator.
     * @param[in] _count  how many elements.
     */
    sp_cb_alloc_inplace_array(
        const Alloc& _a,
        std::size_t  _count
    ) RE_STD_NOEXCEPT
        : m_count(_count),
          m_alloc(_a)
    {
    }

    /**
     * @brief Returns the first element, after the block.
     *
     * @return a pointer to it.
     */
    U* data() RE_STD_NOEXCEPT
    {
        return reinterpret_cast<U*>(
            reinterpret_cast<unsigned char*>(this) + offset_to_array());
    }

    /**
     * @brief Destroys the elements, last to first, as delete[] does.
     */
    void dispose() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        U* const arr = data();
        for (std::size_t i = m_count; i > 0; --i)
        {
            arr[i - 1].~U();
        }

        return;
    }

    /**
     * @brief Frees the block and its elements' storage through a copy of its
     *        allocator, taken first.
     */
    void destroy() RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        // take a copy of the allocator BEFORE destructing self, then
        // rebind to pieces of room and deallocate the whole block.
        typedef typename allocator_traits<Alloc>
            ::template rebind_alloc<room> room_alloc_t;

        const std::size_t count = rooms(m_count);
        room_alloc_t      allocator(m_alloc);
        room* const       self  = reinterpret_cast<room*>(this);

        this->~sp_cb_alloc_inplace_array();
        allocator_traits<room_alloc_t>::deallocate(allocator,
                                                   self,
                                                   count);

        return;
    }
};

}  // internal
}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SP_CONTROL_BLOCK_HPP
