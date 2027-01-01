/*******************************************************************************
* djinterp [sync]                                                     atomic.hpp
*
* Atomic utilities for the thread-safe framework.
*   Provides semantic wrappers around std::atomic for common metadata patterns
* (element counts, version stamps). These types add no overhead beyond the
* underlying atomic - they exist to clarify intent and prevent mixing up
* unrelated atomic variables:
*
*   DAtomicSize        an atomic std::size_t, for lock-free element counts
*   DAtomicVersion     an atomic re_std::uint64_t, for version and generation
*                      stamps
*   DAtomicFlagGuard   an RAII guard for std::atomic_flag (set on construct,
*                      cleared on destruct)
*   DAtomicStampedPtr  a pointer and a stamp, updated as one
*
*   The header is empty below C++11, since it needs <atomic>. From C++20 the
* counters wait and notify.
*
* HOW TO USE
* ----------
*   Include it, or threadsafe.hpp. Use DAtomicSize for an element count,
* DAtomicVersion for a version stamp, DAtomicStampedPtr for a pointer with a
* stamp, and DAtomicFlagGuard to hold an atomic flag for a scope.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/sync/atomic.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ATOMIC SIZE
    ---------------
    1.  Types
    2.  Construction
    3.  Loads and stores
    4.  Arithmetic
    5.  Compare and exchange
    6.  Conversion
    7.  Waiting
2.  THE ATOMIC VERSION
    ------------------
    1.  Types
    2.  Construction
    3.  Loads and stores
    4.  Arithmetic
    5.  Compare and exchange
    6.  Conversion
    7.  Waiting
3.  THE ATOMIC FLAG GUARD
    ---------------------
4.  THE ATOMIC STAMPED POINTER
    --------------------------
    1.  Construction
    2.  Access
    3.  Compare and exchange
    4.  Implementation
*/

#ifndef DJINTERP_SYNC_ATOMIC_HPP
#define DJINTERP_SYNC_ATOMIC_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>   // std::atomic_flag, std::atomic, std::memory_order
#include <cstddef>  // std::size_t
// djinterp
#include "../djinterp.hpp"                  // framework root
#include "./concurrency_strategy_tags.hpp"  // DAtomicStrategyTag
#include "./sync_common.hpp"                // D_NONMOVABLE
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                    // uint64_t, uintptr_t


NS_DJINTERP


//==============================================================================
// 1.  THE ATOMIC SIZE
//==============================================================================

// a semantic wrapper for an atomic element count. Provides
// the standard atomic interface plus convenience methods
// for increment / decrement.

