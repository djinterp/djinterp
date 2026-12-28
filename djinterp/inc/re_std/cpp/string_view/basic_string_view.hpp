/*******************************************************************************
* djinterp [re_std]                                        basic_string_view.hpp
*
* non-owning character view header:
*   Provides re_std::basic_string_view<CharT, Traits> — a read-only
* (pointer, length) view over a contiguous character sequence, owning
* nothing. Mirrors the std::basic_string_view interface: the full
* element-access / capacity / iterator surface, the modifiers
* (remove_prefix / remove_suffix / swap), copy / substr / compare, the
* six find-family operations, and the prefix/suffix/substring queries
* (starts_with / ends_with / contains).
*
*   RE_STD AHEAD OF STD:
*   std::basic_string_view landed in C++17; re_std back-ports the C++17
* interface to C++98. starts_with / ends_with (std C++20) and contains
* (std C++23) are likewise available from C++98 in re_std. Below C++11
* the copy members are the implicit ones, and the nullptr_t deletion is
* absent: C++98 has no null pointer type to overload on. The whole
* surface becomes constexpr at C++14 (relaxed constexpr — the find /
* compare loops and the mutating modifiers) versus the standard's
* C++17: trivial observers (size, data, operator[], begin/end, front,
* back) are constexpr from C++11.
*
*   FROM ITERATORS AND RANGES, from C++20: a view of what two contiguous
* iterators have between them, and, said explicitly, of a contiguous range
* of characters, C++23's. Below C++20 no iterator can say that it is
* contiguous, and a pointer and a count do.
*
*   FROM A STD::STRING:
*   std::basic_string_view takes a std::basic_string through the
* string's own conversion operator, which re_std cannot add to the
* standard's type; so re_std's view has a converting constructor from
* a string instead, at every level from C++98. It takes a class that says
* it is a string, by naming its traits_type and its allocator_type, whose
* traits are the view's, or std::char_traits<CharT> when the view has
* re_std's own char_traits<CharT>, which compare characters alike:
* re_std::string_view takes a std::string, and does not include <string>
* for it.
*
*   DEPENDENCIES:
*   ./char_traits.hpp (default traits + the operations used here),
* ../iterator/reverse_iterator.hpp (rbegin / rend), <cstddef> for
* size_t / ptrdiff_t, <iosfwd> for the name of std::char_traits, and
* <stdexcept> (when available) for the out_of_range thrown by at / substr
* / copy.
*
* HOW TO USE
* ----------
*   Include this header for re_std::basic_string_view, re_std::at,
* re_std::remove_prefix and re_std::remove_suffix, part of re_std's
* <string_view>.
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
* path:      /inc/re_std/cpp/string_view/basic_string_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: ERROR PATH, STD'S TRAITS
    ----------------------------------
2.  BASIC_STRING_VIEW
    -----------------
*/

#ifndef RE_STD_STRING_VIEW_BASIC_STRING_VIEW_HPP
#define RE_STD_STRING_VIEW_BASIC_STRING_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "./char_traits.hpp"  // char_traits, length, copy, compare
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator, operator

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../iterator/iter_value_t.hpp"      // iter_value_t
    #include "../iterator/iterator_checks.hpp"   // is_contiguous_iterator
    #include "../memory/to_address.hpp"          // to_address
    #include "../ranges/range_side_by_side.hpp"  // is_side_by_side
    #include "../ranges/range_value_t.hpp"       // range_value_t
    #include "../ranges/ranges_access.hpp"       // ranges::data, size
    #include "../type_traits/enable_if.hpp"      // enable_if
    #include "./string_view_param.hpp"           // internal::sv_takes_range
#endif

// std
#include <cstddef>  // size_t, ptrdiff_t
#include <iosfwd>   // char_traits

#if defined(RE_STD_HAS_EXCEPTIONS) && RE_STD_HAS_EXCEPTIONS
    // std
    #include <stdexcept>  // out_of_range
#else
    // std
    #include <cstdlib>  // abort
#endif


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: ERROR PATH, STD'S TRAITS
//==============================================================================

namespace internal
{

    /**
     * @brief Reports a position past the view's end, for at, substr and copy.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _msg  the message: the member that failed.
     */
    inline
    void
    sv_throw_out_of_range(
        const char* _msg
    )
    {
    #if defined(RE_STD_HAS_EXCEPTIONS) && RE_STD_HAS_EXCEPTIONS
        throw std::out_of_range(_msg);
    #else
        (void) _msg;
        std::abort();
    #endif

        return;
    }

    // sv_std_traits
    //   struct: the traits a std::basic_string may carry, besides the
    // view's own, for a view with traits Traits to take it. For re_std's
    // char_traits<CharT>, std::char_traits<CharT>, whose comparisons are
    // the same; for any other Traits, a type no string carries, so only a
    // string with Traits itself converts.
    template<typename CharT,
             typename Traits>
    struct sv_std_traits
    {
        // none
        //   struct: stands for "no std traits": Traits is not
        // char_traits<CharT>.
        struct none {};

