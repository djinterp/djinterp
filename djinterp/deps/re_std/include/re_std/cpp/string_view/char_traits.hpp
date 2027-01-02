/*******************************************************************************
* re_std [string_view]                                           char_traits.hpp
*
* character traits header:
*   Provides re_std::char_traits<CharT> — the generic primary template
* plus the standard specialisations (char, wchar_t, char8_t, char16_t,
* char32_t): the character's types and the comparison, search and copy
* operations that basic_string_view and basic_string rest on. state_type
* is there at every level, off_type and pos_type from C++11, where
* re_std's stream positions begin, and comparison_category from C++20.
*
*   AT RUN TIME THE LIBRARY DOES THE WORK. copy, move, compare, length and
* find of the standard's own characters call memcpy, memmove, memcmp,
* strlen and memchr, or the wide functions, which take many characters at
* a time; a constant expression cannot call those, and gets the plain
* loops. A compiler that cannot tell the two apart gets the loops wherever
* the operations are constexpr, from C++14.
*
*   PORTABILITY:
*   char_traits has existed since C++98 for char / wchar_t; the
* char16_t / char32_t specialisations arrived in C++11 and char8_t in
* C++20. re_std matches that: the char / wchar_t paths compile on
* C++98, char16_t / char32_t are gated on C++11, char8_t on C++20.
* The search / length / compare operations become constexpr on C++14
* (relaxed constexpr — loops) versus the standard's C++17, a three-
* year back-port; the trivial element ops (eq, lt, assign(1)) are
* constexpr from C++11.
*
*   DEPENDENCIES:
*   <cstddef> for size_t. re_std's cstdint.hpp for the char16_t /
* char32_t int_type aliases (uint_least16_t / uint_least32_t), and its
* stream_types.hpp for off_type and pos_type. <cstring> and <cwchar> for
* what is called at run time, wchar_t's int_type (wint_t), WEOF and
* mbstate_t, and <compare> for strong_ordering.
*
* HOW TO USE
* ----------
*   Include this header for re_std::char_traits, re_std::not_eof, re_std::lt and
* re_std::compare, part of re_std's <string_view>.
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
* path:      /include/re_std/cpp/string_view/char_traits.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: SHARED TRAITS BASE
    ----------------------------
2.  INTERNAL: THE LIBRARY'S COPIES
    ------------------------------
3.  GENERIC PRIMARY TEMPLATE
    ------------------------
4.  char SPECIALISATION  (C++98)
    ----------------------------
5.  wchar_t SPECIALISATION  (C++98)
    -------------------------------
6.  char16_t / char32_t SPECIALISATIONS  (C++11)
    --------------------------------------------
7.  char8_t SPECIALISATION  (C++20)
    -------------------------------
*/

#ifndef RE_STD_STRING_VIEW_CHAR_TRAITS_HPP
#define RE_STD_STRING_VIEW_CHAR_TRAITS_HPP 1

// std
#include <cstddef>  // size_t
#include <cstring>  // memcpy, memmove, memcmp, memchr, strlen
#include <cwchar>   // mbstate_t, wint_t, WEOF, wmemcmp, wmemchr, wcslen
// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../cstdint/cstdint.hpp"   // uint_least16_t, uint_least32_t
    #include "../ios/stream_types.hpp"  // streamoff, streampos
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // strong_ordering
#endif


namespace re_std
{
//   opened here 2026-08-25. This file previously began its
// namespaced content without opening re_std, so everything above
// the first closing brace lived at GLOBAL SCOPE, and that brace
// closed a namespace that was never opened.


//==============================================================================
// 1.  INTERNAL: SHARED TRAITS BASE
//==============================================================================

namespace internal
{

