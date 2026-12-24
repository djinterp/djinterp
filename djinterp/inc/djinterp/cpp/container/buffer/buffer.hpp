/*******************************************************************************
* djinterp [container]                                                buffer.hpp
*
* The staged buffer base: growth and cursor policies over a CRTP core.
*   A buffer is temporary storage that is written in stages and consumed (read,
* flushed, or committed) as a unit or incrementally. Unlike a general-purpose
* container, a buffer has directionality (write-then-read) and temporality (it
* gets drained).
*   This module is domain-agnostic: it has no knowledge of binary encodings,
* text encodings, or any higher-level format. Domain-specific modules
* (binary_buffer.hpp, text_buffer.hpp, etc.) build on these primitives.
*   The design is policy-based along two orthogonal axes:
*     growth policy - how the buffer acquires more storage when the
*       write cursor reaches capacity:
*         DFixedGrowthPolicy        - compile-time capacity, no growth
*         DLinearGrowthPolicy       - grow by a constant increment
*         DExponentialGrowthPolicy - double capacity on exhaustion
*         DPageGrowthPolicy         - grow in OS page-aligned chunks
*     cursor policy - how the buffer tracks read/write positions:
*         DWriteOnlyCursorPolicy    - single write cursor; consumer
*                                     manages read position externally
*         DDualCursorPolicy         - paired write + read cursors for
*                                     producer/consumer patterns
*   DBufferBase<Derived> is a CRTP base providing the storage-agnostic cursor
* arithmetic, state predicates, and growth dispatch. The derived type owns the
* actual memory and element semantics.
*   Dependencies:
*     djinterp.hpp    - namespace macros, clean_t
*     env.h           - C++ version and OS page-size detection
*
* HOW TO USE
* ----------
*   Include it and derive a buffer from DBufferBase<Derived>, choosing a growth
* policy (fixed, linear, exponential, page) and a cursor policy (write-only or
* dual); byte_buffer.hpp and text_buffer.hpp are the concrete buffers.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/buffer/buffer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.29
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GROWTH STRATEGY ENUM
    --------------------
2.  CURSOR MODEL ENUM
    -----------------
3.  GROWTH POLICIES
    ---------------
4.  CURSOR POLICIES
    ---------------
5.  DBufferBase (CRTP)
    ------------------
6.  GROWTH POLICY SELECTION
    -----------------------
7.  CURSOR POLICY SELECTION
    -----------------------
8.  DEFAULT POLICY ALIASES
    ----------------------
*/

#ifndef DJINTERP_CONTAINER_BUFFER_HPP
#define DJINTERP_CONTAINER_BUFFER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstring>      // std::memcpy, std::memset, std::memmove
#include <functional>   // std::less
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::enable_if, std::enable_if_t
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  GROWTH STRATEGY ENUM
//==============================================================================

// DBufferGrowthStrategy
//   enum: classifies the growth strategy a buffer uses when the write cursor
// reaches capacity.
enum class DBufferGrowthStrategy
{
    // no growth - capacity is fixed at construction or compile time; writes
    // beyond capacity fail
    none,

    // grow by a constant byte increment each time
    // capacity is exhausted
    linear,

    // double capacity each time it is exhausted (amortized O(1) append)
    exponential,

    // grow in multiples of the OS memory page size (typically 4096 bytes)
    page_aligned
};


//==============================================================================
// 2.  CURSOR MODEL ENUM
//==============================================================================

// DBufferCursorModel
//   enum: classifies how the buffer tracks read/write positions.
enum class DBufferCursorModel
{
    // single write cursor only - the consumer manages read position externally
    // (e.g. by taking the whole buffer via data()/release())
    write_only,

    // paired write + read cursors - supports incremental consumption via
    // advance()/consume()
    dual
};


