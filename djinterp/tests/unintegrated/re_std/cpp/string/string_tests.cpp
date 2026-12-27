/*******************************************************************************
* djinterp [re_std]                                             string_tests.cpp
*
* Tests of re_std's <string>.
*
*   What changes a string is held to the same change made to a plain array, at
* every place and length around the 15 characters a string holds itself, with
* characters from elsewhere and from the string's own. The allocators of the
* tests count what they give, refuse when told to, and know each other's memory,
* so that nothing is lost, given back twice or given back to another.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/string/string_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <algorithm>  // reverse, sort
#include <cstddef>    // size_t, ptrdiff_t
#include <cstdio>     // printf
#include <cstdlib>    // malloc, free, abort
#include <iomanip>    // setw, setfill
#include <iterator>   // istreambuf_iterator
#include <new>        // bad_alloc
#include <sstream>    // istringstream, ostringstream
#include <stdexcept>  // out_of_range, length_error, invalid_argument
#include <string>     // string
// re_std
#include "../../../../../inc/re_std/cpp/string/string"  // tested here

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <ranges>  // views::iota
#endif


namespace
{
    // text
    //   type: the string most tests use.
    typedef re_std::string text;


//==============================================================================
// 1.  A PLAIN ARRAY TO COMPARE WITH
//==============================================================================

    // plain
    //   struct: characters in an array, changed one at a time.
    struct plain
    {
        // room
        //   constant: more than any test needs.
        static const std::size_t room = 400;

        char        held[room];
        std::size_t size;

        /**
         * @brief Takes the characters of a string.
         *
         * @param[in] _from  the string.
         */
        explicit
        plain(
            const text& _from
        )
            : held(),
              size(0)
        {
            for (std::size_t i = 0; i < _from.size(); ++i)
            {
                held[size++] = _from[i];
            }
        }

        /**
         * @brief Puts characters in place of others.
         *
         * @param[in] _pos     the first one's place.
         * @param[in] _count   how many go.
         * @param[in] _others  the characters that come; none of this array's.
         * @param[in] _length  how many come.
         */
        void replace(
            std::size_t _pos,
            std::size_t _count,
            const char* _others,
            std::size_t _length
        )
        {
            char        next[room];
            std::size_t count = 0;

            for (std::size_t i = 0; i < _pos; ++i)
            {
                next[count++] = held[i];
            }

            for (std::size_t i = 0; i < _length; ++i)
            {
                next[count++] = _others[i];
            }

            for (std::size_t i = _pos + _count; i < size; ++i)
            {
                next[count++] = held[i];
            }

            for (std::size_t i = 0; i < count; ++i)
            {
                held[i] = next[i];
            }

            size = count;
        }

        /**
         * @brief Compares a string with the array.
         *
         * @param[in] _text  the string.
         * @return true if it has the same characters, a null after them, and
         *         room for them.
         */
        bool is(
            const text& _text
        ) const
        {
            bool same = ( (_text.size() == size)              &&
                          (_text.capacity() >= _text.size())  &&
                          (_text.c_str()[size] == '\0') );

            for (std::size_t i = 0; ( same && (i < size) ); ++i)
            {
                same = (_text[i] == held[i]);
            }

            return same;
        }
    };

    /**
     * @brief Makes a string of letters, each another than the one before.
     *
     * @param[in] _count  how many.
     * @return the string.
     */
    text letters(
        std::size_t _count
    )
    {
        text result;

        for (std::size_t i = 0; i < _count; ++i)
        {
            result += static_cast<char>('a' + static_cast<int>(i % 26u));
        }

        return result;
    }


