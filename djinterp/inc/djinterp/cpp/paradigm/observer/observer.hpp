/*******************************************************************************
* djinterp [paradigm]                                               observer.hpp
*
* The observer pattern in three cost tiers.
*   Standalone: no UI knowledge, no component coupling - pure pattern, to attach
* to whatever you like. The user controls every byte:
*
*     ┌────────────────────────────────────────────────────────────────────┐
*     │ Tier        Class              sizeof         Heap    Captures     │
*     ├────────────────────────────────────────────────────────────────────┤
*     │ 0  minimal  DDelegate<Sig>     8  (fn_ptr)    no      no *         │
*     │ 1  fixed    event<Sig,N>       16N+8 (fn_ptr) no      no *         │
*     │ 2  dynamic  observer<Sig>      ~24 (vector)   yes     yes          │
*     └────────────────────────────────────────────────────────────────────┘
*     * unless Callable is overridden to std::function or similar
*
*   All three share the same interface shape:
*     .connect(callable)    attach an observer
*     .notify(args...)      invoke all observers
*     .disconnect_all()     detach all
*     .count()              number of live observers
*     operator()            alias for notify
*   What differs is cost, capacity, and lifetime management:
*     - delegate:  single slot. connect() replaces. no connection handle.
*     - event:     N slots. connect() returns DSlotId. no heap.
*     - observer:  unlimited. connect() returns connection handle. RAII.
*   Edits during a notify: a callable may connect and disconnect, on its
* own observable or another, while it runs. Each notify walks the slots in
* force when it began, so a slot connected meanwhile waits for the next
* notify, and a slot disconnected before its turn is skipped, so a scoped
* connection still guards an object destroyed during a notify. What runs
* is a copy of the callable, which lives until it returns though its own
* slot is cleared. (The event registry, as the C core, still runs a handler
* unbound during an occurrence; its handlers own their state.)
*   The Callable template parameter on each class controls what gets stored.
* Default for delegate/event is a raw function pointer (zero overhead,
* stateless lambdas decay to it). Default for observer is std::function
* (supports captures, heap-allocates if needed). Override freely:
*
*     DDelegate<void(int), std::function<void(int)>>   // single, with captures
*     event<void(int), 4, std::function<void(int)>>   // 4 inline, with captures
*     observer<void(int), void(*)(int)>               // dynamic, fn_ptr only
*
* HOW TO USE
* ----------
*   Include it, pick the tier - delegate for one slot, event for N fixed slots,
* observer for any number - connect callables, and notify (or call it) to
* invoke them; an observer's connection handle disconnects when it goes.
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
* path:      /inc/djinterp/cpp/paradigm/observer/observer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.19
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SIGNATURE DECOMPOSITION
    -----------------------
2.  CONNECTION HANDLE
    -----------------
3.  TIER 0 - DELEGATE
    -----------------
4.  TIER 1 - EVENT
    --------------
5.  TIER 2 - OBSERVER
    -----------------
6.  OBSERVER TRAITS
    ---------------
7.  COMPOSITE IDENTITY TRAITS
    -------------------------
8.  CONVENIENCE ALIASES
    -------------------
*/

#ifndef  DJINTERP_PARADIGM_OBSERVER_HPP
#define  DJINTERP_PARADIGM_OBSERVER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <algorithm>    // std::remove_if
#include <array>        // std::array
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <memory>       // std::shared_ptr, std::make_shared
#include <type_traits>  // std::enable_if, std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/type_traits.hpp"   // conjunction
#include "../../meta/type_utility.hpp"  // void_t


NS_DJINTERP


//==============================================================================
// 1.  SIGNATURE DECOMPOSITION
//==============================================================================
//   Extracts return type, argument types, function pointer type, and arity
// from a function signature like R(Args...).

// forward declarations
template<typename>
struct sig_decompose;

template<typename Ret,
         typename... Args>
struct sig_decompose<Ret(Args...)>
{
    using return_type  = Ret;
    using fn_ptr_type  = Ret(*)(Args...);

    static constexpr std::size_t arity = sizeof...(Args);
};


//==============================================================================
// 2.  CONNECTION HANDLE
//==============================================================================
//   For observer<> tier only.
//   A connection is a lightweight handle that marks a slot as dead when
// disconnected or destroyed (via DScopedConnection).  The observer owns the
// actual callable; the connection just flips a boolean.
//
//   Cost: one shared_ptr<bool> per connection (16 bytes typical).
//   delegate and event do NOT use this - they have cheaper disconnect
// mechanisms (null the pointer, index-based clear).

// DConnection
//   class: handle to a single observer-slot attachment.
class DConnection
{
public:
    DConnection() = default;

    // DConnection (flag)
    /**
     * @brief Constructs a handle over a slot's shared live flag.
     *
     * @param[in] _alive  the slot's flag, shared with the observer.
     */
    explicit DConnection(
        std::shared_ptr<bool> _alive
    )
        : m_alive(std::move(_alive))
    {}

