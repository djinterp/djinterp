/*******************************************************************************
* djinterp [paradigm]                                              publisher.hpp
*
* The publish-subscribe paradigm's foundation.
*   A publish-subscribe system decouples the senders of messages (publishers)
* from their receivers (subscribers) by routing every message through an
* intermediary - the broker - keyed by a topic. Publishers emit a message on a
* topic without knowing whether, or by whom, it is consumed; subscribers
* register interest in a topic without knowing who, if anyone, produces for it.
* This is the key difference from the observer paradigm, where a subject holds
* its observers directly: here neither side references the other.
*   This module provides the common, type-agnostic substrate shared by every
* concrete publish-subscribe variant - synchronous buses, queued/asynchronous
* dispatchers, priority delivery, filtered or wildcard routing, retained-value
* channels, and so on. The shared machinery is factored into three reusable
* pieces:
*  1. subscription        RAII handle for a single registration.
*  2. DSubscriberRegistry topic -> subscribers storage + dispatch.
*  3. broker              CRTP base wiring subscribe/publish around
*                         the registry, with the delivery step left
*                         as a customization point for derived types.
*   A derived module customizes only how each message is delivered by
* overriding the public do_publish / do_deliver hooks; everything else - token
* generation, registration, revocation, bookkeeping, and the topic-lookup loop
* - is inherited. The included DBus<> is the batteries-included synchronous
* default and needs no overrides at all.
*   The topic type need only be copy-constructible and equality-comparable
* (operator==). The payload type need only be copyable. The handler type need
* only be invocable as void(topic, payload) and movable; it defaults to
* std::function but may be overridden with a raw function pointer or any
* custom functor for tighter control.
*   Edits during a publish: a handler may subscribe, unsubscribe, revoke and
* compact, on its own broker or another, while it runs. Each publish walks a
* copy of the topic's live subscribers taken when it began, so a
* subscription made meanwhile waits for the next publish, and one revoked
* before its turn is skipped, so a scoped subscription still guards an
* object destroyed during a publish. Each handler is shared between the
* registry and the copy, so it lives until it returns though it unsubscribes
* itself.
*   Contents:
*   - DPubSubStatus            delivery outcome codes
*   - DSubscriptionToken       opaque per-broker registration id
*   - subscription             RAII handle (lazy revoke)
*   - DScopedSubscription      single-handle RAII guard (move-only)
*   - DScopedSubscriptions     multi-handle RAII guard
*   - DPubsubMessage           topic + payload envelope
*   - DSubscriberRegistry      shared topic -> subscribers store
*   - broker                   CRTP base for all broker variants
*   - bus                      synchronous in-process broker
*   - pubsub_has_*, is_broker  conformance traits
*   - broker_type, publisher_handler_for C++20 concepts
*   - make_bus                 factory
*
* HOW TO USE
* ----------
*   Include it, and subscribe and publish through a bus:
*
*   // a string-keyed bus carrying integer payloads
*   DBus<std::string, int> b;
*
*   // subscribe; keep the returned handle alive to stay subscribed
*   subscription s = b.subscribe("temperature",
*       [](const std::string& _topic, const int& _value)
*       {
*           // react to the value
*       });
*
*   // publish to all current subscribers of the topic
*   b.publish("temperature", 21);
*
*   // revoke explicitly, or let the handle's destructor do it
*   s.unsubscribe();
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/paradigm/publisher/publisher.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.08
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUS CODES
    ------------
2.  SUBSCRIPTION TOKEN
    ------------------
3.  SUBSCRIPTION HANDLES
    --------------------
4.  MESSAGE ENVELOPE
    ----------------
5.  SUBSCRIBER REGISTRY
    -------------------
    1.  registration
    2.  dispatch
    3.  bookkeeping
6.  BROKER (CRTP BASE)
    ------------------
    1.  subscription surface
    2.  publication surface
    3.  customization points (default implementations)
    4.  bookkeeping
7.  BUS (DEFAULT CONCRETE BROKER)
    -----------------------------
8.  CONFORMANCE TRAITS
    ------------------
9.  C++20 CONCEPTS
    --------------
10. FACTORIES
    ---------
*/

#ifndef DJINTERP_PARADIGM_PUBLISHER_HPP
#define DJINTERP_PARADIGM_PUBLISHER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <algorithm>    // std::remove_if
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <memory>       // std::shared_ptr, std::make_shared
#include <type_traits>  // std::true_type, std::false_type
#include <utility>      // std::move, std::declval
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/type_utility.hpp"  // void_t
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // int32_t, uint64_t


NS_DJINTERP


//==============================================================================
// 1.  STATUS CODES
//==============================================================================

// DPubSubStatus
//   typedef: classifies the outcome of a publish operation.
typedef re_std::int32_t DPubSubStatus;

// DPubSubStatus*
//   constants: standard publish status codes.  Derived brokers may
// define additional codes at or above DPubSubStatusUserBase.
constexpr DPubSubStatus DPubSubStatusOk             =  0;
constexpr DPubSubStatus DPubSubStatusNoSubscribers  =  1;
constexpr DPubSubStatus DPubSubStatusTopicNotFound  =  2;
constexpr DPubSubStatus DPubSubStatusTokenNotFound  =  3;
constexpr DPubSubStatus DPubSubStatusRejected       =  4;
constexpr DPubSubStatus DPubSubStatusUserBase       = 64;


//==============================================================================
// 2.  SUBSCRIPTION TOKEN
//==============================================================================

// DSubscriptionToken
//   struct: an opaque, copyable identifier for a single registration.
// Tokens are unique within the broker that issued them.  The id 0 is
// reserved to mean "no subscription" (a default-constructed token).
struct DSubscriptionToken
{
    using id_type = re_std::uint64_t;