//==============================================================================
// 3.  GROWTH POLICIES
//==============================================================================
// Each growth policy is a plain struct exposing policy
// constants and a static compute method that returns
// the new capacity given the current capacity and the
// number of additional bytes requested.
//
// Mirrors the lock-policy pattern from threadsafe.hpp:
// no virtual functions, no inheritance, fully constexpr
// where possible.

// DFixedGrowthPolicy
//   struct: no growth. Capacity is set at construction and never changes.
// Writes that exceed capacity fail.
struct DFixedGrowthPolicy
{
    static constexpr DBufferGrowthStrategy strategy =
        DBufferGrowthStrategy::none;
    static constexpr bool can_grow = false;

    // compute
    //   returns the current capacity unchanged. _required is ignored - growth
    // is not permitted.
    static constexpr
    std::size_t compute(
        std::size_t _current,
        std::size_t /*_required*/
    ) noexcept
    {
        return _current;
    }
};

// DLinearGrowthPolicy
//   struct: grow by a constant increment. The increment
// defaults to 4096 bytes but can be overridden via the Increment template
// parameter.
template<std::size_t Increment = 4096>
struct DLinearGrowthPolicy
{
    static constexpr DBufferGrowthStrategy strategy =
        DBufferGrowthStrategy::linear;
    static constexpr bool        can_grow   = true;
    static constexpr std::size_t increment  = Increment;

    static_assert(Increment > 0,
        "linear_growth_policy: Increment must be "
        "greater than zero.");

    // compute
    //   returns the smallest capacity >= _required that is a multiple of
    // Increment above _current, or _required where a std::size_t cannot hold
    // that.
    static constexpr
    std::size_t compute(
        std::size_t _current,
        std::size_t _required
    ) noexcept
    {
        // whole steps, and one more for what is left
        const std::size_t more  = (_current < _required) ?
                                  (_required - _current) : 0;
        const std::size_t steps = (more / Increment) +
                                  (((more % Increment) != 0) ? 1 : 0);

        return (steps <=
                (((std::numeric_limits<std::size_t>::max)() - _current) /
                 Increment)) ?
               (_current + (steps * Increment)) : _required;
    }
};

// DExponentialGrowthPolicy
//   struct: double capacity on exhaustion. Provides amortized O(1) appends.
// The minimum initial capacity is 64 bytes.
struct DExponentialGrowthPolicy
{
    static constexpr DBufferGrowthStrategy strategy =
        DBufferGrowthStrategy::exponential;
    static constexpr bool        can_grow     = true;
    static constexpr std::size_t min_capacity = 64;

    // compute
    //   returns the smallest power-of-two-like capacity >= _required, starting
    // from _current doubled, or _required where a std::size_t cannot hold that.
    static D_CONSTEXPR_CPP14
    std::size_t compute(
        std::size_t _current,
        std::size_t _required
    ) noexcept
    {
        std::size_t cap = (_current > 0)
            ? _current
            : min_capacity;

        while (cap < _required)
        {
            if (cap > ((std::numeric_limits<std::size_t>::max)() / 2))
            {
                return _required;
            }

            cap *= 2;
        }

        return cap;
    }
};

// DPageGrowthPolicy
//   struct: grow in multiples of the OS page size. The page size defaults to
// 4096 bytes but can be overridden at compile time.
template<std::size_t PageSize = 4096>
struct DPageGrowthPolicy
{
    static constexpr DBufferGrowthStrategy strategy =
        DBufferGrowthStrategy::page_aligned;
    static constexpr bool        can_grow  = true;
    static constexpr std::size_t page_size = PageSize;

    static_assert(PageSize > 0 &&
                  (PageSize & (PageSize - 1)) == 0,
        "page_growth_policy: PageSize must be a "
        "positive power of two.");

    // compute
    //   returns the smallest page-aligned capacity >= _required, or _required
    // where a std::size_t cannot hold that.
    static constexpr
    std::size_t compute(
        std::size_t /*_current*/,
        std::size_t _required
    ) noexcept
    {
        // round up to next page boundary
        return (_required >
                ((std::numeric_limits<std::size_t>::max)() - (PageSize - 1))) ?
               _required : ((_required + PageSize - 1) & ~(PageSize - 1));
    }
};


