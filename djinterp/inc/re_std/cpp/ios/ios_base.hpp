/*******************************************************************************
* djinterp [re_std]                                                 ios_base.hpp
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
*   iword(), pword() AND THE CALLBACKS are there since 2026-12-26, and failure
* with them, which waited for re_std's <string>: it takes re_std's string and
* std's, and derives from system_error, as from C++11 on.  Where there is no
* room for a word, iword gives a spare one that is 0, as the standard says, and
* has_lost_words() says so, for a stream class to set its badbit by.
*
*   DEFERRED, DELIBERATELY: imbue() and getloc(), which need <locale>.
*   Everything streambuf, istream and ostream actually need is present.
*
*   STD IS C++98; re_std STARTS AT C++11, as failure's base class does.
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
* path:      /inc/re_std/cpp/ios/ios_base.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_IOS_BASE_HPP
#define RE_STD_IOS_BASE_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
#include <new>      // nothrow

#if defined(RE_STD_COMPILER_MSVC)
    // msvc
    #include <intrin.h>  // _InterlockedIncrement
#endif

// re_std
#include "../system_error/system_error.hpp"  // system_error
#include "../utility/declval.hpp"            // declval
#include "./io_errc.hpp"                     // io_errc, make_error_code
#include "./stream_types.hpp"                // streamsize


namespace re_std
{

namespace internal
{

    // stream_word
    //   struct: what iword and pword give of one index.
    struct stream_word
    {
        long  number;
        void* pointer;
    };

    // stream_words
    //   class: the words of a stream, as many as the largest index asked.
    class stream_words
    {
    public:
        /**
         * @brief Makes no words.
         */
        stream_words() RE_STD_NOEXCEPT
            : lost(false),
              m_first(nullptr),
              m_size(0),
              m_spare()
        {}

        stream_words(
            const stream_words&
        ) = delete;

        stream_words&
        operator=(
            const stream_words&
        ) = delete;

        /**
         * @brief Gives the words back.
         */
        ~stream_words()
        {
            delete[] m_first;
        }

        /**
         * @brief Gives the words of _index, making room where there is none.
         *
         * @param[in] _index  the index.
         * @return the words, 0 and null at first; spare ones for a negative
         *         index, or where there is no room.
         */
        stream_word&
        at(
            int _index
        )
        {
            if ( (_index < 0) ||
                 ( (_index >= m_size) &&
                   (!grow(_index)) ) )
            {
                lost    = true;
                m_spare = stream_word();

                return m_spare;
            }

            return m_first[_index];
        }

        /**
         * @brief Gives a number that nobody else was given, whichever thread
         *        asks.
         *
         * @return the number.
         */
        static
        int
        next_index()
        {
            #if defined(RE_STD_COMPILER_MSVC)
                static long count = 0;

                return static_cast<int>(::_InterlockedIncrement(&count)) - 1;
            #else
                static int count = 0;

                return __atomic_fetch_add(&count,
                                          1,
                                          __ATOMIC_RELAXED);
            #endif
        }

        bool lost;  // whether at gave spare words

    private:
        /**
         * @brief Makes room for _index: for eight words, or twice as many as
         *        are asked.
         *
         * @param[in] _index  the index.
         * @return whether there was room.
         */
        bool
        grow(
            int _index
        )
        {
            const int half = static_cast<int>((~0u) >> 2);
            const int size = ( (_index < 4)
                               ? 8
                               : ( (_index < half)
                                   ? (2 * _index)
                                   : _index ) );

            stream_word* room = ( (_index >= size)
                                  ? nullptr
                                  : new (std::nothrow) stream_word[
                                        static_cast<std::size_t>(size)]() );

            if (!room)
            {
                return false;
            }

            for (int i = 0; i < m_size; ++i)
            {
                room[i] = m_first[i];
            }

            delete[] m_first;
            m_first = room;
            m_size  = size;

            return true;
        }

        stream_word* m_first;
        int          m_size;
        stream_word  m_spare;
    };

}  // internal

