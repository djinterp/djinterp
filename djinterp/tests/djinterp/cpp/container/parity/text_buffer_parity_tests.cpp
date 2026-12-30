/*******************************************************************************
* djinterp [container]                              text_buffer_parity_tests.cpp
*
*   C's text buffer against C++'s, and both against std::string. A random script
* of edits is run on the three, and after every one of them the texts, and what
* each says of its text, are compared: its characters, its parts, what is found
* in it and where, and how it compares with another. What C has and C++ doesn't,
* which is most of the edits in the middle, is held to std::string alone, and
* C++'s buffer is given the outcome.
*   Every script is run twice: on text, and on text with zeros among its bytes,
* which both buffers count like any other.
*   In DTest's C face, built at C++17 and C++23.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/container/parity/text_buffer_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <algorithm>    // std::reverse
#include <cstddef>      // std::size_t
#include <cstdio>       // std::printf
#include <cstdlib>      // std::free
#include <cstring>      // std::strlen
#include <functional>   // std::hash
#include <random>       // std::mt19937
#include <string>       // std::string
#include <string_view>  // std::string_view
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/container/buffer/text_buffer.h"  // dj_text_buffer
#include "../../../../../inc/djinterp/cpp/container/buffer/text_buffer.hpp"  // DTextBuffer
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING

namespace
{
    using cpp_buffer = container::DTextBuffer<>;

    constexpr std::size_t NONE = std::string::npos;

    // OK, NO, RANGE
    //   constant: the statuses most calls end with.
    constexpr int OK    = D_CONTAINER_STATUS_OK;
    constexpr int NO    = D_CONTAINER_STATUS_NO;
    constexpr int RANGE = D_CONTAINER_STATUS_INDEX_RANGE;

    // sign
    //   function: which way a comparison went.
    int
    sign(
        int _comparison
    )
    {
        return (_comparison > 0) - (_comparison < 0);
    }

    // place
    //   function: the position an index names in a text so long: from its end
    // where the index is negative, and npos where there is none.
    std::size_t
    place(
        dj_index    _index,
        std::size_t _size
    )
    {
        const dj_index at = (_index < 0)
                            ? (_index + static_cast<dj_index>(_size))
                            : _index;

        return ( (at < 0) ||
                 (at > static_cast<dj_index>(_size)) )
               ? NONE
               : static_cast<std::size_t>(at);
    }

    // is_space
    //   function: the characters isspace calls so in the "C" locale.
    bool
    is_space(
        char _letter
    )
    {
        return ( (_letter == ' ') ||
                 ( (_letter >= '\t') &&
                   (_letter <= '\r') ) );
    }

    // DText
    //   struct: a source of small texts, of few letters, so that they are found
    // in each other often.
    struct DText
    {
        std::mt19937 random;
        bool         zeros;

        // below
        //   method: a random number from 0 up to, not including, the count.
        std::size_t below(
            std::size_t _count
        )
        {
            return static_cast<std::size_t>(random() % _count);
        }

        // letter
        //   method: a random letter of a small alphabet, white space and a byte
        // past ASCII in it, and a NUL now and then where they are asked for.
        char letter()
        {
            static const char LETTERS[] = "aabbcAB \t\n\xe9";

            if ( (zeros) &&
                 (below(5u) == 0u) )
            {
                return '\0';
            }

            return LETTERS[below(sizeof(LETTERS) - 1u)];
        }

        // bytes
        //   what a call that is given a length may be given
        std::string bytes(
            std::size_t _most
        )
        {
            std::string out;

            for (std::size_t left = below(_most + 1u); left > 0u; --left)
            {
                out += letter();
            }

            return out;
        }

        // word
        //   what a call that reads to a zero may be given
        std::string word(
            std::size_t _most
        )
        {
            const bool with = zeros;

            zeros = false;

            const std::string out = bytes(_most);

            zeros = with;

            return out;
        }

        // index
        //   an index into a text so long, now and then outside it
        dj_index index(
            std::size_t _size
        )
        {
            return static_cast<dj_index>(below((2u * _size) + 5u)) -
                   static_cast<dj_index>(_size) - 2;
        }
    };

    // occurrences
    //   function: how often a word is in a text, none of them sharing a letter.
    std::size_t
    occurrences(
        const std::string& _text,
        const std::string& _word
    )
    {
        std::size_t count = 0;

        if (_word.empty())
        {
            return 0;
        }

        for (std::size_t at = _text.find(_word);
             at != NONE;
             at = _text.find(_word,
                             at + _word.size()))
        {
            ++count;
        }

        return count;
    }

    // found
    //   function: whether a search of C's ended as std::string's did. Where it
    // ended is read after the search, which is an argument too.
    bool
    found(
        dj_container_status_t _status,
        const std::size_t&    _where,
        std::size_t           _expected
    )
    {
        return (_expected == NONE)
               ? ( (d_container_code(_status) == NO) &&
                   (_where == 0u) )
               : ( (d_container_code(_status) == OK) &&
                   (_where == _expected) );
    }

    // same_text
    //   function: whether C's buffer holds a text, with a zero after it.
    bool
    same_text(
        const struct dj_text_buffer* _c,
        const std::string&           _text
    )
    {
        return ( (d_text_buffer_length(_c) == _text.size())  &&
                 ( (_text.empty()) ||
                   (_text == std::string(_c->data,
                                         _c->count)) )       &&
                 ( (!_c->data) ||
                   (_c->data[_c->count] == '\0') )           &&
                 (d_container_code(d_text_buffer_is_empty(
                                       _c)) == (_text.empty() ? OK : NO)) );
    }

    // same_answers
    //   function: whether both buffers say of their text what std::string does.
    // The name of what they differ on, or nothing.
    const char*
    same_answers(
        const struct dj_text_buffer* _c,
        const cpp_buffer&            _cpp,
        const std::string&           _text,
        DText&                       _random
    )
    {
        const std::string word   = _random.word(2u);
        const std::string other  = ((_random.below(4u) == 0u)
                                        ? _text
                                        : _random.bytes(4u));
        const char        letter = _random.letter();
        const dj_index    from   = _random.index(_text.size());
        const dj_index    to     = _random.index(_text.size());
        const std::size_t start  = place(from,
                                         _text.size());
        const std::size_t end    = place(to,
                                         _text.size());
        std::size_t       where  = 0;
        int               status = OK;

        // 1.  the characters
        if (d_text_buffer_get_char(_c,
                                   from) !=
            (( (start == NONE) ||
               (start == _text.size()) ) ? '\0'
                                         : _text[start]))
        {
            return "get_char";
        }

        // 2.  parts of it
        char* part = D_NULLPTR;

        status = d_container_code(d_text_buffer_get_range_string(_c,
                                                                 from,
                                                                 to,
                                                                 &part));

        const bool a_range = ( (start != NONE)  &&
                               (end != NONE)    &&
                               (start <= end) );
        const bool part_ok = (a_range)
            ? ( (status == OK) &&
                (std::string(part,
                             end - start) ==
                 _text.substr(start,
                              end - start)) )
            : ( (status == RANGE) &&
                (!part) );

        std::free(part);

        if (!part_ok)
        {
            return "get_range_string";
        }

        if ( (a_range) &&
             (_cpp.substr(start,
                          end - start) !=
              _text.substr(start,
                           end - start)) )
        {
            return "C++'s substr";
        }

        char              copied[8];  // filled before it is read
        const std::size_t room  = 1u + _random.below(sizeof(copied));
        const std::size_t most  = _random.below(10u);
        const std::size_t count = std::min(std::min(most,
                                                    room - 1u),
                                           _text.size());

        if ( (d_text_buffer_copy_to_buffer_n(_c,
                                             copied,
                                             room,
                                             most) !=
              count) ||
             (std::string(copied,
                          count + 1u) !=
              (_text.substr(0u,
                            count) + '\0')) )
        {
            return "copy_to_buffer_n";
        }

        status = d_container_code(d_text_buffer_copy_to_buffer(_c,
                                                               copied,
                                                               room));

        if ( (status != ((_text.size() < room) ? OK : RANGE)) ||
             ( (status == OK) &&
               (std::string(copied,
                            _text.size()) != _text) ) )
        {
            return "copy_to_buffer";
        }

        // 3.  what is in it, and where
        if (!found(d_text_buffer_find_char(_c,
                                           letter,
                                           &where),
                   where,
                   _text.find(letter)))
        {
            return "find_char";
        }

        if (!found(d_text_buffer_find_last_char(_c,
                                                letter,
                                                &where),
                   where,
                   _text.rfind(letter)))
        {
            return "find_last_char";
        }

        if (!found(d_text_buffer_find_char_from(_c,
                                                letter,
                                                from,
                                                &where),
                   where,
                   (start == NONE) ? NONE : _text.find(letter,
                                                       start)))
        {
            return "find_char_from";
        }

        // the word is empty now and then: it is in every text, at its start,
        // at its end and wherever a search of it starts
        if (!found(d_text_buffer_find_string(_c,
                                             word.c_str(),
                                             &where),
                   where,
                   _text.find(word)))
        {
            return "find_string";
        }

        if (!found(d_text_buffer_find_last_string(_c,
                                                  word.c_str(),
                                                  &where),
                   where,
                   _text.rfind(word)))
        {
            return "find_last_string";
        }

        if (d_container_code(d_text_buffer_contains_string(_c,
                                                           word.c_str())) !=
            ((_text.find(word) != NONE) ? OK : NO))
        {
            return "contains_string";
        }

        if (!found(d_text_buffer_find_string_from(_c,
                                                  word.c_str(),
                                                  from,
                                                  &where),
                   where,
                   (start == NONE) ? NONE : _text.find(word,
                                                       start)))
        {
            return "find_string_from";
        }

        if ( (d_container_code(d_text_buffer_contains_char(_c,
                                                           letter)) !=
              ((_text.find(letter) != NONE) ? OK : NO))  ||
             (d_text_buffer_count_char(_c,
                                       letter) !=
              occurrences(_text,
                          std::string(1u,
                                      letter)))          ||
             (d_text_buffer_count_string(_c,
                                         word.c_str()) !=
              occurrences(_text,
                          word)) )
        {
            return "contains_char or a count";
        }

        const bool starts = (_text.compare(0u,
                                           word.size(),
                                           word) == 0);
        const bool ends   = ( (_text.size() >= word.size()) &&
                              (_text.compare(_text.size() - word.size(),
                                             word.size(),
                                             word) == 0) );

        if ( (d_container_code(d_text_buffer_starts_with(_c,
                                                         word.c_str())) !=
              (starts ? OK : NO)) ||
             (d_container_code(d_text_buffer_ends_with(_c,
                                                       word.c_str())) !=
              (ends ? OK : NO)) )
        {
            return "starts_with or ends_with";
        }

        // 4.  how it compares
        struct dj_text_buffer* c_other = D_NULLPTR;

        d_text_buffer_new_from_buffer(other.data(),
                                      other.size(),
                                      &c_other);

        const cpp_buffer  cpp_other(other.data(),
                                    other.size());
        const std::size_t first   = _random.below(5u);
        const int         order   = sign(_text.compare(other));
        const int         partial = sign(_text.compare(0u,
                                                       first,
                                                       other.substr(0u,
                                                                    first)));
        const char*       what    = D_NULLPTR;

        if ( (sign(d_text_buffer_compare(_c,
                                         c_other)) != order) ||
             (sign(d_text_buffer_compare(c_other,
                                         _c)) != -order) )
        {
            what = "compare";
        }
        else if (sign(d_text_buffer_compare_n(_c,
                                              c_other,
                                              first)) != partial)
        {
            what = "compare_n";
        }
        else if (d_container_code(
                     d_text_buffer_equals(_c,
                                          c_other)) != ((order == 0) ? OK : NO))
        {
            what = "equals";
        }
        else if ( (sign(d_text_buffer_compare_string(_c,
                                                     word.c_str())) !=
                   sign(_text.compare(word))) ||
                  (d_container_code(
                       d_text_buffer_equals_string(_c,
                                                   word.c_str())) !=
                   ((_text == word) ? OK : NO)) )
        {
            what = "compare_string or equals_string";
        }
        else if ( (order == 0) &&
                  (d_text_buffer_hash(_c) != d_text_buffer_hash(c_other)) )
        {
            what = "hash";
        }
        else if ( (sign(_cpp.compare(other)) != order)   ||
                  ((_cpp == cpp_other) != (order == 0))  ||
                  ((_cpp < cpp_other) != (order < 0))    ||
                  ((_cpp >= cpp_other) != (order >= 0))  ||
                  ( (order == 0) &&
                    (std::hash<cpp_buffer>()(_cpp) !=
                     std::hash<cpp_buffer>()(cpp_other)) ) )
        {
            what = "C++'s comparisons";
        }

        d_text_buffer_free(c_other);

        return what;
    }

    // edit
    //   struct: one edit's outcome: its name, C's status and the one expected.
    struct edit
    {
        const char* name;
        int         status;
        int         expected;
    };

    // edit_both
    //   function: an edit both buffers have, made to the three.
    edit
    edit_both(
        struct dj_text_buffer* _c,
        cpp_buffer&            _cpp,
        std::string&           _text,
        DText&                 _random
    )
    {
        const std::string bytes  = _random.bytes(6u);
        const std::string word   = _random.word(6u);
        const char        letter = _random.letter();
        const std::size_t count  = _random.below(5u);

        switch (_random.below(6u))
        {
            case 0:
                _text += bytes;
                _cpp.append(bytes.data(),
                            bytes.size());

                return { "append_buffer",
                         d_container_code(
                             d_text_buffer_append_buffer(_c,
                                                         bytes.data(),
                                                         bytes.size())), OK };
            case 1:
                _text += word;
                _cpp.append(word.c_str());

                return { "append_string",
                         d_container_code(
                             d_text_buffer_append_string(_c,
                                                         word.c_str())), OK };
            case 2:
                _text += letter;
                _cpp.push_back(letter);

                return { "append_char",
                         d_container_code(
                             d_text_buffer_append_char(_c,
                                                       letter)), OK };
            case 3:
                _text.append(count,
                             letter);
                _cpp.append(letter,
                            count);

                return { "append_chars",
                         d_container_code(
                             d_text_buffer_append_chars(_c,
                                                        letter,
                                                        count)), OK };
            case 4:
                _text += "<" + word + ":" + std::to_string(count) + ">";
                _cpp.appendf("<%s:%d>",
                             word.c_str(),
                             static_cast<int>(count));

                return { "append_formatted",
                         d_container_code(d_text_buffer_append_formatted(
                                              _c,
                                              "<%s:%d>",
                                              word.c_str(),
                                              static_cast<int>(count))), OK };
            default:
                // the text after itself, while it is short
                if (_text.size() < 40u)
                {
                    const std::string twice = _text + _text;

                    _text = twice;
                    _cpp.append(_cpp.view());

                    return { "append_buffer_obj, of itself",
                             d_container_code(
                                 d_text_buffer_append_buffer_obj(_c,
                                                                 _c)), OK };
                }

                _text.clear();
                _cpp.clear();
                d_text_buffer_clear(_c);

                return { "clear", OK, OK };
        }
    }

    // edit_c
    //   function: an edit only C has, made to its buffer and the string.
    edit
    edit_c(
        struct dj_text_buffer** _c,
        std::string&            _text,
        DText&                  _random
    )
    {
        struct dj_text_buffer* const c      = *_c;
        const std::string            bytes  = _random.bytes(5u);
        const std::string            word   = _random.word(3u);
        const std::string            old    = _random.word(2u);
        const char                   letter = _random.letter();
        const dj_index               from   = _random.index(_text.size());
        const dj_index               to     = _random.index(_text.size());
        const std::size_t            start  = place(from,
                                                    _text.size());
        const std::size_t            end    = place(to,
                                                    _text.size());
        const std::size_t            size   = _text.size();
        const bool                   within = ( (start != NONE) &&
                                                (start < size) );
        const bool                   range  = ( (start != NONE)  &&
                                                (end != NONE)    &&
                                                (start <= end) );
        const std::size_t            amount = _random.below(6u);
        const int                    taken  = (amount == 0u)
            ? OK
            : ((size == 0u) ? D_CONTAINER_STATUS_EMPTY
                            : ((amount > size) ? D_CONTAINER_STATUS_TRUNCATED
                                               : OK));

        // trim
        //   the text without the characters asked at its two ends
        const auto trim = [&_text](bool _front, bool _back, auto _drops)
        {
            while ( (_back)           &&
                    (!_text.empty())  &&
                    (_drops(_text.back())) )
            {
                _text.pop_back();
            }

            while ( (_front)          &&
                    (!_text.empty())  &&
                    (_drops(_text.front())) )
            {
                _text.erase(0u,
                            1u);
            }
        };

        // now and then what is put in is part of the text itself
        const std::size_t part  = _random.below(size + 1u);
        const bool        own   = ( (part < size)  &&
                                    (size < 40u)   &&
                                    (_random.below(3u) == 0u) );
        const std::string added = (own) ? _text.substr(part) : bytes;
        const char* const source = (own) ? (c->data + part) : bytes.data();

        switch (_random.below(25u))
        {
            case 0:
                _text.insert(0u,
                             added);

                return { "prepend_buffer",
                         d_container_code(
                             d_text_buffer_prepend_buffer(c,
                                                          source,
                                                          added.size())), OK };
            case 1:
                _text.insert(0u,
                             word);

                return { "prepend_string",
                         d_container_code(
                             d_text_buffer_prepend_string(c,
                                                          word.c_str())), OK };
            case 2:
                _text.insert(0u,
                             1u,
                             letter);

                return { "prepend_char",
                         d_container_code(
                             d_text_buffer_prepend_char(c,
                                                        letter)), OK };
            case 3:
                if (start != NONE)
                {
                    _text.insert(start,
                                 added);
                }

                // nothing put nowhere is no error
                return { "insert_buffer",
                         d_container_code(
                             d_text_buffer_insert_buffer(c,
                                                         from,
                                                         source,
                                                         added.size())),
                         ( (start != NONE) ||
                           (added.empty()) ) ? OK : RANGE };
            case 4:
                if (start != NONE)
                {
                    _text.insert(start,
                                 1u,
                                 letter);
                }

                return { "insert_char",
                         d_container_code(d_text_buffer_insert_char(c,
                                                                    from,
                                                                    letter)),
                         (start != NONE) ? OK : RANGE };
            case 5:
                if (within)
                {
                    _text.erase(start,
                                1u);
                }

                return { "remove_char", d_container_code(
                                            d_text_buffer_remove_char(c,
                                                                      from)),
                         within ? OK : RANGE };
            case 6:
                if (range)
                {
                    _text.erase(start,
                                end - start);
                }

                return { "remove_range",
                         d_container_code(d_text_buffer_remove_range(c,
                                                                     from,
                                                                     to)),
                         range ? OK : RANGE };
            case 7:
                if (range)
                {
                    _text.replace(start,
                                  end - start,
                                  word);
                }

                return { "replace_range",
                         d_container_code(
                             d_text_buffer_replace_range(c,
                                                         from,
                                                         to,
                                                         word.c_str())),
                         range ? OK : RANGE };
            case 8:
                for (char& at : _text)
                {
                    at = (at == letter) ? 'z' : at;
                }

                return { "replace_char",
                         d_container_code(
                             d_text_buffer_replace_char(c,
                                                        letter,
                                                        'z')), OK };
            case 9: case 10:
                if (!old.empty())
                {
                    for (std::size_t at = _text.find(old);
                         at != NONE;
                         at = _text.find(old,
                                         at + word.size()))
                    {
                        _text.replace(at,
                                      old.size(),
                                      word);
                    }
                }

                return { "replace_string",
                         d_container_code(
                             d_text_buffer_replace_string(c,
                                                          old.c_str(),
                                                          word.c_str())), OK };
            case 11:
                if (within)
                {
                    _text[start] = letter;
                }

                return { "set_char", d_container_code(
                                         d_text_buffer_set_char(c,
                                                                from,
                                                                letter)),
                         within ? OK : RANGE };
            case 12:
                _text = bytes;

                return { "set_buffer",
                         d_container_code(
                             d_text_buffer_set_buffer(c,
                                                      bytes.data(),
                                                      bytes.size())), OK };
            case 13:
                _text = "[" + word + "]";

                return { "set_formatted",
                         d_container_code(
                             d_text_buffer_set_formatted(c,
                                                         "[%s]",
                                                         word.c_str())),
                         OK };
            case 14:
                _text.erase(0u,
                            amount);

                return { "consume_front",
                         d_container_code(
                             d_text_buffer_consume_front(c,
                                                         amount)), taken };
            case 15:
                _text.erase(size - std::min(size,
                                            amount));

                return { "consume_back",
                         d_container_code(
                             d_text_buffer_consume_back(c,
                                                        amount)), taken };
            case 16:
                trim(true,
                     false,
                     is_space);

                return { "trim_front", d_container_code(
                                           d_text_buffer_trim_front(c)), OK };
            case 17:
                trim(false,
                     true,
                     is_space);

                return { "trim_back", d_container_code(
                                          d_text_buffer_trim_back(c)), OK };
            case 18:
                trim(true,
                     true,
                     is_space);

                return { "trim_whitespace", d_container_code(
                    d_text_buffer_trim_whitespace(c)),
                         OK };
            case 19:
                trim(true,
                     true,
                     [&word](char _letter)
                     {
                         return (word.find(_letter) != NONE);
                     });

                return { "trim_chars",
                         d_container_code(
                             d_text_buffer_trim_chars(c,
                                                      word.c_str())), OK };
            case 20:
                if (size < amount * 3u)
                {
                    _text.insert(0u,
                                 (amount * 3u) - size,
                                 letter);
                }

                return { "pad_left",
                         d_container_code(d_text_buffer_pad_left(c,
                                                                 amount * 3u,
                                                                 letter)), OK };
            case 21:
                if (size < amount * 3u)
                {
                    _text.append((amount * 3u) - size,
                                 letter);
                }

                return { "pad_right",
                         d_container_code(
                             d_text_buffer_pad_right(c,
                                                     amount * 3u,
                                                     letter)), OK };
            case 22:
                std::reverse(_text.begin(),
                             _text.end());

                return { "reverse", d_container_code(
                                        d_text_buffer_reverse(c)), OK };
            case 23:
            {
                const bool up = (_random.below(2u) == 0u);

                for (char& at : _text)
                {
                    if ( (up)         &&
                         (at >= 'a')  &&
                         (at <= 'z') )
                    {
                        at = static_cast<char>(at - 'a' + 'A');
                    }
                    else if ( (!up)        &&
                              (at >= 'A')  &&
                              (at <= 'Z') )
                    {
                        at = static_cast<char>(at - 'A' + 'a');
                    }
                }

                return { "to_upper or to_lower",
                         up ? d_container_code(d_text_buffer_to_upper(c))
                            : d_container_code(d_text_buffer_to_lower(c)), OK };
            }
            default:
            {
                // a copy of the whole, or of a part, in the first's place
                struct dj_text_buffer* copy   = D_NULLPTR;
                const bool             whole  = (_random.below(2u) == 0u);
                const int              status = (whole)
                    ? d_container_code(d_text_buffer_new_copy(c,
                                                              &copy))
                    : d_container_code(d_text_buffer_new_copy_range(c,
                                                                    from,
                                                                    to,
                                                                    &copy));

                if (copy)
                {
                    d_text_buffer_free(c);
                    *_c = copy;

                    if (!whole)
                    {
                        _text = _text.substr(start,
                                             end - start);
                    }
                }

                // a copy of no characters is refused
                return { (whole) ? "new_copy" : "new_copy_range", status,
                         ( (whole) ||
                           ( (range) &&
                             (start != end) ) ) ? OK
                                                : RANGE };
            }
        }
    }

    // script
    //   function: one random script on the three; whether they agreed
    // throughout.
    bool
    script(
        unsigned _seed,
        bool     _zeros
    )
    {
        DText                  random = { std::mt19937(_seed), _zeros };
        struct dj_text_buffer* c      = D_NULLPTR;
        cpp_buffer             cpp;
        std::string            text;
        bool                   ok     = true;

        // every second one starts with no storage at all
        if (d_container_code(d_text_buffer_new((_seed % 2u) * 8u,
                                               &c)) != OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 120u) );
             ++step)
        {
            const char* what = same_answers(c,
                                            cpp,
                                            text,
                                            random);

            if (what)
            {
                std::printf("  seed %u, step %u: %s differs, on a text of "
                            "%lu\n",
                            _seed,
                            step,
                            what,
                            static_cast<unsigned long>(text.size()));
                ok = false;
                break;
            }

            edit made;

            if (random.below(3u) == 0u)
            {
                made = edit_both(c,
                                 cpp,
                                 text,
                                 random);
            }
            else
            {
                made = edit_c(&c,
                              text,
                              random);
                cpp  = cpp_buffer(text.data(),
                                  text.size());
            }

            if (made.status != made.expected)
            {
                std::printf("  seed %u, step %u: %s gave %d, not %d\n",
                            _seed,
                            step,
                            made.name,
                            made.status,
                            made.expected);
                ok = false;
            }
            else if ( (!same_text(c,
                                  text)) ||
                      (cpp.view() != std::string_view(text)) )
            {
                std::printf("  seed %u, step %u: the texts differ after %s\n",
                            _seed,
                            step,
                            made.name);
                ok = false;
            }
        }

        d_text_buffer_free(c);

        return ok;
    }
}

/*
tests_text_buffer_parity_text
  Runs the buffers through 300 random scripts of 120 edits, of text without a
zero in it. Half of them start with no storage.
  Tests the following:
  - the status of every edit, with indexes from both ends and outside the text
  - the same text after every one, and the same answers about it
*/
static
bool
tests_text_buffer_parity_text()
{
    for (unsigned seed = 1; seed <= 300u; ++seed)
    {
        D_TEST_REQUIRE(script(seed,
                              false));
    }

    return true;
}

