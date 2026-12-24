/*******************************************************************************
* djinterp [re_std]                                              char_traits.hpp
*
* character traits header:
*   Provides re_std::char_traits<CharT> — the generic primary template
* plus the standard specialisations (char, wchar_t, char8_t, char16_t,
* char32_t). This is the string-view-supporting subset of the standard
* char_traits surface: it carries char_type, int_type, and the static
* comparison / search / copy operations that basic_string_view relies
* on. The off_type / pos_type / state_type members (used only by the
* iostream subsystem) and the C++20 comparison_category member are
* deliberately omitted — they are outside what <string_view> needs and
* would pull in <iosfwd> / <cwchar> / <compare>. See the module notes.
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
* char32_t int_type aliases (uint_least16_t / uint_least32_t). <cwchar>
* for wchar_t's int_type (wint_t) and WEOF.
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
* path:      /inc/re_std/cpp/string_view/char_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: SHARED TRAITS BASE
    ----------------------------
2.  GENERIC PRIMARY TEMPLATE
    ------------------------
3.  char SPECIALISATION  (C++98)
    ----------------------------
4.  wchar_t SPECIALISATION  (C++98)
    -------------------------------
5.  char16_t / char32_t SPECIALISATIONS  (C++11)
    --------------------------------------------
6.  char8_t SPECIALISATION  (C++20)
    -------------------------------
*/

#ifndef RE_STD_STRING_VIEW_CHAR_TRAITS_HPP
#define RE_STD_STRING_VIEW_CHAR_TRAITS_HPP 1

// std
// std (fundamental types only)
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "../ios/stream_types.hpp"  // streamoff, fpos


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

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // off_type, pos_type, state_type
        //   type: an offset in a stream of these characters, a position in
        // one, and the state of a multibyte conversion there, which a stream
        // buffer reads its own from ([char.traits.require]). From C++11, as
        // the stream types are.
        typedef streamoff            off_type;
        typedef fpos<std::mbstate_t> pos_type;
        typedef std::mbstate_t       state_type;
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
            if (_count == 0 || _dst == _src)
            {
                return _dst;
            }

            if (_dst < _src)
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
// 2.  GENERIC PRIMARY TEMPLATE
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
// 3.  char SPECIALISATION  (C++98)
//==============================================================================

// char_traits<char>
//   class: traits for the narrow character type. int_type is int;
// eof() is the conventional -1 (EOF). The standard requires lt() to
// compare as unsigned char, so the comparison overrides the base.
template<>
struct char_traits<char>
    : internal::char_traits_base<char, int>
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
     * @brief Compares the _count characters from _s1 and from _s2 as unsigned
     *        char, by lt above.
     *
     * @param[in] _s1     the first characters.
     * @param[in] _s2     the second characters.
     * @param[in] _count  how many characters.
     * @return negative, zero or positive as _s1's characters order before,
     *         equal or after _s2's.
     */
    static RE_STD_CONSTEXPR_CPP14
    int compare(
        const char* _s1,
        const char* _s2,
        std::size_t _count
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
// 4.  wchar_t SPECIALISATION  (C++98)
//==============================================================================

}  // re_std

// std (fundamental types — wchar_t int_type / WEOF)
#include <cwchar>  // wint_t, WEOF

namespace re_std
{
//   reopened 2026-08-25. The closing brace above exists so <cwchar> is
// included at global scope, but nothing reopened re_std afterwards,
// leaving char_traits<wchar_t> at global scope.

// char_traits<wchar_t>
//   class: traits for the wide character type. int_type is wint_t and
// eof() is WEOF, both from <cwchar>.
template<>
struct char_traits<wchar_t>
    : internal::char_traits_base<wchar_t, wint_t>
{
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
// 5.  char16_t / char32_t SPECIALISATIONS  (C++11)
//==============================================================================

}  // re_std

// re_std (uint_least16_t / uint_least32_t), at global scope: the header
// opens namespace re_std itself
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../cstdint/cstdint.hpp"  // uint_least16_t, uint_least32_t
#endif

// opened outside the C++11 gate below: the brace closing it is outside it
namespace re_std
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// char_traits<char16_t>
//   class: traits for char16_t. int_type is uint_least16_t; eof() is
// the all-ones sentinel.
template<>
struct char_traits<char16_t>
    : internal::char_traits_base<char16_t, uint_least16_t>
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
    : internal::char_traits_base<char32_t, uint_least32_t>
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
// 6.  char8_t SPECIALISATION  (C++20)
//==============================================================================

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// char_traits<char8_t>
//   class: traits for the C++20 UTF-8 character type. int_type is
// unsigned int per the standard; eof() is the all-ones sentinel.
template<>
struct char_traits<char8_t>
    : internal::char_traits_base<char8_t, unsigned int>
{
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