    id_type m_id;

    // DSubscriptionToken (default)
    /**
     * @brief Constructs a null token (id == 0).
     */
    DSubscriptionToken() D_NOEXCEPT
        : m_id(0)
    {}

    // DSubscriptionToken (id)
    /**
     * @brief Constructs a token wrapping an explicit id.
     *
     * @param[in] _id  the id; 0 means no registration.
     */
    explicit DSubscriptionToken(
        id_type _id
    ) D_NOEXCEPT
        : m_id(_id)
    {}

    // valid
    /**
     * @brief Whether this token refers to a real registration.
     *
     * @return `true` if this token refers to a real registration.
     */
    D_NODISCARD
    bool valid() const D_NOEXCEPT
    {
        return (m_id != 0);
    }

    // operator==
    /**
     * @brief Whether both tokens carry the same id.
     *
     * @param[in] _a  one token.
     * @param[in] _b  the other.
     * @return `true` if both tokens carry the same id.
     */
    friend
    bool operator==(
        const DSubscriptionToken& _a,
        const DSubscriptionToken& _b
    ) D_NOEXCEPT
    {
        return (_a.m_id == _b.m_id);
    }

    // operator!=
    /**
     * @brief Whether the tokens differ.
     *
     * @param[in] _a  one token.
     * @param[in] _b  the other.
     * @return `true` if the tokens differ.
     */
    friend
    bool operator!=(
        const DSubscriptionToken& _a,
        const DSubscriptionToken& _b
    ) D_NOEXCEPT
    {
        return !(_a == _b);
    }
};


//==============================================================================
// 3.  SUBSCRIPTION HANDLES
//==============================================================================
//
//   A subscription owns a shared "alive" flag that is also held by the
//   matching entry in the broker's registry.  Marking the flag false
//   deactivates the registration: the broker skips it on the next
//   publish and reclaims its storage on compact().  Because the flag is
//   shared (not a back-pointer to the broker), a subscription never
//   dangles - it remains safe to query and revoke whether the broker is
//   destroyed first or the handle is.
//
//   This is a lazy revoke: the registry entry is removed opportunistically
//   rather than immediately.  Callers that hold the broker and want eager
//   removal can instead call DBroker::unsubscribe(token).
//

// DSubscription
//   class: a movable, copyable handle to one registration.  Copies
// share the same underlying flag, so revoking through any copy
// deactivates the registration for all of them.
class DSubscription
{
public:
    using token_type = DSubscriptionToken;

    // DSubscription (default)
    /**
     * @brief Constructs an inactive handle bound to no registration.
     */
    DSubscription() D_NOEXCEPT
        : m_alive(),
          m_token()
    {}

    // DSubscription (flag + token)
    /**
     * @brief Constructs a handle from a shared flag and its token.
     *
     * @param[in] _alive  the registration's shared live flag.
     * @param[in] _token  the registration's token.
     *
     * Used by DBroker::subscribe; not normally called directly.
     */
    DSubscription(
        std::shared_ptr<bool> _alive,
        token_type            _token
    ) D_NOEXCEPT
        : m_alive(std::move(_alive)),
          m_token(_token)
    {}

    // active
    /**
     * @brief Whether the registration is still live.
     *
     * @return `true` if the registration is still live.
     */
    D_NODISCARD
    bool active() const D_NOEXCEPT
    {
        return ( (m_alive) &&
                 (*m_alive) );
    }

    // token
    /**
     * @brief The token identifying this registration.
     *
     * @return the token identifying this registration.
     */
    D_NODISCARD
    const token_type& token() const D_NOEXCEPT
    {
        return m_token;
    }

    // unsubscribe
    /**
     * @brief Deactivates the registration.
     *
     * The broker will skip it on the next publish and may reclaim its storage
     * on compact(). Safe to call more than once and safe after the broker is
     * destroyed.
     */
    void unsubscribe() D_NOEXCEPT
    {
        // flip the shared flag if we still hold one.
        if (m_alive)
        {
            *m_alive = false;
        }

        return;
    }

    // release
    /**
     * @brief Detaches this handle from the registration without deactivating
     *        it.
     *
     * The registration stays live, but this handle can no longer observe or
     * revoke it.
     */
    void release() D_NOEXCEPT
    {
        m_alive.reset();

        return;
    }

private:
    std::shared_ptr<bool> m_alive;
    token_type            m_token;
};

// DScopedSubscription
//   class: RAII guard that revokes its subscription on destruction.
// Move-only - moving transfers the obligation to revoke.
class DScopedSubscription
{
public:
    // DScopedSubscription (default)
    /**
     * @brief Constructs an empty guard.
     */
    DScopedSubscription() D_NOEXCEPT
        : m_sub()
    {}

    // DScopedSubscription (adopt)
    /**
     * @brief Adopts a subscription, taking responsibility for revoking it.
     *
     * @param[in] _sub  the subscription.
     *
     * Implicit by design, so a subscription can be assigned directly to a
     * scoped guard.
     */
    DScopedSubscription(
        DSubscription _sub
    ) D_NOEXCEPT
        : m_sub(std::move(_sub))
    {}

    // ~DScopedSubscription
    /**
     * @brief Revokes the held subscription.
     */
    ~DScopedSubscription()
    {
        m_sub.unsubscribe();
    }

    // DScopedSubscription (move)
    /**
     * @brief Transfers the revoke obligation from another guard.
     *
     * @param[in] _other  the guard to move from; left guarding nothing.
     */
    DScopedSubscription(
        DScopedSubscription&& _other
    ) D_NOEXCEPT
        : m_sub(std::move(_other.m_sub))
    {
        // the moved-from guard must no longer revoke anything.
        _other.m_sub.release();
    }