//==============================================================================
// 4.  CURSOR POLICIES
//==============================================================================
// Cursor policies govern how many position cursors a
// buffer maintains and what operations are available on
// them.  Each policy exposes a cursor_state type that
// the DBufferBase stores, plus static helpers for cursor
// arithmetic.

// DWriteOnlyCursorPolicy
//   struct: single write cursor. The consumer retrieves the accumulated data
// via data()/size() and manages any read offset externally.
struct DWriteOnlyCursorPolicy
{
    static constexpr DBufferCursorModel model = DBufferCursorModel::write_only;
    static constexpr bool has_read_cursor     = false;

    struct cursor_state
    {
        std::size_t m_write_pos;
    };

    // init
    //   initializes the cursor state to the beginning.
    static constexpr
    cursor_state init() noexcept
    {
        return { 0 };
    }

    // writable
    //   returns the number of bytes available for writing between the write
    // cursor and capacity.
    static constexpr
    std::size_t writable(
        const cursor_state& _state,
        std::size_t         _capacity
    ) noexcept
    {
        return _capacity - _state.m_write_pos;
    }

    // advance_write
    //   advances the write cursor by _n bytes.
    static D_CONSTEXPR_CPP14
    void advance_write(
        cursor_state& _state,
        std::size_t   _n
    ) noexcept
    {
        _state.m_write_pos += _n;

        return;
    }

    // written
    //   returns the total number of bytes written.
    static constexpr
    std::size_t written(
        const cursor_state& _state
    ) noexcept
    {
        return _state.m_write_pos;
    }

    // reset
    //   resets the write cursor to the beginning without releasing storage.
    static D_CONSTEXPR_CPP14
    void reset(
        cursor_state& _state
    ) noexcept
    {
        _state.m_write_pos = 0;

        return;
    }
};

// DDualCursorPolicy
//   struct: paired write + read cursors. Supports incremental production and
// consumption. The readable region is [read_pos, write_pos); the writable
// region is [write_pos, capacity).
struct DDualCursorPolicy
{
    static constexpr DBufferCursorModel model =
        DBufferCursorModel::dual;
    static constexpr bool has_read_cursor = true;

    struct cursor_state
    {
        std::size_t m_write_pos;
        std::size_t m_read_pos;
    };

    // init
    //   initializes both cursors to the beginning.
    static constexpr
    cursor_state init() noexcept
    {
        return { 0, 0 };
    }

    // writable
    //   returns the number of bytes available for writing between the write
    // cursor and capacity.
    static constexpr
    std::size_t writable(
        const cursor_state& _state,
        std::size_t         _capacity
    ) noexcept
    {
        return _capacity - _state.m_write_pos;
    }

    // readable
    //   returns the number of unconsumed bytes between the read cursor and the
    // write cursor.
    static constexpr
    std::size_t readable(
        const cursor_state& _state
    ) noexcept
    {
        return _state.m_write_pos - _state.m_read_pos;
    }

    // advance_write
    //   advances the write cursor by _n bytes.
    static D_CONSTEXPR_CPP14
    void advance_write(
        cursor_state& _state,
        std::size_t   _n
    ) noexcept
    {
        _state.m_write_pos += _n;

        return;
    }

    // advance_read
    //   advances the read cursor by _n bytes.
    static D_CONSTEXPR_CPP14
    void advance_read(
        cursor_state& _state,
        std::size_t   _n
    ) noexcept
    {
        _state.m_read_pos += _n;

        return;
    }

    // written
    //   returns the total number of bytes written.
    static constexpr
    std::size_t written(
        const cursor_state& _state
    ) noexcept
    {
        return _state.m_write_pos;
    }

