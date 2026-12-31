/*******************************************************************************
* re_std [ios]                                                      ios_base.hpp
*
* ios_base class header:
*   ios_base - the non-template base of every stream: format flags, stream
* state, and the open-mode and seek-direction enumerations.
*
*   THE FOUR TYPES ARE BITMASK TYPES, NOT ENUMS, and the difference is
* observable.  [bitmask.types] requires that |, &, ^, ~, |=, &=, ^= all work
* and all yield the bitmask type again.  A plain `enum` does not: `in | out`
* would decay to int and `mode & openmode::binary` would not compile against a
* parameter of the enum type.  A scoped `enum class` does not either, without
* the operators.  So each one is a distinct type with a full operator set -
* which is exactly what lets `ios_base::in | ios_base::binary` be passed where
* an openmode is expected.
*
*   WHY NOT enum class HERE.  std specifies these as unspecified bitmask types
* usable unqualified as `ios_base::in`, and legacy code passes them as ints in
* places.  A scoped enumeration would break that spelling.  re_std matches
* std's observable interface rather than modernising it, which is the whole
* premise of the library.
*
*   setf(flags, mask) IS NOT setf(flags).  The two-argument form CLEARS the
* mask first and then sets - it is how you switch between mutually exclusive
* alternatives like dec/oct/hex, which live in one basefield group.  The
* one-argument form only ORs in.  Calling the wrong one leaves two base flags
* set at once, and the resulting format is unspecified.  This trips people up
* often enough to be worth stating here.
*
*   DEFERRED, DELIBERATELY, three things - all tracked on the roadmap rather
* than stubbed out with something that merely looks like it works:
*     imbue() / getloc()             need <locale>
*     iword / pword / callbacks      need a growable per-stream array
*     ios_base::failure              needs re_std::string (and, from C++11,
*                                    system_error) - a const char*-only
*                                    stand-in would not be the type std
*                                    specifies, so catch clauses would still
*                                    not match a real implementation
*   Everything streambuf, istream and ostream actually need is present.
*
*   STD IS C++98; re_std IS C++98.
*
* HOW TO USE
* ----------
*   Include this header for re_std::fmtflags, re_std::iostate, re_std::openmode
* and re_std::seekdir, part of re_std's <ios>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ios/ios_base.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef RE_STD_IOS_BASE_HPP
#define RE_STD_IOS_BASE_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits
#include "./stream_types.hpp"              // streamsize


namespace re_std
{

// ios_base
//   class: format state and the stream-wide enumerations.
class ios_base
{
public:
    // ---- bitmask types -----------------------------------------------
    //   each is a distinct type with a full operator set, so that
    // `ios_base::in | ios_base::binary` yields an openmode rather than an int.

    // fmtflags
    //   type: unsigned int, the bitmask of format flags.
    typedef unsigned int fmtflags;

    // iostate
    //   type: unsigned int, the bitmask of stream state bits.
    typedef unsigned int iostate;

    // openmode
    //   type: unsigned int, the bitmask of open modes.
    typedef unsigned int openmode;

    // seekdir
    //   type: unsigned int, the seek direction.
    typedef unsigned int seekdir;

    // format flags
    static const fmtflags boolalpha  = 0x0001;
    static const fmtflags dec        = 0x0002;
    static const fmtflags fixed      = 0x0004;
    static const fmtflags hex        = 0x0008;
    static const fmtflags internal   = 0x0010;
    static const fmtflags left       = 0x0020;
    static const fmtflags oct        = 0x0040;
    static const fmtflags right      = 0x0080;
    static const fmtflags scientific = 0x0100;
    static const fmtflags showbase   = 0x0200;
    static const fmtflags showpoint  = 0x0400;
    static const fmtflags showpos    = 0x0800;
    static const fmtflags skipws     = 0x1000;
    static const fmtflags unitbuf    = 0x2000;
    static const fmtflags uppercase  = 0x4000;

    //   the three GROUPS. These exist so setf(flag, group) can clear the
    // whole group before setting, which is the only correct way to switch
    // between mutually exclusive alternatives - see the header note.
    static const fmtflags adjustfield = left | right | internal;
    static const fmtflags basefield   = dec | oct | hex;
    static const fmtflags floatfield  = scientific | fixed;

    // stream state
    static const iostate goodbit = 0x0;
    static const iostate badbit  = 0x1;
    static const iostate eofbit  = 0x2;
    static const iostate failbit = 0x4;

    // open mode
    static const openmode app    = 0x01;
    static const openmode ate    = 0x02;
    static const openmode binary = 0x04;
    static const openmode in     = 0x08;
    static const openmode out    = 0x10;
    static const openmode trunc  = 0x20;

    // seek direction
    static const seekdir beg = 0;
    static const seekdir cur = 1;
    static const seekdir end = 2;

    // ---- format state ------------------------------------------------
    /**
     * @brief Returns the format flags.
     *
     * @return the flags.
     */
    fmtflags flags() const
    {
        return m_flags;
    }

    /**
     * @brief Replaces the format flags with _value.
     *
     * @param[in] _value  the new flags.
     * @return the flags before.
     */
    fmtflags flags(
        fmtflags _value
    )
    {
        const fmtflags old = m_flags;
        m_flags = _value;

        return old;
    }

    /**
     * @brief Sets the bits of _value in the format flags, leaving the others.
     *
     * @note    It only ORs; use setf(_value, _mask) to switch within a group
     *          such as dec, oct and hex.
     *
     * @param[in] _value  the bits to set.
     * @return the flags before.
     */
    fmtflags setf(
        fmtflags _value
    )
    {
        const fmtflags old = m_flags;
        m_flags |= _value;

        return old;
    }

    /**
     * @brief Clears the bits of _mask in the format flags, then sets those of
     *        _value within it.
     *
     * @note    The form that makes dec, oct and hex exclusive: setf(hex,
     *          basefield).
     *
     * @param[in] _value  the bits to set.
     * @param[in] _mask   the group to clear first.
     * @return the flags before.
     */
    fmtflags setf(
        fmtflags _value,
        fmtflags _mask
    )
    {
        const fmtflags old = m_flags;
        m_flags &= static_cast<fmtflags>(~_mask);
        m_flags |= (_value & _mask);

        return old;
    }

    /**
     * @brief Clears the bits of _mask in the format flags.
     *
     * @param[in] _mask  the bits to clear.
     */
    void unsetf(
        fmtflags _mask
    )
    {
        m_flags &= static_cast<fmtflags>(~_mask);

        return;
    }

    /**
     * @brief Returns the precision for floating-point output.
     *
     * @return the precision.
     */
    streamsize precision() const
    {
        return m_precision;
    }

    /**
     * @brief Replaces the precision for floating-point output.
     *
     * @param[in] _value  the new precision.
     * @return the precision before.
     */
    streamsize precision(
        streamsize _value
    )
    {
        const streamsize old = m_precision;
        m_precision = _value;

        return old;
    }

    /**
     * @brief Returns the field width for the next output.
     *
     * @return the width.
     */
    streamsize width() const
    {
        return m_width;
    }

    /**
     * @brief Replaces the field width for the next output.
     *
     * @param[in] _value  the new width.
     * @return the width before.
     */
    streamsize width(
        streamsize _value
    )
    {
        const streamsize old = m_width;
        m_width = _value;

        return old;
    }

    //   ios_base::failure IS DEFERRED, not forgotten. Its constructors take
    // a `const string&`, and C++11 re-based it on system_error - so it needs
    // re_std::string, which does not exist yet (<string> is roadmap 49). A
    // `const char*`-only stand-in would compile but would not be the type std
    // specifies, and code catching ios_base::failure would still not catch
    // what a real implementation throws. Tracked rather than faked; nothing
    // in streambuf, istream or ostream needs it to exist.

protected:
    /**
     * @brief Makes the base's state with std's defaults: skipws | dec,
     *        precision 6, width 0.
     *
     * @note    Protected, as in std: ios_base is a base class, never made on
     *          its own.
     */
    ios_base()
        : m_flags(skipws | dec),
          m_precision(6),
          m_width(0)
    {}

    /**
     * @brief Destroys the base's state.
     */
    ~ios_base()
    {}

private:
    /**
     * @brief Declared and not defined: a stream's state belongs to that stream,
     *        so ios_base does not copy.
     */
    ios_base(
        const ios_base&
    );

    /**
     * @brief Declared and not defined: ios_base does not copy-assign.
     *
     * @return never returns; not defined.
     */
    ios_base& operator=(
        const ios_base&
    );

    fmtflags   m_flags;
    streamsize m_precision;
    streamsize m_width;
};

}  // re_std

#endif  // floor, for now


#endif  // RE_STD_IOS_BASE_HPP
