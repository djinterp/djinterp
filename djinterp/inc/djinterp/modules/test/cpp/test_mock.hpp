/*******************************************************************************
* djinterp [test]                                                  test_mock.hpp
*
* Mock classes, for the C++ face: a class derived from an interface, each of
* whose virtual methods D_TEST_MOCK_METHOD writes, so that a call of it is
* checked against the expectations a test set beforehand and answered by
* them, as c/test_mock.h's mocks of C functions are.
*   D_TEST_MOCK_METHOD(type, name, (types...), (specs...)) writes the method,
* of up to ten parameters; its specs, which may be left out, follow its
* parameters as written (const, override, noexcept, final). A type with a
* comma in it is given an alias first. A method's mock is not copied, so
* neither is the class.
*   D_TEST_EXPECT_CALL(mock, name(matchers...)) makes an expectation of the
* method's calls, an argument a matcher each: test_match.hpp's, anything(),
* that(predicate), or a value, which an equal argument meets (a C string's
* value by its text). Its count is exactly one call unless told: times,
* at_least, at_most, between, any_times. Its answers: returns, a result each
* call in turn, the last again past them, taking as many calls as it has
* results unless told; does, a function's of the method's own kind; throws;
* sets<N>, what the Nth argument, a pointer or a reference, points or refers
* to, before the call returns. in puts it next in a sequence; one in
* several comes after the ones ahead of it in each.
*   Of the expectations a call meets, the last made answers it; past its
* most, the call fails the test, as does a call that meets none of them, or
* one before those ahead of it in a sequence took their least. An
* expectation that took fewer calls than it wants fails the test as its
* mock is destroyed, as the test's body returns (both runners' frames, as
* c/test_mock.h's), or when the test checks it first, verify_mock(mock).
*   A call of a method with no expectation at all is uninteresting: noted on
* the test by default, allowed quietly, or failing it, as the mock chooses
* (DTestNaggyMock<M>, DTestNiceMock<M>, DTestStrictMock<M>), else as the
* run does (--mock-calls, the option mock_calls). A call no expectation
* answers returns its type's default, a value made by its type's default
* constructor; a type with none, or a reference, fails the test and throws
* std::logic_error (in a build without exceptions, the program ends, saying
* why).
*   A mock's bookkeeping is locked, so the code under test's own threads may
* call it; an action runs outside the lock.
*   scripts/dtest/dtest_mocks.py writes the mock classes of a header's
* interfaces, read by libclang, as CMake's dtest_mocks runs it.
*
* HOW TO USE
* ----------
*     class Turtle
*     {
*     public:
*         virtual ~Turtle() = default;
*         virtual int  forward(int _distance) = 0;
*         virtual void turn(double _degrees) = 0;
*     };
*
*     class MockTurtle : public Turtle
*     {
*     public:
*         D_TEST_MOCK_METHOD(int, forward, (int), (override));
*         D_TEST_MOCK_METHOD(void, turn, (double), (override));
*     };
*
*     static bool
*     tests_square_walks_four_sides()
*     {
*         MockTurtle turtle;
*
*         D_TEST_EXPECT_CALL(turtle, forward(10)).times(4).returns(10);
*         D_TEST_EXPECT_CALL(turtle, turn(near_abs(90.0, 1e-9))).times(4);
*         D_TEST_EXPECT(draw_square(turtle, 10));
*
*         return true;
*     }
*
* OPTIONS
* -------
*   mock_calls (c/test_mock.h): what an uninteresting call does in a mock
* that has not chosen.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_MOCK_CALLS (cfg_test_suite.h), the option's default.
* D_TEST_WRITTEN_MOCKS is 1 in a program whose mocks scripts/dtest/
* dtest_mocks.py wrote as it built (CMake's dtest_mocks), else 0.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_mock.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PIECES
    ----------
    1.  Types and their values
    2.  Results
    3.  The mocks' lock and their owners
2.  MATCHERS
    --------
    1.  anything
    2.  that
    3.  DTestMockArg
3.  EXPECTATIONS
    ------------
    1.  DTestMockSequence
    2.  DTestMockExpect
4.  METHODS
    -------
    1.  DTestMockMethod
    2.  DTestMockSpec
    3.  verify_mock
    4.  unmocked_call
5.  A MOCK'S KIND
    -------------
    1.  DTestNaggyMock
    2.  DTestNiceMock
    3.  DTestStrictMock
6.  MACROS
    ------
    1.  The parts of a method
    2.  D_TEST_MOCK_METHOD
    3.  D_TEST_EXPECT_CALL
*/

#ifndef DJINTERP_TEST_MOCK_HPP
#define DJINTERP_TEST_MOCK_HPP 1

// D_TEST_WRITTEN_MOCKS
//   constant: 1 in a program whose mocks of a header's interfaces were
// written as it built (CMake's dtest_mocks, where libclang is found), else
// 0, for its tests of them to skip.
#ifndef D_TEST_WRITTEN_MOCKS
    #define D_TEST_WRITTEN_MOCKS 0
#endif  // D_TEST_WRITTEN_MOCKS

// djinterp
#include "../../../cpp/djinterp.hpp"     // framework root
#include "../../../env/env.h"            // D_ENV_LANG_*, D_ENV_PP_*
#include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
#include "../c/test_suite.h"             // d_test_suite_require_msg
#include "./test_compare.hpp"            // to_test_text
#include "./test_match.hpp"              // matchers

// C++11 and later
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstdio>       // std::fprintf
#include <cstdlib>      // std::abort
#include <cstring>      // std::strcmp
#include <functional>   // std::function
#include <map>          // std::map, std::multimap
#include <memory>       // std::shared_ptr, std::weak_ptr
#include <mutex>        // std::recursive_mutex, std::unique_lock
#include <stdexcept>    // std::logic_error
#include <string>       // std::string
#include <tuple>        // std::tuple, std::get
#include <type_traits>  // std::enable_if, std::decay, std::is_*
#include <utility>      // std::forward, std::move, std::declval
#include <vector>       // std::vector


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE PIECES
//==============================================================================

// 1.1    Types and their values
//------------------------------------------------------------------------------
NS_INTERNAL

    // DTestMockIndexes
    //   struct: a pack of indices, C++11's own std::index_sequence.
    template<std::size_t... I>
    struct DTestMockIndexes
    {};

    // DTestMockMakeIndexes
    //   struct: the indices 0 to N - 1, as `type`.
    template<std::size_t N,
             std::size_t... I>
    struct DTestMockMakeIndexes
        : DTestMockMakeIndexes<N - 1, N - 1, I...>
    {};

    template<std::size_t... I>
    struct DTestMockMakeIndexes<0, I...>
    {
        typedef DTestMockIndexes<I...> type;
    };

    // DTestMockBare
    //   struct: an argument's type as a matcher sees it: its reference and
    // its qualifiers gone.
    template<typename T>
    struct DTestMockBare
    {
        typedef typename std::remove_cv<
            typename std::remove_reference<T>::type>::type type;
    };

    // DTestIsMatcherOf
    //   trait: whether M is a matcher of a T: matches(const T&) and
    // describe(), as test_match.hpp's are.
    template<typename M,
             typename T,
             typename = void>
    struct DTestIsMatcherOf : std::false_type
    {};

    template<typename M,
             typename T>
    struct DTestIsMatcherOf<
        M,
        T,
        decltype((void)static_cast<bool>(
                     std::declval<const M&>().matches(
                         std::declval<const T&>())),
                 (void)std::string(std::declval<const M&>().describe()))>
        : std::true_type
    {};

    // DTestMockComparable
    //   trait: whether a T compares with a V by ==.
    template<typename T,
             typename V,
             typename = void>
    struct DTestMockComparable : std::false_type
    {};

    template<typename T,
             typename V>
    struct DTestMockComparable<
        T,
        V,
        decltype((void)static_cast<bool>(std::declval<const T&>() ==
                                         std::declval<const V&>()))>
        : std::true_type
    {};

    // DTestMockCString
    //   trait: whether a type is a C string's pointer.
    template<typename T>
    struct DTestMockCString
        : std::integral_constant<bool,
                                 ( (std::is_same<T, const char*>::value) ||
                                   (std::is_same<T, char*>::value) )>
    {};

    /**
     * @brief Whether an argument equals a value: a C string's by its text,
     *        anything else by ==.
     *
     * @param[in] _arg    the argument.
     * @param[in] _value  the value.
     * @return whether they are equal.
     */
    template<typename T,
             typename V>
    inline
    typename std::enable_if<( (DTestMockCString<T>::value) &&
                              (DTestMockCString<V>::value) ),
                            bool>::type
    test_mock_equal(
        const T& _arg,
        const V& _value
    )
    {
        return ( ( (_arg == nullptr) ||
                   (_value == nullptr) )
                     ? (_arg == _value)
                     : (std::strcmp(_arg,
                                    _value) == 0) );
    }

    template<typename T,
             typename V>
    inline
    typename std::enable_if<!( (DTestMockCString<T>::value) &&
                               (DTestMockCString<V>::value) ),
                            bool>::type
    test_mock_equal(
        const T& _arg,
        const V& _value
    )
    {
        return static_cast<bool>(_arg == _value);
    }

    /**
     * @brief A value as a failure shows it: to_test_text's, or "{?}" for a
     *        type it cannot show.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    template<typename T>
    inline
    std::string
    test_mock_shown(
        const T& _value
    )
    {
        using ::djinterp::test::to_test_text;

        return to_test_text(_value);
    }

    /**
     * @brief A call as a failure shows it: its method's name and each
     *        argument.
     *
     * @param[in] _name  the method's name.
     * @param[in] _args  the call's arguments.
     * @return "NAME(ARGUMENT, ...)".
     */
    template<typename Tuple,
             std::size_t... I>
    inline
    std::string
    test_mock_call_text(
        const char*  _name,
        const Tuple& _args,
        DTestMockIndexes<I...>
    )
    {
        std::string       text  = std::string(_name) + "(";
        bool              first = true;
        const std::string parts[] = { std::string(),
                                      test_mock_shown(std::get<I>(_args))...
                                    };

        for (std::size_t i = 1u; i < sizeof(parts) / sizeof(parts[0]); i++)
        {
            text += (first) ? "" : ", ";
            text += parts[i];
            first = false;
        }

        return text + ")";
    }

    /**
     * @brief Gives what a pointer argument points to a value.
     *
     * @param[in,out] _arg    the pointer; `nullptr` is left alone.
     * @param[in]     _value  what it points to is given.
     */
    template<typename P,
             typename V,
             typename std::enable_if<std::is_pointer<P>::value, int>::type = 0>
    inline
    void
    test_mock_set(
        P&       _arg,
        const V& _value
    )
    {
        if (_arg != nullptr)
        {
            *_arg = _value;
        }

        return;
    }

    /**
     * @brief Gives what a reference argument refers to a value.
     *
     * @param[in,out] _arg    the reference.
     * @param[in]     _value  what it refers to is given.
     */
    template<typename P,
             typename V,
             typename std::enable_if<!std::is_pointer<P>::value, int>::type = 0>
    inline
    void
    test_mock_set(
        P&       _arg,
        const V& _value
    )
    {
        _arg = _value;

        return;
    }