        // type
        //   type: none.
        typedef none type;
    };

    // sv_std_traits<CharT, char_traits<CharT> >
    //   trait: std::char_traits<CharT>, where Traits is re_std's
    // char_traits<CharT>.
    template<typename CharT>
    struct sv_std_traits<CharT, char_traits<CharT> >
    {
        // type
        //   type: std::char_traits<CharT>.
        typedef std::char_traits<CharT> type;
    };

    // sv_same
    //   trait: whether two types are one: false here.
    template<typename First,
             typename Second>
    struct sv_same
    {
        // value
        //   constant: false.
        static const bool value = false;
    };

    // sv_same<Type, Type>
    //   trait: true.
    template<typename Type>
    struct sv_same<Type, Type>
    {
        // value
        //   constant: true.
        static const bool value = true;
    };

    // sv_if
    //   trait: a type where the condition holds, and none elsewhere.
    template<bool Holds>
    struct sv_if
    {
    };

    // sv_if<true>
    //   trait: int: the condition holds.
    template<>
    struct sv_if<true>
    {
        // type
        //   type: int.
        typedef int type;
    };

    // sv_string_like
    //   trait: a type where a class is a string of CharT that a view with
    // traits Traits may take, and none elsewhere. It is asked by the class's
    // members, each named where it is asked: a class that has not all of them,
    // as a stream has no value_type, is no string and no error.
    template<typename StringCharT,
             typename CharT,
             typename Traits,
             typename StringTraits,
             typename StringMemory>
    struct sv_string_like
        : sv_if< (sv_same<StringCharT, CharT>::value) &&
                 ( (sv_same<StringTraits, Traits>::value) ||
                   (sv_same<StringTraits,
                            typename sv_std_traits<CharT, Traits>::type>
                        ::value) ) >
    {
    };

}  // internal


//==============================================================================
// 2.  BASIC_STRING_VIEW
//==============================================================================

// basic_string_view
//   class: read-only view over a contiguous sequence of CharT, with
// character operations supplied by Traits. Holds only a pointer and a
// length; copying a view is cheap and never touches the underlying
// storage.
template<typename CharT,
         typename Traits = char_traits<CharT> >
class basic_string_view
{
public:
    // member types

    // traits_type
    //   type: Traits, the character traits.
    typedef Traits traits_type;

    // value_type
    //   type: CharT, the character type.
    typedef CharT value_type;

    // pointer
    //   type: CharT*.
    typedef CharT* pointer;

    // const_pointer
    //   type: const CharT*.
    typedef const CharT* const_pointer;

    // reference
    //   type: CharT&.
    typedef CharT& reference;

    // const_reference
    //   type: const CharT&.
    typedef const CharT& const_reference;

    // const_iterator
    //   type: const CharT*: the iterator is a raw pointer.
    typedef const CharT* const_iterator;

    // iterator
    //   type: const_iterator: a view never writes.
    typedef const_iterator iterator;

    // const_reverse_iterator
    //   type: reverse_iterator over const_iterator.
    typedef re_std::reverse_iterator<const_iterator> const_reverse_iterator;

    // reverse_iterator
    //   type: const_reverse_iterator: a view never writes.
    typedef const_reverse_iterator reverse_iterator;

    // size_type
    //   type: std::size_t.
    typedef std::size_t size_type;

    // difference_type
    //   type: std::ptrdiff_t.
    typedef std::ptrdiff_t difference_type;

    // npos
    //   constant: returned by the search operations to signal "not
    // found"; the largest representable size_type.
    static RE_STD_CONSTEXPR_VAR size_type npos = static_cast<size_type>(-1);

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty view: null data, no character.
     */
    RE_STD_CONSTEXPR
    basic_string_view() RE_STD_NOEXCEPT
        : m_data(0),
          m_size(0)
    {}

    // basic_string_view(const basic_string_view&)
    //   function: copy — defaulted, trivial. Below C++11 the implicit copy
    // constructor is the same one, undeclared.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Makes a view of what _other views.
     *
     * @param[in] _other  the view to copy.
     */
    RE_STD_CONSTEXPR
    basic_string_view(
        const basic_string_view& _other
    ) RE_STD_NOEXCEPT = default;
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a view of the _count characters from _s.
     *
     * @param[in] _s      the first character.
     * @param[in] _count  how many characters.
     * @pre    [_s, _s + _count) is a valid range.
     */
    RE_STD_CONSTEXPR
    basic_string_view(
        const CharT* _s,
        size_type    _count
    )
        : m_data(_s),
          m_size(_count)
    {}

