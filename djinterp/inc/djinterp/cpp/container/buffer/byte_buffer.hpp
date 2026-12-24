/*******************************************************************************
* djinterp [container]                                           byte_buffer.hpp
*
* DByteBuffer: a growable byte buffer that is an encode sink.
*   A byte buffer is a growable, staged accumulator for raw binary data - the
* exact counterpart of text_buffer.hpp on the binary side. Where a text buffer
* bridges DBufferBase to the text layer (to_text, c_str, ostream), a byte buffer
* bridges DBufferBase to the serialization layer (encode.hpp / decode.hpp).
*   Two identities, held at once (containers.tex, Serialization):
*     A container of bytes. Its value type is `byte`, and it satisfies the
*       intrinsic container axes - a runtime-lived, dynamically-stored,
*       read-write sequence (positions matter, duplicates allowed) whose element
*       is a flat leaf. It exposes the full structural protocol: begin/end,
*       value_type, data, size, capacity, operator[], at, front/back, iterators.
*     The medium B*. A byte buffer is the "flat run of bits ... grouped into
*       bytes" a value is folded into and later read back from. It is therefore
*       a valid encode sink (it exposes `push_back(byte)`, the sole requirement
*       encode.hpp places on a sink), so `encode_into(buf, v)` and
*       `encode_container_into(buf, c)` append directly into it; and it yields a
*       DByteReader (`reader()`) that drives the decoder.
*   The buffer keeps no null terminator (unlike text_buffer): binary data is
* opaque and self-measured by size(), so raw capacity and usable capacity
* coincide. This keeps grow() and the accessors simpler than the text case.
*   Growth and cursor policies are inherited from buffer.hpp via DBufferBase.
* The default configuration is exponential growth with a write-only cursor - the
* "encode, then hand off / extract" workflow, matching text_buffer's default. A
* producer/consumer configuration (encode in, decode out) is the `DByteStream`
* alias below, or any instantiation with DDualCursorPolicy; the read-cursor
* operations (get<T>, advance, ...) light up only then.
*   Serialization contract:
*     put<T>(v)             - encode a leaf value into the buffer (this is a
*                             sink, so `encode_into(*this, v)` appends it).
*                             Transparently lifts to whole-container encoding
*                             when container_encode.hpp is also in scope, since
*                             it is a template call on `encode_into`.
*     get<T>()              - decode a leaf value from the read cursor,
*                             advancing it on success (dual-cursor only).
*     reader()              - a detached DByteReader over the readable region;
*                             the general decode entry (pair with the container
*                             decoder for nested shapes).
*     to_byte_string()      - the readable region as a DByteString (the model's
*                             B* as a value); `bytes()` is an alias.
*     stream_to(buf, cap)   - copy up to `cap` bytes out without consuming.
*     take()                - to_byte_string() followed by reset() (a drain).
*   Trait satisfaction:
*     is_iterable_container_v      -  yes (begin/end, value_type)
*     has_data_accessor_v          -  yes (data)
*     has_size_accessor_v          -  yes (size)
*     has_capacity_accessor_v      -  yes (capacity)
*     has_push_back_v              -  yes (push_back)
*     has_clear_v                  -  yes (clear)
*     is_ostream_insertable_v      -  yes (operator<<, raw bytes)
*     value is a leaf: is_leaf_encodable_v<byte>       -> true
*                      is_leaf_decodable_v<byte>       -> true
*     whole buffer:    is_encodable_container_v        -> true
*                        (iterable container of a leaf; encodes as a
*                         length prefix followed by its bytes, exactly as a
*                         std::vector<byte> does - container_encode.hpp)
*   Dependencies:
*     djinterp.hpp    - namespace macros, clean_t, feature macros
*     buffer.hpp      - DBufferBase (CRTP), growth/cursor policies
*     encode.hpp      - byte, DByteString, encode_into (sink), enc length type
*     decode.hpp      - DByteReader, DDecodeResult, decode<T>
*
* HOW TO USE
* ----------
*   Include it and put<T>(v) leaf values in (or encode_into it), read them back
* with get<T>() on a DByteStream, hand reader() to the decoder, and take the
* bytes with to_byte_string() or take().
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
* path:      /inc/djinterp/cpp/container/buffer/byte_buffer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.18
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  byte_buffer CLASS
    -----------------
    1.  Type Aliases and CRTP Contract
    2.  Construction and Destruction
    3.  Move and Copy
    4.  Byte Append Operations
    5.  Serialization Contract (put / get / reader)
    6.  Byte Extraction
    7.  Container Protocol
    8.  Ostream Integration
2.  FACTORY FUNCTIONS AND ALIASES
    -----------------------------
3.  COMPARISON AND HASHING
    ----------------------
*/