    // disconnect
    /**
     * @brief Marks the slot as dead.
     *
     * @post The observer skips the slot on its next notify and may reclaim
     *       its storage on compact().
     */
    void disconnect()
    {
        if (m_alive)
        {
            *m_alive = false;
        }

        return;
    }

    // connected
    /**
     * @brief Whether the slot is still live.
     *
     * @return `true` if the slot is still live.
     */
    D_NODISCARD
    bool connected() const noexcept
    {
        return ( (m_alive) &&
                 (*m_alive) );
    }

    // reset
    /**
     * @brief Releases the handle without disconnecting.
     *
     * @post The slot stays live, but this handle can no longer control it.
     */
    void reset() noexcept
    {
        m_alive.reset();

        return;
    }

private:
    std::shared_ptr<bool> m_alive;
};

// DScopedConnection
//   class: RAII wrapper that disconnects on destruction; move-only.
class DScopedConnection
{
public:
    DScopedConnection() = default;

    // DScopedConnection (adopt)
    /**
     * @brief Adopts a connection, to disconnect it on destruction.
     *
     * @param[in] _connection  the connection to guard.
     *
     * Implicit by design, so a connection can be assigned to a guard.
     */
    DScopedConnection(
        DConnection _connection
    )
        : m_conn(std::move(_connection))
    {}

    // ~DScopedConnection
    /**
     * @brief Disconnects the guarded connection.
     */
    ~DScopedConnection()
    {
        m_conn.disconnect();
    }

    // DScopedConnection (move)
    /**
     * @brief Takes the guarded connection from another guard.
     *
     * @param[in] _other  the guard to move from; left guarding nothing.
     */
    DScopedConnection(
        DScopedConnection&& _other
    ) noexcept
        : m_conn(std::move(_other.m_conn))
    {}

    // operator= (move)
    /**
     * @brief Disconnects the guarded connection, then takes `_other`'s.
     *
     * @param[in] _other  the guard to move from; left guarding nothing.
     * @return `*this`.
     */
    DScopedConnection& operator=(
        DScopedConnection&& _other
    ) noexcept
    {
        if (this != &_other)
        {
            m_conn.disconnect();
            m_conn = std::move(_other.m_conn);
        }

        return *this;
    }

    // no copy
    DScopedConnection(
        const DScopedConnection&
    ) = delete;
    DScopedConnection& operator=(
        const DScopedConnection&
    ) = delete;

    // disconnect
    /**
     * @brief Disconnects the guarded connection now.
     */
    void disconnect()
    {
        m_conn.disconnect();

        return;
    }

    // connected
    /**
     * @brief Whether the guarded connection is still live.
     *
     * @return `true` if the guarded connection is still live.
     */
    D_NODISCARD
    bool connected() const noexcept
    {
        return m_conn.connected();
    }

    // release
    /**
     * @brief Surrenders the guarded connection.
     *
     * @return the connection, still live.
     * @post This guard no longer disconnects it on destruction.
     */
    DConnection release() noexcept
    {
        DConnection result = std::move(m_conn);

        m_conn = DConnection{};

        return result;
    }

private:
    DConnection m_conn;
};

// DScopedConnections
//   class: holds several connections and disconnects them all on destruction.
class DScopedConnections
{
public:
    // ~DScopedConnections
    /**
     * @brief Disconnects every held connection.
     */
    ~DScopedConnections()
    {
        disconnect_all();
    }

    // add
    /**
     * @brief Adds a connection to the collection.
     *
     * @param[in] _connection  the connection to hold.
     */
    void add(
        DConnection _connection
    )
    {
        m_conns.push_back(std::move(_connection));

        return;
    }

    // operator+=
    /**
     * @brief Adds a connection to the collection; shorthand for add().
     *
     * @param[in] _connection  the connection to hold.
     * @return `*this`.
     */
    DScopedConnections& operator+=(
        DConnection _connection
    )
    {
        m_conns.push_back(std::move(_connection));

        return *this;
    }

    // disconnect_all
    /**
     * @brief Disconnects every held connection and empties the collection.
     */
    void disconnect_all()
    {
        for (auto& connection : m_conns)
        {
            connection.disconnect();
        }

        m_conns.clear();

        return;
    }

    // size
    /**
     * @brief The number of held connections.
     *
     * @return the number of held connections.
     */
    D_NODISCARD
    std::size_t size() const noexcept
    {
        return m_conns.size();
    }

private:
    std::vector<DConnection> m_conns;
};


//==============================================================================
// 3.  TIER 0 - DELEGATE
//==============================================================================
//   Single callable slot.  Default storage: raw function pointer.
//
//   Cost:       sizeof(Callable)  -  typically 8 bytes for fn_ptr.
//   Heap:       never (unless Callable itself allocates).
//   Captures:   no (with fn_ptr default).  Override Callable for captures.
//   Lifetime:   no connection handle.  connect() replaces.  disconnect() nulls.
//   Edits:      the callable may connect or disconnect while it runs: a copy
//               of it runs, and the change reaches the next notify.  A
//               Callable that moves but does not copy runs in place, and
//               must do neither.
//
//   Stateless lambdas decay to function pointers and work out of the box:
//     DDelegate<void(int)> d;
//     d.connect([](int x) { printf("%d\n", x); });   // fine - decays to fn_ptr
//
//   Capturing lambdas require explicit Callable override:
//     DDelegate<void(int), std::function<void(int)>> d;
//     d.connect([&](int x) { obj.handle(x); });      // fine - std::function