// ios_base
//   class: format state and the stream-wide enumerations, the words of a
// stream's own, and the exception of the stream classes.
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

    // ---- the words of a stream's own ---------------------------------

    /**
     * @brief Gives an index for iword and pword that nobody else was given.
     *
     * @return the index: 0 at the first call, one more at each other.
     */
    static
    int
    xalloc()
    {
        return internal_words::next_index();
    }

    /**
     * @brief Gives the stream's word of number _index, 0 until it is assigned.
     *
     * @note    A reference holds until the next call of iword or pword.
     *
     * @param[in] _index  the number, as xalloc gave it.
     * @return the word; a spare one where there is no room for it.
     */
    long&
    iword(
        int _index
    )
    {
        return m_words.at(_index).number;
    }

    /**
     * @brief Gives the stream's pointer of number _index, null until it is
     *        assigned.
     *
     * @note    A reference holds until the next call of iword or pword.
     *
     * @param[in] _index  the number, as xalloc gave it.
     * @return the pointer; a spare one where there is no room for it.
     */
    void*&
    pword(
        int _index
    )
    {
        return m_words.at(_index).pointer;
    }

    // event
    //   enum: what a callback is called for.
    enum event
    {
        erase_event,
        imbue_event,
        copyfmt_event
    };

    // event_callback
    //   type: a pointer to a function that is called for an event.
    typedef void (*event_callback)(
        event     _event,
        ios_base& _stream,
        int       _index
    );

    /**
     * @brief Has _function called with _index at each event of the stream, the
     *        last registered first.
     *
     * @note    Its last event is erase_event, from the destructor.
     *
     * @param[in] _function  the function, which must not throw.
     * @param[in] _index     the number that it is given.
     */
    void
    register_callback(
        event_callback _function,
        int            _index
    )
    {
        callback* added = new callback;

        added->function = _function;
        added->index    = _index;
        added->next     = m_callbacks;
        m_callbacks     = added;

        return;
    }

    // ---- what a stream throws ----------------------------------------

    // failure
    //   class: the exception of the stream classes.
    class failure
        : public system_error
    {
    public:
        /**
         * @brief Makes the exception of a message and a code.
         *
         * @param[in] _message  the message.
         * @param[in] _code     the code; io_errc::stream unless given.
         */
        explicit failure(
            const char*       _message,
            const error_code& _code = make_error_code(io_errc::stream)
        )
            : system_error(_code, _message)
        {}

        /**
         * @brief Makes the exception of a message in a string, re_std's or
         *        std's, and a code.
         *
         * @param[in] _message  the message.
         * @param[in] _code     the code; io_errc::stream unless given.
         */
        template<typename String,
                 typename = decltype(static_cast<const char*>(
                     declval<const String&>().c_str()))>
        explicit failure(
            const String&     _message,
            const error_code& _code = make_error_code(io_errc::stream)
        )
            : system_error(_code, _message.c_str())
        {}
    };

    /**
     * @brief Calls what was registered with erase_event, and gives back the
     *        words.
     */
    virtual ~ios_base()
    {
        call_back(erase_event);

        while (m_callbacks)
        {
            callback* next = m_callbacks->next;

            delete m_callbacks;
            m_callbacks = next;
        }
    }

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
          m_width(0),
          m_words(),
          m_callbacks(nullptr)
    {}

    /**
     * @brief Calls what was registered, the last first.
     *
     * @param[in] _event  the event.
     */
    void
    call_back(
        event _event
    )
    {
        for (callback* each = m_callbacks; each; each = each->next)
        {
            each->function(_event,
                           *this,
                           each->index);
        }

        return;
    }

    /**
     * @brief Says whether iword or pword had no room, since the last question.
     *
     * @return true if one of them gave a spare word.
     */
    bool
    has_lost_words()
    {
        const bool lost = m_words.lost;

        m_words.lost = false;

        return lost;
    }

private:
    // callback
    //   struct: a function registered, and the one registered before it.
    struct callback
    {
        event_callback function;
        int            index;
        callback*      next;
    };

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

    // internal_words
    //   type: the words, under a name that the flag `internal` does not hide.
    typedef re_std::internal::stream_words internal_words;

    fmtflags       m_flags;
    streamsize     m_precision;
    streamsize     m_width;
    internal_words m_words;
    callback*      m_callbacks;
};

}  // re_std

#endif  // floor, for now


#endif  // RE_STD_IOS_BASE_HPP