    /**
     * @brief Makes a view of a null-terminated string, its length from
     *        traits_type::length.
     *
     * @param[in] _s  the string, null-terminated.
     * @pre    _s is not null.
     */
    RE_STD_CONSTEXPR_CPP14
    basic_string_view(
        const CharT* _s
    )
        : m_data(_s),
          m_size(traits_type::length(_s))
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Deleted: a view may not be made from a null pointer literal
     *        (C++23, back to C++11).
     *
     * @note    C++98 has no null pointer type to overload on.
     */
    basic_string_view(
        decltype(nullptr)
    ) = delete;
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a view of the letters that an iterator and an end have
     *        between them, where they lie side by side (C++20, back to C++11).
     *
     * @param[in] _first  the first character.
     * @param[in] _last   the end.
     * @pre    [_first, _last) is a valid range.
     */
    template<typename Iter,
             typename End,
             typename enable_if<
                 internal::sv_takes_ends<Iter, End, CharT>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    basic_string_view(
        Iter _first,
        End  _last
    )
        : m_data(re_std::to_address(_first)),
          m_size(static_cast<size_type>(_last - _first))
    {}

    /**
     * @brief Makes a view of a range's letters, where they lie side by side
     *        (C++23, back to C++11).
     *
     * @warning The view is valid only while the characters are.
     *
     * @param[in] _range  the range.
     */
    template<typename Range,
             typename enable_if<
                 internal::sv_takes_range<Range,
                                          CharT,
                                          basic_string_view>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    basic_string_view(
        Range&& _range
    )
        : m_data(ranges::data(_range)),
          m_size(static_cast<size_type>(ranges::size(_range)))
    {}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a view of a string's characters: a std::string, or another
     *        class that names its traits_type and allocator_type as one does.
     *
     * @warning The view is valid only while the string lives and is unchanged.
     *
     * @param[in] _s  the string.
     */
    template<typename String>
    RE_STD_CONSTEXPR_CPP14
    basic_string_view(
        const String& _s,
        typename internal::sv_string_like
            <
                typename String::value_type,
                CharT,
                Traits,
                typename String::traits_type,
                typename String::allocator_type
            >::type = 0
    ) RE_STD_NOEXCEPT
        : m_data(_s.data()),
          m_size(_s.size())
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes this view view what _other views: defaulted and trivial.
     *
     * @note    Below C++11 the implicit copy assignment is the same,
     *          undeclared.
     *
     * @param[in] _other  the view to copy.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    basic_string_view& operator=(
        const basic_string_view& _other
    ) RE_STD_NOEXCEPT = default;
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // iterators
    // -------------------------------------------------------------------------

    /**
     * @brief Returns a const iterator to the first character.
     *
     * @return a const iterator to the first character; equal to end() when
     *         empty.
     */
    RE_STD_CONSTEXPR
    const_iterator begin() const RE_STD_NOEXCEPT
    {
        return m_data;
    }

    /**
     * @brief Returns a const iterator one past the last character.
     *
     * @return a const iterator one past the last character.
     */
    RE_STD_CONSTEXPR
    const_iterator end() const RE_STD_NOEXCEPT
    {
        return m_data + m_size;
    }

    /**
     * @brief Returns a const iterator to the first character.
     *
     * @return a const iterator to the first character; equal to cend() when
     *         empty.
     */
    RE_STD_CONSTEXPR
    const_iterator cbegin() const RE_STD_NOEXCEPT
    {
        return m_data;
    }

    /**
     * @brief Returns a const iterator one past the last character.
     *
     * @return a const iterator one past the last character.
     */
    RE_STD_CONSTEXPR
    const_iterator cend() const RE_STD_NOEXCEPT
    {
        return m_data + m_size;
    }

    /**
     * @brief Returns a const reverse iterator to the last character.
     *
     * @return a const reverse iterator to the last character; equal to rend()
     *         when empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator rbegin() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(end());
    }

    /**
     * @brief Returns a const reverse iterator one before the first character.
     *
     * @return a const reverse iterator one before the first character.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator rend() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(begin());
    }

    /**
     * @brief Returns a const reverse iterator to the last character.
     *
     * @return a const reverse iterator to the last character; equal to crend()
     *         when empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator crbegin() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(end());
    }

    /**
     * @brief Returns a const reverse iterator one before the first character.
     *
     * @return a const reverse iterator one before the first character.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator crend() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(begin());
    }

    // -------------------------------------------------------------------------
    // capacity
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the number of characters.
     *
     * @return the number of characters viewed.
     */
    RE_STD_CONSTEXPR
    size_type size() const RE_STD_NOEXCEPT
    {
        return m_size;
    }

    /**
     * @brief Returns the number of characters, as size does.
     *
     * @return size().
     */
    RE_STD_CONSTEXPR
    size_type length() const RE_STD_NOEXCEPT
    {
        return m_size;
    }