    // operator= (move)
    /**
     * @brief Revokes any current subscription, then adopts _other's.
     *
     * @param[in] _other  the guard to move from; left guarding nothing.
     * @return `*this`.
     */
    DScopedSubscription&
    operator=(
        DScopedSubscription&& _other
    ) D_NOEXCEPT
    {
        // guard against self-move.
        if (this != &_other)
        {
            m_sub.unsubscribe();
            m_sub = std::move(_other.m_sub);
            _other.m_sub.release();
        }

        return *this;
    }

    // no copying - a registration may be revoked by exactly one guard.
    DScopedSubscription(
        const DScopedSubscription&
    ) = delete;
    DScopedSubscription& operator=(
        const DScopedSubscription&
    ) = delete;

    // active
    /**
     * @brief Whether the held subscription is still live.
     *
     * @return `true` if the held subscription is still live.
     */
    D_NODISCARD
    bool active() const D_NOEXCEPT
    {
        return m_sub.active();
    }

    // unsubscribe
    /**
     * @brief Revokes the held subscription early.
     */
    void unsubscribe() D_NOEXCEPT
    {
        m_sub.unsubscribe();

        return;
    }

    // release
    /**
     * @brief Surrenders the revoke obligation and returns the underlying
     *        subscription.
     *
     * @return the subscription, still live.
     *
     * The registration stays live; this guard will no longer revoke it on
     * destruction.
     */
    D_NODISCARD
    DSubscription release() D_NOEXCEPT
    {
        DSubscription out = std::move(m_sub);
        m_sub.release();

        return out;
    }

private:
    DSubscription m_sub;
};

// DScopedSubscriptions
//   class: holds any number of subscriptions and revokes them all on
// destruction.  Useful when one owner manages many registrations.
class DScopedSubscriptions
{
public:
    using size_type = std::size_t;

    // DScopedSubscriptions (default)
    /**
     * @brief Constructs an empty collection.
     */
    DScopedSubscriptions()
        : m_subs()
    {}

    // ~DScopedSubscriptions
    /**
     * @brief Revokes every held subscription.
     */
    ~DScopedSubscriptions()
    {
        unsubscribe_all();
    }

    // add
    /**
     * @brief Adds a subscription to the collection.
     *
     * @param[in] _sub  the subscription.
     */
    void add(
        DSubscription _sub
    )
    {
        m_subs.push_back(std::move(_sub));

        return;
    }

    // operator+=
    /**
     * @brief Shorthand for add().
     *
     * @param[in] _sub  the subscription.
     * @return `*this`.
     */
    DScopedSubscriptions& operator+=(
        DSubscription _sub
    )
    {
        m_subs.push_back(std::move(_sub));

        return *this;
    }

    // unsubscribe_all
    /**
     * @brief Revokes every held subscription and empties the collection.
     */
    void unsubscribe_all() D_NOEXCEPT
    {
        // revoke each registration in turn.
        for (DSubscription& s : m_subs)
        {
            s.unsubscribe();
        }

        m_subs.clear();

        return;
    }

    // size
    /**
     * @brief The number of held subscriptions.
     *
     * @return the number of held subscriptions.
     */
    D_NODISCARD
    size_type size() const D_NOEXCEPT
    {
        return m_subs.size();
    }

    // empty
    /**
     * @brief Whether the collection holds no subscriptions.
     *
     * @return `true` if the collection holds no subscriptions.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return m_subs.empty();
    }

private:
    std::vector<DSubscription> m_subs;
};


//==============================================================================
// 4.  MESSAGE ENVELOPE
//==============================================================================

// DPubsubMessage
//   struct: a self-describing message pairing a topic with its payload.
// Convenient for queued or asynchronous brokers that need to store
// messages between publication and delivery.
template<typename Topic,
         typename Payload>
struct DPubsubMessage
{
    using topic_type   = Topic;
    using payload_type = Payload;

    Topic    m_topic;
    Payload m_payload;

    // DPubsubMessage (default)
    /**
     * @brief Constructs a value-initialized message.
     */
    DPubsubMessage()
        : m_topic  (),
          m_payload()
    {}

    // DPubsubMessage (copy fields)
    /**
     * @brief Constructs a message from a topic and payload.
     *
     * @param[in] _topic    the topic.
     * @param[in] _payload  the payload.
     */
    DPubsubMessage(
        const Topic&   _topic,
        const Payload& _payload
    )
        : m_topic  (_topic),
          m_payload(_payload)
    {}

    // DPubsubMessage (move fields)
    /**
     * @brief Constructs a message by moving a topic and payload.
     *
     * @param[in] _topic    the topic, moved from.
     * @param[in] _payload  the payload, moved from.
     */
    DPubsubMessage(
        Topic&&   _topic,
        Payload&& _payload
    )
        : m_topic  (std::move(_topic)),
          m_payload(std::move(_payload))
    {}
};


//==============================================================================
// 5.  SUBSCRIBER REGISTRY
//==============================================================================

// DSubscriberRegistry
//   class: the shared storage core of every broker.  Maps each topic to
// an ordered list of (token, handler, alive-flag) entries and provides
// registration, revocation, bookkeeping, and a generic dispatch loop.
// dispatch walks a copy of a topic's live entries, each handler shared
// with it: a handler may edit the registry while it runs.
//
//   Topics are stored in insertion order and matched with operator==,
// so the topic type need only be copy-constructible and equality-
// comparable; no ordering or hashing is required.  The registry is
// payload-agnostic: it knows how to find subscribers for a topic and
// hand each live handler to a caller-supplied function, but it has no
// notion of how delivery is performed.  That keeps it reusable across
// every delivery policy a derived broker might implement.
template<typename Topic,
         typename Handler>