    // consumed
    //   returns the total number of bytes consumed.
    static constexpr
    std::size_t consumed(
        const cursor_state& _state
    ) noexcept
    {
        return _state.m_read_pos;
    }

    // reset
    //   resets both cursors to the beginning without releasing storage.
    static D_CONSTEXPR_CPP14
    void reset(
        cursor_state& _state
    ) noexcept
    {
        _state.m_write_pos = 0;
        _state.m_read_pos  = 0;

        return;
    }

    // compact
    //   shifts unconsumed data to the front of the buffer and resets both
    // cursors accordingly. Returns the number of bytes that were shifted.
    static
    std::size_t compact(
        cursor_state& _state,
        char*         _data
    ) noexcept
    {
        std::size_t pending = readable(_state);

        if ( (pending > 0)       &&
             (_state.m_read_pos > 0) )
        {
            std::memmove(_data,
                         _data + _state.m_read_pos,
                         pending);
        }

        _state.m_read_pos  = 0;
        _state.m_write_pos = pending;

        return pending;
    }
};


//==============================================================================
// 5.  DBufferBase (CRTP)
//==============================================================================
// Provides storage-agnostic cursor arithmetic, state
// predicates, and growth dispatch for any buffer.
//
// The derived class must expose:
//   - char*       storage()           - writable pointer
//   - const char* storage() const     - readable pointer
//   - std::size_t capacity() const    - usable capacity
//   - bool        grow(std::size_t)   - grow usable
//                                       capacity to at
//                                       least N bytes
//
// "Usable capacity" is the number of bytes available for
// content.  The derived class may reserve additional raw
// bytes (e.g. a text buffer reserves +1 for a null
// terminator); DBufferBase does not know or care about
// that distinction.
//
// The derived class owns the memory.  DBufferBase never
// allocates or frees.
//
// A derived class that keeps something after the last written
// byte (a text buffer's null terminator) declares
//   - void        m_on_write()        - called whenever the
//                                       write cursor has moved
// which hides the base's, which does nothing.

template<typename Derived,
         typename GrowthPolicy,
         typename CursorPolicy>
class DBufferBase
{
protected:
    DBufferBase() noexcept
        : m_cursors(CursorPolicy::init())
    {}

    ~DBufferBase() = default;

    // non-copyable by default (derived may override)
    DBufferBase(
        const DBufferBase&
    ) = delete;

    DBufferBase& operator=(
        const DBufferBase&
    ) = delete;

    // movable
    DBufferBase(
        DBufferBase&& _other
    ) noexcept
        : m_cursors(_other.m_cursors)
    {
        CursorPolicy::reset(_other.m_cursors);
    }

    DBufferBase& operator=(
        DBufferBase&& _other
    ) noexcept
    {
        if (this != &_other)
        {
            m_cursors = _other.m_cursors;
            CursorPolicy::reset(_other.m_cursors);
        }

        return *this;
    }

private:
    Derived& m_self()
    {
        return static_cast<Derived&>(*this);
    }

    const Derived& m_self() const
    {
        return static_cast<const Derived&>(*this);
    }

public:
    // --- policy types ---

    using growth_policy = GrowthPolicy;
    using cursor_policy = CursorPolicy;
    using cursor_state  =
        typename CursorPolicy::cursor_state;

    // --- capacity and growth constants ---

    static constexpr DBufferGrowthStrategy growth_strategy =
        GrowthPolicy::strategy;

    static constexpr DBufferCursorModel cursor_model =
        CursorPolicy::model;

    static constexpr bool can_grow =
        GrowthPolicy::can_grow;

    static constexpr bool has_read_cursor =
        CursorPolicy::has_read_cursor;

    // --- state predicates ---

    // empty
    //   returns true if no data has been written, or all written data has been
    // consumed (dual-cursor mode).
    bool empty() const noexcept
    {
        if constexpr (CursorPolicy::has_read_cursor)
        {
            return CursorPolicy::readable(
                       m_cursors) == 0;
        }
        else
        {
            return CursorPolicy::written(
                       m_cursors) == 0;
        }
    }

