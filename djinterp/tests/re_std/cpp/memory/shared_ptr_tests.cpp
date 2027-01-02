/*******************************************************************************
* djinterp [re_std]                                         shared_ptr_tests.cpp
*
*   re_std's shared_ptr and weak_ptr: who owns what and until when, with
* deleters, with memory of an allocator, and of arrays; that nothing is left
* where making one throws; what they cannot be made of; casts, orders, hash and
* output; and several threads at one pointer, and at copies of one.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/memory/shared_ptr_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <new>      // std::bad_alloc
#include <set>      // std::set
#include <sstream>  // std::ostringstream
#include <thread>   // std::thread
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/memory/memory.hpp"  // tested here


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::allocate_shared;
    using re_std::is_constructible;
    using re_std::is_convertible;
    using re_std::make_shared;
    using re_std::shared_ptr;
    using re_std::unique_ptr;
    using re_std::weak_ptr;

    // living, left
    //   variables: how many objects there are, and after how many making one
    // throws.
    int living = 0;
    int left   = 1000;

    // base, derived
    //   structs: objects that are counted, one of them more than the other.
    struct base
    {
        int number;

        explicit
        base(
            int _number = 5
        )
            : number(_number)
        {
            made();
        }

        base(
            const base& _other
        )
            : number(_other.number)
        {
            made();
        }

        base& operator=(const base&) = delete;

        virtual
        ~base()
        {
            --living;
        }

    private:
        static
        void
        made()
        {
            if (left == 0)
            {
                throw 13;
            }
            --left;
            ++living;

            return;
        }
    };

    struct derived : base
    {
        int more;

        derived()
            : base(2),
              more(7)
        {}
    };

    // remote
    //   struct: derived from base in the one place that all of its kind share.
    struct remote : virtual base
    {
        int more = 3;
    };

    // remover
    //   struct: a deleter that counts.
    struct remover
    {
        int* count;

        void
        operator()(
            base* _pointer
        ) const
        {
            ++*count;
            delete _pointer;

            return;
        }

        void
        operator()(
            std::nullptr_t
        ) const
        {
            *count += 100;

            return;
        }
    };

    // counting_allocator
    //   class: an allocator that says how many blocks are out.
    template<typename Type>
    class counting_allocator
    {
    public:
        typedef Type value_type;

        int* out;

        explicit
        counting_allocator(
            int& _out
        )
            : out(&_out)
        {}

        template<typename Other>
        counting_allocator(
            const counting_allocator<Other>& _other
        )
            : out(_other.out)
        {}

        Type*
        allocate(
            std::size_t _count
        )
        {
            ++*out;

            return static_cast<Type*>(
                ::operator new(_count * sizeof(Type)));
        }

        void
        deallocate(
            Type* _pointer,
            std::size_t
        )
        {
            --*out;
            ::operator delete(_pointer);

            return;
        }

        template<typename Other>
        bool
        operator==(
            const counting_allocator<Other>& _other
        ) const
        {
            return (out == _other.out);
        }

        template<typename Other>
        bool
        operator!=(
            const counting_allocator<Other>& _other
        ) const
        {
            return (out != _other.out);
        }
    };

    // node
    //   struct: an object that can give a pointer to itself.
    struct node : re_std::enable_shared_from_this<node>
    {
        weak_ptr<node>   above;
        shared_ptr<node> below;
    };

    // wide
    //   struct: an object that asks for more than operator new gives.
    struct alignas(64) wide
    {
        char text[64];
    };

    // is_aligned
    //   function: whether an object is where it asks to be.
    template<typename Type>
    bool
    is_aligned(
        const Type* _pointer
    )
    {
        return ( (reinterpret_cast<std::size_t>(_pointer) % alignof(Type)) ==
                 0u );
    }

    bool tests_shared_ptr_owners()
    {
        shared_ptr<base> a(new base(3));
        shared_ptr<base> b = a;
        D_TEST_REQUIRE((a.use_count() == 2) && (a == b));
        weak_ptr<base> w = a;
        a.reset();
        D_TEST_REQUIRE((!w.expired()) && (w.lock() == b));
        b = nullptr;
        D_TEST_REQUIRE((w.expired()) && (!w.lock()) && (living == 0));

        bool thrown = false;
        try
        {
            shared_ptr<base> c(w);
        }
        catch (const re_std::bad_weak_ptr&)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);

        // a member of an object that keeps the whole
        a = make_shared<base>(9);
        shared_ptr<int> part(a, &a->number);
        a.reset();
        D_TEST_REQUIRE((living == 1) && (*part == 9));
        D_TEST_REQUIRE(part.use_count() == 1);
        part.reset();
        D_TEST_REQUIRE(living == 0);

        // from what moves out, and into what is less
        unique_ptr<derived> u(new derived);
        shared_ptr<base>    c = re_std::move(u);
        D_TEST_REQUIRE((!u) && (c->number == 2) && (c.use_count() == 1));
        shared_ptr<base> d = re_std::move(c);
        D_TEST_REQUIRE((!c) && (d.use_count() == 1));
        c.swap(d);
        swap(c, d);
        D_TEST_REQUIRE((!c) && (d->number == 2));

        // a weak_ptr to a base that has to be asked where it is
        shared_ptr<remote> r(new remote);
        weak_ptr<remote>   far(r);
        weak_ptr<base>     near(far);
        D_TEST_REQUIRE(near.lock()->number == 5);
        r.reset();
        weak_ptr<base> gone(far);
        D_TEST_REQUIRE(gone.expired());

        return true;
    }

    bool tests_shared_ptr_deleters()
    {
        int count = 0;
        {
            shared_ptr<base> a(new derived, remover{ &count });
            D_TEST_REQUIRE(re_std::get_deleter<remover>(a) != nullptr);
            D_TEST_REQUIRE(re_std::get_deleter<int>(a) == nullptr);
            const shared_ptr<int> part(a, &a->number);
            a.reset();
            D_TEST_REQUIRE((count == 0) && (*part == 2));
        }
        D_TEST_REQUIRE((count == 1) && (living == 0));

        // a deleter is called for null too, where it was given with it
        shared_ptr<base> none(nullptr, remover{ &count });
        D_TEST_REQUIRE((!none) && (none.use_count() == 1));
        none.reset();
        D_TEST_REQUIRE(count == 101);

        int out = 0;
        {
            shared_ptr<base> a(new base,
                               remover{ &count },
                               counting_allocator<int>(out));
            const weak_ptr<base> w(a);
            D_TEST_REQUIRE(out == 1);
            a.reset();
            D_TEST_REQUIRE((count == 102) && (out == 1));
        }
        D_TEST_REQUIRE(out == 0);

    #if RE_STD_LANG_IS_CPP14_OR_HIGHER
        // a deleter of anything is not asked what it does with null (LWG 4110)
        const auto       any = [](auto* _pointer) { delete _pointer; };
        shared_ptr<base> b(new base, any);
        b.reset(new base(4), any);
        D_TEST_REQUIRE((living == 1) && (b->number == 4));
    #endif

        return true;
    }

    bool tests_shared_ptr_itself()
    {
        shared_ptr<node> a = make_shared<node>();
        D_TEST_REQUIRE(a->shared_from_this() == a);
        a->below        = shared_ptr<node>(new node);
        a->below->above = a;
        D_TEST_REQUIRE(a->below->above.lock() == a);
        D_TEST_REQUIRE(a.use_count() == 1);

        const shared_ptr<const node> c = a;
        D_TEST_REQUIRE(c->shared_from_this() == a);

        unique_ptr<node>       u(new node);
        const shared_ptr<node> s(re_std::move(u));
        D_TEST_REQUIRE(s->weak_from_this().lock() == s);

        const node alone;
        bool       thrown = false;
        try
        {
            alone.shared_from_this();
        }
        catch (const re_std::bad_weak_ptr&)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);

        return true;
    }

    bool tests_shared_ptr_arrays()
    {
        {
            shared_ptr<base[]>    a(new base[4]);
            shared_ptr<base[2]>   b(new base[2]);
            const shared_ptr<base[]> c = b;
            D_TEST_REQUIRE((living == 6) && (b.use_count() == 2));
            a[3].number = 8;
            const shared_ptr<const base[]> d = a;
            D_TEST_REQUIRE((d[3].number == 8) && (&c[1] == &b[1]));
            a.reset(new base[1]);
            D_TEST_REQUIRE(living == 7);
        }
        D_TEST_REQUIRE(living == 0);

        {
            const auto a = make_shared<base[]>(4u);
            const auto b = make_shared<base[3]>(base(8));
            const auto c = make_shared<int[][3]>(2u, { 1, 2, 3 });
            D_TEST_REQUIRE((living == 7) && (a[3].number == 5));
            D_TEST_REQUIRE((b[2].number == 8) && (c[1][2] == 3));
        }
        D_TEST_REQUIRE(living == 0);

        const auto raw = re_std::make_shared_for_overwrite<int[2]>();
        raw[1] = 6;
        D_TEST_REQUIRE(raw[1] == 6);

        return true;
    }

    bool tests_shared_ptr_memory()
    {
        int out = 0;
        {
            const counting_allocator<char> from(out);
            const auto a = allocate_shared<base>(from, 6);
            const auto b = allocate_shared<base[]>(from, 3u);
            const auto c =
                re_std::allocate_shared_for_overwrite<int[2][2]>(from);
            c[1][1] = 4;
            D_TEST_REQUIRE((out == 3) && (living == 4));
            D_TEST_REQUIRE((a->number == 6) && (b[2].number == 5));
        }
        D_TEST_REQUIRE((out == 0) && (living == 0));

        const auto one  = make_shared<wide>();
        const auto many = make_shared<wide[]>(3u);
        D_TEST_REQUIRE((is_aligned(one.get())) && (is_aligned(many.get())));

        return true;
    }

    bool tests_shared_ptr_throwing()
    {
        for (int k = 0; k < 4; ++k)
        {
            int  out    = 0;
            bool thrown = false;
            left        = k;
            try
            {
                allocate_shared<base[]>(counting_allocator<int>(out), 4u);
            }
            catch (int)
            {
                thrown = true;
            }
            left = 1000;
            D_TEST_REQUIRE((thrown) && (living == 0) && (out == 0));
        }

        bool refused = false;
        try
        {
            make_shared<int[]>(static_cast<std::size_t>(-1));
        }
        catch (const std::bad_alloc&)
        {
            refused = true;
        }
        D_TEST_REQUIRE(refused);

        return true;
    }

    bool tests_shared_ptr_refusing()
    {
        static_assert(!is_convertible<int*, shared_ptr<int> >::value,
                      "not without saying so");
        static_assert(!is_constructible<shared_ptr<int>, char*>::value,
                      "not of something else");
        static_assert(!is_constructible<shared_ptr<derived>, base*>::value,
                      "not of what is less");
        static_assert(!is_constructible<shared_ptr<base[]>, derived*>::value,
                      "elements of another size");
        static_assert(!is_constructible<shared_ptr<int[4]>,
                                        shared_ptr<int[]> >::value,
                      "how many there are is not known");
        static_assert(is_constructible<shared_ptr<const int[]>,
                                       shared_ptr<int[4]> >::value,
                      "here it is forgotten");
        static_assert(!is_constructible<shared_ptr<int>,
                                        shared_ptr<int[]> >::value,
                      "an element is no array");
        static_assert(!is_constructible<shared_ptr<int>, int*, int>::value,
                      "a number deletes nothing");
        static_assert(!is_constructible<shared_ptr<int>,
                                        std::nullptr_t, int>::value,
                      "nor null");
        static_assert(!is_convertible<weak_ptr<int>, shared_ptr<int> >::value,
                      "what a weak_ptr looks at may be gone");
        static_assert(sizeof(shared_ptr<int>) == (2u * sizeof(int*)),
                      "where it points, and the block that counts");

        return true;
    }

    bool tests_shared_ptr_casts()
    {
        shared_ptr<base> a = make_shared<derived>();
        const auto       b = re_std::static_pointer_cast<derived>(a);
        D_TEST_REQUIRE((b->more == 7) && (a.use_count() == 2));
    #if RE_STD_HAS_RTTI
        D_TEST_REQUIRE(re_std::dynamic_pointer_cast<derived>(a) == b);
        D_TEST_REQUIRE(!re_std::dynamic_pointer_cast<remote>(a));
    #endif

        const auto c = re_std::static_pointer_cast<derived>(re_std::move(a));
        D_TEST_REQUIRE((!a) && (c == b) && (c.use_count() == 2));

        const shared_ptr<const derived> d = c;
        re_std::const_pointer_cast<derived>(d)->more = 8;
        D_TEST_REQUIRE(b->more == 8);
        const auto e = re_std::reinterpret_pointer_cast<const char>(d);
        D_TEST_REQUIRE(e.use_count() == 4);

        return true;
    }

    bool tests_shared_ptr_ordered()
    {
        const shared_ptr<int> p(new int(1));
        const shared_ptr<int> q(new int(2));
        D_TEST_REQUIRE((p != q) && ((p < q) != (q < p)));
        D_TEST_REQUIRE((p <= q) == (q >= p));
        D_TEST_REQUIRE((p != nullptr) && (nullptr < p));

        typedef weak_ptr<int> key;
        std::set<key, re_std::owner_less<key> > owners;
        owners.insert(p);
        owners.insert(q);
        owners.insert(shared_ptr<int>(p, q.get()));
        D_TEST_REQUIRE(owners.size() == 2u);

        const re_std::owner_less<> before = re_std::owner_less<>();
        D_TEST_REQUIRE((!before(p, key(p))) && (!before(key(p), p)));
        D_TEST_REQUIRE(re_std::owner_equal()(p, key(p)));
        D_TEST_REQUIRE(!re_std::owner_equal()(p, q));
        D_TEST_REQUIRE(re_std::owner_hash()(p) ==
                       re_std::owner_hash()(key(p)));

        D_TEST_REQUIRE(re_std::hash<shared_ptr<int> >()(p) ==
                       re_std::hash<int*>()(p.get()));
        std::ostringstream text;
        std::ostringstream expected;
        text << p;
        expected << p.get();
        D_TEST_REQUIRE(text.str() == expected.str());

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        D_TEST_REQUIRE(((p <=> q) < 0) == (p < q));
        D_TEST_REQUIRE((p <=> nullptr) > 0);
    #endif

        return true;
    }

    bool tests_shared_ptr_threads()
    {
        // one pointer that all of them have
        shared_ptr<int>          place = make_shared<int>(0);
        std::vector<std::thread> threads;
        for (int k = 0; k < 4; ++k)
        {
            threads.push_back(std::thread([&place]()
            {
                for (int i = 0; i < 2000; ++i)
                {
                    shared_ptr<int> now = re_std::atomic_load(&place);
                    while (!re_std::atomic_compare_exchange_weak(
                               &place,
                               &now,
                               make_shared<int>(*now + 1)))
                    {
                        // now is what another one has written
                    }
                }
            }));
        }
        for (std::size_t i = 0u; i < threads.size(); ++i)
        {
            threads[i].join();
        }
        D_TEST_REQUIRE(*place == 8000);
        const shared_ptr<int> before =
            re_std::atomic_exchange(&place, make_shared<int>(3));
        D_TEST_REQUIRE((*before == 8000) && (*place == 3));
        re_std::atomic_store(&place, shared_ptr<int>());
        D_TEST_REQUIRE(!place);

        // copies of one, which count alone
        shared_ptr<base> shared(new base);
        threads.clear();
        for (int k = 0; k < 4; ++k)
        {
            threads.push_back(std::thread([shared]()
            {
                for (int i = 0; i < 5000; ++i)
                {
                    shared_ptr<base>     own = shared;
                    const weak_ptr<base> look(own);
                    own.reset();
                    own = look.lock();
                }
            }));
        }
        for (std::size_t i = 0u; i < threads.size(); ++i)
        {
            threads[i].join();
        }
        threads.clear();
        D_TEST_REQUIRE((shared.use_count() == 1) && (living == 1));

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
        D_TEST_CASE(tests_shared_ptr_owners, "who owns what, and until when"),
        D_TEST_CASE(tests_shared_ptr_deleters, "deleters, and null with one"),
        D_TEST_CASE(tests_shared_ptr_itself, "an object that knows its owners"),
        D_TEST_CASE(tests_shared_ptr_arrays, "arrays, made by new and at once"),
        D_TEST_CASE(tests_shared_ptr_memory,
                    "memory of an allocator, and wide objects"),
        D_TEST_CASE(tests_shared_ptr_throwing,
                    "nothing is left where one throws"),
        D_TEST_CASE(tests_shared_ptr_refusing, "what they cannot be made of"),
        D_TEST_CASE(tests_shared_ptr_casts, "casts"),
        D_TEST_CASE(tests_shared_ptr_ordered, "orders, hash and output"),
        D_TEST_CASE(tests_shared_ptr_threads, "several threads")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "shared_ptr",
          "re_std's shared_ptr and weak_ptr",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "shared_ptr",
        "re_std's shared_ptr and weak_ptr",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's shared_ptr",
                              modules,
                              1);
}
