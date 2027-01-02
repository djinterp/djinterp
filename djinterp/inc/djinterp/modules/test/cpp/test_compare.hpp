/*******************************************************************************
* djinterp [test]                                               test_compare.hpp
*
* Checks that keep both values, for the C++ face.
*   The untyped names of c/test_compare.h, D_TEST_REQUIRE_EQ(a, b) and the
* rest, by templates: each compares with the operator itself, as `a == b`
* would, and shows each side by to_test_text. Two C strings (char pointers or
* arrays) compare by strcmp, as C's untyped names compare them.
*
*   D_TEST_REQUIRE_THAT(a == b), D_TEST_EXPECT_THAT and D_TEST_CHECK_THAT
* read one comparison, ==, !=, <, <=, > or >=, and show both of its sides; or
* one value, which holds when it converts to true, and show it. The
* expression keeps its meaning: it is the test's own operator, on the test's
* own operands. A bare `a && b` or `a || b` does not compile, since the
* check could not keep its short circuit; in parentheses it is one value, and
* fine. So does `a = b`, a slip for ==.
*
*   to_test_text shows a value: a bool, a number, a character, a string, a
* pointer, nullptr or an enumeration as C's d_test_value_text does, else by
* the value's operator<< where it has one, else as "{?}". A type of one's own
* is shown by a to_test_text(const T&) beside it, which the check finds by
* argument-dependent lookup, or by a specialisation of DTestText<T>.
*
* HOW TO USE
* ----------
*     namespace shop
*     {
*         std::string to_test_text(const money& _m)
*         {
*             return _m.format();
*         }
*     }
*
*     static bool
*     tests_cart_total(void)
*     {
*         shop::cart c;
*
*         c.add(shop::money(250));
*         D_TEST_REQUIRE_EQ(c.size(), 1u);
*         D_TEST_REQUIRE_THAT(c.total() == shop::money(250));
*         D_TEST_EXPECT_THAT(c.name() != "");
*
*         return true;
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run's
* value_width cuts long values (c/test_compare.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_compare.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHOWING A VALUE
    ---------------
    1.  DTestText
    2.  to_test_text
2.  COMPARING
    ---------
    1.  The pieces of an expression
    2.  Recording
3.  CHECK MACROS
    ------------
    1.  D_INTERNAL_TEST_COMPARE
    2.  D_TEST_EXPECT_THAT
    3.  D_TEST_REQUIRE_THAT
    4.  D_TEST_CHECK_THAT
*/

#ifndef DJINTERP_TEST_COMPARE_HPP
#define DJINTERP_TEST_COMPARE_HPP 1

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../env/env.h"         // D_ENV_LANG_*, D_ENV_PP_VARIADIC_*
#include "../c/test_compare.h"        // d_test_suite_check_values

// C++11 and later: below it, the typed C names are the checks
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::nullptr_t, std::size_t
#include <cstring>      // std::strcmp
#include <sstream>      // std::ostringstream
#include <string>       // std::string
#include <type_traits>  // std::is_*, std::enable_if, std::decay
#include <utility>      // std::declval


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  SHOWING A VALUE
//==============================================================================

