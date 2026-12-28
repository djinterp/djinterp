/*******************************************************************************
* djinterp [re_std]                                         unique_ptr_tests.cpp
*
*   re_std's unique_ptr: what it owns and until when, with deleters of every
* kind; what it cannot be made of; that a deleter without anything in it takes
* no room; arrays, comparisons, hash and output; and constant expressions.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/memory/unique_ptr_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <cstddef>  // std::nullptr_t
#include <sstream>  // std::ostringstream
#include <string>   // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/memory/memory.hpp"  // tested here


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::default_delete;
    using re_std::is_constructible;
    using re_std::is_convertible;
    using re_std::unique_ptr;

    // living
    //   variable: how many objects of base there are.
    int living = 0;

    // base, derived
    //   structs: objects that are counted, one of them more than the other.
    struct base
    {
        int number;

        explicit
        base(
            int _number = 1
        )
            : number(_number)
        {
            if (_number == 13)
            {
                throw 13;
            }
            ++living;
        }

        base(const base&) = delete;
        base& operator=(const base&) = delete;

        virtual
        ~base()
        {
            --living;
        }
    };

    struct derived : base
    {
        int more;

        derived()
            : base(2),
              more(3)
        {}
    };

    // counting
    //   struct: a deleter that counts what it deletes, where it is told to.
    struct counting
    {
        int* count;

        template<typename Type>
        void
        operator()(
            Type* _pointer
        ) const
        {
            ++*count;
            delete _pointer;

            return;
        }
    };

    // moving
    //   struct: a deleter that moves, and leaves -1 behind.
    struct moving
    {
        int name;

        explicit
        moving(
            int _name
        )
            : name(_name)
        {}

        moving(
            moving&& _other
        )
            : name(_other.name)
        {
            _other.name = -1;
        }

        moving&
        operator=(
            moving&& _other
        )
        {
            name        = _other.name;
            _other.name = -1;

            return *this;
        }

        void
        operator()(
            int* _pointer
        ) const
        {
            delete _pointer;

            return;
        }
    };

    // sealed
    //   struct: a deleter that has nothing in it, and cannot be a base.
    struct sealed final
    {
        void
        operator()(
            int* _pointer
        ) const
        {
            delete _pointer;

            return;
        }
    };

    // handled
    //   struct: a deleter whose pointers are not pointers.
    struct handled
    {
        // pointer
        //   class: the least that a unique_ptr asks of one.
        class pointer
        {
        public:
            pointer(
                std::nullptr_t = nullptr
            )
                : m_place(nullptr)
            {}

            explicit
            pointer(
                int* _place
            )
                : m_place(_place)
            {}

            int&
            operator*() const
            {
                return *m_place;
            }

            explicit
            operator bool() const
            {
                return (m_place != nullptr);
            }

            int*
            place() const
            {
                return m_place;
            }

            friend
            bool
            operator==(
                const pointer& _a,
                const pointer& _b
            )
            {
                return (_a.m_place == _b.m_place);
            }

            friend
            bool
            operator!=(
                const pointer& _a,
                const pointer& _b
            )
            {
                return (_a.m_place != _b.m_place);
            }

        private:
            int* m_place;
        };

        void
        operator()(
            pointer _pointer
        ) const
        {
            delete _pointer.place();

            return;
        }
    };

    // erase
    //   function: a deleter that is a function.
    void
    erase(
        int* _pointer
    )
    {
        delete _pointer;

        return;
    }

    // unfinished, holder
    //   structs: an object of a type that is not known yet, and what owns it.
    struct unfinished;

    struct holder
    {
        unique_ptr<unfinished> owned;

        holder();
        ~holder();
    };

    bool tests_unique_ptr_size()
    {
        const auto nothing = [](int* _pointer) { delete _pointer; };

        static_assert(sizeof(unique_ptr<int>) == sizeof(int*),
                      "default_delete takes no room");
        static_assert(sizeof(unique_ptr<int[]>) == sizeof(int*),
                      "nor for an array");
        static_assert(sizeof(unique_ptr<int, decltype(nothing)>) ==
                          sizeof(int*),
                      "nor does a lambda expression without captures");
        static_assert(sizeof(unique_ptr<int, void (*)(int*)>) ==
                          (2u * sizeof(int*)),
                      "a function has to be kept");
        static_assert(sizeof(unique_ptr<int, sealed>) == (2u * sizeof(int*)),
                      "what is final cannot be a base");

        unique_ptr<int, decltype(nothing)> p(new int(4), nothing);
        unique_ptr<int, sealed>            q(new int(5));
        D_TEST_REQUIRE(*p == 4);
        D_TEST_REQUIRE(*q == 5);

        return true;
    }

    bool tests_unique_ptr_owning()
    {
        {
            unique_ptr<base> a(new base(3));
            unique_ptr<base> b;
            D_TEST_REQUIRE(living == 1);
            D_TEST_REQUIRE((a) && (!b));

            b = re_std::move(a);
            D_TEST_REQUIRE((!a) && (b->number == 3));
            b.reset(new base(4));
            D_TEST_REQUIRE(living == 1);
            D_TEST_REQUIRE((*b).number == 4);

            base* const raw = b.release();
            D_TEST_REQUIRE((!b) && (living == 1));
            a.reset(raw);

            using re_std::swap;
            swap(a, b);
            D_TEST_REQUIRE((!a) && (b.get() == raw));
            b = nullptr;
            D_TEST_REQUIRE(living == 0);
            D_TEST_REQUIRE((b == nullptr) && (nullptr == b));

            unique_ptr<derived> d(new derived);
            a = re_std::move(d);
            D_TEST_REQUIRE((!d) && (a->number == 2));
            D_TEST_REQUIRE(living == 1);
        }
        D_TEST_REQUIRE(living == 0);

        // what it deletes sees it empty, as std says it is by then
        unique_ptr<int, void (*)(int*)> last(new int(1), &erase);
        last.reset(last.release());
        D_TEST_REQUIRE(*last == 1);

        const holder one;
        D_TEST_REQUIRE(static_cast<bool>(one.owned));

        return true;
    }

    bool tests_unique_ptr_deleters()
    {
        int count = 0;
        {
            unique_ptr<int, counting> a(new int(1), counting{ &count });
            unique_ptr<int, counting> b(new int(2), counting{ &count });
            a = re_std::move(b);
            D_TEST_REQUIRE(count == 1);
            D_TEST_REQUIRE(*a == 2);
        }
        D_TEST_REQUIRE(count == 2);

        moving                  name(7);
        unique_ptr<int, moving> by_value(new int(5), re_std::move(name));
        D_TEST_REQUIRE(name.name == -1);
        D_TEST_REQUIRE(by_value.get_deleter().name == 7);

        unique_ptr<int, moving> next(re_std::move(by_value));
        D_TEST_REQUIRE(by_value.get_deleter().name == -1);
        D_TEST_REQUIRE(next.get_deleter().name == 7);

        name.name = 8;
        const unique_ptr<int, moving&>       by_reference(new int(5), name);
        const unique_ptr<int, const moving&> by_const(new int(5), name);
        D_TEST_REQUIRE(&by_reference.get_deleter() == &name);
        D_TEST_REQUIRE(&by_const.get_deleter() == &name);

        const unique_ptr<int, void (*)(int*)> by_pointer(new int(5), erase);
        const unique_ptr<int, void (&)(int*)> by_function(new int(5), erase);
        D_TEST_REQUIRE(by_pointer.get_deleter() == &erase);
        D_TEST_REQUIRE(&by_function.get_deleter() == &erase);

        unique_ptr<int, handled> far(handled::pointer(new int(9)));
        D_TEST_REQUIRE((far) && (*far == 9));
        const unique_ptr<int, handled> away = re_std::move(far);
        D_TEST_REQUIRE((far == nullptr) && (away != nullptr));
        D_TEST_REQUIRE((far != away) && (!(far == away)));

        return true;
    }

    bool tests_unique_ptr_refusing()
    {
        typedef unique_ptr<int, void (*)(int*)> by_pointer;
        typedef unique_ptr<int, moving>         by_value;
        typedef unique_ptr<int, moving&>        by_reference;
        typedef unique_ptr<int, const moving&>  by_const;

        static_assert(!is_constructible<unique_ptr<int>,
                                        const unique_ptr<int>&>::value,
                      "one owner, so no copy");
        static_assert(!is_convertible<int*, unique_ptr<int> >::value,
                      "not of a pointer without saying so");
        static_assert(!is_constructible<unique_ptr<derived>,
                                        unique_ptr<base> >::value,
                      "not of what is less");
        static_assert(!is_constructible<by_pointer>::value,
                      "a pointer to no function deletes nothing");
        static_assert(!is_constructible<by_pointer, int*>::value,
                      "neither then");
        static_assert(!is_constructible<by_value,
                                        int*, const moving&>::value,
                      "this deleter does not copy");
        static_assert(is_constructible<by_reference, int*, moving&>::value,
                      "a reference to one that is there");
        static_assert(!is_constructible<by_reference, int*, moving>::value,
                      "not to one that is about to go");
        static_assert(!is_constructible<by_const, int*, moving>::value,
                      "nor by a reference to const");
        static_assert(!is_constructible<unique_ptr<base[]>, derived*>::value,
                      "elements of another size");
        static_assert(!is_constructible<unique_ptr<base[]>,
                                        unique_ptr<derived[]> >::value,
                      "here too");
        static_assert(is_constructible<unique_ptr<const int[]>,
                                       unique_ptr<int[]> >::value,
                      "const may be added");
        static_assert(!is_constructible<unique_ptr<int>,
                                        unique_ptr<int[]> >::value,
                      "delete is not delete[]");
        static_assert(!is_convertible<default_delete<base>,
                                      default_delete<derived> >::value,
                      "a deleter of what is less");

        return true;
    }

    bool tests_unique_ptr_arrays()
    {
        unique_ptr<int[]> a(new int[3]{ 1, 2, 3 });
        D_TEST_REQUIRE((a[0] == 1) && (a[2] == 3));
        a.reset(new int[1]{ 6 });
        D_TEST_REQUIRE(a[0] == 6);
        a.reset(nullptr);
        D_TEST_REQUIRE(!a);

        {
            unique_ptr<base[]> many(new base[4]);
            D_TEST_REQUIRE(living == 4);
            many[3].number = 8;
            unique_ptr<const base[]> read(re_std::move(many));
            D_TEST_REQUIRE((!many) && (read[3].number == 8));
        }
        D_TEST_REQUIRE(living == 0);

        return true;
    }

    bool tests_unique_ptr_making()
    {
        const auto text = re_std::make_unique<std::string>(3u, 'x');
        const auto many = re_std::make_unique<int[]>(4u);
        const auto raw  = re_std::make_unique_for_overwrite<int[]>(4u);
        raw[3] = 5;
        D_TEST_REQUIRE(*text == "xxx");
        D_TEST_REQUIRE(text->size() == 3u);
        D_TEST_REQUIRE((many[0] == 0) && (many[3] == 0));
        D_TEST_REQUIRE(raw[3] == 5);

        bool thrown = false;
        try
        {
            re_std::make_unique<base>(13);
        }
        catch (int)
        {
            thrown = true;
        }
        D_TEST_REQUIRE((thrown) && (living == 0));

        return true;
    }

    bool tests_unique_ptr_compared()
    {
        const unique_ptr<int> a(new int(1));
        const unique_ptr<int> b(new int(2));
        const unique_ptr<int> none;

        D_TEST_REQUIRE((a == a) && (a != b));
        D_TEST_REQUIRE((a < b) != (b < a));
        D_TEST_REQUIRE((a <= b) == (b >= a));
        D_TEST_REQUIRE((a > nullptr) && (nullptr < a));
        D_TEST_REQUIRE((!(none < nullptr)) && (none <= nullptr));
        D_TEST_REQUIRE((a != nullptr) && (none == nullptr));

        // one to a base and one to what is derived from it
        const unique_ptr<derived> own(new derived);
        const unique_ptr<base>    other(new base);
        D_TEST_REQUIRE((own != other) && ((own < other) != (other < own)));

        D_TEST_REQUIRE(re_std::hash<unique_ptr<int> >()(a) ==
                       re_std::hash<int*>()(a.get()));

        std::ostringstream text;
        std::ostringstream expected;
        text << a << none;
        expected << a.get() << none.get();
        D_TEST_REQUIRE(text.str() == expected.str());

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        D_TEST_REQUIRE((a <=> b) == re_std::compare_three_way()(a.get(),
                                                                b.get()));
        D_TEST_REQUIRE((a <=> nullptr) > 0);
        D_TEST_REQUIRE((none <=> nullptr) == 0);
    #endif

        return true;
    }

    bool tests_unique_ptr_constant()
    {
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr auto lots = []
        {
            auto one  = re_std::make_unique<int>(3);
            auto many = re_std::make_unique<int[]>(2u);
            many[1] = *one;

            auto next = re_std::move(many);
            one.reset(new int(4));

            return ( (next[1] == 3)  &&
                     (*one == 4)     &&
                     (many == nullptr) );
        };
        static_assert(lots(), "made, moved and deleted by the compiler");
        D_TEST_REQUIRE(lots());
    #endif

        return true;
    }

    struct unfinished
    {
        int value;
    };

    holder::holder()
        : owned(new unfinished())
    {}

    holder::~holder()
    {}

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
        D_TEST_CASE(tests_unique_ptr_size, "an empty deleter takes no room"),
        D_TEST_CASE(tests_unique_ptr_owning, "what it owns, and until when"),
        D_TEST_CASE(tests_unique_ptr_deleters, "deleters of every kind"),
        D_TEST_CASE(tests_unique_ptr_refusing, "what it cannot be made of"),
        D_TEST_CASE(tests_unique_ptr_arrays, "arrays"),
        D_TEST_CASE(tests_unique_ptr_making, "make_unique"),
        D_TEST_CASE(tests_unique_ptr_compared, "comparisons, hash and output"),
        D_TEST_CASE(tests_unique_ptr_constant, "in constant expressions")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "unique_ptr",
          "re_std's unique_ptr",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "unique_ptr",
        "re_std's unique_ptr",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's unique_ptr",
                              modules,
                              1);
}