//==============================================================================
// 2.  ALLOCATORS THAT KEEP COUNT
//==============================================================================

    // ledger
    //   struct: what the allocators of one owner have given.
    struct ledger
    {
        long given;    // pieces not given back
        long taken;    // pieces asked for in all
        long refuse;   // how many more to give; negative for no end
        bool wrong;    // something came back that was not this owner's
    };

    // piece
    //   struct: what stands before the characters an allocator gives.
    struct piece
    {
        ledger*     owner;
        std::size_t count;
    };

    // counting
    //   class: an allocator with an owner. Two are equal if they have one
    // owner. Follows says whether it goes with the characters it gave.
    template<typename Type,
             bool     Follows>
    class counting
    {
    public:
        typedef Type           value_type;
        typedef Type*          pointer;
        typedef const Type*    const_pointer;
        typedef Type&          reference;
        typedef const Type&    const_reference;
        typedef std::size_t    size_type;
        typedef std::ptrdiff_t difference_type;

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typedef re_std::integral_constant<bool, Follows>
            propagate_on_container_copy_assignment;
        typedef re_std::integral_constant<bool, Follows>
            propagate_on_container_move_assignment;
        typedef re_std::integral_constant<bool, Follows>
            propagate_on_container_swap;
        typedef re_std::false_type is_always_equal;
#endif

        template<typename Other>
        struct rebind
        {
            typedef counting<Other, Follows> other;
        };

        ledger* owner;

        /**
         * @brief Makes an allocator of an owner.
         *
         * @param[in] _owner  the owner.
         */
        explicit
        counting(
            ledger* _owner
        )
            : owner(_owner)
        {}

        /**
         * @brief Gives room, with a note of whose it is before it.
         *
         * @param[in] _count  how many elements it is for.
         * @return the room.
         */
        pointer allocate(
            size_type _count
        )
        {
            if (owner->refuse == 0)
            {
#if RE_STD_HAS_EXCEPTIONS
                throw std::bad_alloc();
#else
                std::abort();
#endif
            }

            if (owner->refuse > 0)
            {
                --owner->refuse;
            }

            piece* const at = static_cast<piece*>(
                std::malloc(sizeof(piece) + _count * sizeof(Type)));

            at->owner = owner;
            at->count = _count;
            ++owner->given;
            ++owner->taken;

            return reinterpret_cast<pointer>(at + 1);
        }

        /**
         * @brief Takes room back, and looks at the note.
         *
         * @param[in] _at     the room.
         * @param[in] _count  how many elements it was asked for.
         */
        void deallocate(
            pointer   _at,
            size_type _count
        )
        {
            piece* const at = reinterpret_cast<piece*>(_at) - 1;

            if ( (at->owner != owner) ||
                 (at->count != _count) )
            {
                owner->wrong = true;
            }

            --at->owner->given;
            std::free(at);
        }

        /**
         * @brief Finds the most elements there is room for.
         *
         * @return a number that no test comes near, but one.
         */
        size_type max_size() const
        {
            return 1000u;
        }

        /**
         * @brief Compares the owners.
         *
         * @param[in] _other  the other allocator.
         * @return true if they are one.
         */
        bool operator==(
            const counting& _other
        ) const
        {
            return (owner == _other.owner);
        }

        /**
         * @brief Compares the owners.
         *
         * @param[in] _other  the other allocator.
         * @return true if they are two.
         */
        bool operator!=(
            const counting& _other
        ) const
        {
            return (owner != _other.owner);
        }
    };

    // stays, goes
    //   types: strings whose allocator stays with them, and goes with the
    // characters.
    typedef counting<char, false>                                   stay;
    typedef counting<char, true>                                    go;
    typedef re_std::basic_string<char, re_std::char_traits<char>, stay> stays;
    typedef re_std::basic_string<char, re_std::char_traits<char>, go>   goes;

    // long_text
    //   constant: more characters than a string holds itself.
    const char* const long_text = "more characters than a string holds itself";