    /**
     * @brief Tests whether the view holds no character.
     *
     * @return true when size() is 0.
     */
    RE_STD_CONSTEXPR
    bool empty() const RE_STD_NOEXCEPT
    {
        return m_size == 0;
    }

    /**
     * @brief Returns the most characters a view can hold.
     *
     * @return the largest size a view of CharT can have.
     */
    RE_STD_CONSTEXPR
    size_type max_size() const RE_STD_NOEXCEPT
    {
        return static_cast<size_type>(-1) / sizeof(CharT);
    }

    // -------------------------------------------------------------------------
    // element access
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the character at _pos, unchecked.
     *
     * @param[in] _pos  the index.
     * @pre    _pos < size().
     * @return a const reference to the character at _pos.
     */
    RE_STD_CONSTEXPR
    const_reference operator[](
        size_type _pos
    ) const
    {
        return m_data[_pos];
    }

    /**
     * @brief Returns the character at _pos, checking the bound.
     *
     * @warning With exceptions off, an out-of-range _pos aborts the program.
     *
     * @param[in] _pos  the index.
     * @return a const reference to the character at _pos; throws
     *         std::out_of_range when _pos >= size().
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference at(
        size_type _pos
    ) const
    {
        if (_pos >= m_size)
        {
            internal::sv_throw_out_of_range("re_std::basic_string_view::at");
        }

        return m_data[_pos];
    }

    /**
     * @brief Returns the first character.
     *
     * @pre The view is not empty.
     * @return a const reference to the first character.
     */
    RE_STD_CONSTEXPR
    const_reference front() const
    {
        return m_data[0];
    }

    /**
     * @brief Returns the last character.
     *
     * @pre The view is not empty.
     * @return a const reference to the last character.
     */
    RE_STD_CONSTEXPR
    const_reference back() const
    {
        return m_data[m_size - 1];
    }

    /**
     * @brief Returns a pointer to the first character.
     *
     * @note    The characters need not be null-terminated.
     *
     * @return the pointer the view starts at; null for a view made empty.
     */
    RE_STD_CONSTEXPR
    const_pointer data() const RE_STD_NOEXCEPT
    {
        return m_data;
    }

    // -------------------------------------------------------------------------
    // modifiers
    // -------------------------------------------------------------------------

    /**
     * @brief Moves the start of the view forward by _n characters.
     *
     * @param[in] _n  how many characters to drop.
     * @pre    _n <= size().
     */
    RE_STD_CONSTEXPR_CPP14
    void remove_prefix(
        size_type _n
    )
    {
        m_data += _n;
        m_size -= _n;

        return;
    }

    /**
     * @brief Moves the end of the view back by _n characters.
     *
     * @param[in] _n  how many characters to drop.
     * @pre    _n <= size().
     */
    RE_STD_CONSTEXPR_CPP14
    void remove_suffix(
        size_type _n
    )
    {
        m_size -= _n;

        return;
    }

    /**
     * @brief Exchanges what this view and _other view.
     *
     * @param[in,out] _other  the view to exchange with.
     */
    RE_STD_CONSTEXPR_CPP14
    void swap(
        basic_string_view& _other
    ) RE_STD_NOEXCEPT
    {
        const const_pointer td = m_data;
        const size_type     ts = m_size;
        m_data = _other.m_data;
        m_size = _other.m_size;
        _other.m_data = td;
        _other.m_size = ts;

        return;
    }

    // -------------------------------------------------------------------------
    // operations
    // -------------------------------------------------------------------------

    /**
     * @brief Copies at most _count characters from _pos into _dst.
     *
     * @note    No null terminator is written.
     * @warning With exceptions off, a _pos past the end aborts the program.
     *
     * @param[out] _dst    the buffer, room for the characters copied.
     * @param[in]  _count  the most characters to copy.
     * @param[in]  _pos    the first character's index.
     * @return the number of characters copied, the smaller of _count and size()
     *         - _pos; throws std::out_of_range when _pos > size().
     */
    RE_STD_CONSTEXPR_CPP14
    size_type copy(
        CharT*    _dst,
        size_type _count,
        size_type _pos = 0
    ) const
    {
        if (_pos > m_size)
        {
            internal::sv_throw_out_of_range("re_std::basic_string_view::copy");
        }

        size_type rlen = m_size - _pos;
        if (_count < rlen)
        {
            rlen = _count;
        }

        traits_type::copy(_dst,
                          m_data + _pos,
                          rlen);

        return rlen;
    }