#ifndef DJINTERP_CONTAINER_BUFFER_BYTE_BUFFER_HPP
#define DJINTERP_CONTAINER_BUFFER_BYTE_BUFFER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"            // D_ENV_LANG_*
#include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::min
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <cstring>      // std::memcpy, std::memset
#include <functional>   // std::hash
#include <iterator>     // std::reverse_iterator
#include <limits>       // std::numeric_limits
#include <new>          // std::nothrow
#include <ostream>      // std::ostream
#include <cstdlib>      // std::abort
#include <stdexcept>    // std::out_of_range
#include <string_view>  // std::string_view, its comparison and hash
#include <type_traits>  // std::enable_if, std::enable_if_t
// djinterp
#include "../../djinterp.hpp"       // framework root
#include "../../binary/encode.hpp"  // DByte, DByteString, encode_into,
                                    // DEncodeLengthType
#include "../../binary/decode.hpp"  // DByteReader, DDecodeResult, decode<T>
#include "../container_failure.hpp"  // container_fail_alloc
#include "./buffer.hpp"             // DDefaultGrowthPolicy, DBufferBase

// the library's feature macros come with the framework root
#if ( D_ENV_LANG_IS_CPP20_OR_HIGHER &&                                         \
      D_ENV_CPP_FEATURE_STL_THREE_WAY_COMPARISON )
    #include <compare>  // std::strong_ordering
#endif


NS_DJINTERP


//==============================================================================
// 1.  byte_buffer CLASS
//==============================================================================

template<typename GrowthPolicy = DDefaultGrowthPolicy,
         typename CursorPolicy = DWriteOnlyCursorPolicy>