    // full
    //   returns true if the write cursor has reached capacity and the growth
    // policy does not allow expansion.
    bool full() const noexcept
    {
        return CursorPolicy::writable(
                   m_cursors,
                   m_self().capacity()) == 0
            && !GrowthPolicy::can_grow;
    }

    // size
    //   returns the number of meaningful bytes. Write-only: total bytes
    // written. Dual-cursor: unconsumed bytes (write - read).
    std::size_t size() const noexcept
    {
        if constexpr (CursorPolicy::has_read_cursor)
        {
            return CursorPolicy::readable(m_cursors);
        }
        else
        {
            return CursorPolicy::written(m_cursors);
        }
    }

    // writable
    //   returns the number of bytes that can be written without triggering
    // growth.
    std::size_t writable() const noexcept
    {
        return CursorPolicy::writable(
            m_cursors, m_self().capacity());
    }

    // write_position
    //   returns the current write cursor offset.
    std::size_t write_position() const noexcept
    {
        return CursorPolicy::written(m_cursors);
    }

    // --- write operations ---

    // write
    //   appends _n bytes from _src to the buffer, growing if necessary and
    // permitted. Returns the number of bytes actually written (may be less
    // than _n if the buffer is fixed and full). The bytes may be the buffer's
    // own.
    std::size_t write(
        const void* _src,
        std::size_t _n
    ) noexcept
    {
        if ( (!_src) ||
             (_n == 0) )
        {
            return 0;
        }

        const char* src = static_cast<const char*>(_src);

        // ensure capacity
        if (!m_ensure_writable_from(src, _n))
        {
            // growth failed - write what fits
            _n = CursorPolicy::writable(
                     m_cursors, m_self().capacity());

            if (_n == 0)
            {
                return 0;
            }
        }

        std::memcpy(
            m_self().storage()
                + CursorPolicy::written(m_cursors),
            src,
            _n);

        commit(_n);

        return _n;
    }

    // write_byte
    //   appends a single byte to the buffer, growing if necessary. Returns
    // true on success.
    bool write_byte(
        char _byte
    ) noexcept
    {
        return write(&_byte, 1) == 1;
    }

    // write_fill
    //   appends _n copies of _byte to the buffer. Returns the number of bytes
    // actually written.
    std::size_t write_fill(
        char        _byte,
        std::size_t _n
    ) noexcept
    {
        if (_n == 0)
        {
            return 0;
        }

        if (!ensure_writable(_n))
        {
            _n = CursorPolicy::writable(
                     m_cursors, m_self().capacity());

            if (_n == 0)
            {
                return 0;
            }
        }

        std::memset(
            m_self().storage()
                + CursorPolicy::written(m_cursors),
            static_cast<unsigned char>(_byte),
            _n);

        commit(_n);

        return _n;
    }

    // --- read operations (dual-cursor only) ---

    // read
    //   copies up to _n bytes from the read cursor into _dst and advances the
    // read cursor. Returns the number of bytes actually read. Only available
    // when has_read_cursor is true.
    template<typename CP = CursorPolicy>
    std::enable_if_t<CP::has_read_cursor, std::size_t> read(
        void*       _dst,
        std::size_t _n
    ) noexcept
    {
        if ( (!_dst) || (_n == 0) )
        {
            return 0;
        }

        std::size_t avail =
            CursorPolicy::readable(m_cursors);

        if (_n > avail)
        {
            _n = avail;
        }

        // nothing left, or nothing ever written
        if (_n == 0)
        {
            return 0;
        }

        std::memcpy(
            _dst,
            m_self().storage() + m_cursors.m_read_pos,
            _n);

        CursorPolicy::advance_read(m_cursors, _n);

        return _n;
    }

