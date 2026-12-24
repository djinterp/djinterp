/*******************************************************************************
* djinterp [re_std]                                          coroutine_tests.cpp
*
* Tests of re_std's <coroutine>.
*
*   A generator, and a coroutine that hands over to nothing, are written with
* re_std's names alone, and the handle's hash is held to its address's. Where
* the compiler has no coroutines the module is empty: the file then only shows
* that its umbrella compiles there.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/coroutine/coroutine_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <cstddef>  // size_t
#include <cstdio>   // printf
// re_std
#include "../../../../../inc/re_std/cpp/coroutine/coroutine"  // tested here
#include "../../../../../inc/re_std/cpp/type_traits/is_same.hpp"  // is_same

#if RE_STD_HAS_COROUTINE


namespace
{
    // counted
    //   class: a coroutine that yields integers, from re_std's names alone.
    // Lazy, by initial_suspend, and its frame outlives its body, by
    // final_suspend, until the destructor.
    class counted
    {
    public:
        // promise_type
        //   struct: what the compiler builds the coroutine around. It has a
        // constructor because at C++20 one without any is an aggregate, which
        // the compiler would initialize from the coroutine's own arguments.
        struct promise_type
        {
            promise_type() noexcept
                : m_value(0)
            {}

            counted get_return_object()
            {
                return counted(
                    re_std::coroutine_handle<promise_type>::from_promise(
                        *this));
            }

            re_std::suspend_always initial_suspend() const noexcept
            {
                return re_std::suspend_always();
            }

            re_std::suspend_always final_suspend() const noexcept
            {
                return re_std::suspend_always();
            }

            re_std::suspend_always yield_value(
                int _value
            ) noexcept
            {
                m_value = _value;

                return re_std::suspend_always();
            }

            void return_void() const noexcept
            {
                return;
            }

            void unhandled_exception() const noexcept
            {
                return;
            }

            int m_value;
        };

        explicit
        counted(
            re_std::coroutine_handle<promise_type> _handle
        ) noexcept
            : m_handle(_handle)
        {}

        counted(
            const counted&
        ) = delete;

        ~counted()
        {
            m_handle.destroy();
        }

        // next
        //   function: runs to the next value; false when there is none.
        bool next()
        {
            m_handle.resume();

            return !m_handle.done();
        }

        int value() const
        {
            return m_handle.promise().m_value;
        }

        re_std::coroutine_handle<promise_type> handle() const
        {
            return m_handle;
        }

    private:
        re_std::coroutine_handle<promise_type> m_handle;
    };

    // count_to
    //   function: yields 1 to _last.
    counted
    count_to(
        int _last
    )
    {
        // one value a resumption
        for (int i = 1; i <= _last; ++i)
        {
            co_yield i;
        }
    }

    // fired
    //   struct: a coroutine that starts at once and frees itself at its end,
    // by suspend_never at both.
    struct fired
    {
        // promise_type
        //   struct: nothing to keep.
        struct promise_type
        {
            fired get_return_object() const noexcept
            {
                return fired();
            }

            re_std::suspend_never initial_suspend() const noexcept
            {
                return re_std::suspend_never();
            }

            re_std::suspend_never final_suspend() const noexcept
            {
                return re_std::suspend_never();
            }

            void return_void() const noexcept
            {
                return;
            }

            void unhandled_exception() const noexcept
            {
                return;
            }
        };
    };

    // hand_over
    //   struct: an awaitable that suspends and passes control to the coroutine
    // it is given.
    struct hand_over
    {
        bool await_ready() const noexcept
        {
            return false;
        }

        re_std::coroutine_handle<> await_suspend(
            re_std::coroutine_handle<> _from
        ) const noexcept
        {
            *m_from = _from;

            return m_to;
        }

        void await_resume() const noexcept
        {
            return;
        }

        re_std::coroutine_handle<>  m_to;
        re_std::coroutine_handle<>* m_from;
    };

    // steps_through
    //   function: counts its steps, handing over to nothing between them.
    fired
    steps_through(
        int*                        _steps,
        re_std::coroutine_handle<>* _self
    )
    {
        *_steps = 1;

        co_await hand_over{ re_std::noop_coroutine(), _self };

        *_steps = 2;

        co_await re_std::suspend_never();

        *_steps = 3;
    }

}  // unnamed

/*
tests_coroutine_suspend
  A coroutine written with re_std's awaitables.
  Tests the following:
  - suspend_always at the start runs nothing until the first resume
  - each resume gives the next value, and the end is seen
  - the two awaitables answer in a constant expression
*/
static
bool
tests_coroutine_suspend()
{
    static_assert(!re_std::suspend_always().await_ready(),
                  "suspend_always is never ready");
    static_assert(re_std::suspend_never().await_ready(),
                  "suspend_never is always ready");

    counted    values(count_to(4));
    const bool untouched = (values.value() == 0);
    int        sum       = 0;

    // 1 to 4
    while (values.next())
    {
        sum = (sum * 10) + values.value();
    }

    return ( (untouched)    &&
             (sum == 1234)  &&
             (values.handle().done()) );
}