class DByteBuffer : public DBufferBase<DByteBuffer<GrowthPolicy,
                                                   CursorPolicy>,
                                       GrowthPolicy,
                                       CursorPolicy>
{
private:
    using base_type = DBufferBase<DByteBuffer<GrowthPolicy, CursorPolicy>,
                                  GrowthPolicy,
                                  CursorPolicy>;

    // DBufferBase accesses storage()/capacity()/grow()
    friend base_type;

public:

    // 1.1    Type Aliases and CRTP Contract
    //--------------------------------------------------------------------------
    // The element is `byte` (encode.hpp's octet, an unsigned char); storage
    // beneath is char (DBufferBase's medium), reinterpreted at the boundary -
    // char and unsigned char alias each other, so this is well-defined.

    using value_type             = DByte;
    using size_type              = std::size_t;
    using difference_type        = std::ptrdiff_t;
    using reference              = DByte&;
    using const_reference        = const DByte&;
    using pointer                = DByte*;
    using const_pointer          = const DByte*;
    using iterator               = DByte*;
    using const_iterator         = const DByte*;
    using reverse_iterator       = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    // 1.2    Construction and Destruction
    //--------------------------------------------------------------------------
    // default constructor
    //   creates an empty byte buffer with no allocation. The first append
    // triggers the growth policy.
    DByteBuffer() noexcept
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {}

    // capacity constructor
    //   creates an empty byte buffer pre-allocated to hold at least
    // _initial_capacity bytes.
    explicit
    DByteBuffer(
        size_type _initial_capacity
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        if (_initial_capacity > 0)
        {
            m_allocate(_initial_capacity);
        }
    }

    // raw-range constructor
    //   creates a byte buffer initialized with _len bytes copied from _data.
    DByteBuffer(
        const DByte* _data,
        size_type   _len
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        if (_data)
        {
            m_start_with(_data, _len);
        }
    }

    // DByteString constructor
    //   creates a byte buffer initialized from a DByteString (the medium B* as
    // a value).
    explicit
    DByteBuffer(
        const DByteString& _bytes
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        m_start_with(_bytes.data(), _bytes.size());
    }

    // destructor
    ~DByteBuffer() noexcept
    {
        if (m_data)
        {
            delete[] m_data;
            m_data = nullptr;
        }
    }

    // 1.3    Move and Copy
    //--------------------------------------------------------------------------
    // move constructor
    DByteBuffer(
        DByteBuffer&& _other
    ) noexcept
        : base_type(static_cast<base_type&&>(_other)),
          m_data(_other.m_data),
          m_capacity(_other.m_capacity)
    {
        _other.m_data     = nullptr;
        _other.m_capacity = 0;
    }

    // move assignment
    DByteBuffer& operator=(
        DByteBuffer&& _other
    ) noexcept
    {
        if (this != &_other)
        {
            // free existing storage
            if (m_data)
            {
                delete[] m_data;
            }

            // move base cursor state
            base_type::operator=(
                static_cast<base_type&&>(_other));

            // take ownership
            m_data     = _other.m_data;
            m_capacity = _other.m_capacity;

            _other.m_data     = nullptr;
            _other.m_capacity = 0;
        }

        return *this;
    }

    // copy constructor
    //   deep-copies the readable region of _other to the front of fresh
    // storage (a copy compacts, dropping any already-consumed prefix in
    // dual-cursor mode).
    DByteBuffer(
        const DByteBuffer& _other
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        m_copy(_other);
    }

    // copy assignment
    DByteBuffer& operator=(
        const DByteBuffer& _other
    )
    {
        if (this != &_other)
        {
            this->reset();
            m_copy(_other);
        }

        return *this;
    }

    // 1.4    Byte Append Operations
    //--------------------------------------------------------------------------
    // All appends grow the buffer if necessary and permitted,
    // and return the number of bytes actually appended (which
    // may be short of the request on a fixed, full buffer).

    // append (raw range)
    //   appends _len bytes from _data.
    size_type append(
        const DByte* _data,
        size_type    _len
    ) noexcept
    {
        return this->write(_data, _len);
    }

    // append (DByteString)
    //   appends the contents of a DByteString.
    size_type append(
        const DByteString& _bytes
    ) noexcept
    {
        return append(_bytes.data(), _bytes.size());
    }

    // append (single byte)
    //   appends one byte. Returns 1 on success, 0 on failure.
    size_type append(
        DByte _b
    ) noexcept
    {
        return append(&_b, 1);
    }

    // append (another byte_buffer)
    //   appends the readable region of _other, which may be this buffer.
    size_type append(
        const DByteBuffer& _other
    )
    {
        return append(_other.data(), _other.size());
    }

    // append_fill
    //   appends _count copies of _b. Returns the number of bytes actually
    // appended.
    size_type append_fill(
        DByte     _b,
        size_type _count
    ) noexcept
    {
        return this->write_fill(static_cast<char>(_b), _count);
    }

    // push_back
    //   appends one byte. This is the customization point encode.hpp's sink
    // probe looks for (has_push_back_byte), so a byte_buffer is a valid ENCODE
    // SINK.
    void push_back(
        DByte _b
    ) noexcept
    {
        append(&_b, 1);

        return;
    }

    // 1.5    Serialization Contract (put / get / reader)
    //--------------------------------------------------------------------------
    // The bridge to the binary layer.  put<T>/get<T> are the
    // convenience for LEAF values (the built-in scalar leaves
    // and any type with a member encode_into / static decode);
    // whole-container serialization composes on top through the
    // sink (encode_container_into) and reader() entry points.

    // put
    //   encodes a leaf value into the buffer and returns *this for chaining.
    // Because the buffer is a sink, this is exactly encode.hpp's enc_tau
    // writing into it; it lifts to container encoding automatically when
    // container_encode.hpp is in scope, since the call resolves encode_into
    // anew at instantiation.
    template<typename Type>
    DByteBuffer& put(
        const Type& _value
    )
    {
        encode_into(*this, _value);

        return *this;
    }

    // reader
    //   returns a detached DByteReader over the readable region. It does NOT
    // advance this buffer's cursor; the buffer must outlive the reader and
    // must not reallocate (append/grow) while the reader is in use. This is
    // the general decode entry - pair it with the container decoder for nested
    // shapes.
    DByteReader reader() const noexcept
    {
        return DByteReader(this->data(), this->size());
    }

    // get
    //   decodes one leaf value of Type from the read cursor. On SUCCESS the
    // read cursor advances past the consumed bytes; on failure the cursor is
    // left unchanged so the caller may inspect or retry.
    // Available only under a cursor policy with a read cursor
    // (DDualCursorPolicy).
    template<typename Type,
             typename CP = CursorPolicy>
    std::enable_if_t<CP::has_read_cursor, DDecodeResult<clean_t<Type>>> get()
    {
        DByteReader _rd(this->data(), this->size());

        const size_type _before = _rd.remaining();

        DDecodeResult<clean_t<Type>> _result =
            decode<Type>(_rd);

        if (_result.m_ok)
        {
            const size_type _consumed = _before - _rd.remaining();

            this->advance(_consumed);
        }

        return _result;
    }

    // 1.6    Byte Extraction
    //--------------------------------------------------------------------------
    // to_byte_string
    //   returns the readable region as a DByteString - the model's medium B*
    // materialized as a value.
    DByteString to_byte_string() const
    {
        if (this->size() == 0)
        {
            return DByteString();
        }

        const DByte* _p = this->data();

        return DByteString(_p, _p + this->size());
    }

    // bytes
    //   alias for to_byte_string().
    DByteString bytes() const
    {
        return to_byte_string();
    }

    // stream_to
    //   copies as many bytes as fit into _buf (up to _cap bytes) and returns
    // the number copied. Does not advance any cursor.
    std::size_t stream_to(
        DByte*      _buf,
        std::size_t _cap
    ) const noexcept
    {
        if ( (!_buf) || (_cap == 0) )
        {
            return 0;
        }

        std::size_t _n = (std::min)(this->size(), _cap);

        std::memcpy(_buf, this->data(), _n);

        return _n;
    }

    // take
    //   returns the readable region as a DByteString and then resets the
    // buffer to empty (storage retained) - a drain, fitting the buffer's
    // write-then-consume temporality. This is a copy followed by reset(), not
    // a cheap move: the underlying storage is a raw byte array, not a
    // DByteString.
    DByteString take()
    {
        DByteString _out = to_byte_string();

        this->reset();

        return _out;
    }

    // 1.7    Container Protocol
    //--------------------------------------------------------------------------
    // The structural interface detected by container_traits.hpp:
    // iterators, positional access, size, capacity, data.  All
    // accessors operate over the readable content region, which
    // differs by cursor model:
    //   write_only: [0, write_pos)
    //   dual:       [read_pos, write_pos)

    // --- iteration ---

    iterator begin() noexcept
    {
        return m_content_begin_mut();
    }

    iterator end() noexcept
    {
        return m_data
            ? reinterpret_cast<DByte*>(m_data) + this->write_position()
            : nullptr;
    }

    const_iterator begin() const noexcept
    {
        return m_content_begin();
    }

    const_iterator end() const noexcept
    {
        return m_data
            ? reinterpret_cast<const DByte*>(m_data) + this->write_position()
            : nullptr;
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    // --- reverse iteration ---

    reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    const_reverse_iterator crend() const noexcept
    {
        return rend();
    }

    // --- positional access --- Indices are relative to the start of the
    // readable region (operator[](0) is the first unconsumed byte in dual
    // mode).

    reference operator[](
        size_type _pos
    ) noexcept
    {
        return m_content_begin_mut()[_pos];
    }

    const_reference operator[](
        size_type _pos
    ) const noexcept
    {
        return m_content_begin()[_pos];
    }

    reference at(
        size_type _pos
    )
    {
        if (_pos >= this->size())
        {
            m_out_of_range("byte_buffer::at: index out of range");
        }

        return m_content_begin_mut()[_pos];
    }

    const_reference at(
        size_type _pos
    ) const
    {
        if (_pos >= this->size())
        {
            m_out_of_range("byte_buffer::at: index out of range");
        }

        return m_content_begin()[_pos];
    }

    reference front() noexcept
    {
        return *m_content_begin_mut();
    }

    const_reference front() const noexcept
    {
        return *m_content_begin();
    }

    reference back() noexcept
    {
        return reinterpret_cast<DByte*>(
            m_data)[this->write_position() - 1];
    }

    const_reference back() const noexcept
    {
        return reinterpret_cast<const DByte*>(
            m_data)[this->write_position() - 1];
    }

    // --- data access --- data() returns a pointer to the start of the
    // readable content region, consistent with begin() and size().

    const DByte* data() const noexcept
    {
        return m_content_begin();
    }

    DByte* data() noexcept
    {
        return m_content_begin_mut();
    }

    // capacity
    //   usable capacity in bytes. For a byte buffer there is no reserved
    // terminator, so this is the full allocation. Public: also the CRTP
    // capacity() DBufferBase queries.
    size_type capacity() const noexcept
    {
        return m_capacity;
    }

    size_type max_size() const noexcept
    {
        return (std::numeric_limits<size_type>::max)();
    }

    // clear
    //   resets the buffer to empty and zeroes storage. Satisfies has_clear_v.
    void clear() noexcept
    {
        base_type::clear();

        return;
    }

    // swap
    //   exchanges contents with another byte_buffer.
    void swap(
        DByteBuffer& _other
    ) noexcept
    {
        if (this == &_other)
        {
            return;
        }

        // swap cursor state
        auto      _tmp_cursors = this->m_cursors;
        this->m_cursors        = _other.m_cursors;
        _other.m_cursors       = _tmp_cursors;

        // swap storage
        char*     _tmp_data = m_data;
        size_type _tmp_cap  = m_capacity;

        m_data            = _other.m_data;
        m_capacity        = _other.m_capacity;

        _other.m_data     = _tmp_data;
        _other.m_capacity = _tmp_cap;

        return;
    }

    // 1.8    Ostream Integration
    //--------------------------------------------------------------------------
    // Satisfies is_ostream_insertable_v via a friend operator<<.
    // The readable region is written as RAW BYTES; intended for
    // binary ostreams (a text stream will see arbitrary octets).

    template<typename GP, typename CP>
    friend std::ostream&
    operator<<(std::ostream&                _os,
               const DByteBuffer<GP, CP>& _buf);

private:
    // --- CRTP contract (accessed by DBufferBase) ---

    char* storage() noexcept
    {
        return m_data;
    }

    const char* storage() const noexcept
    {
        return m_data;
    }

    // --- content region helpers --- Start of the readable content region, as
    // a byte pointer.
    //   write_only: m_data
    //   dual: m_data + read_pos

    const DByte* m_content_begin() const noexcept
    {
        if (!m_data)
        {
            return nullptr;
        }

        if constexpr (CursorPolicy::has_read_cursor)
        {
            return reinterpret_cast<const DByte*>(
                m_data + this->m_cursors.m_read_pos);
        }
        else
        {
            return reinterpret_cast<const DByte*>(m_data);
        }
    }

    DByte* m_content_begin_mut() noexcept
    {
        if (!m_data)
        {
            return nullptr;
        }

        if constexpr (CursorPolicy::has_read_cursor)
        {
            return reinterpret_cast<DByte*>(
                m_data + this->m_cursors.m_read_pos);
        }
        else
        {
            return reinterpret_cast<DByte*>(m_data);
        }
    }

    // out_of_range_
    //   throws std::out_of_range where the build has exceptions, and aborts
    // where it has none, as the standard library's own at() does: clang
    // rejects a throw without exceptions even in a template no one
    // instantiates (decision 136 of the register).
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    [[noreturn]] static
    void m_out_of_range(
        const char* _what
    )
    {
        throw std::out_of_range(_what);
    }
#else
    [[noreturn]] static
    void m_out_of_range(
        const char*
    )
    {
        std::abort();
    }
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    // m_allocate
    //   grow, for a constructor or a copy, which has no other way to say that
    // the memory was not there.
    void m_allocate(
        size_type _new_capacity
    )
    {
        if (!grow(_new_capacity))
        {
            internal::container_fail_alloc();
        }

        return;
    }

    // m_start_with
    //   a new buffer's first bytes. A buffer that can grow gets the capacity
    // its policy gives; one that cannot, room for the bytes.
    void m_start_with(
        const DByte* _data,
        size_type    _len
    )
    {
        if (_len == 0)
        {
            return;
        }

        m_allocate(GrowthPolicy::can_grow ?
                   GrowthPolicy::compute(0, _len) : _len);
        this->write(_data, _len);

        return;
    }

    // m_copy
    //   another buffer's unread bytes into this one, which is empty.
    void m_copy(
        const DByteBuffer& _other
    )
    {
        m_allocate(GrowthPolicy::can_grow ?
                   _other.size() : _other.capacity());
        this->write(_other.data(), _other.size());

        return;
    }

    // grow
    //   reallocates so that usable capacity is at least _new_capacity bytes.
    // No terminator is reserved (binary data is self-measured), so the
    // allocation is exactly _new_capacity. Preserves the written region [0,
    // write_pos) so both cursors remain valid. Returns true on success.
    bool grow(
        size_type _new_capacity
    ) noexcept
    {
        // already have enough
        if (_new_capacity <= m_capacity)
        {
            return true;
        }

        // nothrow: a failed allocation returns null with or without
        // exceptions, where a catch needed them (decision 130)
        char* _new_data = new (std::nothrow) char[_new_capacity];

        // the buffer is left as it was
        if (_new_data == nullptr)
        {
            return false;
        }

        // copy the written high-water region, preserving the
        // meaning of both the read and write cursors
        if (m_data)
        {
            size_type _copy_len = this->write_position();

            if (_copy_len > _new_capacity)
            {
                _copy_len = _new_capacity;
            }

            std::memcpy(_new_data, m_data, _copy_len);

            delete[] m_data;
        }

        m_data     = _new_data;
        m_capacity = _new_capacity;

        return true;
    }

    // --- private data members ---
    char*     m_data;
    size_type m_capacity;
};

// --- ostream operator (out-of-class definition) ---

template<typename GP, typename CP>
std::ostream& operator<<(
    std::ostream&              _os,
    const DByteBuffer<GP, CP>& _buf
)
{
    if (_buf.size() > 0)
    {
        _os.write(
            reinterpret_cast<const char*>(_buf.data()),
            static_cast<std::streamsize>(_buf.size()));
    }

    return _os;
}


//==============================================================================
// 2.  FACTORY FUNCTIONS AND ALIASES
//==============================================================================

// DByteStream
//   alias: a byte_buffer configured for the producer/consumer (encode-in,
// decode-out) workflow - exponential growth with a dual cursor, so
// get<T>()/advance()/peek() and the incremental read protocol are available.
using DByteStream = DByteBuffer<DDefaultGrowthPolicy,
                                DDualCursorPolicy>;

// make_byte_buffer
//   creates a byte_buffer with default policies and the specified initial
// capacity.
inline
DByteBuffer<>
make_byte_buffer(
    std::size_t _capacity = 0
)
{
    return DByteBuffer<>(_capacity);
}

// make_byte_buffer (from a DByteString)
//   creates a byte_buffer initialized with a copy of _bytes.
inline
DByteBuffer<>
make_byte_buffer(
    const DByteString& _bytes
)
{
    return DByteBuffer<>(_bytes);
}

// make_byte_buffer (from a raw range)
//   creates a byte_buffer initialized with _len bytes from _data.
inline
DByteBuffer<>
make_byte_buffer(
    const DByte* _data,
    std::size_t  _len
)
{
    return DByteBuffer<>(_data, _len);
}

// make_fixed_byte_buffer
//   creates a byte_buffer with fixed (non-growable) storage of the specified
// capacity.
inline
DByteBuffer<DFixedGrowthPolicy>
make_fixed_byte_buffer(
    std::size_t _capacity
)
{
    return DByteBuffer<DFixedGrowthPolicy>(_capacity);
}


//==============================================================================
// 3.  COMPARISON AND HASHING
//==============================================================================
//   A buffer is its bytes here, from the read position on, as size() counts
// them: its capacity, its policies and what it holds in reserve make no
// difference.

NS_INTERNAL

    /**
     * @brief A byte buffer's bytes as characters, which std compares and
     *        hashes as unsigned values.
     *
     * @param[in] _buffer  the buffer.
     * @return a view of its bytes.
     */
    template<typename Buffer>
    std::string_view
    byte_buffer_text(
        const Buffer& _buffer
    ) noexcept
    {
        return std::string_view(
            reinterpret_cast<const char*>(_buffer.data()),
            _buffer.size());
    }

NS_END  // internal

// operator==
//   function: whether two buffers hold the same bytes.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator==(
    const DByteBuffer<GrowthA, CursorA>& _a,
    const DByteBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return (internal::byte_buffer_text(_a) ==
            internal::byte_buffer_text(_b));
}