// forward declarations
// primary template (unspecialised)
template<typename Signature,
         typename Callable = typename sig_decompose<Signature>::fn_ptr_type>
class DDelegate;

// partial specialisation that decomposes R(Args...)
template<typename Ret, typename... Args, typename Callable>
class DDelegate<Ret(Args...), Callable>
{
public:
    // ---- type aliases -------------------------------------------------------
    using signature_type = Ret(Args...);
    using callable_type  = Callable;
    using return_type    = Ret;

    static constexpr std::size_t capacity = 1;

    // ---- construction -------------------------------------------------------
    DDelegate() = default;

    // DDelegate (callable)
    /**
     * @brief Constructs a delegate holding a callable.
     *
     * @param[in] _fn  the callable.
     *
     * Implicit by design, so a callable can be assigned to a delegate.
     */
    DDelegate(
        Callable _fn
    )
        : m_fn(std::move(_fn))
    {}

    // ---- connect / disconnect -----------------------------------------------

    // connect
    /**
     * @brief Replaces the current callable.
     *
     * @param[in] _fn  the callable.
     * @post Any previous callable is discarded.
     */
    void connect(
        Callable _fn
    )
    {
        m_fn = std::move(_fn);

        return;
    }

    // disconnect
    /**
     * @brief Clears the callable.
     */
    void disconnect()
    {
        m_fn = Callable{};

        return;
    }

    // disconnect_all
    /**
     * @brief Clears the callable; the same as disconnect(), for an interface
     *        uniform across the tiers.
     */
    void disconnect_all()
    {
        disconnect();

        return;
    }

    // ---- query --------------------------------------------------------------

    // connected
    /**
     * @brief Whether a callable is attached.
     *
     * @return `true` if a callable is attached.
     */
    D_NODISCARD
    bool connected() const noexcept
    {
        return static_cast<bool>(m_fn);
    }

    // count
    /**
     * @brief The number of attached callables.
     *
     * @return 0 or 1.
     */
    D_NODISCARD
    std::size_t count() const noexcept
    {
        return connected() ? 1 : 0;
    }

    // ---- notify -------------------------------------------------------------

    // notify
    /**
     * @brief Invokes the callable if one is attached.
     *
     * @param[in] _args  the arguments, passed to the callable.
     * @return the callable's result; `Ret{}` when none is attached and `Ret`
     *         is not void.
     *
     * A copy of the callable runs, so it may replace or clear the delegate
     * while it runs; the change reaches the next notify. A Callable that
     * moves but does not copy runs in place, and must do neither.
     */
    Ret notify(
        Args... _args
    ) const
    {
        return notify_dispatch(std::is_void<Ret>(),
                               _args...);
    }

    // notify_dispatch (void)
    /**
     * @brief notify()'s half for a void `Ret`: invokes the callable if one
     *        is attached.
     *
     * @param[in] _args  the arguments, passed to the callable.
     *
     * The two halves are chosen by whether Ret is void, since C++11 has
     * neither decltype(auto) nor if constexpr; only the half that matches Ret
     * is ever instantiated.
     */
    void notify_dispatch(
        std::true_type,
        Args... _args
    ) const
    {
        if (m_fn)
        {
            m_run(std::is_copy_constructible<Callable>(),
                  _args...);
        }

        return;
    }

    // notify_dispatch (value)
    /**
     * @brief notify()'s half for a non-void `Ret`: invokes the callable if
     *        one is attached.
     *
     * @param[in] _args  the arguments, passed to the callable.
     * @return the callable's result, or `Ret{}` when none is attached.
     */
    Ret notify_dispatch(
        std::false_type,
        Args... _args
    ) const
    {
        if (m_fn)
        {
            return m_run(std::is_copy_constructible<Callable>(),
                         _args...);
        }

        return Ret{};
    }

    // m_run (copy)
    /**
     * @brief Runs a copy of the callable, so it may replace or clear the
     *        delegate while it runs.
     *
     * @param[in] _args  the arguments, passed to the callable.
     * @return the callable's result.
     */
    Ret m_run(
        std::true_type,
        Args... _args
    ) const
    {
        const Callable fn = m_fn;

        return fn(_args...);
    }

    // m_run (in place)
    /**
     * @brief Runs the stored callable, where Callable moves but does not
     *        copy; it must then neither replace nor clear the delegate.
     *
     * @param[in] _args  the arguments, passed to the callable.
     * @return the callable's result.
     */
    Ret m_run(
        std::false_type,
        Args... _args
    ) const
    {
        return m_fn(_args...);
    }