NS_INTERNAL

    // DTestStreamable
    //   struct: whether `std::ostream << T` compiles.
    template<typename T>
    struct DTestStreamable
    {
    private:
        template<typename U>
        static
        auto
        probe(
            int _first
        ) -> decltype(std::declval<std::ostream&>() << std::declval<const U&>(),
                      std::true_type());

        template<typename U>
        static
        std::false_type
        probe(
            ...
        );

    public:
        static constexpr bool value = decltype(probe<T>(0))::value;
    };

    // DTestCString
    //   struct: whether T is a C string: a pointer to char, or an array of
    // char.
    template<typename T>
    struct DTestCString
    {
        using bare = typename std::remove_cv<
                         typename std::remove_reference<T>::type>::type;
        using decayed = typename std::decay<bare>::type;

        static constexpr bool value =
            ( (std::is_same<decayed, char*>::value) ||
              (std::is_same<decayed, const char*>::value) );
    };

    /**
     * @brief Shows a value C's way.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    inline
    std::string
    c_text(
        const dj_test_operand& _value
    )
    {
        char        first[96] = {0};
        const int   length    = d_test_value_text(&_value,
                                                  first,
                                                  sizeof(first));

        // no text for it
        if (length < 0)
        {
            return std::string("{?}");
        }

        // it fit the first time
        if (static_cast<std::size_t>(length) < sizeof(first))
        {
            return std::string(first,
                               static_cast<std::size_t>(length));
        }

        std::string text(static_cast<std::size_t>(length) + 1u,
                         '\0');

        (void)d_test_value_text(&_value,
                                &text[0],
                                text.size());
        text.resize(static_cast<std::size_t>(length));

        return text;
    }

    /**
     * @brief Shows a signed integer C's way.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    inline
    std::string
    int_text(
        long long _value
    )
    {
        dj_test_operand value{};

        value.kind = D_TEST_VALUE_INT;
        value.as.i = static_cast<D_INTERNAL_TEST_INT>(_value);

        return c_text(value);
    }

    /**
     * @brief Shows an unsigned integer C's way.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    inline
    std::string
    uint_text(
        unsigned long long _value
    )
    {
        dj_test_operand value{};

        value.kind = D_TEST_VALUE_UINT;
        value.as.u = static_cast<D_INTERNAL_TEST_UINT>(_value);

        return c_text(value);
    }

    /**
     * @brief Shows a character, quoted where it prints, with its code.
     *
     * @param[in] _code  its code.
     * @return "'a' (97)", or the code alone.
     */
    inline
    std::string
    char_text(
        long long _code
    )
    {
        std::string text;

        // a printable character, quoted
        if ( (_code >= 0x20) &&
             (_code < 0x7F) )
        {
            text += '\'';
            text += static_cast<char>(_code);
            text += "' (";
            text += int_text(_code);
            text += ')';

            return text;
        }

        return int_text(_code);
    }

NS_END  // internal

// 1.1    DTestText
//------------------------------------------------------------------------------
// DTestText
//   struct: how a value of type T is shown, when no to_test_text for it is
// found beside it: specialise it for a type of one's own. The primary shows
// a type with an operator<< by it, and any other as "{?}".
template<typename T,
         typename Enable = void>
struct DTestText
{
    /**
     * @brief Shows a value.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    template<typename U = T>
    static
    typename std::enable_if<internal::DTestStreamable<U>::value,
                            std::string>::type
    make(
        const T& _value
    )
    {
        std::ostringstream out;

        out << _value;

        return out.str();
    }

    /**
     * @brief Shows a value with no operator<<.
     *
     * @param[in] _value  the value, unused.
     * @return "{?}".
     */
    template<typename U = T>
    static
    typename std::enable_if<!internal::DTestStreamable<U>::value,
                            std::string>::type
    make(
        const T& _value
    )
    {
        (void)_value;

        return std::string("{?}");
    }
};

// DTestText<bool>
//   struct: true or false.
template<>
struct DTestText<bool>
{
    /**
     * @brief Shows a bool.
     *
     * @param[in] _value  the value.
     * @return "true" or "false".
     */
    static
    std::string
    make(
        bool _value
    )
    {
        return std::string((_value) ? "true" : "false");
    }
};

// DTestText<T> for integers
//   struct: a character type quoted with its code; any other integer as C
// shows it.
template<typename T>
struct DTestText<T,
                 typename std::enable_if<
                     ( (std::is_integral<T>::value) &&
                       (!std::is_same<T, bool>::value) )>::type>
{
    /**
     * @brief Shows an integer.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    static
    std::string
    make(
        T _value
    )
    {
        // a character type: the character and its code
        if ( (std::is_same<T, char>::value)         ||
             (std::is_same<T, signed char>::value)  ||
             (std::is_same<T, unsigned char>::value) )
        {
            return internal::char_text(static_cast<long long>(_value));
        }

        return (std::is_signed<T>::value)
                   ? internal::int_text(static_cast<long long>(_value))
                   : internal::uint_text(
                         static_cast<unsigned long long>(_value));
    }
};

// DTestText<T> for floating types
//   struct: by the fewest digits that read back as the double.
template<typename T>
struct DTestText<T,
                 typename std::enable_if<
                     std::is_floating_point<T>::value>::type>
{
    /**
     * @brief Shows a floating value.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    static
    std::string
    make(
        T _value
    )
    {
        dj_test_operand value{};

        value.kind = D_TEST_VALUE_DBL;
        value.as.d = static_cast<double>(_value);

        return internal::c_text(value);
    }
};

// DTestText<T> for enumerations
//   struct: by the underlying integer.
template<typename T>
struct DTestText<T,
                 typename std::enable_if<std::is_enum<T>::value>::type>
{
    /**
     * @brief Shows an enumerator.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return its integer's text.
     */
    static
    std::string
    make(
        T _value
    )
    {
        using underlying = typename std::underlying_type<T>::type;

        return DTestText<underlying>::make(static_cast<underlying>(_value));
    }
};