    // peek
    //   returns a const pointer to the unconsumed data at the read cursor
    // without advancing it. Only available when has_read_cursor is true.
    template<typename CP = CursorPolicy>
    std::enable_if_t<CP::has_read_cursor, const char*> peek() const noexcept
    {
        return m_self().storage() + m_cursors.m_read_pos;
    }

    // read_position
    //   returns the current read cursor offset. Only available when
    // has_read_cursor is true.
    template<typename CP = CursorPolicy>
    std::enable_if_t<CP::has_read_cursor, std::size_t>
    read_position() const noexcept
    {
        return CursorPolicy::consumed(m_cursors);
    }

    // readable
    //   returns the number of unconsumed bytes available for reading. Only
    // available when has_read_cursor is true.
    template<typename CP = CursorPolicy>
    std::enable_if_t<CP::has_read_cursor, std::size_t> readable() const noexcept
    {
        return CursorPolicy::readable(m_cursors);
    }

    // advance
    //   advances the read cursor by _n bytes without copying. Returns the
    // number of bytes actually advanced (clamped to available). Only available
    // when has_read_cursor is true.
    template<typename CP = CursorPolicy>
    std::enable_if_t<CP::has_read_cursor, std::size_t> advance(
        std::size_t _n
    ) noexcept
    {
        std::size_t avail =
            CursorPolicy::readable(m_cursors);

        if (_n > avail)
        {
            _n = avail;
        }

        CursorPolicy::advance_read(m_cursors, _n);

        return _n;
    }

    // compact
    //   shifts unconsumed data to the front, freeing space at the tail for
    // more writes. Returns the number of unconsumed bytes that remain. Only
    // available when has_read_cursor is true.
    template<typename CP = CursorPolicy>
    std::enable_if_t<CP::has_read_cursor, std::size_t> compact() noexcept
    {
        const std::size_t pending = CursorPolicy::compact(
            m_cursors, m_self().storage());

        m_self().m_on_write();

        return pending;
    }

    // --- data access ---

    // write_head
    //   returns a mutable pointer to the current write position. The caller
    // may write directly and then call commit() to advance the cursor.
    char* write_head() noexcept
    {
        return m_self().storage()
            + CursorPolicy::written(m_cursors);
    }

    // commit
    //   advances the write cursor by _n bytes after a direct write to
    // write_head(). The caller must ensure _n <= writable().
    void commit(
        std::size_t _n
    ) noexcept
    {
        CursorPolicy::advance_write(m_cursors, _n);
        m_self().m_on_write();

        return;
    }

    // --- buffer lifecycle ---

    // reset
    //   resets all cursors to zero without releasing storage. The buffer can
    // be reused immediately.
    void reset() noexcept
    {
        CursorPolicy::reset(m_cursors);
        m_self().m_on_write();

        return;
    }

    // clear
    //   resets cursors and zeroes the storage region.
    void clear() noexcept
    {
        CursorPolicy::reset(m_cursors);

        if (m_self().capacity() > 0)
        {
            std::memset(m_self().storage(),
                        0,
                        m_self().capacity());
        }

        return;
    }

    // --- capacity management ---

    // reserve
    //   ensures the buffer has at least _capacity bytes of total storage. Does
    // nothing if capacity is already sufficient. Returns true on success,
    // false if growth is not permitted or fails.
    bool reserve(
        std::size_t _capacity
    ) noexcept
    {
        if (_capacity <= m_self().capacity())
        {
            return true;
        }

        if constexpr (!GrowthPolicy::can_grow)
        {
            return false;
        }
        else
        {
            std::size_t new_cap =
                GrowthPolicy::compute(
                    m_self().capacity(), _capacity);

            return m_self().grow(new_cap);
        }
    }

protected:
    // m_on_write
    //   called whenever the write cursor has moved; a derived class that keeps
    // something after the last written byte hides it with its own.
    void m_on_write() noexcept
    {
        return;
    }

