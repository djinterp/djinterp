/*******************************************************************************
* djinterp [re_std]                                         emulation_probes.cpp
*
* Probes of how later language features can be written at C++98.
*   Evidence for re_std's audit of 2026.12.21, which rates how hard each
* feature is to emulate below the level that introduced it. Each probe is the
* smallest form that keeps the feature's contract, says in its comment what it
* does not keep, and runs at every level, so that the same text is held to the
* same result where the native feature exists too. The audit's other
* constructions (concepts, trait builtins, a call's result type, closures and
* the C ones) were checked on 2026.11.30, on the backport library's page.
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a probe, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/emulation_probes.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstddef>  // size_t
#include <cstdio>   // printf
#include <vector>   // vector
// re_std
#include "../../../../inc/re_std/config.hpp"  // RE_STD_* configuration
#include "../../../../inc/re_std/cpp/type_traits/false_type.hpp"  // false_type
#include "../../../../inc/re_std/cpp/type_traits/is_pointer.hpp"  // is_pointer
#include "../../../../inc/re_std/cpp/type_traits/true_type.hpp"   // true_type


// RE_STD_PROBE_TYPEOF
//   macro: the type of an expression, without its reference. GCC and Clang
// take the builtin at -std=c++98 -pedantic-errors, which decltype is not.
#define RE_STD_PROBE_TYPEOF(expression) __typeof__(expression)

// RE_STD_PROBE_AUTO
//   macro: `auto name = expression;`, its type found by RE_STD_PROBE_TYPEOF.
// The expression is written twice and evaluated once.
#define RE_STD_PROBE_AUTO(name, expression)                                    \
    RE_STD_PROBE_TYPEOF(expression) name = (expression)

// RE_STD_PROBE_FOR
//   macro: `for (declaration : range)` over an lvalue range. break and
// continue keep their meaning; a range that is an rvalue does not work,
// since nothing keeps it alive.
#define RE_STD_PROBE_FOR(declaration, range)                                   \
    for (range_state<RE_STD_PROBE_TYPEOF((range).begin())>                     \
             probe_state((range).begin(), (range).end());                      \
         probe_state.more();                                                   \
         probe_state.step())                                                   \
        for (declaration = probe_state.current(); probe_state.enter(); )

namespace
{
    // color
    //   struct: a scoped enum. color::red reads the same, and a function can
    // overload on it; it still converts to int, which a scoped enum does not.
    struct color
    {
        enum type
        {
            red,
            green
        };

        color(
            type _value
        )
            : m_value(_value)
        {}

        operator type() const
        {
            return m_value;
        }

        type m_value;
    };

    // null_pointer_type
    //   class: the C++98 nullptr: it converts to any pointer and to any
    // pointer to member, and to no integer.
    class null_pointer_type
    {
    public:
        template<typename Type>
        operator Type*() const
        {
            return 0;
        }

        template<typename Class,
                 typename Type>
        operator Type Class::*() const
        {
            return 0;
        }

    private:
        void operator&() const;
    };

    // which_overload
    //   function: 1 for an int, 2 for a pointer: the call a literal 0 gets
    // wrong and nullptr gets right.
    int
    which_overload(
        int _value
    )
    {
        (void)_value;

        return 1;
    }

    int
    which_overload(
        const char* _pointer
    )
    {
        (void)_pointer;

        return 2;
    }

    // moved_int
    //   struct: what an owned_int passes through when it is moved.
    struct moved_int
    {
        explicit
        moved_int(
            int* _pointer
        )
            : m_pointer(_pointer)
        {}

        int* m_pointer;
    };

    // owned_int
    //   class: a move-only owner. It returns by value and moves on request,
    // and copying an lvalue does not compile. A C++98 container cannot hold
    // one, since the container copies.
    class owned_int
    {
    public:
        explicit
        owned_int(
            int* _pointer
        )
            : m_pointer(_pointer)
        {}

        owned_int(
            moved_int _other
        )
            : m_pointer(_other.m_pointer)
        {}

        ~owned_int()
        {
            delete m_pointer;
        }

        operator moved_int()
        {
            return release();
        }

        moved_int
        release()
        {
            int* const pointer = m_pointer;
            m_pointer = 0;

            return moved_int(pointer);
        }

        const int*
        get() const
        {
            return m_pointer;
        }

    private:
        owned_int(
            owned_int& _other
        );

        owned_int&
        operator=(
            owned_int& _other
        );

        int* m_pointer;
    };

    // make_owned
    //   function: returns an owned_int by value.
    owned_int
    make_owned(
        int _value
    )
    {
        return owned_int(new int(_value));
    }

    // range_state
    //   class: RE_STD_PROBE_FOR's place in its range. enter() is true once for
    // each element; an element left by break never reaches the call that says
    // it was finished, so more() ends the loop.
    template<typename Iterator>
    class range_state
    {
    public:
        range_state(
            Iterator _first,
            Iterator _last
        )
            : m_first(_first),
              m_last(_last),
              m_finished(true),
              m_entered(false)
        {}

        bool
        more() const
        {
            return ( (m_finished) &&
                     (m_first != m_last) );
        }

        void
        step()
        {
            ++m_first;
            m_entered = false;

            return;
        }

        RE_STD_PROBE_TYPEOF(*Iterator())&
        current() const
        {
            return *m_first;
        }

        bool
        enter()
        {
            // the first call lets the body run; the second ends it
            m_finished = m_entered;
            m_entered  = !m_entered;

            return m_entered;
        }

    private:
        Iterator m_first;
        Iterator m_last;
        bool     m_finished;
        bool     m_entered;
    };

    // read_value
    //   function: `if constexpr (is_pointer<Type>::value)` as an overload for
    // each branch, so that only the branch taken is instantiated.
    template<typename Type>
    int
    read_value(
        Type              _value,
        re_std::true_type _is_pointer
    )
    {
        (void)_is_pointer;

        return *_value;
    }

    template<typename Type>
    int
    read_value(
        Type               _value,
        re_std::false_type _is_pointer
    )
    {
        (void)_is_pointer;

        return _value;
    }

    // shared_limit
    //   struct: an inline variable. A template's static member may be defined
    // in every unit that includes it, and the linker keeps one.
    template<typename Unused>
    struct shared_limit
    {
        static const int value;
    };

    template<typename Unused>
    const int shared_limit<Unused>::value = 64;

    // int_list
    //   class: a braced list. int_list(1)(2)(3) stands where {1, 2, 3} would;
    // no constructor can take the braces themselves.
    class int_list
    {
    public:
        explicit
        int_list(
            int _value
        )
            : m_values(1, _value)
        {}

        int_list&
        operator()(
            int _value
        )
        {
            m_values.push_back(_value);

            return *this;
        }

        operator std::vector<int>() const
        {
            return m_values;
        }

    private:
        std::vector<int> m_values;
    };

    // order_result
    //   struct: the result of a three-way comparison, which compares with a
    // literal 0 alone. The expression a <=> b itself has no C++98 spelling.
    struct order_result
    {
        struct zero_only;

        explicit
        order_result(
            int _value
        )
            : m_value(_value)
        {}

        friend
        bool
        operator<(
            const order_result& _result,
            zero_only*          _zero
        )
        {
            (void)_zero;

            return _result.m_value < 0;
        }

        int m_value;
    };

    // three_way
    //   function: compares two values with < alone.
    template<typename Type>
    order_result
    three_way(
        const Type& _left,
        const Type& _right
    )
    {
        return order_result(static_cast<int>(_right < _left) -
                            static_cast<int>(_left < _right));
    }

    // count_down
    //   class: a generator, as a saved state and a function that resumes from
    // it. Every local that lives across a suspension is a member.
    class count_down
    {
    public:
        explicit
        count_down(
            int _from
        )
            : m_state(state_start),
              m_next(_from)
        {}

        bool
        resume(
            int& _value
        )
        {
            switch (m_state)
            {
                case state_start:
                    m_state = state_running;
                    break;

                case state_running:
                    --m_next;
                    break;

                case state_done:
                    return false;
            }

            // the generator's one exit
            if (m_next <= 0)
            {
                m_state = state_done;

                return false;
            }

            _value = m_next;

            return true;
        }

    private:
        enum state
        {
            state_start,
            state_running,
            state_done
        };

        state m_state;
        int   m_next;
    };

    // checked_handle
    //   class: `explicit operator bool` as a pointer to member, which an if
    // accepts and an int does not.
    class checked_handle
    {
    private:
        typedef void (checked_handle::*bool_type)() const;

    public:
        explicit
        checked_handle(
            bool _valid
        )
            : m_valid(_valid)
        {}

        operator bool_type() const
        {
            return m_valid ? &checked_handle::m_is_valid : 0;
        }

    private:
        void
        m_is_valid() const
        {
            return;
        }

        bool m_valid;
    };

    // power
    //   trait: a constexpr function of integers, as a recursive template. It
    // takes and gives integral constants alone.
    template<unsigned Base,
             unsigned Exponent>
    struct power
    {
        static const unsigned value = Base * power<Base, Exponent - 1>::value;
    };

    template<unsigned Base>
    struct power<Base, 0>
    {
        static const unsigned value = 1;
    };
}  // anonymous namespace

/*
tests_emulate_types
  The features that are a type of their own.
  Tests the following:
  - a scoped enum's names, comparison and switch
  - nullptr choosing the pointer overload
  - an explicit conversion to bool
*/
static
bool
tests_emulate_types()
{
    const color             chosen = color::green;
    const null_pointer_type null_pointer = null_pointer_type();
    const checked_handle    valid(true);
    const checked_handle    invalid(false);

    // the wrapped enum converts, so a switch takes it
    switch (chosen)
    {
        case color::red:
            return false;

        case color::green:
            break;
    }

    // a handle that says no
    if (invalid)
    {
        return false;
    }

    return ( (chosen == color::green)             &&
             (which_overload(0) == 1)             &&
             (which_overload(null_pointer) == 2)  &&
             (valid ? true : false) );
}

