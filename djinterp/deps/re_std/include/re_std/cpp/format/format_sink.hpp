/*******************************************************************************
* re_std [format]                                                format_sink.hpp
*
* Where <format> writes:
*   a sink is some room and a function that empties it, so that the formatters,
* which write to one, are compiled once for each type of character and not once
* for each output iterator. format_string_sink makes a string;
* format_output_sink writes through an iterator, and counts what goes past the
* most it may write.
*
*   format_sink_iterator is the iterator that a formatter gets from its
* context's out().
*
* HOW TO USE
* ----------
*   A header of re_std's <format> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/format/format_sink.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SINK
    --------
2.  A SINK THAT MAKES A STRING
    --------------------------
3.  A SINK BEFORE AN ITERATOR
    -------------------------
*/

#ifndef RE_STD_FORMAT_SINK_HPP
#define RE_STD_FORMAT_SINK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../iterator/back_insert_iterator.hpp"  // back_insert_iterator
#include "../string/basic_string.hpp"            // basic_string
#include "../string_view/basic_string_view.hpp"  // basic_string_view
#include "../string_view/char_traits.hpp"        // char_traits
#include "../type_traits/conditional.hpp"        // conditional
#include "../type_traits/integral_constant.hpp"  // true_type, false_type
#include "../type_traits/is_same.hpp"            // is_same
#include "../type_traits/void_t.hpp"             // void_t
#include "../utility/declval.hpp"                // declval
#include "../utility/move.hpp"                   // move

// std
#include <cstddef>   // size_t, ptrdiff_t
#include <iterator>  // output_iterator_tag, back_insert_iterator


namespace re_std
{


//==============================================================================
// 1.  THE SINK
//==============================================================================

namespace internal
{

    // format_sink
    //   class: where characters are written: some room, and a function that
    // makes more when it is full.
    template<typename CharT>
    class format_sink
    {
    public:
        // room_maker
        //   type: the function: it does with the characters in the room what is
        // to be done, and empties it or gives another.
        typedef void (*room_maker)(format_sink&);

        // capacity
        //   constant: the characters of room that a sink here has of its own.
        static constexpr std::size_t capacity = 256;

        /**
         * @brief Makes a sink that writes into some room.
         *
         * @param[in] _room   the room.
         * @param[in] _count  how many characters it takes.
         * @param[in] _more   what makes more.
         */
        RE_STD_CONSTEXPR_CPP20
        format_sink(
            CharT*      _room,
            std::size_t _count,
            room_maker  _more
        ) noexcept
            : m_begin(_room),
              m_next(_room),
              m_end(_room + _count),
              m_more(_more)
        {}

        format_sink(const format_sink&) = delete;
        format_sink& operator=(const format_sink&) = delete;

        /**
         * @brief Writes a character.
         *
         * @param[in] _character  the character.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put(
            CharT _character
        )
        {
            if (m_next == m_end)
            {
                m_more(*this);
            }

            *m_next = _character;
            ++m_next;

            return;
        }

        /**
         * @brief Writes characters.
         *
         * @param[in] _text   the characters.
         * @param[in] _count  how many.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        write(
            const CharT* _text,
            std::size_t  _count
        )
        {
            while (_count != 0)
            {
                if (m_next == m_end)
                {
                    m_more(*this);
                }

                const std::size_t left =
                    static_cast<std::size_t>(m_end - m_next);
                const std::size_t part = (_count < left) ? _count : left;

                char_traits<CharT>::copy(m_next,
                                         _text,
                                         part);
                m_next += part;
                _text  += part;
                _count -= part;
            }

            return;
        }

        /**
         * @brief Writes characters of ASCII, such as digits, that stand in
         *        char.
         *
         * @param[in] _text   the characters.
         * @param[in] _count  how many.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        write_ascii(
            const char* _text,
            std::size_t _count
        )
        {
            for (std::size_t i = 0; i < _count; ++i)
            {
                put(static_cast<CharT>(_text[i]));
            }

            return;
        }

        /**
         * @brief Writes a few characters, such as those of a fill, again and
         *        again.
         *
         * @param[in] _text   the characters.
         * @param[in] _count  how many they are.
         * @param[in] _times  how often.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        repeat(
            const CharT* _text,
            std::size_t  _count,
            std::size_t  _times
        )
        {
            for (; _times != 0; --_times)
            {
                write(_text,
                      _count);
            }

            return;
        }

    protected:
        CharT*     m_begin;
        CharT*     m_next;
        CharT*     m_end;
        room_maker m_more;
    };

    // format_sink_iterator
    //   class: an output iterator that writes to a sink. It is what a context's
    // out() gives.
    template<typename CharT>
    class format_sink_iterator
    {
    public:
        // iterator_category, value_type, difference_type, pointer, reference
        //   type: those of an output iterator.
        typedef std::output_iterator_tag iterator_category;
        typedef void                     value_type;
        typedef std::ptrdiff_t           difference_type;
        typedef void                     pointer;
        typedef void                     reference;

        /**
         * @brief Makes one that writes nowhere yet.
         */
        constexpr
        format_sink_iterator() noexcept
            : m_sink(nullptr)
        {}