    // m_ensure_writable_from
    //   ensure_writable for bytes about to be copied from _src, which may be
    // the buffer's own: where growing moves them, _src follows them.
    bool m_ensure_writable_from(
        const char*& _src,
        std::size_t  _n
    ) noexcept
    {
        const char* const             data = m_self().storage();
        const std::less<const char*>  before{};
        const bool                    own  =
            ( (data != nullptr)      &&
              (!before(_src, data))  &&
              (before(_src, data + m_self().capacity())) );
        const std::size_t             at   =
            own ? static_cast<std::size_t>(_src - data) : 0;
        const bool                    room = ensure_writable(_n);

        if (own)
        {
            _src = m_self().storage() + at;
        }

        return room;
    }

    // ensure_writable
    //   ensures that at least _n bytes are available for writing, growing the
    // buffer if necessary and permitted. Returns true if the space is
    // available.
    bool ensure_writable(
        std::size_t _n
    ) noexcept
    {
        std::size_t avail =
            CursorPolicy::writable(
                m_cursors, m_self().capacity());

        if (avail >= _n)
        {
            return true;
        }

        if constexpr (!GrowthPolicy::can_grow)
        {
            return false;
        }
        else
        {
            // more than a std::size_t can count
            if (_n > ((std::numeric_limits<std::size_t>::max)() -
                      CursorPolicy::written(m_cursors)))
            {
                return false;
            }

            std::size_t needed =
                CursorPolicy::written(m_cursors) + _n;

            std::size_t new_cap =
                GrowthPolicy::compute(
                    m_self().capacity(), needed);

            return m_self().grow(new_cap);
        }
    }

    // --- cursor state ---
    cursor_state m_cursors;
};


//==============================================================================
// 6.  GROWTH POLICY SELECTION
//==============================================================================
// Compile-time selection of growth policy by enum value.

// forward declarations
template<DBufferGrowthStrategy Strategy>
struct select_growth_policy;

template<>
struct select_growth_policy<DBufferGrowthStrategy::none>
{
    using type = DFixedGrowthPolicy;
};

template<>
struct select_growth_policy<DBufferGrowthStrategy::linear>
{
    using type = DLinearGrowthPolicy<>;
};

template<>
struct select_growth_policy<DBufferGrowthStrategy::exponential>
{
    using type = DExponentialGrowthPolicy;
};

template<>
struct select_growth_policy<DBufferGrowthStrategy::page_aligned>
{
    using type = DPageGrowthPolicy<>;
};

// select_growth_policy_t
//   type: the carrier of select_growth_policy - its `::type`, for use where a
// type rather than a value is wanted.
template<DBufferGrowthStrategy Strategy>
using select_growth_policy_t =
    typename select_growth_policy<Strategy>::type;


//==============================================================================
// 7.  CURSOR POLICY SELECTION
//==============================================================================
// Compile-time selection of cursor policy by enum value.

// forward declarations
template<DBufferCursorModel Model>
struct select_cursor_policy;

template<>
struct select_cursor_policy<DBufferCursorModel::write_only>
{
    using type = DWriteOnlyCursorPolicy;
};

template<>
struct select_cursor_policy<DBufferCursorModel::dual>
{
    using type = DDualCursorPolicy;
};

// select_cursor_policy_t
//   type: the carrier of select_cursor_policy - its `::type`, for use where a
// type rather than a value is wanted.
template<DBufferCursorModel Model>
using select_cursor_policy_t = typename select_cursor_policy<Model>::type;


//==============================================================================
// 8.  DEFAULT POLICY ALIASES
//==============================================================================
// Sensible defaults: exponential growth with dual cursors.
// These can be used as default template arguments by
// concrete buffer implementations.

using DDefaultGrowthPolicy = DExponentialGrowthPolicy;

using DDefaultCursorPolicy = DDualCursorPolicy;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_BUFFER_HPP
