/*******************************************************************************
* djinterp [container]                               buffer_types_tests_text.cpp
*
*   The text buffer. A model test runs the same random calls on a buffer and on
* a std::string, under each growth policy and each cursor policy, and compares
* them after every call; the rest cover the terminator, a buffer's own text
* appended to it, and a buffer that cannot grow.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/buffer/buffer_types_tests_text.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <cstring>  // std::memcpy, std::strlen
#include <random>   // std::mt19937
#include <sstream>  // std::ostringstream
#include <string>   // std::string
#include <utility>  // std::move
// djinterp
#include "buffer_types_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    namespace dc = ::djinterp::container;

    // matches
    //   function: true when a buffer holds a string's text, by every way to
    // read it, with its terminator after it.
    template<typename Buffer>
    bool
    matches(
        const Buffer&      _buffer,
        const std::string& _text
    )
    {
        std::ostringstream out;

        out << _buffer;

        return ( (_buffer.size() == _text.size())                &&
                 (_buffer.empty() == _text.empty())              &&
                 (_buffer.to_text() == _text)                    &&
                 (_buffer.view() == _text)                       &&
                 (std::strlen(_buffer.c_str()) == _text.size())  &&
                 (std::string(_buffer.begin(),
                              _buffer.end()) == _text)           &&
                 (std::string(_buffer.rbegin(),
                              _buffer.rend()) ==
                  std::string(_text.rbegin(),
                              _text.rend()))                     &&
                 (out.str() == _text)                            &&
                 (_buffer.capacity() >= _buffer.size()) );
    }

    // step
    //   function: one random call on both.
    template<typename Buffer>
    bool
    step(
        std::mt19937& _random,
        Buffer&       _buffer,
        std::string&  _text
    )
    {
        const std::size_t length = _random() % 90u;
        const std::string more(length,
                               static_cast<char>('a' + (_random() % 26u)));

        switch (_random() % 13u)
        {
            case 0:
            {
                _text += more;

                return (_buffer.append(more) == length);
            }
            case 1:
            {
                _text += more;

                return (_buffer.append(more.c_str()) == length);
            }
            case 2:
            {
                _text += more;
                _text += '\n';

                return (_buffer.append_line(more) == (length + 1u));
            }
            case 3:
            {
                _text.append(length,
                             '-');

                return (_buffer.append('-',
                                       length) == length);
            }
            case 4:
            {
                _text += 'c';
                _buffer.push_back('c');

                return true;
            }
            case 5:
            {
                _text += std::to_string(length) + ":" + more;

                return (_buffer.appendf("%u:%s",
                                        static_cast<unsigned>(length),
                                        more.c_str()) > 0u);
            }
            case 6:
            {
                // its own text, or a part of it
                const std::size_t from = _text.empty() ?
                                         0u : (_random() % _text.size());

                _text += _text.substr(from);
                _buffer.append(_buffer.data() + from,
                               _buffer.size() - from);

                return true;
            }
            case 7:
            {
                Buffer other(_buffer);

                other.append("x");
                _text += "x";
                _buffer = other;

                return true;
            }
            case 8:
            {
                Buffer other(std::move(_buffer));

                if (!_buffer.empty())
                {
                    return false;
                }

                _buffer = std::move(other);

                return true;
            }
            case 9:
            {
                Buffer other(more);

                other.swap(_buffer);
                other.append(_buffer.view());
                other.swap(_buffer);
                _text += more;

                return true;
            }
            case 10:
            {
                // the base's own write
                _text += more;

                return (_buffer.write(more.data(),
                                      more.size()) == length);
            }
            case 11:
            {
                if ((_random() % 8u) == 0u)
                {
                    _text.clear();
                    _buffer.clear();
                }

                return true;
            }
            default:
            {
                if constexpr (Buffer::has_read_cursor)
                {
                    std::string      read(length + 1u,
                                          '\0');
                    const std::size_t got = _buffer.read(&read[0],
                                                         length);

                    read.resize(got);

                    const bool same = (read == _text.substr(0u,
                                                            got));

                    _text.erase(0u,
                                got);

                    if ((_random() % 2u) == 0u)
                    {
                        _buffer.compact();
                    }

                    return same;
                }

                return _buffer.reserve(_buffer.size() + length);
            }
        }
    }

    // model
    //   function: a thousand random calls under one pair of policies, begun
    // again when the text is long.
    template<typename Growth,
             typename Cursor>
    bool
    model(
        unsigned _seed
    )
    {
        std::mt19937                     random(_seed);
        dc::DTextBuffer<Growth, Cursor>  buffer;
        std::string                      text;

        for (int i = 0; i < 1000; ++i)
        {
            if ( (!step(random,
                        buffer,
                        text)) ||
                 (!matches(buffer,
                           text)) )
            {
                return false;
            }

            if (text.size() > 20000u)
            {
                text.clear();
                buffer.reset();
            }
        }

        return true;
    }

    // models
    //   function: one growth policy with both cursor policies.
    template<typename Growth>
    bool
    models(
        unsigned _seed
    )
    {
        return ( (model<Growth, DWriteOnlyCursorPolicy>(_seed)) &&
                 (model<Growth, DDualCursorPolicy>(_seed + 1u)) );
    }
}

/*
tests_text_buffer_model
  Tests the following:
  - after each of a thousand random calls a buffer and a std::string that had
    the same calls hold the same text, by every way to read the buffer, with
    linear, exponential and page growth and both cursor policies
*/
bool
tests_text_buffer_model()
{
    return ( (models<DLinearGrowthPolicy<7u>>(11u))   &&
             (models<DLinearGrowthPolicy<>>(21u))     &&
             (models<DExponentialGrowthPolicy>(31u))  &&
             (models<DPageGrowthPolicy<64u>>(41u)) );
}

