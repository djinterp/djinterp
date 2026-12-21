/*******************************************************************************
* djinterp [re_std]                                          basic_streambuf.hpp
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
* path:      /inc/re_std/cpp/streambuf/basic_streambuf.hpp
* link(s):   TBA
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

    virtual
    ~basic_streambuf()
    {}

    // ---- buffer management -------------------------------------------
    basic_streambuf* pubsetbuf(
        char_type* _s,
        streamsize _n
    )
    {
        return setbuf(_s,
                      _n);
    }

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

    pos_type pubseekpos(
        pos_type           _sp,
        ios_base::openmode _which = ios_base::in | ios_base::out
    )
    {
        return seekpos(_sp,
                       _which);
    }

    int pubsync()
    {
        return sync();
    }

    // ---- get area ----------------------------------------------------
    //   characters immediately available without calling a virtual.
    streamsize in_avail()
    {
        if (gptr() < egptr())
        {
            return egptr() - gptr();
        }

        return showmanyc();
    }

    //   advance, then peek. Note the ORDER - snextc consumes the current
    // character first, which is what makes it "next" rather than "get".
    int_type snextc()
    {
        if (traits_type::eq_int_type(sbumpc(), traits_type::eof()))
        {
            return traits_type::eof();
        }

        return sgetc();
    }

    //   read and consume. Fast path is a pointer bump.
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

    //   peek without consuming. Fast path is a dereference.
    int_type sgetc()
    {
        if (gptr() < egptr())
        {
            return traits_type::to_int_type(*gptr());
        }

        return underflow();
    }

    streamsize sgetn(
        char_type* _s,
        streamsize _n
    )
    {
        return xsgetn(_s,
                      _n);
    }

    // ---- putback -----------------------------------------------------
    //   fails rather than silently discarding when the character does not
    // match what was actually there - the putback area is only guaranteed to
    // hold what was read from it.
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

    int_type sungetc()
    {
        if (gptr() > eback())
        {
            gbump(-1);

            return traits_type::to_int_type(*gptr());
        }

        return pbackfail();
    }

    // ---- put area ----------------------------------------------------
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

    streamsize sputn(
        const char_type* _s,
        streamsize       _n
    )
    {
        return xsputn(_s,
                      _n);
    }

protected:
    basic_streambuf()
        : m_gbeg(0),
          m_gnext(0),
          m_gend(0),
          m_pbeg(0),
          m_pnext(0),
          m_pend(0)
    {}

    // ---- get area access ---------------------------------------------
    char_type* eback() const
    {
        return m_gbeg;
    }

    char_type* gptr() const
    {
        return m_gnext;
    }

    char_type* egptr() const
    {
        return m_gend;
    }

    void gbump(
        int _n
    )
    {
        m_gnext += _n;

        return;
    }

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

    // ---- put area access ---------------------------------------------
    char_type* pbase() const
    {
        return m_pbeg;
    }

    char_type* pptr() const
    {
        return m_pnext;
    }

    char_type* epptr() const
    {
        return m_pend;
    }

    void pbump(
        int _n
    )
    {
        m_pnext += _n;

        return;
    }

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

    virtual
    basic_streambuf* setbuf(
        char_type*,
        streamsize
    )
    {
        return this;
    }

    virtual
    pos_type seekoff(
        off_type,
        ios_base::seekdir,
        ios_base::openmode = ios_base::in | ios_base::out
    )
    {
        return pos_type(off_type(-1));
    }

    virtual
    pos_type seekpos(
        pos_type,
        ios_base::openmode = ios_base::in | ios_base::out
    )
    {
        return pos_type(off_type(-1));
    }

    virtual
    int sync()
    {
        return 0;
    }

    //   "How many can I promise without blocking." 0 means "unknown, maybe
    // none"; -1 means "definitely none ever again".
    virtual
    streamsize showmanyc()
    {
        return 0;
    }

    //   default loops over sbumpc. A derived class with a contiguous buffer
    // should override this to memcpy - that is the single biggest win
    // available to an implementor.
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

    //   peek: make a character available WITHOUT consuming it.
    virtual
    int_type underflow()
    {
        return traits_type::eof();
    }

    //   read: make one available AND consume it. Defined in terms of
    // underflow so a derived class need only override that one.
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

    virtual
    int_type pbackfail(
        int_type = Traits::eof()
    )
    {
        return traits_type::eof();
    }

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

    virtual
    int_type overflow(
        int_type = Traits::eof()
    )
    {
        return traits_type::eof();
    }

private:
    //   non-copyable, per std: a buffer's pointers describe storage it does
    // not own, so copying one produces two objects aliasing the same area.
    basic_streambuf(
        const basic_streambuf&
    );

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