// 1.2    Results
//------------------------------------------------------------------------------
    // DTestMockStore
    //   struct: how an expectation keeps a result of type R: a value, or a
    // reference's pointer; for void, nothing.
    template<typename R>
    struct DTestMockStore
    {
        typedef typename std::decay<R>::type type;
    };

    template<typename R>
    struct DTestMockStore<R&>
    {
        typedef R* type;
    };

    template<>
    struct DTestMockStore<void>
    {
        typedef char type;
    };

    /**
     * @brief Fails the test where a call has no result to give, and throws:
     *        a result's type with no default, or a reference.
     *
     * @param[in] _name  the method's name.
     * @param[in] _file  where the mock is declared.
     * @param[in] _line  the line.
     */
    [[noreturn]] inline
    void
    test_mock_no_result(
        const char* _name,
        const char* _file,
        int         _line
    )
    {
        const std::string check = std::string(_name) +
                                  " answered by an expectation";

        (void)d_test_suite_require_msg(false,
                                       check.c_str(),
                                       "no expectation answered it, and its "
                                       "result's type has no default",
                                       _file,
                                       _line);

#if D_ENV_CPP98_HAS_EXCEPTION
        throw std::logic_error(std::string(_name) + ": a mock's call with "
                               "no result to give");
#else
        // with no exceptions, nothing to return: the program ends, saying
        // why
        (void)std::fprintf(stderr,
                           "%s:%d: %s: a mock's call with no result to give, "
                           "in a build without exceptions\n",
                           (_file) ? _file : "?",
                           _line,
                           _name);
        std::abort();
#endif  // D_ENV_CPP98_HAS_EXCEPTION
    }

    // DTestMockDefault
    //   struct: the result of a call no expectation answers: the type's
    // default; a type with none, and a reference, fail the test and throw.
    template<typename R,
             typename = void>
    struct DTestMockDefault
    {
        static
        R
        make(
            const char* _name,
            const char* _file,
            int         _line
        )
        {
            test_mock_no_result(_name,
                                _file,
                                _line);
        }
    };

    template<typename R>
    struct DTestMockDefault<
        R,
        typename std::enable_if<
            ( (!std::is_reference<R>::value)  &&
              (!std::is_void<R>::value)       &&
              (std::is_default_constructible<R>::value) )>::type>
    {
        static
        R
        make(
            const char* _name,
            const char* _file,
            int         _line
        )
        {
            (void)_name;
            (void)_file;
            (void)_line;

            return R();
        }
    };

    template<typename R>
    struct DTestMockDefault<
        R,
        typename std::enable_if<std::is_void<R>::value>::type>
    {
        static
        void
        make(
            const char* _name,
            const char* _file,
            int         _line
        )
        {
            (void)_name;
            (void)_file;
            (void)_line;

            return;
        }
    };

    /**
     * @brief A kept result given back: a copy, or the reference.
     *
     * @param[in] _kept  the result as it is kept.
     * @param[in] _name  the method's name, for a result that cannot be given.
     * @param[in] _file  where the mock is declared.
     * @param[in] _line  the line.
     * @return the result.
     */
    template<typename R>
    inline
    typename std::enable_if<( (!std::is_reference<R>::value)  &&
                              (!std::is_void<R>::value)       &&
                              (std::is_copy_constructible<
                                  typename DTestMockStore<R>::type>::value) ),
                            R>::type
    test_mock_give(
        typename DTestMockStore<R>::type& _kept,
        const char*                       _name,
        const char*                       _file,
        int                               _line
    )
    {
        (void)_name;
        (void)_file;
        (void)_line;

        return _kept;
    }

    template<typename R>
    inline
    typename std::enable_if<std::is_void<R>::value, R>::type
    test_mock_give(
        typename DTestMockStore<R>::type& _kept,
        const char*                       _name,
        const char*                       _file,
        int                               _line
    )
    {
        (void)_kept;
        (void)_name;
        (void)_file;
        (void)_line;

        return;
    }

    template<typename R>
    inline
    typename std::enable_if<std::is_reference<R>::value, R>::type
    test_mock_give(
        typename DTestMockStore<R>::type& _kept,
        const char*                       _name,
        const char*                       _file,
        int                               _line
    )
    {
        (void)_name;
        (void)_file;
        (void)_line;

        return *_kept;
    }

    template<typename R>
    inline
    typename std::enable_if<( (!std::is_reference<R>::value)  &&
                              (!std::is_void<R>::value)       &&
                              (!std::is_copy_constructible<
                                  typename DTestMockStore<R>::type>::value) ),
                            R>::type
    test_mock_give(
        typename DTestMockStore<R>::type& _kept,
        const char*                       _name,
        const char*                       _file,
        int                               _line
    )
    {
        (void)_kept;

        // a result that cannot be copied is not kept: does() makes it
        test_mock_no_result(_name,
                            _file,
                            _line);
    }

    /**
     * @brief A result kept: a value made from what returns() was given, or
     *        a reference's pointer.
     *
     * @param[in] _value  what returns() was given.
     * @return the result to keep.
     */
    template<typename R,
             typename V>
    inline
    typename std::enable_if<!std::is_reference<R>::value,
                            typename DTestMockStore<R>::type>::type
    test_mock_keep(
        V&& _value
    )
    {
        return typename DTestMockStore<R>::type(std::forward<V>(_value));
    }

    template<typename R,
             typename V>
    inline
    typename std::enable_if<std::is_reference<R>::value,
                            typename DTestMockStore<R>::type>::type
    test_mock_keep(
        V&& _value
    )
    {
        return &_value;
    }