/*
tests_coroutine_noop
  A coroutine that suspends with nothing to run next.
  Tests the following:
  - await_suspend may return noop_coroutine's handle, which returns at once
  - suspend_never goes straight on, and lets the frame free itself
  - a noop coroutine is never done, however often it is resumed
*/
static
bool
tests_coroutine_noop()
{
    int                        steps = 0;
    re_std::coroutine_handle<> self;

    steps_through(&steps,
                  &self);

    const bool suspended = (steps == 1);

    self.resume();

    const re_std::noop_coroutine_handle nothing = re_std::noop_coroutine();

    nothing.resume();
    nothing.resume();

    return ( (suspended)   &&
             (steps == 3)  &&
             (!nothing.done()) );
}

/*
tests_coroutine_handle
  The handle, its hash, and the traits.
  Tests the following:
  - a handle and its untyped copy compare and hash alike
  - a null handle is false and can be hashed
  - re_std's names are the compiler's own templates
*/
static
bool
tests_coroutine_handle()
{
    typedef re_std::coroutine_handle<counted::promise_type> typed_handle;

    const counted                    values(count_to(1));
    const re_std::coroutine_handle<> untyped = values.handle();
    const re_std::coroutine_handle<> null;

    static_assert(re_std::is_same<typed_handle,
                                  std::coroutine_handle<
                                      counted::promise_type> >::value,
                  "the compiler's handle");
    static_assert(re_std::is_same<re_std::coroutine_traits<
                                      counted,
                                      int>::promise_type,
                                  counted::promise_type>::value,
                  "the result's promise type");

    return ( (untyped == values.handle())                         &&
             (untyped != null)                                    &&
             (!null)                                              &&
             (re_std::hash<re_std::coroutine_handle<> >()(untyped) ==
                  re_std::hash<typed_handle>()(values.handle()))  &&
             (re_std::hash<re_std::coroutine_handle<> >()(null) ==
                  re_std::hash<void*>()(nullptr)) );
}

/*
main
  Runs each test and prints its result.
*/
int
main()
{
    typedef bool (*test_fn)();

    // test_entry
    //   struct: a test and the name its line prints.
    struct test_entry
    {
        const char* m_name;
        test_fn     m_test;
    };

    const test_entry tests[] =
    {
        { "suspend", &tests_coroutine_suspend },
        { "noop",    &tests_coroutine_noop },
        { "handle",  &tests_coroutine_handle }
    };

    const std::size_t count  = sizeof(tests) / sizeof(tests[0]);
    int               failed = 0;

    // each test stands alone
    for (std::size_t i = 0; i < count; ++i)
    {
        const bool passed = tests[i].m_test();

        std::printf("%-20s %s\n",
                    tests[i].m_name,
                    passed ? "passed" : "FAILED");
        failed += passed ? 0 : 1;
    }

    return failed;
}

#else

/*
main
  Without coroutines the module is empty, and that it compiles is the test.
*/
int
main()
{
    std::printf("%-20s %s\n",
                "no coroutines",
                "passed");

    return 0;
}


#endif  // RE_STD_HAS_COROUTINE
