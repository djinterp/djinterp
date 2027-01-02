/*******************************************************************************
* djinterp [sync]                                                 lock_guard.hpp
*
* Policy-aware RAII lock guards for the thread-safe framework.
*   These guards are the primary mechanism for acquiring and releasing locks
* in threadsafe code. They dispatch to the correct lock type based on the
* policy's type aliases, so implementations never name a concrete mutex or
* lock type directly:
*
*   DScopedReadLock<Policy>   acquires Policy::read_lock_type (shared where
*                             available, exclusive otherwise)
*   DScopedWriteLock<Policy>  acquires Policy::write_lock_type (always
*                             exclusive)
*   DScopedTryLock<Policy>    non-blocking; owns_lock() says whether it
*                             acquired
*   DScopedTimedLock<Policy>  as DScopedTryLock, trying until a timeout
*   DUpgradeLock<Policy>      trades a read lock for the write lock (C++17)
*
*   The header is empty below C++11. From C++11 every guard works with
* DNullLockPolicy, DExclusiveLockPolicy and DTimedLockPolicy; from C++14 with
* DSharedTimedLockPolicy too; from C++17 with DSharedLockPolicy, and
* DUpgradeLock is there.
*
* HOW TO USE
* ----------
*   Include it, or threadsafe.hpp. Take a lock for a scope with the guard that
* fits: DScopedReadLock, DScopedWriteLock, DScopedTryLock, DScopedTimedLock or
* DUpgradeLock; each dispatches on the container's lock policy.
*
* OPTIONS
* -------
*   The timeout a DScopedTimedLock waits for.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/sync/lock_guard.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SCOPED READ LOCK
    --------------------
2.  THE SCOPED WRITE LOCK
    ---------------------
3.  THE SCOPED TRY LOCK
    -------------------
4.  THE TIMED SCOPED LOCK
    ---------------------
5.  THE UPGRADE LOCK
    ----------------
*/

#ifndef DJINTERP_SYNC_LOCK_GUARD_HPP
#define DJINTERP_SYNC_LOCK_GUARD_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../djinterp.hpp"    // framework root
#include "./lock_policy.hpp"  // DSharedLockPolicy, DTimedLockPolicy and kin

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <chrono>  // std::chrono
    #include <mutex>   // std::defer_lock, std::unique_lock
#endif


NS_DJINTERP


//==============================================================================
// 1.  THE SCOPED READ LOCK
//==============================================================================

// acquires a read lock (shared when available) for the
// lifetime of the object. On policies without shared
// locking, this acquires an exclusive lock - the
// user code doesn't need to know the difference.

// DScopedReadLock
//   class: holds the policy's read lock, shared where the policy has one, for
// its lifetime.
template<typename Policy>
class DScopedReadLock
{
public:
    using lock_type =
        typename Policy::read_lock_type;
    using mutex_type =
        typename Policy::mutex_type;

    /**
     * @brief Takes the read lock on a mutex.
     *
     * @param[in,out] _mutex  the mutex; it must outlive the guard.
     */
    explicit
    DScopedReadLock(
        mutex_type& _mutex
    )
        : m_lock(_mutex)
    {}

    ~DScopedReadLock() = default;

    DScopedReadLock(
        const DScopedReadLock& _other
    ) D_DELETE;
    DScopedReadLock& operator=(
        const DScopedReadLock& _other
    ) D_DELETE;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DScopedReadLock(
        DScopedReadLock&& _other
    ) = default;
    DScopedReadLock& operator=(
        DScopedReadLock&& _other
    ) = default;
#endif

private:
    lock_type m_lock;
};


//==============================================================================
// 2.  THE SCOPED WRITE LOCK
//==============================================================================

// acquires an exclusive write lock for the lifetime of
// the object.

// DScopedWriteLock
//   class: holds the policy's write lock, always exclusive, for its lifetime.
template<typename Policy>
class DScopedWriteLock
{
public:
    using lock_type =
        typename Policy::write_lock_type;
    using mutex_type =
        typename Policy::mutex_type;

    /**
     * @brief Takes the write lock on a mutex.
     *
     * @param[in,out] _mutex  the mutex; it must outlive the guard.
     */
    explicit
    DScopedWriteLock(
        mutex_type& _mutex
    )
        : m_lock(_mutex)
    {}

    ~DScopedWriteLock() = default;

    DScopedWriteLock(
        const DScopedWriteLock& _other
    ) D_DELETE;
    DScopedWriteLock& operator=(
        const DScopedWriteLock& _other
    ) D_DELETE;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DScopedWriteLock(
        DScopedWriteLock&& _other
    ) = default;
    DScopedWriteLock& operator=(
        DScopedWriteLock&& _other
    ) = default;
#endif

private:
    lock_type m_lock;
};


//==============================================================================
// 3.  THE SCOPED TRY LOCK
//==============================================================================

// non-blocking exclusive lock attempt. The caller must
// check owns_lock() before accessing the protected
// resource.
//
// On DNullLockPolicy, try-lock always succeeds.

// DScopedTryLock
//   class: tries for the policy's mutex without blocking; owns_lock() says
// whether it got it.
template<typename Policy>
class DScopedTryLock
{
public:
    using mutex_type =
        typename Policy::mutex_type;

    /**
     * @brief Tries for a mutex without blocking.
     *
     * @param[in,out] _mutex  the mutex; it must outlive the guard.
     */
    explicit
    DScopedTryLock(
        mutex_type& _mutex
    )
        : m_mutex(_mutex),
          m_owned(false)
    {
        m_owned = m_mutex.try_lock();
    }