// 1.3    The mocks' lock and their owners
//------------------------------------------------------------------------------
    /**
     * @brief The lock every mock's bookkeeping takes.
     *
     * @return the lock, one for the program.
     */
    inline
    std::recursive_mutex&
    test_mock_lock()
    {
        static std::recursive_mutex lock;

        return lock;
    }

    /**
     * @brief Each mock object's choice for an uninteresting call, by its
     *        address, as its kind (section 5) gives it.
     *
     * @return the choices, one D_TEST_MOCK_CALLS_* an address.
     */
    inline
    std::map<const void*, int>&
    test_mock_owners()
    {
        static std::map<const void*, int> owners;

        return owners;
    }

    /**
     * @brief A mock object's choice: its kind's, else the run's.
     *
     * @param[in]  _owner   the mock object.
     * @param[out] _chosen  whether the choice is its kind's own.
     * @return D_TEST_MOCK_CALLS_NOTE, _ALLOW or _FAIL.
     */
    inline
    int
    test_mock_calls_of(
        const void* _owner,
        bool*       _chosen
    )
    {
        std::unique_lock<std::recursive_mutex>           hold(
            test_mock_lock());
        const std::map<const void*, int>::const_iterator at =
            test_mock_owners().find(_owner);

        *_chosen = (at != test_mock_owners().end());

        return (*_chosen) ? at->second : d_test_mocks_calls();
    }

    // fn_test_mock_verified
    //   function type: a mock method's check, for verify_mock.
    typedef std::size_t (*fn_test_mock_verified)(void* _method);

    /**
     * @brief Each mock object's methods, by its address.
     *
     * @return the methods, each with what checks its expectations.
     */
    inline
    std::multimap<const void*,
                  std::pair<fn_test_mock_verified, void*>>&
    test_mock_methods()
    {
        static std::multimap<const void*,
                             std::pair<fn_test_mock_verified, void*>> methods;

        return methods;
    }

    /**
     * @brief A method made: its mock object's.
     *
     * @param[in] _owner     the mock object.
     * @param[in] _verified  what checks the method's expectations.
     * @param[in] _method    the method.
     */
    inline
    void
    test_mock_methods_enter(
        const void*           _owner,
        fn_test_mock_verified _verified,
        void*                 _method
    )
    {
        std::unique_lock<std::recursive_mutex> hold(test_mock_lock());

        test_mock_methods().insert(
            std::make_pair(_owner,
                           std::make_pair(_verified,
                                          _method)));

        return;
    }

    /**
     * @brief A method gone.
     *
     * @param[in] _owner     the mock object.
     * @param[in] _verified  what checked the method's expectations.
     * @param[in] _method    the method.
     */
    inline
    void
    test_mock_methods_leave(
        const void*           _owner,
        fn_test_mock_verified _verified,
        void*                 _method
    )
    {
        std::unique_lock<std::recursive_mutex> hold(test_mock_lock());
        typedef std::multimap<const void*,
                              std::pair<fn_test_mock_verified,
                                        void*>>::iterator at_type;

        const std::pair<at_type, at_type> range =
            test_mock_methods().equal_range(_owner);

        for (at_type at = range.first; at != range.second; ++at)
        {
            if ( (at->second.first == _verified) &&
                 (at->second.second == _method) )
            {
                test_mock_methods().erase(at);

                break;
            }
        }

        return;
    }

    // DTestMockSequenceState
    struct DTestMockSequenceState;

    // DTestMockExpectBase
    //   class: what a sequence and a failure see of an expectation, whatever
    // its method: where it was made, as written, its counts, its places.
    class DTestMockExpectBase
        : public std::enable_shared_from_this<DTestMockExpectBase>
    {
    public:
        DTestMockExpectBase(
            const char* _file,
            int         _line,
            const char* _text
        )
            : file(_file),
              line(_line),
              text(_text ? _text : "?"),
              least(1u),
              most(1u),
              counted(false),
              calls(0u),
              retired(false)
        {}

        virtual ~DTestMockExpectBase()
        {}

        /**
         * @brief "TEXT at line N, C calls", retired where it is.
         *
         * @return the text.
         */
        std::string
        listed() const
        {
            return text + " at line " + test_mock_shown(line) + ", " +
                   test_mock_shown(calls) +
                   ( (calls == 1u) ? " call" : " calls" ) +
                   ( (retired) ? ", retired" : "" );
        }

        const char*  file;     // where it was made
        int          line;
        std::string  text;     // its call as written
        std::size_t  least;    // its least calls
        std::size_t  most;     // its most; D_TEST_MOCK_MANY for none
        bool         counted;  // its count was given
        std::size_t  calls;    // the calls it met
        bool         retired;  // a later one in a sequence of it met a call
        std::vector<std::pair<std::shared_ptr<DTestMockSequenceState>,
                              std::size_t>> places;  // in sequences
    };

    // DTestMockSequenceState
    //   struct: a sequence's expectations, in order.
    struct DTestMockSequenceState
    {
        std::vector<std::weak_ptr<DTestMockExpectBase>> expects;
    };

    /**
     * @brief A call met an expectation in sequences: in each, the ones ahead
     *        of it that took fewer than their least fail the test, and every
     *        one ahead meets no more.
     *
     * @param[in,out] _expect  the expectation met.
     */
    inline
    void
    test_mock_in_turn(
        DTestMockExpectBase& _expect
    )
    {
        for (std::size_t i = 0u; i < _expect.places.size(); i++)
        {
            const std::shared_ptr<DTestMockSequenceState>& sequence =
                _expect.places[i].first;
            const std::size_t                              order    =
                _expect.places[i].second;

            for (std::size_t j = 0u; j < order; j++)
            {
                const std::shared_ptr<DTestMockExpectBase> ahead =
                    sequence->expects[j].lock();

                if ( (!ahead) ||
                     (ahead->retired) )
                {
                    continue;
                }

                // one ahead, short of its least
                if (ahead->calls < ahead->least)
                {
                    const std::string check =
                        _expect.text + " met a call out of its sequence";
                    const std::string found =
                        "before it, " + ahead->text + " (line " +
                        test_mock_shown(ahead->line) + ") had " +
                        test_mock_shown(ahead->calls) + " of its " +
                        test_mock_shown(ahead->least) + " calls";

                    (void)d_test_suite_require_msg(false,
                                                   check.c_str(),
                                                   found.c_str(),
                                                   _expect.file,
                                                   _expect.line);
                }

                ahead->retired = true;
            }
        }

        return;
    }

    /**
     * @brief An expectation that took fewer calls than its least: the test
     *        fails at its line.
     *
     * @param[in] _expect  the expectation.
     * @return whether it failed.
     */
    inline
    bool
    test_mock_verify_one(
        const DTestMockExpectBase& _expect
    )
    {
        if (_expect.calls >= _expect.least)
        {
            return false;
        }

        const std::string check = _expect.text +
                                  " was called less often than expected";
        const std::string found =
            test_mock_shown(_expect.calls) +
            ( (_expect.calls == 1u) ? " call of its " : " calls of its " ) +
            ( (_expect.least == _expect.most) ? "" : "least " ) +
            test_mock_shown(_expect.least);

        (void)d_test_suite_require_msg(false,
                                       check.c_str(),
                                       found.c_str(),
                                       _expect.file,
                                       _expect.line);

        return true;
    }

NS_END  // internal


//==============================================================================
// 2.  MATCHERS
//==============================================================================

// 2.1    anything
//------------------------------------------------------------------------------
// DTestAnything
//   class: a matcher any value meets.
class DTestAnything
{
public:
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        (void)_value;

        return true;
    }

    std::string
    describe() const
    {
        return "is anything";
    }
};

/**
 * @brief A matcher any argument meets.
 *
 * @return the matcher.
 */
inline
DTestAnything
anything()
{
    return DTestAnything();
}

// 2.2    that
//------------------------------------------------------------------------------
// DTestThat
//   class: a matcher a value meets when the predicate holds for it.
template<typename F>
class DTestThat
{
public:
    DTestThat(
        F           _predicate,
        std::string _text
    )
        : m_predicate(std::move(_predicate)),
          m_text(std::move(_text))
    {}

    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        return static_cast<bool>(m_predicate(_value));
    }

    std::string
    describe() const
    {
        return m_text;
    }

private:
    F           m_predicate;  // what decides
    std::string m_text;       // what a failure says of it
};

/**
 * @brief A matcher a value meets when `_predicate` holds for it, described
 *        by `_text`.
 *
 * @param[in] _predicate  what a value is given to; `true` meets it.
 * @param[in] _text       what a value must be, for a failure.
 * @return the matcher.
 */
template<typename F>
inline
DTestThat<typename std::decay<F>::type>
that(
    F&&         _predicate,
    const char* _text = "satisfies its predicate"
)
{
    return DTestThat<typename std::decay<F>::type>(
        std::forward<F>(_predicate),
        (_text) ? _text : "satisfies its predicate");
}

// 2.3    DTestMockArg
//------------------------------------------------------------------------------
// DTestMockArg
//   class: what an argument of type T must be, as an expectation keeps it:
// a matcher, or a value an equal argument meets.
template<typename T>
class DTestMockArg
{
public:
    typedef typename internal::DTestMockBare<T>::type value_type;

    /**
     * @brief A matcher of the argument's type.
     *
     * @param[in] _matcher  the matcher; copied, or moved from.
     */
    template<typename M,
             typename std::enable_if<
                 ( (internal::DTestIsMatcherOf<typename std::decay<M>::type,
                                               value_type>::value) &&
                   (!std::is_same<typename std::decay<M>::type,
                                  DTestMockArg>::value) ),
                 int>::type = 0>
    DTestMockArg(
        M&& _matcher
    )
    {
        typedef typename std::decay<M>::type held_type;

        const std::shared_ptr<held_type> held =
            std::make_shared<held_type>(std::forward<M>(_matcher));

        m_matches = [held](const value_type& _value) -> bool
        {
            return static_cast<bool>(held->matches(_value));
        };
        m_text    = held->describe();
    }