// DTestText<T> for pointers
//   struct: a C string quoted, as C shows one; any other pointer as %p, or
// NULL.
template<typename T>
struct DTestText<T,
                 typename std::enable_if<std::is_pointer<T>::value>::type>
{
    /**
     * @brief Shows a pointer.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return its text.
     */
    static
    std::string
    make(
        T _value
    )
    {
        dj_test_operand value{};

        // a C string, as a string
        if (internal::DTestCString<T>::value)
        {
            value.kind = D_TEST_VALUE_STR;
            value.as.s = reinterpret_cast<const char*>(_value);
        }
        else
        {
            value.kind = D_TEST_VALUE_PTR;
            value.as.p = reinterpret_cast<const void*>(_value);
        }

        return internal::c_text(value);
    }
};

// DTestText<char[N]>
//   struct: a char array as the string it holds.
template<std::size_t N>
struct DTestText<char[N]>
{
    /**
     * @brief Shows a char array.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the array.
     * @return its string, quoted.
     */
    static
    std::string
    make(
        const char (&_value)[N]
    )
    {
        return DTestText<const char*>::make(_value);
    }
};

// DTestText<std::string>
//   struct: quoted, as C shows a string.
template<>
struct DTestText<std::string>
{
    /**
     * @brief Shows a std::string.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the string.
     * @return it, quoted.
     */
    static
    std::string
    make(
        const std::string& _value
    )
    {
        return DTestText<const char*>::make(_value.c_str());
    }
};

// DTestText<std::nullptr_t>
//   struct: nullptr.
template<>
struct DTestText<std::nullptr_t>
{
    /**
     * @brief Shows nullptr.
     *
     * @param[in] _value  unused.
     * @return "nullptr".
     */
    static
    std::string
    make(
        std::nullptr_t _value
    )
    {
        (void)_value;

        return std::string("nullptr");
    }
};

// 1.2    to_test_text
//------------------------------------------------------------------------------
/**
 * @brief Shows a value for a check: by DTestText, unless a to_test_text for
 *        its type is found beside the type.
 *
 * @warning Allocates.
 *
 * @tparam T  the value's type.
 * @param[in] _value  the value.
 * @return its text.
 */
template<typename T>
inline
std::string
to_test_text(
    const T& _value
)
{
    return DTestText<typename std::remove_cv<T>::type>::make(_value);
}


//==============================================================================
// 2.  COMPARING
//==============================================================================