    /**
     * @brief Tells whether a pointer is to one of some characters, or to what
     *        is behind the last.
     *
     * @param[in] _text   the characters.
     * @param[in] _count  how many.
     * @param[in] _at     the pointer.
     * @return true if it is.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    bool
    char_traits_holds(
        const CharT* _text,
        std::size_t  _count,
        const CharT* _at
    ) RE_STD_NOEXCEPT
    {
        #if RE_STD_HAS_IS_CONSTANT_EVALUATED
            // in a constant expression pointers into different arrays have no
            // order
            if (re_std::is_constant_evaluated())
            {
                #if ( defined(__GNUC__) || defined(__clang__) )
                    // the compiler says which have one
                    if (!__builtin_constant_p( (_text <= _at) &&
                                               (_at <= _text + _count) ))
                    {
                        return false;
                    }
                #else
                    // they may be compared with == there
                    for (std::size_t i = 0; i <= _count; ++i)
                    {
                        if (_text + i == _at)
                        {
                            return true;
                        }
                    }

                    return false;
                #endif
            }
        #endif

        return ( (!(_at < _text)) &&
                 (!(_text + _count < _at)) );
    }

    // char_traits_base
    //   class: parameterised implementation of the char_traits static
    // surface shared by every specialisation. CharT is the character
    // type; IntT is the matching int_type. Each public specialisation
    // derives from an instantiation of this and supplies only the
    // members whose value the standard mandates (int_type, eof()).
    template<typename CharT,
             typename IntT>
    struct char_traits_base
    {
        // char_type
        //   type: CharT, the character type.
        typedef CharT char_type;

        // int_type
        //   type: IntT, a type that holds every character and eof.
        typedef IntT int_type;

        // state_type
        //   type: std::mbstate_t, where a conversion between narrow and wide
        // characters stands.
        typedef std::mbstate_t state_type;

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            // off_type
            //   type: streamoff, a distance in a stream.
            typedef streamoff off_type;

            // pos_type
            //   type: streampos, a place in a stream.
            typedef streampos pos_type;
        #endif

        /**
         * @brief Assigns the character _c to _r.
         *
         * @param[out] _r  the character to assign.
         * @param[in]  _c  the value.
         */
        static RE_STD_CONSTEXPR_CPP14
        void assign(
            char_type&       _r,
            const char_type& _c
        ) RE_STD_NOEXCEPT
        {
            _r = _c;

            return;
        }

        /**
         * @brief Tests whether two characters are equal.
         *
         * @param[in] _a  the first character.
         * @param[in] _b  the second character.
         * @return true when _a == _b.
         */
        static RE_STD_CONSTEXPR
        bool eq(
            const char_type& _a,
            const char_type& _b
        ) RE_STD_NOEXCEPT
        {
            return _a == _b;
        }

        /**
         * @brief Tests whether _a orders before _b.
         *
         * @param[in] _a  the first character.
         * @param[in] _b  the second character.
         * @return true when _a < _b.
         */
        static RE_STD_CONSTEXPR
        bool lt(
            const char_type& _a,
            const char_type& _b
        ) RE_STD_NOEXCEPT
        {
            return _a < _b;
        }

        /**
         * @brief Compares the _count characters from _s1 and from _s2
         *        lexicographically.
         *
         * @param[in] _s1     the first characters.
         * @param[in] _s2     the second characters.
         * @param[in] _count  how many characters.
         * @return negative, zero or positive as _s1's characters order before,
         *         equal or after _s2's.
         */
        static RE_STD_CONSTEXPR_CPP14
        int compare(
            const char_type* _s1,
            const char_type* _s2,
            std::size_t      _count
        ) RE_STD_NOEXCEPT
        {
            for (std::size_t i = 0; i < _count; ++i)
            {
                if (lt(_s1[i], _s2[i]))
                {
                    return -1;
                }

                if (lt(_s2[i], _s1[i]))
                {
                    return 1;
                }
            }

            return 0;
        }

        /**
         * @brief Counts the characters before the null terminator.
         *
         * @param[in] _s  the string, null-terminated.
         * @return the number of characters before the first null.
         */
        static RE_STD_CONSTEXPR_CPP14
        std::size_t length(
            const char_type* _s
        ) RE_STD_NOEXCEPT
        {
            std::size_t n = 0;
            while (!eq(_s[n], char_type()))
            {
                ++n;
            }

            return n;
        }

