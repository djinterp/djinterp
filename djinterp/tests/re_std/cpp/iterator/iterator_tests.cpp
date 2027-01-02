/*******************************************************************************
* djinterp [re_std]                                           iterator_tests.cpp
*
*   re_std's <iterator>: the traits of what is no ordinary iterator; the
* iterators that insert, and those of std's streams and of re_std's stream
* buffers; the adaptors that go backwards, move, count, end where another type
* says and give nothing that can be changed; ranges::advance and its kin;
* iter_move and iter_swap for a proxy of one's own; which kind of iterator each
* one is, and, from C++20 on, that std's concepts and std's ranges algorithms
* see them so; and that begin and the rest throw nothing they need not.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/iterator/iterator_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <algorithm>  // std::copy, std::equal, std::sort ...
#include <cstddef>    // std::ptrdiff_t, std::size_t
#include <iterator>   // std::iterator_traits, std's concepts
#include <list>       // std::list
#include <numeric>    // std::accumulate
#include <sstream>    // std::istringstream, std::ostringstream
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/iterator/iterator"  // the module
#include "../../../../inc/re_std/cpp/vector/vector"      // vector

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <forward_list>  // std::forward_list
    #include <memory>        // std::unique_ptr
    #include <type_traits>   // std::is_same
    // re_std
    #include "../../../../inc/re_std/cpp/streambuf/streambuf"  // streambuf
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    /*
    is_same_type
      Whether two types are one, at every level.
    */
    template<typename Left,
             typename Right>
    struct is_same_type
    {
        static const bool value = false;
    };

    template<typename Type>
    struct is_same_type<Type, Type>
    {
        static const bool value = true;
    };

    /*
    tests_iterator_traits
      A pointer to const and to volatile is an iterator, whose values are
    neither.
    */
    bool
    tests_iterator_traits()
    {
        typedef re_std::iterator_traits<const int*>    constant;
        typedef re_std::iterator_traits<volatile int*> changing;

        D_TEST_REQUIRE( (is_same_type<constant::value_type, int>::value)  &&
                        (is_same_type<changing::value_type, int>::value)  &&
                        (is_same_type<changing::reference,
                                      volatile int&>::value) );
        D_TEST_REQUIRE( (is_same_type<
            re_std::iterator_traits<std::list<char>::iterator>::value_type,
            char>::value) );

        return true;
    }

    /*
    tests_iterator_inserted
      What is assigned to an insert iterator goes into its container, in std's
    algorithms, for std's containers and re_std's.
    */
    bool
    tests_iterator_inserted()
    {
        const int           numbers[3] = { 1, 2, 3 };
        std::list<int>      chain;
        re_std::vector<int> row;

        std::copy(numbers, numbers + 3, re_std::front_inserter(chain));
        std::copy(numbers, numbers + 3, re_std::back_inserter(row));
        D_TEST_REQUIRE( (chain.size() == 3)   &&
                        (chain.front() == 3)  &&
                        (chain.back() == 1) );
        D_TEST_REQUIRE( (row.size() == 3) &&
                        (std::equal(row.begin(), row.end(), numbers)) );

        std::copy(numbers, numbers + 2,
                  re_std::inserter(row, row.begin() + 1));

        const int wanted[5] = { 1, 1, 2, 2, 3 };

        D_TEST_REQUIRE( (row.size() == 5) &&
                        (std::equal(row.begin(), row.end(), wanted)) );

        return true;
    }

    /*
    tests_iterator_streams
      A stream's values as a range, read to the end or to the first that is
    none, and values written with a text after each.
    */
    bool
    tests_iterator_streams()
    {
        typedef re_std::istream_iterator<int> reader;

        std::istringstream     text("3 4 5 end");
        const std::vector<int> numbers((reader(text)), reader());

        D_TEST_REQUIRE( (numbers.size() == 3) && (numbers[2] == 5) );
        D_TEST_REQUIRE(reader(text) == reader());

        std::istringstream   more("7 8");
        reader               first(more);
        const reader         second = first;

        D_TEST_REQUIRE( (*first == 7) && (first == second) );
        ++first;
        D_TEST_REQUIRE( (*first == 8) && (*second == 7) );
        first++;
        D_TEST_REQUIRE(first == reader());
        D_TEST_REQUIRE(first != second);

        std::ostringstream out;

        std::copy(numbers.begin(), numbers.end(),
                  re_std::ostream_iterator<int>(out, ", "));
        D_TEST_REQUIRE(out.str() == "3, 4, 5, ");

        return true;
    }

    /*
    tests_iterator_buffers
      A stream's characters, blanks included, read and written without the
    stream's formats.
    */
    bool
    tests_iterator_buffers()
    {
        typedef re_std::istreambuf_iterator<char> reader;

        std::istringstream text("a b\nc");
        std::ostringstream out;
        const std::string  whole((reader(text)), reader());

        D_TEST_REQUIRE(whole == "a b\nc");
        D_TEST_REQUIRE(
            !std::copy(whole.begin(), whole.end(),
                       re_std::ostreambuf_iterator<char>(out)).failed());
        D_TEST_REQUIRE(out.str() == whole);
        D_TEST_REQUIRE(reader(text).equal(reader()));

        return true;
    }

    /*
    tests_iterator_backwards
      A reverse_iterator goes as far as a random access iterator does, and
    compares the other way round.
    */
    bool
    tests_iterator_backwards()
    {
        typedef re_std::reverse_iterator<const int*> reversed;

        const int      numbers[4] = { 1, 2, 3, 4 };
        const reversed first(numbers + 4);
        const reversed last(numbers);

        D_TEST_REQUIRE( (last - first == 4)  &&
                        (first < last)       &&
                        (*(first + 1) == 3)  &&
                        (first[3] == 1)      &&
                        ((1 + first).base() == numbers + 3) );

        std::vector<int> back(first, last);

        std::sort(re_std::reverse_iterator<std::vector<int>::iterator>(
                      back.end()),
                  re_std::reverse_iterator<std::vector<int>::iterator>(
                      back.begin()));
        D_TEST_REQUIRE( (back[0] == 4) && (back[3] == 1) );

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // text_end
    //   struct: the end of a text, at its 0.
    struct text_end
    {
        friend
        constexpr bool
        operator==(
            const char* _place,
            text_end
        )
        {
            return (*_place == '\0');
        }

        friend
        constexpr bool
        operator==(
            text_end,
            const char* _place
        )
        {
            return (*_place == '\0');
        }

        friend
        constexpr bool
        operator!=(
            const char* _place,
            text_end
        )
        {
            return (*_place != '\0');
        }

        friend
        constexpr bool
        operator!=(
            text_end,
            const char* _place
        )
        {
            return (*_place != '\0');
        }
    };

    // room
    //   class: a stream buffer of re_std's own, on an array.
    class room
        : public re_std::streambuf
    {
    public:
        room()
        {
            setp(m_text,
                 m_text + 8);
            setg(m_text,
                 m_text,
                 m_text + 8);
        }

    private:
        char m_text[8];
    };

    /*
    tests_iterator_own_buffers
      The same iterators on a stream buffer of re_std's own.
    */
    bool
    tests_iterator_own_buffers()
    {
        typedef re_std::char_traits<char>                 traits;
        typedef re_std::istreambuf_iterator<char, traits> reader;
        typedef re_std::ostreambuf_iterator<char, traits> writer;

        const char text[] = "eight...";
        room       buffer;

        D_TEST_REQUIRE(!std::copy(text, text + 8, writer(&buffer)).failed());
        D_TEST_REQUIRE(std::string(reader(&buffer), reader()) == text);
        D_TEST_REQUIRE(std::copy(text, text + 1, writer(&buffer)).failed());

        return true;
    }

    /*
    tests_iterator_moved
      A move_iterator gives what may be taken away, up to a sentinel that is
    one of its own.
    */
    bool
    tests_iterator_moved()
    {
        std::string words[3] = { "one, which is longer than its room",
                                 "two, which is longer than its room",
                                 "" };

        const re_std::move_iterator<std::string*> first(words);
        const re_std::move_iterator<std::string*> last(words + 2);
        const std::vector<std::string>            taken(first, last);

        D_TEST_REQUIRE( (taken[1][0] == 't') && (words[1].empty()) );
        D_TEST_REQUIRE( (last - first == 2) && (first < last) );

        const re_std::move_sentinel<std::string*> end(words + 2);

        D_TEST_REQUIRE( (first != end) && (last == end) && (end - first == 2) );

        return true;
    }

    /*
    tests_iterator_counted
      A counted_iterator ends after so many, in a list too, and compares by
    what is left.
    */
    bool
    tests_iterator_counted()
    {
        typedef re_std::counted_iterator<std::list<int>::iterator> counted;

        std::list<int> chain = { 1, 2, 3, 4, 5 };
        counted        place(chain.begin(), 3);
        int            sum = 0;

        for (; place != re_std::default_sentinel; ++place)
        {
            sum += *place;
        }

        D_TEST_REQUIRE( (sum == 6) && (place.count() == 0) &&
                        (*place.base() == 4) );
        D_TEST_REQUIRE( (re_std::default_sentinel -
                         counted(chain.begin(), 3)) == 3 );

        int                                  numbers[4] = { 4, 3, 2, 1 };
        const re_std::counted_iterator<int*> first(numbers, 4);

        D_TEST_REQUIRE( (first < first + 1)         &&
                        ((first + 3) - first == 3)  &&
                        (first[2] == 2) );

        return true;
    }

    /*
    tests_iterator_common
      A common_iterator is an iterator or its end in one type, for an algorithm
    that asks for two of one.
    */
    bool
    tests_iterator_common()
    {
        typedef re_std::common_iterator<const char*, text_end> common;

        const common first("four");
        const common last((text_end()));

        D_TEST_REQUIRE( ("four" != text_end()) && (text_end() != "four") &&
                        ("" == text_end())     && (text_end() == "") );
        D_TEST_REQUIRE(std::distance(first, last) == 4);
        D_TEST_REQUIRE(std::string(first, last) == "four");
        D_TEST_REQUIRE( (first != last) && (last == common(text_end())) );

        // assigned across the two, and back
        common place = last;

        place = first;
        D_TEST_REQUIRE(*place == 'f');
        place = last;
        D_TEST_REQUIRE(place == last);

        return true;
    }

    /*
    tests_iterator_constant
      A basic_const_iterator refers to nothing that can be changed; what is
    constant already stays what it is.
    */
    bool
    tests_iterator_constant()
    {
        typedef re_std::vector<int>::iterator        changing;
        typedef re_std::const_iterator<changing>     constant;

        re_std::vector<int> row(3, 5);
        constant            place(row.begin());

        D_TEST_REQUIRE( (std::is_same<decltype(*place), const int&>::value) &&
                        (std::is_same<re_std::const_iterator<const int*>,
                                      const int*>::value) );
        row[0] = 6;
        D_TEST_REQUIRE( (*place == 6)                       &&
                        (place + 3 == constant(row.end()))  &&
                        (place < row.end())                 &&
                        (row.begin() <= place)              &&
                        (row.end() - place == 3) );

        return true;
    }

    /*
    tests_iterator_operations
      ranges::advance stops at a bound and gives what is left; distance counts
    where it cannot subtract; next and prev go from a copy.
    */
    bool
    tests_iterator_operations()
    {
        std::list<int>           chain = { 1, 2, 3 };
        std::list<int>::iterator place = chain.begin();
        const char*              text  = "four";

        D_TEST_REQUIRE( (re_std::ranges::advance(place, 5, chain.end()) == 2) &&
                        (place == chain.end()) );
        D_TEST_REQUIRE( (re_std::ranges::advance(place, -4,
                                                 chain.begin()) == -1) &&
                        (place == chain.begin()) );
        D_TEST_REQUIRE( (re_std::ranges::distance(chain) == 3)             &&
                        (re_std::ranges::distance(text, text_end()) == 4)  &&
                        (*re_std::ranges::next(place, 2) == 3)             &&
                        (*re_std::ranges::prev(chain.end()) == 3)          &&
                        (*re_std::ranges::next(text, text_end()) == '\0') );

        return true;
    }

    // slot
    //   struct: an iterator over places of an array whose reference is a proxy
    // of its own, moved and exchanged by functions of its own.
    struct slot
    {
        int* place;
        int* uses;

        int
        operator*() const
        {
            return *place;
        }

        friend
        int&&
        iter_move(
            const slot& _slot
        )
        {
            ++*_slot.uses;

            return static_cast<int&&>(*_slot.place);
        }

        friend
        void
        iter_swap(
            const slot& _left,
            const slot& _right
        )
        {
            const int kept = *_left.place;

            *_left.place  = *_right.place;
            *_right.place = kept;
            *_left.uses  += 10;

            return;
        }
    };

    /*
    tests_iterator_proxies
      ranges::iter_move and ranges::iter_swap take the functions that an
    iterator has, and else go by its values.
    */
    bool
    tests_iterator_proxies()
    {
        int        numbers[2] = { 1, 2 };
        int        uses       = 0;
        const slot left       = { &numbers[0], &uses };
        const slot right      = { &numbers[1], &uses };

        D_TEST_REQUIRE( (re_std::ranges::iter_move(left) == 1) && (uses == 1) );
        re_std::ranges::iter_swap(left, right);
        D_TEST_REQUIRE( (numbers[0] == 2) && (uses == 11) );
        re_std::ranges::iter_swap(&numbers[0], &numbers[1]);
        D_TEST_REQUIRE( (numbers[0] == 1) && (uses == 11) );

        std::unique_ptr<int>  owners[2];

        owners[0].reset(new int(3));
        re_std::ranges::iter_swap(&owners[0], &owners[1]);
        D_TEST_REQUIRE( (!owners[0]) && (*owners[1] == 3) );

        return true;
    }

    // is_kind
    //   trait: whether Iterator is of the kind Tag, and of none beyond it.
    template<typename Iterator,
             typename Tag>
    struct is_kind
        : std::is_same<
              typename re_std::iterator_traits<Iterator>::iterator_category,
              Tag>
    {};

    /*
    tests_iterator_kinds
      An adaptor is of the kind of what it adapts, as far as it can be.
    */
    bool
    tests_iterator_kinds()
    {
        typedef std::list<int>::iterator          chained;
        typedef std::forward_list<int>::iterator  linked;
        typedef re_std::bidirectional_iterator_tag  both_ways;
        typedef re_std::forward_iterator_tag        one_way;
        typedef re_std::random_access_iterator_tag  anywhere;

        D_TEST_REQUIRE(
            (is_kind<re_std::reverse_iterator<chained>, both_ways>::value)  &&
            (is_kind<re_std::reverse_iterator<int*>, anywhere>::value)      &&
            (is_kind<re_std::counted_iterator<linked>, one_way>::value)     &&
            (is_kind<re_std::const_iterator<chained>, both_ways>::value)    &&
            (is_kind<re_std::istreambuf_iterator<char>,
                     re_std::input_iterator_tag>::value)                    &&
            (is_kind<re_std::ostream_iterator<int>,
                     re_std::output_iterator_tag>::value) );

        return true;
    }

    // may_throw
    //   struct: a container whose begin says nothing, and whose size throws
    // nothing.
    struct may_throw
    {
        const int*
        begin() const
        {
            return nullptr;
        }

        const int*
        end() const noexcept
        {
            return nullptr;
        }

        std::size_t
        size() const noexcept
        {
            return 0;
        }
    };

    /*
    tests_iterator_access
      begin, size and the rest are noexcept where what they call is.
    */
    bool
    tests_iterator_access()
    {
        const may_throw empty = may_throw();
        int             numbers[2] = { 1, 2 };

        D_TEST_REQUIRE( (!noexcept(re_std::begin(empty)))    &&
                        (noexcept(re_std::end(empty)))       &&
                        (noexcept(re_std::size(empty)))      &&
                        (noexcept(re_std::ssize(empty)))     &&
                        (noexcept(re_std::begin(numbers)))   &&
                        (noexcept(re_std::rbegin(numbers)))  &&
                        (noexcept(re_std::data(numbers))) );
        D_TEST_REQUIRE( (re_std::begin(empty) == re_std::end(empty)) &&
                        (re_std::ssize(empty) == 0) );

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // what std's concepts say of re_std's iterators
    typedef std::list<int>::iterator chained_place;

    static_assert(std::contiguous_iterator<
        re_std::const_iterator<re_std::vector<int>::iterator> >);
    static_assert(std::contiguous_iterator<re_std::counted_iterator<int*> >);
    static_assert(std::random_access_iterator<re_std::reverse_iterator<int*> >);
    static_assert(std::random_access_iterator<re_std::move_iterator<int*> >);
    static_assert(std::bidirectional_iterator<
        re_std::counted_iterator<chained_place> >);
    static_assert(std::forward_iterator<
        re_std::common_iterator<const char*, text_end> >);
    static_assert(std::input_iterator<re_std::istream_iterator<int> >);
    static_assert(std::output_iterator<
        re_std::back_insert_iterator<std::vector<int> >, int>);
    static_assert(std::sentinel_for<re_std::default_sentinel_t,
                                    re_std::counted_iterator<int*> >);
    static_assert(std::sized_sentinel_for<re_std::default_sentinel_t,
                                          re_std::counted_iterator<int*> >);

    // and what re_std's say
    static_assert(re_std::contiguous_iterator<int*>);
    static_assert(re_std::contiguous_iterator<std::vector<int>::iterator>);
    static_assert(!re_std::random_access_iterator<chained_place>);
    static_assert(re_std::bidirectional_iterator<
        re_std::reverse_iterator<chained_place> >);
    static_assert(re_std::sortable<int*>);
    static_assert(!re_std::sortable<const int*>);
    static_assert(re_std::indirectly_copyable<const int*, long*>);
    static_assert(re_std::permutable<std::unique_ptr<int>*>);

    /*
    count_to_end
      A text's length, by a common_iterator, in a constant expression.
    */
    constexpr
    int
    count_to_end(
        const char* _text
    )
    {
        typedef re_std::common_iterator<const char*, text_end> common;

        int       count = 0;
        common    place(_text);

        for (const common last{ text_end() }; place != last; ++place)
        {
            ++count;
        }

        return count;
    }

    static_assert(count_to_end("seven77") == 7);

    /*
    tests_iterator_in_std
      re_std's adaptors in std's ranges algorithms.
    */
    bool
    tests_iterator_in_std()
    {
        const re_std::vector<int> row = { 3, 1, 2 };
        std::vector<int>          out;

        std::ranges::copy(re_std::counted_iterator(row.begin(), 2),
                          re_std::default_sentinel,
                          re_std::back_inserter(out));
        D_TEST_REQUIRE( (out.size() == 2) && (out[1] == 1) );

        std::ranges::sort(re_std::reverse_iterator(out.end()),
                          re_std::reverse_iterator(out.begin()));
        D_TEST_REQUIRE( (out[0] == 3) && (out[1] == 1) );

        std::unique_ptr<int> from[2] = { std::make_unique<int>(4), nullptr };
        std::unique_ptr<int> into[2];

        std::ranges::copy(re_std::move_iterator(from),
                          re_std::move_sentinel(from + 2),
                          into);
        D_TEST_REQUIRE( (*into[0] == 4) && (!from[0]) );

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_iterator_traits, "traits of a pointer"),
        D_TEST_CASE(tests_iterator_inserted, "insert iterators"),
        D_TEST_CASE(tests_iterator_streams, "values of a stream"),
        D_TEST_CASE(tests_iterator_buffers, "characters of a stream"),
        D_TEST_CASE(tests_iterator_backwards, "backwards")
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        D_TEST_CASE(tests_iterator_own_buffers, "re_std's own buffers"),
        D_TEST_CASE(tests_iterator_moved, "moving"),
        D_TEST_CASE(tests_iterator_counted, "counted"),
        D_TEST_CASE(tests_iterator_common, "an iterator or its end"),
        D_TEST_CASE(tests_iterator_constant, "constant"),
        D_TEST_CASE(tests_iterator_operations, "advance and its kin"),
        D_TEST_CASE(tests_iterator_proxies, "iter_move and iter_swap"),
        D_TEST_CASE(tests_iterator_kinds, "which kind each one is"),
        D_TEST_CASE(tests_iterator_access, "begin and the rest")
    #endif
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        ,
        D_TEST_CASE(tests_iterator_in_std, "in std's ranges algorithms")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "iterator",
          "iterators, their adaptors and their traits",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "iterator",
        "iterators, their adaptors and their traits",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's iterator",
                              modules,
                              1);
}