NS_INTERNAL

    /**
     * @brief Shows a value by to_test_text, a type's own first.
     *
     * @warning Allocates.
     *
     * @tparam T  the value's type.
     * @param[in] _value  the value.
     * @return its text.
     */
    template<typename T>
    inline
    std::string
    shown(
        const T& _value
    )
    {
        using ::djinterp::test::to_test_text;

        return to_test_text(_value);
    }

    /**
     * @brief The kind of value a type is shown as, for how its lines read:
     *        a text's two sides are always shown and lined up.
     *
     * @tparam T  the type.
     * @return D_TEST_VALUE_INT for a number, a bool or a pointer;
     *         D_TEST_VALUE_TEXT for anything else.
     */
    template<typename T>
    constexpr
    int
    kind_of(
    )
    {
        using bare = typename std::decay<T>::type;

        return ( ( (std::is_arithmetic<bare>::value)            ||
                   (std::is_enum<bare>::value)                  ||
                   (std::is_same<bare, std::nullptr_t>::value)  ||
                   ( (std::is_pointer<bare>::value) &&
                     (!DTestCString<bare>::value) ) ) )
                   ? D_TEST_VALUE_INT
                   : D_TEST_VALUE_TEXT;
    }

    // the operators, on the test's operands, quiet about comparing signed
    // with unsigned as the test's own expression would be
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wsign-compare"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wsign-compare"
#elif defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4018 4389)
#endif  // the compiler's quiet

    // DTestOp
    //   struct: one operator, D_TEST_OP_*, applied to two operands as the
    // test wrote it; chosen at compile time, so a type need have only the
    // operator its check uses.
    template<int Op>
    struct DTestOp;

    // DTestOp<D_TEST_OP_EQ>
    //   struct: ==.
    template<>
    struct DTestOp<D_TEST_OP_EQ>
    {
        /**
         * @brief Applies ==.
         *
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         * @return its result, as a bool.
         */
        template<typename L,
                 typename R>
        static
        bool
        apply(
            const L& _left,
            const R& _right
        )
        {
            return static_cast<bool>(_left == _right);
        }
    };

    // DTestOp<D_TEST_OP_NE>
    //   struct: !=.
    template<>
    struct DTestOp<D_TEST_OP_NE>
    {
        /**
         * @brief Applies !=.
         *
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         * @return its result, as a bool.
         */
        template<typename L,
                 typename R>
        static
        bool
        apply(
            const L& _left,
            const R& _right
        )
        {
            return static_cast<bool>(_left != _right);
        }
    };

    // DTestOp<D_TEST_OP_LT>
    //   struct: <.
    template<>
    struct DTestOp<D_TEST_OP_LT>
    {
        /**
         * @brief Applies <.
         *
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         * @return its result, as a bool.
         */
        template<typename L,
                 typename R>
        static
        bool
        apply(
            const L& _left,
            const R& _right
        )
        {
            return static_cast<bool>(_left < _right);
        }
    };

    // DTestOp<D_TEST_OP_LE>
    //   struct: <=.
    template<>
    struct DTestOp<D_TEST_OP_LE>
    {
        /**
         * @brief Applies <=.
         *
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         * @return its result, as a bool.
         */
        template<typename L,
                 typename R>
        static
        bool
        apply(
            const L& _left,
            const R& _right
        )
        {
            return static_cast<bool>(_left <= _right);
        }
    };

    // DTestOp<D_TEST_OP_GT>
    //   struct: >.
    template<>
    struct DTestOp<D_TEST_OP_GT>
    {
        /**
         * @brief Applies >.
         *
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         * @return its result, as a bool.
         */
        template<typename L,
                 typename R>
        static
        bool
        apply(
            const L& _left,
            const R& _right
        )
        {
            return static_cast<bool>(_left > _right);
        }
    };

    // DTestOp<D_TEST_OP_GE>
    //   struct: >=.
    template<>
    struct DTestOp<D_TEST_OP_GE>
    {
        /**
         * @brief Applies >=.
         *
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         * @return its result, as a bool.
         */
        template<typename L,
                 typename R>
        static
        bool
        apply(
            const L& _left,
            const R& _right
        )
        {
            return static_cast<bool>(_left >= _right);
        }
    };

