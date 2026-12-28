/*******************************************************************************
* djinterp [re_std]                                        string_view_tests.cpp
*
*   re_std::basic_string_view against std's: every member that searches,
* compares, cuts and copies, over random texts with a null and a high byte in
* them, for the narrow and the wide characters; and what a view is made of
* besides a string.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/re_std/cpp/string_view/string_view_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <algorithm>    // std::min
#include <list>         // std::list
#include <random>       // std::mt19937
#include <stdexcept>    // std::out_of_range
#include <string>       // std::basic_string, std::char_traits
#include <string_view>  // std::basic_string_view
#include <type_traits>  // std::is_constructible, is_convertible
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/array/array_umbrella"     // re_std::array
#include "../../../../inc/re_std/cpp/string/string"            // re_std::string
#include "../../../../inc/re_std/cpp/string_view/string_view"  // tested here
#include "../../../../inc/re_std/cpp/vector/vector"            // re_std::vector


NS_DJINTERP
NS_TESTING

namespace
{
    using record = std::vector<long>;

    long sign(
        int _x
    )
    {
        return (_x > 0) - (_x < 0);
    }

    // where
    //   function: calls what may be out of range, and records that it was.
    template<typename Call>
    void where(
        record&     _out,
        const Call& _call
    )
    {
        try
        {
            _call();
        }
        catch (const std::out_of_range&)
        {
            _out.push_back(-1000);
        }

        return;
    }

    template<typename View>
    record script(
        unsigned _seed
    )
    {
        using character = typename View::value_type;
        using text      = std::basic_string<character>;

        std::mt19937 random(_seed);
        const auto   letter = [&random]
        {
            const int letters[] = { 'a', 'b', 0, 0x7F, 'z' };

            return static_cast<character>(letters[random() % 5u]);
        };
        const auto   some = [&random, &letter](unsigned _most)
        {
            text out;
            for (unsigned n = random() % _most; n != 0u; --n)
            {
                out.push_back(letter());
            }

            return out;
        };

        record out;
        const auto put = [&out](auto _value)
        {
            out.push_back(static_cast<long>(_value));
        };
        for (int round = 0; round < 40; ++round)
        {
            const text        a  = some(12u);
            const text        b  = some(5u);
            const View        x(a.data(), a.size());
            const View        y(b.data(), b.size());
            const character   c  = letter();
            const std::size_t at = ((random() % 9u) == 0u) ? View::npos
                                                           : (random() % 15u);
            const std::size_t n  = ((random() % 9u) == 0u) ? View::npos
                                                           : (random() % 8u);
            const std::size_t m  = (std::min)(n, b.size());

            put(x.find(y));                    put(x.find(y, at));
            put(x.rfind(y));                   put(x.rfind(y, at));
            put(x.find(c));                    put(x.find(c, at));
            put(x.rfind(c));                   put(x.rfind(c, at));
            put(x.find_first_of(y, at));       put(x.find_last_of(y, at));
            put(x.find_first_not_of(y, at));   put(x.find_last_not_of(y, at));
            put(x.find_first_of(c, at));       put(x.find_last_of(c, at));
            put(x.find_first_not_of(c, at));   put(x.find_last_not_of(c, at));
            put(x.find(b.data(), at, m));      put(x.rfind(b.c_str(), at));
            put(x.find_first_of(b.c_str()));
            put(x.find_last_not_of(b.data(), at, m));

            put(sign(x.compare(y)));           put(sign(x.compare(b.c_str())));
            put(x == y);                       put(x != y);
            put(x < y);                        put(x <= y);
            put(x > y);                        put(x >= y);

            where(out, [&]
            {
                const View part = x.substr(at, n);
                put(part.size());
                for (character each : part)
                {
                    put(each);
                }
            });
            where(out, [&] { put(sign(x.compare(at, n, y))); });
            where(out, [&] { put(sign(x.compare(at, n, y, m, n))); });
            where(out, [&] { put(x.at(at)); });
            where(out, [&]
            {
                character copied[16] = {};
                put(x.copy(copied, (std::min)(n, std::size_t(16)), at));
                put(copied[0]);
            });

            View cut = x;
            cut.remove_prefix(random() % (cut.size() + 1u));
            cut.remove_suffix(random() % (cut.size() + 1u));
            for (auto it = cut.rbegin(); it != cut.rend(); ++it)
            {
                put(*it);
            }
            if (!cut.empty())
            {
                put(cut.front());
                put(cut.back());
            }
            View other = y;
            cut.swap(other);
            put(cut == y);

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
            put(x.starts_with(y));             put(x.ends_with(y));
            put(x.starts_with(c));             put(x.ends_with(c));
            put((x <=> y) < 0);                put((x <=> y) > 0);
#endif
#if RE_STD_LANG_IS_CPP23_OR_HIGHER
            put(x.contains(y));                put(x.contains(c));
#endif
        }

        return out;
    }

    // same
    //   function: whether re_std's view and std's record the same, over std's
    // traits and over re_std's own.
    template<typename Char>
    bool same(
        unsigned _seed
    )
    {
        const record wanted = script<std::basic_string_view<Char> >(_seed);

        return ( (script<re_std::basic_string_view<
                      Char, std::char_traits<Char> > >(_seed) == wanted) &&
                 (script<re_std::basic_string_view<Char> >(_seed) == wanted) );
    }

    bool tests_string_view_scripts()
    {
        for (unsigned seed = 0u; seed < 300u; ++seed)
        {
            D_TEST_REQUIRE(same<char>(seed));
            D_TEST_REQUIRE(same<wchar_t>(seed));
            D_TEST_REQUIRE(same<char16_t>(seed));
            D_TEST_REQUIRE(same<char32_t>(seed));
        }

        return true;
    }

    bool tests_string_view_hash()
    {
        const std::string                      text("the same");
        const re_std::hash<re_std::string_view> hash;
        D_TEST_REQUIRE(hash(re_std::string_view("the same")) ==
                       hash(re_std::string_view(text.data(), text.size())));
        D_TEST_REQUIRE(hash(re_std::string_view("the same")) !=
                       hash(re_std::string_view("the other")));

        return true;
    }

    // converting
    //   fixture: a range of letters that says itself what a view of it is.
    struct converting
    {
        const char* text;

        const char*
        begin() const
        {
            return text;
        }

        const char*
        end() const
        {
            return text + 3;
        }

        operator re_std::string_view() const
        {
            return re_std::string_view("its own");
        }
    };

    // of iterators and of ranges, whose letters lie side by side
    bool tests_string_view_ranges()
    {
        using re_std::string_view;

        const std::vector<char>       v = { 'a', 'b', 'c' };
        const re_std::vector<char>    w(v.begin(), v.end());
        const re_std::array<char, 2>  a = {{ 'd', 'e' }};
        const re_std::string          s("a string");

        D_TEST_REQUIRE(string_view(v) == "abc");
        D_TEST_REQUIRE(string_view(w) == "abc");
        D_TEST_REQUIRE(string_view(a) == "de");
        D_TEST_REQUIRE(string_view(w.begin() + 1, w.end()) == "bc");
        D_TEST_REQUIRE(string_view(s.begin(), s.begin() + 1) == "a");
        D_TEST_REQUIRE(string_view(v.data(), v.data() + 2) == "ab");
        D_TEST_REQUIRE(string_view(converting{ "abc" }) == "its own");

        // by name alone, and of nothing whose letters lie apart, or are none
        D_TEST_REQUIRE((!std::is_convertible<const std::vector<char>&,
                                             string_view>::value));
        D_TEST_REQUIRE((!std::is_constructible<string_view,
                                               std::list<char>&>::value));
        D_TEST_REQUIRE((!std::is_constructible<string_view,
                                               std::vector<int>&>::value));
        D_TEST_REQUIRE((!std::is_constructible<string_view,
                                               std::vector<wchar_t>&>::value));

        // by the name of the template alone
        re_std::basic_string_view of_vector(v);
        re_std::basic_string_view of_wide(std::vector<wchar_t>(2u, L'x'));
        static_assert(std::is_same_v<decltype(of_vector), string_view>, "");
        static_assert(std::is_same_v<decltype(of_wide),
                                     re_std::wstring_view>, "");
        D_TEST_REQUIRE(of_vector.size() == 3u);

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_string_view_scripts,
                    "every member, on random texts"),
        D_TEST_CASE(tests_string_view_hash, "equal texts hash alike"),
        D_TEST_CASE(tests_string_view_ranges, "of iterators and of ranges")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "string_view",
          "re_std::basic_string_view against std's",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "string_view",
        "a view of a text, as std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std::basic_string_view",
                              modules,
                              1);
}
