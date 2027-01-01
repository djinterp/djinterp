/*******************************************************************************
* djinterp [container]                                           text_buffer.hpp
*
* DTextBuffer: a growable, null-terminated text accumulator.
*   A text buffer is a growable, staged accumulator for character data. It
* satisfies the canonical text contract defined by container_text_traits.hpp:
*     text:    std::string to_text() const
*     stream:  std::size_t stream_to(char* _buf, std::size_t _cap) const
* and additionally provides to_string(), operator<<(ostream), c_str(), and the
* full container iteration protocol (begin/end, value_type, data, size,
* capacity, etc.).
*   The buffer always maintains a null terminator after the last written byte.
* The null is not counted in size() but is always present in storage, making
* c_str() a const O(1) operation.
*   Text-specific operations include string and character append, line-oriented
* append, formatted append (printf-style), and delimiter-based joining.
*   Growth and cursor policies are inherited from buffer.hpp via DBufferBase.
* The default configuration is exponential growth with a write-only cursor,
* which suits the typical "accumulate then consume" text workflow.
*   Trait satisfaction:
*     has_to_text_method_v    - yes (to_text)
*     has_stream_to_method_v  - yes (stream_to)
*     has_to_string_method_v  - yes (to_string)
*     is_ostream_insertable_v - yes (operator<<)
*     has_data_accessor_v     - yes (data)
*     has_size_accessor_v     - yes (max_size)
*     has_capacity_accessor_v - yes (capacity)
*     is_iterable_container_v - yes (begin/end)
*     has_push_back_v         - yes (push_back)
*     has_clear_v             - yes (clear)
*     container_text_strategy_v   -> DTextStrategy::native
*     container_stream_strategy_v -> DStreamStrategy::native
*
* HOW TO USE
* ----------
*   Include it and append strings, characters, lines, formatted text or joined
* ranges, then read it with to_text(), c_str(), stream_to or operator<<.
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
* path:      /inc/djinterp/cpp/container/buffer/text_buffer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.29
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  text_buffer CLASS
    -----------------
    1.  Type Aliases and CRTP Contract
    2.  Construction and Destruction
    3.  Move and Copy
    4.  Text Append Operations
    5.  Formatted Append
    6.  Canonical Text Contract
    7.  String Extraction
    8.  Container Protocol
    9.  Ostream Integration
2.  FACTORY FUNCTIONS
    -----------------
3.  COMPARISON AND HASHING
    ----------------------
*/

#ifndef DJINTERP_CONTAINER_BUFFER_TEXT_BUFFER_HPP
#define DJINTERP_CONTAINER_BUFFER_TEXT_BUFFER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"            // D_ENV_LANG_*
#include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::min
#include <cstdarg>     // va_list, va_start, va_copy, va_end
#include <cstddef>     // std::size_t, std::ptrdiff_t
#include <cstdio>      // std::vsnprintf
#include <cstdlib>     // std::abort
#include <cstring>     // std::memcpy, std::strlen
#include <functional>  // std::hash
#include <ios>         // std::streamsize
#include <iterator>    // std::reverse_iterator
#include <limits>      // std::numeric_limits
#include <new>         // std::nothrow
#include <ostream>     // std::ostream
#include <stdexcept>   // std::out_of_range
#include <string>      // std::string
// djinterp
#include "../../djinterp.hpp"        // framework root
#include "../container_failure.hpp"  // container_fail_alloc
#include "buffer.hpp"                // DBufferBase, DDefaultGrowthPolicy

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <string_view>  // std::string_view
#endif
#if ( D_ENV_LANG_IS_CPP20_OR_HIGHER &&                                         \
      D_ENV_CPP_FEATURE_STL_THREE_WAY_COMPARISON )
    // std
    #include <compare>  // std::strong_ordering
#endif


