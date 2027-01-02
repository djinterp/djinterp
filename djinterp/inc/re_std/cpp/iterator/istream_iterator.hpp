/*******************************************************************************
* djinterp [re_std]                                         istream_iterator.hpp
*
* istream_iterator, which reads values from a stream one by one:
*   Each step reads a Type with >>. An iterator made of nothing, or of
* default_sentinel, is the end, and one whose stream has given out, or gave
* something that is no Type, is equal to it.
*
*   THE STREAM IS STD'S, by its forward declaration in <iosfwd>, as re_std has
* no istream or ostream of its own yet: so its traits are std's too, unless a
* program names others. Include the header of the stream itself besides.
*
* HOW TO USE
* ----------
*   Include this header for re_std::istream_iterator, part of re_std's
* <iterator>:
*
*     re_std::vector<int> v(re_std::istream_iterator<int>(std::cin),
*                           (re_std::istream_iterator<int>()));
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
* path:      /inc/re_std/cpp/iterator/istream_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ISTREAM_ITERATOR_HPP
#define RE_STD_ITERATOR_ISTREAM_ITERATOR_HPP 1

// std
#include <cstddef>  // ptrdiff_t
#include <iosfwd>   // basic_istream, char_traits
// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "../memory/addressof.hpp"  // addressof
#include "./default_sentinel.hpp"   // default_sentinel_t
#include "./std_iterator_tags.hpp"  // std_input_tag


namespace re_std
{

// istream_iterator
//   class: an input iterator that reads values of Type from a stream.
template<typename Type,
         typename CharT    = char,
         typename Traits   = std::char_traits<CharT>,
         typename Distance = std::ptrdiff_t>
class istream_iterator
{
public:
    // iterator_category
    //   type: std's input_iterator_tag.
    typedef internal::std_input_tag iterator_category;

    // value_type
    //   type: Type.
    typedef Type value_type;

    // difference_type
    //   type: Distance.
    typedef Distance difference_type;

    // pointer
    //   type: const Type*.
    typedef const Type* pointer;

    // reference
    //   type: const Type&.
    typedef const Type& reference;

    // char_type
    //   type: CharT, the stream's character.
    typedef CharT char_type;

    // traits_type
    //   type: Traits, the stream's character traits.
    typedef Traits traits_type;

    // istream_type
    //   type: the stream read from.
    typedef std::basic_istream<CharT, Traits> istream_type;

    /**
     * @brief Makes the end.
     */
    RE_STD_CONSTEXPR
    istream_iterator()
        : m_stream(RE_STD_NULLPTR),
          m_value()
    {}

    /**
     * @brief Makes the end of default_sentinel.
     */
    RE_STD_CONSTEXPR
    istream_iterator(
        default_sentinel_t
    )
        : m_stream(RE_STD_NULLPTR),
          m_value()
    {}

    /**
     * @brief Makes an iterator at the next value of a stream, which it reads.
     *
     * @param[in,out] _stream  the stream; it has to outlive the iterator.
     */
    istream_iterator(
        istream_type& _stream
    )
        : m_stream(re_std::addressof(_stream)),
          m_value()
    {
        m_read();
    }

    /**
     * @brief Returns the value read last.
     *
     * @pre    This is not the end.
     * @return a reference to it.
     */
    const Type& operator*() const
    {
        return m_value;
    }

    /**
     * @brief Returns its address, for member access.
     *
     * @pre    This is not the end.
     * @return the address.
     */
    const Type* operator->() const
    {
        return re_std::addressof(m_value);
    }

    /**
     * @brief Reads the next value.
     *
     * @pre    This is not the end.
     * @return *this.
     */
    istream_iterator& operator++()
    {
        m_read();

        return *this;
    }

    /**
     * @brief Reads the next value (postfix).
     *
     * @pre    This is not the end.
     * @return the iterator before, with its value.
     */
    istream_iterator operator++(
        int
    )
    {
        istream_iterator before = *this;
        m_read();

        return before;
    }

    /**
     * @brief Tells whether two iterators read from one stream, or are both the
     *        end.
     *
     * @param[in] _other  the other iterator.
     * @return true if they do, or are.
     */
    bool reads_with(
        const istream_iterator& _other
    ) const RE_STD_NOEXCEPT
    {
        return (m_stream == _other.m_stream);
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
        const istream_iterator& _it,
        default_sentinel_t
    )
    {
        return !_it.m_stream;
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
        const istream_iterator& _it
    )
    {
        return !_it.m_stream;
    }

    /**
     * @brief Tells whether an iterator has a value.
     *
     * @param[in] _it  the iterator.
     * @return true if it is not the end.
     */
    friend
    bool
    operator!=(
        const istream_iterator& _it,
        default_sentinel_t      _end
    )
    {
        return !(_it == _end);
    }

    /**
     * @brief Tells whether an iterator, on the right, has a value.
     *
     * @param[in] _it  the iterator.
     * @return true if it is not the end.
     */
    friend
    bool
    operator!=(
        default_sentinel_t      _end,
        const istream_iterator& _it
    )
    {
        return !(_it == _end);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Reads a value, and becomes the end if there is none.
     */
    void m_read()
    {
        if ( (m_stream) &&
             (!(*m_stream >> m_value)) )
        {
            m_stream = RE_STD_NULLPTR;
        }

        return;
    }

    istream_type* m_stream;
    Type          m_value;
};

/**
 * @brief Tells whether two istream_iterators read from one stream, or are both
 *        the end.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return true if they do, or are.
 */
template<typename Type,
         typename CharT,
         typename Traits,
         typename Distance>
bool
operator==(
    const istream_iterator<Type, CharT, Traits, Distance>& _a,
    const istream_iterator<Type, CharT, Traits, Distance>& _b
)
{
    return _a.reads_with(_b);
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Compares two istream_iterators for inequality.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return !(_a == _b).
 */
template<typename Type,
         typename CharT,
         typename Traits,
         typename Distance>
bool
operator!=(
    const istream_iterator<Type, CharT, Traits, Distance>& _a,
    const istream_iterator<Type, CharT, Traits, Distance>& _b
)
{
    return !(_a == _b);
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_ITERATOR_ISTREAM_ITERATOR_HPP