/*
tests_text_buffer_parity_zeros
  The same, of text with zeros among its bytes.
  Tests the following:
  - a zero is a character like the others: what follows it is found, compared
    and copied
*/
static
bool
tests_text_buffer_parity_zeros()
{
    for (unsigned seed = 1001; seed <= 1300u; ++seed)
    {
        D_TEST_REQUIRE(script(seed,
                              true));
    }

    return true;
}

/*
tests_text_buffer_parity_chunks
  C's overflow chunks, which C++ has none of. The calls that put a text in, take
all of it out or copy it are mixed, in chunks and not, and held to what the same
calls make of a std::string.
  Tests the following:
  - the text in the order its parts were put in, whichever calls did it
  - nothing left of a text that was cleared or replaced
  - a copy, and a text appended to another, whole
*/
static
bool
tests_text_buffer_parity_chunks()
{
    for (unsigned seed = 2001; seed <= 2200u; ++seed)
    {
        DText                  random = { std::mt19937(seed),
                                          ((seed % 2u) == 0u) };
        struct dj_text_buffer* c      = D_NULLPTR;
        std::string            text;

        D_TEST_REQUIRE(d_container_code(d_text_buffer_new((seed % 3u) * 4u,
                                                          &c)) == OK);

        for (unsigned step = 0; step < 60u; ++step)
        {
            const std::string bytes  = random.bytes(7u);
            const std::string word   = random.word(7u);
            const char        letter = random.letter();
            const std::size_t room   = 1u + random.below(9u);
            int               status = OK;

            switch (random.below(14u))
            {
                case 0: case 1:
                    text  += bytes;
                    status = d_container_code(
                        d_text_buffer_append_buffer_chunked(c,
                                                            bytes.data(),
                                                            bytes.size(),
                                                            room));
                    break;
                case 2:
                    text  += word;
                    status = d_container_code(
                        d_text_buffer_append_string_chunked(c,
                                                            word.c_str(),
                                                            room));
                    break;
                case 3:
                    text  += letter;
                    status = d_container_code(
                                 d_text_buffer_append_char_chunked(c,
                                                                   letter,
                                                                   room));
                    break;
                case 4:
                    text  += "<" + word + ">";
                    status = d_container_code(
                        d_text_buffer_append_formatted_chunked(c,
                                                               room,
                                                               "<%s>",
                                                               word.c_str()));
                    break;
                case 5:
                    text  += bytes;
                    status = d_container_code(
                                 d_text_buffer_append_buffer(c,
                                                             bytes.data(),
                                                             bytes.size()));
                    break;
                case 6:
                    text  += letter;
                    status =
                        d_container_code(d_text_buffer_append_char(c,
                                                                   letter));
                    break;
                case 7:
                    text.append(room,
                                letter);
                    status = d_container_code(d_text_buffer_append_chars(c,
                                                                         letter,
                                                                         room));
                    break;
                case 8:
                    text  += "[" + word + "]";
                    status = d_container_code(
                                 d_text_buffer_append_formatted(c,
                                                                "[%s]",
                                                                word.c_str()));
                    break;
                case 9:
                    // the whole of it twice, while it is short
                    if (text.size() < 60u)
                    {
                        text  += std::string(text);
                        status = d_container_code(
                                     d_text_buffer_append_buffer_obj(c,
                                                                     c));
                    }

                    break;
                case 10:
                {
                    // a copy in its place, or the text put after another
                    struct dj_text_buffer* other = D_NULLPTR;

                    if (random.below(2u) == 0u)
                    {
                        status =
                            d_container_code(d_text_buffer_new_copy(c,
                                                                    &other));
                        D_TEST_REQUIRE(
                            d_container_code(d_text_buffer_has_chunks(other)) ==
                            d_container_code(d_text_buffer_has_chunks(c)));
                    }
                    else
                    {
                        d_text_buffer_new_from_string(word.c_str(),
                                                      &other);
                        text   = word + text;
                        status = d_container_code(
                                     d_text_buffer_append_buffer_obj(other,
                                                                     c));
                    }

                    d_text_buffer_free(c);
                    c = other;
                    break;
                }
                case 11:
                    status = d_container_code(d_text_buffer_consolidate(c));
                    D_TEST_REQUIRE(same_text(c,
                                             text));
                    break;
                case 12:
                    if (random.below(3u) == 0u)
                    {
                        text.clear();
                        d_text_buffer_clear(c);
                    }

                    break;
                default:
                    switch (random.below(6u))
                    {
                        case 0:
                            text   = word;
                            status = d_container_code(
                                d_text_buffer_set_string(c,
                                                         word.c_str()));
                            break;
                        case 1:
                            text   = bytes;
                            status = d_container_code(
                                d_text_buffer_set_buffer(c,
                                                         bytes.data(),
                                                         bytes.size()));
                            break;
                        case 2:
                            text   = "{" + word + "}";
                            status = d_container_code(
                                d_text_buffer_set_formatted(c,
                                                            "{%s}",
                                                            word.c_str()));
                            break;
                        default:
                            break;
                    }
                    break;
            }

            D_TEST_REQUIRE(status == OK);
            D_TEST_REQUIRE(d_text_buffer_total_length(c) == text.size());
        }

        D_TEST_REQUIRE(d_container_code(d_text_buffer_consolidate(c)) == OK);
        D_TEST_REQUIRE(same_text(c,
                                 text));
        D_TEST_REQUIRE(d_container_code(d_text_buffer_has_chunks(c)) == NO);

        d_text_buffer_free(c);
    }

    return true;
}

