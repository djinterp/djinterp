/*******************************************************************************
* re_std [string]                                               basic_string.hpp
*
* A string of characters:
*   re_std::basic_string<CharT, Traits, Allocator> owns its characters, keeps
* them side by side with a null after the last, and grows as they come. It has
* every member that std's has, to C++26, and those of a later standard at every
* level: starts_with, ends_with and contains, resize_and_overwrite, subview,
* data() that writes, and the members that take a view are there from C++98, and
* append_range and the rest that take a range from C++11.
*
*   A SHORT STRING IS IN THE STRING ITSELF: up to 15 characters of char, 7 of
* char16_t and 3 of char32_t, without an allocation. A string is a pointer, a
* size, and 16 bytes that hold either the characters or how many there is room
* for. It holds no pointer to itself, so a string may be a constexpr variable
* anywhere, short or empty.
*
*   THE ROOM DOUBLES when it is too small, so that a string built one character
* at a time takes a time in proportion to its length.
*
*   A STRING MAY BE GIVEN ITS OWN CHARACTERS: text.insert(0, text) and
* text.replace(1, 2, text.data(), 5) are right, whether or not the room moves.
* The way they are followed as the gap opens is that of djinterp's dstring.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works, with re_std's
* allocator or another whose room may be assigned to at once; std's own asks for
* std::construct_at first, which re_std does not have. From C++26 on, where the
* compiler has constexpr placement new, any allocator will do. A string that has
* asked for room must give it back before the expression ends, as std's must.
*
*   TO AND FROM A STD::STRING. re_std::string takes one wherever it takes a
* view: re_std::string text(name), text = name, text += name. The other way is
* std::string(text.begin(), text.end()), or text.c_str().
*
*   WHERE THE LEVEL SHOWS. Below C++11 there is no move, no list and no range,
* and the allocator itself is asked for what allocator_traits says from C++11.
* At every level, a member that throws, for want of memory, for a place past the
* end or because an iterator does, leaves the string as it was.
*
* HOW TO USE
* ----------
*   Include this header for re_std::basic_string, part of re_std's <string>;
* string_typedefs.hpp names re_std::string and the others.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares. RE_STD_INTERNAL_IF_ALLOCATOR is defined and
* undefined here, for two constructors.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/string/basic_string.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BASIC_STRING
    ------------
2.  WHAT A STRING IS DEDUCED FROM
    -----------------------------
*/

#ifndef RE_STD_STRING_BASIC_STRING_HPP
#define RE_STD_STRING_BASIC_STRING_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "./string_internal.hpp"                 // the traits
#include "../iterator/iterator_traits.hpp"       // iterator_traits
#include "../iterator/pointer_iterator.hpp"      // pointer_iterator
#include "../iterator/reverse_iterator.hpp"      // reverse_iterator
#include "../memory/addressof.hpp"               // addressof
#include "../memory/allocator.hpp"               // allocator
#include "../memory/container_memory.hpp"        // container_memory, _head
#include "../string_view/basic_string_view.hpp"  // basic_string_view
#include "../string_view/char_traits.hpp"        // char_traits

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../ranges/from_range.hpp"     // from_range_t
    #include "../ranges/range_value_t.hpp"  // range_value_t
    #include "../ranges/ranges_access.hpp"  // begin, end
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../utility/forward.hpp"       // forward
    #include "../utility/move.hpp"          // move
#endif