// DAtomicSize
//   class: an atomic element count, with the standard atomic interface and an
// increment and a decrement.
class DAtomicSize
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DAtomicSize)

    // 1.1    Types
    //--------------------------------------------------------------------------
    // value_type
    //   alias: the underlying value held atomically.
    // Mirrors std::atomic<T>::value_type so that generic
    // code (including the test trait surface) can probe
    // store/CAS overloads via T::value_type.
    using value_type = std::size_t;

    // concurrency_strategy_tag
    //   alias: declares this type as lock-free atomic
    // strategy. Read by concurrency_strategy_traits.hpp
    // tag-alias fast path.
    using concurrency_strategy_tag = DAtomicStrategyTag;

    // 1.2    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a count of 0.
     */
    DAtomicSize() noexcept
        : m_value(0)
    {}

    /**
     * @brief Constructs a count of a value.
     *
     * @param[in] _initial  the value.
     */
    explicit
    DAtomicSize(
        std::size_t _initial
    ) noexcept
        : m_value(_initial)
    {}

    // 1.3    Loads and stores
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the count.
     *
     * @param[in] _order  the ordering; seq_cst unless given.
     * @return the count.
     */
    std::size_t load(
        std::memory_order _order = std::memory_order_seq_cst
    ) const noexcept
    {
        return m_value.load(_order);
    }

    /**
     * @brief Sets the count.
     *
     * @param[in] _n      the count.
     * @param[in] _order  the ordering; seq_cst unless given.
     */
    void store(
        std::size_t       _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        m_value.store(_n,
                      _order);

        return;
    }

    // 1.4    Arithmetic
    //--------------------------------------------------------------------------
    /**
     * @brief Adds to the count.
     *
     * @param[in] _n      the amount.
     * @param[in] _order  the ordering; seq_cst unless given.
     * @return the count before.
     */
    std::size_t fetch_add(
        std::size_t       _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_value.fetch_add(_n,
                                 _order);
    }

    /**
     * @brief Subtracts from the count.
     *
     * @param[in] _n      the amount.
     * @param[in] _order  the ordering; seq_cst unless given.
     * @return the count before.
     */
    std::size_t fetch_sub(
        std::size_t       _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_value.fetch_sub(_n,
                                 _order);
    }

    /**
     * @brief Adds one to the count.
     *
     * @param[in] _order  the ordering; acq_rel unless given.
     * @return the count before.
     */
    std::size_t increment(
        std::memory_order _order = std::memory_order_acq_rel
    ) noexcept
    {
        return m_value.fetch_add(1,
                                 _order);
    }

    /**
     * @brief Subtracts one from the count.
     *
     * @param[in] _order  the ordering; acq_rel unless given.
     * @return the count before.
     */
    std::size_t decrement(
        std::memory_order _order = std::memory_order_acq_rel
    ) noexcept
    {
        return m_value.fetch_sub(1,
                                 _order);
    }

    // 1.5    Compare and exchange
    //--------------------------------------------------------------------------
    /**
     * @brief Sets the count where it is still the one expected; it may fail
     *        spuriously.
     *
     * @param[in,out] _expected  the count expected; on failure, receives the
     *                           current one.
     * @param[in]     _desired   the new count.
     * @param[in]     _success   the ordering on success; acq_rel unless given.
     * @param[in]     _failure   the ordering on failure; acquire unless given.
     * @return true when the count was set.
     */
    bool compare_exchange_weak(
        std::size_t&      _expected,
        std::size_t       _desired,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) noexcept
    {
        return m_value.compare_exchange_weak(
            _expected,
            _desired,
            _success,
            _failure);
    }

    /**
     * @brief Sets the count where it is still the one expected.
     *
     * @param[in,out] _expected  the count expected; on failure, receives the
     *                           current one.
     * @param[in]     _desired   the new count.
     * @param[in]     _success   the ordering on success; acq_rel unless given.
     * @param[in]     _failure   the ordering on failure; acquire unless given.
     * @return true when the count was set.
     */
    bool compare_exchange_strong(
        std::size_t&      _expected,
        std::size_t       _desired,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) noexcept
    {
        return m_value.compare_exchange_strong(
            _expected,
            _desired,
            _success,
            _failure);
    }

    // 1.6    Conversion
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the count, seq_cst.
     *
     * @return the count.
     */
    operator std::size_t() const noexcept
    {
        return m_value.load(
            std::memory_order_seq_cst);
    }

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

    // 1.7    Waiting
    //--------------------------------------------------------------------------
    /**
     * @brief Blocks while the count is still a value, until a notify.
     *
     * @param[in] _old    the value to wait out.
     * @param[in] _order  the ordering; seq_cst unless given.
     */
    void wait(
        std::size_t       _old,
        std::memory_order _order = std::memory_order_seq_cst
    ) const noexcept
    {
        m_value.wait(_old,
                     _order);

        return;
    }

    /**
     * @brief Wakes one thread waiting on the count.
     */
    void notify_one() noexcept
    {
        m_value.notify_one();

        return;
    }

    /**
     * @brief Wakes every thread waiting on the count.
     */
    void notify_all() noexcept
    {
        m_value.notify_all();

        return;
    }

#endif  // C++20

private:
    std::atomic<std::size_t> m_value;
};


//==============================================================================
// 2.  THE ATOMIC VERSION
//==============================================================================

// a semantic wrapper for an atomic version / generation
// counter. Used for optimistic concurrency control and
// ABA prevention.