    /**
     * @brief A value: an argument equal to it meets it.
     *
     * @param[in] _value  the value; copied, or moved from.
     */
    template<typename V,
             typename std::enable_if<
                 ( (!internal::DTestIsMatcherOf<typename std::decay<V>::type,
                                                value_type>::value) &&
                   (internal::DTestMockComparable<
                       value_type,
                       typename std::decay<V>::type>::value) ),
                 int>::type = 0>
    DTestMockArg(
        V&& _value
    )
    {
        typedef typename std::decay<V>::type held_type;

        const std::shared_ptr<held_type> held =
            std::make_shared<held_type>(std::forward<V>(_value));

        m_matches = [held](const value_type& _arg) -> bool
        {
            return internal::test_mock_equal(_arg,
                                             *held);
        };
        m_text    = "is equal to " + internal::test_mock_shown(*held);
    }

    /**
     * @brief Whether an argument meets it.
     *
     * @param[in] _value  the argument.
     * @return whether it does.
     */
    bool
    matches(
        const value_type& _value
    ) const
    {
        return m_matches(_value);
    }

    /**
     * @brief What an argument must be.
     *
     * @return its description.
     */
    const std::string&
    describe() const
    {
        return m_text;
    }

private:
    std::function<bool(const value_type&)> m_matches;  // the decision
    std::string                            m_text;     // its description
};


//==============================================================================
// 3.  EXPECTATIONS
//==============================================================================

// 3.1    DTestMockSequence
//------------------------------------------------------------------------------
// DTestMockSequence
//   class: an order expectations are met in, across a mock's methods and
// across mocks.
class DTestMockSequence
{
public:
    DTestMockSequence()
        : m_state(std::make_shared<internal::DTestMockSequenceState>())
    {}

    /**
     * @brief The sequence's expectations, for DTestMockExpect::in.
     *
     * @return the sequence's own state, which its expectations share.
     */
    const std::shared_ptr<internal::DTestMockSequenceState>&
    state() const
    {
        return m_state;
    }

private:
    std::shared_ptr<internal::DTestMockSequenceState> m_state;
};

template<typename Sig>
class DTestMockMethod;

// 3.2    DTestMockExpect
//------------------------------------------------------------------------------
// DTestMockExpect
//   class: an expectation of a method's calls: its arguments' matchers, its
// count, its answers and its places in sequences; D_TEST_EXPECT_CALL makes
// one, and its calls set it, each returning it.
template<typename R,
         typename... A>
class DTestMockExpect
    : public internal::DTestMockExpectBase
{
public:
    typedef std::tuple<DTestMockArg<A>...>                    matchers_type;
    typedef std::tuple<A&...>                                 args_type;
    typedef typename internal::DTestMockStore<R>::type        kept_type;
    typedef std::shared_ptr<kept_type>                        result_type;
    typedef std::function<R(A...)>                            action_type;
    typedef std::function<void(args_type&)>                   setter_type;

    DTestMockExpect(
        const char*   _file,
        int           _line,
        const char*   _text,
        matchers_type _matchers
    )
        : internal::DTestMockExpectBase(_file,
                                        _line,
                                        _text),
          m_matchers(std::move(_matchers))
    {}

    /**
     * @brief It takes exactly `_count` calls.
     *
     * @param[in] _count  how many.
     * @return this expectation, for the next of its calls.
     */
    DTestMockExpect&
    times(
        std::size_t _count
    )
    {
        return between(_count,
                       _count);
    }

    /**
     * @brief It takes `_count` calls or more.
     *
     * @param[in] _count  how many.
     * @return this expectation, for the next of its calls.
     */
    DTestMockExpect&
    at_least(
        std::size_t _count
    )
    {
        return between(_count,
                       D_TEST_MOCK_MANY);
    }

    /**
     * @brief It takes `_count` calls or fewer, none included.
     *
     * @param[in] _count  how many.
     * @return this expectation, for the next of its calls.
     */
    DTestMockExpect&
    at_most(
        std::size_t _count
    )
    {
        return between(0u,
                       _count);
    }

    /**
     * @brief It takes any number of calls, none included.
     *
     * @return this expectation, for the next of its calls.
     */
    DTestMockExpect&
    any_times()
    {
        return between(0u,
                       D_TEST_MOCK_MANY);
    }

    /**
     * @brief It takes `_least` to `_most` calls; a most below the least is
     *        the least.
     *
     * @param[in] _least  its least.
     * @param[in] _most   its most.
     * @return this expectation, for the next of its calls.
     */
    DTestMockExpect&
    between(
        std::size_t _least,
        std::size_t _most
    )
    {
        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());

        least   = _least;
        most    = (_most < _least) ? _least : _most;
        counted = true;

        return *this;
    }

    /**
     * @brief A result the calls it meets return in turn, the last again
     *        past them; for a method that returns a reference, what it
     *        refers to. It replaces a function given.
     *
     * @param[in] _value  the result; copied, or moved from.
     * @return this expectation, for the next of its calls.
     */
    template<typename V>
    DTestMockExpect&
    returns(
        V&& _value
    )
    {
        D_STATIC_ASSERT(!std::is_void<R>::value,
                        "a method that returns nothing takes no result");

        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());

        m_results.push_back(std::make_shared<kept_type>(
                                internal::test_mock_keep<R>(
                                    std::forward<V>(_value))));
        m_action = action_type();

        // as many calls as results, unless counted
        if (!counted)
        {
            least = m_results.size();
            most  = m_results.size();
        }

        return *this;
    }

    /**
     * @brief A function of the method's own kind the calls it meet call
     *        with their arguments, its result theirs. It replaces any
     *        results given.
     *
     * @param[in] _action  the function.
     * @return this expectation, for the next of its calls.
     */
    DTestMockExpect&
    does(
        action_type _action
    )
    {
        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());

        m_action = std::move(_action);
        m_results.clear();

        return *this;
    }

    /**
     * @brief The calls it meets throw a copy of `_thrown`; a build without
     *        exceptions has none to throw, and refuses it.
     *
     * @param[in] _thrown  what each call throws a copy of.
     * @return this expectation, for the next of its calls.
     */
    template<typename E>
    DTestMockExpect&
    throws(
        E _thrown
    )
    {
#if D_ENV_CPP98_HAS_EXCEPTION
        return does([_thrown](A...) -> R
                    {
                        throw _thrown;
                    });
#else
        D_STATIC_ASSERT(sizeof(E) == 0u,
                        "throws: this build has no exceptions");

        (void)_thrown;

        return *this;
#endif  // D_ENV_CPP98_HAS_EXCEPTION
    }

    /**
     * @brief What the Nth argument, from 0, a pointer or a reference, points
     *        or refers to is given `_value` by each call it meets, before
     *        the call returns.
     *
     * @param[in] _value  what the argument's object is given.
     * @return this expectation, for the next of its calls.
     */
    template<std::size_t N,
             typename V>
    DTestMockExpect&
    sets(
        V _value
    )
    {
        D_STATIC_ASSERT(N < sizeof...(A),
                        "sets<N>: the method has no argument N");

        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());

        m_setters.push_back([_value](args_type& _args)
                            {
                                internal::test_mock_set(std::get<N>(_args),
                                                        _value);
                            });

        return *this;
    }

    /**
     * @brief Puts it next in a sequence; in one already, it keeps its
     *        place.
     *
     * @param[in,out] _sequence  the sequence.
     * @return this expectation, for the next of its calls.
     */
    DTestMockExpect&
    in(
        DTestMockSequence& _sequence
    )
    {
        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());

        for (std::size_t i = 0u; i < places.size(); i++)
        {
            if (places[i].first == _sequence.state())
            {
                return *this;
            }
        }

        places.push_back(std::make_pair(_sequence.state(),
                                        _sequence.state()->expects.size()));
        _sequence.state()->expects.push_back(shared_from_this());

        return *this;
    }

    /**
     * @brief Whether a call's arguments meet each matcher.
     *
     * @param[in] _args  the call's arguments.
     * @return whether they all do.
     */
    bool
    meets(
        args_type& _args
    ) const
    {
        return meets_each(_args,
                          typename internal::DTestMockMakeIndexes<
                              sizeof...(A)>::type());
    }

    /**
     * @brief What a call it met does, its lock held: the setters, the
     *        function or the result for its turn.
     *
     * @param[in]  _turn     which of its calls this is, from 0.
     * @param[out] _setters  what the call's arguments are given.
     * @param[out] _action   the function to call; empty for none.
     * @param[out] _result   the result for the turn; empty for none.
     */
    void
    answer_of(
        std::size_t               _turn,
        std::vector<setter_type>& _setters,
        action_type&              _action,
        result_type&              _result
    ) const
    {
        _setters = m_setters;
        _action  = m_action;

        if (!m_results.empty())
        {
            _result = m_results[(_turn < m_results.size())
                                    ? _turn
                                    : (m_results.size() - 1u)];
        }

        return;
    }