    /**
     * @brief Returns the view of at most _count characters from _pos.
     *
     * @warning With exceptions off, a _pos past the end aborts the program.
     *
     * @param[in] _pos    the first character's index.
     * @param[in] _count  the most characters, npos for all to the end.
     * @return the subview; throws std::out_of_range when _pos > size().
     */
    RE_STD_CONSTEXPR_CPP14
    basic_string_view substr(
        size_type _pos = 0,
        size_type _count = npos
    ) const
    {
        if (_pos > m_size)
        {
            internal::sv_throw_out_of_range(
                "re_std::basic_string_view::substr");
        }

        size_type rlen = m_size - _pos;
        if (_count < rlen)
        {
            rlen = _count;
        }

        return basic_string_view(m_data + _pos,
                                 rlen);
    }

    /**
     * @brief Returns a view of the _count characters from _pos: substr, under
     *        the name that C++26 gives it in the string too.
     *
     * @param[in] _pos    the first character's index.
     * @param[in] _count  the most characters.
     * @return the view; throws std::out_of_range when _pos > size().
     */
    RE_STD_CONSTEXPR_CPP14
    basic_string_view
    subview(
        size_type _pos   = 0,
        size_type _count = npos
    ) const
    {
        return substr(_pos,
                      _count);
    }

    /**
     * @brief Compares this view with _other lexicographically.
     *
     * @param[in] _other  the view to compare with.
     * @return negative when this view orders first, zero when equal, positive
     *         when it orders after; by traits_type::compare, then by length.
     */
    RE_STD_CONSTEXPR_CPP14
    int compare(
        basic_string_view _other
    ) const RE_STD_NOEXCEPT
    {
        size_type rlen = m_size < _other.m_size ? m_size : _other.m_size;
        const int r    = traits_type::compare(m_data,
                                              _other.m_data,
                                              rlen);
        if (r != 0)
        {
            return r;
        }

        if (m_size < _other.m_size)
        {
            return -1;
        }

        if (m_size > _other.m_size)
        {
            return 1;
        }

        return 0;
    }

    /**
     * @brief Compares substr(_pos1, _count1) with _other.
     *
     * @param[in] _pos1    the first character's index here.
     * @param[in] _count1  the most characters here.
     * @param[in] _other   the view to compare with.
     * @return as compare(_other) gives for the subview; throws
     *         std::out_of_range when _pos1 > size().
     */
    RE_STD_CONSTEXPR_CPP14
    int compare(
        size_type         _pos1,
        size_type         _count1,
        basic_string_view _other
    ) const
    {
        return substr(_pos1,
                      _count1).compare(_other);
    }

    /**
     * @brief Compares substr(_pos1, _count1) with _other.substr(_pos2,
     *        _count2).
     *
     * @param[in] _pos1    the first character's index here.
     * @param[in] _count1  the most characters here.
     * @param[in] _other   the view to compare with.
     * @param[in] _pos2    the first character's index in _other.
     * @param[in] _count2  the most characters of _other.
     * @return as compare gives for the two subviews; throws std::out_of_range
     *         when either position is past its end.
     */
    RE_STD_CONSTEXPR_CPP14
    int compare(
        size_type         _pos1,
        size_type         _count1,
        basic_string_view _other,
        size_type         _pos2,
        size_type         _count2
    ) const
    {
        return substr(_pos1,
                      _count1).compare(_other.substr(_pos2,
                                                     _count2));
    }

    /**
     * @brief Compares this view with the null-terminated string _s.
     *
     * @param[in] _s  the string, null-terminated.
     * @return as compare(basic_string_view(_s)) gives.
     */
    RE_STD_CONSTEXPR_CPP14
    int compare(
        const CharT* _s
    ) const
    {
        return compare(basic_string_view(_s));
    }

    /**
     * @brief Compares substr(_pos1, _count1) with the null-terminated string
     *        _s.
     *
     * @param[in] _pos1    the first character's index here.
     * @param[in] _count1  the most characters here.
     * @param[in] _s       the string, null-terminated.
     * @return as compare gives for the subview and _s; throws std::out_of_range
     *         when _pos1 > size().
     */
    RE_STD_CONSTEXPR_CPP14
    int compare(
        size_type    _pos1,
        size_type    _count1,
        const CharT* _s
    ) const
    {
        return substr(_pos1,
                      _count1).compare(basic_string_view(_s));
    }

    /**
     * @brief Compares substr(_pos1, _count1) with the _count2 characters from
     *        _s.
     *
     * @param[in] _pos1    the first character's index here.
     * @param[in] _count1  the most characters here.
     * @param[in] _s       the characters.
     * @param[in] _count2  how many characters of _s.
     * @return as compare gives for the subview and the characters; throws
     *         std::out_of_range when _pos1 > size().
     */
    RE_STD_CONSTEXPR_CPP14
    int compare(
        size_type    _pos1,
        size_type    _count1,
        const CharT* _s,
        size_type    _count2
    ) const
    {
        return substr(_pos1,
                      _count1).compare(basic_string_view(_s,
                                                         _count2));
    }