// DAtomicVersion
//   class: an atomic version or generation counter, for optimistic concurrency
// control and ABA prevention.
class DAtomicVersion
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DAtomicVersion)

    // 2.1    Types
    //--------------------------------------------------------------------------
    // value_type
    //   alias: the underlying value held atomically.
    // Mirrors std::atomic<T>::value_type so that generic
    // code (including the test trait surface) can probe
    // store/CAS overloads via T::value_type.
    using value_type = re_std::uint64_t;

    // concurrency_strategy_tag
    //   alias: declares this type as lock-free atomic
    // strategy. Read by concurrency_strategy_traits.hpp
    // tag-alias fast path.
    using concurrency_strategy_tag = DAtomicStrategyTag;

    // 2.2    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a version of 0.
     */
    DAtomicVersion() noexcept
        : m_value(0)
    {}

    /**
     * @brief Constructs a version of a value.
     *
     * @param[in] _initial  the value.
     */
    explicit
    DAtomicVersion(
        re_std::uint64_t _initial
    ) noexcept
        : m_value(_initial)
    {}

    // 2.3    Loads and stores
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the version.
     *
     * @param[in] _order  the ordering; seq_cst unless given.
     * @return the version.
     */
    re_std::uint64_t load(
        std::memory_order _order = std::memory_order_seq_cst
    ) const noexcept
    {
        return m_value.load(_order);
    }

    /**
     * @brief Sets the version.
     *
     * @param[in] _v      the version.
     * @param[in] _order  the ordering; seq_cst unless given.
     */
    void store(
        re_std::uint64_t  _v,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        m_value.store(_v,
                      _order);

        return;
    }

    // 2.4    Arithmetic
    //--------------------------------------------------------------------------
    /**
     * @brief Adds to the version.
     *
     * @param[in] _n      the amount.
     * @param[in] _order  the ordering; seq_cst unless given.
     * @return the version before.
     */
    re_std::uint64_t fetch_add(
        re_std::uint64_t  _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_value.fetch_add(_n,
                                 _order);
    }

    /**
     * @brief Advances the version by one.
     *
     * @param[in] _order  the ordering; acq_rel unless given.
     * @return the version before.
     *
     * The standard mutation sequence: take old = bump(), mutate, and readers
     * comparing against old see a stale snapshot.
     */
    re_std::uint64_t bump(
        std::memory_order _order = std::memory_order_acq_rel
    ) noexcept
    {
        return m_value.fetch_add(1,
                                 _order);
    }

    // 2.5    Compare and exchange
    //--------------------------------------------------------------------------
    /**
     * @brief Sets the version where it is still the one expected; it may fail
     *        spuriously.
     *
     * @param[in,out] _expected  the version expected; on failure, receives the
     *                           current one.
     * @param[in]     _desired   the new version.
     * @param[in]     _success   the ordering on success; acq_rel unless given.
     * @param[in]     _failure   the ordering on failure; acquire unless given.
     * @return true when the version was set.
     */
    bool compare_exchange_weak(
        re_std::uint64_t& _expected,
        re_std::uint64_t  _desired,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) noexcept
    {
        return m_value.compare_exchange_weak(
            _expected,
            _desired,
            _success,
            _failure);
    }

    /**
     * @brief Sets the version where it is still the one expected.
     *
     * @param[in,out] _expected  the version expected; on failure, receives the
     *                           current one.
     * @param[in]     _desired   the new version.
     * @param[in]     _success   the ordering on success; acq_rel unless given.
     * @param[in]     _failure   the ordering on failure; acquire unless given.
     * @return true when the version was set.
     */
    bool compare_exchange_strong(
        re_std::uint64_t& _expected,
        re_std::uint64_t  _desired,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) noexcept
    {
        return m_value.compare_exchange_strong(
            _expected,
            _desired,
            _success,
            _failure);
    }

    // 2.6    Conversion
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the version, seq_cst.
     *
     * @return the version.
     */
    operator re_std::uint64_t() const noexcept
    {
        return m_value.load(
            std::memory_order_seq_cst);
    }

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

    // 2.7    Waiting
    //--------------------------------------------------------------------------
    /**
     * @brief Blocks while the version is still a value, until a notify.
     *
     * @param[in] _old    the value to wait out.
     * @param[in] _order  the ordering; seq_cst unless given.
     */
    void wait(
        re_std::uint64_t  _old,
        std::memory_order _order = std::memory_order_seq_cst
    ) const noexcept
    {
        m_value.wait(_old,
                     _order);

        return;
    }

    /**
     * @brief Wakes one thread waiting on the version.
     */
    void notify_one() noexcept
    {
        m_value.notify_one();

        return;
    }

    /**
     * @brief Wakes every thread waiting on the version.
     */
    void notify_all() noexcept
    {
        m_value.notify_all();

        return;
    }