        /**
         * @brief Finds _c among the first _count characters from _s.
         *
         * @param[in] _s      the characters.
         * @param[in] _count  how many characters.
         * @param[in] _c      the character.
         * @return a pointer to the first _c found, or null.
         */
        static RE_STD_CONSTEXPR_CPP14
        const char_type* find(
            const char_type* _s,
            std::size_t      _count,
            const char_type& _c
        ) RE_STD_NOEXCEPT
        {
            for (std::size_t i = 0; i < _count; ++i)
            {
                if (eq(_s[i], _c))
                {
                    return _s + i;
                }
            }

            return 0;
        }

        /**
         * @brief Copies _count characters from _src to _dst, the ranges allowed
         *        to overlap.
         *
         * @param[out] _dst    where to write.
         * @param[in]  _src    what to copy.
         * @param[in]  _count  how many characters.
         * @return _dst.
         */
        static RE_STD_CONSTEXPR_CPP14
        char_type* move(
            char_type*       _dst,
            const char_type* _src,
            std::size_t      _count
        ) RE_STD_NOEXCEPT
        {
            if (!internal::char_traits_holds(_src, _count, _dst))
            {
                for (std::size_t i = 0; i < _count; ++i)
                {
                    assign(_dst[i],
                           _src[i]);
                }
            }
            else
            {
                for (std::size_t i = _count; i != 0; --i)
                {
                    assign(_dst[i - 1],
                           _src[i - 1]);
                }
            }

            return _dst;
        }

        /**
         * @brief Copies _count characters from _src to _dst.
         *
         * @param[out] _dst    where to write.
         * @param[in]  _src    what to copy.
         * @param[in]  _count  how many characters.
         * @pre    The two ranges do not overlap.
         * @return _dst.
         */
        static RE_STD_CONSTEXPR_CPP14
        char_type* copy(
            char_type*       _dst,
            const char_type* _src,
            std::size_t      _count
        ) RE_STD_NOEXCEPT
        {
            for (std::size_t i = 0; i < _count; ++i)
            {
                assign(_dst[i],
                       _src[i]);
            }

            return _dst;
        }

        /**
         * @brief Writes _count copies of the character _c from _s.
         *
         * @param[out] _s      where to write.
         * @param[in]  _count  how many characters.
         * @param[in]  _c      the character.
         * @return _s.
         */
        static RE_STD_CONSTEXPR_CPP14
        char_type* assign(
            char_type*  _s,
            std::size_t _count,
            char_type   _c
        ) RE_STD_NOEXCEPT
        {
            for (std::size_t i = 0; i < _count; ++i)
            {
                assign(_s[i],
                       _c);
            }

            return _s;
        }

        /**
         * @brief Narrows an int_type back to its char_type.
         *
         * @param[in] _i  the value.
         * @return the character _i holds.
         */
        static RE_STD_CONSTEXPR
        char_type to_char_type(
            const int_type& _i
        ) RE_STD_NOEXCEPT
        {
            return static_cast<char_type>(_i);
        }

        /**
         * @brief Widens a char_type to its int_type.
         *
         * @param[in] _c  the character.
         * @return the int_type that holds _c.
         */
        static RE_STD_CONSTEXPR
        int_type to_int_type(
            const char_type& _c
        ) RE_STD_NOEXCEPT
        {
            return static_cast<int_type>(_c);
        }

        /**
         * @brief Tests whether two int_type values are equal; eof equals only
         *        eof.
         *
         * @param[in] _a  the first value.
         * @param[in] _b  the second value.
         * @return true when _a and _b are equal.
         */
        static RE_STD_CONSTEXPR
        bool eq_int_type(
            const int_type& _a,
            const int_type& _b
        ) RE_STD_NOEXCEPT
        {
            return _a == _b;
        }
    };

}  // internal


//==============================================================================
// 2.  INTERNAL: THE LIBRARY'S COPIES
//==============================================================================

namespace internal
{