class DSubscriberRegistry
{
public:
    using topic_type   = Topic;
    using handler_type = Handler;
    using token_type   = DSubscriptionToken;
    using size_type    = std::size_t;

private:
    // entry
    //   struct: a single subscriber registration within one topic.
    struct entry
    {
        token_type                    m_token;
        std::shared_ptr<handler_type> m_handler;
        std::shared_ptr<bool>         m_alive;

        // entry
        /**
         * @brief Constructs a registration: its token, handler and live flag.
         *
         * @param[in] _token    the registration's token.
         * @param[in] _handler  the handler.
         * @param[in] _alive    the registration's shared live flag.
         */
        entry(
            const token_type&     _token,
            handler_type          _handler,
            std::shared_ptr<bool> _alive
        )
            : m_token  (_token),
              m_handler(std::make_shared<handler_type>(std::move(_handler))),
              m_alive  (std::move(_alive))
        {}
    };

    // bucket
    //   struct: all subscribers registered against one topic value.
    struct bucket
    {
        topic_type         m_topic;
        std::vector<entry> m_entries;

        // bucket
        /**
         * @brief Constructs the empty bucket of a topic.
         *
         * @param[in] _topic  the topic.
         */
        explicit bucket(
            const topic_type& _topic
        )
            : m_topic  (_topic),
              m_entries()
        {}
    };

public:
    // DSubscriberRegistry (default)
    /**
     * @brief Constructs an empty registry.
     */
    DSubscriberRegistry()
        : m_buckets()
    {}

    // 5.1    registration
    //--------------------------------------------------------------------------
    // add
    /**
     * @brief Registers a handler under _topic, identified by _token and
     *        governed by the shared flag _alive.
     *
     * @param[in] _topic    the topic.
     * @param[in] _token    the registration's token.
     * @param[in] _handler  the handler.
     * @param[in] _alive    the registration's shared live flag.
     *
     * A new topic bucket is created on first use.
     */
    void add(
        const topic_type&     _topic,
        const token_type&     _token,
        handler_type          _handler,
        std::shared_ptr<bool> _alive
    )
    {
        bucket* b = m_find_bucket(_topic);

        // create the bucket the first time a topic is seen.
        if (!b)
        {
            m_buckets.emplace_back(_topic);
            b = &m_buckets.back();
        }

        b->m_entries.emplace_back(_token,
                                  std::move(_handler),
                                  std::move(_alive));

        return;
    }

    // remove
    /**
     * @brief Eagerly removes the registration identified by _token, marking its
     *        flag inactive first so any outstanding handle observes the change.
     *
     * @param[in] _token  the registration's token.
     * @return `true` if a matching registration was found.
     */
    bool remove(
        const token_type& _token
    )
    {
        // scan every bucket for the matching token.
        for (size_type b = 0; b < m_buckets.size(); ++b)
        {
            std::vector<entry>& es = m_buckets[b].m_entries;

            for (auto it = es.begin(); it != es.end(); ++it)
            {
                if (it->m_token == _token)
                {
                    // deactivate, then erase the entry.
                    if (it->m_alive)
                    {
                        *it->m_alive = false;
                    }

                    es.erase(it);

                    // drop the bucket once its last entry is gone.
                    if (es.empty())
                    {
                        m_buckets.erase(m_buckets.begin() + b);
                    }

                    return true;
                }
            }
        }

        return false;
    }

    // remove_topic
    /**
     * @brief Eagerly removes every registration for _topic, deactivating each
     *        flag.
     *
     * @param[in] _topic  the topic.
     * @return the number of registrations removed.
     */
    size_type remove_topic(
        const topic_type& _topic
    )
    {
        size_type removed = 0;

        // find and drop the whole bucket for this topic.
        for (size_type b = 0; b < m_buckets.size(); ++b)
        {
            if (m_buckets[b].m_topic == _topic)
            {
                std::vector<entry>& es = m_buckets[b].m_entries;

                // deactivate each flag before discarding the bucket.
                for (entry& e : es)
                {
                    if (e.m_alive)
                    {
                        *e.m_alive = false;
                    }
                }

                removed = es.size();
                m_buckets.erase(m_buckets.begin() + b);

                return removed;
            }
        }

        return removed;
    }

    // clear
    /**
     * @brief Removes every registration in the registry, deactivating all flags
     *        so outstanding handles observe the change.
     */
    void clear()
    {
        // deactivate every flag, across every topic.
        for (bucket& b : m_buckets)
        {
            for (entry& e : b.m_entries)
            {
                if (e.m_alive)
                {
                    *e.m_alive = false;
                }
            }
        }

        m_buckets.clear();

        return;
    }

    // compact
    /**
     * @brief Reclaims storage for deactivated (lazily revoked) registrations
     *        and drops any topic left with no live subscribers.
     *
     * @return the number of dead registrations reclaimed.
     */
    size_type compact()
    {
        size_type reclaimed = 0;

        // walk buckets back-to-front so erasures don't shift the cursor.
        for (size_type i = m_buckets.size(); i-- > 0; )
        {
            std::vector<entry>& es = m_buckets[i].m_entries;

            const size_type before = es.size();

            // erase entries whose flag is dead.
            es.erase(
                std::remove_if(
                    es.begin(),
                    es.end(),
                    [](const entry& _e)
                    {
                        return !(_e.m_alive && *_e.m_alive);
                    }),
                es.end());

            reclaimed += (before - es.size());

            // drop the bucket if it is now empty.
            if (es.empty())
            {
                m_buckets.erase(m_buckets.begin() + i);
            }
        }

        return reclaimed;
    }