    // operator()
    /**
     * @brief Invokes the callable if one is attached; notify()'s alias.
     *
     * @param[in] _args  the arguments, passed to the callable.
     * @return what notify() returns.
     */
    Ret operator()(
        Args... _args
    ) const
    {
        return notify(_args...);
    }

    // ---- access -------------------------------------------------------------

    // get
    /**
     * @brief The stored callable.
     *
     * @return a reference to it.
     */
    Callable& get() noexcept
    {
        return m_fn;
    }

    // get (const)
    /**
     * @brief The stored callable.
     *
     * @return a const reference to it.
     */
    const Callable& get() const noexcept
    {
        return m_fn;
    }

private:
    Callable m_fn{};
};


//==============================================================================
// 4.  TIER 1 - EVENT
//==============================================================================
//   Fixed-capacity inline array of callables.  No heap.  No connection handles.
//
//   Cost:       Capacity x (sizeof(Callable) + sizeof(size_t))
//               + sizeof(size_t): each slot's callable and its stamp, the
//               connect that filled it, and the count of connects.
//               e.g. event<void(int), 4> ~ 72 bytes with fn_ptr.
//   Heap:       never (unless Callable itself allocates).
//   Captures:   no (with fn_ptr default).  Override Callable for captures.
//   Lifetime:   connect() returns a DSlotId (std::size_t).  disconnect(id)
//               nulls that slot.  Slots are reused on next connect().
//   Edits:      a callable may connect, disconnect and compact while it
//               runs.  A notify walks the slots filled when it began, by
//               their stamps: a slot connected meanwhile waits for the next
//               notify, even in a slot freed meanwhile; one disconnected
//               before its turn is skipped; a copy of each callable runs.
//               A Callable that moves but does not copy runs in place, and
//               must not clear or refill its own slot.
//
//   Intended for scenarios where the observer count is known at compile time:
//     event<void(int, int), 4>  on_resize;
//     auto id = on_resize.connect(handle_resize);
//     on_resize.notify(80, 24);
//     on_resize.disconnect(id);

// forward declarations
// primary template (unspecialised)
template<typename Signature,
         std::size_t Capacity,
         typename Callable = typename sig_decompose<Signature>::fn_ptr_type>
class event;

// DSlotId
//   Index returned by event::connect().  Cheaper than a connection handle -
// just an integer.  The user is responsible for not using a stale id after
// disconnection (it will simply address a null slot, which is a safe no-op).
using DSlotId = std::size_t;

// sentinel for "no free slot"
D_CONSTEXPR_INLINE_VAR DSlotId no_slot = static_cast<DSlotId>(-1);

// partial specialisation
template<typename    Ret,
         typename... Args,
         std::size_t Capacity,
         typename    Callable>
class event<Ret(Args...), Capacity, Callable>
{
public:
    // ---- type aliases -------------------------------------------------------
    using signature_type = Ret(Args...);
    using callable_type  = Callable;
    using return_type    = Ret;

    static constexpr std::size_t capacity = Capacity;

    // ---- construction -------------------------------------------------------

    // event
    /**
     * @brief Constructs an event with every slot null.
     */
    event()
        : m_slots(),
          m_stamps(),
          m_connects(0)
    {}

    // ---- connect / disconnect -----------------------------------------------

    // connect
    /**
     * @brief Stores a callable in the first null slot.
     *
     * @param[in] _fn  the callable.
     * @return the slot's id, or `no_slot` when every slot is taken.
     */
    DSlotId connect(
        Callable _fn
    )
    {
        for (std::size_t i = 0; i < Capacity; ++i)
        {
            if (!static_cast<bool>(m_slots[i]))
            {
                m_slots[i]  = std::move(_fn);
                m_stamps[i] = ++m_connects;

                return i;
            }
        }

        return no_slot;
    }

    // disconnect
    /**
     * @brief Nulls the callable in a slot.
     *
     * @param[in] _id  the slot's id; one past the capacity does nothing.
     */
    void disconnect(
        DSlotId _id
    )
    {
        if (_id < Capacity)
        {
            m_slots[_id] = Callable{};
        }

        return;
    }

    // disconnect_all
    /**
     * @brief Nulls every slot.
     */
    void disconnect_all()
    {
        for (auto& slot : m_slots)
        {
            slot = Callable{};
        }

        return;
    }

    // ---- query --------------------------------------------------------------

    // count
    /**
     * @brief The number of slots holding a callable.
     *
     * @return their number.
     */
    D_NODISCARD
    std::size_t count() const noexcept
    {
        std::size_t result = 0;

        for (auto& slot : m_slots)
        {
            if (static_cast<bool>(slot))
            {
                ++result;
            }
        }

        return result;
    }

    // full
    /**
     * @brief Whether every slot is taken.
     *
     * @return `true` if every slot is taken.
     */
    D_NODISCARD
    bool full() const noexcept
    {
        return ( count() == Capacity );
    }

    // empty
    /**
     * @brief Whether no slot is taken.
     *
     * @return `true` if no slot is taken.
     */
    D_NODISCARD
    bool empty() const noexcept
    {
        return ( count() == 0 );
    }