    /**
     * @brief Gives the mutex back, where the guard holds it.
     */
    ~DScopedTryLock()
    {
        if (m_owned)
        {
            m_mutex.unlock();
        }
    }

    DScopedTryLock(
        const DScopedTryLock& _other
    ) D_DELETE;
    DScopedTryLock& operator=(
        const DScopedTryLock& _other
    ) D_DELETE;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Takes over another guard's hold.
     *
     * @param[in,out] _other  the guard to move from; it holds nothing
     *                        afterwards.
     */
    DScopedTryLock(
        DScopedTryLock&& _other
    ) noexcept
        : m_mutex(_other.m_mutex),
          m_owned(_other.m_owned)
    {
        _other.m_owned = false;
    }
#endif

    /**
     * @brief Says whether the guard holds the mutex.
     *
     * @return true when it does.
     */
    bool owns_lock() const noexcept
    {
        return m_owned;
    }

    /**
     * @brief Gives the mutex back before the guard ends.
     *
     * @post owns_lock() is false.
     */
    void release()
    {
        if (m_owned)
        {
            m_mutex.unlock();
            m_owned = false;
        }

        return;
    }

private:
    mutex_type& m_mutex;
    bool        m_owned;
};


//==============================================================================
// 4.  THE TIMED SCOPED LOCK
//==============================================================================

// acquires an exclusive lock with a timeout. Only
// available on policies where is_timed == true.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DScopedTimedLock
//   class: tries for the policy's mutex until a timeout; owns_lock() says
// whether it got it.
template<typename Policy>
class DScopedTimedLock
{
public:
    using mutex_type =
        typename Policy::mutex_type;

    /**
     * @brief Tries for a mutex until a timeout.
     *
     * @tparam Rep     the duration's representation.
     * @tparam Period  the duration's period.
     * @param[in,out] _mutex    the mutex; it must outlive the guard.
     * @param[in]     _timeout  how long to try.
     */
    template<typename Rep,
             typename Period>
    DScopedTimedLock(
        mutex_type&                               _mutex,
        const std::chrono::duration<Rep, Period>& _timeout
    )
        : m_mutex(_mutex),
          m_owned(false)
    {
        m_owned = m_mutex.try_lock_for(_timeout);
    }

    /**
     * @brief Gives the mutex back, where the guard holds it.
     */
    ~DScopedTimedLock()
    {
        if (m_owned)
        {
            m_mutex.unlock();
        }
    }

    DScopedTimedLock(
        const DScopedTimedLock& _other
    ) = delete;
    DScopedTimedLock& operator=(
        const DScopedTimedLock& _other
    ) = delete;

    /**
     * @brief Takes over another guard's hold.
     *
     * @param[in,out] _other  the guard to move from; it holds nothing
     *                        afterwards.
     */
    DScopedTimedLock(
        DScopedTimedLock&& _other
    ) noexcept
        : m_mutex(_other.m_mutex),
          m_owned(_other.m_owned)
    {
        _other.m_owned = false;
    }

    /**
     * @brief Says whether the guard holds the mutex.
     *
     * @return true when it does.
     */
    bool owns_lock() const noexcept
    {
        return m_owned;
    }

    /**
     * @brief Gives the mutex back before the guard ends.
     *
     * @post owns_lock() is false.
     */
    void release()
    {
        if (m_owned)
        {
            m_mutex.unlock();
            m_owned = false;
        }

        return;
    }

private:
    mutex_type& m_mutex;
    bool        m_owned;
};

#endif  // C++11


//==============================================================================
// 5.  THE UPGRADE LOCK
//==============================================================================

// upgrades a read lock to a write lock. The read lock is
// released and a write lock is acquired. NOT atomic -
// there is a window where no lock is held. Callers must
// re-validate shared state after upgrading.
//
// Note: true atomic upgrade requires platform-specific
// support not available in the C++ standard. This
// implementation trades atomicity for portability.

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// DUpgradeLock
//   class: trades a read lock for the write lock, not atomically.
template<typename Policy>
class DUpgradeLock
{
public:
    using mutex_type = typename Policy::mutex_type;
    using read_lock  = typename Policy::read_lock_type;
    using write_lock = typename Policy::write_lock_type;

    /**
     * @brief Releases a read lock and takes the write lock.
     *
     * @warning NOT atomic: no lock is held in between, so re-validate shared
     *          state after.
     *
     * @param[in,out] _read   the read lock; released.
     * @param[in,out] _mutex  the mutex; it must outlive the guard.
     */
    explicit
    DUpgradeLock(
        read_lock&& _read,
        mutex_type& _mutex
    )
        : m_write_lock(_mutex,
                       std::defer_lock)
    {
        // release the read lock
        _read.unlock();

        // acquire exclusive write lock
        m_write_lock.lock();
    }

    ~DUpgradeLock() = default;

    DUpgradeLock(
        const DUpgradeLock& _other
    ) = delete;
    DUpgradeLock& operator=(
        const DUpgradeLock& _other
    ) = delete;
    DUpgradeLock(
        DUpgradeLock&& _other
    ) = default;

    /**
     * @brief Releases the write lock.
     *
     * The caller must take a read lock again separately.
     */
    void downgrade()
    {
        m_write_lock.unlock();

        return;
    }

    /**
     * @brief Says whether the guard holds the write lock.
     *
     * @return true when it does.
     */
    bool owns_lock() const noexcept
    {
        return m_write_lock.owns_lock();
    }

private:
    write_lock m_write_lock;
};

#endif  // C++17

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_SYNC_LOCK_GUARD_HPP