    // 5.2    dispatch
    //--------------------------------------------------------------------------
    // dispatch
    /**
     * @brief Invokes _fn(handler) for each live subscriber of _topic, in
     *        registration order, skipping deactivated entries.
     *
     * @param[in] _topic  the topic.
     * @param[in] _fn     called with each live handler, in registration order.
     * @return the number of handlers visited.
     *
     * The registry performs no delivery itself - the supplied function decides
     * what "deliver" means. It walks a copy of the topic's live entries taken
     * when it began: a subscription made while it runs waits for the next
     * dispatch, one revoked before its turn is skipped, and each handler
     * lives while it runs, shared with the copy.
     */
    template<typename Fn>
    size_type dispatch(
        const topic_type& _topic,
        Fn                _fn
    )
    {
        bucket* b = m_find_bucket(_topic);

        // an unknown topic has no subscribers.
        if (!b)
        {
            return 0;
        }

        std::vector<entry> word;
        size_type          delivered = 0;

        // the live entries, copied: edits reach the next dispatch, and the
        // bucket may move or go while a handler runs
        word.reserve(b->m_entries.size());

        for (const entry& e : b->m_entries)
        {
            if ( (e.m_alive) &&
                 (*e.m_alive) )
            {
                word.push_back(e);
            }
        }

        // visit each in order; one revoked before its turn is skipped
        for (const entry& e : word)
        {
            if (*e.m_alive)
            {
                _fn(*e.m_handler);
                ++delivered;
            }
        }

        return delivered;
    }

    // 5.3    bookkeeping
    //--------------------------------------------------------------------------
    // subscriber_count
    /**
     * @brief The number of live subscribers across all topics.
     *
     * @return the number of live subscribers across all topics.
     */
    D_NODISCARD
    size_type subscriber_count() const D_NOEXCEPT
    {
        size_type n = 0;

        // tally live entries in every bucket.
        for (const bucket& b : m_buckets)
        {
            for (const entry& e : b.m_entries)
            {
                if ( (e.m_alive) &&
                     (*e.m_alive) )
                {
                    ++n;
                }
            }
        }

        return n;
    }

    // subscriber_count (topic)
    /**
     * @brief The number of live subscribers for _topic.
     *
     * @param[in] _topic  the topic.
     * @return the number of live subscribers for _topic.
     */
    D_NODISCARD
    size_type subscriber_count(
        const topic_type& _topic
    ) const
    {
        const bucket* b = m_find_bucket(_topic);

        // an unknown topic has no subscribers.
        if (!b)
        {
            return 0;
        }

        size_type n = 0;

        // tally live entries in the topic's bucket.
        for (const entry& e : b->m_entries)
        {
            if ( (e.m_alive) &&
                 (*e.m_alive) )
            {
                ++n;
            }
        }

        return n;
    }

    // has_subscribers
    /**
     * @brief Whether _topic has at least one live subscriber.
     *
     * @param[in] _topic  the topic.
     * @return `true` if _topic has at least one live subscriber.
     */
    D_NODISCARD
    bool has_subscribers(
        const topic_type& _topic
    ) const
    {
        return (subscriber_count(_topic) > 0);
    }

    // topic_count
    /**
     * @brief The number of distinct topics that currently have at least one
     *        live subscriber.
     *
     * @return the number of distinct topics that currently have at least one
     *         live subscriber.
     */
    D_NODISCARD
    size_type topic_count() const D_NOEXCEPT
    {
        size_type n = 0;

        // count buckets holding any live entry.
        for (const bucket& b : m_buckets)
        {
            for (const entry& e : b.m_entries)
            {
                if ( (e.m_alive) &&
                     (*e.m_alive) )
                {
                    ++n;

                    break;
                }
            }
        }

        return n;
    }

    // empty
    /**
     * @brief Whether the registry holds no live subscribers.
     *
     * @return `true` if the registry holds no live subscribers.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (subscriber_count() == 0);
    }

    // reserve_topics
    /**
     * @brief Pre-allocates storage for _count distinct topics.
     *
     * @param[in] _count  how many topics to make room for.
     */
    void reserve_topics(
        size_type _count
    )
    {
        m_buckets.reserve(_count);

        return;
    }

private:
    // find_bucket
    /**
     * @brief The bucket for _topic, or nullptr if none exists.
     *
     * @param[in] _topic  the topic.
     * @return the bucket for _topic, or nullptr if none exists.
     */
    D_NODISCARD
    bucket* m_find_bucket(
        const topic_type& _topic
    )
    {
        // linear search by topic equality.
        for (bucket& b : m_buckets)
        {
            if (b.m_topic == _topic)
            {
                return &b;
            }
        }

        return nullptr;
    }

    // find_bucket (const)
    /**
     * @brief The bucket for _topic.
     *
     * @param[in] _topic  the topic.
     * @return a pointer to it, or `nullptr` if none exists.
     */
    D_NODISCARD
    const bucket* m_find_bucket(
        const topic_type& _topic
    ) const
    {
        // linear search by topic equality.
        for (const bucket& b : m_buckets)
        {
            if (b.m_topic == _topic)
            {
                return &b;
            }
        }

        return nullptr;
    }

    std::vector<bucket> m_buckets;
};


//==============================================================================
// 6.  BROKER (CRTP BASE)
//==============================================================================

