/*******************************************************************************
* re_std [memory_resource]                        synchronized_pool_resource.hpp
*
* pools of blocks for more than one thread:
*   unsynchronized_pool_resource with a lock before it, so that any number of
* threads may ask it at a time. The resource behind the pools is asked under
* the same lock, and need have none.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::synchronized_pool_resource, part of
* re_std's <memory_resource>. std has it from C++17, and re_std at every level.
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
* path:      /include/re_std/cpp/memory_resource/synchronized_pool_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_SYNCHRONIZED_POOL_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_SYNCHRONIZED_POOL_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "./memory_resource.hpp"               // memory_resource
#include "./pool_options.hpp"                  // pool_options
#include "./resource_lock.hpp"                 // resource_lock
#include "./unsynchronized_pool_resource.hpp"  // the pools

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace pmr
{

// synchronized_pool_resource
//   class: that resource.
class synchronized_pool_resource
    : public memory_resource
{
public:
    // ---------------------------------------------------------------
    // construction
    // ---------------------------------------------------------------

    /**
     * @brief Makes pools that ask the default resource. They ask for nothing
     *        before they are asked.
     */
    synchronized_pool_resource()
        : m_lock(),
          m_pools()
    {}

    /**
     * @brief Makes pools that ask a resource.
     *
     * @param[in] _upstream  that resource, not null.
     */
    explicit
    synchronized_pool_resource(
        memory_resource* _upstream
    )
        : m_lock(),
          m_pools(_upstream)
    {}

    /**
     * @brief Makes pools with options, that ask the default resource.
     *
     * @param[in] _options  the options.
     */
    explicit
    synchronized_pool_resource(
        const pool_options& _options
    )
        : m_lock(),
          m_pools(_options)
    {}

    /**
     * @brief Makes pools with options, that ask a resource.
     *
     * @param[in] _options   the options.
     * @param[in] _upstream  that resource, not null.
     */
    synchronized_pool_resource(
        const pool_options& _options,
        memory_resource*    _upstream
    )
        : m_lock(),
          m_pools(_options,
                  _upstream)
    {}

    /**
     * @brief Gives back all that the pools have.
     */
    virtual
    ~synchronized_pool_resource()
    {}

    // ---------------------------------------------------------------
    // what it has
    // ---------------------------------------------------------------

    /**
     * @brief Gives back all that the pools have, whatever has not been given
     *        back to them.
     */
    void
    release()
    {
        const re_std::internal::resource_locked locked(m_lock);

        m_pools.release();

        return;
    }

    /**
     * @brief Finds the resource that the pools ask.
     *
     * @return a pointer to it.
     */
    memory_resource*
    upstream_resource() const
    {
        return m_pools.upstream_resource();
    }

    /**
     * @brief Finds the options, as they came to be.
     *
     * @return the options.
     */
    pool_options
    options() const
    {
        return m_pools.options();
    }

protected:
    /**
     * @brief Gives a block, once no other thread is there.
     *
     * @param[in] _bytes      how much.
     * @param[in] _alignment  the alignment.
     * @return the block; throws what the resource behind the pools throws.
     */
    virtual
    void*
    do_allocate(
        std::size_t _bytes,
        std::size_t _alignment
    ) RE_STD_OVERRIDE
    {
        const re_std::internal::resource_locked locked(m_lock);

        return m_pools.allocate(_bytes,
                                _alignment);
    }

    /**
     * @brief Takes a block back, once no other thread is there.
     *
     * @param[in] _memory     the block.
     * @param[in] _bytes      how much, as do_allocate was told.
     * @param[in] _alignment  the alignment, as do_allocate was told.
     */
    virtual
    void
    do_deallocate(
        void*       _memory,
        std::size_t _bytes,
        std::size_t _alignment
    ) RE_STD_OVERRIDE
    {
        const re_std::internal::resource_locked locked(m_lock);

        m_pools.deallocate(_memory,
                           _bytes,
                           _alignment);

        return;
    }

    /**
     * @brief Tests whether another resource is this one.
     *
     * @param[in] _other  the other resource.
     * @return whether.
     */
    virtual
    bool
    do_is_equal(
        const memory_resource& _other
    ) const RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        return (this == &_other);
    }

private:
    // there is one owner of the pools
    RE_STD_DELETED_FN(
        synchronized_pool_resource(const synchronized_pool_resource&))
    RE_STD_DELETED_FN(
        synchronized_pool_resource&
        operator=(const synchronized_pool_resource&))

    // m_lock, m_pools
    //   member: the lock, and what it is for.
    re_std::internal::resource_lock m_lock;
    unsynchronized_pool_resource    m_pools;
};

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_SYNCHRONIZED_POOL_RESOURCE_HPP