    /**
     * @brief Tells whether a function of the C library may be called: at run
     *        time, and in what no constant expression can reach.
     *
     * @return true where it may.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    char_traits_may_call() RE_STD_NOEXCEPT
    {
        #if !RE_STD_LANG_IS_CPP14_OR_HIGHER
            return true;
        #elif RE_STD_HAS_IS_CONSTANT_EVALUATED
            return !re_std::is_constant_evaluated();
        #else
            return false;
        #endif
    }

    // char_traits_fast
    //   class: char_traits_base for a character that is a number, whose copies
    // memcpy and memmove can make.
    template<typename CharT,
             typename IntT>
    struct char_traits_fast
        : char_traits_base<CharT, IntT>
    {
        // base
        //   type: the plain operations.
        typedef char_traits_base<CharT, IntT> base;

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // comparison_category
            //   type: strong_ordering: equal characters are the same one.
            typedef std::strong_ordering comparison_category;
        #endif

        /**
         * @brief Copies _count characters from _src to _dst, the ranges allowed
         *        to overlap.
         *
         * @param[out] _dst    where to write.
         * @param[in]  _src    what to copy.
         * @param[in]  _count  how many characters.
         * @return _dst.
         */
        static RE_STD_CONSTEXPR_CPP14
        CharT*
        move(
            CharT*       _dst,
            const CharT* _src,
            std::size_t  _count
        ) RE_STD_NOEXCEPT
        {
            if ( (_count != 0) &&
                 (char_traits_may_call()) )
            {
                std::memmove(_dst,
                             _src,
                             _count * sizeof(CharT));

                return _dst;
            }

            return base::move(_dst,
                              _src,
                              _count);
        }

        /**
         * @brief Copies _count characters from _src to _dst.
         *
         * @param[out] _dst    where to write.
         * @param[in]  _src    what to copy.
         * @param[in]  _count  how many characters.
         * @pre    The two ranges do not overlap.
         * @return _dst.
         */
        static RE_STD_CONSTEXPR_CPP14
        CharT*
        copy(
            CharT*       _dst,
            const CharT* _src,
            std::size_t  _count
        ) RE_STD_NOEXCEPT
        {
            if ( (_count != 0) &&
                 (char_traits_may_call()) )
            {
                std::memcpy(_dst,
                            _src,
                            _count * sizeof(CharT));

                return _dst;
            }

            return base::copy(_dst,
                              _src,
                              _count);
        }
    };

}  // internal


//==============================================================================
// 3.  GENERIC PRIMARY TEMPLATE
//==============================================================================

// char_traits
//   class: generic primary template. Best-effort traits for any
// char-like CharT. The standard leaves the primary template's
// behaviour unspecified and only mandates the explicit specialisations
// below; this generic body is a courtesy so user-defined narrow
// char-like types work with basic_string_view. int_type defaults to a
// signed integer wide enough to hold a sentinel distinct from any
// value.
template<typename CharT>
struct char_traits
    : internal::char_traits_base<CharT, long>
{
    // char_type
    //   type: CharT, the character type.
    typedef CharT char_type;

    // int_type
    //   type: long, a type that holds every character and eof.
    typedef long int_type;

    /**
     * @brief Returns the end-of-file value of the generic traits.
     *
     * @return the int_type that is no character.
     */
    static RE_STD_CONSTEXPR
    int_type eof() RE_STD_NOEXCEPT
    {
        return static_cast<int_type>(-1);
    }

    /**
     * @brief Returns _i, or a value that is not eof where _i is eof.
     *
     * @param[in] _i  the value.
     * @return _i when it is not eof, else a value that is not eof.
     */
    static RE_STD_CONSTEXPR
    int_type not_eof(
        const int_type& _i
    ) RE_STD_NOEXCEPT
    {
        return eq_int_type(_i,
                           eof()) ? static_cast<int_type>(0) : _i;
    }

    using internal::char_traits_base<CharT, long>::eq_int_type;
};


//==============================================================================
// 4.  char SPECIALISATION  (C++98)
//==============================================================================