private:
    template<std::size_t... I>
    bool
    meets_each(
        args_type& _args,
        internal::DTestMockIndexes<I...>
    ) const
    {
        bool       held     = true;
        const bool checks[] = { true,
                                (held = ( (held) &&
                                          (std::get<I>(m_matchers).matches(
                                              std::get<I>(_args))) ))...
                              };

        (void)checks;
        (void)_args;

        return held;
    }

    matchers_type            m_matchers;  // each argument's
    std::vector<result_type> m_results;   // in turn
    action_type              m_action;    // or a function
    std::vector<setter_type> m_setters;   // what the arguments are given
};


//==============================================================================
// 4.  METHODS
//==============================================================================

// 4.1    DTestMockMethod
//------------------------------------------------------------------------------
// DTestMockMethod
//   class: a mock method's expectations and its calls, the member
// D_TEST_MOCK_METHOD writes beside the method; not copied.
template<typename R,
         typename... A>
class DTestMockMethod<R(A...)>
{
public:
    typedef DTestMockExpect<R, A...> expect_type;

    DTestMockMethod(
        const void* _owner,
        const char* _name,
        const char* _file,
        int         _line
    )
        : m_owner(_owner),
          m_name(_name ? _name : "?"),
          m_file(_file),
          m_line(_line),
          m_noted(0u)
    {
        internal::test_mock_methods_enter(m_owner,
                                          &DTestMockMethod::verified,
                                          this);
    }

    DTestMockMethod(
        const DTestMockMethod& _other
    ) = delete;

    DTestMockMethod& operator=(
        const DTestMockMethod& _other
    ) = delete;

    /**
     * @brief Its expectations checked as it goes: one short of its least
     *        fails the test.
     */
    ~DTestMockMethod()
    {
        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());

        (void)verify();
        d_test_mocks_unwatch(&DTestMockMethod::watched,
                             this);
        internal::test_mock_methods_leave(m_owner,
                                          &DTestMockMethod::verified,
                                          this);
    }

    /**
     * @brief An expectation of its calls, made at `_file` and `_line`, its
     *        call as written `_text`; the newest answers first.
     *
     * @param[in] _file      where it is made.
     * @param[in] _line      the line.
     * @param[in] _text      the call as written.
     * @param[in] _matchers  a matcher an argument; moved from.
     * @return the expectation, which the method owns.
     */
    expect_type&
    expect(
        const char*                           _file,
        int                                   _line,
        const char*                           _text,
        typename expect_type::matchers_type&& _matchers
    )
    {
        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());

        const std::shared_ptr<expect_type> made =
            std::make_shared<expect_type>(_file,
                                          _line,
                                          _text,
                                          std::move(_matchers));

        m_expects.push_back(made);

        // checked as the test's frame closes, too
        (void)d_test_mocks_watch(&DTestMockMethod::watched,
                                 this);

        return *made;
    }

    /**
     * @brief Each expectation checked now, and let go.
     *
     * @return how many failed.
     */
    std::size_t
    verify()
    {
        std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());
        std::size_t                            failed = 0u;

        for (std::size_t i = 0u; i < m_expects.size(); i++)
        {
            failed += (internal::test_mock_verify_one(*m_expects[i])) ? 1u
                                                                      : 0u;
        }

        m_expects.clear();
        m_noted = 0u;

        return failed;
    }

    /**
     * @brief A call: matched, counted and answered.
     *
     * @param[in] _args  the call's arguments.
     * @return the answer's result, else the type's default; with neither, the
     *         test fails and std::logic_error is thrown.
     */
    R
    call(
        A... _args
    )
    {
        typename expect_type::args_type                args(_args...);
        std::vector<typename expect_type::setter_type> setters;
        typename expect_type::action_type              action;
        typename expect_type::result_type              result;

        {
            std::unique_lock<std::recursive_mutex> hold(
                internal::test_mock_lock());
            expect_type*                           met = nullptr;

            // no expectation at all: uninteresting
            if (m_expects.empty())
            {
                uninteresting(args);

                return internal::DTestMockDefault<R>::make(m_name,
                                                           m_file,
                                                           m_line);
            }

            // the newest it meets
            for (std::size_t i = m_expects.size(); i > 0u; i--)
            {
                if ( (!m_expects[i - 1u]->retired) &&
                     (m_expects[i - 1u]->meets(args)) )
                {
                    met = m_expects[i - 1u].get();

                    break;
                }
            }

            // expectations, none met
            if (!met)
            {
                unexpected(args);

                return internal::DTestMockDefault<R>::make(m_name,
                                                           m_file,
                                                           m_line);
            }

            // past its most
            if (met->calls >= met->most)
            {
                too_many(*met,
                         args);

                return internal::DTestMockDefault<R>::make(m_name,
                                                           m_file,
                                                           m_line);
            }

            if (!met->places.empty())
            {
                internal::test_mock_in_turn(*met);
            }

            met->answer_of(met->calls,
                           setters,
                           action,
                           result);
            met->calls++;
        }

        // its answers, outside the lock
        for (std::size_t i = 0u; i < setters.size(); i++)
        {
            setters[i](args);
        }

        if (action)
        {
            return action(std::forward<A>(_args)...);
        }

        if (result)
        {
            return give(*result);
        }

        return internal::DTestMockDefault<R>::make(m_name,
                                                   m_file,
                                                   m_line);
    }

private:
    /**
     * @brief A frame's closing: its expectations checked, the frame no
     *        longer watched.
     *
     * @param[in] _method  the method.
     */
    static
    void
    watched(
        void* _method
    )
    {
        (void)static_cast<DTestMockMethod*>(_method)->verify();

        return;
    }

    /**
     * @brief verify_mock's: its expectations checked now.
     *
     * @param[in] _method  the method.
     * @return how many expectations failed.
     */
    static
    std::size_t
    verified(
        void* _method
    )
    {
        return static_cast<DTestMockMethod*>(_method)->verify();
    }

    /**
     * @brief The call as a failure shows it.
     *
     * @param[in] _args  the call's arguments.
     * @return its text.
     */
    std::string
    call_text(
        typename expect_type::args_type& _args
    ) const
    {
        return internal::test_mock_call_text(
            m_name,
            _args,
            typename internal::DTestMockMakeIndexes<sizeof...(A)>::type());
    }

    /**
     * @brief An uninteresting call: noted, allowed or failed.
     *
     * @param[in] _args  the call's arguments.
     */
    void
    uninteresting(
        typename expect_type::args_type& _args
    )
    {
        bool              chosen = false;
        const int         how    = internal::test_mock_calls_of(m_owner,
                                                                &chosen);
        const std::string call   = call_text(_args);

        if (how == D_TEST_MOCK_CALLS_ALLOW)
        {
            return;
        }

        // noted, the first eight; the ninth says the rest are not
        if (how != D_TEST_MOCK_CALLS_FAIL)
        {
            m_noted++;

            if (m_noted <= 8u)
            {
                (void)d_test_suite_note_current(
                    "an uninteresting call: %s, of a mock method with no "
                    "expectation of it (%s:%d)",
                    call.c_str(),
                    (m_file) ? m_file : "?",
                    m_line);
            }
            else if (m_noted == 9u)
            {
                (void)d_test_suite_note_current(
                    "more uninteresting calls of %s, not noted",
                    m_name);
            }

            return;
        }

        (void)d_test_suite_require_msg(
            false,
            (call + " was called, uninteresting").c_str(),
            (chosen) ? "its mock, a strict one, has no expectation of it"
                     : "its mock has no expectation of it, and the run "
                       "fails such calls (--mock-calls=fail)",
            m_file,
            m_line);

        return;
    }

    /**
     * @brief A call none of its expectations meets: the test fails.
     *
     * @param[in] _args  the call's arguments.
     */
    void
    unexpected(
        typename expect_type::args_type& _args
    )
    {
        std::string found = "its expectations: ";

        for (std::size_t i = m_expects.size(); i > 0u; i--)
        {
            found += m_expects[i - 1u]->listed();
            found += (i > 1u) ? "; " : "";
        }

        (void)d_test_suite_require_msg(
            false,
            (call_text(_args) + " was not expected").c_str(),
            found.c_str(),
            m_expects.back()->file,
            m_expects.back()->line);

        return;
    }

    /**
     * @brief A call past its expectation's most: the test fails.
     *
     * @param[in] _met   the expectation whose most is taken.
     * @param[in] _args  the call's arguments.
     */
    void
    too_many(
        const expect_type&               _met,
        typename expect_type::args_type& _args
    )
    {
        const std::string found =
            _met.text + " takes at most " + internal::test_mock_shown(
                                                _met.most) +
            ( (_met.most == 1u) ? " call" : " calls" );

        (void)d_test_suite_require_msg(
            false,
            (call_text(_args) +
             " was called more often than expected").c_str(),
            found.c_str(),
            _met.file,
            _met.line);

        return;
    }

    /**
     * @brief A kept result given back.
     *
     * @param[in] _result  the result as it is kept.
     * @return the result.
     */
    R
    give(
        typename expect_type::kept_type& _result
    )
    {
        return internal::test_mock_give<R>(_result,
                                           m_name,
                                           m_file,
                                           m_line);
    }

    const void*                               m_owner;    // the mock object
    const char*                               m_name;     // the method's
    const char*                               m_file;     // where it was
    int                                       m_line;     // written
    std::vector<std::shared_ptr<expect_type>> m_expects;  // oldest first
    std::size_t                               m_noted;    // calls noted
};