/*
tests_text_buffer_terminator
  Tests the following:
  - write, write_byte, write_fill, commit, reset and compact, which are the
    base's, leave a terminator after the text
*/
bool
tests_text_buffer_terminator()
{
    dc::DTextBuffer<DDefaultGrowthPolicy, DDualCursorPolicy> buffer;

    buffer.write("abcdef",
                 6u);
    buffer.write_byte('g');
    buffer.write_fill('h',
                      3u);

    if (std::string(buffer.c_str()) != "abcdefghhh")
    {
        return false;
    }

    std::memcpy(buffer.write_head(),
                "ij!",
                3u);
    buffer.commit(2u);

    if (std::string(buffer.c_str()) != "abcdefghhhij")
    {
        return false;
    }

    buffer.advance(8u);
    buffer.compact();

    if (std::string(buffer.c_str()) != "hhij")
    {
        return false;
    }

    buffer.reset();

    return (std::string(buffer.c_str()) == "");
}

/*
tests_text_buffer_own_text
  Tests the following:
  - a buffer's own text, appended to it while it has no room and so moves, is
    what is appended
*/
bool
tests_text_buffer_own_text()
{
    dc::DTextBuffer<> buffer(std::string(60u,
                                         'a') + "bcd");
    std::string       text = buffer.to_text();

    for (int i = 0; i < 8; ++i)
    {
        buffer.append(buffer.view());
        text += text;

        if (buffer.to_text() != text)
        {
            return false;
        }

        buffer.append(buffer.c_str() + 60,
                      3u);
        text += "bcd";

        if (buffer.to_text() != text)
        {
            return false;
        }
    }

    return true;
}

/*
tests_text_buffer_fixed
  Tests the following:
  - a buffer that cannot grow takes what fits, and says how much
  - made from a string it holds the string
  - its copy has its capacity, whether it held text or none
*/
bool
tests_text_buffer_fixed()
{
    using fixed_type = dc::DTextBuffer<DFixedGrowthPolicy>;

    fixed_type buffer(5u);

    if ( (buffer.append("abc") != 3u)   ||
         (buffer.append("defg") != 2u)  ||
         (buffer.append("h") != 0u)     ||
         (buffer.appendf("%d",
                         1) != 0u)      ||
         (buffer.reserve(6u))           ||
         (!buffer.full())               ||
         (std::string(buffer.c_str()) != "abcde") )
    {
        return false;
    }

    const fixed_type from_text(std::string("a longer text than none"));
    fixed_type       copy(buffer);
    const fixed_type empty(7u);
    fixed_type       empty_copy(empty);

    if ( (from_text.to_text() != "a longer text than none")  ||
         (copy.to_text() != "abcde")                         ||
         (copy.capacity() != 5u)                             ||
         (empty_copy.capacity() != 7u)                       ||
         (empty_copy.append("1234567") != 7u) )
    {
        return false;
    }

    copy = from_text;

    return (copy.to_text() == from_text.to_text());
}

/*
tests_text_buffer_format
  Tests the following:
  - appendf writes what snprintf does, for a text of each length up to past the
    first capacity, and returns its length
  - a null format and an empty text append nothing
*/
bool
tests_text_buffer_format()
{
    const char* const nothing = nullptr;

    for (std::size_t length = 0u; length < 200u; ++length)
    {
        dc::DTextBuffer<> buffer;
        const std::string text(length,
                               'z');

        if ( (buffer.appendf("%s",
                             text.c_str()) != length) ||
             (!matches(buffer,
                       text)) )
        {
            return false;
        }
    }

    dc::DTextBuffer<> buffer;

    return ( (buffer.append(nothing) == 0u)       &&
             (buffer.append_line(nothing) == 1u)  &&
             (buffer.to_text() == "\n") );
}

NS_END  // testing
NS_END  // djinterp
