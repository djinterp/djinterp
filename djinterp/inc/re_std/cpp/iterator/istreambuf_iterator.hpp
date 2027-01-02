/*******************************************************************************
* djinterp [re_std]                                      istreambuf_iterator.hpp
*
* istreambuf_iterator, which reads the characters of a stream buffer one by one:
*   Unlike an istream_iterator<char> it skips no space and asks for no locale.
* An iterator made of nothing, of default_sentinel or of a null buffer is the
* end, and one whose buffer has given out is equal to it.
*
*   WHICH BUFFER: one of std's, as std::cin's is, unless the traits named are
* re_std's own, as re_std's basic_streambuf has them; from C++17 the compiler
* finds that out from the buffer it is made of (stream_buffer_of.hpp).
*
* HOW TO USE
* ----------
*   Include this header for re_std::istreambuf_iterator, part of re_std's
* <iterator>:
*
*     re_std::string all((re_std::istreambuf_iterator<char>(file)),
*                        re_std::istreambuf_iterator<char>());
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
* path:      /inc/re_std/cpp/iterator/istreambuf_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ISTREAMBUF_ITERATOR_HPP
#define RE_STD_ITERATOR_ISTREAMBUF_ITERATOR_HPP 1

// std
#include <iosfwd>  // basic_istream, char_traits
// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./default_sentinel.hpp"   // default_sentinel_t
#include "./std_iterator_tags.hpp"  // std_input_tag
#include "./stream_buffer_of.hpp"   // stream_buffer_of


namespace re_std
{

// istreambuf_iterator
//   class: an input iterator over the characters of a stream buffer.
template<typename CharT,
         typename Traits = std::char_traits<CharT> >
class istreambuf_iterator
{
public:
    // iterator_category
    //   type: std's input_iterator_tag.
    typedef internal::std_input_tag iterator_category;

    // value_type
    //   type: CharT.
    typedef CharT value_type;

    // difference_type
    //   type: Traits::off_type.
    typedef typename Traits::off_type difference_type;

    // pointer
    //   type: CharT*, for the older algorithms; there is no ->.
    typedef CharT* pointer;

    // reference
    //   type: CharT: a character is given by value.
    typedef CharT reference;

    // char_type
    //   type: CharT.
    typedef CharT char_type;

    // traits_type
    //   type: Traits, the character traits.
    typedef Traits traits_type;

    // int_type
    //   type: Traits::int_type.
    typedef typename Traits::int_type int_type;

    // streambuf_type
    //   type: the buffer read from.
    typedef typename internal::stream_buffer_of<CharT, Traits>::type
        streambuf_type;

    // istream_type
    //   type: a stream that has one.
    typedef std::basic_istream<CharT, Traits> istream_type;

    // proxy
    //   class: what it++ gives: the character it was at, for *it++, and the
    // buffer, to go on from there.
    class proxy
    {
        friend class istreambuf_iterator;

        CharT           m_kept;
        streambuf_type* m_buffer;

        /**
         * @brief Keeps a character.
         *
         * @param[in] _kept    the character.
         * @param[in] _buffer  the buffer.
         */
        proxy(
            CharT           _kept,
            streambuf_type* _buffer
        )
            : m_kept(_kept),
              m_buffer(_buffer)
        {}

    public:
        /**
         * @brief Returns the character kept.
         *
         * @return it.
         */
        CharT operator*() const
        {
            return m_kept;
        }
    };

    /**
     * @brief Makes the end.
     */
    RE_STD_CONSTEXPR
    istreambuf_iterator() RE_STD_NOEXCEPT
        : m_buffer(RE_STD_NULLPTR)
    {}

    /**
     * @brief Makes the end of default_sentinel.
     */
    RE_STD_CONSTEXPR
    istreambuf_iterator(
        default_sentinel_t
    ) RE_STD_NOEXCEPT
        : m_buffer(RE_STD_NULLPTR)
    {}

    /**
     * @brief Makes an iterator over the buffer of a stream.
     *
     * @param[in,out] _stream  the stream.
     */
    istreambuf_iterator(
        istream_type& _stream
    ) RE_STD_NOEXCEPT
        : m_buffer(_stream.rdbuf())
    {}

    /**
     * @brief Makes an iterator over a buffer.
     *
     * @param[in,out] _buffer  the buffer; null for the end.
     */
    istreambuf_iterator(
        streambuf_type* _buffer
    ) RE_STD_NOEXCEPT
        : m_buffer(_buffer)
    {}

    /**
     * @brief Makes an iterator that goes on where it++ left off.
     *
     * @param[in] _proxy  what it++ gave.
     */
    istreambuf_iterator(
        const proxy& _proxy
    ) RE_STD_NOEXCEPT
        : m_buffer(_proxy.m_buffer)
    {}

    /**
     * @brief Returns the character that the iterator is at.
     *
     * @pre    This is not the end.
     * @return it; it stays in the buffer.
     */
    CharT operator*() const
    {
        return Traits::to_char_type(m_buffer->sgetc());
    }

    /**
     * @brief Takes the character out of the buffer, and is at the next.
     *
     * @pre    This is not the end.
     * @return *this.
     */
    istreambuf_iterator& operator++()
    {
        m_buffer->sbumpc();

        return *this;
    }

    /**
     * @brief Takes the character out of the buffer (postfix).
     *
     * @pre    This is not the end.
     * @return the character, kept for *it++.
     */
    proxy operator++(
        int
    )
    {
        return proxy(Traits::to_char_type(m_buffer->sbumpc()),
                     m_buffer);
    }

    /**
     * @brief Tells whether two iterators are both the end, or neither is.
     *
     * @param[in] _other  the other iterator.
     * @return true if so.
     */
    bool equal(
        const istreambuf_iterator& _other
    ) const
    {
        return (m_is_end() == _other.m_is_end());
    }

    /**
     * @brief Tells whether an iterator is the end.
     *
     * @param[in] _it  the iterator.
     * @return true if it is.
     */
    friend
    bool
    operator==(
        const istreambuf_iterator& _it,
        default_sentinel_t
    )
    {
        return _it.m_is_end();
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Tells whether an iterator, on the right, is the end.
     *
     * @param[in] _it  the iterator.
     * @return true if it is.
     */
    friend
    bool
    operator==(
        default_sentinel_t,
        const istreambuf_iterator& _it
    )
    {
        return _it.m_is_end();
    }

    /**
     * @brief Tells whether an iterator is at a character.
     *
     * @param[in] _it  the iterator.
     * @return true if it is not the end.
     */
    friend
    bool
    operator!=(
        const istreambuf_iterator& _it,
        default_sentinel_t
    )
    {
        return !_it.m_is_end();
    }

    /**
     * @brief Tells whether an iterator, on the right, is at a character.
     *
     * @param[in] _it  the iterator.
     * @return true if it is not the end.
     */
    friend
    bool
    operator!=(
        default_sentinel_t,
        const istreambuf_iterator& _it
    )
    {
        return !_it.m_is_end();
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Tells whether there is no character left, and forgets the buffer
     *        then.
     *
     * @return true if there is none.
     */
    bool m_is_end() const
    {
        if ( (m_buffer) &&
             (Traits::eq_int_type(m_buffer->sgetc(), Traits::eof())) )
        {
            m_buffer = RE_STD_NULLPTR;
        }

        return !m_buffer;
    }

    // the buffer; null at the end, which a const iterator may find out
    mutable streambuf_type* m_buffer;
};

/**
 * @brief Tells whether two istreambuf_iterators are both the end, or neither
 *        is.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.equal(_b).
 */
template<typename CharT,
         typename Traits>
bool
operator==(
    const istreambuf_iterator<CharT, Traits>& _a,
    const istreambuf_iterator<CharT, Traits>& _b
)
{
    return _a.equal(_b);
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tells whether one of two istreambuf_iterators is the end, and the
 *        other is not.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return !_a.equal(_b).
 */
template<typename CharT,
         typename Traits>
bool
operator!=(
    const istreambuf_iterator<CharT, Traits>& _a,
    const istreambuf_iterator<CharT, Traits>& _b
)
{
    return !_a.equal(_b);
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// deduction guides
//   function: the characters and the traits of the stream, or of the buffer.
template<typename CharT,
         typename Traits>
istreambuf_iterator(
    std::basic_istream<CharT, Traits>&
) -> istreambuf_iterator<CharT, Traits>;

template<typename CharT,
         typename Traits>
istreambuf_iterator(
    std::basic_streambuf<CharT, Traits>*
) -> istreambuf_iterator<CharT, Traits>;

template<typename CharT,
         typename Traits>
istreambuf_iterator(
    re_std::basic_streambuf<CharT, Traits>*
) -> istreambuf_iterator<CharT, Traits>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_ITERATOR_ISTREAMBUF_ITERATOR_HPP