// 4.2    DTestMockSpec
//------------------------------------------------------------------------------
// DTestMockSpec
//   class: a call's matchers as D_TEST_EXPECT_CALL writes them, before it
// makes the expectation.
template<typename Sig>
class DTestMockSpec;

template<typename R,
         typename... A>
class DTestMockSpec<R(A...)>
{
public:
    DTestMockSpec(
        DTestMockMethod<R(A...)>& _method,
        DTestMockArg<A>...        _matchers
    )
        : m_method(_method),
          m_matchers(std::move(_matchers)...)
    {}

    /**
     * @brief The expectation, made at `_file` and `_line`.
     *
     * @param[in] _file  where it is made.
     * @param[in] _line  the line.
     * @param[in] _text  the call as written.
     * @return the expectation, which the method owns.
     */
    DTestMockExpect<R, A...>&
    at(
        const char* _file,
        int         _line,
        const char* _text
    )
    {
        return m_method.expect(_file,
                               _line,
                               _text,
                               std::move(m_matchers));
    }

private:
    DTestMockMethod<R(A...)>&      m_method;    // the method
    std::tuple<DTestMockArg<A>...> m_matchers;  // its arguments'
};

/**
 * @brief Each of a mock object's expectations checked now, and let go:
 *        one short of its least fails the test.
 *
 * @param[in,out] _mock  the mock object.
 * @return how many failed.
 */
template<typename M>
inline
std::size_t
verify_mock(
    M& _mock
)
{
    std::unique_lock<std::recursive_mutex> hold(internal::test_mock_lock());
    typedef std::multimap<const void*,
                          std::pair<internal::fn_test_mock_verified,
                                    void*>>::iterator at_type;

    const void* const                 owner  =
        static_cast<const void*>(std::addressof(_mock));
    const std::pair<at_type, at_type> range  =
        internal::test_mock_methods().equal_range(owner);
    std::size_t                       failed = 0u;

    for (at_type at = range.first; at != range.second; ++at)
    {
        failed += at->second.first(at->second.second);
    }

    return failed;
}

/**
 * @brief What a written mock's stub of a pure method no mock method can be
 *        (variadic, or of more than ten parameters; scripts/dtest/
 *        dtest_mocks.py) does when called: fails the test, saying so, and
 *        returns its type's default, as a call no expectation answers does.
 *
 * @param[in] _name  the method's name.
 * @param[in] _file  where the mock is written.
 * @param[in] _line  the line.
 * @return the type's default; one with none ends as a mock's call with no
 *         result does.
 */
template<typename R>
inline
R
unmocked_call(
    const char* _name,
    const char* _file,
    int         _line
)
{
    const std::string check = std::string(_name ? _name : "?") +
                              " called on its mock";

    (void)d_test_suite_require_msg(false,
                                   check.c_str(),
                                   "its mock does not mock it: it is "
                                   "variadic, or of more than ten parameters",
                                   _file,
                                   _line);

    return internal::DTestMockDefault<R>::make(_name,
                                               _file,
                                               _line);
}


//==============================================================================
// 5.  A MOCK'S KIND
//==============================================================================

NS_INTERNAL

    // DTestMockKind
    //   class: a mock of a kind: the class M, its uninteresting calls'
    // choice its own while it lives.
    template<typename M,
             int Calls>
    class DTestMockKind
        : public M
    {
    public:
        template<typename... P>
        explicit
        DTestMockKind(
            P&&... _args
        )
            : M(std::forward<P>(_args)...)
        {
            std::unique_lock<std::recursive_mutex> hold(test_mock_lock());

            test_mock_owners()[static_cast<const M*>(this)] = Calls;
        }

        ~DTestMockKind()
        {
            std::unique_lock<std::recursive_mutex> hold(test_mock_lock());

            test_mock_owners().erase(static_cast<const M*>(this));
        }
    };

NS_END  // internal

// 5.1    DTestNaggyMock
//------------------------------------------------------------------------------
// DTestNaggyMock
//   class: a mock whose uninteresting calls are noted, whatever the run's
// choice.
template<typename M>
class DTestNaggyMock
    : public internal::DTestMockKind<M, D_TEST_MOCK_CALLS_NOTE>
{
public:
    template<typename... P>
    explicit
    DTestNaggyMock(
        P&&... _args
    )
        : internal::DTestMockKind<M, D_TEST_MOCK_CALLS_NOTE>(
              std::forward<P>(_args)...)
    {}
};

// 5.2    DTestNiceMock
//------------------------------------------------------------------------------
// DTestNiceMock
//   class: a mock whose uninteresting calls are allowed quietly.
template<typename M>
class DTestNiceMock
    : public internal::DTestMockKind<M, D_TEST_MOCK_CALLS_ALLOW>
{
public:
    template<typename... P>
    explicit
    DTestNiceMock(
        P&&... _args
    )
        : internal::DTestMockKind<M, D_TEST_MOCK_CALLS_ALLOW>(
              std::forward<P>(_args)...)
    {}
};

// 5.3    DTestStrictMock
//------------------------------------------------------------------------------
// DTestStrictMock
//   class: a mock whose uninteresting calls fail the test.
template<typename M>
class DTestStrictMock
    : public internal::DTestMockKind<M, D_TEST_MOCK_CALLS_FAIL>
{
public:
    template<typename... P>
    explicit
    DTestStrictMock(
        P&&... _args
    )
        : internal::DTestMockKind<M, D_TEST_MOCK_CALLS_FAIL>(
              std::forward<P>(_args)...)
    {}
};

NS_END  // test
NS_END  // djinterp


//==============================================================================
// 6.  MACROS
//==============================================================================

// 6.1    The parts of a method
//------------------------------------------------------------------------------
D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_INTERNAL_TEST_MOCK_CAT
//   macro: two tokens as one, each expanded first.
#define D_INTERNAL_TEST_MOCK_CAT(_a, _b)   D_INTERNAL_TEST_MOCK_CAT_(_a, _b)
#define D_INTERNAL_TEST_MOCK_CAT_(_a, _b)  _a##_b

// D_INTERNAL_TEST_MOCK_EXPAND
//   macro: its argument, expanded again, for MSVC's traditional
// preprocessor, which passes __VA_ARGS__ on as one.
#define D_INTERNAL_TEST_MOCK_EXPAND(_x)  _x

// D_INTERNAL_TEST_MOCK_STRIP
//   macro: a parenthesised list's items, its parentheses gone.
#define D_INTERNAL_TEST_MOCK_STRIP(...)  __VA_ARGS__

// D_INTERNAL_TEST_MOCK_ELEVENTH
//   macro: its eleventh argument.
#define D_INTERNAL_TEST_MOCK_ELEVENTH(_a1, _a2, _a3, _a4, _a5, _a6, _a7, _a8,  \
                                      _a9, _a10, _n, ...)                      \
    _n

// D_INTERNAL_TEST_MOCK_COUNT
//   macro: how many items, 1 to 10; an empty list is 1.
#define D_INTERNAL_TEST_MOCK_COUNT(...)                                        \
    D_INTERNAL_TEST_MOCK_EXPAND(                                               \
        D_INTERNAL_TEST_MOCK_ELEVENTH(__VA_ARGS__, 10, 9, 8, 7, 6, 5, 4, 3,    \
                                      2, 1, 0))

// D_INTERNAL_TEST_MOCK_HAS_COMMA
//   macro: 1 for two items or more, else 0.
#define D_INTERNAL_TEST_MOCK_HAS_COMMA(...)                                    \
    D_INTERNAL_TEST_MOCK_EXPAND(                                               \
        D_INTERNAL_TEST_MOCK_ELEVENTH(__VA_ARGS__, 1, 1, 1, 1, 1, 1, 1, 1, 1,  \
                                      0, 0))

// D_INTERNAL_TEST_MOCK_TRIGGER
//   macro: a comma, where it is called.
#define D_INTERNAL_TEST_MOCK_TRIGGER(...)  ,