// std
#include <cstddef>  // size_t

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{


//==============================================================================
// 1.  BASIC_STRING
//==============================================================================

// basic_string
//   class: characters side by side, with a null after the last, that the string
// owns and that may grow and shrink. Traits says how characters are copied,
// compared and found; Allocator gives the room for a string longer than the 16
// bytes that a string holds itself.
template<typename CharT,
         typename Traits    = char_traits<CharT>,
         typename Allocator = allocator<CharT> >
class basic_string
{
    typedef internal::container_memory<Allocator> memory;
    typedef basic_string_view<CharT, Traits>   view;

public:
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // traits_type
    //   type: Traits, the character traits.
    typedef Traits traits_type;

    // value_type
    //   type: CharT, the character.
    typedef CharT value_type;

    // allocator_type
    //   type: Allocator.
    typedef Allocator allocator_type;

    // size_type
    //   type: the allocator's count of characters.
    typedef typename internal::container_size<Allocator>::type size_type;

    // difference_type
    //   type: the places from one character to another.
    typedef typename memory::difference_type difference_type;

    // reference
    //   type: CharT&.
    typedef CharT& reference;

    // const_reference
    //   type: const CharT&.
    typedef const CharT& const_reference;

    // pointer
    //   type: what the allocator gives.
    typedef typename memory::pointer pointer;

    // const_pointer
    //   type: the same, to const.
    typedef typename memory::const_pointer const_pointer;

    // iterator
    //   type: an iterator that writes; a class, so that no 0 is one.
    typedef internal::pointer_iterator<CharT*, basic_string> iterator;

    // const_iterator
    //   type: an iterator that reads.
    typedef internal::pointer_iterator<const CharT*, basic_string>
        const_iterator;

    // reverse_iterator
    //   type: an iterator that writes, from the end.
    typedef re_std::reverse_iterator<iterator> reverse_iterator;

    // const_reverse_iterator
    //   type: an iterator that reads, from the end.
    typedef re_std::reverse_iterator<const_iterator> const_reverse_iterator;

    // npos
    //   constant: "no place" from a search, and "to the end" as a count.
    static RE_STD_CONSTEXPR_VAR size_type npos = static_cast<size_type>(-1);

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty string.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Allocator>::value)
        : m_head(),
          m_size(0),
          m_body()
    {}

    /**
     * @brief Makes an empty string with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    basic_string(
        const Allocator& _allocator
    ) RE_STD_NOEXCEPT
        : m_head(_allocator),
          m_size(0),
          m_body()
    {}

    /**
     * @brief Copies a string.
     *
     * @param[in] _other  the string.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        const basic_string& _other
    )
        : m_head(memory::for_copy(_other.m_head.memory())),
          m_size(0),
          m_body()
    {
        Traits::copy(m_start(_other.m_size),
                     _other.data(),
                     _other.m_size);
    }

    /**
     * @brief Copies a string, with an allocator of its own.
     *
     * @param[in] _other      the string.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        const basic_string& _other,
        const Allocator&    _allocator
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        Traits::copy(m_start(_other.m_size),
                     _other.data(),
                     _other.m_size);
    }

    /**
     * @brief Copies the characters of a string from a place on.
     *
     * @param[in] _other      the string.
     * @param[in] _pos        the first character's place.
     * @param[in] _allocator  the allocator.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        const basic_string& _other,
        size_type           _pos,
        const Allocator&    _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        const size_type count = _other.m_count_from(_pos,
                                                    npos,
                                                    "re_std::basic_string");

        Traits::copy(m_start(count),
                     _other.data() + _pos,
                     count);
    }

    /**
     * @brief Copies some characters of a string.
     *
     * @param[in] _other      the string.
     * @param[in] _pos        the first character's place.
     * @param[in] _count      the most characters.
     * @param[in] _allocator  the allocator.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        const basic_string& _other,
        size_type           _pos,
        size_type           _count,
        const Allocator&    _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        const size_type count = _other.m_count_from(_pos,
                                                    _count,
                                                    "re_std::basic_string");

        Traits::copy(m_start(count),
                     _other.data() + _pos,
                     count);
    }

    /**
     * @brief Copies characters.
     *
     * @param[in] _text       the characters.
     * @param[in] _count      how many.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        const CharT*     _text,
        size_type        _count,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        Traits::copy(m_start(_count),
                     _text,
                     _count);
    }

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    // from C++17 a string may be deduced from its arguments, and then a second
    // argument that is no allocator, such as a count, is not for this one
    #define RE_STD_INTERNAL_IF_ALLOCATOR                                       \
        template<typename Memory = Allocator,                                  \
                 typename        = internal::container_if_allocator<Memory> >
#else
    #define RE_STD_INTERNAL_IF_ALLOCATOR
#endif

    /**
     * @brief Copies a null-terminated string.
     *
     * @param[in] _text       the string, null-terminated.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_INTERNAL_IF_ALLOCATOR
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        const CharT*     _text,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        const size_type count = Traits::length(_text);

        Traits::copy(m_start(count),
                     _text,
                     count);
    }

    /**
     * @brief Makes a string of one character again and again.
     *
     * @param[in] _count      how many.
     * @param[in] _character  the character.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_INTERNAL_IF_ALLOCATOR
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        size_type        _count,
        CharT            _character,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        Traits::assign(m_start(_count),
                       _count,
                       _character);
    }

#undef RE_STD_INTERNAL_IF_ALLOCATOR

    /**
     * @brief Copies the characters from one iterator to another.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        Iterator         _first,
        Iterator         _last,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_iterator<Iterator>::type = 0
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        typedef typename iterator_traits<Iterator>::iterator_category category;

        // a string of its own, so that what it has is given back if an iterator
        // throws
        basic_string text(_allocator);

        text.m_room_for(internal::container_distance(_first,
                                                     _last,
                                                     category()));

        for (; _first != _last; ++_first)
        {
            text.push_back(static_cast<CharT>(*_first));
        }

        m_take_over(text);
    }

    /**
     * @brief Copies the characters of what converts to a view: a view, a
     *        std::string or another string.
     *
     * @param[in] _text       what converts to a view.
     * @param[in] _allocator  the allocator.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20 explicit
    basic_string(
        const Type&      _text,
        const Allocator& _allocator = Allocator(),
        typename internal::string_if_view<
            Type, CharT, Traits>::type = 0
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        const view text = _text;

        Traits::copy(m_start(text.size()),
                     text.data(),
                     text.size());
    }

    /**
     * @brief Copies some characters of what converts to a view.
     *
     * @param[in] _text       what converts to a view.
     * @param[in] _pos        the first character's place.
     * @param[in] _count      the most characters.
     * @param[in] _allocator  the allocator.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        const Type&      _text,
        size_type        _pos,
        size_type        _count,
        const Allocator& _allocator = Allocator(),
        typename internal::string_if_view<
            Type, CharT, Traits>::type = 0
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        const view text = view(_text).substr(_pos,
                                             _count);

        Traits::copy(m_start(text.size()),
                     text.data(),
                     text.size());
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the characters of a string, which is then empty.
     *
     * @param[in,out] _other  the string.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        basic_string&& _other
    ) RE_STD_NOEXCEPT
        : m_head(re_std::move(_other.m_head)),
          m_size(_other.m_size),
          m_body(_other.m_body)
    {
        _other.m_forget();
    }

    /**
     * @brief Takes the characters of a string, or copies them where the
     *        allocators differ.
     *
     * @param[in,out] _other      the string; empty after a move.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        basic_string&&   _other,
        const Allocator& _allocator
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        if ( (memory::always_equal) ||
             (m_head.memory() == _other.m_head.memory()) )
        {
            m_take_over(_other);
        }
        else
        {
            Traits::copy(m_start(_other.m_size),
                         _other.data(),
                         _other.m_size);
        }
    }

    /**
     * @brief Takes the characters of a string from a place on.
     *
     * @param[in,out] _other      the string.
     * @param[in]     _pos        the first character's place.
     * @param[in]     _allocator  the allocator.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        basic_string&&   _other,
        size_type        _pos,
        const Allocator& _allocator = Allocator()
    )
        : basic_string(re_std::move(_other),
                       _pos,
                       npos,
                       _allocator)
    {}

    /**
     * @brief Takes some characters of a string, in the room they are in where
     *        the allocators are equal (C++23).
     *
     * @param[in,out] _other      the string; what is left in it is not said.
     * @param[in]     _pos        the first character's place.
     * @param[in]     _count      the most characters.
     * @param[in]     _allocator  the allocator.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        basic_string&&   _other,
        size_type        _pos,
        size_type        _count,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        const size_type count = _other.m_count_from(_pos,
                                                    _count,
                                                    "re_std::basic_string");

        if ( (memory::always_equal) ||
             (m_head.memory() == _other.m_head.memory()) )
        {
            Traits::move(_other.data(),
                         _other.data() + _pos,
                         count);
            _other.m_end_at(count);
            m_take_over(_other);
        }
        else
        {
            Traits::copy(m_start(count),
                         _other.data() + _pos,
                         count);
        }
    }

    /**
     * @brief Copies the characters of a list.
     *
     * @param[in] _list       the characters.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        std::initializer_list<CharT> _list,
        const Allocator&             _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        Traits::copy(m_start(_list.size()),
                     _list.begin(),
                     _list.size());
    }

    /**
     * @brief Copies the characters of a range (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    basic_string(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_range<Range, CharT>::type = 0
    )
        : m_head(_allocator),
          m_size(0),
          m_body()
    {
        basic_string text(_allocator);

        auto       at  = ranges::begin(_range);
        const auto end = ranges::end(_range);

        for (; at != end; ++at)
        {
            text.push_back(static_cast<CharT>(*at));
        }

        m_take_over(text);
    }

    /**
     * @brief Not possible: a null pointer is no string (C++23).
     */
    basic_string(
        decltype(nullptr)
    ) = delete;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives back what the string has.
     */
    RE_STD_CONSTEXPR_CPP20
    ~basic_string()
    {
        m_give_back();
    }

    // -------------------------------------------------------------------------
    // assignment
    // -------------------------------------------------------------------------

    /**
     * @brief Copies a string.
     *
     * @param[in] _other  the string.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator=(
        const basic_string& _other
    )
    {
        if (this == re_std::addressof(_other))
        {
            return *this;
        }

        if ( (memory::follows_copy)   &&
             (!memory::always_equal)  &&
             (!(m_head.memory() == _other.m_head.memory())) )
        {
            // the other allocator is asked first, as it may refuse; what this
            // one gave, that one could not take back
            basic_string text(_other,
                              _other.m_head.memory());

            m_give_back();
            internal::container_follow<memory::follows_copy>::copy(
                m_head.memory(),
                _other.m_head.memory());
            m_take_over(text);

            return *this;
        }

        internal::container_follow<memory::follows_copy>::copy(
            m_head.memory(),
            _other.m_head.memory());

        return assign(_other.data(),
                      _other.m_size);
    }

    /**
     * @brief Copies a null-terminated string.
     *
     * @param[in] _text  the string, null-terminated.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator=(
        const CharT* _text
    )
    {
        return assign(_text);
    }

    /**
     * @brief Makes the string one character.
     *
     * @param[in] _character  the character.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator=(
        CharT _character
    )
    {
        return assign(1,
                      _character);
    }

    /**
     * @brief Copies the characters of what converts to a view.
     *
     * @param[in] _text  what converts to a view.
     * @return *this.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    operator=(
        const Type& _text
    )
    {
        return assign(_text);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the characters of a string, or copies them where the
     *        allocators differ and this one stays.
     *
     * @param[in,out] _other  the string; empty after a move.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator=(
        basic_string&& _other
    ) RE_STD_NOEXCEPT_IF(
        (memory::follows_move) ||
        (memory::always_equal))
    {
        if (this == re_std::addressof(_other))
        {
            return *this;
        }

        if ( (!memory::follows_move)  &&
             (!memory::always_equal)  &&
             (!(m_head.memory() == _other.m_head.memory())) )
        {
            return assign(_other.data(),
                          _other.m_size);
        }

        m_give_back();
        internal::container_follow<memory::follows_move>::copy(
            m_head.memory(),
            _other.m_head.memory());
        m_take_over(_other);

        return *this;
    }

    /**
     * @brief Copies the characters of a list.
     *
     * @param[in] _list  the characters.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator=(
        std::initializer_list<CharT> _list
    )
    {
        return assign(_list.begin(),
                      _list.size());
    }

    /**
     * @brief Not possible: a null pointer is no string (C++23).
     */
    basic_string&
    operator=(
        decltype(nullptr)
    ) = delete;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // iterators
    // -------------------------------------------------------------------------

    /**
     * @brief Gives an iterator to the first character.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    begin() RE_STD_NOEXCEPT
    {
        return iterator(data());
    }

    /**
     * @brief Gives an iterator to the first character.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    begin() const RE_STD_NOEXCEPT
    {
        return const_iterator(data());
    }

    /**
     * @brief Gives an iterator past the last character.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    end() RE_STD_NOEXCEPT
    {
        return iterator(data() + m_size);
    }

    /**
     * @brief Gives an iterator past the last character.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    end() const RE_STD_NOEXCEPT
    {
        return const_iterator(data() + m_size);
    }

    /**
     * @brief Gives an iterator to the last character, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reverse_iterator
    rbegin() RE_STD_NOEXCEPT
    {
        return reverse_iterator(end());
    }

    /**
     * @brief Gives an iterator to the last character, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    rbegin() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(end());
    }

    /**
     * @brief Gives an iterator before the first character, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reverse_iterator
    rend() RE_STD_NOEXCEPT
    {
        return reverse_iterator(begin());
    }

    /**
     * @brief Gives an iterator before the first character, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    rend() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(begin());
    }

    /**
     * @brief Gives an iterator to the first character.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    cbegin() const RE_STD_NOEXCEPT
    {
        return begin();
    }

    /**
     * @brief Gives an iterator past the last character.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    cend() const RE_STD_NOEXCEPT
    {
        return end();
    }

    /**
     * @brief Gives an iterator to the last character, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    crbegin() const RE_STD_NOEXCEPT
    {
        return rbegin();
    }

    /**
     * @brief Gives an iterator before the first character, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    crend() const RE_STD_NOEXCEPT
    {
        return rend();
    }

    // -------------------------------------------------------------------------
    // room
    // -------------------------------------------------------------------------

    /**
     * @brief Counts the characters.
     *
     * @return how many there are, without the null after them.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    size() const RE_STD_NOEXCEPT
    {
        return m_size;
    }

    /**
     * @brief Counts the characters.
     *
     * @return size().
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    length() const RE_STD_NOEXCEPT
    {
        return m_size;
    }

    /**
     * @brief Tells whether the string has no character.
     *
     * @return true if it has none.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    bool
    empty() const RE_STD_NOEXCEPT
    {
        return (m_size == 0);
    }

    /**
     * @brief Finds the most characters a string can have.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    max_size() const RE_STD_NOEXCEPT
    {
        // a place is a difference_type too, and there is a null at the end
        const size_type most  = memory::most(m_head.memory());
        const size_type reach = static_cast<size_type>(-1) / 2 / sizeof(CharT);

        return ((most < reach) ? most : reach) - 1;
    }

    /**
     * @brief Finds how many characters the string has room for.
     *
     * @return the count, without the null.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    capacity() const RE_STD_NOEXCEPT
    {
        return (m_is_away()) ? m_body.capacity : own_capacity;
    }

    /**
     * @brief Makes the string longer, by one character again and again, or
     *        shorter.
     *
     * @param[in] _count      how many characters it is to have.
     * @param[in] _character  the character.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        size_type _count,
        CharT     _character
    )
    {
        if (_count > m_size)
        {
            append(_count - m_size,
                   _character);
        }
        else
        {
            m_end_at(_count);
        }

        return;
    }

    /**
     * @brief Makes the string longer, by null characters, or shorter.
     *
     * @param[in] _count  how many characters it is to have.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        size_type _count
    )
    {
        resize(_count,
               CharT());

        return;
    }

    /**
     * @brief Makes the string what a function writes into its room, which saves
     *        filling it first (C++23).
     *
     * @note    The characters the string has are there when the function
     *          begins; those after them are not written yet.
     *
     * @param[in] _count      the most characters the function will write.
     * @param[in] _operation  the function: given the first character's address
     *                        and _count, it writes and returns how many
     *                        characters the string is to have.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Operation>
    RE_STD_CONSTEXPR_CPP20
    void
    resize_and_overwrite(
        size_type _count,
        Operation _operation
    )
    {
        m_room_for(_count);

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            // both by value, so that it may take either as it likes
            const size_type size = static_cast<size_type>(
                re_std::move(_operation)(data(),
                                         static_cast<size_type>(_count)));
        #else
            const size_type size = static_cast<size_type>(
                _operation(data(), _count));
        #endif

        m_end_at(size);

        return;
    }

    /**
     * @brief Makes room for characters to come.
     *
     * @param[in] _count  how many characters the string is to have room for in
     *                    all; less than there is does nothing (C++20).
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    reserve(
        size_type _count
    )
    {
        m_room_for(_count);

        return;
    }

#if !RE_STD_LANG_IS_CPP26_OR_HIGHER

    /**
     * @brief Gives back room that is not used: shrink_to_fit, under the name it
     *        had first. C++20 deprecates it and C++26 has it no more.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    reserve()
    {
        shrink_to_fit();

        return;
    }

#endif  // !RE_STD_LANG_IS_CPP26_OR_HIGHER

    /**
     * @brief Gives back room that is not used.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    shrink_to_fit()
    {
        if ( (!m_is_away()) ||
             (m_size == m_body.capacity) )
        {
            return;
        }

        basic_string text(m_head.memory());

        Traits::copy(text.m_start(m_size),
                     data(),
                     m_size);

        m_give_back();
        m_take_over(text);

        return;
    }

    /**
     * @brief Takes the characters away, and keeps the room.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    clear() RE_STD_NOEXCEPT
    {
        m_end_at(0);

        return;
    }

    // -------------------------------------------------------------------------
    // characters
    // -------------------------------------------------------------------------

    /**
     * @brief Gives a character, or the null at the end.
     *
     * @param[in] _pos  its place.
     * @pre    _pos <= size().
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    operator[](
        size_type _pos
    ) RE_STD_NOEXCEPT
    {
        return data()[_pos];
    }

    /**
     * @brief Gives a character, or the null at the end.
     *
     * @param[in] _pos  its place.
     * @pre    _pos <= size().
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    operator[](
        size_type _pos
    ) const RE_STD_NOEXCEPT
    {
        return data()[_pos];
    }

    /**
     * @brief Gives a character.
     *
     * @param[in] _pos  its place.
     * @return it.
     * @throws re_std::out_of_range if there is none there.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    at(
        size_type _pos
    )
    {
        if (_pos >= m_size)
        {
            internal::sv_throw_out_of_range("re_std::basic_string::at");
        }

        return data()[_pos];
    }

    /**
     * @brief Gives a character.
     *
     * @param[in] _pos  its place.
     * @return it.
     * @throws re_std::out_of_range if there is none there.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    at(
        size_type _pos
    ) const
    {
        if (_pos >= m_size)
        {
            internal::sv_throw_out_of_range("re_std::basic_string::at");
        }

        return data()[_pos];
    }

    /**
     * @brief Gives the first character.
     *
     * @pre    The string is not empty.
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    front() RE_STD_NOEXCEPT
    {
        return data()[0];
    }

    /**
     * @brief Gives the first character.
     *
     * @pre    The string is not empty.
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    front() const RE_STD_NOEXCEPT
    {
        return data()[0];
    }

    /**
     * @brief Gives the last character.
     *
     * @pre    The string is not empty.
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    back() RE_STD_NOEXCEPT
    {
        return data()[m_size - 1];
    }

    /**
     * @brief Gives the last character.
     *
     * @pre    The string is not empty.
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    back() const RE_STD_NOEXCEPT
    {
        return data()[m_size - 1];
    }

    /**
     * @brief Gives the address of the first character, with a null after the
     *        last.
     *
     * @return the address.
     */
    RE_STD_CONSTEXPR_CPP20
    const CharT*
    data() const RE_STD_NOEXCEPT
    {
        return (m_is_away()) ? internal::container_address(m_head.away)
                             : m_body.own;
    }

    /**
     * @brief Gives the address of the first character, to write them (C++17).
     *
     * @return the address.
     */
    RE_STD_CONSTEXPR_CPP20
    CharT*
    data() RE_STD_NOEXCEPT
    {
        return (m_is_away()) ? internal::container_address(m_head.away)
                             : m_body.own;
    }

    /**
     * @brief Gives the string as a null-terminated one.
     *
     * @return the address of its first character.
     */
    RE_STD_CONSTEXPR_CPP20
    const CharT*
    c_str() const RE_STD_NOEXCEPT
    {
        return data();
    }

    /**
     * @brief Gives a view of the string, good until the string changes.
     *
     * @return the view.
     */
    RE_STD_CONSTEXPR_CPP20
    operator basic_string_view<CharT, Traits>() const RE_STD_NOEXCEPT
    {
        return view(data(),
                    m_size);
    }

    /**
     * @brief Gives the allocator.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR_CPP20
    Allocator
    get_allocator() const RE_STD_NOEXCEPT
    {
        return m_head.memory();
    }

    // -------------------------------------------------------------------------
    // more characters at the end
    // -------------------------------------------------------------------------

    /**
     * @brief Appends a string.
     *
     * @param[in] _other  the string.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator+=(
        const basic_string& _other
    )
    {
        return append(_other);
    }

    /**
     * @brief Appends a null-terminated string.
     *
     * @param[in] _text  the string, null-terminated.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator+=(
        const CharT* _text
    )
    {
        return append(_text);
    }

    /**
     * @brief Appends a character.
     *
     * @param[in] _character  the character.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator+=(
        CharT _character
    )
    {
        push_back(_character);

        return *this;
    }

    /**
     * @brief Appends the characters of what converts to a view.
     *
     * @param[in] _text  what converts to a view.
     * @return *this.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    operator+=(
        const Type& _text
    )
    {
        return append(_text);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Appends the characters of a list.
     *
     * @param[in] _list  the characters.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    operator+=(
        std::initializer_list<CharT> _list
    )
    {
        return append(_list.begin(),
                      _list.size());
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Appends characters, which may be of this string.
     *
     * @param[in] _text   the characters.
     * @param[in] _count  how many.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    append(
        const CharT* _text,
        size_type    _count
    )
    {
        if (_count > (capacity() - m_size))
        {
            return m_splice(m_size,
                            0,
                            _text,
                            _count);
        }

        CharT* const to = data() + m_size;

        // they may be this string's own, and its null among them, which moves
        Traits::move(to,
                     _text,
                     _count);
        Traits::assign(to[_count],
                       CharT());
        m_size += _count;

        return *this;
    }

    /**
     * @brief Appends a string.
     *
     * @param[in] _other  the string.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    append(
        const basic_string& _other
    )
    {
        return append(_other.data(),
                      _other.m_size);
    }

    /**
     * @brief Appends some characters of a string.
     *
     * @param[in] _other  the string.
     * @param[in] _pos    the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    append(
        const basic_string& _other,
        size_type           _pos,
        size_type           _count = npos
    )
    {
        const size_type count = _other.m_count_from(
            _pos,
            _count,
            "re_std::basic_string::append");

        return append(_other.data() + _pos,
                      count);
    }

    /**
     * @brief Appends the characters of what converts to a view.
     *
     * @param[in] _text  what converts to a view.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    append(
        const Type& _text
    )
    {
        const view text = _text;

        return append(text.data(),
                      text.size());
    }

    /**
     * @brief Appends some characters of what converts to a view.
     *
     * @param[in] _text   what converts to a view.
     * @param[in] _pos    the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    append(
        const Type& _text,
        size_type   _pos,
        size_type   _count = npos
    )
    {
        const view text = view(_text).substr(_pos,
                                             _count);

        return append(text.data(),
                      text.size());
    }

    /**
     * @brief Appends a null-terminated string.
     *
     * @param[in] _text  the string, null-terminated.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    append(
        const CharT* _text
    )
    {
        return append(_text,
                      Traits::length(_text));
    }

    /**
     * @brief Appends some characters of a null-terminated string (C++26).
     *
     * @param[in] _text   the string, null-terminated.
     * @param[in] _pos    the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    append(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    )
    {
        const view text = view(_text).substr(_pos,
                                             _count);

        return append(text.data(),
                      text.size());
    }

    /**
     * @brief Appends one character again and again.
     *
     * @param[in] _count      how many.
     * @param[in] _character  the character.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    append(
        size_type _count,
        CharT     _character
    )
    {
        return m_splice_fill(m_size,
                             0,
                             _count,
                             _character);
    }

    /**
     * @brief Appends the characters from one iterator to another.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<
        Iterator, basic_string&>::type
    append(
        Iterator _first,
        Iterator _last
    )
    {
        const basic_string text(_first,
                                _last,
                                m_head.memory());

        return append(text.data(),
                      text.m_size);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Appends the characters of a list.
     *
     * @param[in] _list  the characters.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    append(
        std::initializer_list<CharT> _list
    )
    {
        return append(_list.begin(),
                      _list.size());
    }

    /**
     * @brief Appends the characters of a range (C++23).
     *
     * @param[in] _range  the range.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<
        Range, CharT, basic_string&>::type
    append_range(
        Range&& _range
    )
    {
        const basic_string text(from_range,
                                re_std::forward<Range>(_range),
                                m_head.memory());

        return append(text.data(),
                      text.m_size);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Appends a character.
     *
     * @param[in] _character  the character.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_back(
        CharT _character
    )
    {
        if (m_size == capacity())
        {
            m_room_for(m_size + 1);
        }

        CharT* const to = data() + m_size;

        Traits::assign(to[0],
                       _character);
        Traits::assign(to[1],
                       CharT());
        ++m_size;

        return;
    }

    // -------------------------------------------------------------------------
    // other characters
    // -------------------------------------------------------------------------

    /**
     * @brief Makes the string characters, which may be of this string.
     *
     * @param[in] _text   the characters.
     * @param[in] _count  how many.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        const CharT* _text,
        size_type    _count
    )
    {
        if (_count > capacity())
        {
            return m_splice(0,
                            m_size,
                            _text,
                            _count);
        }

        Traits::move(data(),
                     _text,
                     _count);
        m_end_at(_count);

        return *this;
    }

    /**
     * @brief Makes the string a copy of a string, its allocator included where
     *        that goes with it.
     *
     * @param[in] _other  the string.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        const basic_string& _other
    )
    {
        return (*this = _other);
    }

    /**
     * @brief Makes the string some characters of a string.
     *
     * @param[in] _other  the string.
     * @param[in] _pos    the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        const basic_string& _other,
        size_type           _pos,
        size_type           _count = npos
    )
    {
        const size_type count = _other.m_count_from(
            _pos,
            _count,
            "re_std::basic_string::assign");

        return assign(_other.data() + _pos,
                      count);
    }

    /**
     * @brief Makes the string the characters of what converts to a view.
     *
     * @param[in] _text  what converts to a view.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    assign(
        const Type& _text
    )
    {
        const view text = _text;

        return assign(text.data(),
                      text.size());
    }

    /**
     * @brief Makes the string some characters of what converts to a view.
     *
     * @param[in] _text   what converts to a view.
     * @param[in] _pos    the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    assign(
        const Type& _text,
        size_type   _pos,
        size_type   _count = npos
    )
    {
        const view text = view(_text).substr(_pos,
                                             _count);

        return assign(text.data(),
                      text.size());
    }

    /**
     * @brief Makes the string a null-terminated string.
     *
     * @param[in] _text  the string, null-terminated.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        const CharT* _text
    )
    {
        return assign(_text,
                      Traits::length(_text));
    }

    /**
     * @brief Makes the string some characters of a null-terminated string
     *        (C++26).
     *
     * @param[in] _text   the string, null-terminated.
     * @param[in] _pos    the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    )
    {
        const view text = view(_text).substr(_pos,
                                             _count);

        return assign(text.data(),
                      text.size());
    }

    /**
     * @brief Makes the string one character again and again.
     *
     * @param[in] _count      how many.
     * @param[in] _character  the character.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        size_type _count,
        CharT     _character
    )
    {
        return m_splice_fill(0,
                             m_size,
                             _count,
                             _character);
    }

    /**
     * @brief Makes the string the characters from one iterator to another.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<
        Iterator, basic_string&>::type
    assign(
        Iterator _first,
        Iterator _last
    )
    {
        const basic_string text(_first,
                                _last,
                                m_head.memory());

        return assign(text.data(),
                      text.m_size);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the characters of a string, as operator= does.
     *
     * @param[in,out] _other  the string; empty after a move.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        basic_string&& _other
    ) RE_STD_NOEXCEPT_IF(
        (memory::follows_move) ||
        (memory::always_equal))
    {
        return (*this = re_std::move(_other));
    }

    /**
     * @brief Makes the string the characters of a list.
     *
     * @param[in] _list  the characters.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    assign(
        std::initializer_list<CharT> _list
    )
    {
        return assign(_list.begin(),
                      _list.size());
    }

    /**
     * @brief Makes the string the characters of a range (C++23).
     *
     * @param[in] _range  the range.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<
        Range, CharT, basic_string&>::type
    assign_range(
        Range&& _range
    )
    {
        const basic_string text(from_range,
                                re_std::forward<Range>(_range),
                                m_head.memory());

        return assign(text.data(),
                      text.m_size);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // characters in between
    // -------------------------------------------------------------------------

    /**
     * @brief Inserts characters, which may be of this string.
     *
     * @param[in] _pos    the place they go before.
     * @param[in] _text   the characters.
     * @param[in] _count  how many.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    insert(
        size_type    _pos,
        const CharT* _text,
        size_type    _count
    )
    {
        m_count_from(_pos,
                     0,
                     "re_std::basic_string::insert");

        return m_splice(_pos,
                        0,
                        _text,
                        _count);
    }

    /**
     * @brief Inserts a string.
     *
     * @param[in] _pos    the place they go before.
     * @param[in] _other  the string.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    insert(
        size_type           _pos,
        const basic_string& _other
    )
    {
        return insert(_pos,
                      _other.data(),
                      _other.m_size);
    }

    /**
     * @brief Inserts some characters of a string.
     *
     * @param[in] _pos    the place they go before.
     * @param[in] _other  the string.
     * @param[in] _from   the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos or _from is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    insert(
        size_type           _pos,
        const basic_string& _other,
        size_type           _from,
        size_type           _count = npos
    )
    {
        const size_type count = _other.m_count_from(
            _from,
            _count,
            "re_std::basic_string::insert");

        return insert(_pos,
                      _other.data() + _from,
                      count);
    }

    /**
     * @brief Inserts the characters of what converts to a view.
     *
     * @param[in] _pos   the place they go before.
     * @param[in] _text  what converts to a view.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    insert(
        size_type   _pos,
        const Type& _text
    )
    {
        const view text = _text;

        return insert(_pos,
                      text.data(),
                      text.size());
    }

    /**
     * @brief Inserts some characters of what converts to a view.
     *
     * @param[in] _pos    the place they go before.
     * @param[in] _text   what converts to a view.
     * @param[in] _from   the first character's place in it.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos or _from is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    insert(
        size_type   _pos,
        const Type& _text,
        size_type   _from,
        size_type   _count = npos
    )
    {
        const view text = view(_text).substr(_from,
                                             _count);

        return insert(_pos,
                      text.data(),
                      text.size());
    }

    /**
     * @brief Inserts a null-terminated string.
     *
     * @param[in] _pos   the place they go before.
     * @param[in] _text  the string, null-terminated.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    insert(
        size_type    _pos,
        const CharT* _text
    )
    {
        return insert(_pos,
                      _text,
                      Traits::length(_text));
    }

    /**
     * @brief Inserts one character again and again.
     *
     * @param[in] _pos        the place they go before.
     * @param[in] _count      how many.
     * @param[in] _character  the character.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    insert(
        size_type _pos,
        size_type _count,
        CharT     _character
    )
    {
        m_count_from(_pos,
                     0,
                     "re_std::basic_string::insert");

        return m_splice_fill(_pos,
                             0,
                             _count,
                             _character);
    }

    /**
     * @brief Inserts a character.
     *
     * @param[in] _at         where it goes before.
     * @param[in] _character  the character.
     * @return an iterator to it.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        CharT          _character
    )
    {
        const size_type pos = m_place(_at);

        m_splice_fill(pos,
                      0,
                      1,
                      _character);

        return begin() + static_cast<difference_type>(pos);
    }

    /**
     * @brief Inserts one character again and again.
     *
     * @param[in] _at         where they go before.
     * @param[in] _count      how many.
     * @param[in] _character  the character.
     * @return an iterator to the first of them, or to where they would be.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        size_type      _count,
        CharT          _character
    )
    {
        const size_type pos = m_place(_at);

        m_splice_fill(pos,
                      0,
                      _count,
                      _character);

        return begin() + static_cast<difference_type>(pos);
    }

    /**
     * @brief Inserts the characters from one iterator to another.
     *
     * @param[in] _at     where they go before.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return an iterator to the first of them, or to where they would be.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<
        Iterator, iterator>::type
    insert(
        const_iterator _at,
        Iterator       _first,
        Iterator       _last
    )
    {
        const size_type    pos = m_place(_at);
        const basic_string text(_first,
                                _last,
                                m_head.memory());

        m_splice(pos,
                 0,
                 text.data(),
                 text.m_size);

        return begin() + static_cast<difference_type>(pos);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Inserts the characters of a list.
     *
     * @param[in] _at    where they go before.
     * @param[in] _list  the characters.
     * @return an iterator to the first of them, or to where they would be.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator               _at,
        std::initializer_list<CharT> _list
    )
    {
        const size_type pos = m_place(_at);

        m_splice(pos,
                 0,
                 _list.begin(),
                 _list.size());

        return begin() + static_cast<difference_type>(pos);
    }

    /**
     * @brief Inserts the characters of a range (C++23).
     *
     * @param[in] _at     where they go before.
     * @param[in] _range  the range.
     * @return an iterator to the first of them, or to where they would be.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<
        Range, CharT, iterator>::type
    insert_range(
        const_iterator _at,
        Range&&        _range
    )
    {
        const size_type    pos = m_place(_at);
        const basic_string text(from_range,
                                re_std::forward<Range>(_range),
                                m_head.memory());

        m_splice(pos,
                 0,
                 text.data(),
                 text.m_size);

        return begin() + static_cast<difference_type>(pos);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // fewer characters
    // -------------------------------------------------------------------------

    /**
     * @brief Takes characters away.
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    erase(
        size_type _pos   = 0,
        size_type _count = npos
    )
    {
        const size_type count = m_count_from(_pos,
                                             _count,
                                             "re_std::basic_string::erase");

        m_close(_pos,
                count);

        return *this;
    }

    /**
     * @brief Takes a character away.
     *
     * @param[in] _at  where it is.
     * @return an iterator to the character after it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase(
        const_iterator _at
    ) RE_STD_NOEXCEPT
    {
        const size_type pos = m_place(_at);

        m_close(pos,
                1);

        return begin() + static_cast<difference_type>(pos);
    }

    /**
     * @brief Takes the characters from one iterator to another away.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return an iterator to the character after them.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase(
        const_iterator _first,
        const_iterator _last
    ) RE_STD_NOEXCEPT
    {
        const size_type pos = m_place(_first);

        m_close(pos,
                static_cast<size_type>(_last - _first));

        return begin() + static_cast<difference_type>(pos);
    }

    /**
     * @brief Takes the last character away.
     *
     * @pre    The string is not empty.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    pop_back() RE_STD_NOEXCEPT
    {
        m_end_at(m_size - 1);

        return;
    }

    // -------------------------------------------------------------------------
    // characters for others
    // -------------------------------------------------------------------------

    /**
     * @brief Replaces characters by others, which may be of this string.
     *
     * @param[in] _pos     the first one's place.
     * @param[in] _count   the most characters that go.
     * @param[in] _text    the others.
     * @param[in] _length  how many others.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        size_type    _pos,
        size_type    _count,
        const CharT* _text,
        size_type    _length
    )
    {
        const size_type count = m_count_from(_pos,
                                             _count,
                                             "re_std::basic_string::replace");

        return m_splice(_pos,
                        count,
                        _text,
                        _length);
    }

    /**
     * @brief Replaces characters by a string.
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters that go.
     * @param[in] _other  the string.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        size_type           _pos,
        size_type           _count,
        const basic_string& _other
    )
    {
        return replace(_pos,
                       _count,
                       _other.data(),
                       _other.m_size);
    }

    /**
     * @brief Replaces characters by some of a string.
     *
     * @param[in] _pos     the first one's place.
     * @param[in] _count   the most characters that go.
     * @param[in] _other   the string.
     * @param[in] _from    the first character's place in it.
     * @param[in] _length  the most characters of it.
     * @return *this.
     * @throws re_std::out_of_range if _pos or _from is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        size_type           _pos,
        size_type           _count,
        const basic_string& _other,
        size_type           _from,
        size_type           _length = npos
    )
    {
        const size_type length = _other.m_count_from(
            _from,
            _length,
            "re_std::basic_string::replace");

        return replace(_pos,
                       _count,
                       _other.data() + _from,
                       length);
    }

    /**
     * @brief Replaces characters by those of what converts to a view.
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters that go.
     * @param[in] _text   what converts to a view.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    replace(
        size_type   _pos,
        size_type   _count,
        const Type& _text
    )
    {
        const view text = _text;

        return replace(_pos,
                       _count,
                       text.data(),
                       text.size());
    }

    /**
     * @brief Replaces characters by some of what converts to a view.
     *
     * @param[in] _pos     the first one's place.
     * @param[in] _count   the most characters that go.
     * @param[in] _text    what converts to a view.
     * @param[in] _from    the first character's place in it.
     * @param[in] _length  the most characters of it.
     * @return *this.
     * @throws re_std::out_of_range if _pos or _from is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    replace(
        size_type   _pos,
        size_type   _count,
        const Type& _text,
        size_type   _from,
        size_type   _length = npos
    )
    {
        const view text = view(_text).substr(_from,
                                             _length);

        return replace(_pos,
                       _count,
                       text.data(),
                       text.size());
    }

    /**
     * @brief Replaces characters by a null-terminated string.
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters that go.
     * @param[in] _text   the string, null-terminated.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        size_type    _pos,
        size_type    _count,
        const CharT* _text
    )
    {
        return replace(_pos,
                       _count,
                       _text,
                       Traits::length(_text));
    }

    /**
     * @brief Replaces characters by one again and again.
     *
     * @param[in] _pos        the first one's place.
     * @param[in] _count      the most characters that go.
     * @param[in] _length     how many times.
     * @param[in] _character  the character.
     * @return *this.
     * @throws re_std::out_of_range if _pos is past the end.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        size_type _pos,
        size_type _count,
        size_type _length,
        CharT     _character
    )
    {
        const size_type count = m_count_from(_pos,
                                             _count,
                                             "re_std::basic_string::replace");

        return m_splice_fill(_pos,
                             count,
                             _length,
                             _character);
    }

    /**
     * @brief Replaces the characters from one iterator to another by a string.
     *
     * @param[in] _first  the first one.
     * @param[in] _last   the end of them.
     * @param[in] _other  the string.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        const_iterator      _first,
        const_iterator      _last,
        const basic_string& _other
    )
    {
        return m_splice(m_place(_first),
                        static_cast<size_type>(_last - _first),
                        _other.data(),
                        _other.m_size);
    }

    /**
     * @brief Replaces the characters from one iterator to another by those of
     *        what converts to a view.
     *
     * @param[in] _first  the first one.
     * @param[in] _last   the end of them.
     * @param[in] _text   what converts to a view.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, basic_string&>::type
    replace(
        const_iterator _first,
        const_iterator _last,
        const Type&    _text
    )
    {
        const view text = _text;

        return m_splice(m_place(_first),
                        static_cast<size_type>(_last - _first),
                        text.data(),
                        text.size());
    }

    /**
     * @brief Replaces the characters from one iterator to another by others,
     *        which may be of this string.
     *
     * @param[in] _first   the first one.
     * @param[in] _last    the end of them.
     * @param[in] _text    the others.
     * @param[in] _length  how many others.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        const_iterator _first,
        const_iterator _last,
        const CharT*   _text,
        size_type      _length
    )
    {
        return m_splice(m_place(_first),
                        static_cast<size_type>(_last - _first),
                        _text,
                        _length);
    }

    /**
     * @brief Replaces the characters from one iterator to another by a
     *        null-terminated string.
     *
     * @param[in] _first  the first one.
     * @param[in] _last   the end of them.
     * @param[in] _text   the string, null-terminated.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        const_iterator _first,
        const_iterator _last,
        const CharT*   _text
    )
    {
        return m_splice(m_place(_first),
                        static_cast<size_type>(_last - _first),
                        _text,
                        Traits::length(_text));
    }

    /**
     * @brief Replaces the characters from one iterator to another by one again
     *        and again.
     *
     * @param[in] _first      the first one.
     * @param[in] _last       the end of them.
     * @param[in] _length     how many times.
     * @param[in] _character  the character.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        const_iterator _first,
        const_iterator _last,
        size_type      _length,
        CharT          _character
    )
    {
        return m_splice_fill(m_place(_first),
                             static_cast<size_type>(_last - _first),
                             _length,
                             _character);
    }

    /**
     * @brief Replaces the characters from one iterator to another by those two
     *        others give.
     *
     * @param[in] _first        the first one.
     * @param[in] _last         the end of them.
     * @param[in] _other_first  the first of the others.
     * @param[in] _other_last   the end of them.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<
        Iterator, basic_string&>::type
    replace(
        const_iterator _first,
        const_iterator _last,
        Iterator       _other_first,
        Iterator       _other_last
    )
    {
        const basic_string text(_other_first,
                                _other_last,
                                m_head.memory());

        return m_splice(m_place(_first),
                        static_cast<size_type>(_last - _first),
                        text.data(),
                        text.m_size);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Replaces the characters from one iterator to another by those of a
     *        list.
     *
     * @param[in] _first  the first one.
     * @param[in] _last   the end of them.
     * @param[in] _list   the others.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    replace(
        const_iterator               _first,
        const_iterator               _last,
        std::initializer_list<CharT> _list
    )
    {
        return m_splice(m_place(_first),
                        static_cast<size_type>(_last - _first),
                        _list.begin(),
                        _list.size());
    }

    /**
     * @brief Replaces the characters from one iterator to another by those of a
     *        range (C++23).
     *
     * @param[in] _first  the first one.
     * @param[in] _last   the end of them.
     * @param[in] _range  the range.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<
        Range, CharT, basic_string&>::type
    replace_with_range(
        const_iterator _first,
        const_iterator _last,
        Range&&        _range
    )
    {
        const basic_string text(from_range,
                                re_std::forward<Range>(_range),
                                m_head.memory());

        return m_splice(m_place(_first),
                        static_cast<size_type>(_last - _first),
                        text.data(),
                        text.m_size);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // the string as a whole
    // -------------------------------------------------------------------------

    /**
     * @brief Copies characters out, without a null after them.
     *
     * @param[out] _to     where they go.
     * @param[in]  _count  the most characters.
     * @param[in]  _pos    the first one's place.
     * @return how many were copied.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    copy(
        CharT*    _to,
        size_type _count,
        size_type _pos = 0
    ) const
    {
        const size_type count = m_count_from(_pos,
                                             _count,
                                             "re_std::basic_string::copy");

        Traits::copy(_to,
                     data() + _pos,
                     count);

        return count;
    }

    /**
     * @brief Swaps two strings.
     *
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        basic_string& _other
    ) RE_STD_NOEXCEPT_IF(
        (memory::follows_swap) ||
        (memory::always_equal))
    {
        const pointer   away = m_head.away;
        const size_type size = m_size;
        const body      own  = m_body;

        internal::container_follow<memory::follows_swap>::swap(
            m_head.memory(),
            _other.m_head.memory());

        m_head.away        = _other.m_head.away;
        m_size             = _other.m_size;
        m_body             = _other.m_body;
        _other.m_head.away = away;
        _other.m_size      = size;
        _other.m_body      = own;

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Copies characters into a string of their own.
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters.
     * @return the string.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string
    substr(
        size_type _pos   = 0,
        size_type _count = npos
    ) const &
    {
        return basic_string(*this,
                            _pos,
                            _count);
    }

    /**
     * @brief Makes a string that goes away the characters asked for, in the
     *        room they are in (C++23).
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters.
     * @return the string.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string
    substr(
        size_type _pos   = 0,
        size_type _count = npos
    ) &&
    {
        return basic_string(re_std::move(*this),
                            _pos,
                            _count);
    }

#else

    /**
     * @brief Copies characters into a string of their own.
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters.
     * @return the string.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    basic_string
    substr(
        size_type _pos   = 0,
        size_type _count = npos
    ) const
    {
        return basic_string(*this,
                            _pos,
                            _count);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives a view of some characters, good until the string changes
     *        (C++26).
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  the most characters.
     * @return the view.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string_view<CharT, Traits>
    subview(
        size_type _pos   = 0,
        size_type _count = npos
    ) const
    {
        const size_type count = m_count_from(_pos,
                                             _count,
                                             "re_std::basic_string::subview");

        return view(data() + _pos,
                    count);
    }

    // -------------------------------------------------------------------------
    // searches
    // -------------------------------------------------------------------------

    /**
     * @brief Finds the first place, from one on, where a text is.
     *
     * @param[in] _other  the text.
     * @param[in] _pos    where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find(
        const basic_string& _other,
        size_type           _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find(view(_other),
                                _pos);
    }

    /**
     * @brief Finds the first place, from one on, where a text is.
     *
     * @param[in] _text  the text: what converts to a view.
     * @param[in] _pos   where the search begins.
     * @return the place, or npos where there is none.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, size_type>::type
    find(
        const Type& _text,
        size_type   _pos = 0
    ) const
    {
        return view(*this).find(view(_text),
                                _pos);
    }

    /**
     * @brief Finds the first place, from one on, where a text is.
     *
     * @param[in] _text   the text.
     * @param[in] _pos    where the search begins.
     * @param[in] _count  how many characters it has.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return view(*this).find(_text,
                                _pos,
                                _count);
    }

    /**
     * @brief Finds the first place, from one on, where a text is.
     *
     * @param[in] _text  the text, null-terminated.
     * @param[in] _pos   where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find(
        const CharT* _text,
        size_type    _pos = 0
    ) const
    {
        return view(*this).find(_text,
                                _pos);
    }

    /**
     * @brief Finds the first place, from one on, where a character is.
     *
     * @param[in] _character  the character.
     * @param[in] _pos        where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find(
        CharT     _character,
        size_type _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find(_character,
                                _pos);
    }

    /**
     * @brief Finds the last place, up to one, where a text is.
     *
     * @param[in] _other  the text.
     * @param[in] _pos    the last place it may be at.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    rfind(
        const basic_string& _other,
        size_type           _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).rfind(view(_other),
                                 _pos);
    }

    /**
     * @brief Finds the last place, up to one, where a text is.
     *
     * @param[in] _text  the text: what converts to a view.
     * @param[in] _pos   the last place it may be at.
     * @return the place, or npos where there is none.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, size_type>::type
    rfind(
        const Type& _text,
        size_type   _pos = npos
    ) const
    {
        return view(*this).rfind(view(_text),
                                 _pos);
    }

    /**
     * @brief Finds the last place, up to one, where a text is.
     *
     * @param[in] _text   the text.
     * @param[in] _pos    the last place it may be at.
     * @param[in] _count  how many characters it has.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    rfind(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return view(*this).rfind(_text,
                                 _pos,
                                 _count);
    }

    /**
     * @brief Finds the last place, up to one, where a text is.
     *
     * @param[in] _text  the text, null-terminated.
     * @param[in] _pos   the last place it may be at.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    rfind(
        const CharT* _text,
        size_type    _pos = npos
    ) const
    {
        return view(*this).rfind(_text,
                                 _pos);
    }

    /**
     * @brief Finds the last place, up to one, where a character is.
     *
     * @param[in] _character  the character.
     * @param[in] _pos        the last place it may be at.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    rfind(
        CharT     _character,
        size_type _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).rfind(_character,
                                 _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is one of some.
     *
     * @param[in] _other  the characters.
     * @param[in] _pos    where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_of(
        const basic_string& _other,
        size_type           _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_first_of(view(_other),
                                         _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is one of some.
     *
     * @param[in] _text  the characters: what converts to a view.
     * @param[in] _pos   where the search begins.
     * @return the place, or npos where there is none.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, size_type>::type
    find_first_of(
        const Type& _text,
        size_type   _pos = 0
    ) const
    {
        return view(*this).find_first_of(view(_text),
                                         _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is one of some.
     *
     * @param[in] _text   the characters.
     * @param[in] _pos    where the search begins.
     * @param[in] _count  how many there are.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_of(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return view(*this).find_first_of(_text,
                                         _pos,
                                         _count);
    }

    /**
     * @brief Finds the first character, from a place on, that is one of some.
     *
     * @param[in] _text  the characters, null-terminated.
     * @param[in] _pos   where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_of(
        const CharT* _text,
        size_type    _pos = 0
    ) const
    {
        return view(*this).find_first_of(_text,
                                         _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is the one given.
     *
     * @param[in] _character  the character.
     * @param[in] _pos        where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_of(
        CharT     _character,
        size_type _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_first_of(_character,
                                         _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is one of some.
     *
     * @param[in] _other  the characters.
     * @param[in] _pos    where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_of(
        const basic_string& _other,
        size_type           _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_last_of(view(_other),
                                        _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is one of some.
     *
     * @param[in] _text  the characters: what converts to a view.
     * @param[in] _pos   where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, size_type>::type
    find_last_of(
        const Type& _text,
        size_type   _pos = npos
    ) const
    {
        return view(*this).find_last_of(view(_text),
                                        _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is one of some.
     *
     * @param[in] _text   the characters.
     * @param[in] _pos    where the search begins, going back.
     * @param[in] _count  how many there are.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_of(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return view(*this).find_last_of(_text,
                                        _pos,
                                        _count);
    }

    /**
     * @brief Finds the last character, up to a place, that is one of some.
     *
     * @param[in] _text  the characters, null-terminated.
     * @param[in] _pos   where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_of(
        const CharT* _text,
        size_type    _pos = npos
    ) const
    {
        return view(*this).find_last_of(_text,
                                        _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is the one given.
     *
     * @param[in] _character  the character.
     * @param[in] _pos        where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_of(
        CharT     _character,
        size_type _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_last_of(_character,
                                        _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is none of some.
     *
     * @param[in] _other  the characters.
     * @param[in] _pos    where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_not_of(
        const basic_string& _other,
        size_type           _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_first_not_of(view(_other),
                                             _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is none of some.
     *
     * @param[in] _text  the characters: what converts to a view.
     * @param[in] _pos   where the search begins.
     * @return the place, or npos where there is none.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, size_type>::type
    find_first_not_of(
        const Type& _text,
        size_type   _pos = 0
    ) const
    {
        return view(*this).find_first_not_of(view(_text),
                                             _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is none of some.
     *
     * @param[in] _text   the characters.
     * @param[in] _pos    where the search begins.
     * @param[in] _count  how many there are.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_not_of(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return view(*this).find_first_not_of(_text,
                                             _pos,
                                             _count);
    }

    /**
     * @brief Finds the first character, from a place on, that is none of some.
     *
     * @param[in] _text  the characters, null-terminated.
     * @param[in] _pos   where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_not_of(
        const CharT* _text,
        size_type    _pos = 0
    ) const
    {
        return view(*this).find_first_not_of(_text,
                                             _pos);
    }

    /**
     * @brief Finds the first character, from a place on, that is not the one
     *        given.
     *
     * @param[in] _character  the character.
     * @param[in] _pos        where the search begins.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_first_not_of(
        CharT     _character,
        size_type _pos = 0
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_first_not_of(_character,
                                             _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is none of some.
     *
     * @param[in] _other  the characters.
     * @param[in] _pos    where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_not_of(
        const basic_string& _other,
        size_type           _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_last_not_of(view(_other),
                                            _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is none of some.
     *
     * @param[in] _text  the characters: what converts to a view.
     * @param[in] _pos   where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, size_type>::type
    find_last_not_of(
        const Type& _text,
        size_type   _pos = npos
    ) const
    {
        return view(*this).find_last_not_of(view(_text),
                                            _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is none of some.
     *
     * @param[in] _text   the characters.
     * @param[in] _pos    where the search begins, going back.
     * @param[in] _count  how many there are.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_not_of(
        const CharT* _text,
        size_type    _pos,
        size_type    _count
    ) const
    {
        return view(*this).find_last_not_of(_text,
                                            _pos,
                                            _count);
    }

    /**
     * @brief Finds the last character, up to a place, that is none of some.
     *
     * @param[in] _text  the characters, null-terminated.
     * @param[in] _pos   where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_not_of(
        const CharT* _text,
        size_type    _pos = npos
    ) const
    {
        return view(*this).find_last_not_of(_text,
                                            _pos);
    }

    /**
     * @brief Finds the last character, up to a place, that is not the one
     *        given.
     *
     * @param[in] _character  the character.
     * @param[in] _pos        where the search begins, going back.
     * @return the place, or npos where there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    find_last_not_of(
        CharT     _character,
        size_type _pos = npos
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).find_last_not_of(_character,
                                            _pos);
    }

    /**
     * @brief Tells whether the string begins with a text (C++20).
     *
     * @param[in] _text  the text.
     * @return true if it does.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    starts_with(
        basic_string_view<CharT, Traits> _text
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).starts_with(_text);
    }

    /**
     * @brief Tells whether the string begins with a character (C++20).
     *
     * @param[in] _character  the character.
     * @return true if it does.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    starts_with(
        CharT _character
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).starts_with(_character);
    }

    /**
     * @brief Tells whether the string begins with a null-terminated string
     *        (C++20).
     *
     * @param[in] _text  the string, null-terminated.
     * @return true if it does.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    starts_with(
        const CharT* _text
    ) const
    {
        return view(*this).starts_with(_text);
    }

    /**
     * @brief Tells whether the string ends with a text (C++20).
     *
     * @param[in] _text  the text.
     * @return true if it does.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    ends_with(
        basic_string_view<CharT, Traits> _text
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).ends_with(_text);
    }

    /**
     * @brief Tells whether the string ends with a character (C++20).
     *
     * @param[in] _character  the character.
     * @return true if it does.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    ends_with(
        CharT _character
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).ends_with(_character);
    }

    /**
     * @brief Tells whether the string ends with a null-terminated string
     *        (C++20).
     *
     * @param[in] _text  the string, null-terminated.
     * @return true if it does.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    ends_with(
        const CharT* _text
    ) const
    {
        return view(*this).ends_with(_text);
    }

    /**
     * @brief Tells whether the string has in it a text (C++23).
     *
     * @param[in] _text  the text.
     * @return true if it has.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    contains(
        basic_string_view<CharT, Traits> _text
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).contains(_text);
    }

    /**
     * @brief Tells whether the string has in it a character (C++23).
     *
     * @param[in] _character  the character.
     * @return true if it has.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    contains(
        CharT _character
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).contains(_character);
    }

    /**
     * @brief Tells whether the string has in it a null-terminated string
     *        (C++23).
     *
     * @param[in] _text  the string, null-terminated.
     * @return true if it has.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    contains(
        const CharT* _text
    ) const
    {
        return view(*this).contains(_text);
    }

    // -------------------------------------------------------------------------
    // comparison
    // -------------------------------------------------------------------------

    /**
     * @brief Compares the string with another.
     *
     * @param[in] _other  the other.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     */
    RE_STD_CONSTEXPR_CPP20
    int
    compare(
        const basic_string& _other
    ) const RE_STD_NOEXCEPT
    {
        return view(*this).compare(view(_other));
    }

    /**
     * @brief Compares characters with a string.
     *
     * @param[in] _pos    the first character's place here.
     * @param[in] _count  the most characters here.
     * @param[in] _other  the string.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    int
    compare(
        size_type           _pos,
        size_type           _count,
        const basic_string& _other
    ) const
    {
        return subview(_pos, _count).compare(view(_other));
    }

    /**
     * @brief Compares characters with some of a string.
     *
     * @param[in] _pos     the first character's place here.
     * @param[in] _count   the most characters here.
     * @param[in] _other   the string.
     * @param[in] _from    the first character's place in it.
     * @param[in] _length  the most characters of it.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     * @throws re_std::out_of_range if _pos or _from is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    int
    compare(
        size_type           _pos,
        size_type           _count,
        const basic_string& _other,
        size_type           _from,
        size_type           _length = npos
    ) const
    {
        return subview(_pos, _count).compare(
            _other.subview(_from, _length));
    }

    /**
     * @brief Compares the string with what converts to a view.
     *
     * @param[in] _text  what converts to a view.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, int>::type
    compare(
        const Type& _text
    ) const
    {
        return view(*this).compare(view(_text));
    }

    /**
     * @brief Compares characters with what converts to a view.
     *
     * @param[in] _pos    the first character's place here.
     * @param[in] _count  the most characters here.
     * @param[in] _text   what converts to a view.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, int>::type
    compare(
        size_type   _pos,
        size_type   _count,
        const Type& _text
    ) const
    {
        return subview(_pos, _count).compare(view(_text));
    }

    /**
     * @brief Compares characters with some of what converts to a view.
     *
     * @param[in] _pos     the first character's place here.
     * @param[in] _count   the most characters here.
     * @param[in] _text    what converts to a view.
     * @param[in] _from    the first character's place in it.
     * @param[in] _length  the most characters of it.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     * @throws re_std::out_of_range if _pos or _from is past the end.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    typename internal::string_if_view<
        Type, CharT, Traits, int>::type
    compare(
        size_type   _pos,
        size_type   _count,
        const Type& _text,
        size_type   _from,
        size_type   _length = npos
    ) const
    {
        return subview(_pos, _count).compare(
            view(_text).substr(_from, _length));
    }

    /**
     * @brief Compares the string with a null-terminated one.
     *
     * @param[in] _text  the string, null-terminated.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     */
    RE_STD_CONSTEXPR_CPP20
    int
    compare(
        const CharT* _text
    ) const
    {
        return view(*this).compare(view(_text));
    }

    /**
     * @brief Compares characters with a null-terminated string.
     *
     * @param[in] _pos    the first character's place here.
     * @param[in] _count  the most characters here.
     * @param[in] _text   the string, null-terminated.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    int
    compare(
        size_type    _pos,
        size_type    _count,
        const CharT* _text
    ) const
    {
        return subview(_pos, _count).compare(view(_text));
    }

    /**
     * @brief Compares characters with others.
     *
     * @param[in] _pos     the first character's place here.
     * @param[in] _count   the most characters here.
     * @param[in] _text    the others.
     * @param[in] _length  how many others.
     * @return negative, zero or positive, as the string's characters order
     *         before, are, or order after the others.
     * @throws re_std::out_of_range if _pos is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    int
    compare(
        size_type    _pos,
        size_type    _count,
        const CharT* _text,
        size_type    _length
    ) const
    {
        return subview(_pos, _count).compare(view(_text, _length));
    }

private:
    // own_room, own_capacity
    //   constants: how many characters a string holds itself, with the null and
    // without: 16 bytes of them, and at least one.
    static const std::size_t own_room =
        ((16 / sizeof(CharT)) < 2) ? 2 : (16 / sizeof(CharT));
    static const std::size_t own_capacity = own_room - 1;

    // body
    //   union: the characters of a short string, or how many a longer one has
    // room for. The head tells which: it points to the longer one's.
    union body
    {
        CharT     own[own_room];
        size_type capacity;
    };

    internal::container_head<Allocator, pointer> m_head;
    size_type                                    m_size;
    body                                         m_body;

    /**
     * @brief Tells whether the characters are in room the allocator gave.
     *
     * @return true if they are, false if the string holds them itself.
     */
    RE_STD_CONSTEXPR_CPP20
    bool
    m_is_away() const RE_STD_NOEXCEPT
    {
        if (!(m_head.away == pointer()))
        {
            return true;
        }

        #if ( defined(__GNUC__) || defined(__clang__) )
            // the size rules this out, and GCC, which cannot tell, would warn
            // of the characters that such a string does not have
            if (m_size > own_capacity)
            {
                __builtin_unreachable();
            }
        #endif

        return false;
    }

    /**
     * @brief Ends the string at a place: sets its size, and the null.
     *
     * @param[in] _size  the size.
     * @pre    _size <= capacity().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_end_at(
        size_type _size
    ) RE_STD_NOEXCEPT
    {
        m_size = _size;
        Traits::assign(data()[_size],
                       CharT());

        return;
    }

    /**
     * @brief Finds how many characters there are from a place on, up to a
     *        count.
     *
     * @param[in] _pos     the place.
     * @param[in] _count   the count.
     * @param[in] _member  the member that asks.
     * @return how many.
     * @throws re_std::out_of_range if the place is past the end.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_count_from(
        size_type   _pos,
        size_type   _count,
        const char* _member
    ) const
    {
        if (_pos > m_size)
        {
            internal::sv_throw_out_of_range(_member);
        }

        const size_type rest = m_size - _pos;

        return (_count < rest) ? _count : rest;
    }

    /**
     * @brief Finds the place of an iterator.
     *
     * @param[in] _at  the iterator.
     * @return the place.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_place(
        const_iterator _at
    ) const RE_STD_NOEXCEPT
    {
        return static_cast<size_type>(_at.base() - data());
    }

    /**
     * @brief Finds how much room to ask for: twice what there is, or what is
     *        needed where that is more.
     *
     * @param[in] _needed  the characters there must be room for.
     * @return the characters to ask room for, without the null.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_growth(
        size_type _needed
    ) const
    {
        const size_type most = max_size();
        const size_type now  = capacity();

        if (_needed > most)
        {
            internal::container_throw_length_error("re_std::basic_string");
        }

        if (now > (most / 2))
        {
            return most;
        }

        return (_needed > (now * 2)) ? _needed : (now * 2);
    }

    /**
     * @brief Makes a new string ready for its characters.
     *
     * @param[in] _size  how many it is to have.
     * @pre    The string is empty and has no room but its own.
     * @return where they go.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    CharT*
    m_start(
        size_type _size
    )
    {
        if (_size > own_capacity)
        {
            if (_size > max_size())
            {
                internal::container_throw_length_error("re_std::basic_string");
            }

            m_head.away     = memory::take(m_head.memory(),
                                           _size + 1);
            m_body.capacity = _size;
            internal::container_begin(
                internal::container_address(m_head.away),
                _size + 1);
        }

        m_end_at(_size);

        return data();
    }

    /**
     * @brief Gives back the room the allocator gave, if it did.
     *
     * @note    The string is no string until m_forget(), m_take_over() or
     *          m_move_to() follows.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_give_back() RE_STD_NOEXCEPT
    {
        if (m_is_away())
        {
            memory::give(m_head.memory(),
                         m_head.away,
                         m_body.capacity + 1);
        }

        return;
    }

    /**
     * @brief Makes the string empty, without giving anything back.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_forget() RE_STD_NOEXCEPT
    {
        m_head.away = pointer();
        m_size      = 0;
        m_body      = body();

        return;
    }

    /**
     * @brief Takes the characters of a string with an equal allocator, and
     *        leaves it empty.
     *
     * @param[in,out] _other  the string.
     * @pre    What this string had is given back.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_take_over(
        basic_string& _other
    ) RE_STD_NOEXCEPT
    {
        m_head.away = _other.m_head.away;
        m_size      = _other.m_size;
        m_body      = _other.m_body;
        _other.m_forget();

        return;
    }

    /**
     * @brief Goes to other room.
     *
     * @param[in] _room      the room, with the characters in it.
     * @param[in] _capacity  how many it has room for, without the null.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_move_to(
        pointer   _room,
        size_type _capacity
    ) RE_STD_NOEXCEPT
    {
        m_give_back();
        m_head.away     = _room;
        m_body.capacity = _capacity;

        return;
    }

    /**
     * @brief Makes room for characters in all, with those there are in it.
     *
     * @param[in] _count  how many.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_room_for(
        size_type _count
    )
    {
        if (_count <= capacity())
        {
            return;
        }

        const size_type capacity = m_growth(_count);
        const pointer   room     = memory::take(m_head.memory(),
                                                capacity + 1);
        CharT* const    to       = internal::container_address(room);

        internal::container_begin(to,
                                  capacity + 1);
        Traits::copy(to,
                     data(),
                     m_size + 1);
        m_move_to(room,
                  capacity);

        return;
    }

    /**
     * @brief Closes the gap that characters leave.
     *
     * @param[in] _pos    the first one's place.
     * @param[in] _count  how many go.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_close(
        size_type _pos,
        size_type _count
    ) RE_STD_NOEXCEPT
    {
        Traits::move(data() + _pos,
                     data() + _pos + _count,
                     m_size - _pos - _count);
        m_end_at(m_size - _count);

        return;
    }

    /**
     * @brief Opens a gap in place of characters, without a word on what is in
     *        it.
     *
     * @param[in] _pos     the first one's place.
     * @param[in] _count   how many go.
     * @param[in] _length  how long the gap is to be.
     * @return where the gap begins.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    CharT*
    m_open(
        size_type _pos,
        size_type _count,
        size_type _length
    )
    {
        const size_type tail = m_size - _pos - _count;

        if (_length > (max_size() - (m_size - _count)))
        {
            internal::container_throw_length_error("re_std::basic_string");
        }

        const size_type size = m_size - _count + _length;

        if (size <= capacity())
        {
            Traits::move(data() + _pos + _length,
                         data() + _pos + _count,
                         tail);
        }
        else
        {
            const size_type capacity = m_growth(size);
            const pointer   room     = memory::take(m_head.memory(),
                                                    capacity + 1);
            CharT* const    to       = internal::container_address(room);

            internal::container_begin(to,
                                      capacity + 1);
            Traits::copy(to,
                         data(),
                         _pos);
            Traits::copy(to + _pos + _length,
                         data() + _pos + _count,
                         tail);
            m_move_to(room,
                      capacity);
        }

        m_end_at(size);

        return data() + _pos;
    }

    /**
     * @brief Puts characters, which may be of this string, in place of others.
     *
     * @param[in] _pos     the first one's place.
     * @param[in] _count   how many go.
     * @param[in] _text    the characters that come.
     * @param[in] _length  how many come.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    m_splice(
        size_type    _pos,
        size_type    _count,
        const CharT* _text,
        size_type    _length
    )
    {
        if ( (_length == 0) ||
             (!internal::char_traits_holds(data(), m_size, _text)) )
        {
            Traits::copy(m_open(_pos, _count, _length),
                         _text,
                         _length);

            return *this;
        }

        if (_length <= _count)
        {
            // shorter: they go into the run that goes, and then the gap is
            // closed
            Traits::move(data() + _pos,
                         _text,
                         _length);
            m_close(_pos + _length,
                    _count - _length);

            return *this;
        }

        if (_length > (capacity() - (m_size - _count)))
        {
            // into new room: a copy is taken from the old, which is there till
            // the end
            basic_string text(m_head.memory());

            text.m_room_for(m_growth_by(_length, _count));
            text.append(data(),
                        _pos);
            text.append(_text,
                        _length);
            text.append(data() + _pos + _count,
                        m_size - _pos - _count);

            m_give_back();
            m_take_over(text);

            return *this;
        }

        // longer: those of them before the tail stay where they are when the
        // gap opens, and those in the tail go with it
        const size_type from  = static_cast<size_type>(_text - data());
        const size_type tail  = _pos + _count;
        const size_type ahead = (from >= tail) ? 0 : (tail - from);
        const size_type still = (ahead > _length) ? _length : ahead;

        // the null may be one of them, and the gap's end writes a new one
        CharT* const gap = m_open(_pos,
                                  _count,
                                  _length);

        Traits::move(gap,
                     data() + from,
                     still);
        Traits::move(gap + still,
                     data() + from + still + (_length - _count),
                     _length - still);

        return *this;
    }

    /**
     * @brief Finds how much room a string needs that grows by a splice.
     *
     * @param[in] _length  how many characters come.
     * @param[in] _count   how many go.
     * @return the characters to ask room for.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_growth_by(
        size_type _length,
        size_type _count
    ) const
    {
        if (_length > (max_size() - (m_size - _count)))
        {
            internal::container_throw_length_error("re_std::basic_string");
        }

        return m_growth(m_size - _count + _length);
    }

    /**
     * @brief Puts one character, again and again, in place of others.
     *
     * @param[in] _pos        the first one's place.
     * @param[in] _count      how many go.
     * @param[in] _length     how many come.
     * @param[in] _character  the character.
     * @return *this.
     * @throws re_std::length_error if the string would be longer than
     *         max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    basic_string&
    m_splice_fill(
        size_type _pos,
        size_type _count,
        size_type _length,
        CharT     _character
    )
    {
        Traits::assign(m_open(_pos, _count, _length),
                       _length,
                       _character);

        return *this;
    }
};

// out-of-class definition of npos, for the levels where a constant member is
// not inline
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_VAR typename basic_string<CharT, Traits, Allocator>::size_type
basic_string<CharT, Traits, Allocator>::npos;
#endif


//==============================================================================
// 2.  WHAT A STRING IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Iterator,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
basic_string(
    Iterator,
    Iterator,
    Allocator = Allocator()
)
    -> basic_string<typename iterator_traits<Iterator>::value_type,
                    char_traits<typename iterator_traits<Iterator>::value_type>,
                    Allocator>;

template<typename CharT,
         typename Traits,
         typename Allocator = allocator<CharT>,
         typename           = internal::container_if_allocator<Allocator> >
explicit
basic_string(
    basic_string_view<CharT, Traits>,
    const Allocator& = Allocator()
)
    -> basic_string<CharT, Traits, Allocator>;

template<typename CharT,
         typename Traits,
         typename Allocator = allocator<CharT>,
         typename           = internal::container_if_allocator<Allocator> >
basic_string(
    basic_string_view<CharT, Traits>,
    typename internal::container_memory<Allocator>::size_type,
    typename internal::container_memory<Allocator>::size_type,
    const Allocator& = Allocator()
)
    -> basic_string<CharT, Traits, Allocator>;

template<typename Range,
         typename Value     = range_value_t<Range>,
         typename Allocator = allocator<Value>,
         typename           = internal::container_if_allocator<Allocator> >
basic_string(
    from_range_t,
    Range&&,
    Allocator = Allocator()
)
    -> basic_string<Value, char_traits<Value>, Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_BASIC_STRING_HPP