// DBroker
//   class: generic CRTP base for every publish-subscribe broker.  Owns
// the subscriber registry and implements the full subscribe / publish /
// unsubscribe surface, leaving only the delivery policy to the derived type.
//
//   The type triad (Topic, Payload, Handler) is supplied as template
// parameters; the derived class inherits the resulting typedefs rather
// than redeclaring them.  The handler defaults to a std::function
// invocable as void(topic, payload) but may be any invocable type.
//
//   CUSTOMIZATION POINTS:
//   A derived broker changes behaviour by hiding one of the public do_*
// hooks below.  They are public, not protected, so that this base can
// dispatch to a derived override through the CRTP cast; calling them
// directly is not intended.
//
//     - should_publish(topic, payload) -> bool
//         cheap veto consulted before any delivery.  Default: true.
//     - do_deliver(handler, topic, payload) -> void
//         delivers one message to one handler.  Default: invoke the
//         handler synchronously.  Override for queuing, error
//         isolation, transformation, and the like.
//     - do_publish(topic, payload) -> DPubSubStatus
//         routes one message to its subscribers.  Default: consult
//         should_publish, then dispatch every live subscriber through
//         do_deliver.  Override to change routing wholesale (priority
//         ordering, wildcard matching, retained replay, and so on).
//
//   A derived type that overrides nothing - as DBus<> does - is a
// synchronous, immediate, single-threaded broker.
//
//   EDITS DURING A PUBLISH: the default routing dispatches over the
// registry's copy of the topic's live subscribers, so a handler may
// subscribe, unsubscribe and revoke while it runs: a subscription made
// meanwhile waits for the next publish, and one revoked before its turn
// is skipped.  A derived do_publish that walks the registry itself keeps
// that rule by going through dispatch.
template<typename Derived,
         typename Topic,
         typename Payload,
         typename Handler = std::function<void(const Topic&, const Payload&)>>
class DBroker
{
public:
    using derived_type      = Derived;
    using topic_type        = Topic;
    using payload_type      = Payload;
    using handler_type      = Handler;
    using token_type        = DSubscriptionToken;
    using subscription_type = DSubscription;
    using message_type      = DPubsubMessage<Topic, Payload>;
    using registry_type     = DSubscriberRegistry<Topic, Handler>;
    using status_type       = DPubSubStatus;
    using size_type         = std::size_t;

    // 6.1    subscription surface
    //--------------------------------------------------------------------------
    // subscribe
    /**
     * @brief Registers _handler against _topic and returns a subscription
     *        handle.
     *
     * @param[in] _topic    the topic.
     * @param[in] _handler  the handler.
     * @return the subscription handle.
     *
     * The registration stays live until the handle (or any copy of it) revokes
     * it, or until unsubscribe / unsubscribe_topic / unsubscribe_all is called
     * on the broker.
     */
    D_NODISCARD
    DSubscription
    subscribe(
        const topic_type& _topic,
        handler_type      _handler
    )
    {
        // issue a fresh token and a shared liveness flag.
        token_type            tok(m_next_id++);
        std::shared_ptr<bool> alive = std::make_shared<bool>(true);

        m_registry.add(_topic,
                       tok,
                       std::move(_handler),
                       alive);

        return DSubscription(std::move(alive),
                             tok);
    }

    // unsubscribe
    /**
     * @brief Eagerly revokes the registration identified by _token, removing it
     *        from the registry.
     *
     * @param[in] _token  the registration's token.
     * @return `true` if the registration was found.
     */
    bool
    unsubscribe(
        const token_type& _token
    )
    {
        return m_registry.remove(_token);
    }

    // unsubscribe_topic
    /**
     * @brief Eagerly revokes every registration for _topic.
     *
     * @param[in] _topic  the topic.
     * @return the number of registrations removed.
     */
    size_type
    unsubscribe_topic(
        const topic_type& _topic
    )
    {
        return m_registry.remove_topic(_topic);
    }

    // unsubscribe_all
    /**
     * @brief Eagerly revokes every registration across all topics.
     */
    void
    unsubscribe_all()
    {
        m_registry.clear();

        return;
    }

    // 6.2    publication surface
    //--------------------------------------------------------------------------
    // publish
    /**
     * @brief Routes _payload to every live subscriber of _topic and returns the
     *        delivery status, delegating to the derived do_publish.
     *
     * @param[in] _topic    the topic.
     * @param[in] _payload  the payload.
     * @return the delivery status.
     */
    status_type
    publish(
        const topic_type&   _topic,
        const payload_type& _payload
    )
    {
        return m_self().do_publish(_topic,
                                   _payload);
    }

    // publish (message)
    /**
     * @brief Routes a self-describing message to its topic's subscribers.
     *
     * @param[in] _message  the message, its topic and payload.
     * @return the delivery status.
     */
    status_type
    publish(
        const message_type& _message
    )
    {
        return m_self().do_publish(_message.m_topic,
                                   _message.m_payload);
    }

    // operator()
    /**
     * @brief Routes _payload to every live subscriber of _topic; publish()'s
     *        alias.
     *
     * @param[in] _topic    the topic.
     * @param[in] _payload  the payload.
     * @return the delivery status.
     */
    status_type
    operator()(
        const topic_type&   _topic,
        const payload_type& _payload
    )
    {
        return m_self().do_publish(_topic,
                                   _payload);
    }

    // 6.3    customization points (default implementations)
    //--------------------------------------------------------------------------
    // should_publish
    /**
     * @brief Cheap veto consulted at the top of the default do_publish.
     *
     * @return `true` to allow delivery.
     *
     * Override to gate publication on topic, payload, or broker state.
     */
    D_NODISCARD
    bool
    should_publish(
        const topic_type&   /*_topic*/,
        const payload_type& /*_payload*/
    )
    {
        return true;
    }