        /**
         * @brief Makes one that writes to a sink.
         *
         * @param[in] _sink  the sink.
         */
        constexpr explicit
        format_sink_iterator(
            format_sink<CharT>& _sink
        ) noexcept
            : m_sink(&_sink)
        {}

        /**
         * @brief Writes a character.
         *
         * @param[in] _character  the character.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        format_sink_iterator&
        operator=(
            CharT _character
        )
        {
            m_sink->put(_character);

            return *this;
        }

        /**
         * @brief Gives what a character is assigned to.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        format_sink_iterator&
        operator*() noexcept
        {
            return *this;
        }

        /**
         * @brief Does nothing: a sink goes on by itself.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        format_sink_iterator&
        operator++() noexcept
        {
            return *this;
        }

        /**
         * @brief Does nothing: a sink goes on by itself.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        format_sink_iterator
        operator++(
            int
        ) noexcept
        {
            return *this;
        }

        /**
         * @brief Gives the sink.
         *
         * @return it.
         */
        constexpr
        format_sink<CharT>&
        sink() const noexcept
        {
            return *m_sink;
        }

    private:
        format_sink<CharT>* m_sink;
    };

}  // internal


//==============================================================================
// 2.  A SINK THAT MAKES A STRING
//==============================================================================

namespace internal
{

    // format_string_sink
    //   class: a sink whose characters become a string.
    template<typename CharT>
    class format_string_sink
        : public format_sink<CharT>
    {
        typedef format_sink<CharT> base;

    public:
        /**
         * @brief Makes an empty one.
         */
        RE_STD_CONSTEXPR_CPP20
        format_string_sink()
            : base(m_room, base::capacity, &format_string_sink::m_spill),
              m_text()
        {}

        /**
         * @brief Gives the string.
         *
         * @return it; the sink is not written to any more.
         */
        RE_STD_CONSTEXPR_CPP20
        basic_string<CharT>
        take()
        {
            if (m_text.empty())
            {
                return basic_string<CharT>(m_room,
                                           m_size());
            }

            m_spill(*this);

            return re_std::move(m_text);
        }

        /**
         * @brief Gives what was written, where it stands.
         *
         * @return a view of it, good until the sink is written to again.
         */
        RE_STD_CONSTEXPR_CPP20
        basic_string_view<CharT>
        view()
        {
            if (!m_text.empty())
            {
                m_spill(*this);

                return basic_string_view<CharT>(m_text.data(),
                                                m_text.size());
            }

            return basic_string_view<CharT>(m_room,
                                            m_size());
        }

    private:
        CharT               m_room[base::capacity];
        basic_string<CharT> m_text;

        /**
         * @brief Counts the characters in the room.
         *
         * @return how many there are.
         */
        constexpr
        std::size_t
        m_size() const noexcept
        {
            return static_cast<std::size_t>(this->m_next - this->m_begin);
        }

        /**
         * @brief Puts the characters in the room into the string.
         *
         * @param[in,out] _sink  the sink.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        m_spill(
            base& _sink
        )
        {
            format_string_sink& self = static_cast<format_string_sink&>(_sink);

            self.m_text.append(self.m_room,
                               self.m_size());
            self.m_next = self.m_begin;

            return;
        }
    };

}  // internal


//==============================================================================
// 3.  A SINK BEFORE AN ITERATOR
//==============================================================================

namespace internal
{

    // format_writes_at_end
    //   trait: whether Out puts what it is given at the end of a container, as
    // std::back_insert_iterator and re_std's do: false.
    template<typename Out,
             typename CharT,
             typename = void>
    struct format_writes_at_end
        : false_type
    {
    };

    // format_writes_at_end<std::back_insert_iterator<Container>, ...>
    //   trait: whether the container is of CharT, and takes many at once.
    template<typename Container,
             typename CharT>
    struct format_writes_at_end
    <
        std::back_insert_iterator<Container>,
        CharT,
        void_t<decltype(re_std::declval<Container&>().insert(
            re_std::declval<Container&>().end(),
            re_std::declval<const CharT*>(),
            re_std::declval<const CharT*>()))>
    >
        : is_same<typename Container::value_type, CharT>
    {
    };

    // format_writes_at_end<back_insert_iterator<Container>, ...>
    //   trait: the same, for re_std's.
    template<typename Container,
             typename CharT>
    struct format_writes_at_end<back_insert_iterator<Container>, CharT, void>
        : format_writes_at_end<std::back_insert_iterator<Container>, CharT>
    {
    };

    // format_container_of
    //   class: reaches the container of a back_insert_iterator, which keeps a
    // pointer to it that a derived class may see ([back.insert.iterator]).
    template<typename Inserter>
    struct format_container_of
        : Inserter
    {
        /**
         * @brief Gives the container.
         *
         * @param[in] _out  the iterator.
         * @return it.
         */
        static RE_STD_CONSTEXPR_CPP20
        typename Inserter::container_type&
        of(
            Inserter& _out
        )
        {
            return *(_out.*(&format_container_of::container));
        }
    };