#endif  // C++20

private:
    std::atomic<re_std::uint64_t> m_value;
};


//==============================================================================
// 3.  THE ATOMIC FLAG GUARD
//==============================================================================

// an RAII guard for std::atomic_flag. Sets the flag on
// construction (via test_and_set), clears on destruction.
//
// Primary use: one-shot initialization guards and
// simple spinlock patterns.

// DAtomicFlagGuard
//   class: sets a std::atomic_flag for its lifetime (test_and_set), and clears
// it at the end.
class DAtomicFlagGuard
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DAtomicFlagGuard)

    /**
     * @brief Sets a flag, noting whether it was set already.
     *
     * @param[in,out] _flag  the flag; it must outlive the guard.
     */
    explicit
    DAtomicFlagGuard(
        std::atomic_flag& _flag
    ) noexcept
        : m_flag(_flag),
          m_was_set(
              _flag.test_and_set(
                  std::memory_order_acquire))
    {}

    /**
     * @brief Clears the flag.
     */
    ~DAtomicFlagGuard()
    {
        m_flag.clear(std::memory_order_release);
    }

    /**
     * @brief Says whether the flag was set before this guard was constructed.
     *
     * @return true when it was.
     *
     * Use it to detect re-entrancy or contention.
     */
    bool was_set() const noexcept
    {
        return m_was_set;
    }

private:
    std::atomic_flag& m_flag;
    bool              m_was_set;
};


//==============================================================================
// 4.  THE ATOMIC STAMPED POINTER
//==============================================================================

// it combines a pointer and a version stamp into a single
// atomically-updated unit. Used to solve the ABA problem
// in lock-free data structures.
//
// Both are in one word of 64 bits: the stamp in the upper
// 16, above a pointer of 48 bits or fewer. A 32-bit
// platform's pointer has room to spare, and its compare and
// exchange is of 64 bits too.