    // slot_connected
    /**
     * @brief Whether a slot holds a callable.
     *
     * @param[in] _id  the slot's id.
     * @return `true` if the slot is within the capacity and holds one.
     */
    D_NODISCARD
    bool slot_connected(
        DSlotId _id
    ) const noexcept
    {
        return ( (_id < Capacity) &&
                 (static_cast<bool>(m_slots[_id])) );
    }

    // ---- notify -------------------------------------------------------------

    // notify
    /**
     * @brief Invokes every slot holding a callable, from slot 0 up.
     *
     * @param[in] _args  the arguments, passed to each callable.
     *
     * It walks the slots filled when it began: a callable connected while it
     * runs waits for the next notify, one disconnected before its turn is
     * skipped, and each runs as a copy, so it may clear its own slot; a
     * Callable that moves but does not copy runs in place.
     */
    void notify(
        Args... _args
    ) const
    {
        std::array<std::size_t, Capacity> word{};
        std::size_t                       letters = 0;
        std::size_t                       from    = 0;

        // the slots in force: the stamps of those holding a callable now
        for (std::size_t i = 0; i < Capacity; ++i)
        {
            if (static_cast<bool>(m_slots[i]))
            {
                word[letters++] = m_stamps[i];
            }
        }

        for (std::size_t k = 0; k < letters; ++k)
        {
            const DSlotId id = m_find_stamp(word[k],
                                            from);

            // disconnected before its turn: skipped
            if (id == no_slot)
            {
                continue;
            }

            from = id + 1;
            m_run(std::is_copy_constructible<Callable>(),
                  id,
                  _args...);
        }

        return;
    }

    // operator()
    /**
     * @brief Invokes every slot holding a callable; notify()'s alias.
     *
     * @param[in] _args  the arguments, passed to each callable.
     */
    void operator()(
        Args... _args
    ) const
    {
        notify(_args...);

        return;
    }

    // ---- access -------------------------------------------------------------

    // at
    /**
     * @brief The callable in a slot.
     *
     * @param[in] _id  the slot's id; must be below the capacity.
     * @return a reference to it.
     *
     * A callable stored through it takes the slot's stamp, not a new one,
     * so a notify under way treats it as the slot's own.
     */
    Callable& at(
        DSlotId _id
    )
    {
        return m_slots[_id];
    }

    // at (const)
    /**
     * @brief The callable in a slot.
     *
     * @param[in] _id  the slot's id; must be below the capacity.
     * @return a const reference to it.
     */
    const Callable& at(
        DSlotId _id
    ) const
    {
        return m_slots[_id];
    }

    // compact
    /**
     * @brief Moves every slot holding a callable to the front.
     *
     * @post Every slot id returned before is invalid; call it only once
     *       every id is discarded.
     */
    void compact()
    {
        std::size_t write = 0;

        for (std::size_t read = 0; read < Capacity; ++read)
        {
            if (static_cast<bool>(m_slots[read]))
            {
                if (write != read)
                {
                    m_slots[write]  = std::move(m_slots[read]);
                    m_slots[read]   = Callable{};
                    m_stamps[write] = m_stamps[read];
                    m_stamps[read]  = 0;
                }

                ++write;
            }
        }

        return;
    }

private:
    // m_run (copy)
    /**
     * @brief Runs a copy of a slot's callable, so it may clear or refill its
     *        own slot while it runs.
     *
     * @param[in] _id    the slot's id.
     * @param[in] _args  the arguments, passed to the callable.
     */
    void m_run(
        std::true_type,
        DSlotId _id,
        Args... _args
    ) const
    {
        const Callable slot = m_slots[_id];

        slot(_args...);

        return;
    }

    // m_run (in place)
    /**
     * @brief Runs a slot's callable where it stands, where Callable moves but
     *        does not copy; it must then neither clear nor refill its own
     *        slot.
     *
     * @param[in] _id    the slot's id.
     * @param[in] _args  the arguments, passed to the callable.
     */
    void m_run(
        std::false_type,
        DSlotId _id,
        Args... _args
    ) const
    {
        m_slots[_id](_args...);

        return;
    }

    // m_find_stamp
    /**
     * @brief The slot holding the callable a connect stamped, searched from a
     *        slot onward and round.
     *
     * @param[in] _stamp  the stamp, as connect() gave it.
     * @param[in] _from   the slot to search from; the capacity means slot 0.
     * @return its slot's id, or `no_slot` once it is disconnected.
     */
    DSlotId m_find_stamp(
        std::size_t _stamp,
        std::size_t _from
    ) const noexcept
    {
        for (std::size_t n = 0; n < Capacity; ++n)
        {
            const std::size_t i = ( (_from + n) % Capacity );

            if ( (m_stamps[i] == _stamp) &&
                 (static_cast<bool>(m_slots[i])) )
            {
                return i;
            }
        }

        return no_slot;
    }

    std::array<Callable, Capacity>    m_slots;
    std::array<std::size_t, Capacity> m_stamps;
    std::size_t                       m_connects;
};