    /**
     * @brief Writes characters out through an iterator, one after another.
     *
     * @param[in] _out    the iterator.
     * @param[in] _text   the characters.
     * @param[in] _count  how many.
     * @return the iterator behind them.
     */
    template<typename Out,
             typename CharT>
    RE_STD_CONSTEXPR_CPP20
    Out
    format_copy_out(
        Out          _out,
        const CharT* _text,
        std::size_t  _count,
        false_type
    )
    {
        for (std::size_t i = 0; i < _count; ++i)
        {
            *_out = _text[i];
            ++_out;
        }

        return _out;
    }

    /**
     * @brief Writes characters out at the end of a container, all at once.
     *
     * @param[in] _out    its back_insert_iterator.
     * @param[in] _text   the characters.
     * @param[in] _count  how many.
     * @return the iterator.
     */
    template<typename Out,
             typename CharT>
    RE_STD_CONSTEXPR_CPP20
    Out
    format_copy_out(
        Out          _out,
        const CharT* _text,
        std::size_t  _count,
        true_type
    )
    {
        typename Out::container_type& container =
            internal::format_container_of<Out>::of(_out);

        container.insert(container.end(),
                         _text,
                         _text + _count);

        return _out;
    }

    /**
     * @brief Writes characters out through a pointer.
     *
     * @param[in] _out    the pointer.
     * @param[in] _text   the characters.
     * @param[in] _count  how many.
     * @return the pointer behind them.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    CharT*
    format_copy_out(
        CharT*       _out,
        const CharT* _text,
        std::size_t  _count,
        false_type
    )
    {
        char_traits<CharT>::copy(_out,
                                 _text,
                                 _count);

        return _out + _count;
    }

    // format_output_sink
    //   class: a sink whose characters go out through an iterator, as many of
    // them as it is to take; the others are counted alone.
    template<typename Out,
             typename CharT>
    class format_output_sink
        : public format_sink<CharT>
    {
        typedef format_sink<CharT> base;

    public:
        /**
         * @brief Makes one before an iterator.
         *
         * @param[in] _out   the iterator.
         * @param[in] _most  the most characters to write through it.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        format_output_sink(
            Out         _out,
            std::size_t _most = static_cast<std::size_t>(-1)
        )
            : base(m_room, base::capacity, &format_output_sink::m_spill),
              m_out(re_std::move(_out)),
              m_left(_most),
              m_count(0)
        {}

        /**
         * @brief Writes out what is left in the room.
         *
         * @return the iterator, behind what was written.
         */
        RE_STD_CONSTEXPR_CPP20
        Out
        finish()
        {
            m_spill(*this);

            return re_std::move(m_out);
        }

        /**
         * @brief Counts the characters written to the sink, and not only
         *        through the iterator.
         *
         * @return how many, once finish() was called.
         */
        constexpr
        std::size_t
        count() const noexcept
        {
            return m_count;
        }

    private:
        CharT       m_room[base::capacity];
        Out         m_out;
        std::size_t m_left;
        std::size_t m_count;

        /**
         * @brief Writes out what is in the room.
         *
         * @param[in,out] _sink  the sink.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        m_spill(
            base& _sink
        )
        {
            format_output_sink& self = static_cast<format_output_sink&>(_sink);
            const std::size_t   size = static_cast<std::size_t>(self.m_next -
                                                                self.m_begin);
            const std::size_t   part = (size < self.m_left)
                                           ? size
                                           : self.m_left;

            self.m_next   = self.m_begin;
            self.m_count += size;
            self.m_left  -= part;

            if (part == 0)
            {
                return;
            }

            self.m_out = internal::format_copy_out(
                re_std::move(self.m_out),
                static_cast<const CharT*>(self.m_room),
                part,
                typename conditional<format_writes_at_end<Out, CharT>::value,
                                     true_type,
                                     false_type>::type());

            return;
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_SINK_HPP