//==============================================================================
// 3.  THE TESTS
//==============================================================================

    /**
     * @brief Tests the constructors.
     *
     * @return true if each gives what it should.
     */
    bool construction()
    {
        const char  from[5] = { 'a', 'b', '\0', 'c', 'd' };
        const text  none;
        const text  counted(from, 5u);
        const text  ended(from);
        const text  copied(counted);
        std::string other("other");
        bool        passed = ( (none.empty())       &&
                               (none.size() == 0u)  &&
                               (none.c_str()[0] == '\0') );

        passed = passed && (counted.size() == 5u) && (counted[3] == 'c');
        passed = passed && (ended == "ab");
        passed = passed && (copied == counted)                   &&
                 (copied.data() != counted.data());
        passed = passed && (text(4u, 'x') == "xxxx");
        passed = passed && (text(copied, 3u) == "cd");
        passed = passed && (text(copied, 3u, 1u) == "c");
        passed = passed && (text("hello", 1u, 3u) == "ell");
        passed = passed && (text(from, from + 2) == "ab");
        passed = passed && (text(other) == "other");
        passed = passed && (text(re_std::string_view("a view")) == "a view");
        passed = passed && (text(re_std::string_view("view"), 1u, 2u) == "ie");
        passed = passed && (text(long_text) == long_text);
        passed = passed && (text(5, 65).size() == 5u);

        // an iterator that can be walked once
        std::istringstream stream("one at a time, and quite a few of them");
        const text         read((std::istreambuf_iterator<char>(stream)),
                                std::istreambuf_iterator<char>());

        passed = passed && (read == "one at a time, and quite a few of them");

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        text              listed{ 'x', 'y' };
        text              away(long_text);
        const char* const memory = away.data();
        text              moved(re_std::move(away));

        passed = passed && (listed == "xy");
        passed = passed && (moved == long_text) && (moved.data() == memory);
        passed = passed && (away.empty()) && (away.c_str()[0] == '\0');
        passed = passed && (text(re_std::move(listed)) == "xy")  &&
                 (listed.empty());
        passed = passed && (text(re_std::move(moved), 5u, 10u) == "characters");
        passed = passed && (text(re_std::from_range, other) == "other");
#endif

        return passed;
    }

    /**
     * @brief Tests assignments, and that a string takes itself.
     *
     * @return true if each is right.
     */
    bool assignment()
    {
        text        a;
        text        b(long_text);
        std::string other("other");
        bool        passed = true;

        a = b;
        passed = passed && (a == long_text) && (b == long_text);
        a = "short";
        passed = passed && (a == "short");
        a = 'c';
        passed = passed && (a == "c");
        a = re_std::string_view("a view");
        passed = passed && (a == "a view");
        a = other;
        passed = passed && (a == "other");

        text& same = b;

        b = same;
        passed = passed && (b == long_text);
        passed = passed && (b.assign(b, 5u, 10u) == "characters");
        passed = passed && (b.assign(3u, '-') == "---");
        passed = passed && (b.assign("abcdef", 3u) == "abc");
        passed = passed && (b.assign(a.begin(), a.end()) == "other");
        passed = passed && (b.assign(b.c_str() + 1) == "ther");
        a.swap(b);
        passed = passed && (a == "ther") && (b == "other");
        swap(a, b);
        passed = passed && (a == "other") && (b == "ther");

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        a = { 'l', 'i', 's', 't' };
        passed = passed && (a == "list");
        b = re_std::move(a);
        passed = passed && (b == "list") && (a.empty());
        passed = passed && (b.assign_range(other) == "other");
#endif

        return passed;
    }

    /**
     * @brief Tests the iterators, with std's algorithms and re_std's.
     *
     * @return true if they go where they should.
     */
    bool iterators()
    {
        text                 a("dcab");
        const text&          fixed  = a;
        text::const_iterator first  = a.begin();
        bool                 passed = true;

        std::sort(a.begin(), a.end());
        passed = passed && (a == "abcd");
        std::reverse(a.begin(), a.end());
        passed = passed && (a == "dcba");
        passed = passed && (first == a.begin()) && (a.end() - first == 4);
        passed = passed && (first < fixed.end()) && (first + 4 == a.end());
        passed = passed && (*a.rbegin() == 'a') && (*(a.rend() - 1) == 'd');
        passed = passed && (std::string(a.rbegin(), a.rend()) == "abcd");
        passed = passed && (std::string(a.begin(), a.end()) == "dcba");
        *(a.begin() + 1) = 'x';
        a.begin()[2]     = 'y';
        passed = passed && (a == "dxya") && (*fixed.crbegin() == 'a');
        passed = passed && (*--fixed.cend() == 'a') && (2 + first)[0] == 'y';

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // they come with the umbrella; where std's is found too, one is taken
        using std::begin;

        passed = passed && (begin(a) == a.begin());
        passed = passed && (re_std::end(fixed) == fixed.end());
        passed = passed && (re_std::size(a) == 4) && (!re_std::empty(a));
        passed = passed && (re_std::data(fixed) == fixed.data());
    #endif

        return passed;
    }

    /**
     * @brief Tests how a string asks for room and gives it back.
     *
     * @return true if it does so when it should.
     */
    bool room()
    {
        text        a;
        std::size_t moves  = 0u;
        std::size_t before = a.capacity();
        bool        passed = (before == 15u);

        for (int i = 0; i < 10000; ++i)
        {
            a.push_back('x');

            if (a.capacity() != before)
            {
                ++moves;
                passed = passed && (a.capacity() >= before * 2u);
                before = a.capacity();
            }
        }

        passed = passed && (moves < 12u) && (a.size() == 10000u);
        a.clear();
        passed = passed && (a.empty()) && (a.capacity() == before);
        a = "abc";
        a.shrink_to_fit();
        passed = passed && (a.capacity() == 15u) && (a == "abc");
        a.reserve(100u);
        passed = passed && (a.capacity() >= 100u) && (a == "abc");
        a.reserve(5u);
        passed = passed && (a.capacity() >= 100u);
        a.resize(5u, '!');
        passed = passed && (a == "abc!!");
        a.resize(2u);
        passed = passed && (a == "ab") && (a.c_str()[2] == '\0');
        a.resize(4u);
        passed = passed && (a.size() == 4u) && (a[3] == '\0');
        a = letters(40u);
        a.resize(20u);
        a.shrink_to_fit();
        passed = passed && (a == letters(20u)) && (a.capacity() == 20u);
        passed = passed && (a.max_size() > 1000000u) &&
                 (a.max_size() < text::npos / 2u);

        return passed;
    }

    /**
     * @brief Writes letters into a string's room.
     *
     * @param[out] _to     the room.
     * @param[in]  _count  how many characters it has.
     * @return how many were written: two less.
     */
    std::size_t write_letters(
        char*       _to,
        std::size_t _count
    )
    {
        for (std::size_t i = 0; i < _count; ++i)
        {
            _to[i] = static_cast<char>('a' + static_cast<int>(i % 26u));
        }

        return _count - 2u;
    }

    /**
     * @brief Tests the characters one at a time.
     *
     * @return true if each is what it should be.
     */
    bool characters()
    {
        text        a("abc");
        const text& fixed  = a;
        char        out[4] = { '-', '-', '-', '-' };
        bool        passed = ( (a.front() == 'a')  &&
                               (a.back() == 'c')   &&
                               (fixed[3] == '\0')  &&
                               (fixed.at(1u) == 'b') );

        a.front() = 'x';
        a.back()  = 'z';
        a.at(1u)  = 'y';
        passed = passed && (a == "xyz");
        a.pop_back();
        passed = passed && (a == "xy");
        a.data()[0] = 'w';
        passed = passed && (a == "wy");
        passed = passed && (a.copy(out, 3u, 1u) == 1u) && (out[0] == 'y') &&
                 (out[1] == '-');
        passed = passed && (a.substr(1u) == "y") && (a.substr() == "wy");
        passed = passed && (a.subview(0u, 1u) == "w");
        a.resize_and_overwrite(30u, write_letters);
        passed = passed && (a == letters(28u));

#if RE_STD_HAS_EXCEPTIONS
        int thrown = 0;

        try
        {
            a.at(28u) = 'x';
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        try
        {
            a.erase(29u);
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        try
        {
            a.append(a.max_size(), 'x');
        }
        catch (const std::length_error&)
        {
            ++thrown;
        }

        passed = passed && (thrown == 3) && (a == letters(28u));
#endif

        return passed;
    }

    /**
     * @brief Replaces characters at every place by every length, with others
     *        and with one repeated, and compares with a plain array.
     *
     * @return true if each result is the same.
     */
    bool replacing()
    {
        const std::size_t sizes[6] = { 0u, 5u, 14u, 15u, 16u, 31u };
        const char* const others   = "0123456789ABCDEFGHIJ";
        bool              passed   = true;

        for (std::size_t s = 0; s < 6u; ++s)
        {
            for (std::size_t pos = 0; pos <= sizes[s]; ++pos)
            {
                for (std::size_t count = 0; count <= sizes[s] - pos; ++count)
                {
                    for (std::size_t length = 0; length <= 20u; length += 3u)
                    {
                        text  a = letters(sizes[s]);
                        text  b(a);
                        text  c(a);
                        plain right(a);
                        plain same(a);

                        a.replace(pos, count, others, length);
                        right.replace(pos, count, others, length);

                        const text::iterator first =
                            b.begin() + static_cast<std::ptrdiff_t>(pos);

                        b.replace(first,
                                  first + static_cast<std::ptrdiff_t>(count),
                                  text(others, length));
                        c.replace(pos, count, length, '#');
                        same.replace(pos,
                                     count,
                                     "####################",
                                     length);
                        passed = ( passed       &&
                                   right.is(a)  &&
                                   right.is(b)  &&
                                   same.is(c) );
                    }
                }
            }
        }

        return passed;
    }

    /**
     * @brief Gives a string its own characters, from every place, to every
     *        place, the null after them included.
     *
     * @return true if each result is what a copy of them would have given.
     */
    bool own_characters()
    {
        const std::size_t sizes[4] = { 6u, 11u, 15u, 20u };
        bool              passed   = true;

        for (std::size_t s = 0; s < 4u; ++s)
        {
            for (std::size_t wide = 0; wide < 2u; ++wide)
            {
                for (std::size_t pos = 0; pos <= sizes[s]; ++pos)
                {
                    for (std::size_t count = 0;
                         count <= sizes[s] - pos;
                         count += 2u)
                    {
                        for (std::size_t from = 0; from <= sizes[s]; ++from)
                        {
                            for (std::size_t length = 0;
                                 length <= sizes[s] + 1u - from;
                                 ++length)
                            {
                                text a = letters(sizes[s]);

                                // with room to spare, and without
                                if (wide != 0u)
                                {
                                    a.reserve(100u);
                                }

                                const text kept(a);
                                plain      right(a);

                                a.replace(pos, count, a.data() + from, length);
                                right.replace(pos,
                                              count,
                                              kept.data() + from,
                                              length);
                                passed = passed && right.is(a);
                            }
                        }
                    }
                }
            }
        }

        text a("abc");

        passed = passed && (a.insert(1u, a) == "aabcbc");
        passed = passed && (a.append(a) == "aabcbcaabcbc");
        passed = passed && (a.append(a.data() + 1, 4u) == "aabcbcaabcbcabcb");
        passed = passed && (a.assign(a.data() + 2, 3u) == "bcb");
        passed = passed && (a.insert(0u, a[1] == 'c' ? 1u : 0u, a[1]) ==
                            "cbcb");

        return passed;
    }

    /**
     * @brief Tests what puts characters in and takes them out, one form at a
     *        time.
     *
     * @return true if each does what it should.
     */
    bool insertion_and_erasure()
    {
        const re_std::string_view view("012345");
        text                      a("ab");
        text                      b("0123");
        bool                      passed = true;

        passed = passed && (a.append("cd") == "abcd");
        passed = passed && (a.append(2u, 'e') == "abcdee");
        passed = passed && (a.append(b, 1u) == "abcdee123");
        passed = passed && (a.append(b, 0u, 1u) == "abcdee1230");
        a = "a";
        a += b;
        a += "z";
        a += 'y';
        a += view;
        passed = passed && (a == "a0123zy012345");
        passed = passed && (a.assign(view, 4u) == "45");
        passed = passed && (a.append(view, 1u, 2u) == "4512");
        passed = passed && (a.insert(1u, view, 0u, 1u) == "40512");
        passed = passed && (a.insert(0u, "xy") == "xy40512");
        passed = passed && (a.insert(2u, b, 3u) == "xy340512");
        passed = passed && (a.insert(0u, 1u, 'w') == "wxy340512");
        passed = passed && (*a.insert(a.begin() + 1, 'v') == 'v');
        passed = passed && (a == "wvxy340512");
        passed = passed && (*a.insert(a.end(), 2u, '9') == '9');
        a.insert(a.begin(), b.begin(), b.begin() + 2);
        passed = passed && (a == "01wvxy34051299");
        passed = passed && (*a.erase(a.begin()) == '1');
        passed = passed && (*a.erase(a.begin(), a.begin() + 3) == 'x');
        passed = passed && (a.erase(0) == "");
        a = "0123456789";
        passed = passed && (a.erase(8u) == "01234567");
        passed = passed && (a.erase(1u, 2u) == "034567");
        passed = passed && (a.replace(0u, 2u, view, 4u) == "454567");
        passed = passed && (a.replace(0u, 0u, "-") == "-454567");
        passed = passed && (a.replace(a.begin(), a.begin() + 3,
                                      b.begin(), b.end()) == "01234567");
        a = "banana";
        passed = passed && (re_std::erase(a, 'n') == 2u) && (a == "baaa");

        // a part of a text, which may be the string's own
        passed = passed && (a.assign("abcdef", 1u, 3u) == "bcd");
        passed = passed && (a.append("abcdef", 4u, 9u) == "bcdef");
        passed = passed && (a.append(a.c_str(), 3u, 2u) == "bcdefef");

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        a = "ab";
        a.append({ 'c', 'd' });
        a += { 'e' };
        a.insert(a.begin(), { '<', '>' });
        a.replace(a.begin(), a.begin() + 1, { '[', '(' });
        passed = passed && (a == "[(>abcde");
        a.append_range(b);
        a.insert_range(a.begin() + 1, text("--"));
        a.replace_with_range(a.begin(), a.begin() + 4, view);
        passed = passed && (a == "012345>abcde0123");
        passed = passed &&
                 (re_std::erase_if(a, [](char _c) { return (_c < 'a'); }) ==
                  11u) && (a == "abcde");
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // a view of std's, whose iterator leaves out what its operators show
        a.assign_range(std::views::iota('p', 't'));
        passed = passed && (a == "pqrs");
#endif

        return passed;
    }

    /**
     * @brief Searches short strings of two letters for each other, every way,
     *        and compares with the place a plain search finds.
     *
     * @return true if each place is right.
     */
    bool searches()
    {
        const std::size_t none   = text::npos;
        bool              passed = true;

        for (unsigned int bits = 0; bits < 64u; ++bits)
        {
            text in;

            for (unsigned int i = 0; i < 6u; ++i)
            {
                in += ((bits >> i) & 1u) ? 'b' : 'a';
            }

            for (unsigned int what = 0; what < 8u; ++what)
            {
                text wanted;

                for (unsigned int i = 0; i < what % 4u; ++i)
                {
                    wanted += (((what / 4u) + i) & 1u) ? 'b' : 'a';
                }

                for (std::size_t pos = 0; pos <= 7u; ++pos)
                {
                    std::size_t first = none;
                    std::size_t last  = none;

                    for (std::size_t at = 0; at + wanted.size() <= 6u; ++at)
                    {
                        if (in.compare(at, wanted.size(), wanted) == 0)
                        {
                            if ( (at >= pos) &&
                                 (first == none) )
                            {
                                first = at;
                            }

                            if (at <= pos)
                            {
                                last = at;
                            }
                        }
                    }

                    passed = ( passed                                   &&
                               (in.find(wanted, pos) == first)          &&
                               (in.find(wanted.c_str(), pos) == first)  &&
                               (in.rfind(wanted, pos) == last)          &&
                               (in.rfind(wanted.data(), pos,
                                         wanted.size()) == last) );
                }

                passed = passed &&
                         (in.contains(wanted) == (in.find(wanted) != none));
            }
        }

        const text a("one, two; three");

        passed = passed && (a.find_first_of(",;") == 3u);
        passed = passed && (a.find_first_of(",;", 4u) == 8u);
        passed = passed && (a.find_last_of(",;") == 8u);
        passed = passed && (a.find_last_of(",;", 7u) == 3u);
        passed = passed && (a.find_first_not_of("eno") == 3u);
        passed = passed && (a.find_last_not_of("ehrt") == 9u);
        passed = passed && (a.find('t') == 5u) && (a.rfind('t') == 10u);
        passed = passed && (a.find_last_not_of('e') == 12u);
        passed = passed && (a.find('z') == none);
        passed = passed && (a.starts_with("one")) && (!a.starts_with("two"));
        passed = passed && (a.ends_with('e')) && (a.contains(text(";")));

        return passed;
    }

    /**
     * @brief Tests the comparisons, with strings, views and null-terminated
     *        strings on either side.
     *
     * @return true if each is right.
     */
    bool comparison()
    {
        const text                a("abc");
        const text                b("abd");
        const text                longer("abcd");
        const re_std::string_view view("abc");
        bool                      passed = true;

        passed = passed && (a == a) && (a != b) && (a < b) && (a <= b);
        passed = passed && (b > a) && (b >= a);
        passed = passed && (a < longer) && !(b <= longer);
        passed = passed && (a == "abc") && ("abc" == a) && (a != "abd");
        passed = passed && ("abd" > a) && (a < "abd") && ("abb" <= a);
        passed = passed && (a == view) && (view == a) && (view < b);
        passed = passed && (b >= view) && ("abc" == view) && ("b" > view);
        passed = passed && (a.compare(b) < 0) && (b.compare("abc") > 0);
        passed = passed && (longer.compare(0u, 3u, a) == 0);
        passed = passed && (longer.compare(1u, 2u, b, 1u, 1u) > 0);
        passed = passed && (longer.compare(1u, 1u, "bz", 1u) == 0);
        passed = passed && (a.compare(view) == 0);

        // characters above 127 order after the others
        passed = passed && (text("\xC3\xA9") > text("z"));

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        passed = passed && ((a <=> b) < 0) && (("abc" <=> a) == 0);
#endif

        return passed;
    }

    /**
     * @brief Tests operator+ in each of its forms.
     *
     * @return true if each puts the parts in order.
     */
    bool concatenation()
    {
        const text                a("ab");
        const text                b("cd");
        const re_std::string_view view("ef");
        bool                      passed = true;

        passed = passed && ((a + b) == "abcd") && ((a + "x") == "abx");
        passed = passed && (("x" + a) == "xab") && ((a + 'x') == "abx");
        passed = passed && (('x' + a) == "xab") && ((a + view) == "abef");
        passed = passed && ((view + a) == "efab");
        passed = passed && (((a + b) + (b + a)) == "abcdcdab");
        passed = passed && (("<" + (a + ('|' + (b + '>')))) == "<ab|cd>");
        passed = passed && ((view + (a + view) + "!") == "efabef!");
        passed = passed && ((a + long_text) == ("a" + ('b' + text(long_text))));
        passed = passed && (a == "ab") && (b == "cd");

        return passed;
    }

    /**
     * @brief Tests the reading and the writing of numbers.
     *
     * @return true if each number is right, and what is none is told.
     */
    bool numbers()
    {
        std::size_t used   = 0u;
        bool        passed = true;

        passed = passed && (re_std::stoi(text(" \t-42 apples"), &used) == -42);
        passed = passed && (used == 5u);
        passed = passed && (re_std::stol(text("7f"), &used, 16) == 127L);
        passed = passed && (re_std::stoi(text("0x1F"), &used, 0) == 31);
        passed = passed && (used == 4u);
        passed = passed && (re_std::stoi(text("0x"), &used, 0) == 0);
        passed = passed && (used == 1u);
        passed = passed && (re_std::stoi(text("017"), RE_STD_NULLPTR, 0) == 15);
        passed = passed && (re_std::stoul(text("-1")) ==
                            static_cast<unsigned long>(-1));
        passed = passed && (re_std::stoi(re_std::wstring(L"+12")) == 12);
        passed = passed && (re_std::stod(text(" -2.5e1x"), &used) == -25.0);
        passed = passed && (used == 7u);
        passed = passed && (re_std::stof(text("0x1.8p1")) == 3.0f);
        passed = passed && (re_std::stold(re_std::wstring(L".5")) == 0.5L);
        passed = passed && (re_std::to_string(-120) == "-120");
        passed = passed && (re_std::to_string(0u) == "0");
        passed = passed && (re_std::to_wstring(7L) == L"7");
        passed = passed &&
                 (re_std::stoi(re_std::to_string(-2147483647 - 1)) ==
                  -2147483647 - 1);

#if RE_STD_LANG_IS_CPP26_OR_HIGHER
        passed = passed && (re_std::to_string(0.5) == "0.5");
        passed = passed && (re_std::stoi(text("0b101"), &used, 0) == 5);
#else
        passed = passed && (re_std::to_string(0.5) == "0.500000");
        passed = passed && (re_std::to_string(-1.0f) == "-1.000000");
        passed = passed && (re_std::to_string(1e300).size() == 308u);
#endif

#if RE_STD_HAS_EXCEPTIONS
        const char* const none[5]     = { "", "x", "-", " + 1", "." };
        const char* const too_far[2]  = { "1e999", "99999999999999999999999" };
        int               thrown      = 0;

        for (int i = 0; i < 5; ++i)
        {
            try
            {
                static_cast<void>(re_std::stoi(text(none[i])));
            }
            catch (const std::invalid_argument&)
            {
                ++thrown;
            }

            try
            {
                static_cast<void>(re_std::stod(text(none[i])));
            }
            catch (const std::invalid_argument&)
            {
                ++thrown;
            }
        }

        try
        {
            static_cast<void>(re_std::stod(text(too_far[0])));
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        try
        {
            static_cast<void>(re_std::stol(text(too_far[1])));
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        passed = passed && (thrown == 12);
#endif

        return passed;
    }

    /**
     * @brief Tests strings and views with std's streams.
     *
     * @return true if what is written and read is right.
     */
    bool streams()
    {
        std::ostringstream out;
        std::istringstream in("  first second\nthe rest,of it\n\nlast");
        text               a;
        bool               passed = true;

        out << std::setw(5) << text("ab") << '|' << std::left
            << std::setfill('.') << std::setw(4) << re_std::string_view("cd")
            << '|' << text(long_text);
        passed = passed                                         &&
                 (out.str() == std::string("   ab|cd..|") + long_text);

        in >> a;
        passed = passed && (a == "first");
        in >> std::setw(3) >> a;
        passed = passed && (a == "sec") && (in.width() == 0);
        getline(in, a);
        passed = passed && (a == "ond");
        getline(in, a, ',');
        passed = passed && (a == "the rest");
        getline(in, a);
        getline(in, a);
        passed = passed && (a.empty()) && (in.good());
        getline(in, a);
        passed = passed && (a == "last") && (in.eof()) && (!in.fail());
        in >> a;
        passed = passed && (in.fail()) && (a == "last");

        // a word that is longer than one reading takes, and one that is as long
        const std::string  word(127u, 'w');
        std::istringstream words(word + word + "x " + word);

        words >> a;
        passed = passed && (a.size() == 255u) && (a[254] == 'x');
        words >> a;
        passed = passed && (a.size() == 127u) && (words.eof())  &&
                 (!words.fail());

        std::wistringstream wide(L"wide words");
        re_std::wstring     w;

        wide >> w >> w;
        passed = passed && (w == L"words");

        return passed;
    }

    // is_viewed
    //   function: whether a view takes what is given.
    bool is_viewed(re_std::string_view)
    {
        return true;
    }

    bool is_viewed(const std::ios&)
    {
        return false;
    }

    /**
     * @brief Tests that a string hashes as its view does, what a view of it is,
     *        and the literals.
     *
     * @return true if all are right.
     */
    bool hash_and_views()
    {
        const text                a(long_text);
        const re_std::string_view view  = a;
        const std::string         other(long_text);
        bool                      passed = true;

        passed = passed && (re_std::hash<text>()(a) ==
                            re_std::hash<re_std::string_view>()(view));
        passed = passed && (re_std::hash<text>()(a) !=
                            re_std::hash<text>()(text("other")));
        passed = passed && (view.data() == a.data()) &&
                 (view.size() == a.size());
        passed = passed && (view == other) && (other == view);
        passed = passed && (a == re_std::string_view(other));

        // a stream has traits and an allocator, as a string has, and is none
        std::ostringstream stream;

        passed = passed && (is_viewed(other)) && (!is_viewed(stream));

        // a class of a std::string's kind converts, and is not copied
        std::string               later("later");
        const re_std::string_view seen = later;

        later[0] = 'L';
        passed = passed && (seen == "Later") && (seen.subview(1u, 2u) == "at");

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        passed = passed && (re_std::string_view(a.begin(), a.begin() + 4) ==
                            "more");
        passed = passed && (re_std::string_view(other).data() == other.data());
#endif

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        using namespace re_std::string_literals;

    // Clang takes a literal without an underscore from C++14 on
    #if ( RE_STD_LANG_IS_CPP14_OR_HIGHER ||                                    \
          !defined(__clang__) )
        passed = passed && ("a\0b"s.size() == 3u) && (L"w"s == L"w");
    #endif
        passed = passed && (re_std::u16string(u"ab").size() == 2u);
        passed = passed && (re_std::u32string(U"abcd").capacity() >= 4u);
#endif

        return passed;
    }

    /**
     * @brief Tests that a string asks its own allocator, gives back what it
     *        took, and that the allocator goes or stays as it says.
     *
     * @return true if nothing is lost or given to another.
     */
    bool allocators()
    {
        ledger first  = { 0, 0, -1, false };
        ledger second = { 0, 0, -1, false };
        bool   passed = true;

        {
            stays a(long_text, stay(&first));
            stays b(long_text, stay(&second));
            goes  c(long_text, go(&first));
            goes  d("short", go(&second));

            passed = passed && (first.given == 2) && (second.given == 1);
            a      = b;
            passed = passed && (a.get_allocator() == stay(&first));
            a.append(b).append(a).insert(3u, b);
            c      = d;
            d      = "a text that is a good deal longer than sixteen";
            passed = passed && (c == "short");
            c.swap(d);
            passed = passed && (d == "short") && (c.size() == 46u);

            goes e(d + c + "x");

            passed = passed && (e.size() == 52u);

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
            passed = passed && (c.get_allocator() == go(&second));

            // an allocator that stays has the characters copied
            const stay mine(&first);
            const long before = first.taken;
            stays      f(mine);

            f      = re_std::move(b);
            passed = passed && (f == long_text) && (first.taken == before + 1);

            // and one that goes does not
            const go    also_mine(&first);
            goes        g(also_mine);
            const char* memory = c.data();

            g      = re_std::move(c);
            passed = passed && (g.data() == memory) && (c.empty())  &&
                     (g.get_allocator() == go(&second));

            stays h(re_std::move(f), stay(&second));

            passed = passed && (h == long_text)                     &&
                     (h.get_allocator() == stay(&second));
#endif
        }

        passed = passed && (first.given == 0) && (second.given == 0);
        passed = passed && (!first.wrong) && (!second.wrong);

        return passed;
    }

    /**
     * @brief Tests that a string whose allocator refuses is as it was.
     *
     * @return true if it is, and nothing is lost.
     */
    bool refusals()
    {
        bool passed = true;

#if RE_STD_HAS_EXCEPTIONS
        for (int kind = 0; kind < 8; ++kind)
        {
            ledger owner = { 0, 0, -1, false };

            {
                stays a("fifteen letters", stay(&owner));
                bool  thrown = false;

                owner.refuse = 0;

                try
                {
                    switch (kind)
                    {
                        case 0:  a.append("more");                      break;
                        case 1:  a.push_back('x');                      break;
                        case 2:  a.insert(3u, a);                       break;
                        case 3:  a.replace(1u, 2u, 9u, 'x');            break;
                        case 4:  a.assign(long_text);                   break;
                        case 5:  a.reserve(40u);                        break;
                        case 6:  a.insert(a.begin(), long_text,
                                          long_text + 20);              break;
                        default: a = stays(long_text, stay(&owner));    break;
                    }
                }
                catch (const std::bad_alloc&)
                {
                    thrown = true;
                }

                passed = passed && thrown && (a == "fifteen letters");
                owner.refuse = -1;
                a.append("!");
                passed = passed && (a == "fifteen letters!");

                // more than the allocator can give
                thrown = false;

                try
                {
                    a.resize(1200u, 'x');
                }
                catch (const std::length_error&)
                {
                    thrown = true;
                }

                passed = passed && thrown && (a == "fifteen letters!");
            }

            passed = passed && (owner.given == 0) && (!owner.wrong);
        }

        // an allocator that is to come with the characters, and refuses
        ledger first  = { 0, 0, -1, false };
        ledger second = { 0, 0, -1, false };

        {
            goes a("this text is to stay as it is", go(&first));
            goes b(long_text, go(&second));
            bool thrown = false;

            second.refuse = 0;

            try
            {
                a = b;
            }
            catch (const std::bad_alloc&)
            {
                thrown = true;
            }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
            passed = passed && thrown                        &&
                     (a == "this text is to stay as it is")  &&
                     (a.get_allocator() == go(&first));
#else
            // below C++11 no allocator goes with an assignment
            passed = passed && (!thrown) && (a == long_text);
#endif
        }

        passed = passed && (first.given == 0) && (second.given == 0);
        passed = passed && (!first.wrong) && (!second.wrong);

        // a part of a text that begins past its end
        text c("as it was");
        bool past = false;

        try
        {
            c.append("four", 5u, 1u);
        }
        catch (const std::out_of_range&)
        {
            past = true;
        }

        passed = passed && past && (c == "as it was");
#endif

        return passed;
    }

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // is_deduced
    //   trait: whether a string can be deduced from these arguments: not here.
    template<typename Void,
             typename... Args>
    struct is_deduced
        : re_std::false_type
    {};

    // is_deduced<void_t<...>, Args...>
    //   trait: it can.
    template<typename... Args>
    struct is_deduced
    <
        re_std::void_t<decltype(
            re_std::basic_string(re_std::declval<Args>()...))>,
        Args...
    >
        : re_std::true_type
    {};

    // no string is made with what is no allocator
    typedef re_std::allocator<char> plain_allocator;
    static_assert(is_deduced<void, const char*, plain_allocator>::value,
                  "a text and an allocator");
    static_assert(!is_deduced<void, const char*, ledger>::value,
                  "a text and something else");
    static_assert(!is_deduced<void, unsigned, char, ledger>::value,
                  "a count, a character and something else");
    static_assert(!is_deduced<void, char*, char*, ledger>::value,
                  "two iterators and something else");

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Makes strings, short and long, in a constant expression.
     *
     * @return what they come to.
     */
    constexpr int computed()
    {
        re_std::string a("a constant expression");
        re_std::string b;

        for (const char character : a)
        {
            b.push_back(character);
        }

        b.insert(2u, b).replace(0u, 4u, b.data() + 5, 9u);
        swap(a, b);
        a.erase(10u).shrink_to_fit();
        b += re_std::to_string(re_std::stoi(re_std::string("41")) + 1);

        return static_cast<int>(a.size() + b.size() + b.find("42"));
    }

    static_assert(computed() == (10 + 23 + 21),
                  "strings may be used in a constant expression");

    // short_text
    //   constant: a string that is one.
    constexpr re_std::string short_text = "short";

    static_assert( ( (short_text.size() == 5u)  &&
                     (short_text == "short")    &&
                     (short_text.ends_with("ort")) ),
                  "and a short one may be a constant");

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Reports a test.
     *
     * @param[in] _name    its name.
     * @param[in] _passed  whether it passed.
     * @return 1 if it failed, 0 if not.
     */
    int report(
        const char* _name,
        bool        _passed
    )
    {
        std::printf("%-22s %s\n", _name, _passed ? "passed" : "FAILED");

        return _passed ? 0 : 1;
    }
}

int main()
{
    int failed = 0;

    failed += report("construction", construction());
    failed += report("assignment", assignment());
    failed += report("iterators", iterators());
    failed += report("room", room());
    failed += report("characters", characters());
    failed += report("replacing", replacing());
    failed += report("own_characters", own_characters());
    failed += report("insertion_and_erasure", insertion_and_erasure());
    failed += report("searches", searches());
    failed += report("comparison", comparison());
    failed += report("concatenation", concatenation());
    failed += report("numbers", numbers());
    failed += report("streams", streams());
    failed += report("hash_and_views", hash_and_views());
    failed += report("allocators", allocators());
    failed += report("refusals", refusals());

    return failed;
}
