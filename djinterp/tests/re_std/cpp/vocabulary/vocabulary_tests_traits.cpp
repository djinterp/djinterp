/*******************************************************************************
* djinterp [re_std]                                  vocabulary_tests_traits.cpp
*
*   What re_std's optional, variant, expected, tuple and pair answer when they
* are asked what they can do, against std's: over eighty of them, of types that
* cannot be copied, moved or assigned, that throw, or that are made only by
* name, are each asked every type trait about themselves, and whether they can
* be made and assigned from thirteen other types.
*   Where re_std says no and std yes, a program picks a slower way; where it is
* the other way round, one that asks first and then does it doesn't compile. Each
* is so only in the ways that accepted() names, and in each re_std keeps to it.
*   std's side is libstdc++'s, from release 13. Another library answers some of
* these in its own way, and there the test is skipped.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/re_std/cpp/vocabulary/vocabulary_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <cstdio>       // std::printf
#include <memory>       // std::unique_ptr
#include <optional>     // std::optional
#include <string>       // std::string
#include <tuple>        // std::tuple
#include <type_traits>  // the questions
#include <utility>      // std::pair, std::declval
#include <variant>      // std::variant
#include <vector>       // std::vector
#if __has_include(<expected>)
    #include <expected>  // std::expected
#endif
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/expected/expected_umbrella"
#include "../../../../inc/re_std/cpp/optional/optional"
#include "../../../../inc/re_std/cpp/tuple/tuple"
#include "../../../../inc/re_std/cpp/utility/utility.hpp"
#include "../../../../inc/re_std/cpp/variant/variant_umbrella"


// D_TESTS_STD_IS_LIBSTDCXX_13
//   constant: whether std's answers are the ones this is about.
#if ( defined(_GLIBCXX_RELEASE) && (_GLIBCXX_RELEASE >= 13) )
    #define D_TESTS_STD_IS_LIBSTDCXX_13 1
#else
    #define D_TESTS_STD_IS_LIBSTDCXX_13 0
#endif

NS_DJINTERP
NS_TESTING

namespace
{
#if D_TESTS_STD_IS_LIBSTDCXX_13

    // the types they are made of: none is ever made, so that nothing here
    // needs a body

    // plain
    //   fixture: trivial in every way, and compared in none.
    struct plain
    {
        int number;
    };

    // equal_only
    //   fixture: a trivial type with ==.
    struct equal_only
    {
        int  number;
        bool operator==(const equal_only&) const;
    };

    // only_moved
    //   fixture: moved and not copied.
    struct only_moved
    {
        only_moved() = default;
        only_moved(const only_moved&) = delete;
        only_moved(only_moved&&) = default;
        only_moved& operator=(const only_moved&) = delete;
        only_moved& operator=(only_moved&&) = default;
    };

    // stays
    //   fixture: neither copied nor moved.
    struct stays
    {
        stays() = default;
        stays(const stays&) = delete;
        stays& operator=(const stays&) = delete;
    };

    // only_copied
    //   fixture: copied, by what may throw; moving it is copying it.
    struct only_copied
    {
        only_copied();
        only_copied(const only_copied&);
        only_copied& operator=(const only_copied&);
    };

    // throws
    //   fixture: every one of its members may throw.
    struct throws
    {
        throws();
        throws(const throws&);
        throws(throws&&);
        throws& operator=(const throws&);
        throws& operator=(throws&&);
    };

    // once
    //   fixture: copied and moved, and never assigned.
    struct once
    {
        once() = default;
        once(const once&) = default;
        once& operator=(const once&) = delete;
    };

    // named
    //   fixture: an int makes one only by name.
    struct named
    {
        explicit named(int);
    };

    // willing
    //   fixture: an int or a text makes one by itself.
    struct willing
    {
        willing(int);
        willing(const char*);
    };

    // destroyed
    //   fixture: its destructor does something.
    struct destroyed
    {
        ~destroyed();
    };

    // any_named, any_willing
    //   fixtures: anything at all makes one: only by name, or by itself.
    struct any_named
    {
        template<typename Type>
        explicit any_named(Type&&);
    };

    struct any_willing
    {
        template<typename Type>
        any_willing(Type&&);
    };

    // answer
    //   struct: one question on which the two differ.
    struct answer
    {
        std::string question;
        std::string of;
        bool        theirs;
        bool        ours;
    };

    // asked, differing
    //   variables: how many questions there were, and the ones answered
    // differently.
    std::size_t         asked = 0u;
    std::vector<answer> differing;

    void
    ask(
        const char*        _question,
        const std::string& _of,
        bool               _theirs,
        bool               _ours
    )
    {
        ++asked;

        if (_theirs != _ours)
        {
            differing.push_back({ _question, _of, _theirs, _ours });
        }

        return;
    }

    // equals, less, swaps
    //   traits: whether two of them can be compared so; whether a swap that
    // argument-dependent lookup finds takes two of them.
    template<typename Type,
             typename = void>
    struct equals : std::false_type {};

    template<typename Type>
    struct equals<Type, std::void_t<decltype(std::declval<const Type&>() ==
                                             std::declval<const Type&>())> >
        : std::true_type {};

    template<typename Type,
             typename = void>
    struct less : std::false_type {};

    template<typename Type>
    struct less<Type, std::void_t<decltype(std::declval<const Type&>() <
                                           std::declval<const Type&>())> >
        : std::true_type {};

    template<typename Type,
             typename = void>
    struct swaps : std::false_type {};

    template<typename Type>
    struct swaps<Type, std::void_t<decltype(swap(std::declval<Type&>(),
                                                 std::declval<Type&>()))> >
        : std::true_type {};

    // D_TESTS_ASK
    //   macro: asks both sides one of std's traits.
    #define D_TESTS_ASK(trait)                                                 \
        ask(#trait, _of, std::trait<Theirs>::value, std::trait<Ours>::value)

    /*
    about_itself
      Asks both sides everything about the type alone.
    */
    template<typename Theirs,
             typename Ours>
    void
    about_itself(
        const std::string& _of
    )
    {
        D_TESTS_ASK(is_default_constructible);
        D_TESTS_ASK(is_nothrow_default_constructible);
        D_TESTS_ASK(is_copy_constructible);
        D_TESTS_ASK(is_nothrow_copy_constructible);
        D_TESTS_ASK(is_trivially_copy_constructible);
        D_TESTS_ASK(is_move_constructible);
        D_TESTS_ASK(is_nothrow_move_constructible);
        D_TESTS_ASK(is_trivially_move_constructible);
        D_TESTS_ASK(is_copy_assignable);
        D_TESTS_ASK(is_nothrow_copy_assignable);
        D_TESTS_ASK(is_trivially_copy_assignable);
        D_TESTS_ASK(is_move_assignable);
        D_TESTS_ASK(is_nothrow_move_assignable);
        D_TESTS_ASK(is_trivially_move_assignable);
        D_TESTS_ASK(is_destructible);
        D_TESTS_ASK(is_nothrow_destructible);
        D_TESTS_ASK(is_trivially_destructible);
        D_TESTS_ASK(is_trivially_copyable);
        D_TESTS_ASK(is_aggregate);
        D_TESTS_ASK(is_nothrow_swappable);

        ask("swap", _of, swaps<Theirs>::value, swaps<Ours>::value);
        ask("==", _of, equals<Theirs>::value, equals<Ours>::value);
        ask("<", _of, less<Theirs>::value, less<Ours>::value);

        return;
    }

    #undef D_TESTS_ASK

    /*
    about_one
      Asks both sides what a value of another type can do for them.
    */
    template<typename Theirs,
             typename Ours,
             typename Given>
    void
    about_one(
        const std::string& _of,
        const char*        _given
    )
    {
        const std::string of = _of + " from " + _given;

        ask("is_constructible", of,
            std::is_constructible<Theirs, Given>::value,
            std::is_constructible<Ours, Given>::value);
        ask("is_nothrow_constructible", of,
            std::is_nothrow_constructible<Theirs, Given>::value,
            std::is_nothrow_constructible<Ours, Given>::value);
        ask("is_convertible", of,
            std::is_convertible<Given, Theirs>::value,
            std::is_convertible<Given, Ours>::value);
        ask("is_assignable", of,
            std::is_assignable<Theirs&, Given>::value,
            std::is_assignable<Ours&, Given>::value);
        ask("is_nothrow_assignable", of,
            std::is_nothrow_assignable<Theirs&, Given>::value,
            std::is_nothrow_assignable<Ours&, Given>::value);

        return;
    }

    /*
    about
      Asks both sides everything.
    */
    template<typename Theirs,
             typename Ours>
    void
    about(
        const std::string& _of
    )
    {
        about_itself<Theirs, Ours>(_of);

        about_one<Theirs, Ours, int>(_of, "int");
        about_one<Theirs, Ours, const int&>(_of, "const int&");
        about_one<Theirs, Ours, int&>(_of, "int&");
        about_one<Theirs, Ours, long>(_of, "long");
        about_one<Theirs, Ours, double>(_of, "double");
        about_one<Theirs, Ours, bool>(_of, "bool");
        about_one<Theirs, Ours, const char*>(_of, "const char*");
        about_one<Theirs, Ours, std::string>(_of, "std::string");
        about_one<Theirs, Ours, std::nullptr_t>(_of, "std::nullptr_t");
        about_one<Theirs, Ours, void*>(_of, "void*");
        about_one<Theirs, Ours, int*>(_of, "int*");
        about_one<Theirs, Ours, std::unique_ptr<int> >(_of, "unique_ptr<int>");
        about_one<Theirs, Ours, willing>(_of, "willing");

        return;
    }

    // D_TESTS_OF
    //   macro: asks std's and re_std's Holder of the same types.
    #define D_TESTS_OF(Holder, ...)                                            \
        about<std::Holder<__VA_ARGS__>, re_std::Holder<__VA_ARGS__> >(         \
            #Holder "<" #__VA_ARGS__ ">")

    void ask_optional()
    {
        D_TESTS_OF(optional, int);
        D_TESTS_OF(optional, const int);
        D_TESTS_OF(optional, bool);
        D_TESTS_OF(optional, const char*);
        D_TESTS_OF(optional, std::string);
        D_TESTS_OF(optional, std::unique_ptr<int>);
        D_TESTS_OF(optional, plain);
        D_TESTS_OF(optional, equal_only);
        D_TESTS_OF(optional, only_moved);
        D_TESTS_OF(optional, stays);
        D_TESTS_OF(optional, only_copied);
        D_TESTS_OF(optional, throws);
        D_TESTS_OF(optional, once);
        D_TESTS_OF(optional, named);
        D_TESTS_OF(optional, willing);
        D_TESTS_OF(optional, destroyed);
        D_TESTS_OF(optional, any_named);
        D_TESTS_OF(optional, any_willing);

        return;
    }

    void ask_variant()
    {
        D_TESTS_OF(variant, int);
        D_TESTS_OF(variant, int, int);
        D_TESTS_OF(variant, int, std::string);
        D_TESTS_OF(variant, bool, std::string);
        D_TESTS_OF(variant, float, long, double);
        D_TESTS_OF(variant, int*, bool);
        D_TESTS_OF(variant, const int, char);
        D_TESTS_OF(variant, plain, equal_only);
        D_TESTS_OF(variant, only_moved, int);
        D_TESTS_OF(variant, stays, int);
        D_TESTS_OF(variant, only_copied);
        D_TESTS_OF(variant, throws, int);
        D_TESTS_OF(variant, once, int);
        D_TESTS_OF(variant, named, int);
        D_TESTS_OF(variant, willing, double);
        D_TESTS_OF(variant, destroyed, int);

        return;
    }

    void ask_tuple()
    {
        D_TESTS_OF(tuple, );
        D_TESTS_OF(tuple, int);
        D_TESTS_OF(tuple, int, long);
        D_TESTS_OF(tuple, const int);
        D_TESTS_OF(tuple, int&);
        D_TESTS_OF(tuple, int&&);
        D_TESTS_OF(tuple, const int&, int);
        D_TESTS_OF(tuple, std::string);
        D_TESTS_OF(tuple, std::string, int);
        D_TESTS_OF(tuple, plain, plain);
        D_TESTS_OF(tuple, only_moved);
        D_TESTS_OF(tuple, stays);
        D_TESTS_OF(tuple, throws, int);
        D_TESTS_OF(tuple, once);
        D_TESTS_OF(tuple, named);
        D_TESTS_OF(tuple, willing);
        D_TESTS_OF(tuple, any_named);
        D_TESTS_OF(tuple, any_willing);

        return;
    }

    void ask_pair()
    {
        D_TESTS_OF(pair, int, int);
        D_TESTS_OF(pair, int, std::string);
        D_TESTS_OF(pair, const int, int);
        D_TESTS_OF(pair, int&, int);
        D_TESTS_OF(pair, const int&, const int&);
        D_TESTS_OF(pair, std::unique_ptr<int>, int*);
        D_TESTS_OF(pair, plain, plain);
        D_TESTS_OF(pair, only_moved, int);
        D_TESTS_OF(pair, stays, int);
        D_TESTS_OF(pair, throws, int);
        D_TESTS_OF(pair, once, int);
        D_TESTS_OF(pair, named, named);
        D_TESTS_OF(pair, willing, willing);
        D_TESTS_OF(pair, any_named, int);

        // two arguments, and a pair of others
        ask("made from two", "pair<named, named>",
            std::is_constructible<std::pair<named, named>, int, int>::value,
            std::is_constructible<re_std::pair<named, named>, int, int>::value);
        ask("converts from a pair", "pair<named, named>",
            std::is_convertible<std::pair<int, int>,
                                std::pair<named, named> >::value,
            std::is_convertible<re_std::pair<int, int>,
                                re_std::pair<named, named> >::value);
        ask("made from a pair", "pair<named, named>",
            std::is_constructible<std::pair<named, named>,
                                  std::pair<int, int> >::value,
            std::is_constructible<re_std::pair<named, named>,
                                  re_std::pair<int, int> >::value);

        return;
    }

#if defined(__cpp_lib_expected)

    void ask_expected()
    {
        D_TESTS_OF(expected, int, int);
        D_TESTS_OF(expected, int, std::string);
        D_TESTS_OF(expected, const int, int);
        D_TESTS_OF(expected, bool, int);
        D_TESTS_OF(expected, void, int);
        D_TESTS_OF(expected, void, std::string);
        D_TESTS_OF(expected, void, throws);
        D_TESTS_OF(expected, plain, plain);
        D_TESTS_OF(expected, only_moved, int);
        D_TESTS_OF(expected, stays, int);
        D_TESTS_OF(expected, only_copied, int);
        D_TESTS_OF(expected, throws, int);
        D_TESTS_OF(expected, int, throws);
        D_TESTS_OF(expected, throws, throws);
        D_TESTS_OF(expected, once, int);
        D_TESTS_OF(expected, named, int);
        D_TESTS_OF(expected, willing, willing);
        D_TESTS_OF(expected, destroyed, int);

        // an unexpected of another type
        ask("converts from an unexpected", "expected<int, named>",
            std::is_convertible<std::unexpected<int>,
                                std::expected<int, named> >::value,
            std::is_convertible<re_std::unexpected<int>,
                                re_std::expected<int, named> >::value);
        ask("assigned an unexpected", "expected<int, named>",
            std::is_assignable<std::expected<int, named>&,
                               std::unexpected<int> >::value,
            std::is_assignable<re_std::expected<int, named>&,
                               re_std::unexpected<int> >::value);

        return;
    }

#endif  // __cpp_lib_expected

    #undef D_TESTS_OF

    // starts
    //   function: whether a text begins with another.
    bool
    starts(
        const std::string& _text,
        const char*        _with
    )
    {
        return _text.rfind(_with, 0) == 0;
    }

    // uncompared
    //   function: whether an answer is about two of what holds a type that has
    // no such comparison: none of the types above has <, and equal_only alone
    // has ==.
    bool
    uncompared(
        const answer& _answer
    )
    {
        static const char* const NEITHER[] =
        {
            "plain",
            "only_moved",
            "stays",
            "only_copied",
            "throws",
            "once",
            "named",
            "willing",
            "destroyed"
        };

        // neither == nor <
        for (const char* each : NEITHER)
        {
            if (_answer.of.find(each) != std::string::npos)
            {
                return ( (_answer.question == "==") ||
                         (_answer.question == "<") );
            }
        }

        return ( (_answer.question == "<") &&
                 (_answer.of.find("equal_only") != std::string::npos) );
    }

    /*
    accepted
      Whether re_std may answer as it does where libstdc++ answers otherwise.
      It may say yes to these, where libstdc++ says no:
      - A move, a copy or an assignment that is trivial. The standard defaults a
        tuple's move, and libstdc++ writes its own; from C++20 re_std's pair and
        tuple of plain things are assigned as they are, whole; and a type whose
        assignment is deleted is trivially copyable, unless a base of its own
        keeps it from being so. An expected of plain things is assigned whole
        too, where the standard gives expected's assignment no trivial form.
      - A copy that cannot throw, or a pair made of nothing. The standard
        promises it for none, and libstdc++ only for some types.
      - Two tuples or pairs ordered by <. From C++20 std's three-way comparison
        asks the elements first; re_std's < finds out inside, as std's did.
      And no to these, where libstdc++ says yes:
      - The move of a tuple whose element cannot be moved. libstdc++ says yes to
        it, and then doesn't compile it.
      - That a pair which is never assigned is trivially copyable. From C++20
        re_std's assignments are there by a constraint, and Clang then says no.
      - Two variants or expecteds compared, where a type of theirs has no such
        comparison. C++26 has none then (P2944, P3379), and re_std none at any
        level; libstdc++ 13's says yes, and then doesn't compile it.
      And either, by the compiler and the level:
      - A tuple of an int&& made from another number, which leaves it referring
        to what is already gone. C++23 refuses that (P2255), and re_std from
        there on; libstdc++ does where the compiler can tell, and at every
        level from release 14.
    */
    bool
    accepted(
        const answer& _answer
    )
    {
        // the last, whichever way it goes
        if ( (_answer.of == "tuple<int&&> from bool")    ||
             (_answer.of == "tuple<int&&> from double")  ||
             (_answer.of == "tuple<int&&> from long") )
        {
            return true;
        }

        // what re_std says no to and libstdc++ doesn't
        if (_answer.theirs)
        {
            return ( ( (_answer.of == "tuple<stays>") &&
                       (_answer.question == "is_move_constructible") )  ||
                     ( (starts(_answer.of, "pair<")) &&
                       (_answer.question == "is_trivially_copyable") )  ||
                     ( ( (starts(_answer.of, "variant<")) ||
                         (starts(_answer.of, "expected<")) )  &&
                       (uncompared(_answer)) ) );
        }

        // the first two of what it says yes to, of any type
        if ( (_answer.question == "is_trivially_copyable")          ||
             (_answer.question == "is_nothrow_copy_constructible")  ||
             (_answer.question == "is_nothrow_copy_assignable") )
        {
            return true;
        }

        // an expected that is assigned whole
        if ( (starts(_answer.of, "expected<"))                          &&
             ( (_answer.question == "is_trivially_copy_assignable")  ||
               (_answer.question == "is_trivially_move_assignable") ) )
        {
            return true;
        }

        // the rest of them, and the third: a tuple's or a pair's
        if ( (!starts(_answer.of, "tuple<")) &&
             (!starts(_answer.of, "pair<")) )
        {
            return false;
        }

        return ( (_answer.question == "is_trivially_move_constructible")   ||
                 (_answer.question == "is_trivially_copy_assignable")      ||
                 (_answer.question == "is_trivially_move_assignable")      ||
                 (_answer.question == "is_nothrow_default_constructible")  ||
                 (_answer.question == "<") );
    }

#endif  // D_TESTS_STD_IS_LIBSTDCXX_13

    /*
    tests_traits_as_std
      Tests the following:
      - re_std answers as std does, but in the ways that accepted() names
    */
    bool tests_traits_as_std()
    {
#if D_TESTS_STD_IS_LIBSTDCXX_13
        std::size_t unforeseen = 0u;

        ask_optional();
        ask_variant();
        ask_tuple();
        ask_pair();
    #if defined(__cpp_lib_expected)
        ask_expected();
    #endif

        for (const answer& each : differing)
        {
            if (!accepted(each))
            {
                ++unforeseen;
                std::printf("  %s of %s: std says %s, re_std %s\n",
                            each.question.c_str(),
                            each.of.c_str(),
                            each.theirs ? "yes" : "no",
                            each.ours   ? "yes" : "no");
            }
        }

        D_TEST_REQUIRE(asked > 5000u);
        D_TEST_REQUIRE(unforeseen == 0u);

        return true;
#else
        D_TEST_SKIP("std's side of the comparison is libstdc++ 13's or later");
#endif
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
        D_TEST_CASE(tests_traits_as_std, "what each says that it can do")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "vocabulary",
          "type traits, against std's",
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
        "optional, variant, expected, tuple and pair, as std's",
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