/*
tests_emulate_move
  A move-only type.
  Tests the following:
  - it returns by value
  - moving from an lvalue empties it
*/
static
bool
tests_emulate_move()
{
    owned_int first(make_owned(7));
    owned_int second(first.release());

    return ( (!first.get())  &&
             (*second.get() == 7) );
}

/*
tests_emulate_deduction
  auto, range-for and if constexpr.
  Tests the following:
  - a variable of a deduced type
  - break and continue inside the loop
  - a branch that would not compile for the type it is not taken for
*/
static
bool
tests_emulate_deduction()
{
    std::vector<int> values = int_list(1)(2)(3)(4);
    int              sum    = 0;
    RE_STD_PROBE_AUTO(first, values.begin());

    RE_STD_PROBE_FOR (int& value, values)
    {
        // skip one, and stop before the last
        if (value == 2)
        {
            continue;
        }

        if (value == 4)
        {
            break;
        }

        sum += value;
    }

    return ( (*first == 1)                                              &&
             (sum == 4)                                                 &&
             (read_value(&sum, re_std::is_pointer<int*>::type()) == 4)  &&
             (read_value(sum, re_std::is_pointer<int>::type()) == 4) );
}

/*
tests_emulate_values
  Features that are about values and where they are computed.
  Tests the following:
  - an inline variable
  - a three-way comparison's result
  - an integral constexpr function
*/
static
bool
tests_emulate_values()
{
    const char sized[power<2, 5>::value] = { 0 };

    return ( (shared_limit<void>::value == 64)  &&
             (three_way(1, 2) < 0)              &&
             (!(three_way(2, 2) < 0))           &&
             (sizeof(sized) == 32) );
}