// char_traits<char>
//   class: traits for the narrow character type. int_type is int;
// eof() is the conventional -1 (EOF). The standard requires lt() to
// compare as unsigned char, so the comparison overrides the base.
template<>
struct char_traits<char>
    : internal::char_traits_fast<char, int>
{
    /**
     * @brief Tests whether _a orders before _b, compared as unsigned char, as
     *        char_traits<char> requires.
     *
     * @param[in] _a  the first character.
     * @param[in] _b  the second character.
     * @return true when (unsigned char)_a < (unsigned char)_b.
     */
    static RE_STD_CONSTEXPR
    bool lt(
        const char& _a,
        const char& _b
    ) RE_STD_NOEXCEPT
    {
        return static_cast<unsigned char>(_a) < static_cast<unsigned char>(_b);
    }

    /**
     * @brief Compares the _count characters from _s1 and from _s2
     *        lexicographically as unsigned char, by lt above.
     *
     * @param[in] _s1     the first characters.
     * @param[in] _s2     the second characters.
     * @param[in] _count  how many characters.
     * @return negative, zero or positive as _s1's characters order before,
     *         equal or after _s2's.
     */
    static RE_STD_CONSTEXPR_CPP14
    int
    compare(
        const char* _s1,
        const char* _s2,
        std::size_t _count
    ) RE_STD_NOEXCEPT
    {
        if ( (_count != 0) &&
             (internal::char_traits_may_call()) )
        {
            return std::memcmp(_s1,
                               _s2,
                               _count);
        }

        for (std::size_t i = 0; i < _count; ++i)
        {
            if (lt(_s1[i], _s2[i]))
            {
                return -1;
            }

            if (lt(_s2[i], _s1[i]))
            {
                return 1;
            }
        }

        return 0;
    }

    /**
     * @brief Counts the characters before the null terminator.
     *
     * @param[in] _s  the string, null-terminated.
     * @return the number of characters before the first null.
     */
    static RE_STD_CONSTEXPR_CPP14
    std::size_t
    length(
        const char* _s
    ) RE_STD_NOEXCEPT
    {
        if (internal::char_traits_may_call())
        {
            return std::strlen(_s);
        }

        return internal::char_traits_base<char, int>::length(_s);
    }

    /**
     * @brief Finds _c among the first _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _count  how many characters.
     * @param[in] _c      the character.
     * @return a pointer to the first _c found, or null.
     */
    static RE_STD_CONSTEXPR_CPP14
    const char*
    find(
        const char* _s,
        std::size_t _count,
        const char& _c
    ) RE_STD_NOEXCEPT
    {
        if ( (_count != 0) &&
             (internal::char_traits_may_call()) )
        {
            return static_cast<const char*>(
                std::memchr(_s,
                            static_cast<unsigned char>(_c),
                            _count));
        }

        return internal::char_traits_base<char, int>
            ::find(_s, _count, _c);
    }

    /**
     * @brief Widens a char through unsigned char, so the high bit does not
     *        extend the sign.
     *
     * @param[in] _c  the character.
     * @return _c as an int in 0 to UCHAR_MAX.
     */
    static RE_STD_CONSTEXPR
    int to_int_type(
        const char& _c
    ) RE_STD_NOEXCEPT
    {
        return static_cast<int>(static_cast<unsigned char>(_c));
    }

    /**
     * @brief Returns the end-of-file value for char.
     *
     * @return the int_type value that is no char.
     */
    static RE_STD_CONSTEXPR
    int eof() RE_STD_NOEXCEPT
    {
        return static_cast<int>(-1);
    }

    /**
     * @brief Returns _i, or a value that is not eof where _i is eof.
     *
     * @param[in] _i  the value.
     * @return _i when it is not eof, else a value that is not eof.
     */
    static RE_STD_CONSTEXPR
    int not_eof(
        const int& _i
    ) RE_STD_NOEXCEPT
    {
        return eq_int_type(_i,
                           eof()) ? 0 : _i;
    }
};


//==============================================================================
// 5.  wchar_t SPECIALISATION  (C++98)
//==============================================================================

