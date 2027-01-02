/*******************************************************************************
* re_std [streambuf]                                         basic_streambuf.hpp
*
* basic_streambuf class header:
*   basic_streambuf - the buffer abstraction every stream sits on.
*
*   THE SHAPE IS SIX POINTERS, and understanding them is understanding the
* whole class:
*
*     get area:  eback() <= gptr() <= egptr()
*                 |          |         |
*                 |          |         end of readable data
*                 |          next character to read
*                 start of the putback area
*
*     put area:  pbase() <= pptr() <= epptr()
*
*   Everything public is defined in terms of those six.  A derived class
* implements underflow/overflow to refill or drain, and sets the pointers with
* setg/setp; it never touches the public interface.
*
*   THE PUBLIC/VIRTUAL SPLIT IS THE POINT OF THE DESIGN.
*   Every public operation is non-virtual and does the fast path inline -
*   sgetc() is a pointer compare and a dereference - and calls the
*   corresponding virtual ONLY when the buffer is exhausted.  That is why
*   reading a million buffered characters costs a million pointer bumps and a
*   handful of virtual calls, not a million virtual calls.  Collapsing the two
*   layers into virtuals would be simpler and roughly an order of magnitude
*   slower.
*
*   underflow VERSUS uflow, which is the one distinction people get wrong:
*     underflow()  peek  - makes a character available, does NOT consume it
*     uflow()      read  - makes one available AND consumes it
*   The default uflow() is underflow() followed by a gptr bump, so a derived
*   class normally overrides only underflow().  Overriding uflow() alone
*   leaves sgetc() broken; overriding underflow() alone is correct and
*   sufficient for any buffered source.
*
*   DEFAULT VIRTUALS ARE DELIBERATELY INERT, NOT ABSTRACT.  A default-
*   constructed basic_streambuf is a valid, permanently-empty buffer: underflow
*   returns eof, overflow returns eof, seekoff returns -1.  std specifies
*   exactly this, and it means a derived class overrides only what it actually
*   supports rather than being forced to stub out the rest.
*
*   DEFERRED, DELIBERATELY: pubimbue() and getloc() need <locale>, which
*   re_std does not have.  Tracked on the roadmap rather than faked.
*
*   STD IS C++98; re_std IS C++98.
*
* HOW TO USE
* ----------
*   Include this header for re_std::basic_streambuf, re_std::streambuf and
* re_std::wstreambuf, part of re_std's <streambuf>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/streambuf/basic_streambuf.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef RE_STD_STREAMBUF_BASIC_STREAMBUF_HPP
#define RE_STD_STREAMBUF_BASIC_STREAMBUF_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits
#include "../ios/ios_base.hpp"             // ios_base, seekdir, openmode
#include "../ios/stream_types.hpp"         // streamsize
#include "../string_view/char_traits.hpp"  // char_traits, eq_int_type,
                                           // to_int_type, eq


namespace re_std
{

// basic_streambuf
//   class: abstract buffer over a character sequence.
template<typename CharT,
         typename Traits = char_traits<CharT> >
class basic_streambuf
{
public:
    // char_type
    //   type: CharT, the character type.
    typedef CharT char_type;

    // traits_type
    //   type: Traits, the character traits.
    typedef Traits traits_type;

    // int_type
    //   type: Traits::int_type.
    typedef typename Traits::int_type int_type;

    // pos_type
    //   type: Traits::pos_type.
    typedef typename Traits::pos_type pos_type;

    // off_type
    //   type: Traits::off_type.
    typedef typename Traits::off_type off_type;

    /**
     * @brief Destroys the buffer.
     */
    virtual
    ~basic_streambuf()
    {}

    // ---- buffer management -------------------------------------------
    /**
     * @brief Offers the buffer storage, through the virtual setbuf.
     *
     * @param[in] _s  the storage.
     * @param[in] _n  its size.
     * @return what setbuf returns: this, by default.
     */
    basic_streambuf* pubsetbuf(
        char_type* _s,
        streamsize _n
    )
    {
        return setbuf(_s,
                      _n);
    }

    /**
     * @brief Moves the position by an offset, through the virtual seekoff.
     *
     * @param[in] _off    the offset.
     * @param[in] _way    where it counts from.
     * @param[in] _which  the areas to move.
     * @return the new position, or pos_type(-1) on failure.
     */
    pos_type pubseekoff(
        off_type           _off,
        ios_base::seekdir  _way,
        ios_base::openmode _which = ios_base::in | ios_base::out
    )
    {
        return seekoff(_off,
                       _way,
                       _which);
    }

    /**
     * @brief Moves to an absolute position, through the virtual seekpos.
     *
     * @param[in] _sp     the position.
     * @param[in] _which  the areas to move.
     * @return the new position, or pos_type(-1) on failure.
     */
    pos_type pubseekpos(
        pos_type           _sp,
        ios_base::openmode _which = ios_base::in | ios_base::out
    )
    {
        return seekpos(_sp,
                       _which);
    }

    /**
     * @brief Syncs the buffer with its device, through the virtual sync.
     *
     * @return 0, or -1 on failure.
     */
    int pubsync()
    {
        return sync();
    }

    /**
     * @brief Counts the characters readable at once: those left in the get
     *        area, else what showmanyc promises.
     *
     * @return the count; -1 when none will ever come.
     */
    streamsize in_avail()
    {
        if (gptr() < egptr())
        {
            return egptr() - gptr();
        }

        return showmanyc();
    }

    /**
     * @brief Consumes the current character, then returns the next without
     *        consuming it.
     *
     * @return the next character, or eof.
     */
    int_type snextc()
    {
        if (traits_type::eq_int_type(sbumpc(), traits_type::eof()))
        {
            return traits_type::eof();
        }

        return sgetc();
    }

    /**
     * @brief Reads and consumes one character; within the get area it is a
     *        pointer bump.
     *
     * @return the character, or eof.
     */
    int_type sbumpc()
    {
        if (gptr() < egptr())
        {
            const int_type c = traits_type::to_int_type(*gptr());
            gbump(1);

            return c;
        }

        return uflow();
    }

    /**
     * @brief Reads one character without consuming it; within the get area it
     *        is a dereference.
     *
     * @return the character, or eof.
     */
    int_type sgetc()
    {
        if (gptr() < egptr())
        {
            return traits_type::to_int_type(*gptr());
        }

        return underflow();
    }

    /**
     * @brief Reads up to _n characters into _s, through the virtual xsgetn.
     *
     * @param[in] _s  the destination.
     * @param[in] _n  the most to read.
     * @return the number read.
     */
    streamsize sgetn(
        char_type* _s,
        streamsize _n
    )
    {
        return xsgetn(_s,
                      _n);
    }

    /**
     * @brief Puts _c back into the get area, if it is the character read last;
     *        else asks pbackfail.
     *
     * @note    It fails rather than drop a character that differs: the putback
     *          area holds only what was read from it.
     *
     * @param[in] _c  the character to put back.
     * @return _c, or what pbackfail returns: eof by default.
     */
    int_type sputbackc(
        char_type _c
    )
    {
        if (gptr() > eback() && traits_type::eq(_c, gptr()[-1]))
        {
            gbump(-1);

            return traits_type::to_int_type(*gptr());
        }

        return pbackfail(traits_type::to_int_type(_c));
    }

    /**
     * @brief Steps back one character in the get area, else asks pbackfail.
     *
     * @return the character stepped back to, or what pbackfail returns.
     */
    int_type sungetc()
    {
        if (gptr() > eback())
        {
            gbump(-1);

            return traits_type::to_int_type(*gptr());
        }

        return pbackfail();
    }

    /**
     * @brief Writes one character: into the put area, else through overflow.
     *
     * @param[in] _c  the character.
     * @return _c, or eof on failure.
     */
    int_type sputc(
        char_type _c
    )
    {
        if (pptr() < epptr())
        {
            *pptr() = _c;
            pbump(1);

            return traits_type::to_int_type(_c);
        }

        return overflow(traits_type::to_int_type(_c));
    }

    /**
     * @brief Writes _n characters from _s, through the virtual xsputn.
     *
     * @param[in] _s  the characters.
     * @param[in] _n  how many.
     * @return the number written.
     */
    streamsize sputn(
        const char_type* _s,
        streamsize       _n
    )
    {
        return xsputn(_s,
                      _n);
    }