    /**
     * @brief Tests whether the view begins with _x.
     *
     * @note    A back-port of std's C++20.
     *
     * @param[in] _x  the view to look for.
     * @return true when the view begins with _x; always for an empty _x.
     */
    RE_STD_CONSTEXPR_CPP14
    bool starts_with(
        basic_string_view _x
    ) const RE_STD_NOEXCEPT
    {
        return m_size >= _x.m_size
               && traits_type::compare(m_data, _x.m_data, _x.m_size) == 0;
    }

    /**
     * @brief Tests whether the view begins with the character _c.
     *
     * @param[in] _c  the character.
     * @return true when the view is not empty and begins with _c.
     */
    RE_STD_CONSTEXPR
    bool starts_with(
        CharT _c
    ) const RE_STD_NOEXCEPT
    {
        return m_size != 0 && traits_type::eq(m_data[0],
                                              _c);
    }

    /**
     * @brief Tests whether the view begins with the null-terminated string _s.
     *
     * @param[in] _s  the string, null-terminated.
     * @return true when the view begins with _s.
     */
    RE_STD_CONSTEXPR_CPP14
    bool starts_with(
        const CharT* _s
    ) const
    {
        return starts_with(basic_string_view(_s));
    }

    /**
     * @brief Tests whether the view ends with _x.
     *
     * @note    A back-port of std's C++20.
     *
     * @param[in] _x  the view to look for.
     * @return true when the view ends with _x; always for an empty _x.
     */
    RE_STD_CONSTEXPR_CPP14
    bool ends_with(
        basic_string_view _x
    ) const RE_STD_NOEXCEPT
    {
        return m_size >= _x.m_size
               && traits_type::compare(
                      m_data + (m_size - _x.m_size), _x.m_data, _x.m_size) == 0;
    }

    /**
     * @brief Tests whether the view ends with the character _c.
     *
     * @param[in] _c  the character.
     * @return true when the view is not empty and ends with _c.
     */
    RE_STD_CONSTEXPR
    bool ends_with(
        CharT _c
    ) const RE_STD_NOEXCEPT
    {
        return m_size != 0 && traits_type::eq(m_data[m_size - 1],
                                              _c);
    }

    /**
     * @brief Tests whether the view ends with the null-terminated string _s.
     *
     * @param[in] _s  the string, null-terminated.
     * @return true when the view ends with _s.
     */
    RE_STD_CONSTEXPR_CPP14
    bool ends_with(
        const CharT* _s
    ) const
    {
        return ends_with(basic_string_view(_s));
    }

    /**
     * @brief Tests whether the view contains _x.
     *
     * @note    A back-port of std's C++23.
     *
     * @param[in] _x  the view to look for.
     * @return true when find(_x) != npos.
     */
    RE_STD_CONSTEXPR_CPP14
    bool contains(
        basic_string_view _x
    ) const RE_STD_NOEXCEPT
    {
        return find(_x) != npos;
    }

    /**
     * @brief Tests whether the view contains the character _c.
     *
     * @param[in] _c  the character.
     * @return true when find(_c) != npos.
     */
    RE_STD_CONSTEXPR_CPP14
    bool contains(
        CharT _c
    ) const RE_STD_NOEXCEPT
    {
        return find(_c) != npos;
    }

    /**
     * @brief Tests whether the view contains the null-terminated string _s.
     *
     * @param[in] _s  the string, null-terminated.
     * @return true when find(_s) != npos.
     */
    RE_STD_CONSTEXPR_CPP14
    bool contains(
        const CharT* _s
    ) const
    {
        return find(_s) != npos;
    }

    // -------------------------------------------------------------------------
    // search — find
    // -------------------------------------------------------------------------