    // do_deliver
    /**
     * @brief Delivers one message to one handler.
     *
     * @param[in,out] _handler  the handler.
     * @param[in]     _topic    the topic.
     * @param[in]     _payload  the payload.
     *
     * The default invokes the handler synchronously. Override to queue, isolate
     * exceptions, transform, or otherwise reshape per-handler delivery.
     */
    void
    do_deliver(
        handler_type&       _handler,
        const topic_type&   _topic,
        const payload_type& _payload
    )
    {
        _handler(_topic,
                 _payload);

        return;
    }

    // do_publish
    /**
     * @brief Routes one message to the subscribers of _topic.
     *
     * @param[in] _topic    the topic.
     * @param[in] _payload  the payload.
     * @return `DPubSubStatusRejected` when should_publish() vetoes it;
     *         otherwise whether anyone received the message.
     *
     * The default consults should_publish, then dispatches every live
     * subscriber through do_deliver, reporting whether anyone received the
     * message; the subscribers are those live when it began. Override to
     * change routing wholesale.
     */
    status_type
    do_publish(
        const topic_type&   _topic,
        const payload_type& _payload
    )
    {
        // honour the veto hook before touching the registry.
        if (!m_self().should_publish(_topic,
                                     _payload))
        {
            return DPubSubStatusRejected;
        }

        // hand each live subscriber to the (possibly overridden) deliverer.
        const size_type delivered =
            m_registry.dispatch(_topic,
                                [&](handler_type& _h)
                                {
                                    m_self().do_deliver(_h,
                                                        _topic,
                                                        _payload);
                                });

        return (delivered > 0)
               ? DPubSubStatusOk
               : DPubSubStatusNoSubscribers;
    }

    // 6.4    bookkeeping
    //--------------------------------------------------------------------------
    // subscriber_count
    /**
     * @brief The number of live subscribers across all topics.
     *
     * @return the number of live subscribers across all topics.
     */
    D_NODISCARD
    size_type
    subscriber_count() const D_NOEXCEPT
    {
        return m_registry.subscriber_count();
    }

    // subscriber_count (topic)
    /**
     * @brief The number of live subscribers for _topic.
     *
     * @param[in] _topic  the topic.
     * @return the number of live subscribers for _topic.
     */
    D_NODISCARD
    size_type
    subscriber_count(
        const topic_type& _topic
    ) const
    {
        return m_registry.subscriber_count(_topic);
    }

    // has_subscribers
    /**
     * @brief Whether _topic has at least one live subscriber.
     *
     * @param[in] _topic  the topic.
     * @return `true` if _topic has at least one live subscriber.
     */
    D_NODISCARD
    bool
    has_subscribers(
        const topic_type& _topic
    ) const
    {
        return m_registry.has_subscribers(_topic);
    }

    // topic_count
    /**
     * @brief The number of distinct topics with live subscribers.
     *
     * @return the number of distinct topics with live subscribers.
     */
    D_NODISCARD
    size_type
    topic_count() const D_NOEXCEPT
    {
        return m_registry.topic_count();
    }

    // empty
    /**
     * @brief Whether the broker has no live subscribers.
     *
     * @return `true` if the broker has no live subscribers.
     */
    D_NODISCARD
    bool
    empty() const D_NOEXCEPT
    {
        return m_registry.empty();
    }

    // compact
    /**
     * @brief Reclaims storage for lazily revoked registrations.
     *
     * @return the number of dead registrations reclaimed.
     */
    size_type
    compact()
    {
        return m_registry.compact();
    }

    // reserve_topics
    /**
     * @brief Pre-allocates storage for _count distinct topics.
     *
     * @param[in] _count  how many topics to make room for.
     */
    void
    reserve_topics(
        size_type _count
    )
    {
        m_registry.reserve_topics(_count);

        return;
    }

protected:
    // DBroker (default)
    /**
     * @brief Constructs an empty broker.
     *
     * Protected so that broker cannot be instantiated directly; only derived
     * types may construct it.
     */
    DBroker()
        : m_registry(),
          m_next_id (1)
    {}

    // ~broker
    //   protected, non-virtual: brokers are used through their concrete
    // (derived) type, not through broker* base pointers.
    ~DBroker() = default;

    // registry
    /**
     * @brief The broker's registry, for derived overrides that need it
     *        directly.
     *
     * @return a reference to it.
     */
    D_NODISCARD
    registry_type&
    registry() D_NOEXCEPT
    {
        return m_registry;
    }

    // registry (const)
    /**
     * @brief The broker's registry.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const registry_type&
    registry() const D_NOEXCEPT
    {
        return m_registry;
    }

private:
    // self
    /**
     * @brief This object viewed as the derived type: the CRTP cast.
     *
     * @return a reference to it.
     */
    D_NODISCARD
    derived_type&
    m_self() D_NOEXCEPT
    {
        return *static_cast<derived_type*>(this);
    }

