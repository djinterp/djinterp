/*******************************************************************************
* djinterp [re_std]                                     vocabulary_tests_std.cpp
*
*   re_std's optional, variant and expected against std's: the same random
* script of assignments, swaps and reads run on three of each, with a value
* whose copies, assignments and constructor throw for some numbers. The values
* each step leaves are compared, and for optional and expected every
* construction, assignment and destruction on the way.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/re_std/cpp/vocabulary/vocabulary_tests_std.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <optional>  // std::optional
#include <random>    // std::mt19937
#include <string>    // std::string
#include <utility>   // std::move
#include <variant>   // std::variant
#include <vector>    // std::vector
#if __has_include(<expected>)
    #include <expected>  // std::expected
#endif
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/expected/expected_umbrella"
#include "../../../../inc/re_std/cpp/optional/optional"
#include "../../../../inc/re_std/cpp/variant/variant_umbrella"


NS_DJINTERP
NS_TESTING

namespace
{
    using record = std::vector<long>;

    // log
    //   variable: where the values write what happens to them, or null.
    record* log = nullptr;

    void event(
        long _what,
        int  _number
    )
    {
        if (log != nullptr)
        {
            log->push_back(_what + _number);
        }

        return;
    }

    // tracked
    //   fixture: a number that records what is done to it, whose constructor
    // throws for 13, copy for 7 and copy assignment for 8.
    struct tracked
    {
        int number;

        tracked(
            int _number,
            int _tenths = 0
        )
            : number(_number + _tenths * 100)
        {
            if (_number == 13)
            {
                throw 13;
            }
            event(1000, number);
        }

        tracked(
            const tracked& _other
        )
            : number(_other.number)
        {
            if (number == 7)
            {
                throw 7;
            }
            event(2000, number);
        }

        // not noexcept: the way std takes for such a type is the one to test
        tracked(
            tracked&& _other
        ) noexcept(false)
            : number(_other.number)
        {
            _other.number = -1;
            event(3000, number);
        }

        tracked& operator=(
            const tracked& _other
        )
        {
            if (_other.number == 8)
            {
                throw 8;
            }
            number = _other.number;
            event(4000, number);

            return *this;
        }

        tracked& operator=(
            tracked&& _other
        )
        {
            number = _other.number;
            _other.number = -1;
            event(5000, number);

            return *this;
        }

        ~tracked()
        {
            event(6000, number);
        }

        friend bool operator==(const tracked& _a, const tracked& _b)
        {
            return _a.number == _b.number;
        }
        friend bool operator!=(const tracked& _a, const tracked& _b)
        {
            return _a.number != _b.number;
        }
        friend bool operator<(const tracked& _a, const tracked& _b)
        {
            return _a.number < _b.number;
        }
        friend bool operator<=(const tracked& _a, const tracked& _b)
        {
            return _a.number <= _b.number;
        }
        friend bool operator>(const tracked& _a, const tracked& _b)
        {
            return _a.number > _b.number;
        }
        friend bool operator>=(const tracked& _a, const tracked& _b)
        {
            return _a.number >= _b.number;
        }
    };

    // comparisons
    //   function: the six of them.
    template<typename Left,
             typename Right>
    void comparisons(
        record&      _out,
        const Left&  _a,
        const Right& _b
    )
    {
        _out.push_back(_a == _b);
        _out.push_back(_a != _b);
        _out.push_back(_a < _b);
        _out.push_back(_a <= _b);
        _out.push_back(_a > _b);
        _out.push_back(_a >= _b);

        return;
    }

    struct ours
    {
        template<typename Type>
        using optional = re_std::optional<Type>;
        template<typename... Types>
        using variant = re_std::variant<Types...>;
        template<typename Type>
        using by_type = re_std::in_place_type_t<Type>;
        using bad_optional = re_std::bad_optional_access;
        using bad_variant  = re_std::bad_variant_access;
        static constexpr auto none = re_std::nullopt;

        template<std::size_t I, typename Variant>
        static decltype(auto) get(Variant& _v) { return re_std::get<I>(_v); }
        template<std::size_t I, typename Variant>
        static auto get_if(Variant* _v) { return re_std::get_if<I>(_v); }
        template<typename Visitor, typename... Variants>
        static long visit(const Visitor& _visitor, Variants&... _v)
        {
            return re_std::visit(_visitor, _v...);
        }
#if defined(__cpp_lib_expected)
        using expected   = re_std::expected<tracked, std::string>;
        using unexpected = re_std::unexpected<std::string>;
        using bad_expected = re_std::bad_expected_access<std::string>;
#endif
    };

    struct theirs
    {
        template<typename Type>
        using optional = std::optional<Type>;
        template<typename... Types>
        using variant = std::variant<Types...>;
        template<typename Type>
        using by_type = std::in_place_type_t<Type>;
        using bad_optional = std::bad_optional_access;
        using bad_variant  = std::bad_variant_access;
        static constexpr auto none = std::nullopt;

        template<std::size_t I, typename Variant>
        static decltype(auto) get(Variant& _v) { return std::get<I>(_v); }
        template<std::size_t I, typename Variant>
        static auto get_if(Variant* _v) { return std::get_if<I>(_v); }
        template<typename Visitor, typename... Variants>
        static long visit(const Visitor& _visitor, Variants&... _v)
        {
            return std::visit(_visitor, _v...);
        }
#if defined(__cpp_lib_expected)
        using expected   = std::expected<tracked, std::string>;
        using unexpected = std::unexpected<std::string>;
        using bad_expected = std::bad_expected_access<std::string>;
#endif
    };

    constexpr int STEPS = 40;

    template<typename Library>
    record optional_script(
        unsigned _seed
    )
    {
        using optional = typename Library::template optional<tracked>;
        using plain    = typename Library::template optional<int>;

        std::mt19937 random(_seed);
        record       out;
        log = &out;
        {
            optional a;
            optional b(3);
            optional c(b);
            optional* const all[] = { &a, &b, &c };
            for (int step = 0; step < STEPS; ++step)
            {
                optional& x = *all[random() % 3u];
                optional& y = *all[random() % 3u];
                const int n = static_cast<int>(random() % 15u);
                try
                {
                    switch (random() % 16u)
                    {
                        case 0u:  { x = y; break; }
                        case 1u:  { if (&x != &y) { x = std::move(y); } break; }
                        case 2u:  { x = Library::none; break; }
                        case 3u:  { x.reset(); break; }
                        case 4u:  { x = n; break; }
                        case 5u:  { x.emplace(n, 2); break; }
                        case 6u:  { x.swap(y); break; }
                        case 7u:  { out.push_back(x.value().number); break; }
                        case 8u:
                        {
                            out.push_back(x.value_or(n).number);
                            break;
                        }
                        case 9u:  { comparisons(out, x, y); break; }
                        case 10u: { comparisons(out, x, tracked(n)); break; }
                        case 11u: { optional z(std::move(x)); x = y; break; }
                        case 12u: { const tracked t(n); x = t; break; }
                        case 13u: { x = plain(n); break; }
                        case 14u: { x = plain(); break; }
                        default:
                        {
                            out.push_back(x == Library::none);
                            out.push_back(
                                std::move(x).value_or(n).number);
                            break;
                        }
                    }
                }
                catch (int thrown)
                {
                    out.push_back(-100 - thrown);
                }
                catch (const typename Library::bad_optional&)
                {
                    out.push_back(-200);
                }
                out.push_back(x.has_value() ? x->number : -300);
            }
        }
        log = nullptr;

        return out;
    }

    bool tests_optional_scripts()
    {
        for (unsigned seed = 0u; seed < 1500u; ++seed)
        {
            D_TEST_REQUIRE(optional_script<ours>(seed) ==
                           optional_script<theirs>(seed));
        }

        return true;
    }

#if defined(__cpp_lib_expected)

    template<typename Library>
    record expected_script(
        unsigned _seed
    )
    {
        using expected   = typename Library::expected;
        using unexpected = typename Library::unexpected;

        std::mt19937 random(_seed);
        record       out;
        log = &out;
        {
            expected a(1);
            expected b(3);
            expected c(unexpected("none"));
            expected* const all[] = { &a, &b, &c };
            for (int step = 0; step < STEPS; ++step)
            {
                expected& x = *all[random() % 3u];
                expected& y = *all[random() % 3u];
                const int n = static_cast<int>(random() % 15u);
                const std::string text(static_cast<std::size_t>(n), 'e');
                try
                {
                    switch (random() % 14u)
                    {
                        case 0u:  { x = y; break; }
                        case 1u:  { if (&x != &y) { x = std::move(y); } break; }
                        case 2u:  { x = n; break; }
                        case 3u:  { x = unexpected(text); break; }
                        case 4u:  { const tracked t(n); x = t; break; }
                        case 5u:  { out.push_back(x.value().number); break; }
                        case 6u:
                        {
                            out.push_back(x.value_or(n).number);
                            break;
                        }
                        case 7u:  { out.push_back(x == y); break; }
                        case 8u:  { x.swap(y); break; }
                        case 9u:  { expected z(std::move(x)); x = y; break; }
                        case 10u:
                        {
                            const auto z = x.transform(
                                [](tracked& _t) { return _t.number + 1; });
                            out.push_back(z.value_or(-4));
                            break;
                        }
                        case 11u:
                        {
                            const auto z = x.transform_error(
                                [](std::string& _e) { return _e.size(); });
                            out.push_back(z.has_value()
                                              ? -5
                                              : static_cast<long>(z.error()));
                            break;
                        }
                        case 12u:
                        {
                            x = x.or_else([](std::string& _e) -> expected
                            {
                                return static_cast<int>(_e.size()) + 20;
                            });
                            break;
                        }
                        default:
                        {
                            out.push_back(static_cast<long>(
                                x.error_or(text).size()));
                            break;
                        }
                    }
                }
                catch (int thrown)
                {
                    out.push_back(-100 - thrown);
                }
                catch (const typename Library::bad_expected& bad)
                {
                    out.push_back(-200 -
                                  static_cast<long>(bad.error().size()));
                }
                out.push_back(x.has_value()
                                  ? x->number
                                  : -300 - static_cast<long>(x.error().size()));
            }
        }
        log = nullptr;

        return out;
    }

    bool tests_expected_scripts()
    {
        for (unsigned seed = 0u; seed < 1500u; ++seed)
        {
            D_TEST_REQUIRE(expected_script<ours>(seed) ==
                           expected_script<theirs>(seed));
        }

        return true;
    }

#endif  // __cpp_lib_expected

    // measure
    //   fixture: a visitor of one alternative, and of two.
    struct measure
    {
        long operator()(int _x) const { return 2 * _x; }
        long operator()(const std::string& _s) const
        {
            return static_cast<long>(_s.size()) + 50;
        }
        long operator()(const tracked& _t) const { return _t.number + 100; }
        template<typename First,
                 typename Second>
        long operator()(const First& _a, const Second& _b) const
        {
            return (*this)(_a) * 1000 + (*this)(_b);
        }
    };

    template<typename Library>
    record variant_script(
        unsigned _seed
    )
    {
        using variant =
            typename Library::template variant<int, std::string, tracked>;

        std::mt19937 random(_seed);
        record       out;
        variant      a;
        variant      b(std::string("abc"));
        variant      c(tracked(3));
        variant* const all[] = { &a, &b, &c };
        for (int step = 0; step < STEPS; ++step)
        {
            variant&  x = *all[random() % 3u];
            variant&  y = *all[random() % 3u];
            const int n = static_cast<int>(random() % 15u);
            const std::string text(static_cast<std::size_t>(n), 'q');
            // std's own swap of a variant with nothing in it, in libstdc++ 14,
            // leaves what it held where it was
            const bool swaps = ( (x.valueless_by_exception()) ==
                                 (y.valueless_by_exception()) );
            try
            {
                switch (random() % 16u)
                {
                    case 0u:  { x = y; break; }
                    case 1u:  { if (&x != &y) { x = std::move(y); } break; }
                    case 2u:  { x = n; break; }
                    case 3u:  { x = text; break; }
                    case 4u:  { const tracked t(n); x = t; break; }
                    case 5u:  { x = tracked(n); break; }
                    case 6u:  { x.template emplace<2>(n); break; }
                    case 7u:  { x.template emplace<std::string>(text); break; }
                    case 8u:  { if (swaps) { x.swap(y); } break; }
                    case 9u:
                    {
                        out.push_back(Library::template get<0>(x));
                        break;
                    }
                    case 10u:
                    {
                        out.push_back(Library::template get<2>(x).number);
                        break;
                    }
                    case 11u:
                    {
                        out.push_back(Library::visit(measure(), x));
                        break;
                    }
                    case 12u:
                    {
                        out.push_back(Library::visit(measure(), x, y));
                        break;
                    }
                    case 13u: { comparisons(out, x, y); break; }
                    case 14u: { variant z(std::move(x)); x = y; break; }
                    default:
                    {
                        const variant made(
                            typename Library::template by_type<tracked>(), n);
                        const auto* found =
                            Library::template get_if<2>(&made);
                        out.push_back(found->number);
                        x = "text";
                        break;
                    }
                }
            }
            catch (int thrown)
            {
                out.push_back(-100 - thrown);
            }
            catch (const typename Library::bad_variant&)
            {
                out.push_back(-200);
            }
            out.push_back(x.valueless_by_exception()
                              ? -300
                              : static_cast<long>(x.index()));
        }

        return out;
    }

    bool tests_variant_scripts()
    {
        for (unsigned seed = 0u; seed < 1500u; ++seed)
        {
            D_TEST_REQUIRE(variant_script<ours>(seed) ==
                           variant_script<theirs>(seed));
        }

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
        D_TEST_CASE(tests_optional_scripts, "optional, step by step"),
#if defined(__cpp_lib_expected)
        D_TEST_CASE(tests_expected_scripts, "expected, step by step"),
#endif
        D_TEST_CASE(tests_variant_scripts, "variant, by what each step leaves")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "vocabulary",
          "random scripts, against std's",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "vocabulary",
        "optional, variant and expected, as std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's vocabulary types",
                              modules,
                              1);
}