#if ( D_ENV_LANG_IS_CPP20_OR_HIGHER &&                                         \
      D_ENV_CPP_FEATURE_STL_THREE_WAY_COMPARISON )
// operator<=>
//   function: the order of two buffers' bytes, as unsigned values, the shorter
// first where one begins the other.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
std::strong_ordering
operator<=>(
    const DByteBuffer<GrowthA, CursorA>& _a,
    const DByteBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return (internal::byte_buffer_text(_a) <=>
            internal::byte_buffer_text(_b));
}
#else
// operator!=
//   function: whether the two differ.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator!=(
    const DByteBuffer<GrowthA, CursorA>& _a,
    const DByteBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return !(_a == _b);
}

// operator<, operator>, operator<=, operator>=
//   function: the order of two buffers' bytes, as unsigned values, the shorter
// first where one begins the other.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator<(
    const DByteBuffer<GrowthA, CursorA>& _a,
    const DByteBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return (internal::byte_buffer_text(_a) <
            internal::byte_buffer_text(_b));
}

template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator>(
    const DByteBuffer<GrowthA, CursorA>& _a,
    const DByteBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return (_b < _a);
}

template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator<=(
    const DByteBuffer<GrowthA, CursorA>& _a,
    const DByteBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return !(_b < _a);
}

template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator>=(
    const DByteBuffer<GrowthA, CursorA>& _a,
    const DByteBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return !(_a < _b);
}
#endif  // the three-way comparison

NS_END  // djinterp

namespace std
{

    // std::hash<djinterp::DByteBuffer<Growth, Cursor>>
    //   struct: a buffer's hash, its bytes' as characters, so that a buffer can
    // key an unordered container.
    template<typename Growth,
             typename Cursor>
    struct hash< ::djinterp::DByteBuffer<Growth, Cursor> >
    {
        /**
         * @brief Hashes a buffer's bytes.
         *
         * @param[in] _buffer  the buffer.
         * @return the hash std::hash<std::string_view> gives its bytes.
         */
        std::size_t operator()(
            const ::djinterp::DByteBuffer<Growth, Cursor>& _buffer
        ) const noexcept
        {
            return hash<string_view>()(
                ::djinterp::internal::byte_buffer_text(_buffer));
        }
    };

}  // std

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_BUFFER_BYTE_BUFFER_HPP