/*
tests_emulate_coroutine
  A generator.
  Tests the following:
  - each resumption gives the next value
  - a finished generator stays finished
*/
static
bool
tests_emulate_coroutine()
{
    count_down generator(3);
    int        value = 0;
    int        seen  = 0;

    // 3, 2, 1
    while (generator.resume(value))
    {
        seen = (seen * 10) + value;
    }

    return ( (seen == 321)  &&
             (!generator.resume(value)) );
}

/*
main
  Runs each probe and prints its result.
*/
int
main()
{
    typedef bool (*probe_fn)();

    // probe_entry
    //   struct: a probe and the name its line prints.
    struct probe_entry
    {
        const char* m_name;
        probe_fn    m_probe;
    };

    const probe_entry probes[] =
    {
        { "types",     &tests_emulate_types },
        { "move",      &tests_emulate_move },
        { "deduction", &tests_emulate_deduction },
        { "values",    &tests_emulate_values },
        { "coroutine", &tests_emulate_coroutine }
    };

    const std::size_t count  = sizeof(probes) / sizeof(probes[0]);
    int               failed = 0;

    // each probe stands alone
    for (std::size_t i = 0; i < count; ++i)
    {
        const bool passed = probes[i].m_probe();

        std::printf("%-10s %s\n",
                    probes[i].m_name,
                    passed ? "passed" : "FAILED");
        failed += passed ? 0 : 1;
    }

    return failed;
}
