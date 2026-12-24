/*******************************************************************************
* djinterp [re_std]                                             memory_tests.cpp
*
*   re_std's smart pointers against std's: the same random script of makings,
* assignments, swaps, casts and looks run on three shared pointers, two weak
* and two unique ones, with an object whose constructor throws for one number.
* What is alive, who shares it and when each is destroyed are recorded and
* compared.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/memory/memory_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <memory>   // std::shared_ptr, std::unique_ptr, std::weak_ptr
#include <random>   // std::mt19937
#include <utility>  // std::move, std::forward
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/memory/memory.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
    using record = std::vector<long>;

    // log, alive
    //   variables: where the objects write their ends, and how many there are.
    record* log   = nullptr;
    int     alive = 0;

    // base
    //   fixture: a number that cannot be made of 13.
    struct base
    {
        int number;

        explicit base(
            int _number
        )
            : number(_number)
        {
            if (_number == 13)
            {
                throw 13;
            }
            ++alive;
            log->push_back(1000 + number);
        }

        base(const base&) = delete;
        base& operator=(const base&) = delete;

        virtual ~base()
        {
            --alive;
            log->push_back(2000 + number);
        }
    };

    struct derived : base
    {
        int more;

        derived(int _number, int _more) : base(_number), more(_more) {}
    };

    // remover
    //   fixture: a deleter that says which it is.
    struct remover
    {
        int name;

        void operator()(
            base* _object
        ) const
        {
            log->push_back(3000 + name);
            delete _object;

            return;
        }
    };

    struct ours
    {
        template<typename Type>
        using shared = re_std::shared_ptr<Type>;
        template<typename Type>
        using weak = re_std::weak_ptr<Type>;
        template<typename Type, typename Deleter = re_std::default_delete<Type> >
        using unique = re_std::unique_ptr<Type, Deleter>;
        template<typename Type>
        using itself = re_std::enable_shared_from_this<Type>;
        using bad_weak = re_std::bad_weak_ptr;

        template<typename Type, typename... Args>
        static auto make(Args... _args)
        {
            return re_std::make_shared<Type>(_args...);
        }
        template<typename Type, typename... Args>
        static auto make_alone(Args... _args)
        {
            return re_std::make_unique<Type>(_args...);
        }
        template<typename Type, typename... Args>
        static auto allocate(Args... _args)
        {
            return re_std::allocate_shared<Type>(re_std::allocator<char>(),
                                                 _args...);
        }
        template<typename Type, typename Pointer>
        static auto cast(const Pointer& _p)
        {
            return re_std::dynamic_pointer_cast<Type>(_p);
        }
        template<typename Pointer>
        static auto deleter(const Pointer& _p)
        {
            return re_std::get_deleter<remover>(_p);
        }
    };

    struct theirs
    {
        template<typename Type>
        using shared = std::shared_ptr<Type>;
        template<typename Type>
        using weak = std::weak_ptr<Type>;
        template<typename Type, typename Deleter = std::default_delete<Type> >
        using unique = std::unique_ptr<Type, Deleter>;
        template<typename Type>
        using itself = std::enable_shared_from_this<Type>;
        using bad_weak = std::bad_weak_ptr;

        template<typename Type, typename... Args>
        static auto make(Args... _args)
        {
            return std::make_shared<Type>(_args...);
        }
        template<typename Type, typename... Args>
        static auto make_alone(Args... _args)
        {
            return std::make_unique<Type>(_args...);
        }
        template<typename Type, typename... Args>
        static auto allocate(Args... _args)
        {
            return std::allocate_shared<Type>(std::allocator<char>(),
                                              _args...);
        }
        template<typename Type, typename Pointer>
        static auto cast(const Pointer& _p)
        {
            return std::dynamic_pointer_cast<Type>(_p);
        }
        template<typename Pointer>
        static auto deleter(const Pointer& _p)
        {
            return std::get_deleter<remover>(_p);
        }
    };

    // knowing
    //   fixture: an object that can give a pointer to itself.
    template<typename Library>
    struct knowing : Library::template itself<knowing<Library> >
    {};

    template<typename Library>
    record script(
        unsigned _seed
    )
    {
        using shared = typename Library::template shared<base>;
        using weak   = typename Library::template weak<base>;
        using unique = typename Library::template unique<base>;
        using named  = typename Library::template unique<base, remover>;

        std::mt19937 random(_seed);
        record       out;
        log = &out;
        {
            shared s[3];
            weak   w[2];
            unique u[2];
            named  n(nullptr, remover{ 5 });
            const auto self = Library::template make<knowing<Library> >();

            s[0] = Library::template make<derived>(9, 2);
            for (int step = 0; step < 50; ++step)
            {
                shared&   a      = s[random() % 3u];
                shared&   b      = s[random() % 3u];
                weak&     x      = w[random() % 2u];
                unique&   p      = u[random() % 2u];
                unique&   q      = u[random() % 2u];
                const int number = static_cast<int>(random() % 15u);
                try
                {
                    switch (random() % 22u)
                    {
                        case 0u:  { a = b; break; }
                        case 1u:  { if (&a != &b) { a = std::move(b); } break; }
                        case 2u:  { a.reset(); break; }
                        case 3u:  { a.reset(new base(number)); break; }
                        case 4u:
                        {
                            a.reset(new base(number), remover{ number });
                            break;
                        }
                        case 5u:
                        {
                            a = Library::template make<base>(number);
                            break;
                        }
                        case 6u:
                        {
                            a = Library::template make<derived>(number, 3);
                            break;
                        }
                        case 7u:
                        {
                            a = Library::template allocate<base>(number);
                            break;
                        }
                        case 8u:  { x = a; break; }
                        case 9u:  { a = x.lock(); break; }
                        case 10u: { out.push_back(x.use_count()); break; }
                        case 11u: { a = shared(x); break; }
                        case 12u: { a.swap(b); break; }
                        case 13u:
                        {
                            const auto more = Library::template cast<derived>(a);
                            out.push_back(more ? more->more : -1);
                            out.push_back(a.use_count());
                            break;
                        }
                        case 14u:
                        {
                            p = Library::template make_alone<base>(number);
                            break;
                        }
                        case 15u: { a = std::move(p); break; }
                        case 16u: { if (&p != &q) { p = std::move(q); } break; }
                        case 17u: { delete p.release(); break; }
                        case 18u:
                        {
                            named other(new base(number), remover{ 7 });
                            other.swap(n);
                            break;
                        }
                        case 19u:
                        {
                            const auto* found = Library::deleter(a);
                            out.push_back((found != nullptr) ? found->name
                                                             : -1);
                            break;
                        }
                        case 20u:
                        {
                            // one more owner, of a part
                            const typename Library::template shared<int> part(
                                a, a ? &a->number : nullptr);
                            out.push_back(part ? *part : -1);
                            out.push_back(part.use_count());
                            break;
                        }
                        default:
                        {
                            const auto me = self->shared_from_this();
                            out.push_back(me.use_count());
                            out.push_back(a == b);
                            out.push_back( (a.owner_before(b)) ||
                                           (b.owner_before(a)) );
                            break;
                        }
                    }
                }
                catch (int thrown)
                {
                    out.push_back(-100 - thrown);
                }
                catch (const typename Library::bad_weak&)
                {
                    out.push_back(-200);
                }
                out.push_back(a ? a->number : -300);
                out.push_back(alive);
            }
        }
        out.push_back(alive);
        log = nullptr;

        return out;
    }

    bool tests_memory_scripts()
    {
        for (unsigned seed = 0u; seed < 2000u; ++seed)
        {
            D_TEST_REQUIRE(script<ours>(seed) == script<theirs>(seed));
        }
        D_TEST_REQUIRE(alive == 0);

        return true;
    }

    bool tests_memory_arrays()
    {
        const auto many = re_std::make_shared<int[]>(4u, 7);
        const auto none = re_std::make_shared<int[3]>();
        D_TEST_REQUIRE(many[3] == 7);
        D_TEST_REQUIRE(none[2] == 0);

        re_std::unique_ptr<int[]> alone(new int[2]{ 5, 6 });
        D_TEST_REQUIRE(alone[1] == 6);
        alone.reset();
        D_TEST_REQUIRE(!alone);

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
        D_TEST_CASE(tests_memory_scripts, "the pointers, step by step"),
        D_TEST_CASE(tests_memory_arrays, "pointers to arrays")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "memory",
          "re_std's smart pointers against std's",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "memory",
        "who owns what, and until when",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's smart pointers",
                              modules,
                              1);
}