protected:
    /**
     * @brief Makes a buffer with empty get and put areas.
     */
    basic_streambuf()
        : m_gbeg(0),
          m_gnext(0),
          m_gend(0),
          m_pbeg(0),
          m_pnext(0),
          m_pend(0)
    {}

    /**
     * @brief Returns the start of the get area.
     *
     * @return the pointer.
     */
    char_type* eback() const
    {
        return m_gbeg;
    }

    /**
     * @brief Returns the next character's place in the get area.
     *
     * @return the pointer.
     */
    char_type* gptr() const
    {
        return m_gnext;
    }

    /**
     * @brief Returns the end of the get area.
     *
     * @return the pointer.
     */
    char_type* egptr() const
    {
        return m_gend;
    }

    /**
     * @brief Moves the get pointer by _n.
     *
     * @param[in] _n  the distance, negative to go back.
     */
    void gbump(
        int _n
    )
    {
        m_gnext += _n;

        return;
    }

    /**
     * @brief Sets the get area's three pointers.
     *
     * @param[in] _gbeg   its start.
     * @param[in] _gnext  the next character's place.
     * @param[in] _gend   its end.
     */
    void setg(
        char_type* _gbeg,
        char_type* _gnext,
        char_type* _gend
    )
    {
        m_gbeg  = _gbeg;
        m_gnext = _gnext;
        m_gend  = _gend;

        return;
    }

    /**
     * @brief Returns the start of the put area.
     *
     * @return the pointer.
     */
    char_type* pbase() const
    {
        return m_pbeg;
    }

    /**
     * @brief Returns the next character's place in the put area.
     *
     * @return the pointer.
     */
    char_type* pptr() const
    {
        return m_pnext;
    }

    /**
     * @brief Returns the end of the put area.
     *
     * @return the pointer.
     */
    char_type* epptr() const
    {
        return m_pend;
    }

    /**
     * @brief Moves the put pointer by _n.
     *
     * @param[in] _n  the distance.
     */
    void pbump(
        int _n
    )
    {
        m_pnext += _n;

        return;
    }

    /**
     * @brief Sets the put area: its start, which is also the next place, and
     *        its end.
     *
     * @param[in] _pbeg  its start.
     * @param[in] _pend  its end.
     */
    void setp(
        char_type* _pbeg,
        char_type* _pend
    )
    {
        m_pbeg  = _pbeg;
        m_pnext = _pbeg;
        m_pend  = _pend;

        return;
    }

    // ---- virtuals: all inert by default ------------------------------
    //   A default-constructed basic_streambuf is a valid, permanently empty
    // buffer. See the header note.

    /**
     * @brief Takes offered storage; by default it does nothing, for a derived
     *        buffer to override.
     *
     * @return this.
     */
    virtual
    basic_streambuf* setbuf(
        char_type*,
        streamsize
    )
    {
        return this;
    }

    /**
     * @brief Moves the position by an offset; by default it cannot, for a
     *        derived buffer to override.
     *
     * @return pos_type(-1).
     */
    virtual
    pos_type seekoff(
        off_type,
        ios_base::seekdir,
        ios_base::openmode = ios_base::in | ios_base::out
    )
    {
        return pos_type(off_type(-1));
    }

    /**
     * @brief Moves to an absolute position; by default it cannot, for a derived
     *        buffer to override.
     *
     * @return pos_type(-1).
     */
    virtual
    pos_type seekpos(
        pos_type,
        ios_base::openmode = ios_base::in | ios_base::out
    )
    {
        return pos_type(off_type(-1));
    }

    /**
     * @brief Syncs with the device; by default there is nothing to do.
     *
     * @return 0.
     */
    virtual
    int sync()
    {
        return 0;
    }

    /**
     * @brief Says how many characters can be read without blocking; by default
     *        it does not know.
     *
     * @return 0, unknown and maybe none; a derived buffer returns -1 for none
     *         ever again.
     */
    virtual
    streamsize showmanyc()
    {
        return 0;
    }

    /**
     * @brief Reads up to _n characters into _s, one sbumpc at a time.
     *
     * @note    A derived buffer with contiguous storage should copy in one step
     *          instead: the largest win open to it.
     *
     * @param[in] _s  the destination.
     * @param[in] _n  the most to read.
     * @return the number read.
     */
    virtual
    streamsize xsgetn(
        char_type* _s,
        streamsize _n
    )
    {
        streamsize count = 0;
        while (count < _n)
        {
            const int_type c = sbumpc();
            if (traits_type::eq_int_type(c, traits_type::eof()))
            {
                break;
            }

            _s[count] = traits_type::to_char_type(c);
            ++count;
        }

        return count;
    }

    /**
     * @brief Makes a character available without consuming it; by default there
     *        is none.
     *
     * @return eof.
     */
    virtual
    int_type underflow()
    {
        return traits_type::eof();
    }

    /**
     * @brief Makes a character available and consumes it, through underflow, so
     *        a derived buffer need override only that.
     *
     * @return the character, or eof.
     */
    virtual
    int_type uflow()
    {
        const int_type c = underflow();
        if (traits_type::eq_int_type(c, traits_type::eof()))
        {
            return traits_type::eof();
        }

        gbump(1);

        return c;
    }

    /**
     * @brief Puts a character back where the get area cannot; by default it
     *        cannot.
     *
     * @return eof.
     */
    virtual
    int_type pbackfail(
        int_type = Traits::eof()
    )
    {
        return traits_type::eof();
    }

    /**
     * @brief Writes _n characters from _s, one sputc at a time, stopping at the
     *        first failure.
     *
     * @param[in] _s  the characters.
     * @param[in] _n  how many.
     * @return the number written.
     */
    virtual
    streamsize xsputn(
        const char_type* _s,
        streamsize       _n
    )
    {
        streamsize count = 0;
        while (count < _n)
        {
            if (traits_type::eq_int_type(sputc(_s[count]),
                                         traits_type::eof()))
            {
                break;
            }

            ++count;
        }

        return count;
    }

    /**
     * @brief Writes a character where the put area is full; by default it
     *        cannot.
     *
     * @return eof.
     */
    virtual
    int_type overflow(
        int_type = Traits::eof()
    )
    {
        return traits_type::eof();
    }

private:
    /**
     * @brief Declared and not defined: a buffer's pointers describe storage it
     *        does not own, so a copy would alias it.
     */
    basic_streambuf(
        const basic_streambuf&
    );

    /**
     * @brief Declared and not defined: basic_streambuf does not copy-assign.
     *
     * @return never returns; not defined.
     */
    basic_streambuf& operator=(
        const basic_streambuf&
    );

    char_type* m_gbeg;
    char_type* m_gnext;
    char_type* m_gend;
    char_type* m_pbeg;
    char_type* m_pnext;
    char_type* m_pend;
};

// streambuf
//   type: basic_streambuf<char>.
typedef basic_streambuf<char> streambuf;

// wstreambuf
//   type: basic_streambuf<wchar_t>.
typedef basic_streambuf<wchar_t> wstreambuf;

}  // re_std

#endif  // floor, for now


#endif  // RE_STD_STREAMBUF_BASIC_STREAMBUF_HPP