/*
tests_text_buffer_parity_sizes
  Room for more characters than there can be. C refuses to make it, and the
text stays as it was; C++'s append, which can only say how many characters it
wrote, writes those there was room for.
  Tests the following:
  - NO_MEMORY from every call of C's that is given a number of characters
  - the text as it was after each
  - what C++ says it wrote
*/
static
bool
tests_text_buffer_parity_sizes()
{
    struct dj_text_buffer* c     = D_NULLPTR;
    struct dj_text_buffer* huge  = D_NULLPTR;
    cpp_buffer             cpp("abc");
    const std::size_t      room  = cpp.capacity() - 3u;
    const std::size_t      wrote = cpp.append('x',
                                              NONE);

    D_TEST_REQUIRE(d_container_code(d_text_buffer_new_from_string("abc",
                                                                  &c)) == OK);
    D_TEST_REQUIRE(d_container_code(d_text_buffer_append_chars(c,
                                                               'x',
                                                               NONE)) ==
                   D_CONTAINER_STATUS_NO_MEMORY);
    D_TEST_REQUIRE(d_container_code(d_text_buffer_append_chars(c,
                                                               'x',
                                                               NONE - 3u)) ==
                   D_CONTAINER_STATUS_NO_MEMORY);
    D_TEST_REQUIRE(d_container_code(d_text_buffer_pad_left(c,
                                                           NONE,
                                                           'x')) ==
                   D_CONTAINER_STATUS_NO_MEMORY);
    D_TEST_REQUIRE(d_container_code(d_text_buffer_pad_right(c,
                                                            NONE,
                                                            'x')) ==
                   D_CONTAINER_STATUS_NO_MEMORY);
    D_TEST_REQUIRE(d_container_code(d_text_buffer_reserve(c,
                                                          NONE)) ==
                   D_CONTAINER_STATUS_NO_MEMORY);
    D_TEST_REQUIRE(same_text(c,
                             "abc"));
    D_TEST_REQUIRE(d_container_code(d_text_buffer_new_fill(NONE,
                                                           'x',
                                                           &huge)) ==
                   D_CONTAINER_STATUS_NO_MEMORY);
    D_TEST_REQUIRE(huge == D_NULLPTR);
    D_TEST_REQUIRE(wrote == room);
    D_TEST_REQUIRE(cpp.view() == ("abc" + std::string(room,
                                                      'x')));

    d_text_buffer_free(c);

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  Runs the suite's cases over the command line's options; its status is the
harness's.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_text_buffer_parity_text,
                    "random scripts of edits"),
        D_TEST_CASE(tests_text_buffer_parity_zeros,
                    "the same, with zeros among the bytes"),
        D_TEST_CASE(tests_text_buffer_parity_chunks,
                    "a text put in by chunks and without them"),
        D_TEST_CASE(tests_text_buffer_parity_sizes,
                    "more characters than there can be")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "text buffer",
          "a dj_text_buffer, a DTextBuffer and a std::string, step by step",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "text buffer",
        "C's text buffer against C++'s",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "text buffer parity",
                              modules,
                              1);
}