#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif  // the compiler's quiet

    /**
     * @brief Records a binary check: shows its sides when the run will keep
     *        them, and hands it to C's recording.
     *
     * @warning Allocates when it shows its values.
     *
     * @tparam L  the left's type.
     * @tparam R  the right's type.
     * @param[in,out] _suite       the suite, or `nullptr`.
     * @param[in]     _result      whether it held.
     * @param[in]     _op          D_TEST_OP_*.
     * @param[in]     _left        the left operand.
     * @param[in]     _right       the right operand.
     * @param[in]     _left_text   the left, as written.
     * @param[in]     _right_text  the right, as written.
     * @param[in]     _file        the source file.
     * @param[in]     _line        the source line.
     * @return `_result`.
     */
    template<typename L,
             typename R>
    inline
    bool
    record(
        dj_test_suite* _suite,
        bool           _result,
        int            _op,
        const L&       _left,
        const R&       _right,
        const char*    _left_text,
        const char*    _right_text,
        const char*    _file,
        int            _line
    )
    {
        const std::string text = std::string(_left_text) + " " +
                                 d_test_op_text(_op) + " " + _right_text;

        // values the run would throw away are not shown
        if (!d_test_suite_wants_values(_suite,
                                       _result))
        {
            return d_test_suite_check_values(_suite,
                                             _result,
                                             text.c_str(),
                                             nullptr,
                                             _file,
                                             _line);
        }

        const std::string          left   = shown(_left);
        const std::string          right  = shown(_right);
        const dj_test_check_values values =
        {
            _op,
            ( (kind_of<L>() == D_TEST_VALUE_TEXT) ||
              (kind_of<R>() == D_TEST_VALUE_TEXT) ) ? D_TEST_VALUE_TEXT
                                                    : D_TEST_VALUE_INT,
            _left_text,
            _right_text,
            left.c_str(),
            right.c_str()
        };

        return d_test_suite_check_values(_suite,
                                         _result,
                                         text.c_str(),
                                         &values,
                                         _file,
                                         _line);
    }

    /**
     * @brief The untyped names' check: two C strings by strcmp, as C's
     *        untyped names compare them.
     *
     * @tparam Op  D_TEST_OP_EQ to D_TEST_OP_GE.
     * @tparam L   the left's type, a C string.
     * @tparam R   the right's type, a C string.
     * @param[in,out] _suite       the suite, or `nullptr`.
     * @param[in]     _left        the left operand.
     * @param[in]     _right       the right operand.
     * @param[in]     _left_text   the left, as written.
     * @param[in]     _right_text  the right, as written.
     * @param[in]     _file        the source file.
     * @param[in]     _line        the source line.
     * @return whether the check held.
     */
    template<int      Op,
             typename L,
             typename R>
    inline
    typename std::enable_if<( (DTestCString<L>::value) &&
                              (DTestCString<R>::value) ),
                            bool>::type
    compare(
        dj_test_suite* _suite,
        const L&       _left,
        const R&       _right,
        const char*    _left_text,
        const char*    _right_text,
        const char*    _file,
        int            _line
    )
    {
        return d_test_compare_str(_suite,
                                  Op,
                                  _left,
                                  _right,
                                  _left_text,
                                  _right_text,
                                  _file,
                                  _line);
    }

    /**
     * @brief The untyped names' check: the operator itself, both sides shown
     *        by to_test_text.
     *
     * @tparam Op  D_TEST_OP_EQ to D_TEST_OP_GE.
     * @tparam L   the left's type.
     * @tparam R   the right's type.
     * @param[in,out] _suite       the suite, or `nullptr`.
     * @param[in]     _left        the left operand.
     * @param[in]     _right       the right operand.
     * @param[in]     _left_text   the left, as written.
     * @param[in]     _right_text  the right, as written.
     * @param[in]     _file        the source file.
     * @param[in]     _line        the source line.
     * @return whether the check held.
     */
    template<int      Op,
             typename L,
             typename R>
    inline
    typename std::enable_if<!( (DTestCString<L>::value) &&
                               (DTestCString<R>::value) ),
                            bool>::type
    compare(
        dj_test_suite* _suite,
        const L&       _left,
        const R&       _right,
        const char*    _left_text,
        const char*    _right_text,
        const char*    _file,
        int            _line
    )
    {
        return record(_suite,
                      DTestOp<Op>::apply(_left,
                                         _right),
                      Op,
                      _left,
                      _right,
                      _left_text,
                      _right_text,
                      _file,
                      _line);
    }

    /**
     * @brief Splits D_TEST_REQUIRE_THAT's text at its comparison, for the
     *        sides' labels: the one place the operator stands outside
     *        brackets and quotes.
     *
     * @warning Allocates.
     *
     * @param[in]  _text   the expression, as written.
     * @param[in]  _op     its D_TEST_OP_*.
     * @param[out] _left   the left side, as written.
     * @param[out] _right  the right side, as written.
     * @return `false` when the operator stands in no one place, as in
     *         `std::less<int>()(a, b) < c`: the sides are then "left" and
     *         "right".
     */
    inline
    bool
    split_text(
        const char*  _text,
        int          _op,
        std::string& _left,
        std::string& _right
    )
    {
        const char* const sym    = d_test_op_text(_op);
        const std::size_t size   = std::strlen(sym);
        const std::string text   = (_text != nullptr) ? _text : "";
        std::size_t       found  = std::string::npos;
        std::size_t       count  = 0;
        int               depth  = 0;
        char              quote  = '\0';

        // each place the operator stands alone, outside brackets and quotes
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            const char c = text[i];

            if (quote != '\0')
            {
                if (c == '\\')
                {
                    ++i;
                }
                else if (c == quote)
                {
                    quote = '\0';
                }

                continue;
            }

            if ( (c == '"') ||
                 (c == '\'') )
            {
                quote = c;
            }
            else if ( (c == '(')  ||
                      (c == '[')  ||
                      (c == '{') )
            {
                ++depth;
            }
            else if ( (c == ')')  ||
                      (c == ']')  ||
                      (c == '}') )
            {
                --depth;
            }
            else if ( (depth == 0)                               &&
                      (text.compare(i,
                                    size,
                                    sym) == 0)                   &&
                      ( (i == 0) ||
                        (std::strchr("<>=!-",
                                     text[i - 1]) == nullptr) )  &&
                      ( (i + size >= text.size()) ||
                        (std::strchr("<>=",
                                     text[i + size]) == nullptr) ) )
            {
                found = i;
                ++count;
            }
        }

        // one place, or none to trust
        if (count != 1)
        {
            return false;
        }

        _left  = text.substr(0,
                             found);
        _right = text.substr(found + size);

        // each side without the spaces around the operator
        while ( (!_left.empty()) &&
                (_left[_left.size() - 1] == ' ') )
        {
            _left.erase(_left.size() - 1);
        }

        while ( (!_right.empty()) &&
                (_right[0] == ' ') )
        {
            _right.erase(0,
                         1);
        }

        return ( (!_left.empty()) &&
                 (!_right.empty()) );
    }

    // 2.1    The pieces of an expression
    //--------------------------------------------------------------------------
    // DTestBinary
    //   class: one comparison of D_TEST_REQUIRE_THAT's expression, Op one of
    // D_TEST_OP_*: its two operands, held until the check reads them, within
    // the expression. A further && or || does not compile.
    template<int      Op,
             typename L,
             typename R>
    class DTestBinary
    {
    public:
        /**
         * @brief Holds a comparison's operands.
         *
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         */
        DTestBinary(
            const L& _left,
            const R& _right
        )
            : left(_left),
              right(_right)
        {}

        template<typename T>
        void operator&&(
            const T& _other
        ) const = delete;

        template<typename T>
        void operator||(
            const T& _other
        ) const = delete;

        const L& left;   // the left operand
        const R& right;  // the right operand
    };

    // DTestLeft
    //   class: the first operand of D_TEST_REQUIRE_THAT's expression: a
    // comparison on it makes a DTestBinary; alone, it is one value. An && or
    // ||, or an assignment, does not compile.
    template<typename L>
    class DTestLeft
    {
    public:
        /**
         * @brief Holds the first operand.
         *
         * @param[in] _left  the operand.
         */
        explicit
        DTestLeft(
            const L& _left
        )
            : left(_left)
        {}

        /**
         * @brief Holds `left == _right`.
         *
         * @param[in] _right  the right operand.
         * @return the comparison.
         */
        template<typename R>
        DTestBinary<D_TEST_OP_EQ, L, R>
        operator==(
            const R& _right
        ) const
        {
            return DTestBinary<D_TEST_OP_EQ, L, R>(left,
                                                  _right);
        }

        /**
         * @brief Holds `left != _right`.
         *
         * @param[in] _right  the right operand.
         * @return the comparison.
         */
        template<typename R>
        DTestBinary<D_TEST_OP_NE, L, R>
        operator!=(
            const R& _right
        ) const
        {
            return DTestBinary<D_TEST_OP_NE, L, R>(left,
                                                  _right);
        }

        /**
         * @brief Holds `left < _right`.
         *
         * @param[in] _right  the right operand.
         * @return the comparison.
         */
        template<typename R>
        DTestBinary<D_TEST_OP_LT, L, R>
        operator<(
            const R& _right
        ) const
        {
            return DTestBinary<D_TEST_OP_LT, L, R>(left,
                                                  _right);
        }

        /**
         * @brief Holds `left <= _right`.
         *
         * @param[in] _right  the right operand.
         * @return the comparison.
         */
        template<typename R>
        DTestBinary<D_TEST_OP_LE, L, R>
        operator<=(
            const R& _right
        ) const
        {
            return DTestBinary<D_TEST_OP_LE, L, R>(left,
                                                  _right);
        }

        /**
         * @brief Holds `left > _right`.
         *
         * @param[in] _right  the right operand.
         * @return the comparison.
         */
        template<typename R>
        DTestBinary<D_TEST_OP_GT, L, R>
        operator>(
            const R& _right
        ) const
        {
            return DTestBinary<D_TEST_OP_GT, L, R>(left,
                                                  _right);
        }

        /**
         * @brief Holds `left >= _right`.
         *
         * @param[in] _right  the right operand.
         * @return the comparison.
         */
        template<typename R>
        DTestBinary<D_TEST_OP_GE, L, R>
        operator>=(
            const R& _right
        ) const
        {
            return DTestBinary<D_TEST_OP_GE, L, R>(left,
                                                  _right);
        }

        template<typename T>
        void operator&&(
            const T& _other
        ) const = delete;

        template<typename T>
        void operator||(
            const T& _other
        ) const = delete;

        template<typename T>
        void operator=(
            const T& _other
        ) const = delete;

        const L& left;  // the operand
    };

    // DTestDecomposer
    //   struct: what D_TEST_REQUIRE_THAT puts before its expression, so `<=`,
    // binding tighter than the comparisons, takes the first operand.
    struct DTestDecomposer
    {
        /**
         * @brief Takes the expression's first operand.
         *
         * @param[in] _left  the operand.
         * @return it, held.
         */
        template<typename L>
        DTestLeft<L>
        operator<=(
            const L& _left
        ) const
        {
            return DTestLeft<L>(_left);
        }
    };

    // 2.2    Recording
    //--------------------------------------------------------------------------
    /**
     * @brief D_TEST_REQUIRE_THAT's check of one comparison: the test's own
     *        operator on its operands, both sides kept.
     *
     * @tparam Op  D_TEST_OP_EQ to D_TEST_OP_GE.
     * @tparam L   the left's type.
     * @tparam R   the right's type.
     * @param[in,out] _suite  the suite, or `nullptr`.
     * @param[in]     _expr   the comparison.
     * @param[in]     _text   the expression, as written.
     * @param[in]     _file   the source file.
     * @param[in]     _line   the source line.
     * @return whether it held.
     */
    template<int      Op,
             typename L,
             typename R>
    inline
    bool
    that(
        dj_test_suite*               _suite,
        const DTestBinary<Op, L, R>& _expr,
        const char* _text,
        const char* _file,
        int         _line
    )
    {
        const bool result = DTestOp<Op>::apply(_expr.left,
                                               _expr.right);

        // values the run would throw away are not shown
        if (!d_test_suite_wants_values(_suite,
                                       result))
        {
            return d_test_suite_check_values(_suite,
                                             result,
                                             _text,
                                             nullptr,
                                             _file,
                                             _line);
        }

        const std::string          left   = shown(_expr.left);
        const std::string          right  = shown(_expr.right);
        std::string                left_text("left");
        std::string                right_text("right");

        // the sides' labels, as written, where the text splits cleanly
        (void)split_text(_text,
                         Op,
                         left_text,
                         right_text);

        const dj_test_check_values values =
        {
            Op,
            ( (kind_of<L>() == D_TEST_VALUE_TEXT) ||
              (kind_of<R>() == D_TEST_VALUE_TEXT) ) ? D_TEST_VALUE_TEXT
                                                    : D_TEST_VALUE_INT,
            left_text.c_str(),
            right_text.c_str(),
            left.c_str(),
            right.c_str()
        };

        return d_test_suite_check_values(_suite,
                                         result,
                                         _text,
                                         &values,
                                         _file,
                                         _line);
    }

    /**
     * @brief D_TEST_REQUIRE_THAT's check of one value: it holds when the
     *        value converts to true, and the value is kept.
     *
     * @tparam L  the value's type.
     * @param[in,out] _suite  the suite, or `nullptr`.
     * @param[in]     _expr   the value.
     * @param[in]     _text   the expression, as written.
     * @param[in]     _file   the source file.
     * @param[in]     _line   the source line.
     * @return whether it held.
     */
    template<typename L>
    inline
    bool
    that(
        dj_test_suite*      _suite,
        const DTestLeft<L>& _expr,
        const char*         _text,
        const char*         _file,
        int                 _line
    )
    {
        const bool result = static_cast<bool>(_expr.left);

        // a value the run would throw away is not shown, nor a bool, whose
        // value the check's result says
        if ( (std::is_same<typename std::decay<L>::type, bool>::value) ||
             (!d_test_suite_wants_values(_suite,
                                         result)) )
        {
            return d_test_suite_check_values(_suite,
                                             result,
                                             _text,
                                             nullptr,
                                             _file,
                                             _line);
        }

        const std::string          value  = shown(_expr.left);
        const dj_test_check_values values =
        {
            D_TEST_OP_NONE,
            kind_of<L>(),
            _text,
            nullptr,
            value.c_str(),
            nullptr
        };

        return d_test_suite_check_values(_suite,
                                         result,
                                         _text,
                                         &values,
                                         _file,
                                         _line);
    }