// D_INTERNAL_TEST_MOCK_EMPTY
//   macro: 1 for a list of one item that is empty, else 0: the trigger is
// called only when nothing stands between it and its parentheses.
#define D_INTERNAL_TEST_MOCK_EMPTY(_x)                                         \
    D_INTERNAL_TEST_MOCK_HAS_COMMA(D_INTERNAL_TEST_MOCK_TRIGGER _x ())

// D_INTERNAL_TEST_MOCK_ARITY
//   macro: how many items a parenthesised list holds, 0 to 10.
#define D_INTERNAL_TEST_MOCK_ARITY(_list)                                      \
    D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_ARITY_,                      \
                             D_INTERNAL_TEST_MOCK_COUNT(                       \
                                 D_INTERNAL_TEST_MOCK_STRIP _list))(_list)
#define D_INTERNAL_TEST_MOCK_ARITY_1(_list)                                    \
    D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_ONE_,                        \
                             D_INTERNAL_TEST_MOCK_EMPTY(                       \
                                 D_INTERNAL_TEST_MOCK_STRIP _list))
#define D_INTERNAL_TEST_MOCK_ONE_0         1
#define D_INTERNAL_TEST_MOCK_ONE_1         0
#define D_INTERNAL_TEST_MOCK_ARITY_2(_list)   2
#define D_INTERNAL_TEST_MOCK_ARITY_3(_list)   3
#define D_INTERNAL_TEST_MOCK_ARITY_4(_list)   4
#define D_INTERNAL_TEST_MOCK_ARITY_5(_list)   5
#define D_INTERNAL_TEST_MOCK_ARITY_6(_list)   6
#define D_INTERNAL_TEST_MOCK_ARITY_7(_list)   7
#define D_INTERNAL_TEST_MOCK_ARITY_8(_list)   8
#define D_INTERNAL_TEST_MOCK_ARITY_9(_list)   9
#define D_INTERNAL_TEST_MOCK_ARITY_10(_list)  10

// D_INTERNAL_TEST_MOCK_PARAMS
//   macro: a method's parameters, each type given a name, d_test_aN.
#define D_INTERNAL_TEST_MOCK_PARAMS(_types)                                    \
    D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_PARAMS_,                     \
                             D_INTERNAL_TEST_MOCK_ARITY(_types)) _types
#define D_INTERNAL_TEST_MOCK_PARAMS_0(...)
#define D_INTERNAL_TEST_MOCK_PARAMS_1(_t0)                                     \
    _t0 d_test_a0
#define D_INTERNAL_TEST_MOCK_PARAMS_2(_t0, _t1)                                \
    _t0 d_test_a0, _t1 d_test_a1
#define D_INTERNAL_TEST_MOCK_PARAMS_3(_t0, _t1, _t2)                           \
    _t0 d_test_a0, _t1 d_test_a1, _t2 d_test_a2
#define D_INTERNAL_TEST_MOCK_PARAMS_4(_t0, _t1, _t2, _t3)                      \
    _t0 d_test_a0, _t1 d_test_a1, _t2 d_test_a2, _t3 d_test_a3
#define D_INTERNAL_TEST_MOCK_PARAMS_5(_t0, _t1, _t2, _t3, _t4)                 \
    D_INTERNAL_TEST_MOCK_PARAMS_4(_t0, _t1, _t2, _t3), _t4 d_test_a4
#define D_INTERNAL_TEST_MOCK_PARAMS_6(_t0, _t1, _t2, _t3, _t4, _t5)            \
    D_INTERNAL_TEST_MOCK_PARAMS_5(_t0, _t1, _t2, _t3, _t4), _t5 d_test_a5
#define D_INTERNAL_TEST_MOCK_PARAMS_7(_t0, _t1, _t2, _t3, _t4, _t5, _t6)       \
    D_INTERNAL_TEST_MOCK_PARAMS_6(_t0, _t1, _t2, _t3, _t4, _t5),               \
    _t6 d_test_a6
#define D_INTERNAL_TEST_MOCK_PARAMS_8(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7)  \
    D_INTERNAL_TEST_MOCK_PARAMS_7(_t0, _t1, _t2, _t3, _t4, _t5, _t6),          \
    _t7 d_test_a7
#define D_INTERNAL_TEST_MOCK_PARAMS_9(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7,  \
                                      _t8)                                     \
    D_INTERNAL_TEST_MOCK_PARAMS_8(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7),     \
    _t8 d_test_a8
#define D_INTERNAL_TEST_MOCK_PARAMS_10(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, \
                                       _t8, _t9)                               \
    D_INTERNAL_TEST_MOCK_PARAMS_9(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7,      \
                                  _t8), _t9 d_test_a9

// D_INTERNAL_TEST_MOCK_FORWARD
//   macro: a method's arguments passed on as they came.
#define D_INTERNAL_TEST_MOCK_FORWARD(_types)                                   \
    D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_FORWARD_,                    \
                             D_INTERNAL_TEST_MOCK_ARITY(_types)) _types
#define D_INTERNAL_TEST_MOCK_FWD(_t, _i)                                       \
    ::std::forward<_t>(d_test_a##_i)
#define D_INTERNAL_TEST_MOCK_FORWARD_0(...)
#define D_INTERNAL_TEST_MOCK_FORWARD_1(_t0)                                    \
    D_INTERNAL_TEST_MOCK_FWD(_t0, 0)
#define D_INTERNAL_TEST_MOCK_FORWARD_2(_t0, _t1)                               \
    D_INTERNAL_TEST_MOCK_FORWARD_1(_t0), D_INTERNAL_TEST_MOCK_FWD(_t1, 1)
#define D_INTERNAL_TEST_MOCK_FORWARD_3(_t0, _t1, _t2)                          \
    D_INTERNAL_TEST_MOCK_FORWARD_2(_t0, _t1), D_INTERNAL_TEST_MOCK_FWD(_t2, 2)
#define D_INTERNAL_TEST_MOCK_FORWARD_4(_t0, _t1, _t2, _t3)                     \
    D_INTERNAL_TEST_MOCK_FORWARD_3(_t0, _t1, _t2),                             \
    D_INTERNAL_TEST_MOCK_FWD(_t3, 3)
#define D_INTERNAL_TEST_MOCK_FORWARD_5(_t0, _t1, _t2, _t3, _t4)                \
    D_INTERNAL_TEST_MOCK_FORWARD_4(_t0, _t1, _t2, _t3),                        \
    D_INTERNAL_TEST_MOCK_FWD(_t4, 4)
#define D_INTERNAL_TEST_MOCK_FORWARD_6(_t0, _t1, _t2, _t3, _t4, _t5)           \
    D_INTERNAL_TEST_MOCK_FORWARD_5(_t0, _t1, _t2, _t3, _t4),                   \
    D_INTERNAL_TEST_MOCK_FWD(_t5, 5)
#define D_INTERNAL_TEST_MOCK_FORWARD_7(_t0, _t1, _t2, _t3, _t4, _t5, _t6)      \
    D_INTERNAL_TEST_MOCK_FORWARD_6(_t0, _t1, _t2, _t3, _t4, _t5),              \
    D_INTERNAL_TEST_MOCK_FWD(_t6, 6)
#define D_INTERNAL_TEST_MOCK_FORWARD_8(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7) \
    D_INTERNAL_TEST_MOCK_FORWARD_7(_t0, _t1, _t2, _t3, _t4, _t5, _t6),         \
    D_INTERNAL_TEST_MOCK_FWD(_t7, 7)
#define D_INTERNAL_TEST_MOCK_FORWARD_9(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7, \
                                       _t8)                                    \
    D_INTERNAL_TEST_MOCK_FORWARD_8(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7),    \
    D_INTERNAL_TEST_MOCK_FWD(_t8, 8)
#define D_INTERNAL_TEST_MOCK_FORWARD_10(_t0, _t1, _t2, _t3, _t4, _t5, _t6,     \
                                        _t7, _t8, _t9)                         \
    D_INTERNAL_TEST_MOCK_FORWARD_9(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7,     \
                                   _t8), D_INTERNAL_TEST_MOCK_FWD(_t9, 9)

// D_INTERNAL_TEST_MOCK_MATCHERS
//   macro: a spec function's parameters, a matcher of each type,
// d_test_mN.
#define D_INTERNAL_TEST_MOCK_MATCHERS(_types)                                  \
    D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_MATCHERS_,                   \
                             D_INTERNAL_TEST_MOCK_ARITY(_types)) _types
#define D_INTERNAL_TEST_MOCK_M(_t, _i)                                         \
    ::djinterp::test::DTestMockArg<_t> d_test_m##_i
#define D_INTERNAL_TEST_MOCK_MATCHERS_0(...)
#define D_INTERNAL_TEST_MOCK_MATCHERS_1(_t0)                                   \
    D_INTERNAL_TEST_MOCK_M(_t0, 0)