//==============================================================================
// 5.  TIER 2 - OBSERVER
//==============================================================================
//   Dynamic, connection-tracked, unlimited capacity.
//
//   Cost:       ~24 bytes base (std::vector) + per slot: two shared_ptrs
//               in the list, to the Callable and to its flag, each in an
//               allocation of its own.  A notify copies the pointers, not
//               the callables.
//   Heap:       yes - both the vector and connection tracking allocate.
//   Captures:   yes (std::function default).
//   Lifetime:   connect() returns a connection handle.  The handle can be
//               stored in a DScopedConnection for RAII, or disconnected
//               manually.  Destroying the observer invalidates all handles
//               (they become no-ops, not dangling).
//   Edits:      a callable may connect, disconnect, disconnect_all and
//               compact while it runs.  A notify copies the live slots
//               first: a slot connected meanwhile waits for the next notify,
//               one disconnected before its turn is skipped, so a scoped
//               connection still guards an object destroyed mid-notify, and
//               each copy lives while it runs.
//
//   This is the "batteries included" tier.  Use it when:
//     - You don't know how many observers you'll have
//     - You need capturing lambdas
//     - You want RAII lifetime management
//
//   Use delegate or event when you need tighter control.

// forward declarations
// primary template
template<typename Signature,
         typename Callable = std::function<Signature>>
class observer;

// partial specialisation
template<typename Ret, typename... Args, typename Callable>
class observer<Ret(Args...), Callable>
{
public:
    // ---- type aliases -------------------------------------------------------
    using signature_type = Ret(Args...);
    using callable_type  = Callable;
    using return_type    = Ret;

    static constexpr std::size_t capacity = 0;  // unbounded

    // ---- connect / disconnect -----------------------------------------------

    // connect
    /**
     * @brief Appends a callable.
     *
     * @param[in] _fn  the callable.
     * @return a connection handle, for its lifetime; allocates its flag.
     */
    DConnection connect(
        Callable _fn
    )
    {
        auto alive = std::make_shared<bool>(true);

        m_slots.push_back({ std::make_shared<Callable>(std::move(_fn)),
                            alive });

        return DConnection(std::move(alive));
    }

    // operator+=
    /**
     * @brief Appends a callable; shorthand for connect().
     *
     * @param[in] _fn  the callable.
     * @return what connect() returns.
     */
    DConnection operator+=(
        Callable _fn
    )
    {
        return connect(std::move(_fn));
    }

    // disconnect_all
    /**
     * @brief Marks every slot as dead and empties the list.
     *
     * @post Every connection handle reports itself disconnected.
     */
    void disconnect_all()
    {
        for (auto& slot : m_slots)
        {
            *slot.m_alive = false;
        }

        m_slots.clear();

        return;
    }

    // ---- query --------------------------------------------------------------

    // count
    /**
     * @brief The number of live (connected) slots.
     *
     * @return their number.
     */
    D_NODISCARD
    std::size_t count() const noexcept
    {
        std::size_t result = 0;

        for (auto& slot : m_slots)
        {
            if (*slot.m_alive)
            {
                ++result;
            }
        }

        return result;
    }

    // empty
    /**
     * @brief Whether no slot is live.
     *
     * @return `true` if no slot is live.
     */
    D_NODISCARD
    bool empty() const noexcept
    {
        return ( count() == 0 );
    }

    // size_including_dead
    /**
     * @brief The list's size, counting dead slots not yet compacted.
     *
     * @return the number of slots.
     */
    D_NODISCARD
    std::size_t size_including_dead() const noexcept
    {
        return m_slots.size();
    }

    // ---- notify -------------------------------------------------------------

    // notify
    /**
     * @brief Invokes every live slot; dead slots are skipped.
     *
     * @param[in] _args  the arguments, passed to each callable.
     *
     * It walks a copy of the slots live when it began: a callable connected
     * while it runs waits for the next notify, one disconnected before its
     * turn is skipped, and each lives while it runs, the copy sharing it.
     */
    void notify(
        Args... _args
    ) const
    {
        std::vector<slot_entry> word;

        // the slots in force, copied: edits reach the next notify
        word.reserve(m_slots.size());

        for (const auto& slot : m_slots)
        {
            if (*slot.m_alive)
            {
                word.push_back(slot);
            }
        }

        for (const auto& slot : word)
        {
            // disconnected before its turn: skipped
            if (*slot.m_alive)
            {
                (*slot.m_fn)(_args...);
            }
        }

        return;
    }

    // operator()
    /**
     * @brief Invokes every live slot; notify()'s alias.
     *
     * @param[in] _args  the arguments, passed to each callable.
     */
    void operator()(
        Args... _args
    ) const
    {
        notify(_args...);

        return;
    }

    // ---- maintenance --------------------------------------------------------