NS_END  // internal

NS_END  // test
NS_END  // djinterp


//==============================================================================
// 3.  CHECK MACROS
//==============================================================================

D_ENV_PP_VARIADIC_QUIET_BEGIN

// 3.1
// D_INTERNAL_TEST_COMPARE
//   macro: the untyped names' check for C++ (c/test_compare.h, 4.4): _op is
// a D_TEST_OP_ suffix, and _ta and _tb the sides as written.
#define D_INTERNAL_TEST_COMPARE(_suite, _op, _a, _b, _ta, _tb)                 \
    ::djinterp::test::internal::compare<D_TEST_OP_##_op>((_suite),             \
                                                         (_a),                 \
                                                         (_b),                 \
                                                         (_ta),                \
                                                         (_tb),                \
                                                         __FILE__,             \
                                                         __LINE__)

// D_INTERNAL_TEST_QUIET_PARENS_BEGIN
//   macro: quiets the compiler about `<=` beneath a comparison, which is how
// D_TEST_REQUIRE_THAT takes its expression apart, until _END.
// D_INTERNAL_TEST_QUIET_PARENS_END
//   macro: the compiler's warnings as they were.
#if defined(__clang__)
    #define D_INTERNAL_TEST_QUIET_PARENS_BEGIN                                 \
        _Pragma("clang diagnostic push")                                       \
        _Pragma("clang diagnostic ignored \"-Wparentheses\"")
    #define D_INTERNAL_TEST_QUIET_PARENS_END                                   \
        _Pragma("clang diagnostic pop")
