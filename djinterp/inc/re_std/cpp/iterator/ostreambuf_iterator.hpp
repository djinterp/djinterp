/*******************************************************************************
* djinterp [re_std]                                      ostreambuf_iterator.hpp
*
* ostreambuf_iterator, which writes characters to a stream buffer one by one:
*   Unlike an ostream_iterator<char> it formats nothing. Once a character could
* not be written, it writes no more, and failed says so.
*
*   WHICH BUFFER: one of std's, as std::cin's is, unless the traits named are
* re_std's own, as re_std's basic_streambuf has them; from C++17 the compiler
* finds that out from the buffer it is made of (stream_buffer_of.hpp).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ostreambuf_iterator, part of re_std's
* <iterator>:
*
*     re_std::copy(text.begin(), text.end(),
*                  re_std::ostreambuf_iterator<char>(std::cout));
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
* path:      /inc/re_std/cpp/iterator/ostreambuf_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_OSTREAMBUF_ITERATOR_HPP
#define RE_STD_ITERATOR_OSTREAMBUF_ITERATOR_HPP 1

// std
#include <cstddef>  // ptrdiff_t
#include <iosfwd>   // basic_ostream, char_traits
// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./std_iterator_tags.hpp"  // std_output_tag
#include "./stream_buffer_of.hpp"   // stream_buffer_of


namespace re_std
{

// ostreambuf_iterator
//   class: an output iterator that puts characters into a stream buffer.
template<typename CharT,
         typename Traits = std::char_traits<CharT> >
class ostreambuf_iterator
{
public:
    // iterator_category
    //   type: std's output_iterator_tag.
    typedef internal::std_output_tag iterator_category;

    // value_type
    //   type: void: an output iterator has no value type.
    typedef void value_type;

    // difference_type
    //   type: void: an output iterator has no difference type before C++20.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    typedef std::ptrdiff_t difference_type;
#else
    typedef void difference_type;
#endif

    // pointer
    //   type: void: an output iterator has no pointer type.
    typedef void pointer;

    // reference
    //   type: void: an output iterator has no reference type.
    typedef void reference;

    // char_type
    //   type: CharT, the stream's character.
    typedef CharT char_type;

    // traits_type
    //   type: Traits, the stream's character traits.
    typedef Traits traits_type;

    // streambuf_type
    //   type: the buffer written to.
    typedef typename internal::stream_buffer_of<CharT, Traits>::type
        streambuf_type;

    // ostream_type
    //   type: a stream that has one.
    typedef std::basic_ostream<CharT, Traits> ostream_type;

    /**
     * @brief Makes an iterator over the buffer of a stream.
     *
     * @param[in,out] _stream  the stream.
     */
    ostreambuf_iterator(
        ostream_type& _stream
    ) RE_STD_NOEXCEPT
        : m_buffer(_stream.rdbuf()),
          m_failed(!_stream.rdbuf())
    {}

    /**
     * @brief Makes an iterator over a buffer.
     *
     * @param[in,out] _buffer  the buffer; to a null one every write fails.
     */
    ostreambuf_iterator(
        streambuf_type* _buffer
    ) RE_STD_NOEXCEPT
        : m_buffer(_buffer),
          m_failed(!_buffer)
    {}

    /**
     * @brief Writes a character, unless one before it could not be written.
     *
     * @param[in] _char  the character.
     * @return *this.
     */
    ostreambuf_iterator& operator=(
        CharT _char
    )
    {
        if ( (!m_failed) &&
             (Traits::eq_int_type(m_buffer->sputc(_char), Traits::eof())) )
        {
            m_failed = true;
        }

        return *this;
    }

    /**
     * @brief Returns the iterator itself, so *it = v assigns through operator=.
     *
     * @return *this.
     */
    ostreambuf_iterator& operator*()
    {
        return *this;
    }

    /**
     * @brief Does nothing: every assignment steps by itself.
     *
     * @return *this.
     */
    ostreambuf_iterator& operator++()
    {
        return *this;
    }

    /**
     * @brief Does nothing (postfix).
     *
     * @return *this.
     */
    ostreambuf_iterator& operator++(
        int
    )
    {
        return *this;
    }

    /**
     * @brief Tells whether a character could not be written.
     *
     * @return true if one could not.
     */
    RE_STD_NODISCARD
    bool failed() const RE_STD_NOEXCEPT
    {
        return m_failed;
    }

private:
    streambuf_type* m_buffer;
    bool            m_failed;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// deduction guides
//   function: the characters and the traits of the stream, or of the buffer.
template<typename CharT,
         typename Traits>
ostreambuf_iterator(
    std::basic_ostream<CharT, Traits>&
) -> ostreambuf_iterator<CharT, Traits>;

template<typename CharT,
         typename Traits>
ostreambuf_iterator(
    std::basic_streambuf<CharT, Traits>*
) -> ostreambuf_iterator<CharT, Traits>;

template<typename CharT,
         typename Traits>
ostreambuf_iterator(
    re_std::basic_streambuf<CharT, Traits>*
) -> ostreambuf_iterator<CharT, Traits>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_ITERATOR_OSTREAMBUF_ITERATOR_HPP