#define D_INTERNAL_TEST_MOCK_MATCHERS_2(_t0, _t1)                              \
    D_INTERNAL_TEST_MOCK_MATCHERS_1(_t0), D_INTERNAL_TEST_MOCK_M(_t1, 1)
#define D_INTERNAL_TEST_MOCK_MATCHERS_3(_t0, _t1, _t2)                         \
    D_INTERNAL_TEST_MOCK_MATCHERS_2(_t0, _t1), D_INTERNAL_TEST_MOCK_M(_t2, 2)
#define D_INTERNAL_TEST_MOCK_MATCHERS_4(_t0, _t1, _t2, _t3)                    \
    D_INTERNAL_TEST_MOCK_MATCHERS_3(_t0, _t1, _t2),                            \
    D_INTERNAL_TEST_MOCK_M(_t3, 3)
#define D_INTERNAL_TEST_MOCK_MATCHERS_5(_t0, _t1, _t2, _t3, _t4)               \
    D_INTERNAL_TEST_MOCK_MATCHERS_4(_t0, _t1, _t2, _t3),                       \
    D_INTERNAL_TEST_MOCK_M(_t4, 4)
#define D_INTERNAL_TEST_MOCK_MATCHERS_6(_t0, _t1, _t2, _t3, _t4, _t5)          \
    D_INTERNAL_TEST_MOCK_MATCHERS_5(_t0, _t1, _t2, _t3, _t4),                  \
    D_INTERNAL_TEST_MOCK_M(_t5, 5)
#define D_INTERNAL_TEST_MOCK_MATCHERS_7(_t0, _t1, _t2, _t3, _t4, _t5, _t6)     \
    D_INTERNAL_TEST_MOCK_MATCHERS_6(_t0, _t1, _t2, _t3, _t4, _t5),             \
    D_INTERNAL_TEST_MOCK_M(_t6, 6)
#define D_INTERNAL_TEST_MOCK_MATCHERS_8(_t0, _t1, _t2, _t3, _t4, _t5, _t6,     \
                                        _t7)                                   \
    D_INTERNAL_TEST_MOCK_MATCHERS_7(_t0, _t1, _t2, _t3, _t4, _t5, _t6),        \
    D_INTERNAL_TEST_MOCK_M(_t7, 7)
#define D_INTERNAL_TEST_MOCK_MATCHERS_9(_t0, _t1, _t2, _t3, _t4, _t5, _t6,     \
                                        _t7, _t8)                              \
    D_INTERNAL_TEST_MOCK_MATCHERS_8(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7),   \
    D_INTERNAL_TEST_MOCK_M(_t8, 8)
#define D_INTERNAL_TEST_MOCK_MATCHERS_10(_t0, _t1, _t2, _t3, _t4, _t5, _t6,    \
                                         _t7, _t8, _t9)                        \
    D_INTERNAL_TEST_MOCK_MATCHERS_9(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7,    \
                                    _t8), D_INTERNAL_TEST_MOCK_M(_t9, 9)

// D_INTERNAL_TEST_MOCK_NAMES
//   macro: the matchers passed on, after a comma: none for no parameter.
#define D_INTERNAL_TEST_MOCK_NAMES(_types)                                     \
    D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_NAMES_,                      \
                             D_INTERNAL_TEST_MOCK_ARITY(_types))
#define D_INTERNAL_TEST_MOCK_NAMES_0
#define D_INTERNAL_TEST_MOCK_NAMES_1   , d_test_m0
#define D_INTERNAL_TEST_MOCK_NAMES_2   D_INTERNAL_TEST_MOCK_NAMES_1, d_test_m1
#define D_INTERNAL_TEST_MOCK_NAMES_3   D_INTERNAL_TEST_MOCK_NAMES_2, d_test_m2
#define D_INTERNAL_TEST_MOCK_NAMES_4   D_INTERNAL_TEST_MOCK_NAMES_3, d_test_m3
#define D_INTERNAL_TEST_MOCK_NAMES_5   D_INTERNAL_TEST_MOCK_NAMES_4, d_test_m4
#define D_INTERNAL_TEST_MOCK_NAMES_6   D_INTERNAL_TEST_MOCK_NAMES_5, d_test_m5
#define D_INTERNAL_TEST_MOCK_NAMES_7   D_INTERNAL_TEST_MOCK_NAMES_6, d_test_m6
#define D_INTERNAL_TEST_MOCK_NAMES_8   D_INTERNAL_TEST_MOCK_NAMES_7, d_test_m7
#define D_INTERNAL_TEST_MOCK_NAMES_9   D_INTERNAL_TEST_MOCK_NAMES_8, d_test_m8
#define D_INTERNAL_TEST_MOCK_NAMES_10  D_INTERNAL_TEST_MOCK_NAMES_9, d_test_m9

// D_INTERNAL_TEST_MOCK_SPECS
//   macro: a method's specs, as written, their commas gone.
#define D_INTERNAL_TEST_MOCK_SPECS(_specs)                                     \
    D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_SPECS_,                      \
                             D_INTERNAL_TEST_MOCK_ARITY(_specs)) _specs
#define D_INTERNAL_TEST_MOCK_SPECS_0(...)
#define D_INTERNAL_TEST_MOCK_SPECS_1(_s0)                _s0
#define D_INTERNAL_TEST_MOCK_SPECS_2(_s0, _s1)           _s0 _s1
#define D_INTERNAL_TEST_MOCK_SPECS_3(_s0, _s1, _s2)      _s0 _s1 _s2
#define D_INTERNAL_TEST_MOCK_SPECS_4(_s0, _s1, _s2, _s3) _s0 _s1 _s2 _s3

// D_INTERNAL_TEST_MOCK_MEMBER
//   macro: the member that keeps a method's expectations, named for the
// method and its line, so that an overload has its own.
#define D_INTERNAL_TEST_MOCK_MEMBER(_name)                                     \
    D_INTERNAL_TEST_MOCK_CAT(d_internal_test_mock_##_name##_, __LINE__)

// D_INTERNAL_TEST_MOCK_METHOD_4
//   macro: the method, its spec function and its member.
#define D_INTERNAL_TEST_MOCK_METHOD_4(_ret, _name, _types, _specs)             \
    _ret _name(D_INTERNAL_TEST_MOCK_PARAMS(_types))                            \
        D_INTERNAL_TEST_MOCK_SPECS(_specs)                                     \
    {                                                                          \
        return D_INTERNAL_TEST_MOCK_MEMBER(_name).call(                        \
            D_INTERNAL_TEST_MOCK_FORWARD(_types));                             \
    }                                                                          \
    ::djinterp::test::DTestMockSpec<_ret _types>                               \
    d_test_mock_##_name(D_INTERNAL_TEST_MOCK_MATCHERS(_types))                 \
    {                                                                          \
        return ::djinterp::test::DTestMockSpec<_ret _types>(                   \
            D_INTERNAL_TEST_MOCK_MEMBER(_name)                                 \
            D_INTERNAL_TEST_MOCK_NAMES(_types));                               \
    }                                                                          \
    mutable ::djinterp::test::DTestMockMethod<_ret _types>                     \
        D_INTERNAL_TEST_MOCK_MEMBER(_name){ this,                              \
                                            #_name,                            \
                                            __FILE__,                          \
                                            __LINE__ }

// D_INTERNAL_TEST_MOCK_METHOD_3
//   macro: a method with no specs.
#define D_INTERNAL_TEST_MOCK_METHOD_3(_ret, _name, _types)                     \
    D_INTERNAL_TEST_MOCK_METHOD_4(_ret, _name, _types, ())

// 6.2    D_TEST_MOCK_METHOD
//------------------------------------------------------------------------------
// D_TEST_MOCK_METHOD
//   macro: a mock method, D_TEST_MOCK_METHOD(type, name, (types...),
// (specs...)), of up to ten parameters, its specs, which may be left out,
// as they follow the parameters (const, override, noexcept, final); a type
// with a comma in it is given an alias first.
#define D_TEST_MOCK_METHOD(...)                                                \
    D_INTERNAL_TEST_MOCK_EXPAND(                                               \
        D_INTERNAL_TEST_MOCK_CAT(D_INTERNAL_TEST_MOCK_METHOD_,                 \
                                 D_INTERNAL_TEST_MOCK_COUNT(__VA_ARGS__))(     \
            __VA_ARGS__))

// 6.3    D_TEST_EXPECT_CALL
//------------------------------------------------------------------------------
// D_TEST_EXPECT_CALL
//   macro: an expectation of a mock method's calls, D_TEST_EXPECT_CALL(mock,
// name(matchers...)), a matcher or a value for each argument; its calls set
// it (times, returns, does, throws, sets, in).
#define D_TEST_EXPECT_CALL(_mock, _call)                                       \
    ((_mock).d_test_mock_##_call).at(__FILE__,                                 \
                                     __LINE__,                                 \
                                     #_call)

D_ENV_PP_VARIADIC_QUIET_END

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_MOCK_HPP