// char_traits<wchar_t>
//   class: traits for the wide character type. int_type is wint_t and
// eof() is WEOF, both from <cwchar>.
template<>
struct char_traits<wchar_t>
    : internal::char_traits_fast<wchar_t, wint_t>
{
    /**
     * @brief Compares the _count characters from _s1 and from _s2
     *        lexicographically.
     *
     * @param[in] _s1     the first characters.
     * @param[in] _s2     the second characters.
     * @param[in] _count  how many characters.
     * @return negative, zero or positive as _s1's characters order before,
     *         equal or after _s2's.
     */
    static RE_STD_CONSTEXPR_CPP14
    int
    compare(
        const wchar_t* _s1,
        const wchar_t* _s2,
        std::size_t    _count
    ) RE_STD_NOEXCEPT
    {
        if ( (_count != 0) &&
             (internal::char_traits_may_call()) )
        {
            return std::wmemcmp(_s1,
                                _s2,
                                _count);
        }

        return internal::char_traits_base<wchar_t, wint_t>
            ::compare(_s1, _s2, _count);
    }

    /**
     * @brief Counts the characters before the null terminator.
     *
     * @param[in] _s  the string, null-terminated.
     * @return the number of characters before the first null.
     */
    static RE_STD_CONSTEXPR_CPP14
    std::size_t
    length(
        const wchar_t* _s
    ) RE_STD_NOEXCEPT
    {
        if (internal::char_traits_may_call())
        {
            return std::wcslen(_s);
        }

        return internal::char_traits_base<wchar_t, wint_t>::length(_s);
    }

    /**
     * @brief Finds _c among the first _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _count  how many characters.
     * @param[in] _c      the character.
     * @return a pointer to the first _c found, or null.
     */
    static RE_STD_CONSTEXPR_CPP14
    const wchar_t*
    find(
        const wchar_t* _s,
        std::size_t    _count,
        const wchar_t& _c
    ) RE_STD_NOEXCEPT
    {
        if ( (_count != 0) &&
             (internal::char_traits_may_call()) )
        {
            return std::wmemchr(_s,
                                _c,
                                _count);
        }

        return internal::char_traits_base<wchar_t, wint_t>
            ::find(_s, _count, _c);
    }

    /**
     * @brief Returns the end-of-file value for wchar_t.
     *
     * @return the int_type value that is no wchar_t.
     */
    static RE_STD_CONSTEXPR
    wint_t eof() RE_STD_NOEXCEPT
    {
        return static_cast<wint_t>(WEOF);
    }

    /**
     * @brief Returns _i, or a value that is not eof where _i is eof.
     *
     * @param[in] _i  the value.
     * @return _i when it is not eof, else a value that is not eof.
     */
    static RE_STD_CONSTEXPR
    wint_t not_eof(
        const wint_t& _i
    ) RE_STD_NOEXCEPT
    {
        return eq_int_type(_i,
                           eof()) ? static_cast<wint_t>(0) : _i;
    }
};


//==============================================================================
// 6.  char16_t / char32_t SPECIALISATIONS  (C++11)
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// char_traits<char16_t>
//   class: traits for char16_t. int_type is uint_least16_t; eof() is
// the all-ones sentinel.
template<>
struct char_traits<char16_t>
    : internal::char_traits_fast<char16_t, uint_least16_t>
{
    /**
     * @brief Returns the end-of-file value for char16_t.
     *
     * @return the int_type value that is no char16_t.
     */
    static RE_STD_CONSTEXPR
    uint_least16_t eof() RE_STD_NOEXCEPT
    {
        return static_cast<uint_least16_t>(-1);
    }

    /**
     * @brief Returns _i, or a value that is not eof where _i is eof.
     *
     * @param[in] _i  the value.
     * @return _i when it is not eof, else a value that is not eof.
     */
    static RE_STD_CONSTEXPR
    uint_least16_t not_eof(
        const uint_least16_t& _i
    ) RE_STD_NOEXCEPT
    {
        return eq_int_type(_i, eof())
                   ? static_cast<uint_least16_t>(0)
                   : _i;
    }
};