    // compact
    /**
     * @brief Erases dead slots, freeing their memory.
     *
     * @post Live connection handles stay valid.
     *
     * Call it now and then when connections come and go often.
     */
    void compact()
    {
        m_slots.erase(std::remove_if(m_slots.begin(),
                                     m_slots.end(),
                                     [](const slot_entry& _slot)
                                     {
                                         return !*_slot.m_alive;
                                     }),
                      m_slots.end());

        return;
    }

    // reserve
    /**
     * @brief Reserves room in the list for a number of slots.
     *
     * @param[in] _count  how many slots to make room for.
     */
    void reserve(
        std::size_t _count
    )
    {
        m_slots.reserve(_count);

        return;
    }

private:
    // slot_entry
    //   struct: a slot, its callable shared, so a notify's copy of the list
    // keeps a callable alive while it runs, whether Callable copies or only
    // moves; a copy of the observer shares its slots' callables, as it
    // shares their connections.
    struct slot_entry
    {
        std::shared_ptr<Callable> m_fn;
        std::shared_ptr<bool>     m_alive;
    };

    mutable std::vector<slot_entry> m_slots;
};


//==============================================================================
// 6.  OBSERVER TRAITS
//==============================================================================
//   SFINAE detection.
//   Mirrors the menu_traits pattern in menu.hpp: detail namespace holds
// fine-grained detectors, top-level traits compose them.
//
//   These let generic code discover observer capabilities at compile time
// without coupling to concrete types:
//
//     template<typename T>
//     void maybe_attach(T& obs) {
//         if constexpr (observer_traits::is_observable_v<T>) {
//             obs.connect(my_handler);
//         }
//     }

namespace observer_traits
{
NS_INTERNAL
    // ---- method detectors ---------------------------------------------------

    // has_connect
    //   type trait: T has a .connect(...) method
    template<typename,
             typename = void>
    struct has_connect : std::false_type
    {};

    template<typename Type>
    struct has_connect<Type, void_t<
        decltype(std::declval<Type>().connect(
            std::declval<typename Type::callable_type>()))
    >> : std::true_type
    {};

    // has_notify
    //   type trait: T has a .notify(...) method
    //   (we check for the presence of operator() as proxy, since notify's
    //    argument types vary)
    template<typename,
             typename = void>
    struct has_notify : std::false_type
    {};

    template<typename Type>
    struct has_notify<Type, void_t<
        decltype(&Type::notify)
    >> : std::true_type
    {};

    // has_disconnect_all
    template<typename,
             typename = void>
    struct has_disconnect_all : std::false_type
    {};

    template<typename Type>
    struct has_disconnect_all<Type, void_t<
        decltype(std::declval<Type>().disconnect_all())
    >> : std::true_type
    {};

    // has_count
    template<typename,
             typename = void>
    struct has_count : std::false_type
    {};

    template<typename Type>
    struct has_count<Type, void_t<
        decltype(std::declval<Type>().count())
    >> : std::true_type
    {};

    // has_compact
    template<typename,
             typename = void>
    struct has_compact : std::false_type
    {};

    template<typename Type>
    struct has_compact<Type, void_t<
        decltype(std::declval<Type>().compact())
    >> : std::true_type
    {};

    /***********************************************************************/

    // ---- type alias detectors -----------------------------------------------

    // has_signature_type
    template<typename,
             typename = void>
    struct has_signature_type : std::false_type
    {};

    template<typename Type>
    struct has_signature_type<Type, void_t<
        typename Type::signature_type
    >> : std::true_type
    {};

    // has_callable_type
    template<typename,
             typename = void>
    struct has_callable_type : std::false_type
    {};

    template<typename Type>
    struct has_callable_type<Type, void_t<
        typename Type::callable_type
    >> : std::true_type
    {};

    // has_return_type
    template<typename,
             typename = void>
    struct has_return_type : std::false_type
    {};

    template<typename Type>
    struct has_return_type<Type, void_t<
        typename Type::return_type
    >> : std::true_type
    {};

    /***********************************************************************/

    // ---- capacity detector --------------------------------------------------

    // has_static_capacity
    //   True if T::capacity is a valid static constexpr member.
    template<typename,
             typename = void>
    struct has_static_capacity : std::false_type
    {};

    template<typename Type>
    struct has_static_capacity<Type, void_t<
        decltype(Type::capacity)
    >> : std::true_type
    {};

    /***********************************************************************/

    // ---- disconnect style detectors -----------------------------------------

    // has_disconnect_void
    //   T has .disconnect() with no arguments (delegate-style).
    template<typename,
             typename = void>
    struct has_disconnect_void : std::false_type
    {};

    template<typename Type>
    struct has_disconnect_void<Type, void_t<
        decltype(std::declval<Type>().disconnect())
    >> : std::true_type
    {};

    // has_disconnect_by_id
    //   T has .disconnect(DSlotId) (event-style).
    template<typename,
             typename = void>
    struct has_disconnect_by_id : std::false_type
    {};

    template<typename Type>
    struct has_disconnect_by_id<Type, void_t<
        decltype(std::declval<Type>().disconnect(std::declval<DSlotId>()))
    >> : std::true_type
    {};