    // self (const)
    /**
     * @brief This object viewed as the derived type.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const derived_type&
    m_self() const D_NOEXCEPT
    {
        return *static_cast<const derived_type*>(this);
    }

    registry_type       m_registry;
    token_type::id_type m_next_id;
};


//==============================================================================
// 7.  BUS (DEFAULT CONCRETE BROKER)
//==============================================================================

// DBus
//   class: the batteries-included broker.  Synchronous, immediate,
// single-threaded, in-process delivery with unlimited subscribers per
// topic.  Inherits every customization point's default, so it needs no
// overrides of its own; it exists to give callers an immediately usable
// publish-subscribe object and to serve as the canonical example of a
// concrete broker.
template<typename Topic,
         typename Payload,
         typename Handler = std::function<void(const Topic&, const Payload&)>>
class DBus
    : public DBroker<DBus<Topic, Payload, Handler>,
                    Topic,
                    Payload,
                    Handler>
{
public:
    using base_type = DBroker<DBus<Topic, Payload, Handler>,
                             Topic,
                             Payload,
                             Handler>;

    using topic_type        = typename base_type::topic_type;
    using payload_type      = typename base_type::payload_type;
    using handler_type      = typename base_type::handler_type;
    using token_type        = typename base_type::token_type;
    using subscription_type = typename base_type::subscription_type;
    using message_type      = typename base_type::message_type;
    using status_type       = typename base_type::status_type;
    using size_type         = typename base_type::size_type;

    // DBus (default)
    /**
     * @brief Constructs an empty synchronous bus.
     */
    DBus()
        : base_type()
    {}
};


//==============================================================================
// 8.  CONFORMANCE TRAITS
//==============================================================================
//
//   These traits live in djinterp:: (top-level), matching the flat-
//   namespace convention used throughout the paradigm headers, and are
//   defined here so generic code can discover broker capabilities at
//   compile time without coupling to a concrete broker type.
//

// pubsub_has_subscribe
//   trait: detects a callable `subscribe(topic_type, handler_type)`.
// Primary template is std::false_type; the specialization succeeds when
// the expression is well-formed.
template<typename Type,
         typename = void>
struct pubsub_has_subscribe : std::false_type
{};

template<typename Type>
struct pubsub_has_subscribe<Type, void_t<
    decltype(
        std::declval<Type&>().subscribe(
            std::declval<const typename Type::topic_type&>(),
            std::declval<typename Type::handler_type>()))
    >> : std::true_type
{};

// pubsub_has_publish
//   trait: detects a callable `publish(topic_type, payload_type)`.
template<typename Type,
         typename = void>
struct pubsub_has_publish : std::false_type
{};

template<typename Type>
struct pubsub_has_publish<Type, void_t<
    decltype(
        std::declval<Type&>().publish(
            std::declval<const typename Type::topic_type&>(),
            std::declval<const typename Type::payload_type&>()))
    >> : std::true_type
{};

// pubsub_has_unsubscribe
//   trait: detects a callable `unsubscribe(token_type)`.
template<typename Type,
         typename = void>
struct pubsub_has_unsubscribe : std::false_type
{};

template<typename Type>
struct pubsub_has_unsubscribe<Type, void_t<
    decltype(
        std::declval<Type&>().unsubscribe(
            std::declval<const typename Type::token_type&>()))
    >> : std::true_type
{};

// is_broker
//   trait: composite - true iff Type satisfies the broker protocol
// (subscribe, publish, and unsubscribe).
template<typename Type>
struct is_broker
{
    static constexpr bool value =
        ( pubsub_has_subscribe  <Type>::value  &&
          pubsub_has_publish    <Type>::value  &&
          pubsub_has_unsubscribe<Type>::value );
};

// is_broker_v
//   value: convenience alias for is_broker<Type>::value.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
constexpr bool is_broker_v = is_broker<Type>::value;
#endif

// is_subscription
//   trait: detects the subscription-handle protocol (active + token).
template<typename Type,
         typename = void>
struct is_subscription : std::false_type
{};

template<typename Type>
struct is_subscription<Type, void_t<
    decltype(static_cast<bool>(std::declval<const Type&>().active())),
    decltype(std::declval<Type&>().unsubscribe())
    >> : std::true_type
{};

// is_subscription_v
//   value: convenience alias for is_subscription<Type>::value.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
constexpr bool is_subscription_v = is_subscription<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES


//==============================================================================
// 9.  C++20 CONCEPTS
//==============================================================================

#if ( defined(D_ENV_CPP_FEATURE_LANG_CONCEPTS) &&                             \
      (D_ENV_CPP_FEATURE_LANG_CONCEPTS == 1) )

// broker_type
//   concept: constrains types that satisfy the broker protocol - the
// subscribe, publish, and unsubscribe member functions.
template<typename Type>
concept broker_type = is_broker<Type>::value;

// publisher_handler_for
//   concept: constrains callables usable as a subscriber for the given
// topic and payload types, i.e. invocable as void(topic, payload). Named
// for its family, as mediator's mediator_handler_for is: event's
// djinterp::handler_for (event/event_handler.hpp) is a different concept,
// and a unit that included both stopped compiling at C++20.
template<typename Handler,
         typename Topic,
         typename Payload>
concept publisher_handler_for = requires(Handler       _h,
                                         const Topic&   _t,
                                         const Payload& _p)
{
    _h(_t,
       _p);
};

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 10.  FACTORIES
//==============================================================================

// make_bus
/**
 * @brief Creates a default synchronous bus for the given topic and payload
 *        types.
 *
 * @return the bus.
 */
template<typename Topic,
         typename Payload,
         typename Handler = std::function<void(const Topic&, const Payload&)>>
D_NODISCARD
DBus<Topic, Payload, Handler>
make_bus()
{
    return DBus<Topic, Payload, Handler>();
}

// make_message
/**
 * @brief Creates a message envelope from a topic and payload.
 *
 * @param[in] _topic    the topic.
 * @param[in] _payload  the payload.
 * @return the message.
 */
template<typename Topic,
         typename Payload>
D_NODISCARD
DPubsubMessage<Topic, Payload>
make_message(
    const Topic&   _topic,
    const Payload& _payload
)
{
    return DPubsubMessage<Topic, Payload>(_topic, _payload);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_PUBLISHER_HPP