// char_traits<char32_t>
//   class: traits for char32_t. int_type is uint_least32_t; eof() is
// the all-ones sentinel.
template<>
struct char_traits<char32_t>
    : internal::char_traits_fast<char32_t, uint_least32_t>
{
    /**
     * @brief Returns the end-of-file value for char32_t.
     *
     * @return the int_type value that is no char32_t.
     */
    static RE_STD_CONSTEXPR
    uint_least32_t eof() RE_STD_NOEXCEPT
    {
        return static_cast<uint_least32_t>(-1);
    }

    /**
     * @brief Returns _i, or a value that is not eof where _i is eof.
     *
     * @param[in] _i  the value.
     * @return _i when it is not eof, else a value that is not eof.
     */
    static RE_STD_CONSTEXPR
    uint_least32_t not_eof(
        const uint_least32_t& _i
    ) RE_STD_NOEXCEPT
    {
        return eq_int_type(_i, eof())
                   ? static_cast<uint_least32_t>(0)
                   : _i;
    }
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 7.  char8_t SPECIALISATION  (C++20)
//==============================================================================

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// char_traits<char8_t>
//   class: traits for the C++20 UTF-8 character type. int_type is
// unsigned int per the standard; eof() is the all-ones sentinel.
template<>
struct char_traits<char8_t>
    : internal::char_traits_fast<char8_t, unsigned int>
{
    /**
     * @brief Compares the _count characters from _s1 and from _s2
     *        lexicographically.
     *
     * @param[in] _s1     the first characters.
     * @param[in] _s2     the second characters.
     * @param[in] _count  how many characters.
     * @return negative, zero or positive as _s1's characters order before,
     *         equal or after _s2's.
     */
    static RE_STD_CONSTEXPR_CPP14
    int
    compare(
        const char8_t* _s1,
        const char8_t* _s2,
        std::size_t    _count
    ) RE_STD_NOEXCEPT
    {
        if ( (_count != 0) &&
             (internal::char_traits_may_call()) )
        {
            return std::memcmp(_s1,
                               _s2,
                               _count);
        }

        return internal::char_traits_base<char8_t, unsigned int>
            ::compare(_s1, _s2, _count);
    }

    /**
     * @brief Counts the characters before the null terminator.
     *
     * @param[in] _s  the string, null-terminated.
     * @return the number of characters before the first null.
     */
    static RE_STD_CONSTEXPR_CPP14
    std::size_t
    length(
        const char8_t* _s
    ) RE_STD_NOEXCEPT
    {
        if (internal::char_traits_may_call())
        {
            return std::strlen(reinterpret_cast<const char*>(_s));
        }

        return internal::char_traits_base<char8_t, unsigned int>::length(_s);
    }

    /**
     * @brief Finds _c among the first _count characters from _s.
     *
     * @param[in] _s      the characters.
     * @param[in] _count  how many characters.
     * @param[in] _c      the character.
     * @return a pointer to the first _c found, or null.
     */
    static RE_STD_CONSTEXPR_CPP14
    const char8_t*
    find(
        const char8_t* _s,
        std::size_t    _count,
        const char8_t& _c
    ) RE_STD_NOEXCEPT
    {
        if ( (_count != 0) &&
             (internal::char_traits_may_call()) )
        {
            return static_cast<const char8_t*>(
                std::memchr(_s,
                            static_cast<int>(_c),
                            _count));
        }

        return internal::char_traits_base<char8_t, unsigned int>
            ::find(_s, _count, _c);
    }

    /**
     * @brief Returns the end-of-file value for char8_t.
     *
     * @return the int_type value that is no char8_t.
     */
    static RE_STD_CONSTEXPR
    unsigned int eof() RE_STD_NOEXCEPT
    {
        return static_cast<unsigned int>(-1);
    }

    /**
     * @brief Returns _i, or a value that is not eof where _i is eof.
     *
     * @param[in] _i  the value.
     * @return _i when it is not eof, else a value that is not eof.
     */
    static RE_STD_CONSTEXPR
    unsigned int not_eof(
        const unsigned int& _i
    ) RE_STD_NOEXCEPT
    {
        return eq_int_type(_i,
                           eof()) ? 0u : _i;
    }
};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std   (added 2026-08-25 - was never closed)


#endif  // RE_STD_STRING_VIEW_CHAR_TRAITS_HPP