#elif defined(__GNUC__)
    #define D_INTERNAL_TEST_QUIET_PARENS_BEGIN                                 \
        _Pragma("GCC diagnostic push")                                         \
        _Pragma("GCC diagnostic ignored \"-Wparentheses\"")
    #define D_INTERNAL_TEST_QUIET_PARENS_END                                   \
        _Pragma("GCC diagnostic pop")
#elif defined(_MSC_VER)
    #define D_INTERNAL_TEST_QUIET_PARENS_BEGIN                                 \
        __pragma(warning(push))                                                \
        __pragma(warning(disable: 4554))
    #define D_INTERNAL_TEST_QUIET_PARENS_END                                   \
        __pragma(warning(pop))
#else
    #define D_INTERNAL_TEST_QUIET_PARENS_BEGIN
    #define D_INTERNAL_TEST_QUIET_PARENS_END
#endif  // the compiler's quiet

// D_INTERNAL_TEST_THAT
//   macro: the check of D_TEST_CHECK_THAT's expression in _suite, a lambda
// so the quiet can wrap a statement while the check stays an expression.
#define D_INTERNAL_TEST_THAT(_suite, ...)                                      \
    ([&]() -> bool                                                             \
    {                                                                          \
        D_INTERNAL_TEST_QUIET_PARENS_BEGIN                                     \
        return ::djinterp::test::internal::that(                               \
            (_suite),                                                          \
            ::djinterp::test::internal::DTestDecomposer() <= __VA_ARGS__,      \
            #__VA_ARGS__,                                                      \
            __FILE__,                                                          \
            __LINE__);                                                         \
        D_INTERNAL_TEST_QUIET_PARENS_END                                       \
    }())

// 3.2
// D_TEST_EXPECT_THAT
//   macro: inside a spec test, records whether one comparison, or one value,
// holds, keeping its sides' values, and goes on; its value is the result.
#define D_TEST_EXPECT_THAT(...)                                                \
    D_INTERNAL_TEST_THAT(nullptr, __VA_ARGS__)

// 3.3
// D_TEST_REQUIRE_THAT
//   macro: D_TEST_EXPECT_THAT, returning false from the test when it fails.
#define D_TEST_REQUIRE_THAT(...)                                               \
    do                                                                         \
    {                                                                          \
        if (!D_TEST_EXPECT_THAT(__VA_ARGS__))                                  \
        {                                                                      \
            return false;                                                      \
        }                                                                      \
    } while (0)

// 3.4
// D_TEST_CHECK_THAT
//   macro: records in _suite (or, given NULL, as D_TEST_EXPECT_THAT does)
// whether one comparison, or one value, holds, keeping its sides' values;
// its value is the result.
#define D_TEST_CHECK_THAT(_suite, ...)                                         \
    D_INTERNAL_TEST_THAT((_suite), __VA_ARGS__)

D_ENV_PP_VARIADIC_QUIET_END

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_COMPARE_HPP