    /**
     * @brief Finds the first place, from _pos, where _x occurs.
     *
     * @param[in] _x    the characters to look for.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find(
        basic_string_view _x,
        size_type         _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        if (_x.m_size == 0)
        {
            return _pos <= m_size ? _pos : npos;
        }

        if (_pos >= m_size || _x.m_size > m_size - _pos)
        {
            return npos;
        }

        // the first character's places, each tried
        const CharT*       at   = m_data + _pos;
        const CharT* const last = m_data + (m_size - _x.m_size);

        while (at <= last)
        {
            at = traits_type::find(at,
                                   static_cast<size_type>(last - at) + 1,
                                   _x.m_data[0]);

            if (at == 0)
            {
                return npos;
            }

            if (traits_type::compare(at, _x.m_data, _x.m_size) == 0)
            {
                return static_cast<size_type>(at - m_data);
            }

            ++at;
        }

        return npos;
    }

    /**
     * @brief Finds the first place, from _pos, where the character _c occurs.
     *
     * @param[in] _c    the character.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find(
        CharT     _c,
        size_type _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        if (_pos >= m_size)
        {
            return npos;
        }

        const CharT* const at = traits_type::find(m_data + _pos,
                                                  m_size - _pos,
                                                  _c);

        return (at == 0) ? npos : static_cast<size_type>(at - m_data);
    }

    /**
     * @brief Finds the first place, from _pos, where the string occurs, among
     *        the _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _pos    where the search starts.
     * @param[in] _count  how many characters of _s.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find(
        const CharT* _s,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return find(basic_string_view(_s,
                                      _count),
                    _pos);
    }

    /**
     * @brief Finds the first place, from _pos, where the string occurs, in the
     *        null-terminated string _s.
     *
     * @param[in] _s    the string, null-terminated.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find(
        const CharT* _s,
        size_type    _pos = 0
    ) const
    {
        return find(basic_string_view(_s),
                    _pos);
    }

    // -------------------------------------------------------------------------
    // search — rfind
    // -------------------------------------------------------------------------

    /**
     * @brief Finds the last place, at or before _pos, where _x starts.
     *
     * @param[in] _x    the characters to look for.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type rfind(
        basic_string_view _x,
        size_type         _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        if (_x.m_size > m_size)
        {
            return npos;
        }

        size_type start = m_size - _x.m_size;
        if (start > _pos)
        {
            start = _pos;
        }

        for (size_type i = start + 1; i != 0; --i)
        {
            if (traits_type::compare(m_data + (i - 1),
                                     _x.m_data,
                                     _x.m_size) == 0)
            {
                return i - 1;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the last place, at or before _pos, where the character _c
     *        occurs.
     *
     * @param[in] _c    the character.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type rfind(
        CharT     _c,
        size_type _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        if (m_size == 0)
        {
            return npos;
        }

        size_type start = m_size - 1;
        if (start > _pos)
        {
            start = _pos;
        }

        for (size_type i = start + 1; i != 0; --i)
        {
            if (traits_type::eq(m_data[i - 1], _c))
            {
                return i - 1;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the last place, at or before _pos, where the string starts,
     *        among the _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _pos    where the search starts, going back; npos for the end.
     * @param[in] _count  how many characters of _s.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type rfind(
        const CharT* _s,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return rfind(basic_string_view(_s,
                                       _count),
                     _pos);
    }

    /**
     * @brief Finds the last place, at or before _pos, where the string starts,
     *        in the null-terminated string _s.
     *
     * @param[in] _s    the string, null-terminated.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type rfind(
        const CharT* _s,
        size_type    _pos = npos
    ) const
    {
        return rfind(basic_string_view(_s),
                     _pos);
    }

    // -------------------------------------------------------------------------
    // search — find_first_of
    // -------------------------------------------------------------------------

    /**
     * @brief Finds the first character, from _pos, that is one of _x's.
     *
     * @param[in] _x    the characters to look for.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_of(
        basic_string_view _x,
        size_type         _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        for (size_type i = _pos; i < m_size; ++i)
        {
            if (traits_type::find(_x.m_data, _x.m_size, m_data[i]) != 0)
            {
                return i;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the first character, from _pos, that is _c.
     *
     * @param[in] _c    the character.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_of(
        CharT     _c,
        size_type _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        return find(_c,
                    _pos);
    }

    /**
     * @brief Finds the first character, from _pos, that is one of the
     *        characters, among the _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _pos    where the search starts.
     * @param[in] _count  how many characters of _s.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_of(
        const CharT* _s,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return find_first_of(basic_string_view(_s,
                                               _count),
                             _pos);
    }

    /**
     * @brief Finds the first character, from _pos, that is one of the
     *        characters, in the null-terminated string _s.
     *
     * @param[in] _s    the string, null-terminated.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_of(
        const CharT* _s,
        size_type    _pos = 0
    ) const
    {
        return find_first_of(basic_string_view(_s),
                             _pos);
    }

    // -------------------------------------------------------------------------
    // search — find_last_of
    // -------------------------------------------------------------------------

    /**
     * @brief Finds the last character, at or before _pos, that is one of _x's.
     *
     * @param[in] _x    the characters to look for.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_of(
        basic_string_view _x,
        size_type         _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        if (m_size == 0)
        {
            return npos;
        }

        size_type start = m_size - 1;
        if (start > _pos)
        {
            start = _pos;
        }

        for (size_type i = start + 1; i != 0; --i)
        {
            if (traits_type::find(_x.m_data, _x.m_size, m_data[i - 1]) != 0)
            {
                return i - 1;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the last character, at or before _pos, that is _c.
     *
     * @param[in] _c    the character.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_of(
        CharT     _c,
        size_type _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        return rfind(_c,
                     _pos);
    }

    /**
     * @brief Finds the last character, at or before _pos, that is one of the
     *        characters, among the _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _pos    where the search starts, going back; npos for the end.
     * @param[in] _count  how many characters of _s.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_of(
        const CharT* _s,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return find_last_of(basic_string_view(_s,
                                              _count),
                            _pos);
    }

    /**
     * @brief Finds the last character, at or before _pos, that is one of the
     *        characters, in the null-terminated string _s.
     *
     * @param[in] _s    the string, null-terminated.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_of(
        const CharT* _s,
        size_type    _pos = npos
    ) const
    {
        return find_last_of(basic_string_view(_s),
                            _pos);
    }

    // -------------------------------------------------------------------------
    // search — find_first_not_of
    // -------------------------------------------------------------------------

    /**
     * @brief Finds the first character, from _pos, that is not one of _x's.
     *
     * @param[in] _x    the characters to look for.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_not_of(
        basic_string_view _x,
        size_type         _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        for (size_type i = _pos; i < m_size; ++i)
        {
            if (traits_type::find(_x.m_data, _x.m_size, m_data[i]) == 0)
            {
                return i;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the first character, from _pos, that is not _c.
     *
     * @param[in] _c    the character.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_not_of(
        CharT     _c,
        size_type _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        for (size_type i = _pos; i < m_size; ++i)
        {
            if (!traits_type::eq(m_data[i], _c))
            {
                return i;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the first character, from _pos, that is not one of the
     *        characters, among the _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _pos    where the search starts.
     * @param[in] _count  how many characters of _s.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_not_of(
        const CharT* _s,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return find_first_not_of(basic_string_view(_s,
                                                   _count),
                                 _pos);
    }

    /**
     * @brief Finds the first character, from _pos, that is not one of the
     *        characters, in the null-terminated string _s.
     *
     * @param[in] _s    the string, null-terminated.
     * @param[in] _pos  where the search starts.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_first_not_of(
        const CharT* _s,
        size_type    _pos = 0
    ) const
    {
        return find_first_not_of(basic_string_view(_s),
                                 _pos);
    }

    // -------------------------------------------------------------------------
    // search — find_last_not_of
    // -------------------------------------------------------------------------

    /**
     * @brief Finds the last character, at or before _pos, that is not one of
     *        _x's.
     *
     * @param[in] _x    the characters to look for.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_not_of(
        basic_string_view _x,
        size_type         _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        if (m_size == 0)
        {
            return npos;
        }

        size_type start = m_size - 1;
        if (start > _pos)
        {
            start = _pos;
        }

        for (size_type i = start + 1; i != 0; --i)
        {
            if (traits_type::find(_x.m_data, _x.m_size, m_data[i - 1]) == 0)
            {
                return i - 1;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the last character, at or before _pos, that is not _c.
     *
     * @param[in] _c    the character.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_not_of(
        CharT     _c,
        size_type _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        if (m_size == 0)
        {
            return npos;
        }

        size_type start = m_size - 1;
        if (start > _pos)
        {
            start = _pos;
        }

        for (size_type i = start + 1; i != 0; --i)
        {
            if (!traits_type::eq(m_data[i - 1], _c))
            {
                return i - 1;
            }
        }

        return npos;
    }

    /**
     * @brief Finds the last character, at or before _pos, that is not one of
     *        the characters, among the _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _pos    where the search starts, going back; npos for the end.
     * @param[in] _count  how many characters of _s.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_not_of(
        const CharT* _s,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return find_last_not_of(basic_string_view(_s,
                                                  _count),
                                _pos);
    }

    /**
     * @brief Finds the last character, at or before _pos, that is not one of
     *        the characters, in the null-terminated string _s.
     *
     * @param[in] _s    the string, null-terminated.
     * @param[in] _pos  where the search starts, going back; npos for the end.
     * @return the index found, or npos.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type find_last_not_of(
        const CharT* _s,
        size_type    _pos = npos
    ) const
    {
        return find_last_not_of(basic_string_view(_s),
                                _pos);
    }

private:
    const_pointer m_data;
    size_type     m_size;
};

// out-of-class definition of npos for pre-C++17 (where a constexpr
// static data member is not implicitly inline and may be odr-used).
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
template<typename CharT,
         typename Traits>
RE_STD_CONSTEXPR_VAR typename basic_string_view<CharT, Traits>::size_type
basic_string_view<CharT, Traits>::npos;
#endif

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

/**
 * @brief Deduces a view of the letters that an iterator goes over (C++20, back
 *        to C++17).
 */
template<typename Iter,
         typename End,
         enable_if_t<
             ( (internal::is_contiguous_iterator<Iter>::value) &&
               (internal::is_sized_sentinel_for<End, Iter>::value) ),
             int> = 0>
basic_string_view(
    Iter,
    End
) -> basic_string_view<iter_value_t<Iter> >;

/**
 * @brief Deduces a view of a range's letters (C++23, back to C++17).
 */
template<typename Range,
         enable_if_t<internal::is_side_by_side<Range>::value, int> = 0>
basic_string_view(
    Range&&
) -> basic_string_view<ranges::range_value_t<Range> >;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_VIEW_BASIC_STRING_VIEW_HPP