    // connect_returns_connection
    //   T.connect(callable) returns a connection (observer-style).
    template<typename,
             typename = void>
    struct connect_returns_connection : std::false_type
    {};

    template<typename Type>
    struct connect_returns_connection<Type, typename std::enable_if<
        std::is_same<
            decltype(std::declval<Type>().connect(
                std::declval<typename Type::callable_type>())),
            DConnection
        >::value
    >::type> : std::true_type
    {};

    // connect_returns_slot_id
    //   T.connect(callable) returns a DSlotId (event-style).
    template<typename,
             typename = void>
    struct connect_returns_slot_id : std::false_type
    {};

    template<typename Type>
    struct connect_returns_slot_id<Type, typename std::enable_if<
        std::is_same<
            decltype(std::declval<Type>().connect(
                std::declval<typename Type::callable_type>())),
            DSlotId
        >::value
    >::type> : std::true_type
    {};

    // connect_returns_void
    //   T.connect(callable) returns void (delegate-style).
    template<typename,
             typename = void>
    struct connect_returns_void : std::false_type
    {};

    template<typename Type>
    struct connect_returns_void<Type, typename std::enable_if<
        std::is_void<
            decltype(std::declval<Type>().connect(
                std::declval<typename Type::callable_type>()))
        >::value
    >::type> : std::true_type
    {};

}   // NS_INTERNAL

// ---- convenience aliases ----------------------------------------------------

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_connect_v = internal::has_connect<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_notify_v = internal::has_notify<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_disconnect_all_v =
    internal::has_disconnect_all<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_count_v = internal::has_count<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_compact_v = internal::has_compact<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_signature_type_v =
    internal::has_signature_type<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_callable_type_v =
    internal::has_callable_type<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_return_type_v =
    internal::has_return_type<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_static_capacity_v =
    internal::has_static_capacity<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_disconnect_void_v =
    internal::has_disconnect_void<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_disconnect_by_id_v =
    internal::has_disconnect_by_id<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool connect_returns_connection_v =
    internal::connect_returns_connection<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool connect_returns_slot_id_v =
    internal::connect_returns_slot_id<Type>::value;
#endif
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool connect_returns_void_v =
    internal::connect_returns_void<Type>::value;
#endif


//==============================================================================
// 7.  COMPOSITE IDENTITY TRAITS
//==============================================================================

// is_observable
//   type trait: minimum requirement - has connect, has notify, has count.
template<typename Type>
struct is_observable : conjunction<
    internal::has_connect<Type>,
    internal::has_notify<Type>,
    internal::has_count<Type>
>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool is_observable_v = is_observable<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// is_delegate
//   type trait: single-slot observable.  capacity == 1, connect returns void.
template<typename Type>
struct is_delegate : conjunction<
    is_observable<Type>,
    internal::has_disconnect_void<Type>,
    internal::connect_returns_void<Type>
>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool is_delegate_v = is_delegate<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// is_event
//   type trait: fixed-capacity observable.  capacity > 0, connect returns
// DSlotId.
template<typename Type>
struct is_event : conjunction<
    is_observable<Type>,
    internal::has_static_capacity<Type>,
    internal::connect_returns_slot_id<Type>
>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool is_event_v = is_event<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// is_observer
//   type trait: dynamic observable.  connect returns connection, has compact.
template<typename Type>
struct is_observer : conjunction<
    is_observable<Type>,
    internal::connect_returns_connection<Type>,
    internal::has_compact<Type>
>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool is_observer_v = is_observer<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// has_connection_tracking
//   type trait: connect returns a connection handle (observer only).
template<typename Type>
struct has_connection_tracking : internal::connect_returns_connection<Type>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool has_connection_tracking_v =
    has_connection_tracking<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// is_bounded
//   type trait: has a non-zero static capacity (delegate or event, not
// observer).
template<typename Type,
         typename = void>
struct is_bounded : std::false_type
{};

template<typename Type>
struct is_bounded<Type, typename std::enable_if<
    internal::has_static_capacity<Type>::value && (Type::capacity > 0)
>::type> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR bool is_bounded_v = is_bounded<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// observable_arity
//   Extracts the arity (argument count) from an observable's signature_type.
template<typename Type,
         typename = void>
struct observable_arity
{
    static constexpr std::size_t value = 0;
};

template<typename Type>
struct observable_arity<Type, typename std::enable_if<
    internal::has_signature_type<Type>::value
>::type>
{
    static constexpr std::size_t value =
        sig_decompose<typename Type::signature_type>::arity;
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
D_CONSTEXPR_INLINE_VAR std::size_t observable_arity_v =
    observable_arity<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

}   // namespace observer_traits


//==============================================================================
// 8.  CONVENIENCE ALIASES
//==============================================================================

// DObserverPtr<Sig>
//   Just a renamed delegate - one fn_ptr, 8 bytes, zero overhead.
//   Named to communicate intent: "I'm a single observation point."
template<typename Signature>
using DObserverPtr = DDelegate<Signature>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_OBSERVER_HPP