// DAtomicStampedPtr
//   class: a pointer and a version stamp updated atomically as one unit,
// against the ABA problem.
template<typename Type>
class DAtomicStampedPtr
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DAtomicStampedPtr)

    // 4.1    Construction
    //--------------------------------------------------------------------------
    using stamp_type = re_std::uint16_t;
    using word_type  = re_std::uint64_t;

    /**
     * @brief Constructs a null pointer, stamp 0.
     */
    DAtomicStampedPtr() noexcept
        : m_packed(0)
    {}

    /**
     * @brief Constructs a pointer and a stamp.
     *
     * @param[in] _ptr    the pointer.
     * @param[in] _stamp  the stamp; 0 unless given.
     */
    explicit
    DAtomicStampedPtr(
        Type*      _ptr,
        stamp_type _stamp = 0
    ) noexcept
        : m_packed(pack(_ptr,
                        _stamp))
    {}

    // 4.2    Access
    //--------------------------------------------------------------------------
    /**
     * @brief Reads the pointer.
     *
     * @param[in] _order  the ordering; acquire unless given.
     * @return the pointer.
     */
    Type* load_ptr(
        std::memory_order _order = std::memory_order_acquire
    ) const noexcept
    {
        return unpack_ptr(m_packed.load(_order));
    }

    /**
     * @brief Reads the stamp.
     *
     * @param[in] _order  the ordering; acquire unless given.
     * @return the stamp.
     */
    stamp_type load_stamp(
        std::memory_order _order = std::memory_order_acquire
    ) const noexcept
    {
        return unpack_stamp(m_packed.load(_order));
    }

    /**
     * @brief Sets the pointer and the stamp together.
     *
     * @param[in] _ptr    the pointer.
     * @param[in] _stamp  the stamp.
     * @param[in] _order  the ordering; release unless given.
     */
    void store(
        Type*             _ptr,
        stamp_type        _stamp,
        std::memory_order _order = std::memory_order_release
    ) noexcept
    {
        m_packed.store(pack(_ptr,
                            _stamp),
                       _order);

        return;
    }

    // 4.3    Compare and exchange
    //--------------------------------------------------------------------------
    /**
     * @brief Sets the pointer and the stamp where both are still the ones
     *        expected; it may fail spuriously.
     *
     * @param[in,out] _expected_ptr    the pointer expected; on failure,
     *                                 receives the current one.
     * @param[in,out] _expected_stamp  the stamp expected; on failure, receives
     *                                 the current one.
     * @param[in]     _desired_ptr     the new pointer.
     * @param[in]     _desired_stamp   the new stamp.
     * @param[in]     _success         the ordering on success; acq_rel unless
     *                                 given.
     * @param[in]     _failure         the ordering on failure; acquire unless
     *                                 given.
     * @return true when both were set.
     */
    bool compare_exchange_weak(
        Type*&            _expected_ptr,
        stamp_type&       _expected_stamp,
        Type*             _desired_ptr,
        stamp_type        _desired_stamp,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) noexcept
    {
        word_type       expected = pack(_expected_ptr,
                                        _expected_stamp);
        const word_type desired  = pack(_desired_ptr,
                                        _desired_stamp);

        bool ok = m_packed.compare_exchange_weak(expected,
                                                 desired,
                                                 _success,
                                                 _failure);

        if (!ok)
        {
            _expected_ptr   = unpack_ptr(expected);
            _expected_stamp = unpack_stamp(expected);
        }

        return ok;
    }

private:
    // 4.4    Implementation
    //--------------------------------------------------------------------------
    /**
     * @brief Packs a pointer and a stamp into one word: the stamp in the upper
     *        16 bits.
     *
     * @warning Assumes 48-bit virtual addresses.
     *
     * @param[in] _ptr    the pointer.
     * @param[in] _stamp  the stamp.
     * @return the word.
     */
    static
    word_type pack(
        Type*      _ptr,
        stamp_type _stamp
    ) noexcept
    {
        const word_type raw = reinterpret_cast<re_std::uintptr_t>(_ptr);

        // upper 16 bits for stamp (48-bit VA assumption)
        return (raw & 0x0000FFFFFFFFFFFF) |
               (static_cast<word_type>(_stamp)
                   << 48);
    }

    /**
     * @brief The pointer a packed word holds, sign-extended from 48 bits to its
     *        canonical form. On ARM64 it is as it stands: a program's addresses
     *        there may take all 48 bits, and have zeros above them.
     *
     * @param[in] _packed  the word.
     * @return the pointer.
     */
    static
    Type* unpack_ptr(
        word_type _packed
    ) noexcept
    {
        word_type raw = _packed & 0x0000FFFFFFFFFFFF;

    #if (D_ENV_ARCH_TYPE != D_ENV_ARCH_TYPE_ARM64)
        // sign-extend from 48 bits for canonical form
        if ((raw >> 47) != 0u)
        {
            raw |= 0xFFFF000000000000;
        }
    #endif  // D_ENV_ARCH_TYPE != D_ENV_ARCH_TYPE_ARM64

        return reinterpret_cast<Type*>(static_cast<re_std::uintptr_t>(raw));
    }

    /**
     * @brief The stamp a packed word holds.
     *
     * @param[in] _packed  the word.
     * @return the stamp.
     */
    static
    stamp_type unpack_stamp(
        word_type _packed
    ) noexcept
    {
        return static_cast<stamp_type>(
            _packed >> 48);
    }

    std::atomic<word_type> m_packed;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_SYNC_ATOMIC_HPP
