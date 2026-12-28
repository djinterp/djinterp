/*******************************************************************************
* djinterp [re_std]                                  smart_pointer_std_tests.cpp
*
*   What re_std's smart pointers can be made of, given and compared with, asked
* of std's as well: for each two of seventeen types, one given to the other as a
* pointer, as a shared_ptr, a weak_ptr or a unique_ptr, with deleters of every
* kind. Nothing is run; the compiler has the answers, and whether anything of it
* may throw.
*   Not asked is what std leaves open, as * of a shared_ptr<void>, and what
* libstdc++ 13 still takes: a deleter that cannot be called with the pointer,
* and a void* without one.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/memory/smart_pointer_std_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <cstddef>      // std::nullptr_t
#include <memory>       // what they are compared with
#include <type_traits>  // std::is_constructible_v and its kin
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/memory/memory.hpp"  // tested here


NS_DJINTERP
NS_TESTING

namespace
{
    // base, derived, remote
    //   structs: one, one that is more, and one with its base elsewhere.
    struct base
    {
        virtual ~base();
    };

    struct derived : base
    {};

    struct remote : virtual base
    {};

    // fits
    //   struct: a deleter of anything.
    struct fits
    {
        template<typename Type>
        void operator()(Type*) const;
        void operator()(std::nullptr_t) const;
    };

    // moves
    //   struct: one that can be moved and not copied.
    struct moves : fits
    {
        moves(moves&&);
    };

    // stuck
    //   struct: one that can be neither.
    struct stuck : fits
    {
        stuck(stuck&&) = delete;
    };

    // ours, theirs
    //   structs: the pointers of re_std, and of std.
    struct ours
    {
        template<typename Type>
        using shared = re_std::shared_ptr<Type>;
        template<typename Type>
        using weak = re_std::weak_ptr<Type>;
        template<typename Type>
        using deleter = re_std::default_delete<Type>;
        template<typename Type,
                 typename Deleter = deleter<Type> >
        using unique = re_std::unique_ptr<Type, Deleter>;
    };

    struct theirs
    {
        template<typename Type>
        using shared = std::shared_ptr<Type>;
        template<typename Type>
        using weak = std::weak_ptr<Type>;
        template<typename Type>
        using deleter = std::default_delete<Type>;
        template<typename Type,
                 typename Deleter = deleter<Type> >
        using unique = std::unique_ptr<Type, Deleter>;
    };

    // takes
    //   function: what an owner does with arguments, a bit for each thing: it
    // is made of them; without an exception; of one alone without saying so;
    // it is given one; and that without an exception.
    template<typename    Owner,
             typename... Args>
    constexpr
    unsigned
    takes()
    {
        unsigned out =
            (std::is_constructible_v<Owner, Args...> ? 1u : 0u) |
            (std::is_nothrow_constructible_v<Owner, Args...> ? 2u : 0u);
        if constexpr (sizeof...(Args) == 1u)
        {
            out |= (std::is_convertible_v<Args..., Owner> ? 4u : 0u);
            out |= (std::is_assignable_v<Owner&, Args...> ? 8u : 0u);
#if !defined(_LIBCPP_VERSION)
            // libc++ does not say of each of its own what std says
            out |= (std::is_nothrow_assignable_v<Owner&, Args...> ? 16u : 0u);
#endif
        }

        return out;
    }

    // compares
    //   function: what two can be compared by, a bit for each operator.
    template<typename A,
             typename B>
    constexpr
    unsigned
    compares()
    {
        return (requires (A _a, B _b) { _a == _b; } ? 1u : 0u)  |
               (requires (A _a, B _b) { _a != _b; } ? 2u : 0u)  |
               (requires (A _a, B _b) { _a < _b; } ? 4u : 0u)   |
               (requires (A _a, B _b) { _a >= _b; } ? 8u : 0u)  |
               (requires (A _a, B _b) { _a <=> _b; } ? 16u : 0u);
    }

    // answers
    //   struct: the answers of a library, one after another.
    struct answers
    {
        unsigned all[24];

        constexpr
        bool
        operator==(
            const answers&
        ) const = default;
    };

    // of_shared
    //   function: what a shared_ptr and a weak_ptr of one type do with what
    // points at another, or at an element of it.
    template<typename Library,
             typename Type,
             typename Given>
    constexpr
    answers
    of_shared()
    {
        typedef typename Library::template shared<Type>  shared;
        typedef typename Library::template weak<Type>    weak;
        typedef typename Library::template shared<Given> shared_given;
        typedef typename Library::template weak<Given>   weak_given;
        typedef std::remove_extent_t<Given>*             pointer;

        constexpr bool is_void = std::is_void_v<Given>;

        return { { is_void ? 0u : takes<shared, pointer>(),
                   takes<shared, shared_given>(),
                   takes<shared, const shared_given&>(),
                   takes<shared, weak_given>(),
                   takes<shared, const weak_given&>(),
                   takes<shared, const shared_given&, decltype(nullptr)>(),
                   takes<weak, shared_given>(),
                   takes<weak, const shared_given&>(),
                   takes<weak, weak_given>(),
                   takes<weak, const weak_given&>(),
                   takes<weak, pointer>(),
                   takes<shared, pointer, fits>(),
                   takes<shared, pointer, moves>(),
                   takes<shared, pointer, const moves&>(),
                   takes<shared, pointer, stuck>(),
                   takes<shared, pointer, fits, std::allocator<int> >(),
                   compares<shared, shared_given>() } };
    }

    // of_unique
    //   function: the same of a unique_ptr.
    template<typename Library,
             typename Type,
             typename Given>
    constexpr
    answers
    of_unique()
    {
        typedef typename Library::template shared<Type>  shared;
        typedef typename Library::template unique<Type>  unique;
        typedef typename Library::template unique<Given> unique_given;
        typedef std::remove_extent_t<Given>*             pointer;
        typedef typename Library::template unique<Type, fits>   with_fits;
        typedef typename Library::template unique<Type, fits&>  with_a_fits;
        typedef typename Library::template unique<Type, moves>  with_moves;
        typedef typename Library::template unique<Type, moves&> with_a_moves;
        typedef typename Library::template unique<Type, const moves&>
                                                                with_a_const;
        typedef typename Library::template unique<Given, fits>  fits_given;
        typedef typename Library::template unique<Given, fits&> a_fits_given;
        typedef typename Library::template unique<Given, moves&>
                                                                a_moves_given;

        return { { takes<unique, pointer>(),
                   takes<unique, unique_given>(),
                   takes<unique, const unique_given&>(),
                   takes<shared, unique_given>(),
                   takes<shared, unique_given&>(),
                   takes<with_fits, pointer>(),
                   takes<with_fits, pointer, fits>(),
                   takes<with_a_fits, pointer, fits&>(),
                   takes<with_a_fits, pointer, fits>(),
                   takes<with_moves, pointer, const moves&>(),
                   takes<with_moves, pointer, moves>(),
                   takes<with_a_moves, pointer, moves>(),
                   takes<with_a_const, pointer, moves>(),
                   takes<with_fits, fits_given>(),
                   takes<with_fits, a_fits_given>(),
                   takes<with_a_fits, a_fits_given>(),
                   takes<with_a_fits, fits_given>(),
                   takes<shared, fits_given>(),
                   takes<shared, a_moves_given>(),
                   takes<typename Library::template deleter<Type>,
                         typename Library::template deleter<Given> >(),
                   compares<unique, unique_given>() } };
    }

    // of_nothing
    //   function: what they do with nothing and with null, how long they are,
    // and what they give.
    template<typename Library,
             typename Type>
    constexpr
    answers
    of_nothing()
    {
        typedef typename Library::template shared<Type>        shared;
        typedef typename Library::template weak<Type>          weak;
        typedef typename Library::template unique<Type>        unique;
        typedef typename Library::template unique<Type, fits>  with_fits;
        typedef typename Library::template unique<Type, moves> with_moves;
        typedef typename Library::template unique<Type, void (*)(void*)>
                                                               with_function;

        return { { takes<shared>(),
                   takes<shared, std::nullptr_t>(),
                   takes<shared, std::nullptr_t, fits>(),
                   takes<weak>(),
                   takes<weak, std::nullptr_t>(),
                   takes<unique>(),
                   takes<unique, std::nullptr_t>(),
                   takes<with_function>(),
                   takes<with_function, std::nullptr_t>(),
                   takes<with_function, std::nullptr_t, void (*)(void*)>(),
                   takes<with_fits, std::nullptr_t, fits>(),
                   static_cast<unsigned>(sizeof(shared)),
                   static_cast<unsigned>(sizeof(unique)),
                   static_cast<unsigned>(sizeof(with_fits)),
                   static_cast<unsigned>(sizeof(with_moves)),
                   static_cast<unsigned>(sizeof(with_function)),
                   compares<shared, std::nullptr_t>(),
                   compares<unique, std::nullptr_t>(),
                   requires (unique _u) { _u[0]; },
                   requires (unique _u) { _u.operator->(); },
                   requires (unique _u) { _u.reset(); } } };
    }

    // types
    //   struct: a list of types.
    template<typename... Types>
    struct types
    {};

    // alike_with
    //   function: whether the two libraries give the same answers for a type
    // and each of a list.
    template<typename    Type,
             typename... Given>
    constexpr
    bool
    alike_with(
        types<Given...>
    )
    {
        constexpr bool of_one =
            (of_nothing<ours, Type>() == of_nothing<theirs, Type>());
        constexpr bool of_two =
            ((of_shared<ours, Type, Given>() ==
              of_shared<theirs, Type, Given>()) && ...);

        return ( (of_one) && (of_two) );
    }

    // each_alike
    //   function: the same for each type of a list with each other.
    template<typename... Types>
    constexpr
    bool
    each_alike(
        types<Types...> _all
    )
    {
        return (alike_with<Types>(_all) && ...);
    }

    // unique_alike
    //   functions: whether they do for a unique_ptr.
    template<typename    Type,
             typename... Given>
    constexpr
    bool
    unique_alike_with(
        types<Given...>
    )
    {
        return ((of_unique<ours, Type, Given>() ==
                 of_unique<theirs, Type, Given>()) && ...);
    }

    template<typename... Types>
    constexpr
    bool
    unique_alike(
        types<Types...> _all
    )
    {
        return (unique_alike_with<Types>(_all) && ...);
    }

    // objects, arrays, all_kinds
    //   types: what is pointed at.
    typedef types<int,
                  const int,
                  volatile int,
                  void,
                  const void,
                  base,
                  derived,
                  const derived,
                  remote> objects;
    typedef types<int[],
                  const int[],
                  int[3],
                  const int[3],
                  int[4],
                  base[],
                  derived[],
                  base[2]> arrays;
    typedef types<int,
                  const int,
                  void,
                  base,
                  derived,
                  remote,
                  int[],
                  const int[],
                  int[3],
                  const int[3],
                  int[4],
                  base[],
                  derived[],
                  base[2]> all_kinds;

    bool tests_smart_pointer_std_shared()
    {
        static_assert(each_alike(all_kinds()),
                      "shared_ptr and weak_ptr, of whatever, of whatever");
        D_TEST_REQUIRE(each_alike(all_kinds()));

        return true;
    }

    bool tests_smart_pointer_std_unique()
    {
        static_assert(unique_alike(objects()), "unique_ptr of an object");
        static_assert(unique_alike(arrays()), "unique_ptr of an array");
        D_TEST_REQUIRE(unique_alike(objects()));
        D_TEST_REQUIRE(unique_alike(arrays()));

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

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_smart_pointer_std_shared, "shared_ptr and weak_ptr"),
        D_TEST_CASE(tests_smart_pointer_std_unique, "unique_ptr")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "smart_pointer_std",
          "re_std's smart pointers and std's, asked the same",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "smart_pointer_std",
        "re_std's smart pointers and std's, asked the same",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's smart_pointer_std",
                              modules,
                              1);
}
