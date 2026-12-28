/*******************************************************************************
* djinterp [re_std]                                         ostream_iterator.hpp
*
* ostream_iterator, which writes values to a stream one by one:
*   Each assignment through it writes a Type with <<, and after it a text, if
* the iterator was given one: after the last value too.
*
*   THE STREAM IS STD'S, by its forward declaration in <iosfwd>, as re_std has
* no istream or ostream of its own yet: so its traits are std's too, unless a
* program names others. Include the header of the stream itself besides.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ostream_iterator, part of re_std's
* <iterator>:
*
*     re_std::copy(v.begin(), v.end(),
*                  re_std::ostream_iterator<int>(std::cout, " "));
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
* path:      /inc/re_std/cpp/iterator/ostream_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_OSTREAM_ITERATOR_HPP
#define RE_STD_ITERATOR_OSTREAM_ITERATOR_HPP 1

// std
#include <cstddef>  // ptrdiff_t
#include <iosfwd>   // basic_ostream, char_traits
// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "../memory/addressof.hpp"  // addressof
#include "./std_iterator_tags.hpp"  // std_output_tag


namespace re_std
{

// ostream_iterator
//   class: an output iterator that writes values of Type to a stream.
template<typename Type,
         typename CharT  = char,
         typename Traits = std::char_traits<CharT> >
class ostream_iterator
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

    // ostream_type
    //   type: the stream written to.
    typedef std::basic_ostream<CharT, Traits> ostream_type;

    /**
     * @brief Makes an iterator that writes values alone.
     *
     * @param[in,out] _stream  the stream; it has to outlive the iterator.
     */
    ostream_iterator(
        ostream_type& _stream
    )
        : m_stream(re_std::addressof(_stream)),
          m_after(RE_STD_NULLPTR)
    {}

    /**
     * @brief Makes an iterator that writes a text after each value.
     *
     * @param[in,out] _stream  the stream; it has to outlive the iterator.
     * @param[in]     _after   the text, which has to as well; or null.
     */
    ostream_iterator(
        ostream_type& _stream,
        const CharT*  _after
    )
        : m_stream(re_std::addressof(_stream)),
          m_after(_after)
    {}

    /**
     * @brief Writes a value, and the text after it.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    ostream_iterator& operator=(
        const Type& _value
    )
    {
        *m_stream << _value;

        if (m_after)
        {
            *m_stream << m_after;
        }

        return *this;
    }

    /**
     * @brief Returns the iterator itself, so *it = v assigns through operator=.
     *
     * @return *this.
     */
    ostream_iterator& operator*()
    {
        return *this;
    }

    /**
     * @brief Does nothing: every assignment steps by itself.
     *
     * @return *this.
     */
    ostream_iterator& operator++()
    {
        return *this;
    }

    /**
     * @brief Does nothing (postfix).
     *
     * @return *this.
     */
    ostream_iterator& operator++(
        int
    )
    {
        return *this;
    }

private:
    ostream_type* m_stream;
    const CharT*  m_after;
};

}  // re_std


#endif  // RE_STD_ITERATOR_OSTREAM_ITERATOR_HPP
