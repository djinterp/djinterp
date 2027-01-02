/*******************************************************************************
* re_std [ios]                                                  stream_types.hpp
*
* stream_types support header:
*   the stream position and size types: streamoff, streamsize, fpos<StateT>,
* and the streampos family.
*
*   WHY fpos IS A CLASS AND NOT AN INTEGER.
*   A byte offset is not enough to describe a position in a multibyte or
* stateful encoding: resuming mid-stream needs the CONVERSION STATE as well -
* which shift state a shift-JIS or ISO-2022 stream was in, how much of a
* multi-unit sequence had been consumed.  fpos carries an offset AND a
* mbstate_t, which is why seekpos takes an fpos and seekoff takes a bare
* streamoff.  Collapsing them would silently break every stateful encoding.
*
*   THE ARITHMETIC IS DELIBERATELY ASYMMETRIC, and it is not an oversight:
*     fpos +/- streamoff  ->  fpos          (move within the stream)
*     fpos  -  fpos       ->  streamoff     (distance between positions)
*     fpos  +  fpos       ->  does not exist
*   Adding two positions is meaningless, so std does not define it.  This is
* the same shape as pointer arithmetic and for the same reason.
*
*   streamsize IS SIGNED.  It looks like it should be unsigned - it is a count
* - but it must be able to express -1 as a failure return from xsgetn and
* friends, and it must be comparable against streamoff without a signedness
* conversion.  std makes it signed; re_std follows rather than "improving" it.
*
*   STD IS C++98; re_std IS C++98.
*
* HOW TO USE
* ----------
*   Include this header for re_std::streamoff, re_std::streamsize, re_std::fpos
* and re_std::streampos, part of re_std's <ios>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/ios/stream_types.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_IOS_STREAM_TYPES_HPP
#define RE_STD_IOS_STREAM_TYPES_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER


// std
//   mbstate_t is a C library type; <cwchar> is the portable spelling and is
// available in C++98.
#include <cwchar>  // mbstate_t
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_integral

namespace re_std
{

// streamoff
//   typedef: a signed offset in a stream, wide enough for the largest file
// the platform supports.
#if RE_STD_HAS_LONG_LONG
    //   RE_STD_HAS_LONG_LONG is 1 on every mainstream compiler even at C++98,
    // where `long long` is an extension rather than a standard type - so
    // -Wpedantic emits "ISO C++ 1998 does not support 'long long'" here.
    // config.hpp's shared pair suppresses it where it applies.
    RE_STD_LONG_LONG_DIAG_PUSH
    // streamoff
    //   type: long long, where the platform has it.
    typedef long long streamoff;
    RE_STD_LONG_LONG_DIAG_POP
#else
    // streamoff
    //   type: long, where the platform has no long long.
    typedef long streamoff;
#endif

// streamsize
//   typedef: a signed count of characters.  Signed on purpose - see the
// header note.
typedef streamoff streamsize;

// fpos
//   class: a stream position - an offset plus the conversion state needed to
// resume decoding there.
template<typename StateT>
class fpos
{
    streamoff m_offset;
    StateT    m_state;

public:
    /**
     * @brief Makes the position at offset 0, its state value-initialized.
     */
    fpos()
        : m_offset(0),
          m_state()
    {}

    /**
     * @brief Makes the position at offset _off, its state value-initialized.
     *
     * @param[in] _off  the offset.
     */
    fpos(
        streamoff _off
    )
        : m_offset(_off),
          m_state()
    {}

    /**
     * @brief Converts the position to its offset.
     *
     * @return the offset.
     */
    operator streamoff() const
    {
        return m_offset;
    }

    /**
     * @brief Returns the conversion state kept with the position.
     *
     * @return the state.
     */
    StateT state() const
    {
        return m_state;
    }

    /**
     * @brief Replaces the conversion state kept with the position.
     *
     * @param[in] _value  the new state.
     */
    void state(
        StateT _value
    )
    {
        m_state = _value;

        return;
    }

    /**
     * @brief Moves the position forward by _off.
     *
     * @param[in] _off  the distance; negative moves back.
     * @return *this.
     */
    fpos& operator+=(
        streamoff _off
    )
    {
        m_offset += _off;

        return *this;
    }

    /**
     * @brief Moves the position back by _off.
     *
     * @param[in] _off  the distance; negative moves forward.
     * @return *this.
     */
    fpos& operator-=(
        streamoff _off
    )
    {
        m_offset -= _off;

        return *this;
    }

    /**
     * @brief Returns the position _off ahead of this one.
     *
     * @note    The offset is a deduced integral, and has to be: fpos converts
     *          to streamoff, so with a streamoff parameter pos + 50 would tie
     *          with the built-in long long + int and be ambiguous. Exact
     *          matches on both sides let the member win.
     *
     * @param[in] _off  the distance, of any integral type.
     * @return the new position.
     */
    template<typename Int>
    typename enable_if<is_integral<Int>::value, fpos>::type operator+(
        Int _off
    ) const
    {
        fpos tmp(*this);
        tmp += static_cast<streamoff>(_off);

        return tmp;
    }

    /**
     * @brief Returns the position _off before this one.
     *
     * @param[in] _off  the distance, of any integral type.
     * @return the new position.
     */
    template<typename Int>
    typename enable_if<is_integral<Int>::value, fpos>::type operator-(
        Int _off
    ) const
    {
        fpos tmp(*this);
        tmp -= static_cast<streamoff>(_off);

        return tmp;
    }

    /**
     * @brief Returns the distance from _other to this position.
     *
     * @note    A position minus a position is a distance; two positions do not
     *          add.
     *
     * @param[in] _other  the earlier position.
     * @return the difference of the offsets.
     */
    streamoff operator-(
        const fpos& _other
    ) const
    {
        return m_offset - _other.m_offset;
    }
};

/**
 * @brief Tests two positions for equality, by offset.
 *
 * @param[in] _a  the first position.
 * @param[in] _b  the second position.
 * @return true when the offsets are equal.
 */
template<typename StateT>
bool
operator==(
    const fpos<StateT>& _a,
    const fpos<StateT>& _b
)
{
    return static_cast<streamoff>(_a) == static_cast<streamoff>(_b);
}

/**
 * @brief Tests two positions for inequality, by offset.
 *
 * @param[in] _a  the first position.
 * @param[in] _b  the second position.
 * @return !(_a == _b).
 */
template<typename StateT>
bool
operator!=(
    const fpos<StateT>& _a,
    const fpos<StateT>& _b
)
{
    return !(_a == _b);
}

// streampos
//   type: a position in a char stream.
typedef fpos<std::mbstate_t> streampos;

// wstreampos
//   type: a position in a wchar_t stream.
typedef fpos<std::mbstate_t> wstreampos;

// u16streampos
//   type: a position in a char16_t stream.
typedef fpos<std::mbstate_t> u16streampos;

// u32streampos
//   type: a position in a char32_t stream.
typedef fpos<std::mbstate_t> u32streampos;

}

#endif  // floor, for now


#endif  // RE_STD_IOS_STREAM_TYPES_HPP