// D_ATTRIBUTE_FORMAT_PRINTF
//   attribute: enables compiler format-string checking for printf-style
// functions. _fmt_idx is the 1-based index of the format string parameter;
// _va_idx is the 1-based index of the first variadic argument.
#if defined(__GNUC__) || defined(__clang__)
    #define D_ATTRIBUTE_FORMAT_PRINTF(_fmt_idx, _va_idx) \
        __attribute__((format(printf, _fmt_idx, _va_idx)))
#else
    #define D_ATTRIBUTE_FORMAT_PRINTF(_fmt_idx, _va_idx)
#endif

NS_DJINTERP
NS_CONTAINER


//==============================================================================
// 1.  text_buffer CLASS
//==============================================================================

template<typename GrowthPolicy = DDefaultGrowthPolicy,
         typename CursorPolicy = DWriteOnlyCursorPolicy>
class DTextBuffer
    : public DBufferBase<
          DTextBuffer<GrowthPolicy, CursorPolicy>,
          GrowthPolicy,
          CursorPolicy>
{
private:
    using base_type = DBufferBase<
        DTextBuffer<GrowthPolicy, CursorPolicy>,
        GrowthPolicy,
        CursorPolicy>;

    // DBufferBase accesses storage()/capacity()/grow()
    friend base_type;

public:

    // 1.1    Type Aliases and CRTP Contract
    //--------------------------------------------------------------------------
    using value_type      = char;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = char&;
    using const_reference = const char&;
    using pointer         = char*;
    using const_pointer   = const char*;
    using iterator        = char*;
    using const_iterator  = const char*;
    using reverse_iterator =
        std::reverse_iterator<iterator>;
    using const_reverse_iterator =
        std::reverse_iterator<const_iterator>;

    // 1.2    Construction and Destruction
    //--------------------------------------------------------------------------
    // default constructor
    //   creates an empty text buffer with no allocation. The first append
    // triggers the growth policy.
    DTextBuffer() noexcept
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {}

    // capacity constructor
    //   creates an empty text buffer pre-allocated to hold at least
    // _initial_capacity bytes of text content (plus the null terminator).
    explicit
    DTextBuffer(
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

    // string constructor
    //   creates a text buffer initialized with a copy of the provided C string.
    explicit
    DTextBuffer(
        const char* _str
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        if (_str)
        {
            m_start_with(_str,
                         std::strlen(_str));
        }
    }

    // string + length constructor
    //   creates a text buffer initialized with _len bytes copied from _str.
    // _str need not be null-terminated.
    DTextBuffer(
        const char* _str,
        size_type   _len
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        if (_str)
        {
            m_start_with(_str,
                         _len);
        }
    }

    // std::string constructor
    //   creates a text buffer initialized from a string.
    explicit
    DTextBuffer(
        const std::string& _str
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        m_start_with(_str.data(),
                     _str.size());
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // string_view constructor
    //   creates a text buffer initialized from a string_view.
    explicit
    DTextBuffer(
        std::string_view _sv
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        m_start_with(_sv.data(),
                     _sv.size());
    }
#endif  // C++17

    // destructor
    ~DTextBuffer() noexcept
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
    DTextBuffer(
        DTextBuffer&& _other
    ) noexcept
        : base_type(static_cast<base_type&&>(_other)),
          m_data(_other.m_data),
          m_capacity(_other.m_capacity)
    {
        _other.m_data     = nullptr;
        _other.m_capacity = 0;
    }

    // move assignment
    DTextBuffer& operator=(
        DTextBuffer&& _other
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
    //   the text not yet read, at the start of a buffer of its own. A buffer
    // that cannot grow gives its copy its whole capacity.
    DTextBuffer(
        const DTextBuffer& _other
    )
        : base_type(),
          m_data(nullptr),
          m_capacity(0)
    {
        m_copy(_other);
    }

    // copy assignment
    DTextBuffer& operator=(
        const DTextBuffer& _other
    )
    {
        if (this != &_other)
        {
            this->reset();
            m_copy(_other);
        }

        return *this;
    }

    // 1.4    Text Append Operations
    //--------------------------------------------------------------------------
    // Every operation, the base's too, maintains the null terminator
    // invariant: storage()[write_position()] == '\0'
    // (m_on_write).  The null byte is not counted in size().

    // append (buffer + length)
    //   appends _len bytes from _str. _str need not be null-terminated.
    // Returns the number of bytes actually appended: fewer where the buffer
    // cannot grow. _str may be the buffer's own text.
    size_type append(
        const char* _str,
        size_type   _len
    ) noexcept
    {
        return this->write(_str,
                           _len);
    }

    // append (C string)
    //   appends a null-terminated C string. Returns the number of bytes
    // appended (excluding the source's null terminator).
    size_type append(
        const char* _str
    ) noexcept
    {
        if (!_str)
        {
            return 0;
        }

        return append(_str,
                      std::strlen(_str));
    }

    // append (std::string)
    //   appends the contents of a std::string.
    size_type append(
        const std::string& _str
    ) noexcept
    {
        return append(_str.data(),
                      _str.size());
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // append (string_view)
    //   appends the contents of a string_view.
    size_type append(
        std::string_view _sv
    ) noexcept
    {
        return append(_sv.data(),
                      _sv.size());
    }
#endif  // C++17

    // append (single character)
    //   appends a single character. Returns 1 on success, 0 on failure.
    size_type append(
        char _ch
    ) noexcept
    {
        return append(&_ch,
                      1);
    }

    // append (repeated character)
    //   appends _count copies of _ch. Returns the number of characters
    // actually appended.
    size_type append(
        char      _ch,
        size_type _count
    ) noexcept
    {
        return this->write_fill(_ch,
                                _count);
    }

    // append_line (buffer + length)
    //   appends _len bytes from _str followed by a newline character.
    size_type append_line(
        const char* _str,
        size_type   _len
    ) noexcept
    {
        size_type written = append(_str,
                                   _len);

        written += append('\n');

        return written;
    }

    // append_line (C string)
    //   appends a null-terminated string followed by a newline.
    size_type append_line(
        const char* _str
    ) noexcept
    {
        if (!_str)
        {
            return append('\n');
        }

        return append_line(_str,
                           std::strlen(_str));
    }

    // append_line (std::string)
    //   appends a string followed by a newline.
    size_type append_line(
        const std::string& _str
    ) noexcept
    {
        return append_line(_str.data(),
                           _str.size());
    }

    // append_line (no argument)
    //   appends a bare newline.
    size_type append_line() noexcept
    {
        return append('\n');
    }

    // push_back
    //   appends a single character. Satisfies the Container push_back
    // requirement detected by has_push_back_v.
    void push_back(
        char _ch
    )
    {
        append(_ch);

        return;
    }

    // 1.5    Formatted Append
    //--------------------------------------------------------------------------
    // appendf
    //   appends formatted text using printf-style format specifiers. Returns
    // the number of characters appended, or 0 on failure.
    //
    //   Uses a two-pass approach: first measures the
    // required length via vsnprintf with a null buffer, then writes into the
    // buffer after ensuring capacity. So no argument may point into the
    // buffer's own text, as with sprintf.
    D_ATTRIBUTE_FORMAT_PRINTF(2,
                              3)
    size_type appendf(
        const char* _fmt,
        ...
    ) noexcept
    {
        if (!_fmt)
        {
            return 0;
        }

        va_list args;
        va_list args_copy;

        va_start(args,
                 _fmt);
        va_copy(args_copy,
                args);

        // measure required length
        int needed = std::vsnprintf(nullptr,
                                    0,
                                    _fmt,
                                    args);

        va_end(args);

        if (needed <= 0)
        {
            va_end(args_copy);

            return 0;
        }

        size_type len = static_cast<size_type>(needed);

        // ensure space for content (null byte is already reserved by
        // capacity())
        if (!this->ensure_writable(len))
        {
            va_end(args_copy);

            return 0;
        }

        // write directly into the buffer
        std::vsnprintf(this->write_head(),
                       len + 1,
                       _fmt,
                       args_copy);

        va_end(args_copy);

        this->commit(len);

        return len;
    }

    // 1.6    Canonical Text Contract
    //--------------------------------------------------------------------------
    // These methods satisfy the detection predicates in
    // container_text_traits.hpp, ensuring:
    //   container_text_strategy_v  → DTextStrategy::native
    //   container_stream_strategy_v→ DStreamStrategy::native

    // to_text
    //   returns the buffer contents as a std::string. Satisfies
    // has_to_text_method_v.
    std::string to_text() const
    {
        if (this->size() == 0)
        {
            return std::string();
        }

        return std::string(m_content_begin(),
                           this->size());
    }

    // stream_to
    //   writes as many bytes as fit into _buf (up to _cap bytes) and returns
    // the number of bytes written. Does not advance any internal cursor.
    // Satisfies has_stream_to_method_v.
    std::size_t stream_to(
        char*       _buf,
        std::size_t _cap
    ) const noexcept
    {
        if ( (!_buf) ||
             (_cap == 0) )
        {
            return 0;
        }

        std::size_t n =
            (std::min)(this->size(), _cap);

        std::memcpy(_buf,
                    m_content_begin(),
                    n);

        return n;
    }

    // to_string
    //   returns the buffer contents as a std::string. Satisfies
    // has_to_string_method_v. Identical to to_text() but provided for API
    // symmetry with containers that expose to_string().
    std::string to_string() const
    {
        return to_text();
    }

    // 1.7    String Extraction
    //--------------------------------------------------------------------------
    // c_str
    //   returns a const pointer to a null-terminated string covering the
    // meaningful content region. O(1) because the null terminator is always
    // maintained at write_position(). Write-only cursor: returns the start of
    // storage. Dual cursor: returns storage + read_position;
    //   the null at write_position terminates the
    //   unconsumed region.
    const char* c_str() const noexcept
    {
        if (!m_data)
        {
            return "";
        }

        return m_content_begin();
    }

    // str
    //   returns the buffer contents as a std::string. Convenience alias for
    // to_text().
    std::string str() const
    {
        return to_text();
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // view
    //   returns a non-owning string_view of the meaningful content. The view
    // is invalidated by any operation that may reallocate the buffer.
    std::string_view view() const noexcept
    {
        return std::string_view(m_content_begin(),
                                this->size());
    }
#endif  // C++17

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    /**
     * @brief Orders the buffer's text against another text, as
     *        d_text_buffer_compare does.
     *
     * @note    All of the text is compared, a null character within it too,
     *          where C's stops at the first.
     *
     * @param[in] _text  the text to order against; a buffer's is its view().
     * @return a negative value, zero or a positive value as the buffer's text
     *         comes before, equals or comes after _text.
     */
    D_NODISCARD
    int compare(
        std::string_view _text
    ) const noexcept
    {
        return view().compare(_text);
    }
#endif  // C++17

    // substr
    //   returns a substring from position _pos (relative to the start of
    // meaningful content) with length _len. If _len extends past the end, it
    // is clamped.
    std::string substr(
        size_type _pos,
        size_type _len = std::string::npos
    ) const
    {
        if (_pos >= this->size())
        {
            return std::string();
        }

        size_type remaining =
            this->size() - _pos;

        if (_len > remaining)
        {
            _len = remaining;
        }

        return std::string(m_content_begin() + _pos,
                           _len);
    }

    // line_count
    //   returns the number of newline characters in the meaningful content
    // region.
    size_type line_count() const noexcept
    {
        const char* p   = m_content_begin();
        size_type   sz  = this->size();
        size_type   cnt = 0;

        for (size_type i = 0; i < sz; ++i)
        {
            if (p[i] == '\n')
            {
                ++cnt;
            }
        }

        return cnt;
    }

    // 1.8    Container Protocol
    //--------------------------------------------------------------------------
    // Provides the structural interface detected by
    // container_traits.hpp: iterators, positional
    // access, size, capacity, data.
    //
    // All accessors operate over the meaningful content
    // region, which differs by cursor model:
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
            ? m_data + this->write_position()
            : nullptr;
    }

    const_iterator begin() const noexcept
    {
        return m_content_begin();
    }

    const_iterator end() const noexcept
    {
        return m_data
            ? m_data + this->write_position()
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

    // --- positional access --- Indices are relative to the start of
    // meaningful content (i.e. operator[](0) is the first unconsumed character
    // in dual-cursor mode).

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
            m_out_of_range("text_buffer::at: index out of range");
        }

        return m_content_begin_mut()[_pos];
    }

    const_reference at(
        size_type _pos
    ) const
    {
        if (_pos >= this->size())
        {
            m_out_of_range("text_buffer::at: index out of range");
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
        return m_data[this->write_position() - 1];
    }

    const_reference back() const noexcept
    {
        return m_data[this->write_position() - 1];
    }

    // --- data access --- data() returns a pointer to the start of the
    // meaningful content region, consistent with begin() and size().

    const char* data() const noexcept
    {
        return m_content_begin();
    }

    char* data() noexcept
    {
        return m_content_begin_mut();
    }

    size_type capacity() const noexcept
    {
        // report usable capacity (excluding the reserved null terminator byte)
        return (m_capacity > 0)
            ? (m_capacity - 1)
            : 0;
    }

    size_type max_size() const noexcept
    {
        return (std::numeric_limits<size_type>::max)()
            - 1;
    }

    // clear
    //   resets the buffer to empty and zeroes storage. Satisfies has_clear_v.
    void clear() noexcept
    {
        base_type::clear();

        if (m_data)
        {
            m_data[0] = '\0';
        }

        return;
    }

    // swap
    //   exchanges contents with another text_buffer.
    void swap(
        DTextBuffer& _other
    ) noexcept
    {
        if (this == &_other)
        {
            return;
        }

        // swap cursor state
        auto tmp_cursors = this->m_cursors;
        this->m_cursors  = _other.m_cursors;
        _other.m_cursors = tmp_cursors;

        // swap storage
        char* tmp_data       = m_data;
        size_type tmp_cap    = m_capacity;

        m_data               = _other.m_data;
        m_capacity           = _other.m_capacity;

        _other.m_data        = tmp_data;
        _other.m_capacity    = tmp_cap;

        return;
    }

    // 1.9    Ostream Integration
    //--------------------------------------------------------------------------
    // Satisfies is_ostream_insertable_v via a friend
    // operator<<.

    template<typename GP,
             typename CP>
    friend std::ostream& operator<<(
        std::ostream&              _os,
        const DTextBuffer<GP, CP>& _buf
    );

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

    // --- content region helpers ---
    // These compute the start of the meaningful content
    // region, which differs by cursor model:
    //   write_only: m_data
    //   dual: m_data + read_pos

    const char* m_content_begin() const noexcept
    {
        if (!m_data)
        {
            return nullptr;
        }

        if constexpr (CursorPolicy::has_read_cursor)
        {
            return m_data + this->m_cursors.m_read_pos;
        }
        else
        {
            return m_data;
        }
    }

    char* m_content_begin_mut() noexcept
    {
        if (!m_data)
        {
            return nullptr;
        }

        if constexpr (CursorPolicy::has_read_cursor)
        {
            return m_data + this->m_cursors.m_read_pos;
        }
        else
        {
            return m_data;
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

    // m_on_write
    //   the null terminator, after the last written byte; the base calls it
    // whenever the write cursor has moved.
    void m_on_write() noexcept
    {
        if (m_data)
        {
            m_data[this->write_position()] = '\0';
        }

        return;
    }

    // m_allocate
    //   grow, for a constructor or a copy, which has no other way to say that
    // the memory was not there.
    void m_allocate(
        size_type _new_usable
    )
    {
        if (!grow(_new_usable))
        {
            djinterp::internal::container_fail_alloc();
        }

        return;
    }

    // m_start_with
    //   a new buffer's first text. A buffer that can grow gets the capacity its
    // policy gives; one that cannot, room for the text.
    void m_start_with(
        const char* _str,
        size_type   _len
    )
    {
        if (_len == 0)
        {
            return;
        }

        m_allocate(GrowthPolicy::can_grow ?
                   GrowthPolicy::compute(0,
                                         _len) : _len);
        this->write(_str,
                    _len);

        return;
    }

    // m_copy
    //   another buffer's unread text into this one, which is empty.
    void m_copy(
        const DTextBuffer& _other
    )
    {
        m_allocate(GrowthPolicy::can_grow ?
                   _other.size() : _other.capacity());
        this->write(_other.m_content_begin(),
                    _other.size());

        return;
    }

    // grow
    //   reallocates so that usable capacity is at least _new_usable bytes. Raw
    // allocation is _new_usable + 1 to reserve space for the null terminator.
    // Preserves existing content and null terminator. Returns true on success.
    bool grow(
        size_type _new_usable
    ) noexcept
    {
        // already have enough usable capacity
        size_type current_usable =
            (m_capacity > 0) ? (m_capacity - 1) : 0;

        if (_new_usable <= current_usable)
        {
            return true;
        }

        // +1 for the null terminator byte
        size_type alloc_size = _new_usable + 1;

        // overflow check
        if (_new_usable >=
            (std::numeric_limits<size_type>::max)())
        {
            return false;
        }

        // nothrow: a failed allocation returns null with or without
        // exceptions, as byte_buffer's grow has it (decision 130)
        char* new_data = new (std::nothrow) char[alloc_size];

        // the buffer is left as it was
        if (new_data == nullptr)
        {
            return false;
        }

        // copy existing content + null
        if (m_data)
        {
            size_type copy_len =
                this->write_position() + 1;

            if (copy_len > alloc_size)
            {
                copy_len = alloc_size;
            }

            std::memcpy(new_data,
                        m_data,
                        copy_len);

            delete[] m_data;
        }
        else
        {
            new_data[0] = '\0';
        }

        m_data     = new_data;
        m_capacity = alloc_size;

        return true;
    }

    // --- private capacity helper ---

    // raw_capacity
    //   returns the true allocation size (including the reserved null
    // terminator byte). Used internally; capacity() reports the usable size.
    size_type m_raw_capacity() const noexcept
    {
        return m_capacity;
    }

    // --- private data members ---
    char*     m_data;
    size_type m_capacity;
};

// --- ostream operator (out-of-class definition) ---

template<typename GP,
         typename CP>
std::ostream&
operator<<(
    std::ostream&              _os,
    const DTextBuffer<GP, CP>& _buf
)
{
    if (_buf.size() > 0)
    {
        _os.write(_buf.data(),
                  static_cast<std::streamsize>(_buf.size()));
    }

    return _os;
}


//==============================================================================
// 2.  FACTORY FUNCTIONS
//==============================================================================

// make_text_buffer
//   creates a text_buffer with default policies and the specified initial
// capacity.
inline
DTextBuffer<>
make_text_buffer(
    std::size_t _capacity = 0
)
{
    return DTextBuffer<>(_capacity);
}

// make_text_buffer (from C string)
//   creates a text_buffer initialized with a copy of the provided string.
inline
DTextBuffer<>
make_text_buffer(
    const char* _str
)
{
    return DTextBuffer<>(_str);
}

// make_text_buffer (from std::string)
//   creates a text_buffer initialized from a string.
inline
DTextBuffer<>
make_text_buffer(
    const std::string& _str
)
{
    return DTextBuffer<>(_str);
}

// make_fixed_text_buffer
//   creates a text_buffer with fixed (non-growable) storage of the specified
// capacity.
inline
DTextBuffer<DFixedGrowthPolicy>
make_fixed_text_buffer(
    std::size_t _capacity
)
{
    return DTextBuffer<DFixedGrowthPolicy>(_capacity);
}


//==============================================================================
// 3.  COMPARISON AND HASHING
//==============================================================================
//   A buffer is its text here: its capacity, its policies and what it holds in
// reserve make no difference. It compares with another buffer, and with
// anything a std::string_view is made from, in either order.

// operator==
//   function: whether two buffers, or a buffer and a string, hold the same
// text.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator==(
    const DTextBuffer<GrowthA, CursorA>& _a,
    const DTextBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return (_a.view() == _b.view());
}

template<typename Growth,
         typename Cursor>
D_NODISCARD
bool
operator==(
    const DTextBuffer<Growth, Cursor>& _a,
    std::string_view                   _b
) noexcept
{
    return (_a.view() == _b);
}

#if ( D_ENV_LANG_IS_CPP20_OR_HIGHER &&                                         \
      D_ENV_CPP_FEATURE_STL_THREE_WAY_COMPARISON )
// operator<=>
//   function: the order of the two texts, by the values of their characters.
// Every other comparison is made from it and from ==.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
std::strong_ordering
operator<=>(
    const DTextBuffer<GrowthA, CursorA>& _a,
    const DTextBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return (_a.view() <=> _b.view());
}

template<typename Growth,
         typename Cursor>
D_NODISCARD
std::strong_ordering
operator<=>(
    const DTextBuffer<Growth, Cursor>& _a,
    std::string_view                   _b
) noexcept
{
    return (_a.view() <=> _b);
}
#else
template<typename Growth,
         typename Cursor>
D_NODISCARD
bool
operator==(
    std::string_view                   _a,
    const DTextBuffer<Growth, Cursor>& _b
) noexcept
{
    return (_a == _b.view());
}

// operator!=
//   function: whether the two texts differ.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator!=(
    const DTextBuffer<GrowthA, CursorA>& _a,
    const DTextBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return !(_a == _b);
}

template<typename Growth,
         typename Cursor>
D_NODISCARD
bool
operator!=(
    const DTextBuffer<Growth, Cursor>& _a,
    std::string_view                   _b
) noexcept
{
    return !(_a == _b);
}

template<typename Growth,
         typename Cursor>
D_NODISCARD
bool
operator!=(
    std::string_view                   _a,
    const DTextBuffer<Growth, Cursor>& _b
) noexcept
{
    return !(_a == _b);
}

// operator<, operator>, operator<=, operator>=
//   function: the order of two buffers' texts, by the values of their
// characters. Against a string, compare() gives it.
template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator<(
    const DTextBuffer<GrowthA, CursorA>& _a,
    const DTextBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return (_a.view() < _b.view());
}

template<typename GrowthA,
         typename CursorA,
         typename GrowthB,
         typename CursorB>
D_NODISCARD
bool
operator>(
    const DTextBuffer<GrowthA, CursorA>& _a,
    const DTextBuffer<GrowthB, CursorB>& _b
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
    const DTextBuffer<GrowthA, CursorA>& _a,
    const DTextBuffer<GrowthB, CursorB>& _b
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
    const DTextBuffer<GrowthA, CursorA>& _a,
    const DTextBuffer<GrowthB, CursorB>& _b
) noexcept
{
    return !(_a < _b);
}
#endif  // the three-way comparison

NS_END  // container
NS_END  // djinterp

namespace std
{

    // std::hash<djinterp::container::DTextBuffer<Growth, Cursor>>
    //   struct: a buffer's hash, its text's as a std::string_view, so that a
    // buffer can key an unordered container.
    template<typename Growth,
             typename Cursor>
    struct hash< ::djinterp::container::DTextBuffer<Growth, Cursor> >
    {
        /**
         * @brief Hashes a buffer's text.
         *
         * @param[in] _buffer  the buffer.
         * @return the hash std::hash<std::string_view> gives its text.
         */
        std::size_t operator()(
            const ::djinterp::container::DTextBuffer<Growth, Cursor>& _buffer
        ) const noexcept
        {
            return hash<string_view>()(_buffer.view());
        }
    };

}  // std

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_BUFFER_TEXT_BUFFER_HPP
